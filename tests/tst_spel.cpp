// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests controleren wat er gebeurt als twee mensen samen spelen: wie mag schieten, wie wint, en wat de website van
// je vriend wel en niet mag. poortBezet() is geschreven voor issue #1 en bewaakt dat die bug niet terugkomt.

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>
#include <random>

#include "mensspeler.h"
#include "spel.h"
#include "webserver.h"

using zeeslag::Spel;
using zeeslag::logica::Bord;
using zeeslag::logica::Coordinaat;
using zeeslag::netwerk::WebServer;
using zeeslag::spelers::MensSpeler;

class TestSpel : public QObject {
    Q_OBJECT

private:
    static std::unique_ptr<MensSpeler> speler(const std::string& naam) {
        std::mt19937 rng(7);
        auto mens = std::make_unique<MensSpeler>(naam);
        mens->getBord().plaatsWillekeurig(rng);
        return mens;
    }

    /// Zoekt een vak dat nog niet beschoten is en waar wel (of juist geen) schip ligt.
    static Coordinaat zoekVak(const Bord& bord, bool metSchip) {
        std::vector<Coordinaat> vrij;
        bord.vulVrijeVakken(vrij);
        for (const Coordinaat& vak : vrij) {
            if ((bord.schipOp(vak) != nullptr) == metSchip) {
                return vak;
            }
        }
        throw std::logic_error("Geen geschikt vak gevonden");
    }

    /// Stuurt een verzoek naar de webserver zoals een browser dat doet, en geeft het volledige antwoord terug.
    static QByteArray vraag(const WebServer& server, const QByteArray& methode, const QByteArray& pad,
                            const QJsonObject& gegevens = {}, const QByteArray& token = {}) {
        const QByteArray inhoud = QJsonDocument(gegevens).toJson();
        QTcpSocket socket;
        QByteArray antwoord;
        connect(&socket, &QTcpSocket::readyRead, &socket, [&] { antwoord += socket.readAll(); });
        socket.connectToHost(QHostAddress::LocalHost, server.getPoort());
        socket.write(methode + " " + pad + " HTTP/1.1\r\nX-Token: " + token +
                     "\r\nContent-Length: " + QByteArray::number(inhoud.size()) + "\r\n\r\n" + inhoud);
        QSignalSpy klaar(&socket, &QTcpSocket::disconnected);
        klaar.wait(3000);
        return antwoord;
    }

    static QJsonObject leesJson(const QByteArray& antwoord) {
        return QJsonDocument::fromJson(antwoord.mid(antwoord.indexOf("\r\n\r\n") + 4)).object();
    }

    /// Laat Lotte meedoen. Geeft haar token terug, of een lege tekst als ze geweigerd wordt.
    static QByteArray doeMee(const WebServer& server) {
        return leesJson(vraag(server, "POST", "/api/meedoen", {{"naam", "Lotte"}, {"code", server.getCode()}}))["token"]
            .toString()
            .toLatin1();
    }

private slots:
    // --- Spel ---------------------------------------------------------------------------------------------------
    void startenZonderVlootGooit() {
        Spel spel(std::make_unique<MensSpeler>("Jij"), speler("Lotte"));
        QVERIFY_THROWS_EXCEPTION(std::logic_error, spel.start());
        QVERIFY(!spel.isGestart());
    }

    void alleenOpEigenBeurtSchieten() {
        Spel spel(speler("Jij"), speler("Lotte"));
        const Coordinaat a1 = Coordinaat::vanTekst("A1");
        QVERIFY(!spel.schietAls(0, a1));  // het spel is nog niet gestart
        spel.start();
        QVERIFY(!spel.schietAls(1, a1));
        QVERIFY(spel.schietAls(0, a1));
        QCOMPARE(spel.getBeurt(), 1);
        QVERIFY(!spel.schietAls(0, Coordinaat::vanTekst("A2")));
        QVERIFY(!spel.getSpeler(1).getBord().isBeschoten(Coordinaat::vanTekst("A2")));
    }

