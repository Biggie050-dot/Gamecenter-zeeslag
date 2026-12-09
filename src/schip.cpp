#include "schip.h"

#include <algorithm>

#include "fouten.h"

namespace zeeslag::logica {

Schip::Schip(const std::string& naam, int lengte)
    : naam(naam), lengte(static_cast<std::uint8_t>(lengte)), treffers(0) {
    if (lengte < 1 || lengte > Coordinaat::GROOTTE) {
        throw std::invalid_argument("Ongeldige scheepslengte: " + std::to_string(lengte));
    }
}

std::vector<Schip> Schip::standaardVloot() {
    return {Schip("Vliegdekschip", 5), Schip("Slagschip", 4), Schip("Kruiser", 3),
            Schip("Onderzeeër", 3), Schip("Torpedojager", 2)};
}

void Schip::plaats(const Coordinaat& begin, Richting richting) {
    std::vector<Coordinaat> nieuweVakken;
    nieuweVakken.reserve(lengte);
    for (int i = 0; i < lengte; ++i) {
        const int rij = begin.getRij() + (richting == Richting::Verticaal ? i : 0);
        const int kolom = begin.getKolom() + (richting == Richting::Horizontaal ? i : 0);
        if (!Coordinaat::ligtOpBord(rij, kolom)) {
            throw OngeldigePlaatsing(naam + " valt van het bord");
        }
        nieuweVakken.emplace_back(rij, kolom);
    }
    vakken = std::move(nieuweVakken);
    treffers = 0;
}

bool Schip::ligtOp(const Coordinaat& c) const {
    return std::find(vakken.begin(), vakken.end(), c) != vakken.end();
}

bool Schip::raak(const Coordinaat& c) {
    if (!ligtOp(c) || isGezonken()) {
        return false;
    }
    ++treffers;
    return true;
}

}  // namespace zeeslag::logica
