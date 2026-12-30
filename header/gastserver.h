#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTimer>
#include <stdexcept>

class QTcpSocket;

namespace gamecenter {

/// Het spel weigert wat de gast vraagt. De reden is voor hem bedoeld en verschijnt op de site.
class Geweigerd : public std::runtime_error {
public:
    enum class Soort { Fout, NuNiet, Onbekend };  // de vraag klopt niet, mag nu niet, of bestaat niet

    Geweigerd(Soort soort, const QString& reden) : std::runtime_error(reden.toStdString()), soort(soort) {}
    Soort getSoort() const { return soort; }

private:
    Soort soort;
};

// Vereiste 60: 60. a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
// Het Gamecenter bevat een eigen webserver, zodat een vriend zonder installatie vanuit zijn browser of gsm kan meespelen, zowel
// met Zeeslag als met schaken. We lezen en schrijven zelf HTTP bovenop QTcpServer, laten alleen iemand met de juiste code
// binnen en controleren elke zet op deze pc. De websites zelf (in de map web) zijn ook zelf gemaakt.
//
/// Kleine webserver in het spel zelf. Een vriend opent de pagina in zijn browser en hoeft niets te installeren.
/// De browser haalt eerst de pagina op ("GET /") en praat daarna met het spel via korte JSON-berichten:
///   POST /api/meedoen   {"naam": "...", "code": "..."}  ->  {"token": "..."}
/// Alles hieronder vraagt dat token in de header en geeft de toestand van het spel terug:
///   GET  /api/toestand
///   POST /api/<actie>   wat er kan, hangt af van het spel (zie de subklassen)
class GastServer : public QObject {
    Q_OBJECT

public:
    explicit GastServer(QObject* parent = nullptr);

    /// Begint te luisteren en kiest een nieuwe code. Is de gewenste poort bezet, dan proberen we de negen
    /// volgende, en daarna kiest het systeem een vrije poort. Geeft false terug als geen enkele poort lukt.
    bool start(quint16 gewenstePoort = 8080);

    bool isActief() const { return server.isListening(); }
    quint16 getPoort() const { return server.serverPort(); }
    /// De code die je vriend moet intypen. Zo kan niet iedereen die de site vindt zomaar meedoen.
    const QString& getCode() const { return code; }
    const QString& getGastNaam() const { return gastNaam; }
    bool isGastAanwezig() const;

    /// De link die je naar je vriend stuurt, met de code er al in. Werkt voor wie op hetzelfde netwerk zit.
    QString getLink() const;

signals:
    void gastVerbonden(QString naam);  // nieuw, of terug na een onderbreking
    void gastWeg(QString naam);

protected:
    /// Het bestand van de website in de Qt-resources.
    virtual QString getPagina() const = 0;
    /// Wat de gast op dit moment van het spel mag weten.
    virtual QJsonObject getToestand() const = 0;
    /// Voert uit wat de gast vraagt. Gooit Geweigerd als dat niet mag; er verandert dan niets.
    virtual void verwerkActie(const QString& actie, const QJsonObject& gegevens) = 0;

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
    void beantwoordGast(QTcpSocket* socket, const Verzoek& verzoek);
    void stuurBestand(QTcpSocket* socket, const QString& bestand, const QByteArray& soort);
    void verwerkMeedoen(QTcpSocket* socket, const Verzoek& verzoek);
    void meldGast();
    void controleerGast();
    void stuurJson(QTcpSocket* socket, const QByteArray& status, const QJsonObject& object);
    void stuurFout(QTcpSocket* socket, const QByteArray& status, const QString& reden);
    void stuur(QTcpSocket* socket, const QByteArray& status, const QByteArray& soort, const QByteArray& inhoud);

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
    bool gastGemeld;               // weet het venster dat de gast er is?
    QTimer gastTimer;              // kijkt elke seconde of de gast er nog is
};

}  // namespace gamecenter
