// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze Qt Test-tests controleren de spelregels zonder GUI: coördinaten, plaatsen van schepen (buiten het bord,
// overlappen, tegen elkaar), schieten (mis, raak, gezonken, dubbel schot), het kopiëren van een bord en het gedrag
// van de computerspelers. Draai ze met `ctest` of in Qt Creator; ze moeten slagen voor elke commit.

#include <QtTest>
#include <random>
#include <sstream>

#include "bord.h"
#include "computerspeler.h"
#include "fouten.h"
#include "mensspeler.h"
#include "slimmecomputer.h"

using namespace zeeslag::logica;
using zeeslag::spelers::ComputerSpeler;
using zeeslag::spelers::MensSpeler;
using zeeslag::spelers::SlimmeComputer;

namespace {
Schip geplaatst(const std::string& naam, int lengte, const std::string& begin, Richting richting) {
    Schip schip(naam, lengte);
    schip.plaats(Coordinaat::vanTekst(begin), richting);
    return schip;
}
}  // namespace

class TestLogica : public QObject {
    Q_OBJECT

private slots:
    // --- Coordinaat ---------------------------------------------------------------------------------------------
    void coordinaatBuitenBordGooit() {
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, Coordinaat(10, 0));
        QVERIFY_THROWS_EXCEPTION(std::out_of_range, Coordinaat(0, -1));
    }

    void coordinaatVanTekstEnTerug() {
        const Coordinaat c = Coordinaat::vanTekst("b7");
        QCOMPARE(c.getRij(), 1);
        QCOMPARE(c.getKolom(), 6);
        QCOMPARE(c.naam(), std::string("B7"));
        QCOMPARE(Coordinaat::vanTekst("J10"), Coordinaat(9, 9));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Coordinaat::vanTekst("K1"));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Coordinaat::vanTekst("A11"));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Coordinaat::vanTekst("A"));
    }

    void coordinaatNaarStream() {
        std::ostringstream uit;
        uit << Coordinaat(9, 9);
        QCOMPARE(uit.str(), std::string("J10"));
    }

    // --- Schip en plaatsen --------------------------------------------------------------------------------------
    void schipVanHetBordGooit() {
        Schip schip("Kruiser", 3);
        QVERIFY_THROWS_EXCEPTION(OngeldigePlaatsing, schip.plaats(Coordinaat::vanTekst("A9"), Richting::Horizontaal));
        QVERIFY_THROWS_EXCEPTION(OngeldigePlaatsing, schip.plaats(Coordinaat::vanTekst("I1"), Richting::Verticaal));
    }

    void overlappenGooit() {
        Bord bord;
        bord.plaatsSchip(geplaatst("Kruiser", 3, "C3", Richting::Horizontaal));
        QVERIFY_THROWS_EXCEPTION(OngeldigePlaatsing, bord.plaatsSchip(geplaatst("Jager", 2, "B4", Richting::Verticaal)));
    }

    void tegenElkaarGooitOokDiagonaal() {
        Bord bord;
        bord.plaatsSchip(geplaatst("Kruiser", 3, "C3", Richting::Horizontaal));
        QVERIFY_THROWS_EXCEPTION(OngeldigePlaatsing, bord.plaatsSchip(geplaatst("Jager", 2, "D3", Richting::Horizontaal)));
        QVERIFY_THROWS_EXCEPTION(OngeldigePlaatsing, bord.plaatsSchip(geplaatst("Jager", 2, "D6", Richting::Horizontaal)));
        bord.plaatsSchip(geplaatst("Jager", 2, "E3", Richting::Horizontaal));  // één rij water ertussen: mag
        QCOMPARE(bord.getSchepen().size(), std::size_t(2));
    }

    void willekeurigPlaatsenGeeftVolledigeVloot() {
        std::mt19937 rng(42);
        for (int ronde = 0; ronde < 50; ++ronde) {
            Bord bord;
            bord.plaatsWillekeurig(rng);
            QVERIFY(bord.vlootCompleet());
            int schipVakken = 0;
            for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
                for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
                    schipVakken += bord.getVak(Coordinaat(rij, kolom)) == Vak::Schip ? 1 : 0;
                }
            }
            QCOMPARE(schipVakken, 5 + 4 + 3 + 3 + 2);
        }
    }

    // --- Schieten -----------------------------------------------------------------------------------------------
    void misRaakGezonken() {
        Bord bord;
        bord.plaatsSchip(geplaatst("Jager", 2, "A1", Richting::Horizontaal));
        QCOMPARE(bord.schiet(Coordinaat::vanTekst("E5")), SchotResultaat::Mis);
        QCOMPARE(bord.schiet(Coordinaat::vanTekst("A1")), SchotResultaat::Raak);
        QVERIFY(!bord.alleSchepenGezonken());
        QCOMPARE(bord.schiet(Coordinaat::vanTekst("A2")), SchotResultaat::Gezonken);
        QVERIFY(bord.alleSchepenGezonken());
        QCOMPARE(bord.getVak(Coordinaat::vanTekst("E5")), Vak::Mis);
        QCOMPARE(bord.getVak(Coordinaat::vanTekst("A1")), Vak::Raak);
    }

    void dubbelSchotGooit() {
        Bord bord;
        bord.schiet(Coordinaat::vanTekst("C3"));
        QVERIFY_THROWS_EXCEPTION(OngeldigSchot, bord.schiet(Coordinaat::vanTekst("C3")));
    }

    void schipOpGeeftNullptrOpWater() {
        Bord bord;
        bord.plaatsSchip(geplaatst("Jager", 2, "A1", Richting::Horizontaal));
        QVERIFY(bord.schipOp(Coordinaat::vanTekst("A2")) != nullptr);
        QVERIFY(bord.schipOp(Coordinaat::vanTekst("B1")) == nullptr);
    }

    void kopieIsOnafhankelijk() {
        Bord origineel;
        origineel.plaatsSchip(geplaatst("Jager", 2, "A1", Richting::Horizontaal));
        Bord kopie(origineel);
        kopie.schiet(Coordinaat::vanTekst("A1"));
        QCOMPARE(kopie.getVak(Coordinaat::vanTekst("A1")), Vak::Raak);
        QCOMPARE(origineel.getVak(Coordinaat::vanTekst("A1")), Vak::Schip);
        QCOMPARE(origineel.getSchepen().front().getTreffers(), 0);
    }

    void vrijeVakkenNemenAf() {
        Bord bord;
        std::vector<Coordinaat> vrij;
        bord.vulVrijeVakken(vrij);
        QCOMPARE(vrij.size(), std::size_t(100));
        bord.schiet(Coordinaat::vanTekst("A1"));
        bord.schiet(Coordinaat::vanTekst("J10"));
        bord.vulVrijeVakken(vrij);
        QCOMPARE(vrij.size(), std::size_t(98));
    }

    // --- Spelers ------------------------------------------------------------------------------------------------
    void naamWordtGecontroleerd() {
        MensSpeler speler("  Lotte  ");
        QCOMPARE(speler.getNaam(), std::string("Lotte"));
        speler.setNaam("Een heel erg lange spelersnaam");
        QCOMPARE(speler.getNaam().size(), std::size_t(20));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, speler.setNaam("   "));
    }

    void mensGeeftGekozenVakTerug() {
        MensSpeler speler("Jij");
        Bord doel;
        speler.ontvangInvoer(Coordinaat::vanTekst("D4"));
        QCOMPARE(speler.kiesSchot(doel), Coordinaat::vanTekst("D4"));
        QVERIFY_THROWS_EXCEPTION(std::logic_error, speler.kiesSchot(doel));
    }

    void slimmeComputerJaagtNaTreffer() {
        Bord doel;
        doel.plaatsSchip(geplaatst("Kruiser", 3, "E5", Richting::Horizontaal));
        SlimmeComputer computer;
        const Coordinaat treffer = Coordinaat::vanTekst("E5");
        computer.verwerkResultaat(treffer, doel.schiet(treffer));

        const Coordinaat volgende = computer.kiesSchot(doel);
        const int afstand = std::abs(volgende.getRij() - treffer.getRij()) + std::abs(volgende.getKolom() - treffer.getKolom());
        QCOMPARE(afstand, 1);  // schiet op een buurvak van de treffer
    }

    void computersSpelenEenSpelUit() {
        for (int ronde = 0; ronde < 20; ++ronde) {
            ComputerSpeler makkelijk;
            SlimmeComputer slim;
            makkelijk.plaatsVloot();
            int schoten = 0;
            while (!makkelijk.getBord().alleSchepenGezonken()) {
                const Coordinaat schot = slim.kiesSchot(makkelijk.getBord());
                QVERIFY(!makkelijk.getBord().isBeschoten(schot));
                slim.verwerkResultaat(schot, makkelijk.getBord().schiet(schot));
                ++schoten;
                QVERIFY(schoten <= 100);
            }
            QVERIFY(schoten < 80);  // een slimme computer heeft veel minder dan 100 schoten nodig
        }
    }
};

QTEST_APPLESS_MAIN(TestLogica)
#include "tst_logica.moc"
