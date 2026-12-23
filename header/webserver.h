#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpServer>

class QTcpSocket;

namespace zeeslag::netwerk {

/// Kleine webserver in het spel zelf. Een vriend opent de pagina in zijn browser en hoeft niets te installeren.
/// De browser haalt eerst de pagina op ("GET /") en praat daarna met het spel via korte JSON-berichten:
///   POST /api/meedoen   {"naam": "...", "code": "..."}  ->  {"token": "..."}
///   GET  /api/toestand  (met het token in de header)    ->  {"naam": "..."}
class WebServer : public QObject {
    Q_OBJECT

public:
    explicit WebServer(QObject* parent = nullptr);

    /// Begint te luisteren en kiest een nieuwe code. Is de gewenste poort bezet, dan kiest het systeem een vrije
    /// poort. Geeft false terug als geen enkele poort lukt.
    bool start(quint16 gewenstePoort = 8080);

    bool isActief() const { return server.isListening(); }
    quint16 getPoort() const { return server.serverPort(); }
    /// De code die je vriend moet intypen. Zo kan niet iedereen die de site vindt zomaar meedoen.
    const QString& getCode() const { return code; }

signals:
    void gastVerbonden(QString naam);

private:
    /// De onderdelen van een HTTP-verzoek die wij nodig hebben.
    struct Verzoek {
        QByteArray methode;
        QByteArray pad;
        QByteArray token;
        QByteArray inhoud;
    };

    void ontvangVerbinding();
    void leesVerzoek(QTcpSocket* socket);
    void beantwoord(QTcpSocket* socket, const Verzoek& verzoek);
    void stuurPagina(QTcpSocket* socket);
    void verwerkMeedoen(QTcpSocket* socket, const Verzoek& verzoek);
    void stuurToestand(QTcpSocket* socket);
    void stuurJson(QTcpSocket* socket, const QByteArray& status, const QJsonObject& object);
    void stuurFout(QTcpSocket* socket, const QByteArray& status, const QString& reden);
    void stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort, const QByteArray& inhoud);

    bool isGastAanwezig() const;
    static QString willekeurigeTekst(int lengte);

    static constexpr qint64 MAX_VERZOEK = 8192;    // bytes; een echte browser blijft hier ruim onder
    static constexpr int MAX_WACHTTIJD = 10000;    // milliseconden om een verzoek volledig te sturen
    static constexpr int MAX_STILTE = 15000;       // milliseconden zonder teken: de gast is weg
    static constexpr int MAX_NAAM = 20;            // tekens

    QTcpServer server;
    QString code;
    QString gastNaam;
    QByteArray gastToken;          // geheim dat alleen de browser van de gast kent
    QElapsedTimer laatsteTeken;    // sinds het laatste verzoek van de gast
};

}  // namespace zeeslag::netwerk
