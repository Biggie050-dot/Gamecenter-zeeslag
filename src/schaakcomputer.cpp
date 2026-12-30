#include "schaakcomputer.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>

namespace schaken {

namespace {

constexpr int MAT = 100000;
constexpr int ONEINDIG = 1000000;
constexpr std::array<int, 7> WAARDE{0, 100, 320, 330, 500, 900, 0};  // op volgorde van Soort; de koning kun je niet slaan

int waarde(Soort soort) {
    return WAARDE[static_cast<std::size_t>(soort)];
}

/// Kleine bonus voor een stuk op een goed veld. rij telt vanaf de eigen kant.
int plaatsBonus(Soort soort, int kolom, int rij, bool eindspel) {
    // 0 aan de rand, 6 in het midden van het bord
    const int centrum = std::min(kolom, 7 - kolom) + std::min(rij, 7 - rij);
    switch (soort) {
    case Soort::Pion:
        return rij * (eindspel ? 12 : 4) + (kolom == 3 || kolom == 4 ? 6 * std::min(rij, 4) : 0);
    case Soort::Paard:
        return 9 * centrum - 27;
    case Soort::Loper:
        return 5 * centrum - 10;
    case Soort::Toren:
        return rij == 6 ? 20 : (kolom == 3 || kolom == 4 ? 6 : 0);
    case Soort::Dame:
        return 2 * centrum;
    case Soort::Koning:
        // Zolang er veel stukken zijn, staat de koning veilig in de hoek. In het eindspel moet hij meedoen.
        return eindspel ? 8 * centrum : -14 * rij + (kolom <= 2 || kolom >= 6 ? 24 : 0);
    case Soort::Geen:
        break;
    }
    return 0;
}

int beoordeel(const Stelling& stelling) {
    std::array<int, 2> materiaal{0, 0};  // zonder pionnen
    for (int i = 0; i < 64; ++i) {
        const Stuk stuk = stelling.getStuk({i % 8, i / 8});
        if (stuk.soort != Soort::Pion) {
            materiaal[static_cast<std::size_t>(stuk.kleur)] += waarde(stuk.soort);
        }
    }
    const bool eindspel = materiaal[0] + materiaal[1] <= 2600;

    int score = 0;
    std::array<Veld, 2> koningen;
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        const Stuk stuk = stelling.getStuk(veld);
        if (stuk.isLeeg()) {
            continue;
        }
        if (stuk.soort == Soort::Koning) {
            koningen[static_cast<std::size_t>(stuk.kleur)] = veld;
        }
        const int rij = stuk.kleur == Kleur::Wit ? veld.rij : 7 - veld.rij;
        const int punten = waarde(stuk.soort) + plaatsBonus(stuk.soort, veld.kolom, rij, eindspel);
        score += stuk.kleur == stelling.getBeurt() ? punten : -punten;
    }

    // Wie in het eindspel ruim voorstaat, moet de andere koning naar de rand duwen en zijn eigen koning dichterbij brengen.
    const int voorsprong = materiaal[0] - materiaal[1];
    if (eindspel && std::abs(voorsprong) >= 400) {
        const int afstand =
            std::abs(koningen[0].kolom - koningen[1].kolom) + std::abs(koningen[0].rij - koningen[1].rij);
        const Kleur sterkste = voorsprong > 0 ? Kleur::Wit : Kleur::Zwart;
        const Veld& verliezer = koningen[static_cast<std::size_t>(tegenpartij(sterkste))];
        const int naarRand = 6 - std::min(verliezer.kolom, 7 - verliezer.kolom) - std::min(verliezer.rij, 7 - verliezer.rij);
        score += (sterkste == stelling.getBeurt() ? 1 : -1) * (6 * (14 - afstand) + 15 * naarRand);
    }
    return score;
}

/// Hoeveel een zet op het eerste gezicht oplevert: veel slaan met een klein stuk eerst.
int belofte(const Stelling& stelling, const Zet& zet) {
    const int geslagen = waarde(stelling.getStuk(zet.naar).soort);
    const int zelf = waarde(stelling.getStuk(zet.van).soort);
    return waarde(zet.promotie) + (geslagen > 0 ? 10 * geslagen - zelf : 0);
}

/// Bekijk de beste zetten eerst: dan kan alfa-beta de rest veel sneller overslaan.
void sorteer(const Stelling& stelling, std::vector<Zet>& zetten) {
    std::stable_sort(zetten.begin(), zetten.end(), [&stelling](const Zet& a, const Zet& b) {
        return belofte(stelling, a) > belofte(stelling, b);
    });
}

}  // namespace

