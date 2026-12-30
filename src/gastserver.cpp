#include "gastserver.h"

#include <QFile>
#include <QJsonDocument>
#include <QList>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QUdpSocket>

namespace gamecenter {

GastServer::GastServer(QObject* parent)
    : QObject(parent), server(), code(), gastNaam(), gastToken(), laatsteTeken(), gastGemeld(false), gastTimer() {
    connect(&server, &QTcpServer::newConnection, this, &GastServer::ontvangVerbinding);
    connect(&gastTimer, &QTimer::timeout, this, &GastServer::controleerGast);
    gastTimer.start(1000);
}

bool GastServer::start(quint16 gewenstePoort) {
    if (server.isListening()) {
        return true;
    }
    code = willekeurigeTekst(6);
    // Alleen IPv4, net als de link die we tonen. Met QHostAddress::Any (IPv4 en IPv6 samen) kan Windows de poort ook
    // geven als een ander programma ze op IPv4 al gebruikt. Je vriend komt dan bij dat andere programma terecht.
    for (int poging = 0; poging < 10; ++poging) {
        if (server.listen(QHostAddress::AnyIPv4, static_cast<quint16>(gewenstePoort + poging))) {
            return true;
        }
    }
    return server.listen(QHostAddress::AnyIPv4, 0);
}

QString GastServer::getLink() const {
    // Een pc heeft vaak meerdere adressen (wifi, kabel, virtuele netwerken). Door een UDP-socket te "verbinden" kiest
    // het systeem het adres dat naar buiten gaat. Er wordt niets verstuurd: 192.0.2.1 is een testadres.
    QUdpSocket socket;
    socket.connectToHost("192.0.2.1", 9);
    const bool gevonden = socket.waitForConnected(1000) && !socket.localAddress().isNull();
    const QString adres = gevonden ? socket.localAddress().toString() : QString("localhost");
    return QString("http://%1:%2/?code=%3").arg(adres).arg(getPoort()).arg(code);
}

void GastServer::ontvangVerbinding() {
    while (QTcpSocket* socket = server.nextPendingConnection()) {
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { leesVerzoek(socket); });
        // Wie verbindt maar niets stuurt, mag geen verbinding bezet houden.
        QTimer::singleShot(MAX_WACHTTIJD, socket, [socket] { socket->abort(); });
    }
}

void GastServer::leesVerzoek(QTcpSocket* socket) {
    // Een verzoek kan in stukken binnenkomen. We kijken met peek() zonder iets weg te nemen, en wachten op de
    // volgende readyRead zolang het verzoek niet volledig is.
    const QByteArray ontvangen = socket->peek(MAX_VERZOEK);
    const qsizetype eindeKop = ontvangen.indexOf("\r\n\r\n");  // lege regel tussen de kop en de inhoud
    if (eindeKop < 0 && ontvangen.size() < MAX_VERZOEK) {
        return;
    }

    // De eerste regel ziet eruit als "GET /pagina HTTP/1.1", daarna volgen regels als "Content-Length: 12".
    Verzoek verzoek;
    qsizetype lengte = 0;
    bool geldig = eindeKop >= 0;
    if (geldig) {
        QList<QByteArray> regels = ontvangen.left(eindeKop).split('\n');
        const QList<QByteArray> delen = regels.takeFirst().trimmed().split(' ');
        geldig = delen.size() == 3;
        if (geldig) {
            verzoek.methode = delen[0];
            verzoek.pad = delen[1].split('?').first();  // alles na ? hoort niet bij de paginanaam
        }
        for (const QByteArray& regel : regels) {
            const qsizetype dubbelpunt = regel.indexOf(':');
            const QByteArray naam = regel.left(dubbelpunt).trimmed().toLower();
            const QByteArray waarde = regel.mid(dubbelpunt + 1).trimmed();
            if (naam == "content-length") {
                bool isGetal = false;
                lengte = waarde.toInt(&isGetal);
                geldig = geldig && isGetal && lengte >= 0;
            } else if (naam == "x-token") {
                verzoek.token = waarde;
            }
        }
    }
    const qsizetype beginInhoud = eindeKop + 4;
    geldig = geldig && lengte <= MAX_VERZOEK - beginInhoud;
    if (geldig && ontvangen.size() < beginInhoud + lengte) {
        return;  // de inhoud is nog onderweg
    }

    // Er is genoeg gelezen om te antwoorden: luister niet meer naar deze socket en maak hem leeg.
    disconnect(socket, &QTcpSocket::readyRead, this, nullptr);
    socket->readAll();
    if (!geldig) {
        stuurFout(socket, "400 Bad Request", tr("Ongeldig verzoek"));
        return;
    }
    verzoek.inhoud = ontvangen.mid(beginInhoud, lengte);
    beantwoord(socket, verzoek);
}

void GastServer::beantwoord(QTcpSocket* socket, const Verzoek& verzoek) {
    if (verzoek.methode == "GET" && verzoek.pad == "/") {
        stuurBestand(socket, getPagina(), "text/html");
    } else if (verzoek.methode == "GET" && verzoek.pad == "/gast.js") {
        stuurBestand(socket, ":/web/gast.js", "text/javascript");
    } else if (verzoek.methode == "GET" && verzoek.pad == "/gast.css") {
        stuurBestand(socket, ":/web/gast.css", "text/css");
    } else if (verzoek.methode == "POST" && verzoek.pad == "/api/meedoen") {
        verwerkMeedoen(socket, verzoek);
    } else if (!verzoek.pad.startsWith("/api/")) {
        stuurFout(socket, "404 Not Found", tr("Deze pagina bestaat niet"));
    } else if (gastToken.isEmpty() || verzoek.token != gastToken) {
        // Alles hieronder is alleen voor de gast die met de juiste code meedoet.
        stuurFout(socket, "401 Unauthorized", tr("Je doet niet mee met dit spel"));
    } else {
        beantwoordGast(socket, verzoek);
    }
}

