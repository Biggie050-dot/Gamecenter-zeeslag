#pragma once

#include <QByteArray>
#include <QObject>
#include <QTcpServer>

class QTcpSocket;

namespace zeeslag::netwerk {

/// Kleine webserver in het spel zelf. Een vriend opent de pagina in zijn browser en hoeft niets te installeren.
/// Elke browser stuurt een HTTP-verzoek ("GET / HTTP/1.1"); wij antwoorden met de pagina uit web/index.html.
class WebServer : public QObject {
    Q_OBJECT

public:
    explicit WebServer(QObject* parent = nullptr);

    /// Begint te luisteren. Is de gewenste poort bezet, dan kiest het systeem een vrije poort.
    /// Geeft false terug als geen enkele poort lukt.
    bool start(quint16 gewenstePoort = 8080);

    bool isActief() const { return server.isListening(); }
    quint16 getPoort() const { return server.serverPort(); }

private:
    void ontvangVerbinding();
    void leesVerzoek(QTcpSocket* socket);
    void beantwoord(QTcpSocket* socket, const QByteArray& methode, const QByteArray& pad);
    void stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort, const QByteArray& inhoud);

    static constexpr qint64 MAX_VERZOEK = 8192;    // bytes; een echte browser blijft hier ruim onder
    static constexpr int MAX_WACHTTIJD = 10000;    // milliseconden om een verzoek volledig te sturen

    QTcpServer server;
};

}  // namespace zeeslag::netwerk
