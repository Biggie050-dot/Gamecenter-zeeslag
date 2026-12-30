#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "coordinaat.h"

namespace zeeslag::logica {

enum class Richting { Horizontaal, Verticaal };

class Schip {
public:
    // Vereiste 22: 22. at least 2 parameterized constructors
    // Een schip heeft altijd een naam en een lengte (bv. "Kruiser", 3); zonder die twee is het geen geldig schip,
    // daarom is er bewust geen standaardconstructor.
    Schip(const std::string& naam, int lengte);

    /// De vijf schepen van een standaardvloot: lengtes 5, 4, 3, 3 en 2.
    static std::vector<Schip> standaardVloot();

    /// Berekent de vakken vanaf begin in de gegeven richting. Gooit OngeldigePlaatsing als het schip van het bord valt.
    void plaats(const Coordinaat& begin, Richting richting);

    bool ligtOp(const Coordinaat& c) const;
    /// Registreert een treffer als c een vak van dit schip is. Geeft true terug bij een treffer.
    bool raak(const Coordinaat& c);

    // Vereiste 33: 33. correct usage of inline function
    // isGezonken() is één vergelijking en wordt na elk schot voor elk schip opgeroepen (o.a. in
    // Bord::alleSchepenGezonken). Omdat de definitie in de klasse staat, is ze impliciet inline: de compiler kan
    // de oproep vervangen door de vergelijking zelf.
    bool isGezonken() const { return treffers >= lengte; }

    // Vereiste 39: 39. at least 4 useful const references for functions
    // getNaam() en getVakken() geven een const referentie terug: de GUI kan naam en vakken lezen zonder dat de
    // string of de vector bij elke paintEvent gekopieerd wordt, en zonder dat ze het schip kan wijzigen.
    const std::string& getNaam() const { return naam; }
    const std::vector<Coordinaat>& getVakken() const { return vakken; }
    int getLengte() const { return lengte; }
    int getTreffers() const { return treffers; }
    bool isGeplaatst() const { return !vakken.empty(); }

private:
    std::string naam;
    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // Een schip is hoogstens 5 vakken lang en kan dus hoogstens 5 keer geraakt worden. Voor lengte en treffers volstaat
    // daarom telkens 1 byte (std::uint8_t is een unsigned char) in plaats van de 4 bytes van een int.
    std::uint8_t lengte;
    // Vereiste 31: 31. useful member variabel
    // treffers onthoudt hoeveel vakken van dit schip al geraakt zijn. Daarmee beslist isGezonken() of het
    // schip gezonken is, wat bepaalt of het spel gedaan is.
    std::uint8_t treffers;
    std::vector<Coordinaat> vakken;
};

}  // namespace zeeslag::logica
