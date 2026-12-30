#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTcpSocket>

#include "gastserver.h"

/// Doet zich voor als de browser van je vriend. Gebruikt door de tests van alle spellen met een website.
class Browser {
public:
    explicit Browser(const gamecenter::GastServer& server) : server(server), token() {}

    /// Stuurt een verzoek zoals een browser dat doet, en geeft het volledige antwoord terug.
    QByteArray vraag(const QByteArray& methode, const QByteArray& pad, const QJsonObject& gegevens = {}) const {
        const QByteArray inhoud = QJsonDocument(gegevens).toJson();
        QTcpSocket socket;
        QByteArray antwoord;
        QObject::connect(&socket, &QTcpSocket::readyRead, &socket, [&] { antwoord += socket.readAll(); });
        socket.connectToHost(QHostAddress::LocalHost, server.getPoort());
        socket.write(methode + " " + pad + " HTTP/1.1\r\nX-Token: " + token +
                     "\r\nContent-Length: " + QByteArray::number(inhoud.size()) + "\r\n\r\n" + inhoud);
        QSignalSpy klaar(&socket, &QTcpSocket::disconnected);
        klaar.wait(3000);
        return antwoord;
    }

    /// Doet mee met de juiste code. Geeft false terug als het spel dat weigert.
    bool doeMee(const QString& naam = "Lotte") {
        token = leesJson(vraag("POST", "/api/meedoen", {{"naam", naam}, {"code", server.getCode()}}))["token"]
                    .toString()
                    .toLatin1();
        return token.size() == 32;
    }

    QJsonObject toestand() const { return leesJson(vraag("GET", "/api/toestand")); }

    static QJsonObject leesJson(const QByteArray& antwoord) {
        return QJsonDocument::fromJson(antwoord.mid(antwoord.indexOf("\r\n\r\n") + 4)).object();
    }

private:
    const gamecenter::GastServer& server;
    QByteArray token;
};
