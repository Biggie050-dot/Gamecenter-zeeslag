#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTcpServer>
#include <QTimer>

#include "bord.h"
#include "spel.h"

class QTcpSocket;

namespace zeeslag::netwerk {

// Vereiste 60: 60. a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
// Het spel bevat een eigen webserver, zodat een vriend zonder installatie vanuit zijn browser of gsm kan meespelen. We
// lezen en schrijven zelf HTTP bovenop QTcpServer, laten alleen iemand met de juiste code binnen, controleren elke zet
// op deze pc en sturen de plaats van onze schepen nooit mee. De website zelf (web/index.html) is ook zelf gemaakt.
//
/// Kleine webserver in het spel zelf. Een vriend opent de pagina in zijn browser en hoeft niets te installeren.
/// De browser haalt eerst de pagina op ("GET /") en praat daarna met het spel via korte JSON-berichten:
///   POST /api/meedoen   {"naam": "...", "code": "..."}  ->  {"token": "..."}
/// Alles hieronder vraagt dat token in de header en geeft de toestand van het spel terug:
///   GET  /api/toestand
///   POST /api/vloot         {"schepen": [{"rij": 0, "kolom": 0, "verticaal": false}, ...]}
///   POST /api/willekeurig   zet de vloot op willekeurige plaatsen
///   POST /api/wis           haalt de vloot weer weg
///   POST /api/schot         {"vak": "B7"}
class WebServer : public QObject {
    Q_OBJECT

public:
    explicit WebServer(QObject* parent = nullptr);

    /// Begint te luisteren en kiest een nieuwe code. Is de gewenste poort bezet, dan proberen we de negen
    /// volgende, en daarna kiest het systeem een vrije poort. Geeft false terug als geen enkele poort lukt.
    bool start(quint16 gewenstePoort = 8080);

    bool isActief() const { return server.isListening(); }
    quint16 getPoort() const { return server.serverPort(); }
    /// De code die je vriend moet intypen. Zo kan niet iedereen die de site vindt zomaar meedoen.
    const QString& getCode() const { return code; }
    const QString& getGastNaam() const { return gastNaam; }
    bool isGastAanwezig() const;

    /// Het spel waaraan de gast meedoet, als speler 1. nullptr = er is nu geen spel voor hem.
    void setSpel(Spel* nieuwSpel);

    /// De link die je naar je vriend stuurt, met de code er al in. Werkt voor wie op hetzelfde netwerk zit.
    QString getLink() const;

signals:
    void gastVerbonden(QString naam);  // nieuw, of terug na een onderbreking
    void gastWeg(QString naam);
    void vlootGewijzigd();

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
    void verwerkVloot(QTcpSocket* socket, const Verzoek& verzoek);
    void verwerkSchot(QTcpSocket* socket, const Verzoek& verzoek);
    void bewaarSchot(int doelSpeler, const logica::Coordinaat& vak, logica::SchotResultaat resultaat);
    void meldGast();
    void controleerGast();
    void stuurToestand(QTcpSocket* socket);
    void stuurJson(QTcpSocket* socket, const QByteArray& status, const QJsonObject& object);
    void stuurFout(QTcpSocket* socket, const QByteArray& status, const QString& reden);
    void stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort, const QByteArray& inhoud);

    static logica::Bord leesVloot(const QJsonObject& gegevens);
    static QString bordAlsTekst(const logica::Bord& bord, bool toonSchepen);
    static QString willekeurigeTekst(int lengte);

    static constexpr qint64 MAX_VERZOEK = 8192;    // bytes; een echte browser blijft hier ruim onder
    static constexpr int MAX_WACHTTIJD = 10000;    // milliseconden om een verzoek volledig te sturen
    static constexpr int MAX_STILTE = 15000;       // milliseconden zonder teken: de gast is weg
    static constexpr int MAX_NAAM = 20;            // tekens

    QTcpServer server;
    QPointer<Spel> spel;           // wordt vanzelf nullptr als het spel verwijderd wordt
    QString code;
    QString gastNaam;
    QByteArray gastToken;          // geheim dat alleen de browser van de gast kent
    QElapsedTimer laatsteTeken;    // sinds het laatste verzoek van de gast
    bool gastGemeld;               // weet het venster dat de gast er is?
    QTimer gastTimer;              // kijkt elke seconde of de gast er nog is
    QJsonObject laatsteSchot;      // voor de melding op de site
};

}  // namespace zeeslag::netwerk
