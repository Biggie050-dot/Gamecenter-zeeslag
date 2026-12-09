#include "bord.h"

#include <algorithm>

#include "fouten.h"

namespace zeeslag::logica {

Bord::Bord() : vakken(Vak::Water), schepen() {}

Bord::Bord(const Bord& ander) : vakken(ander.vakken), schepen(ander.schepen) {}

bool Bord::kanPlaatsen(const Schip& schip) const {
    if (!schip.isGeplaatst()) {
        return false;
    }
    // Vereiste 38: 38. at least 4 useful const references for variables
    // vak verwijst naar een element van de vakkenlijst van het schip: we lezen het alleen, dus een const
    // referentie vermijdt een kopie en garandeert dat we het schip hier niet per ongeluk wijzigen.
    for (const Coordinaat& vak : schip.getVakken()) {
        // Schepen mogen elkaar niet raken, ook niet diagonaal: controleer het vak en zijn 8 buren.
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dk = -1; dk <= 1; ++dk) {
                const int rij = vak.getRij() + dr;
                const int kolom = vak.getKolom() + dk;
                if (Coordinaat::ligtOpBord(rij, kolom) && vakken.op(Coordinaat(rij, kolom)) == Vak::Schip) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Vereiste 39: 39. at least 4 useful const references for functions
// plaatsSchip krijgt het schip als const referentie: het wordt niet gekopieerd bij de oproep (pas één keer
// bij het bewaren in de vloot) en de functie belooft het origineel van de oproeper niet te wijzigen.
void Bord::plaatsSchip(const Schip& schip) {
    if (!schip.isGeplaatst()) {
        throw OngeldigePlaatsing(schip.getNaam() + " heeft nog geen positie");
    }
    if (vlootCompleet()) {
        throw OngeldigePlaatsing("De vloot is al compleet");
    }
    if (!kanPlaatsen(schip)) {
        throw OngeldigePlaatsing(schip.getNaam() + " overlapt of raakt een ander schip");
    }
    for (const Coordinaat& vak : schip.getVakken()) {
        vakken.op(vak) = Vak::Schip;
    }
    schepen.push_back(schip);
}

void Bord::plaatsWillekeurig(std::mt19937& rng) {
    std::uniform_int_distribution<int> positie(0, Coordinaat::GROOTTE - 1);
    std::bernoulli_distribution verticaal(0.5);

    // Met de regel "schepen raken elkaar niet" kan een willekeurige opstelling vastlopen; begin dan opnieuw.
    while (true) {
        wis();
        bool gelukt = true;
        for (Schip schip : Schip::standaardVloot()) {
            bool geplaatst = false;
            for (int poging = 0; poging < 500 && !geplaatst; ++poging) {
                const Richting richting = verticaal(rng) ? Richting::Verticaal : Richting::Horizontaal;
                const int rij = positie(rng);
                const int kolom = positie(rng);
                const int eindRij = rij + (richting == Richting::Verticaal ? schip.getLengte() - 1 : 0);
                const int eindKolom = kolom + (richting == Richting::Horizontaal ? schip.getLengte() - 1 : 0);
                if (!Coordinaat::ligtOpBord(eindRij, eindKolom)) {
                    continue;
                }
                schip.plaats(Coordinaat(rij, kolom), richting);
                if (kanPlaatsen(schip)) {
                    plaatsSchip(schip);
                    geplaatst = true;
                }
            }
            if (!geplaatst) {
                gelukt = false;
                break;
            }
        }
        if (gelukt) {
            return;
        }
    }
}

void Bord::wis() {
    vakken.vul(Vak::Water);
    schepen.clear();
}

// Vereiste 29: 29. useful member function
// schiet() voert één schot uit volgens de spelregels: het controleert of het vak al beschoten is, markeert het
// als Mis of Raak, geeft de treffer door aan het juiste schip en meldt of dat schip daardoor gezonken is.
// Spel gebruikt het resultaat om de GUI bij te werken en te beslissen of het spel gedaan is.
SchotResultaat Bord::schiet(const Coordinaat& doel) {
    if (isBeschoten(doel)) {
        throw OngeldigSchot(doel.naam() + " is al beschoten");
    }
    Schip* geraakt = zoekSchip(doel);
    if (geraakt == nullptr) {
        vakken.op(doel) = Vak::Mis;
        return SchotResultaat::Mis;
    }
    vakken.op(doel) = Vak::Raak;
    geraakt->raak(doel);
    return geraakt->isGezonken() ? SchotResultaat::Gezonken : SchotResultaat::Raak;
}

bool Bord::isBeschoten(const Coordinaat& c) const {
    const Vak vak = vakken.op(c);
    return vak == Vak::Mis || vak == Vak::Raak;
}

// Vereiste 46: 46. useful usage of nullptr
// Niet op elk vak ligt een schip. Dan geven schipOp() en zoekSchip() nullptr terug; schiet() gebruikt dat om "mis" te herkennen
// en de GUI om te weten of er een gezonken schip getekend moet worden. nullptr is type-veilig, in tegenstelling
// tot 0 of NULL.
const Schip* Bord::schipOp(const Coordinaat& c) const {
    for (const Schip& schip : schepen) {
        if (schip.ligtOp(c)) {
            return &schip;
        }
    }
    return nullptr;
}

Schip* Bord::zoekSchip(const Coordinaat& c) {
    for (Schip& schip : schepen) {
        if (schip.ligtOp(c)) {
            return &schip;
        }
    }
    return nullptr;
}

// Vereiste 49: 49. useful usage of a lambda function
// std::all_of loopt over de vloot en vraagt voor elk schip of het gezonken is. De lambda zegt in één regel wat
// "gezonken" betekent, zonder dat we een aparte functie of een handgeschreven lus met een vlag nodig hebben.
bool Bord::alleSchepenGezonken() const {
    return !schepen.empty() &&
           std::all_of(schepen.begin(), schepen.end(), [](const Schip& schip) { return schip.isGezonken(); });
}

// Vereiste 43: 43. 2 useful (modern) call-by-references
// De oproeper geeft zijn eigen vector mee als referentie en vulVrijeVakken vult die met alle vakken die nog niet
// beschoten zijn. De ComputerSpeler hergebruikt zo bij elke beurt dezelfde vector; er wordt niets gekopieerd en
// er is geen pointer nodig die nullptr zou kunnen zijn.
void Bord::vulVrijeVakken(std::vector<Coordinaat>& uit) const {
    uit.clear();
    for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            const Coordinaat c(rij, kolom);
            if (!isBeschoten(c)) {
                uit.push_back(c);
            }
        }
    }
}

}  // namespace zeeslag::logica
