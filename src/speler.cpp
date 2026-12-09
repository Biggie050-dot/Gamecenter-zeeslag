#include "speler.h"

#include <stdexcept>

namespace zeeslag::spelers {

Speler::Speler(const std::string& naam) : naam(), bord() {
    setNaam(naam);
}

void Speler::verwerkResultaat(const logica::Coordinaat& /*schot*/, logica::SchotResultaat /*resultaat*/) {}

void Speler::ontvangInvoer(const logica::Coordinaat& /*vak*/) {}

void Speler::setNaam(const std::string& nieuweNaam) {
    const auto begin = nieuweNaam.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        throw std::invalid_argument("De naam van een speler mag niet leeg zijn");
    }
    const auto einde = nieuweNaam.find_last_not_of(" \t");
    naam = nieuweNaam.substr(begin, einde - begin + 1).substr(0, 20);
}

}  // namespace zeeslag::spelers
