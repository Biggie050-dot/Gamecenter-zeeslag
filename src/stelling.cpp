#include "stelling.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string_view>

namespace schaken {

namespace {

struct Stap {
    int kolom;
    int rij;
};

constexpr std::array<Stap, 4> RECHT{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
constexpr std::array<Stap, 4> SCHUIN{{{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};
constexpr std::array<Stap, 8> SPRONG{{{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}}};
constexpr std::array<Soort, 4> PROMOTIES{Soort::Dame, Soort::Toren, Soort::Loper, Soort::Paard};

constexpr std::string_view LETTERS = " pnbrqk";  // FEN-letter van elke Soort, in dezelfde volgorde als de enum

Veld plus(const Veld& veld, const Stap& stap) {
    return {veld.kolom + stap.kolom, veld.rij + stap.rij};
}

int vooruit(Kleur kleur) {
    return kleur == Kleur::Wit ? 1 : -1;
}

int thuisrij(Kleur kleur) {
    return kleur == Kleur::Wit ? 0 : 7;
}

}  // namespace

std::string Veld::naam() const {
    return {static_cast<char>('a' + kolom), static_cast<char>('1' + rij)};
}

Veld Veld::vanTekst(const std::string& tekst) {
    if (tekst.size() == 2) {
        const Veld veld{tekst[0] - 'a', tekst[1] - '1'};
        if (veld.ligtOpBord()) {
            return veld;
        }
    }
    throw std::invalid_argument("Ongeldig veld: " + tekst);
}

Stelling::Stelling() : velden(), rokades(), enPassant(), beurt(Kleur::Wit), rustigeZetten(0), zetNummer(1) {
    constexpr std::array<Soort, 8> ACHTERSTE{Soort::Toren, Soort::Paard,  Soort::Loper, Soort::Dame,
                                             Soort::Koning, Soort::Loper, Soort::Paard, Soort::Toren};
    for (int kolom = 0; kolom < 8; ++kolom) {
        const Soort soort = ACHTERSTE[static_cast<std::size_t>(kolom)];
        op({kolom, 0}) = {soort, Kleur::Wit};
        op({kolom, 1}) = {Soort::Pion, Kleur::Wit};
        op({kolom, 6}) = {Soort::Pion, Kleur::Zwart};
        op({kolom, 7}) = {soort, Kleur::Zwart};
    }
}

Stelling Stelling::vanFen(const std::string& fen) {
    const auto controleer = [&fen](bool klopt) {
        if (!klopt) {
            throw std::invalid_argument("Ongeldige FEN: " + fen);
        }
    };
    std::istringstream in(fen);
    std::string bord;
    std::string aanZet;
    std::string rokadeTekst;
    std::string enPassantTekst;
    Stelling uit;
    in >> bord >> aanZet >> rokadeTekst >> enPassantTekst >> uit.rustigeZetten >> uit.zetNummer;
    controleer(!in.fail() && (aanZet == "w" || aanZet == "b") && uit.rustigeZetten >= 0 && uit.zetNummer >= 1);

    uit.velden.fill(Stuk());
    std::array<int, 2> koningen{0, 0};
    Veld veld{0, 7};
    for (char teken : bord) {
        if (teken == '/') {
            controleer(veld.kolom == 8);
            veld = {0, veld.rij - 1};
            continue;
        }
        if (teken >= '1' && teken <= '8') {
            veld.kolom += teken - '0';
            controleer(veld.kolom <= 8);
            continue;
        }
        const auto letter = static_cast<unsigned char>(teken);
        const std::size_t soortNummer = LETTERS.find(static_cast<char>(std::tolower(letter)));
        controleer(soortNummer != std::string_view::npos && veld.ligtOpBord());
        const Stuk stuk{static_cast<Soort>(soortNummer), std::isupper(letter) ? Kleur::Wit : Kleur::Zwart};
        controleer(stuk.soort != Soort::Pion || (veld.rij != 0 && veld.rij != 7));
        koningen[static_cast<std::size_t>(stuk.kleur)] += stuk.soort == Soort::Koning ? 1 : 0;
        uit.op(veld) = stuk;
        ++veld.kolom;
    }
    controleer(veld == Veld{8, 0} && koningen[0] == 1 && koningen[1] == 1);

    const auto mag = [&rokadeTekst](char letter) { return rokadeTekst.find(letter) != std::string::npos; };
    uit.rokades = {Rokade{mag('K'), mag('Q')}, Rokade{mag('k'), mag('q')}};
    if (enPassantTekst != "-") {
        uit.enPassant = Veld::vanTekst(enPassantTekst);
    }
    uit.beurt = aanZet == "w" ? Kleur::Wit : Kleur::Zwart;
    return uit;
}

std::string Stelling::fen() const {
    std::ostringstream uit;
    for (int rij = 7; rij >= 0; --rij) {
        int leeg = 0;
        for (int kolom = 0; kolom < 8; ++kolom) {
            const Stuk stuk = getStuk({kolom, rij});
            if (stuk.isLeeg()) {
                ++leeg;
                continue;
            }
            if (leeg > 0) {
                uit << leeg;
                leeg = 0;
            }
            const char letter = LETTERS[static_cast<std::size_t>(stuk.soort)];
            uit << (stuk.kleur == Kleur::Wit ? static_cast<char>(std::toupper(letter)) : letter);
        }
        if (leeg > 0) {
            uit << leeg;
        }
        if (rij > 0) {
            uit << '/';
        }
    }
    std::string rokadeTekst;
    rokadeTekst += rokades[0].kort ? "K" : "";
    rokadeTekst += rokades[0].lang ? "Q" : "";
    rokadeTekst += rokades[1].kort ? "k" : "";
    rokadeTekst += rokades[1].lang ? "q" : "";
    uit << (beurt == Kleur::Wit ? " w " : " b ") << (rokadeTekst.empty() ? "-" : rokadeTekst) << ' '
        << (enPassant ? enPassant->naam() : "-") << ' ' << rustigeZetten << ' ' << zetNummer;
    return uit.str();
}

Veld Stelling::zoekKoning(Kleur kleur) const {
    for (int rij = 0; rij < 8; ++rij) {
        for (int kolom = 0; kolom < 8; ++kolom) {
            if (getStuk({kolom, rij}) == Stuk{Soort::Koning, kleur}) {
                return {kolom, rij};
            }
        }
    }
    throw std::logic_error("Er staat geen koning op het bord");
}

bool Stelling::isAangevallen(const Veld& veld, Kleur aanvaller) const {
    const auto staatOp = [this, aanvaller](const Veld& plaats, Soort soort) {
        return plaats.ligtOpBord() && getStuk(plaats) == Stuk{soort, aanvaller};
    };
    for (int kant : {-1, 1}) {
        if (staatOp({veld.kolom + kant, veld.rij - vooruit(aanvaller)}, Soort::Pion)) {
            return true;
        }
    }
    for (const Stap& stap : SPRONG) {
        if (staatOp(plus(veld, stap), Soort::Paard)) {
            return true;
        }
    }
    // Kijk vanaf het veld in elke richting tot je een stuk tegenkomt.
    const auto kijk = [&](const std::array<Stap, 4>& richtingen, Soort soort) {
        for (const Stap& stap : richtingen) {
            Veld doel = plus(veld, stap);
            if (staatOp(doel, Soort::Koning)) {
                return true;
            }
            while (doel.ligtOpBord() && getStuk(doel).isLeeg()) {
                doel = plus(doel, stap);
            }
            if (staatOp(doel, soort) || staatOp(doel, Soort::Dame)) {
                return true;
            }
        }
        return false;
    };
    return kijk(RECHT, Soort::Toren) || kijk(SCHUIN, Soort::Loper);
}

void Stelling::voegZettenToe(const Veld& van, std::vector<Zet>& uit) const {
    const Stuk stuk = getStuk(van);
    // Geeft true terug als het stuk na dit veld nog verder mag schuiven.
    const auto probeer = [&](const Veld& naar) {
        if (!naar.ligtOpBord()) {
            return false;
        }
        const Stuk doel = getStuk(naar);
        if (doel.isLeeg() || doel.kleur != stuk.kleur) {
            uit.push_back({van, naar});
        }
        return doel.isLeeg();
    };
    const auto loop = [&](const std::array<Stap, 4>& richtingen, bool blijfSchuiven) {
        for (const Stap& stap : richtingen) {
            Veld naar = plus(van, stap);
            while (probeer(naar) && blijfSchuiven) {
                naar = plus(naar, stap);
            }
        }
    };

    switch (stuk.soort) {
    case Soort::Geen:
        break;
    case Soort::Pion:
        voegPionzettenToe(van, uit);
        break;
    case Soort::Paard:
        for (const Stap& stap : SPRONG) {
            probeer(plus(van, stap));
        }
        break;
    case Soort::Loper:
        loop(SCHUIN, true);
        break;
    case Soort::Toren:
        loop(RECHT, true);
        break;
    case Soort::Dame:
        loop(RECHT, true);
        loop(SCHUIN, true);
        break;
    case Soort::Koning:
        loop(RECHT, false);
        loop(SCHUIN, false);
        voegRokadesToe(van, uit);
        break;
    }
}

void Stelling::voegPionzettenToe(const Veld& van, std::vector<Zet>& uit) const {
    const Kleur kleur = getStuk(van).kleur;
    const int stap = vooruit(kleur);
    const auto voegToe = [&](const Veld& naar) {
        if (naar.rij == thuisrij(tegenpartij(kleur))) {
            for (Soort soort : PROMOTIES) {
                uit.push_back({van, naar, soort});
            }
        } else {
            uit.push_back({van, naar});
        }
    };

    const Veld eentje{van.kolom, van.rij + stap};
    if (eentje.ligtOpBord() && getStuk(eentje).isLeeg()) {
        voegToe(eentje);
        const Veld twee{van.kolom, van.rij + 2 * stap};
        if (van.rij == thuisrij(kleur) + stap && getStuk(twee).isLeeg()) {
            voegToe(twee);
        }
    }
    for (int kant : {-1, 1}) {
        const Veld schuin{van.kolom + kant, van.rij + stap};
        if (!schuin.ligtOpBord()) {
            continue;
        }
        const Stuk doel = getStuk(schuin);
        if ((!doel.isLeeg() && doel.kleur != kleur) || (doel.isLeeg() && enPassant == schuin)) {
            voegToe(schuin);
        }
    }
}

void Stelling::voegRokadesToe(const Veld& van, std::vector<Zet>& uit) const {
    const Kleur kleur = getStuk(van).kleur;
    const Kleur vijand = tegenpartij(kleur);
    const int rij = thuisrij(kleur);
    if (van != Veld{4, rij} || isAangevallen(van, vijand)) {
        return;  // uit schaak mag je niet rokeren
    }
    const Rokade& mag = rokades[static_cast<std::size_t>(kleur)];
    const auto leeg = [&](int kolom) { return getStuk({kolom, rij}).isLeeg(); };
    const auto toren = [&](int kolom) { return getStuk({kolom, rij}) == Stuk{Soort::Toren, kleur}; };
    // De koning mag ook niet over een aangevallen veld gaan. Zijn eindveld wordt nagekeken in geldigeZettenVan().
    if (mag.kort && toren(7) && leeg(5) && leeg(6) && !isAangevallen({5, rij}, vijand)) {
        uit.push_back({van, {6, rij}});
    }
    if (mag.lang && toren(0) && leeg(1) && leeg(2) && leeg(3) && !isAangevallen({3, rij}, vijand)) {
        uit.push_back({van, {2, rij}});
    }
}

std::vector<Zet> Stelling::geldigeZettenVan(const Veld& veld) const {
    std::vector<Zet> zetten;
    if (!veld.ligtOpBord() || getStuk(veld).isLeeg() || getStuk(veld).kleur != beurt) {
        return zetten;
    }
    voegZettenToe(veld, zetten);
    // Na je zet mag je eigen koning niet schaak staan: probeer elke zet uit op een kopie.
    const auto laatKoningSchaak = [this](const Zet& zet) {
        Stelling kopie = *this;
        kopie.voerUit(zet);
        return kopie.isAangevallen(kopie.zoekKoning(beurt), tegenpartij(beurt));
    };
    zetten.erase(std::remove_if(zetten.begin(), zetten.end(), laatKoningSchaak), zetten.end());
    return zetten;
}

std::vector<Zet> Stelling::geldigeZetten() const {
    std::vector<Zet> alle;
    for (int rij = 0; rij < 8; ++rij) {
        for (int kolom = 0; kolom < 8; ++kolom) {
            const std::vector<Zet> zetten = geldigeZettenVan({kolom, rij});
            alle.insert(alle.end(), zetten.begin(), zetten.end());
        }
    }
    return alle;
}

bool Stelling::staatSchaak() const {
    return isAangevallen(zoekKoning(beurt), tegenpartij(beurt));
}

bool Stelling::isTeWeinigMateriaal() const {
    int paarden = 0;
    std::array<int, 2> lopers{0, 0};  // op witte en op zwarte velden
    for (int rij = 0; rij < 8; ++rij) {
        for (int kolom = 0; kolom < 8; ++kolom) {
            switch (getStuk({kolom, rij}).soort) {
            case Soort::Pion:
            case Soort::Toren:
            case Soort::Dame:
                return false;
            case Soort::Paard:
                ++paarden;
                break;
            case Soort::Loper:
                ++lopers[static_cast<std::size_t>((rij + kolom) % 2)];
                break;
            case Soort::Geen:
            case Soort::Koning:
                break;
            }
        }
    }
    // Eén paard of loper is te weinig, en ook lopers die allemaal op velden van dezelfde kleur staan.
    return paarden + lopers[0] + lopers[1] <= 1 || (paarden == 0 && (lopers[0] == 0 || lopers[1] == 0));
}

void Stelling::speel(const Zet& zet) {
    const std::vector<Zet> zetten = geldigeZettenVan(zet.van);
    if (std::find(zetten.begin(), zetten.end(), zet) == zetten.end()) {
        throw OngeldigeZet("Deze zet mag niet");
    }
    voerUit(zet);
}

Stelling Stelling::na(const Zet& zet) const {
    Stelling kopie = *this;
    kopie.voerUit(zet);
    return kopie;
}

void Stelling::voerUit(const Zet& zet) {
    const Stuk stuk = getStuk(zet.van);
    const bool slaat = !getStuk(zet.naar).isLeeg();
    const bool isPion = stuk.soort == Soort::Pion;

    op(zet.naar) = zet.promotie == Soort::Geen ? stuk : Stuk{zet.promotie, stuk.kleur};
    op(zet.van) = Stuk();
    if (isPion && enPassant == zet.naar) {
        op({zet.naar.kolom, zet.van.rij}) = Stuk();  // de geslagen pion staat naast het veld waar je begon
    }
    if (stuk.soort == Soort::Koning && std::abs(zet.naar.kolom - zet.van.kolom) == 2) {
        const bool kort = zet.naar.kolom == 6;
        op({kort ? 5 : 3, zet.van.rij}) = getStuk({kort ? 7 : 0, zet.van.rij});  // de toren springt over de koning
        op({kort ? 7 : 0, zet.van.rij}) = Stuk();
    }

    // Beweegt er iets van of naar het beginveld van een koning of toren, dan is die rokade voorgoed voorbij.
    for (const Veld& veld : {zet.van, zet.naar}) {
        for (Kleur kleur : {Kleur::Wit, Kleur::Zwart}) {
            Rokade& rokade = rokades[static_cast<std::size_t>(kleur)];
            if (veld.rij == thuisrij(kleur)) {
                rokade.kort = rokade.kort && veld.kolom != 4 && veld.kolom != 7;
                rokade.lang = rokade.lang && veld.kolom != 4 && veld.kolom != 0;
            }
        }
    }

    // En passant onthouden we alleen als er een pion klaarstaat om te slaan. Anders zouden twee gelijke stellingen
    // verschillend lijken bij het tellen van herhalingen.
    enPassant.reset();
    if (isPion && std::abs(zet.naar.rij - zet.van.rij) == 2) {
        for (int kant : {-1, 1}) {
            const Veld buur{zet.naar.kolom + kant, zet.naar.rij};
            if (buur.ligtOpBord() && getStuk(buur) == Stuk{Soort::Pion, tegenpartij(stuk.kleur)}) {
                enPassant = Veld{zet.van.kolom, (zet.van.rij + zet.naar.rij) / 2};
            }
        }
    }

    rustigeZetten = isPion || slaat ? 0 : rustigeZetten + 1;
    zetNummer += beurt == Kleur::Zwart ? 1 : 0;
    beurt = tegenpartij(beurt);
}

}  // namespace schaken
