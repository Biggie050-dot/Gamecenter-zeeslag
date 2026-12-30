#include "webserver.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QList>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QUdpSocket>
#include <random>

#include "fouten.h"

namespace zeeslag::netwerk {

WebServer::WebServer(QObject* parent)
    : QObject(parent), server(), spel(), code(), gastNaam(), gastToken(), laatsteTeken(), gastGemeld(false), gastTimer(), laatsteSchot() {
    connect(&server, &QTcpServer::newConnection, this, &WebServer::ontvangVerbinding);
    connect(&gastTimer, &QTimer::timeout, this, &WebServer::controleerGast);
    gastTimer.start(1000);
}

bool WebServer::start(quint16 gewenstePoort) {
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

void WebServer::setSpel(Spel* nieuwSpel) {
    if (spel != nullptr) {
        disconnect(spel, nullptr, this, nullptr);
    }
    spel = nieuwSpel;
    laatsteSchot = {};
    if (spel != nullptr) {
        connect(spel, &Spel::schotGelost, this, &WebServer::bewaarSchot);
    }
}

QString WebServer::getLink() const {
    // Een pc heeft vaak meerdere adressen (wifi, kabel, virtuele netwerken). Door een UDP-socket te "verbinden" kiest
    // het systeem het adres dat naar buiten gaat. Er wordt niets verstuurd: 192.0.2.1 is een testadres.
    QUdpSocket socket;
    socket.connectToHost("192.0.2.1", 9);
    const bool gevonden = socket.waitForConnected(1000) && !socket.localAddress().isNull();
    const QString adres = gevonden ? socket.localAddress().toString() : QString("localhost");
    return QString("http://%1:%2/?code=%3").arg(adres).arg(getPoort()).arg(code);
}

void WebServer::ontvangVerbinding() {
    while (QTcpSocket* socket = server.nextPendingConnection()) {
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { leesVerzoek(socket); });
        // Wie verbindt maar niets stuurt, mag geen verbinding bezet houden.
        QTimer::singleShot(MAX_WACHTTIJD, socket, [socket] { socket->abort(); });
    }
}

void WebServer::leesVerzoek(QTcpSocket* socket) {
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

void WebServer::beantwoord(QTcpSocket* socket, const Verzoek& verzoek) {
    if (verzoek.methode == "GET" && verzoek.pad == "/") {
        stuurPagina(socket);
    } else if (verzoek.methode == "POST" && verzoek.pad == "/api/meedoen") {
        verwerkMeedoen(socket, verzoek);
    } else if (!verzoek.pad.startsWith("/api/")) {
        stuurFout(socket, "404 Not Found", tr("Deze pagina bestaat niet"));
    } else if (gastToken.isEmpty() || verzoek.token != gastToken) {
        // Alles hieronder is alleen voor de gast die met de juiste code meedoet.
        stuurFout(socket, "401 Unauthorized", tr("Je doet niet mee met dit spel"));
    } else {
        laatsteTeken.start();
        meldGast();
        if (verzoek.methode == "GET" && verzoek.pad == "/api/toestand") {
            stuurToestand(socket);
        } else if (verzoek.methode == "POST" && (verzoek.pad == "/api/vloot" || verzoek.pad == "/api/willekeurig" ||
                                                 verzoek.pad == "/api/wis")) {
            verwerkVloot(socket, verzoek);
        } else if (verzoek.methode == "POST" && verzoek.pad == "/api/schot") {
            verwerkSchot(socket, verzoek);
        } else {
            stuurFout(socket, "404 Not Found", tr("Deze actie bestaat niet"));
        }
    }
}

void WebServer::stuurPagina(QTcpSocket* socket) {
    // De pagina zit als Qt-resource in het programma zelf, dus er moet geen los bestand naast de .exe staan.
    QFile pagina(":/web/index.html");
    if (!pagina.open(QIODevice::ReadOnly)) {
        stuurFout(socket, "500 Internal Server Error", tr("De pagina ontbreekt in het programma"));
        return;
    }
    stuur(socket, "200 OK", "text/html", pagina.readAll());
}

void WebServer::verwerkMeedoen(QTcpSocket* socket, const Verzoek& verzoek) {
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

void WebServer::meldGast() {
    if (!gastGemeld) {
        gastGemeld = true;
        emit gastVerbonden(gastNaam);
    }
}

void WebServer::controleerGast() {
    if (gastGemeld && !isGastAanwezig()) {
        gastGemeld = false;
        emit gastWeg(gastNaam);
    }
}

void WebServer::stuurToestand(QTcpSocket* socket) {
    QJsonObject toestand{{"naam", gastNaam}};
    if (spel == nullptr) {
        toestand["fase"] = "wachten";
        stuurJson(socket, "200 OK", toestand);
        return;
    }

    const logica::Bord& eigenBord = spel->getSpeler(1).getBord();
    if (spel->isGestart()) {
        // Alleen wat de gast mag weten: van jouw bord ziet hij zijn eigen schoten, niet waar je schepen liggen.
        toestand["fase"] = spel->isGedaan() ? "gedaan" : "spelen";
        toestand["jouwBeurt"] = !spel->isGedaan() && spel->getBeurt() == 1;
        toestand["gewonnen"] = spel->isGedaan() && spel->getBeurt() == 1;  // wie wint, was als laatste aan de beurt
        toestand["vijandBord"] = bordAlsTekst(spel->getSpeler(0).getBord(), false);
        toestand["laatsteSchot"] = laatsteSchot;
    } else {
        toestand["fase"] = eigenBord.vlootCompleet() ? "klaar" : "plaatsen";
    }
    toestand["eigenBord"] = bordAlsTekst(eigenBord, true);
    QJsonArray vloot;
    for (const logica::Schip& schip : logica::Schip::standaardVloot()) {
        vloot.append(QJsonObject{{"naam", QString::fromStdString(schip.getNaam())}, {"lengte", schip.getLengte()}});
    }
    toestand["vloot"] = vloot;
    stuurJson(socket, "200 OK", toestand);
}

void WebServer::verwerkVloot(QTcpSocket* socket, const Verzoek& verzoek) {
    if (spel == nullptr || spel->isGestart()) {
        stuurFout(socket, "409 Conflict", tr("Je kunt nu geen schepen plaatsen"));
        return;
    }
    // Werk op een nieuw bord en neem het pas over als alles klopt: een ongeldige vloot verandert dan niets.
    logica::Bord nieuwBord;
    if (verzoek.pad == "/api/willekeurig") {
        std::mt19937 rng(std::random_device{}());
        nieuwBord.plaatsWillekeurig(rng);
    } else if (verzoek.pad == "/api/vloot") {
        // Vereiste 48: 48. useful exception handling
        // De browser van je vriend controleert de plaatsing al, maar iemand kan zelf een verzoek sturen met schepen
        // die overlappen. Bord en Schip gooien dan een exception. Wij sturen de reden terug naar de site, en het
        // spel op jouw pc loopt gewoon verder.
        try {
            nieuwBord = leesVloot(QJsonDocument::fromJson(verzoek.inhoud).object());
        } catch (const std::exception& fout) {
            stuurFout(socket, "400 Bad Request", QString::fromStdString(fout.what()));
            return;
        }
    }
    spel->getSpeler(1).getBord() = nieuwBord;
    stuurToestand(socket);
    emit vlootGewijzigd();
}

void WebServer::verwerkSchot(QTcpSocket* socket, const Verzoek& verzoek) {
    if (spel == nullptr || !spel->isBeurtVanMens() || spel->getBeurt() != 1) {
        stuurFout(socket, "409 Conflict", tr("Je bent nu niet aan de beurt"));
        return;
    }
    const QString vak = QJsonDocument::fromJson(verzoek.inhoud).object()["vak"].toString();
    try {
        if (!spel->schietAls(1, logica::Coordinaat::vanTekst(vak.toStdString()))) {
            stuurFout(socket, "409 Conflict", tr("Op dit vak heb je al geschoten"));
            return;
        }
    } catch (const std::invalid_argument& fout) {
        stuurFout(socket, "400 Bad Request", QString::fromStdString(fout.what()));
        return;
    }
    stuurToestand(socket);
}

void WebServer::bewaarSchot(int doelSpeler, const logica::Coordinaat& vak, logica::SchotResultaat resultaat) {
    laatsteSchot = {{"vanJou", doelSpeler == 0}, {"vak", QString::fromStdString(vak.naam())}};
    switch (resultaat) {
    case logica::SchotResultaat::Mis:
        laatsteSchot["resultaat"] = "mis";
        break;
    case logica::SchotResultaat::Raak:
        laatsteSchot["resultaat"] = "raak";
        break;
    case logica::SchotResultaat::Gezonken:
        laatsteSchot["resultaat"] = "gezonken";
        laatsteSchot["schip"] = QString::fromStdString(spel->getSpeler(doelSpeler).getBord().schipOp(vak)->getNaam());
        break;
    }
}

logica::Bord WebServer::leesVloot(const QJsonObject& gegevens) {
    const QJsonArray plaatsen = gegevens["schepen"].toArray();
    std::vector<logica::Schip> vloot = logica::Schip::standaardVloot();
    if (plaatsen.size() != static_cast<qsizetype>(vloot.size())) {
        throw logica::OngeldigePlaatsing("De vloot is niet compleet");
    }
    logica::Bord bord;
    qsizetype nummer = 0;
    for (logica::Schip& schip : vloot) {
        const QJsonObject plaats = plaatsen[nummer++].toObject();
        const logica::Coordinaat begin(plaats["rij"].toInt(-1), plaats["kolom"].toInt(-1));
        schip.plaats(begin, plaats["verticaal"].toBool() ? logica::Richting::Verticaal : logica::Richting::Horizontaal);
        bord.plaatsSchip(schip);
    }
    return bord;
}

QString WebServer::bordAlsTekst(const logica::Bord& bord, bool toonSchepen) {
    // Eén letter per vak, rij na rij: . = water, S = schip, m = mis, r = raak, g = gezonken.
    QString tekst;
    for (int rij = 0; rij < logica::Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < logica::Coordinaat::GROOTTE; ++kolom) {
            const logica::Coordinaat c(rij, kolom);
            switch (bord.getVak(c)) {
            case logica::Vak::Water:
                tekst += '.';
                break;
            case logica::Vak::Schip:
                tekst += toonSchepen ? 'S' : '.';
                break;
            case logica::Vak::Mis:
                tekst += 'm';
                break;
            case logica::Vak::Raak:
                tekst += bord.schipOp(c)->isGezonken() ? 'g' : 'r';
                break;
            }
        }
    }
    return tekst;
}

bool WebServer::isGastAanwezig() const {
    // De pagina vraagt elke seconde naar de toestand. Blijft dat lang uit, dan is de gast weg en mag er iemand
    // (of hijzelf opnieuw) zijn plaats innemen.
    return !gastToken.isEmpty() && laatsteTeken.isValid() && !laatsteTeken.hasExpired(MAX_STILTE);
}

QString WebServer::willekeurigeTekst(int lengte) {
    static const QString tekens = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";  // zonder I, O, 0 en 1: die lijken op elkaar
    QString tekst;
    for (int i = 0; i < lengte; ++i) {
        tekst += tekens[QRandomGenerator::system()->bounded(static_cast<int>(tekens.size()))];
    }
    return tekst;
}

void WebServer::stuurJson(QTcpSocket* socket, const QByteArray& status, const QJsonObject& object) {
    stuur(socket, status, "application/json", QJsonDocument(object).toJson(QJsonDocument::Compact));
}

void WebServer::stuurFout(QTcpSocket* socket, const QByteArray& status, const QString& reden) {
    stuurJson(socket, status, {{"fout", reden}});
}

void WebServer::stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort,
                      const QByteArray& inhoud) {
    socket->write("HTTP/1.1 " + status +
                  "\r\nContent-Type: " + soort + "; charset=utf-8"
                  "\r\nContent-Length: " + QByteArray::number(inhoud.size()) +
                  "\r\nCache-Control: no-store"
                  "\r\nConnection: close\r\n\r\n");
    socket->write(inhoud);
    socket->disconnectFromHost();  // sluit pas nadat alles verstuurd is
}

}  // namespace zeeslag::netwerk