// Vereiste 48: 48. useful exception handling
// De browser van je vriend toont alleen wat mag, maar iemand kan zelf een verzoek sturen met onzin of een valse zet. Het spel
// gooit dan Geweigerd, hoe diep in de code dat ook ontdekt wordt. Hier vangen we dat op één plek op en sturen we de reden terug
// naar de site. Het spel op jouw pc loopt gewoon verder.
void GastServer::beantwoordGast(QTcpSocket* socket, const Verzoek& verzoek) {
    laatsteTeken.start();
    meldGast();
    try {
        if (verzoek.methode == "POST") {
            const QString actie = QString::fromUtf8(verzoek.pad.mid(5));  // zonder "/api/"
            verwerkActie(actie, QJsonDocument::fromJson(verzoek.inhoud).object());
        } else if (verzoek.pad != "/api/toestand") {
            throw Geweigerd(Geweigerd::Soort::Onbekend, tr("Deze actie bestaat niet"));
        }
        QJsonObject toestand = getToestand();
        toestand["naam"] = gastNaam;
        stuurJson(socket, "200 OK", toestand);
    } catch (const Geweigerd& fout) {
        const QByteArray status = fout.getSoort() == Geweigerd::Soort::Fout     ? "400 Bad Request"
                                  : fout.getSoort() == Geweigerd::Soort::NuNiet ? "409 Conflict"
                                                                                : "404 Not Found";
        stuurFout(socket, status, QString::fromUtf8(fout.what()));
    }
}

void GastServer::stuurBestand(QTcpSocket* socket, const QString& bestand, const QByteArray& soort) {
    // De website zit als Qt-resource in het programma zelf, dus er moeten geen losse bestanden naast de .exe staan.
    QFile pagina(bestand);
    if (!pagina.open(QIODevice::ReadOnly)) {
        stuurFout(socket, "500 Internal Server Error", tr("De pagina ontbreekt in het programma"));
        return;
    }
    stuur(socket, "200 OK", soort, pagina.readAll());
}

void GastServer::verwerkMeedoen(QTcpSocket* socket, const Verzoek& verzoek) {
    const QJsonObject gegevens = QJsonDocument::fromJson(verzoek.inhoud).object();
    const QString naam = gegevens["naam"].toString().simplified().left(MAX_NAAM);
    if (gegevens["code"].toString().trimmed().toUpper() != code) {
        stuurFout(socket, "403 Forbidden", tr("Deze code klopt niet"));
    } else if (naam.isEmpty()) {
        stuurFout(socket, "400 Bad Request", tr("Vul je naam in"));
    } else if (isGastAanwezig()) {
        stuurFout(socket, "409 Conflict", tr("Er doet al iemand mee"));
    } else {
        gastNaam = naam;
        gastToken = willekeurigeTekst(32).toLatin1();
        laatsteTeken.start();
        gastGemeld = false;
        stuurJson(socket, "200 OK", {{"token", QString::fromLatin1(gastToken)}});
        meldGast();
    }
}

void GastServer::meldGast() {
    if (!gastGemeld) {
        gastGemeld = true;
        emit gastVerbonden(gastNaam);
    }
}

void GastServer::controleerGast() {
    if (gastGemeld && !isGastAanwezig()) {
        gastGemeld = false;
        emit gastWeg(gastNaam);
    }
}

bool GastServer::isGastAanwezig() const {
    // De pagina vraagt elke seconde naar de toestand. Blijft dat lang uit, dan is de gast weg en mag er iemand
    // (of hijzelf opnieuw) zijn plaats innemen.
    return !gastToken.isEmpty() && laatsteTeken.isValid() && !laatsteTeken.hasExpired(MAX_STILTE);
}

QString GastServer::willekeurigeTekst(int lengte) {
    static const QString tekens = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";  // zonder I, O, 0 en 1: die lijken op elkaar
    QString tekst;
    for (int i = 0; i < lengte; ++i) {
        tekst += tekens[QRandomGenerator::system()->bounded(static_cast<int>(tekens.size()))];
    }
    return tekst;
}

void GastServer::stuurJson(QTcpSocket* socket, const QByteArray& status, const QJsonObject& object) {
    stuur(socket, status, "application/json", QJsonDocument(object).toJson(QJsonDocument::Compact));
}

void GastServer::stuurFout(QTcpSocket* socket, const QByteArray& status, const QString& reden) {
    stuurJson(socket, status, {{"fout", reden}});
}

void GastServer::stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort,
                      const QByteArray& inhoud) {
    socket->write("HTTP/1.1 " + status +
                  "\r\nContent-Type: " + soort + "; charset=utf-8"
                  "\r\nContent-Length: " + QByteArray::number(inhoud.size()) +
                  "\r\nCache-Control: no-store"
                  "\r\nConnection: close\r\n\r\n");
    socket->write(inhoud);
    socket->disconnectFromHost();  // sluit pas nadat alles verstuurd is
}

}  // namespace gamecenter
