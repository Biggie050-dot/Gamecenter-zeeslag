// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests zijn geschreven vóór SpelOpslag zelf. Ze controleren dat een geladen spel precies hetzelfde is als het
// bewaarde, dat de slimme computer nog weet wat hij geraakt had, en dat een beschadigd bestand netjes geweigerd wordt.

#include <QTemporaryDir>
#include <QtTest>
#include <random>

#include "mensspeler.h"
#include "slimmecomputer.h"
#include "spelopslag.h"

using zeeslag::Spel;
using zeeslag::logica::Bord;
using zeeslag::logica::Coordinaat;
using zeeslag::logica::Raster;
using zeeslag::logica::SchotResultaat;
using zeeslag::opslag::BewaardSpel;
using zeeslag::opslag::OpslagFout;
using zeeslag::opslag::SpelOpslag;
using zeeslag::spelers::ComputerSpeler;
using zeeslag::spelers::MensSpeler;
using zeeslag::spelers::SlimmeComputer;

class TestOpslag : public QObject {
    Q_OBJECT

private:
    QTemporaryDir map;

    std::filesystem::path pad() const {
        return std::filesystem::path(map.path().toStdWString()) / L"spel é" / L"spel.json";
    }

    static std::unique_ptr<MensSpeler> mens() {
        std::mt19937 rng(7);
        auto speler = std::make_unique<MensSpeler>("Zoë");
        speler->getBord().plaatsWillekeurig(rng);
        return speler;
    }

    static std::unique_ptr<ComputerSpeler> computer() {
        std::mt19937 rng(8);
        auto speler = std::make_unique<ComputerSpeler>();
        speler->getBord().plaatsWillekeurig(rng);
        return speler;
    }

    /// Een bezig spel waarin de computer na één schot van jou aan de beurt is.
    static std::unique_ptr<Spel> bezigSpel() {
        auto spel = std::make_unique<Spel>(mens(), computer());
        spel->start();
        spel->schietAls(0, Coordinaat::vanTekst("C4"));
        return spel;
    }

    static bool zelfdeBord(const Bord& a, const Bord& b) {
        for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
            for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
                const Coordinaat vak(rij, kolom);
                if (a.getVak(vak) != b.getVak(vak)) {
                    return false;
                }
            }
        }
        if (a.getSchepen().size() != b.getSchepen().size()) {
            return false;
        }
        for (std::size_t i = 0; i < a.getSchepen().size(); ++i) {
            if (a.getSchepen()[i].getTreffers() != b.getSchepen()[i].getTreffers()) {
                return false;
            }
        }
        return true;
    }

