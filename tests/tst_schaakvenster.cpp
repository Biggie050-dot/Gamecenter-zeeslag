// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests bedienen het startscherm en het schaakbord zoals een speler: ze klikken op de plaats op het scherm waar een veld
// of een stuk getekend staat, en kijken of het juiste gebeurt.

#include <QAction>
#include <QJsonArray>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QtTest>

#include "browser.h"
#include "hoofdvenster.h"
#include "schaakbord3d.h"
#include "schaakserver.h"
#include "schaakvenster.h"
#include "startvenster.h"

using namespace schaken;
using gamecenter::StartVenster;

class TestSchaakVenster : public QObject {
    Q_OBJECT

private:
    static void klik(SchaakBord3D& bord, const std::string& veld) {
        QTest::mouseClick(&bord, Qt::LeftButton, {}, bord.plaatsOpScherm(Veld::vanTekst(veld)).toPoint());
    }

    static SchaakBord3D& bordVan(SchaakVenster& venster) {
        auto* bord = venster.findChild<SchaakBord3D*>();
        bord->resize(800, 600);
        return *bord;
    }

    static void menu(SchaakVenster& venster, const QString& tekst) {
        for (QAction* actie : venster.menuBar()->actions().first()->menu()->actions()) {
            if (actie->text().remove('&') == tekst) {
                actie->trigger();
                return;
            }
        }
        QFAIL(qPrintable("Menukeuze niet gevonden: " + tekst));
    }

    static std::size_t aantalZetten(const SchaakVenster& venster) { return venster.getPartij().getZetten().size(); }

    /// Start een spel tegen een vriend en sluit het venster met de link.
    static SchaakServer& startMetVriend(SchaakVenster& venster) {
        QTimer::singleShot(50, &venster, [] {
            if (auto* link = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                link->reject();
            }
        });
        menu(venster, "Nieuw spel: tegen een vriend");
        return *venster.findChild<SchaakServer*>();
    }

    static QByteArray speel(const Browser& browser, const char* van, const char* naar, const char* promotie = "") {
        return browser.vraag("POST", "/api/zet", {{"van", van}, {"naar", naar}, {"promotie", promotie}});
    }

private slots:
    void elkVeldIsAanklikbaar_data() {
        QTest::addColumn<bool>("gedraaid");
        QTest::newRow("wit onderaan") << false;
        QTest::newRow("zwart onderaan") << true;
    }

    void elkVeldIsAanklikbaar() {
        QFETCH(bool, gedraaid);
        SchaakBord3D bord;
        bord.resize(800, 600);
        bord.setZwartOnderaan(gedraaid);
        bord.setStelling(Stelling::vanFen("k7/8/8/8/8/8/8/7K w - - 0 1"));
        QSignalSpy geklikt(&bord, &SchaakBord3D::veldGeklikt);
        for (int i = 0; i < 64; ++i) {
            const Veld veld{i % 8, i / 8};
            klik(bord, veld.naam());
            QCOMPARE(geklikt.count(), i + 1);
            QCOMPARE(geklikt.last().first().value<Veld>().naam(), veld.naam());
        }
        const bool witOnderaan = bord.plaatsOpScherm({0, 0}).y() > bord.plaatsOpScherm({0, 7}).y();
        QCOMPARE(witOnderaan, !gedraaid);
    }

    void klikOpDeTopVanEenStuk() {
        // De kroon van de koning op e1 steekt op het scherm boven e2 uit, maar je klikt toch op de koning.
        SchaakBord3D bord;
        bord.resize(800, 600);
        bord.setStelling(Stelling::vanFen("k7/8/8/8/8/8/8/4K3 w - - 0 1"));
        QSignalSpy geklikt(&bord, &SchaakBord3D::veldGeklikt);
        QTest::mouseClick(&bord, Qt::LeftButton, {}, bord.plaatsOpScherm(Veld::vanTekst("e1"), 1.1F).toPoint());
        QCOMPARE(geklikt.last().first().value<Veld>().naam(), std::string("e1"));
    }

