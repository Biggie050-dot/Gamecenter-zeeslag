#include "computerspeler.h"

#include <stdexcept>

namespace zeeslag::spelers {

ComputerSpeler::ComputerSpeler(const std::string& naam) : Speler(naam), rng(std::random_device{}()), vrijeVakken() {}

logica::Coordinaat ComputerSpeler::kiesSchot(const logica::Bord& doelBord) {
    doelBord.vulVrijeVakken(vrijeVakken);
    return kiesWillekeurig(vrijeVakken);
}

void ComputerSpeler::plaatsVloot() {
    getBord().plaatsWillekeurig(rng);
}

logica::Coordinaat ComputerSpeler::kiesWillekeurig(const std::vector<logica::Coordinaat>& kandidaten) {
    if (kandidaten.empty()) {
        throw std::logic_error("Er is geen vrij vak meer om op te schieten");
    }
    std::uniform_int_distribution<std::size_t> keuze(0, kandidaten.size() - 1);
    return kandidaten[keuze(rng)];
}

}  // namespace zeeslag::spelers
