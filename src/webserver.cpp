#include "webserver.h"

#include <QFile>
#include <QList>
#include <QTcpSocket>
#include <QTimer>

namespace zeeslag::netwerk {

WebServer::WebServer(QObject* parent) : QObject(parent), server() {
    connect(&server, &QTcpServer::newConnection, this, &WebServer::ontvangVerbinding);
}

bool WebServer::start(quint16 gewenstePoort) {
    if (server.isListening()) {
        return true;
    }
    return server.listen(QHostAddress::Any, gewenstePoort) || server.listen(QHostAddress::Any, 0);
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
    // volgende readyRead zolang de lege regel die het einde aangeeft er nog niet is.
    const QByteArray ontvangen = socket->peek(MAX_VERZOEK);
    const bool compleet = ontvangen.contains("\r\n\r\n");
    if (!compleet && ontvangen.size() < MAX_VERZOEK) {
        return;
    }

    // Er is genoeg gelezen om te antwoorden: luister niet meer naar deze socket en maak hem leeg.
    disconnect(socket, &QTcpSocket::readyRead, this, nullptr);
    socket->readAll();

    // De eerste regel ziet eruit als "GET /pagina HTTP/1.1".
    const QList<QByteArray> delen = ontvangen.left(ontvangen.indexOf("\r\n")).split(' ');
    if (!compleet || delen.size() != 3) {
        stuur(socket, "400 Bad Request", "text/plain", "Ongeldig verzoek");
        return;
    }
    const QByteArray pad = delen[1].split('?').first();  // alles na ? hoort niet bij de paginanaam
    beantwoord(socket, delen[0], pad);
}

void WebServer::beantwoord(QTcpSocket* socket, const QByteArray& methode, const QByteArray& pad) {
    if (pad != "/") {
        stuur(socket, "404 Not Found", "text/plain", "Deze pagina bestaat niet");
        return;
    }
    if (methode != "GET") {
        stuur(socket, "405 Method Not Allowed", "text/plain", "Alleen GET is toegelaten");
        return;
    }
    // De pagina zit als Qt-resource in het programma zelf, dus er moet geen los bestand naast de .exe staan.
    QFile pagina(":/web/index.html");
    if (!pagina.open(QIODevice::ReadOnly)) {
        stuur(socket, "500 Internal Server Error", "text/plain", "De pagina ontbreekt in het programma");
        return;
    }
    stuur(socket, "200 OK", "text/html", pagina.readAll());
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