    void dubbelSchotKostGeenBeurt() {
        Spel spel(speler("Jij"), speler("Lotte"));
        spel.start();
        QVERIFY(spel.schietAls(0, Coordinaat::vanTekst("A1")));
        QVERIFY(spel.schietAls(1, Coordinaat::vanTekst("A1")));
        QSignalSpy melding(&spel, &Spel::melding);
        QVERIFY(!spel.schietAls(0, Coordinaat::vanTekst("A1")));
        QCOMPARE(melding.count(), 1);
        QCOMPARE(spel.getBeurt(), 0);
    }

    void winnaarIsWieAllesLaatZinken() {
        Spel spel(speler("Jij"), speler("Lotte"));
        QSignalSpy gedaan(&spel, &Spel::spelGedaan);
        spel.start();
        while (!spel.isGedaan()) {
            QVERIFY(spel.schietAls(0, zoekVak(spel.getSpeler(1).getBord(), false)));
            QVERIFY(spel.schietAls(1, zoekVak(spel.getSpeler(0).getBord(), true)));
        }
        QCOMPARE(gedaan.count(), 1);
        QCOMPARE(gedaan.first().first().toInt(), 1);
    }

    // --- WebServer ----------------------------------------------------------------------------------------------
    void poortBezet() {
        QTcpServer anderProgramma;
        QVERIFY(anderProgramma.listen(QHostAddress::AnyIPv4, 0));
        WebServer server;
        QVERIFY(server.start(anderProgramma.serverPort()));
        QVERIFY(server.getPoort() != anderProgramma.serverPort());
        QVERIFY(vraag(server, "GET", "/").startsWith("HTTP/1.1 "));
    }

    void alleenMetDeJuisteCode() {
        WebServer server;
        QVERIFY(server.start());
        QVERIFY(vraag(server, "POST", "/api/meedoen", {{"naam", "Lotte"}, {"code", "FOUT"}}).startsWith("HTTP/1.1 403"));
        QVERIFY(vraag(server, "GET", "/api/toestand").startsWith("HTTP/1.1 401"));
        QCOMPARE(doeMee(server).size(), 32);
        QCOMPARE(server.getGastNaam(), QString("Lotte"));
        QVERIFY(doeMee(server).isEmpty());  // er is maar plaats voor één gast
    }

    void ongeldigeVlootWordtGeweigerd() {
        Spel spel(speler("Jij"), std::make_unique<MensSpeler>("Lotte"));
        WebServer server;
        QVERIFY(server.start());
        server.setSpel(&spel);
        const QByteArray token = doeMee(server);
        QJsonArray schepen;
        for (int i = 0; i < 5; ++i) {  // vijf keer op dezelfde plaats
            schepen.append(QJsonObject{{"rij", 0}, {"kolom", 0}, {"verticaal", false}});
        }
        QVERIFY(vraag(server, "POST", "/api/vloot", {{"schepen", schepen}}, token).startsWith("HTTP/1.1 400"));
        QVERIFY(spel.getSpeler(1).getBord().getSchepen().empty());
        QVERIFY(vraag(server, "POST", "/api/willekeurig", {}, token).startsWith("HTTP/1.1 200"));
        QVERIFY(spel.getSpeler(1).getBord().vlootCompleet());
    }

    void gastZietJouwSchepenNiet() {
        Spel spel(speler("Jij"), speler("Lotte"));
        WebServer server;
        QVERIFY(server.start());
        server.setSpel(&spel);
        const QByteArray token = doeMee(server);
        spel.start();
        const QJsonObject toestand = leesJson(vraag(server, "GET", "/api/toestand", {}, token));
        QCOMPARE(toestand["vijandBord"].toString(), QString(100, '.'));
        QCOMPARE(toestand["eigenBord"].toString().count('S'), 17);  // zijn eigen vloot ziet hij wel
    }
};

QTEST_GUILESS_MAIN(TestSpel)
#include "tst_spel.moc"