private slots:
    void init() { SpelOpslag(pad()).verwijder(); }

    void geladenSpelIsHetzelfde() {
        const auto spel = bezigSpel();
        const SpelOpslag opslag(pad());
        opslag.bewaar(*spel, false);
        QVERIFY(opslag.bestaat());

        const BewaardSpel geladen = opslag.laad();
        QVERIFY(zelfdeBord(geladen.jij->getBord(), spel->getSpeler(0).getBord()));
        QVERIFY(zelfdeBord(geladen.computer->getBord(), spel->getSpeler(1).getBord()));
        QCOMPARE(geladen.jij->getNaam(), std::string("Zoë"));
        QCOMPARE(geladen.beurt, 1);
        QCOMPARE(geladen.moeilijk, false);
    }

    void computerSpeeltVerderNaLaden() {
        SpelOpslag(pad()).bewaar(*bezigSpel(), false);
        BewaardSpel geladen = SpelOpslag(pad()).laad();
        Spel verder(std::move(geladen.jij), std::move(geladen.computer));
        QSignalSpy schot(&verder, &Spel::schotGelost);
        verder.start(geladen.beurt);
        QCOMPARE(verder.getBeurt(), 1);
        QVERIFY(schot.wait(3000));
        QCOMPARE(schot.first().first().toInt(), 0);  // de computer schoot op jouw bord
        QVERIFY(verder.isBeurtVanMens());
    }

    void slimmeComputerWeetNogWatHijRaakte() {
        // Laat de slimme computer schieten tot hij een schip liet zinken en daarna een nieuw schip geraakt heeft.
        auto jij = mens();
        auto slim = std::make_unique<SlimmeComputer>();
        slim->plaatsVloot();
        Bord& bord = jij->getBord();
        int schoten = 0;
        bool gezonken = false;
        for (SchotResultaat laatste = SchotResultaat::Mis; !(gezonken && laatste == SchotResultaat::Raak); ++schoten) {
            const Coordinaat vak = slim->kiesSchot(bord);
            laatste = bord.schiet(vak);
            slim->verwerkResultaat(vak, laatste);
            gezonken = gezonken || laatste == SchotResultaat::Gezonken;
        }
        std::vector<Coordinaat> vrij;
        slim->getBord().vulVrijeVakken(vrij);
        for (int i = 0; i < schoten; ++i) {
            slim->getBord().schiet(vrij[static_cast<std::size_t>(i)]);  // jij schoot even vaak
        }
        const SlimmeComputer& origineel = *slim;
        Spel spel(std::move(jij), std::move(slim));
        spel.start();
        SpelOpslag(pad()).bewaar(spel, true);

        const BewaardSpel geladen = SpelOpslag(pad()).laad();
        QVERIFY(geladen.moeilijk);
        const auto* kopie = dynamic_cast<const SlimmeComputer*>(geladen.computer.get());
        QVERIFY(kopie != nullptr);
        Raster<int> verwacht(0);
        Raster<int> gekregen(0);
        origineel.berekenKansen(spel.getSpeler(0).getBord(), verwacht);
        kopie->berekenKansen(geladen.jij->getBord(), gekregen);
        for (int i = 0; i < Coordinaat::GROOTTE * Coordinaat::GROOTTE; ++i) {
            const Coordinaat vak(i / Coordinaat::GROOTTE, i % Coordinaat::GROOTTE);
            QCOMPARE(gekregen.op(vak), verwacht.op(vak));
        }
    }

    void alleenEenBezigSpelBewaren() {
        const SpelOpslag opslag(pad());
        Spel nietGestart(mens(), computer());
        QVERIFY_THROWS_EXCEPTION(OpslagFout, opslag.bewaar(nietGestart, false));
        QVERIFY(!opslag.bestaat());
    }

    void zonderBestandLaden() {
        const SpelOpslag opslag(pad());
        QVERIFY(!opslag.bestaat());
        QVERIFY_THROWS_EXCEPTION(OpslagFout, opslag.laad());
    }

    void verwijderen() {
        const SpelOpslag opslag(pad());
        opslag.bewaar(*bezigSpel(), false);
        opslag.verwijder();
        QVERIFY(!opslag.bestaat());
    }

    void beschadigdBestand_data() {
        QTest::addColumn<QByteArray>("oud");
        QTest::addColumn<QByteArray>("nieuw");
        QTest::newRow("geen JSON") << QByteArray("{") << QByteArray("[");
        QTest::newRow("veld ontbreekt") << QByteArray("\"moeilijk\"") << QByteArray("\"iets\"");
        QTest::newRow("andere versie") << QByteArray("\"versie\": 1") << QByteArray("\"versie\": 99");
        QTest::newRow("onbestaand vak") << QByteArray("\"C4\"") << QByteArray("\"Z99\"");
        QTest::newRow("dubbel schot") << QByteArray("\"C4\"") << QByteArray("\"C4\", \"C4\"");
        QTest::newRow("te veel schoten") << QByteArray("\"C4\"") << QByteArray("\"C4\", \"C5\"");
        QTest::newRow("schip van het bord") << QByteArray("\"begin\": \"") << QByteArray("\"begin\": \"J10\", \"x\": \"");
        QTest::newRow("te weinig schepen") << QByteArray("\"schepen\": [") << QByteArray("\"schepen\": [], \"x\": [");
    }

    void beschadigdBestand() {
        QFETCH(QByteArray, oud);
        QFETCH(QByteArray, nieuw);
        const SpelOpslag opslag(pad());
        opslag.bewaar(*bezigSpel(), false);

        QFile bestand(QString::fromStdWString(pad().wstring()));
        QVERIFY(bestand.open(QIODevice::ReadOnly));
        QByteArray inhoud = bestand.readAll();
        bestand.close();
        const qsizetype plaats = inhoud.indexOf(oud);
        QVERIFY(plaats >= 0);
        inhoud.replace(plaats, oud.size(), nieuw);
        QVERIFY(bestand.open(QIODevice::WriteOnly));
        bestand.write(inhoud);
        bestand.close();

        QVERIFY_THROWS_EXCEPTION(OpslagFout, opslag.laad());
    }
};

QTEST_GUILESS_MAIN(TestOpslag)
#include "tst_opslag.moc"
