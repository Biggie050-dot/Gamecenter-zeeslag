#pragma once

#include <random>
#include <vector>

#include "speler.h"

namespace zeeslag::spelers {

// Vereiste 7: 7. useful and correct base class
// ComputerSpeler is een volwaardige, bruikbare klasse: de makkelijke tegenstander, die willekeurig op een vrij vak
// schiet. Tegelijk is ze de basisklasse van SlimmeComputer, die de random-generator en de opstelling van de vloot
// erft en alleen de keuze van het schot slimmer maakt.
class ComputerSpeler : public Speler {
public:
    // Vereiste 30: 30. default values in function definition
    // Een computerspeler heet standaard "Computer". In het menu maken we hem zonder naam aan; in tests kunnen we
    // een herkenbare naam meegeven.
    explicit ComputerSpeler(const std::string& naam = "Computer");

    logica::Coordinaat kiesSchot(const logica::Bord& doelBord) override;

    /// Zet de eigen vloot op een willekeurige geldige plaats.
    void plaatsVloot();

protected:
    logica::Coordinaat kiesWillekeurig(const std::vector<logica::Coordinaat>& kandidaten);

    std::mt19937 rng;

private:
    std::vector<logica::Coordinaat> vrijeVakken;  // hergebruikt bij elke beurt
};

}  // namespace zeeslag::spelers
