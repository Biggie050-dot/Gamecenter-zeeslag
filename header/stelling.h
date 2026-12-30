#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// Alle code van het schaakspel staat in zijn eigen namespace, los van zeeslag.
namespace schaken {

enum class Kleur : std::uint8_t { Wit, Zwart };
enum class Soort : std::uint8_t { Geen, Pion, Paard, Loper, Toren, Dame, Koning };

constexpr Kleur tegenpartij(Kleur kleur) {
    return kleur == Kleur::Wit ? Kleur::Zwart : Kleur::Wit;
}

/// Wat er op een veld staat. Soort::Geen = leeg veld.
struct Stuk {
    Soort soort = Soort::Geen;
    Kleur kleur = Kleur::Wit;

    bool isLeeg() const { return soort == Soort::Geen; }
    bool operator==(const Stuk& ander) const { return soort == ander.soort && (isLeeg() || kleur == ander.kleur); }
};

/// Eén veld van het schaakbord, bv. "e4". Kolom 0 is de a-lijn, rij 0 is de onderste rij van wit.
struct Veld {
    int kolom = 0;
    int rij = 0;

    bool ligtOpBord() const { return kolom >= 0 && kolom < 8 && rij >= 0 && rij < 8; }
    std::string naam() const;
    /// Omgekeerde van naam(). Gooit std::invalid_argument bij ongeldige tekst.
    static Veld vanTekst(const std::string& tekst);

    bool operator==(const Veld& ander) const { return kolom == ander.kolom && rij == ander.rij; }
    bool operator!=(const Veld& ander) const { return !(*this == ander); }
};

/// Eén zet. promotie is alleen ingevuld als een pion de overkant bereikt.
struct Zet {
    Veld van;
    Veld naar;
    Soort promotie = Soort::Geen;

    bool operator==(const Zet& ander) const {
        return van == ander.van && naar == ander.naar && promotie == ander.promotie;
    }
};

/// De speler probeert een zet die volgens de regels niet mag.
class OngeldigeZet : public std::runtime_error {
public:
    explicit OngeldigeZet(const std::string& reden) : std::runtime_error(reden) {}
};

/// Eén moment in een schaakpartij: de stukken, wie er aan zet is, en wat er nog mag (rokeren, en passant).
/// Een Stelling kun je gewoon kopiëren, zodat de computer zetten kan uitproberen zonder het echte spel te wijzigen.
class Stelling {
public:
    /// De beginstelling.
    Stelling();
    // Vereiste 23: 23. at least 2 copy constructors
    // De schaakcomputer probeert duizenden zetten uit. Stelling::na() maakt telkens met deze constructor een kopie en voert de zet
    // daarop uit, zodat het echte spelbord niet verandert en er niets teruggedraaid moet worden. Een Stelling bevat geen pointers,
    // enkel 64 stukken en wat gegevens over rokeren en en passant, dus gewoon alle leden kopiëren (default) is juist en snel.
    Stelling(const Stelling& ander) = default;
    Stelling& operator=(const Stelling& ander) = default;

    /// Leest een stelling in FEN-notatie, de standaard om een schaakstelling in één regel tekst te schrijven.
    /// Gooit std::invalid_argument als de tekst niet klopt.
    static Stelling vanFen(const std::string& fen);
    std::string fen() const;

    Stuk getStuk(const Veld& veld) const { return velden[index(veld)]; }
    Kleur getBeurt() const { return beurt; }
    /// Aantal halve zetten sinds er een pion bewoog of een stuk geslagen werd (voor de 50-zettenregel).
    int getRustigeZetten() const { return rustigeZetten; }

    std::vector<Zet> geldigeZetten() const;
    std::vector<Zet> geldigeZettenVan(const Veld& veld) const;
    bool staatSchaak() const;
    /// Is er te weinig materiaal over om nog mat te kunnen zetten?
    bool isTeWeinigMateriaal() const;
    /// Gooit OngeldigeZet als de zet niet mag; de stelling verandert dan niet.
    void speel(const Zet& zet);
    // Vereiste 39: 39. at least 4 useful const references for functions
    // De zet komt binnen als const referentie naar een element van de lijst uit geldigeZetten(). De schaakcomputer roept dit
    // duizenden keren per beurt op: zo wordt de zet niet telkens gekopieerd en kan de lijst waarover hij loopt niet wijzigen.
    //
    /// De stelling na een zet uit geldigeZetten(). Kijkt niet meer na of de zet mag, want de computer probeert er duizenden.
    Stelling na(const Zet& zet) const;

private:
    static std::size_t index(const Veld& veld) { return static_cast<std::size_t>(veld.rij * 8 + veld.kolom); }

    Stuk& op(const Veld& veld) { return velden[index(veld)]; }
    Veld zoekKoning(Kleur kleur) const;
    bool isAangevallen(const Veld& veld, Kleur aanvaller) const;
    /// Alle zetten volgens de loop van het stuk, zonder te kijken of je eigen koning daarna schaak staat.
    void voegZettenToe(const Veld& van, std::vector<Zet>& uit) const;
    void voegPionzettenToe(const Veld& van, std::vector<Zet>& uit) const;
    void voegRokadesToe(const Veld& van, std::vector<Zet>& uit) const;
    /// Voert een zet uit zonder te controleren of hij mag.
    void voerUit(const Zet& zet);

    /// Welke rokades nog mogen. Eens de koning of toren bewogen heeft, komt dat recht niet meer terug.
    struct Rokade {
        bool kort = true;
        bool lang = true;
    };

    std::array<Stuk, 64> velden;
    std::array<Rokade, 2> rokades;  // eerst wit, dan zwart
    std::optional<Veld> enPassant;  // het veld achter een pion die net twee velden vooruit ging
    Kleur beurt;
    int rustigeZetten;
    int zetNummer;
};

}  // namespace schaken