SchaakComputer::SchaakComputer(Niveau niveau)
    : diepte(niveau == Niveau::Moeilijk ? 3 : 1),
    marge(niveau == Niveau::Moeilijk ? 8 : 90),
    rekentRuilUit(niveau == Niveau::Moeilijk),
    rng(std::random_device{}()) {}

Zet SchaakComputer::kiesZet(const SchaakPartij& partij, const std::atomic<bool>& gestopt) {
    const Stelling& stelling = partij.getStelling();
    std::vector<Zet> zetten = stelling.geldigeZetten();
    if (zetten.empty()) {
        throw std::logic_error("Er is geen zet meer mogelijk");
    }
    sorteer(stelling, zetten);

    int beste = -ONEINDIG;
    std::vector<Kandidaat> kandidaten;
    for (const Zet& zet : zetten) {
        const Stelling volgende = stelling.na(zet);
        // Een herhaling telt als gelijkspel. Wie wint, zoekt dus iets nieuws; wie verliest, herhaalt juist graag.
        const int score = partij.aantalKeer(volgende) >= 1
                              ? 0
                              : -zoek(volgende, diepte - 1, -ONEINDIG, -(beste - marge - 1), 1, gestopt);
        if (gestopt) {
            break;  // deze laatste score is niet volledig uitgerekend
        }
        kandidaten.push_back({zet, score});
        beste = std::max(beste, score);
    }
    if (kandidaten.empty()) {
        return zetten.front();
    }

    // Kies willekeurig uit de zetten die bijna even goed zijn, zodat elk spel anders verloopt.
    const auto tellen = [this, beste](const Kandidaat& kandidaat) { return kandidaat.score >= beste - marge; };
    kandidaten.erase(std::stable_partition(kandidaten.begin(), kandidaten.end(), tellen), kandidaten.end());
    std::uniform_int_distribution<std::size_t> keuze(0, kandidaten.size() - 1);
    return kandidaten[keuze(rng)].zet;
}

int SchaakComputer::zoek(const Stelling& stelling, int resterend, int alfa, int beta, int zettenDiep,
                         const std::atomic<bool>& gestopt) const {
    if (gestopt) {
        return 0;
    }
    std::vector<Zet> zetten = stelling.geldigeZetten();
    if (zetten.empty()) {
        return stelling.staatSchaak() ? -MAT + zettenDiep : 0;  // liever snel mat dan traag mat
    }
    if (stelling.getRustigeZetten() >= 100 || stelling.isTeWeinigMateriaal()) {
        return 0;
    }
    if (resterend <= 0) {
        return rekentRuilUit ? zoekSlagen(stelling, alfa, beta, gestopt) : beoordeel(stelling);
    }
    sorteer(stelling, zetten);
    int beste = -ONEINDIG;
    for (const Zet& zet : zetten) {
        beste = std::max(beste, -zoek(stelling.na(zet), resterend - 1, -beta, -alfa, zettenDiep + 1, gestopt));
        alfa = std::max(alfa, beste);
        if (alfa >= beta) {
            break;
        }
    }
    return beste;
}

int SchaakComputer::zoekSlagen(const Stelling& stelling, int alfa, int beta, const std::atomic<bool>& gestopt) const {
    int beste = beoordeel(stelling);  // je bent nooit verplicht om te slaan
    if (beste >= beta || gestopt) {
        return beste;
    }
    alfa = std::max(alfa, beste);
    std::vector<Zet> slagen = stelling.geldigeZetten();
    slagen.erase(std::remove_if(slagen.begin(), slagen.end(),
                                [&stelling](const Zet& zet) { return belofte(stelling, zet) == 0; }),
                 slagen.end());
    sorteer(stelling, slagen);
    for (const Zet& zet : slagen) {
        beste = std::max(beste, -zoekSlagen(stelling.na(zet), -beta, -alfa, gestopt));
        alfa = std::max(alfa, beste);
        if (alfa >= beta) {
            break;
        }
    }
    return beste;
}

}  // namespace schaken
