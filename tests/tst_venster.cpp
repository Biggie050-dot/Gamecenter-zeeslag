// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests bedienen het echte venster: ze klikken op de knoppen en in het menu, zoals een speler dat doet. Ze controleren
// dat opslaan en laden alleen kan wanneer het zinvol is, en dat je na het laden meteen verder kunt spelen.

#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QStatusBar>
#include <QtTest>

#include "bordwidget.h"
#include "hoofdvenster.h"
#include "zee3d.h"

using zeeslag::Spel;
using zeeslag::gui::HoofdVenster;
using zeeslag::gui::Voorwerp;
using zeeslag::gui::Zee3D;
using zeeslag::gui::zichtbareVoorwerpen;
using zeeslag::logica::Bord;
using zeeslag::logica::Coordinaat;
using zeeslag::logica::Richting;
using zeeslag::logica::Schip;

class TestVenster : public QObject {
    Q_OBJECT

private:
    static QString opslagMap() {
        return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/Zeeslag";
    }

    static QAction* menu(const HoofdVenster& venster, const QString& tekst) {
        for (QAction* actie : venster.menuBar()->actions().first()->menu()->actions()) {
            if (actie->text().remove('&') == tekst) {
                return actie;
            }
        }
        qFatal("Menukeuze niet gevonden: %s", qPrintable(tekst));
        return nullptr;
    }

    static void klikKnop(const HoofdVenster& venster, const QString& tekst) {
        for (QPushButton* knop : venster.findChildren<QPushButton*>()) {
            if (knop->text() == tekst) {
                knop->click();
            }
        }
    }

    static void startSpel(const HoofdVenster& venster) {
        klikKnop(venster, "Willekeurig plaatsen");
        klikKnop(venster, "Start spel");
    }

