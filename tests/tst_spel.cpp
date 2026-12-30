// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests controleren wat er gebeurt als twee mensen samen spelen: wie mag schieten, wie wint, en wat de website van
// je vriend wel en niet mag. poortBezet() is geschreven voor issue #1 en bewaakt dat die bug niet terugkomt.

#include <QJsonArray>
#include <QTcpServer>
#include <QtTest>
#include <random>

#include "browser.h"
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
        QVERIFY(Browser(server).vraag("GET", "/").startsWith("HTTP/1.1 "));
    }

    void alleenMetDeJuisteCode() {
        WebServer server;
        QVERIFY(server.start());
        Browser lotte(server);
        QVERIFY(lotte.vraag("POST", "/api/meedoen", {{"naam", "Lotte"}, {"code", "FOUT"}}).startsWith("HTTP/1.1 403"));
        QVERIFY(lotte.vraag("GET", "/api/toestand").startsWith("HTTP/1.1 401"));
        QVERIFY(lotte.doeMee());
        QCOMPARE(server.getGastNaam(), QString("Lotte"));
        QVERIFY(!Browser(server).doeMee("Bas"));  // er is maar plaats voor één gast
    }

    void ongeldigeVlootWordtGeweigerd() {
        Spel spel(speler("Jij"), std::make_unique<MensSpeler>("Lotte"));
        WebServer server;
        QVERIFY(server.start());
        server.setSpel(&spel);
        Browser lotte(server);
        QVERIFY(lotte.doeMee());
        QJsonArray schepen;
        for (int i = 0; i < 5; ++i) {  // vijf keer op dezelfde plaats
            schepen.append(QJsonObject{{"rij", 0}, {"kolom", 0}, {"verticaal", false}});
        }
        QVERIFY(lotte.vraag("POST", "/api/vloot", {{"schepen", schepen}}).startsWith("HTTP/1.1 400"));
        QVERIFY(spel.getSpeler(1).getBord().getSchepen().empty());
        QVERIFY(lotte.vraag("POST", "/api/willekeurig").startsWith("HTTP/1.1 200"));
        QVERIFY(spel.getSpeler(1).getBord().vlootCompleet());
    }

    void gastZietJouwSchepenNiet() {
        Spel spel(speler("Jij"), speler("Lotte"));
        WebServer server;
        QVERIFY(server.start());
        server.setSpel(&spel);
        Browser lotte(server);
        QVERIFY(lotte.doeMee());
        spel.start();
        const QJsonObject toestand = lotte.toestand();
        QCOMPARE(toestand["vijandBord"].toString(), QString(100, '.'));
        QCOMPARE(toestand["eigenBord"].toString().count('S'), 17);  // zijn eigen vloot ziet hij wel
    }
};

QTEST_GUILESS_MAIN(TestSpel)
#include "tst_spel.moc"