    void zettenMetTweeKlikken() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        klik(bord, "e2");
        klik(bord, "e4");
        QCOMPARE(venster.getPartij().getZetten().size(), std::size_t(1));
        QCOMPARE(venster.getPartij().getStelling().getStuk(Veld::vanTekst("e4")).soort, Soort::Pion);
        QCOMPARE(venster.getPartij().getStelling().getBeurt(), Kleur::Zwart);
    }

    void verkeerdeKlikkenDoenNiets() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        klik(bord, "e7");  // zwart is nog niet aan zet
        klik(bord, "e5");
        klik(bord, "e2");
        klik(bord, "e5");  // te ver voor een pion
        QVERIFY(venster.getPartij().getZetten().empty());
        klik(bord, "e2");
        klik(bord, "g1");  // toch liever het paard
        klik(bord, "f3");
        QCOMPARE(venster.getPartij().getStelling().getStuk(Veld::vanTekst("f3")).soort, Soort::Paard);
    }

    void nieuwSpel() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        klik(bord, "e2");
        klik(bord, "e4");
        menu(venster, "Nieuw spel: makkelijk");
        QCOMPARE(venster.getPartij().getStelling().fen(), Stelling().fen());
    }

    void computerSpeeltTerug_data() {
        QTest::addColumn<QString>("keuze");
        QTest::newRow("makkelijk") << "Nieuw spel: makkelijk";
        QTest::newRow("moeilijk") << "Nieuw spel: moeilijk";
    }

    void computerSpeeltTerug() {
        QFETCH(QString, keuze);
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        menu(venster, keuze);
        klik(bord, "e2");
        klik(bord, "e4");
        klik(bord, "e7");  // de computer is aan zet, dus jij mag zijn stukken niet verplaatsen
        klik(bord, "e5");
        QCOMPARE(aantalZetten(venster), std::size_t(1));
        QTRY_COMPARE_WITH_TIMEOUT(aantalZetten(venster), std::size_t(2), 10000);
        klik(bord, "d2");
        klik(bord, "d3");
        QCOMPARE(aantalZetten(venster), std::size_t(3));  // en jij bent weer aan zet
    }

    void nieuwSpelTerwijlComputerDenkt() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        for (int wachten : {0, 450}) {  // voor hij begint te denken, en terwijl hij bezig is
            menu(venster, "Nieuw spel: moeilijk");
            klik(bord, "e2");
            klik(bord, "e4");
            QTest::qWait(wachten);
            menu(venster, "Nieuw spel: moeilijk");
            QTest::qWait(1200);
            QCOMPARE(aantalZetten(venster), std::size_t(0));  // de oude zet mag niet meer op het nieuwe bord komen
        }
    }

    void metTweeSpeeltDeComputerNiet() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        menu(venster, "Nieuw spel: met twee op deze pc");
        klik(bord, "e2");
        klik(bord, "e4");
        QTest::qWait(1000);
        QCOMPARE(aantalZetten(venster), std::size_t(1));
        klik(bord, "e7");
        klik(bord, "e5");
        QCOMPARE(aantalZetten(venster), std::size_t(2));
    }

    void vriendSpeeltMeeViaDeWebsite() {
        SchaakVenster venster;
        SchaakBord3D& bord = bordVan(venster);
        Browser lotte(startMetVriend(venster));
        QVERIFY(lotte.doeMee());
        QCOMPARE(lotte.toestand()["fase"].toString(), QString("spelen"));
        QVERIFY(!lotte.toestand()["jouwBeurt"].toBool());
        QVERIFY(speel(lotte, "e7", "e5").startsWith("HTTP/1.1 409"));  // wit begint

        klik(bord, "e2");
        klik(bord, "e4");
        klik(bord, "e7");  // jij mag zijn stukken niet verplaatsen
        klik(bord, "e5");
        QCOMPARE(aantalZetten(venster), std::size_t(1));
        const QJsonObject toestand = lotte.toestand();
        QVERIFY(toestand["jouwBeurt"].toBool());
        QCOMPARE(toestand["zetten"].toArray().size(), 20);
        QCOMPARE(toestand["stukken"].toString(),
                 QString("rnbqkbnrpppppppp....................P...........PPPP.PPPRNBQKBNR"));

        QVERIFY(speel(lotte, "e7", "e4").startsWith("HTTP/1.1 400"));  // die zet bestaat niet
        QVERIFY(speel(lotte, "d2", "d4").startsWith("HTTP/1.1 400"));  // en dat stuk is niet van hem
        QVERIFY(speel(lotte, "z9", "e5").startsWith("HTTP/1.1 400"));
        QCOMPARE(aantalZetten(venster), std::size_t(1));
        QVERIFY(speel(lotte, "e7", "e5").startsWith("HTTP/1.1 200"));
        QCOMPARE(venster.getPartij().getStelling().getStuk(Veld::vanTekst("e5")).kleur, Kleur::Zwart);
    }

    void vriendKiestZijnPromotie() {
        SchaakPartij partij(Stelling::vanFen("k7/8/8/8/8/8/p7/7K b - - 0 1"));
        SchaakServer server;
        QVERIFY(server.start());
        server.setPartij(&partij);
        connect(&server, &SchaakServer::zetGekozen, this, [&partij](const Zet& zet) { partij.speel(zet); });
        Browser lotte(server);
        QVERIFY(lotte.doeMee());
        QVERIFY(speel(lotte, "a2", "a1").startsWith("HTTP/1.1 400"));  // hij moet kiezen
        QVERIFY(speel(lotte, "a2", "a1", "koning").startsWith("HTTP/1.1 400"));
        QVERIFY(speel(lotte, "a2", "a1", "dame").startsWith("HTTP/1.1 200"));
        QCOMPARE(partij.getStelling().getStuk(Veld::vanTekst("a1")).soort, Soort::Dame);
    }

    void vriendZietDeUitslag() {
        SchaakPartij partij;
        SchaakServer server;
        QVERIFY(server.start());
        server.setPartij(&partij);
        Browser lotte(server);
        QVERIFY(lotte.doeMee());
        for (const char* zet : {"f2f3", "e7e5", "g2g4", "d8h4"}) {
            partij.speel({Veld::vanTekst(std::string(zet, 2)), Veld::vanTekst(std::string(zet + 2, 2))});
        }
        QCOMPARE(lotte.toestand()["fase"].toString(), QString("gedaan"));
        QCOMPARE(lotte.toestand()["uitslag"].toString(), QString("gewonnen"));
        server.setPartij(nullptr);
        QCOMPARE(lotte.toestand()["fase"].toString(), QString("wachten"));
    }

    void vriendZietGeenSpelTegenDeComputer() {
        SchaakVenster venster;
        Browser lotte(startMetVriend(venster));
        QVERIFY(lotte.doeMee());
        menu(venster, "Nieuw spel: makkelijk");
        QCOMPARE(lotte.toestand()["fase"].toString(), QString("wachten"));
    }

    void startschermOpentElkSpel_data() {
        QTest::addColumn<QString>("knop");
        QTest::addColumn<QByteArray>("klasse");
        QTest::newRow("zeeslag") << "zeeslag" << QByteArray("zeeslag::gui::HoofdVenster");
        QTest::newRow("schaken") << "schaken" << QByteArray("schaken::SchaakVenster");
    }

    void startschermOpentElkSpel() {
        QFETCH(QString, knop);
        QFETCH(QByteArray, klasse);
        StartVenster start;
        start.show();
        start.findChild<QPushButton*>(knop)->click();
        QVERIFY(!start.isVisible());
        QPointer<QWidget> spel;
        for (QWidget* venster : QApplication::topLevelWidgets()) {
            if (venster->isVisible() && venster->metaObject()->className() == klasse) {
                spel = venster;
            }
        }
        QVERIFY(!spel.isNull());
        spel->close();
        QVERIFY(start.isVisible());  // je komt terug op het startscherm
        QTRY_VERIFY(spel.isNull());  // en het spel is echt opgeruimd
    }
};

QTEST_MAIN(TestSchaakVenster)
#include "tst_schaakvenster.moc"