    /// Het spel dat nu gespeeld wordt. Een vorig spel wacht nog op deleteLater(), dus we nemen het laatste.
    static Spel* spelVan(const HoofdVenster& venster) { return venster.findChildren<Spel*>().last(); }

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }  // blijf van je echte bewaarde spel af
    void init() { QDir(opslagMap()).removeRecursively(); }
    void cleanupTestCase() { QDir(opslagMap()).removeRecursively(); }

    void opslaanKanAlleenTijdensHetSpel() {
        HoofdVenster venster;
        QVERIFY(!menu(venster, "Spel opslaan")->isEnabled());
        startSpel(venster);
        QVERIFY(menu(venster, "Spel opslaan")->isEnabled());
        menu(venster, "Nieuw spel: makkelijk")->trigger();
        QVERIFY(!menu(venster, "Spel opslaan")->isEnabled());
    }

    void ladenKanAlleenAlsErIetsBewaardIs() {
        HoofdVenster venster;
        QVERIFY(!menu(venster, "Spel laden")->isEnabled());
        startSpel(venster);
        menu(venster, "Spel opslaan")->trigger();
        QVERIFY(menu(venster, "Spel laden")->isEnabled());
        QVERIFY(menu(HoofdVenster(), "Spel laden")->isEnabled());  // ook nadat je het programma opnieuw opent
    }

    void verderspelenNaLaden() {
        const Coordinaat c4 = Coordinaat::vanTekst("C4");
        {
            HoofdVenster venster;
            menu(venster, "Nieuw spel: moeilijk")->trigger();
            startSpel(venster);
            QVERIFY(spelVan(venster)->schietAls(0, c4));
            menu(venster, "Spel opslaan")->trigger();  // de computer is nu aan de beurt
        }
        HoofdVenster venster;
        menu(venster, "Spel laden")->trigger();
        Spel* spel = spelVan(venster);
        QVERIFY(spel->isGestart());
        QVERIFY(spel->getSpeler(1).getBord().isBeschoten(c4));
        bool moeilijk = false;
        for (const QLabel* label : venster.findChildren<QLabel*>()) {
            moeilijk = moeilijk || label->text().contains("(moeilijk)");
        }
        QVERIFY(moeilijk);
        QTRY_VERIFY_WITH_TIMEOUT(spel->isBeurtVanMens(), 3000);  // de computer schiet, daarna ben jij
        QVERIFY(spel->schietAls(0, Coordinaat::vanTekst("A1")));
    }

    void klikIn3DGeeftHetJuisteVak() {
        Zee3D zee;
        zee.resize(900, 480);
        QSignalSpy eigen(&zee, &Zee3D::eigenVakGeklikt);
        QSignalSpy vijand(&zee, &Zee3D::vijandVakGeklikt);
        for (int i = 0; i < Coordinaat::GROOTTE * Coordinaat::GROOTTE; ++i) {
            const Coordinaat vak(i / Coordinaat::GROOTTE, i % Coordinaat::GROOTTE);
            QTest::mouseClick(&zee, Qt::LeftButton, {}, zee.plaatsOpScherm(true, vak).toPoint());
            QTest::mouseClick(&zee, Qt::LeftButton, {}, zee.plaatsOpScherm(false, vak).toPoint());
            QCOMPARE(eigen.count(), i + 1);
            QCOMPARE(vijand.count(), i + 1);
            QCOMPARE(eigen.last().first().value<Coordinaat>().naam(), vak.naam());
            QCOMPARE(vijand.last().first().value<Coordinaat>().naam(), vak.naam());
        }
        QTest::mouseClick(&zee, Qt::LeftButton, {}, QPoint(3, 3));  // naast de borden
        QCOMPARE(eigen.count() + vijand.count(), 200);
    }

    void slepenIn3DSchietNiet() {
        Zee3D zee;
        zee.resize(900, 480);
        QSignalSpy vijand(&zee, &Zee3D::vijandVakGeklikt);
        const QPoint begin = zee.plaatsOpScherm(false, Coordinaat::vanTekst("E5")).toPoint();
        QTest::mousePress(&zee, Qt::LeftButton, {}, begin);
        QMouseEvent slepen(QEvent::MouseMove, begin + QPointF(40, 10), begin + QPointF(40, 10), Qt::NoButton,
                           Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&zee, &slepen);
        QTest::mouseRelease(&zee, Qt::LeftButton, {}, begin + QPoint(40, 10));
        QCOMPARE(vijand.count(), 0);  // slepen draait de camera
        QVERIFY(zee.plaatsOpScherm(false, Coordinaat::vanTekst("E5")).toPoint() != begin);
    }

    void spelIsAltijdIn3D() {
        HoofdVenster venster;
        venster.show();
        QCOMPARE(venster.menuBar()->actions().size(), 1);  // alleen het menu Spel, je hoeft niets te kiezen
        auto* zee = venster.findChild<Zee3D*>();
        QCOMPARE(zee->isVisible(), zee->isBruikbaar());  // alleen een pc zonder OpenGL krijgt het gewone beeld
    }

    void plaatsenEnSchietenIn3D() {
        HoofdVenster venster;
        auto* zee = venster.findChild<Zee3D*>();
        QVERIFY(zee != nullptr);
        zee->resize(900, 480);
        const Coordinaat b2 = Coordinaat::vanTekst("B2");
        QTest::mouseClick(zee, Qt::LeftButton, {}, zee->plaatsOpScherm(true, b2).toPoint());
        QVERIFY(spelVan(venster)->getSpeler(0).getBord().schipOp(b2) != nullptr);

        startSpel(venster);
        QTest::mouseClick(zee, Qt::LeftButton, {}, zee->plaatsOpScherm(false, b2).toPoint());
        QVERIFY(spelVan(venster)->getSpeler(1).getBord().isBeschoten(b2));
    }

    void zicht3DVerklaptGeenSchepen() {
        Bord bord;
        Schip torpedojager("Torpedojager", 2);
        torpedojager.plaats(Coordinaat::vanTekst("B3"), Richting::Verticaal);  // B3 en C3
        bord.plaatsSchip(torpedojager);
        QCOMPARE(zichtbareVoorwerpen(bord, true).size(), std::size_t(1));  // je eigen schip zie je altijd
        QVERIFY(zichtbareVoorwerpen(bord, false).empty());

        bord.schiet(Coordinaat::vanTekst("A1"));
        bord.schiet(Coordinaat::vanTekst("B3"));
        for (const Voorwerp& voorwerp : zichtbareVoorwerpen(bord, false)) {
            QVERIFY(voorwerp.soort != Voorwerp::Soort::Schip);  // geraakt, maar nog niet gezonken
        }
        QCOMPARE(zichtbareVoorwerpen(bord, false).size(), std::size_t(2));

        bord.schiet(Coordinaat::vanTekst("C3"));
        const std::vector<Voorwerp> gezonken = zichtbareVoorwerpen(bord, false);
        QCOMPARE(gezonken.size(), std::size_t(4));  // het schip, twee treffers en één misser
        QCOMPARE(gezonken.front().soort, Voorwerp::Soort::Schip);
        QVERIFY(gezonken.front().gezonken);
        QVERIFY(gezonken.front().verticaal);
        QCOMPARE(gezonken.front().rij, 2.0F);  // midden tussen rij B en C
        QCOMPARE(gezonken.front().kolom, 2.5F);
    }

    void kapotBestandLaatHuidigSpelStaan() {
        HoofdVenster venster;
        startSpel(venster);
        menu(venster, "Spel opslaan")->trigger();
        QFile bestand(opslagMap() + "/spel.json");
        QVERIFY(bestand.open(QIODevice::WriteOnly));
        bestand.write("kapot");
        bestand.close();
        Spel* voordien = spelVan(venster);
        menu(venster, "Spel laden")->trigger();
        QCOMPARE(spelVan(venster), voordien);
        QVERIFY(venster.statusBar()->currentMessage().contains("beschadigd"));
    }
};

QTEST_MAIN(TestVenster)
#include "tst_venster.moc"
