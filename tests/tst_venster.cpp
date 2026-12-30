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

using zeeslag::Spel;
using zeeslag::gui::HoofdVenster;
using zeeslag::logica::Coordinaat;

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
