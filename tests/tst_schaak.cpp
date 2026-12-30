// Vereiste 53: 53. test-driven development (= written test plan or unit tests)
// Deze tests zijn geschreven vóór de schaakregels zelf. aantalStellingen() speelt alle mogelijke zetten na elkaar en telt de
// stellingen. De juiste aantallen zijn bekend in de schaakwereld ("perft"), dus één fout in rokeren, en passant,
// promoveren of schaak geeft meteen een verkeerd getal.

#include <QtTest>
#include <map>

#include "schaakcomputer.h"
#include "schaakpartij.h"

using namespace schaken;

class TestSchaak : public QObject {
    Q_OBJECT

private:
    static qint64 aantalStellingen(const Stelling& stelling, int diepte) {
        if (diepte == 0) {
            return 1;
        }
        qint64 aantal = 0;
        for (const Zet& zet : stelling.geldigeZetten()) {
            Stelling volgende = stelling;
            volgende.speel(zet);
            aantal += aantalStellingen(volgende, diepte - 1);
        }
        return aantal;
    }

    /// "e2e4" of met promotie "a7a8d" (d = dame, t = toren, l = loper, p = paard).
    static Zet zet(const std::string& tekst) {
        Zet uit{Veld::vanTekst(tekst.substr(0, 2)), Veld::vanTekst(tekst.substr(2, 2))};
        if (tekst.size() == 5) {
            const std::map<char, Soort> soorten{
                {'d', Soort::Dame}, {'t', Soort::Toren}, {'l', Soort::Loper}, {'p', Soort::Paard}};
            uit.promotie = soorten.at(tekst[4]);
        }
        return uit;
    }

    static void speelAlles(SchaakPartij& partij, const std::vector<std::string>& zetten) {
        for (const std::string& tekst : zetten) {
            partij.speel(zet(tekst));
        }
    }

    static std::string computerZet(Niveau niveau, const SchaakPartij& partij) {
        const std::atomic<bool> gestopt{false};
        const Zet gekozen = SchaakComputer(niveau).kiesZet(partij, gestopt);
        return gekozen.van.naam() + gekozen.naar.naam();
    }

