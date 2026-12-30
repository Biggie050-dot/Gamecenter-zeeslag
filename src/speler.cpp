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
    naam = nieuweNaam.substr(begin, einde - begin + 1);
    if (naam.size() > 20) {
        // Een letter als é bestaat in UTF-8 uit meerdere bytes (de volgende beginnen met 10xxxxxx). Knip niet
        // middenin zo'n letter, anders verschijnt er een onleesbaar teken.
        std::size_t lengte = 20;
        while (lengte > 0 && (static_cast<unsigned char>(naam[lengte]) & 0xC0) == 0x80) {
            --lengte;
        }
        naam.resize(lengte);
    }
}

}  // namespace zeeslag::spelers