    static SchaakPartij partijVan(const char* fen) { return SchaakPartij(Stelling::vanFen(fen)); }

private slots:
    void veldNamen() {
        QCOMPARE(Veld::vanTekst("e4").kolom, 4);
        QCOMPARE(Veld::vanTekst("e4").rij, 3);
        QCOMPARE(Veld::vanTekst("h8").naam(), std::string("h8"));
        for (const char* fout : {"", "e", "i1", "a9", "a0", "e44"}) {
            QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Veld::vanTekst(fout));
        }
    }

    void beginstelling() {
        const Stelling begin;
        QCOMPARE(begin.fen(), std::string("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
        QVERIFY((begin.getStuk(Veld::vanTekst("d1")) == Stuk{Soort::Dame, Kleur::Wit}));
        QCOMPARE(begin.getBeurt(), Kleur::Wit);
        QCOMPARE(begin.geldigeZettenVan(Veld::vanTekst("g1")).size(), std::size_t(2));
        QVERIFY(begin.geldigeZettenVan(Veld::vanTekst("g8")).empty());  // zwart is niet aan zet
    }

    void fenHeenEnTerug() {
        const std::string fen = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b Kq e3 4 17";
        QCOMPARE(Stelling::vanFen(fen).fen(), fen);
        for (const char* fout : {"", "8/8/8 w - - 0 1", "9/8/8/8/8/8/8/8 w - - 0 1", "k7/8/8/8/8/8/8/7x w - - 0 1",
                                 "8/8/8/8/8/8/8/K7 w - - 0 1", "kk6/8/8/8/8/8/8/K7 w - - 0 1"}) {
            QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Stelling::vanFen(fout));
        }
    }

    void alleZettenTellen_data() {
        QTest::addColumn<QString>("fen");
        QTest::addColumn<int>("diepte");
        QTest::addColumn<qint64>("verwacht");
        QTest::newRow("begin") << "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" << 3 << qint64(8902);
        QTest::newRow("rokeren") << "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" << 3
                                 << qint64(97862);
        QTest::newRow("en passant") << "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" << 4 << qint64(43238);
        QTest::newRow("promoveren") << "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1" << 3
                                    << qint64(9467);
        QTest::newRow("promoveren met schaak") << "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8" << 3
                                               << qint64(62379);
    }

    void alleZettenTellen() {
        QFETCH(QString, fen);
        QFETCH(int, diepte);
        QFETCH(qint64, verwacht);
        QCOMPARE(aantalStellingen(Stelling::vanFen(fen.toStdString()), diepte), verwacht);
    }

    void ongeldigeZetVerandertNiets() {
        SchaakPartij partij;
        const std::string voordien = partij.getStelling().fen();
        for (const char* fout : {"e2e5", "e7e5", "e4e5", "e1e2", "a1a3", "e2e4d"}) {
            QVERIFY_THROWS_EXCEPTION(OngeldigeZet, partij.speel(zet(fout)));
        }
        QCOMPARE(partij.getStelling().fen(), voordien);
        QVERIFY(partij.getZetten().empty());
    }

    void rokeren() {
        SchaakPartij partij;
        speelAlles(partij, {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "f8c5", "e1g1"});
        QCOMPARE(partij.getStelling().getStuk(Veld::vanTekst("g1")).soort, Soort::Koning);
        QCOMPARE(partij.getStelling().getStuk(Veld::vanTekst("f1")).soort, Soort::Toren);
        QVERIFY(partij.getStelling().getStuk(Veld::vanTekst("h1")).isLeeg());
    }

    void enPassantSlaan() {
        SchaakPartij partij;
        speelAlles(partij, {"e2e4", "a7a6", "e4e5", "d7d5", "e5d6"});
        QVERIFY(partij.getStelling().getStuk(Veld::vanTekst("d5")).isLeeg());  // de geslagen pion is weg
        QCOMPARE(partij.getStelling().getStuk(Veld::vanTekst("d6")).soort, Soort::Pion);
    }

    void promoverenMoetJeKiezen() {
        const Stelling begin = Stelling::vanFen("7k/P7/8/8/8/8/8/K7 w - - 0 1");
        SchaakPartij partij(begin);
        QVERIFY_THROWS_EXCEPTION(OngeldigeZet, partij.speel(zet("a7a8")));
        partij.speel(zet("a7a8p"));
        QCOMPARE(partij.getStelling().getStuk(Veld::vanTekst("a8")).soort, Soort::Paard);
    }

    void schaakmat() {
        SchaakPartij partij;
        speelAlles(partij, {"f2f3", "e7e5", "g2g4", "d8h4"});
        QCOMPARE(partij.getStatus(), Status::Schaakmat);
        QVERIFY(partij.getStelling().staatSchaak());
        QCOMPARE(partij.getStelling().getBeurt(), Kleur::Wit);  // wie aan zet is, heeft verloren
        QVERIFY_THROWS_EXCEPTION(OngeldigeZet, partij.speel(zet("a2a3")));
    }

    void remise() {
        QCOMPARE(SchaakPartij(Stelling::vanFen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1")).getStatus(), Status::Pat);
        QCOMPARE(SchaakPartij(Stelling::vanFen("7k/8/6K1/8/8/8/8/6N1 b - - 0 1")).getStatus(),
                 Status::TeWeinigMateriaal);
        QCOMPARE(SchaakPartij(Stelling::vanFen("7k/8/6K1/8/8/8/8/6R1 b - - 0 1")).getStatus(), Status::Bezig);
        QCOMPARE(SchaakPartij(Stelling::vanFen("7k/8/6K1/8/8/8/6P1/8 b - - 0 1")).getStatus(), Status::Bezig);

        SchaakPartij vijftig(Stelling::vanFen("7k/8/8/8/8/8/R7/K7 w - - 99 80"));
        vijftig.speel(zet("a2b2"));
        QCOMPARE(vijftig.getStatus(), Status::VijftigZetten);

        SchaakPartij herhaling;
        const std::vector<std::string> heenEnWeer{"g1f3", "g8f6", "f3g1", "f6g8"};
        speelAlles(herhaling, heenEnWeer);
        QCOMPARE(herhaling.getStatus(), Status::Bezig);  // pas de tweede keer dezelfde stelling
        speelAlles(herhaling, heenEnWeer);
        QCOMPARE(herhaling.getStatus(), Status::DrieKeerDezelfdeStelling);
    }

    void computerZetMat() {
        const SchaakPartij partij = partijVan("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1");
        QCOMPARE(computerZet(Niveau::Makkelijk, partij), std::string("d1d8"));
        QCOMPARE(computerZet(Niveau::Moeilijk, partij), std::string("d1d8"));
    }

    void computerZietMatInTwee() {
        SchaakPartij partij = partijVan("r2qkb1r/pp2nppp/3p4/2pNN1B1/2BnP3/3P4/PPP2PPP/R2bK2R w KQkq - 1 1");
        QCOMPARE(computerZet(Niveau::Moeilijk, partij), std::string("d5f6"));
        speelAlles(partij, {"d5f6", "g7f6"});
        QCOMPARE(computerZet(Niveau::Moeilijk, partij), std::string("c4f7"));
    }

    void slimmeComputerRuiltVerstandig() {
        // De dame kan de pion op d5 slaan, maar die is gedekt. De toren op a5 is gratis.
        QCOMPARE(computerZet(Niveau::Moeilijk, partijVan("6k1/5ppp/4p3/r2p4/8/8/3Q1PPP/6K1 w - - 0 1")),
                 std::string("d2a5"));
        for (int i = 0; i < 5; ++i) {
            const std::string gekozen =
                computerZet(Niveau::Moeilijk, partijVan("6k1/5ppp/4p3/3p4/8/8/3Q1PPP/6K1 w - - 0 1"));
            QVERIFY(gekozen != "d2d5");
        }
    }

    void slimmeComputerSpeeltGeenGelijkAlsHijWint() {
        // Dame tegen koning is gewonnen, maar het wordt gelijk als je per ongeluk pat zet of zetten blijft herhalen.
        SchaakPartij partij = partijVan("7k/8/5K2/8/8/8/8/5Q2 w - - 0 1");
        const std::atomic<bool> gestopt{false};
        SchaakComputer computer(Niveau::Moeilijk);
        while (!partij.isGedaan() && partij.getZetten().size() < 60) {
            partij.speel(computer.kiesZet(partij, gestopt));
        }
        QCOMPARE(partij.getStatus(), Status::Schaakmat);
    }

    void computerSpeeltAltijdGeldig() {
        const std::atomic<bool> gestopt{false};
        SchaakComputer computer(Niveau::Makkelijk);
        for (int spel = 0; spel < 3; ++spel) {
            SchaakPartij partij;
            while (!partij.isGedaan() && partij.getZetten().size() < 200) {
                partij.speel(computer.kiesZet(partij, gestopt));  // gooit OngeldigeZet als er iets mis is
            }
            QVERIFY(partij.getZetten().size() >= 4);  // sneller dan in 4 halve zetten kan niemand mat staan
        }
    }

    void computerStoptMeteen() {
        const std::atomic<bool> gestopt{true};
        SchaakPartij partij;
        QElapsedTimer klok;
        klok.start();
        partij.speel(SchaakComputer(Niveau::Moeilijk).kiesZet(partij, gestopt));
        QVERIFY(klok.elapsed() < 200);
        QVERIFY_THROWS_EXCEPTION(std::logic_error, SchaakComputer(Niveau::Makkelijk)
                                                       .kiesZet(partijVan("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"), gestopt));
    }
};

QTEST_APPLESS_MAIN(TestSchaak)
#include "tst_schaak.moc"
