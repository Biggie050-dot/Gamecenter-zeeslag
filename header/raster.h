#pragma once

#include <array>
#include <cstddef>

#include "coordinaat.h"

namespace zeeslag::logica {

// Vereiste 34: 34. useful template function or class
// Raster<T> is een 10x10-rooster van gelijk welk type. Het Bord gebruikt Raster<Vak> voor de toestand van elk
// vak, de SlimmeComputer gebruikt Raster<int> als kansenkaart. Zonder template zouden we twee bijna identieke
// klassen met dezelfde indexberekening moeten schrijven.
template <typename T>
class Raster {
public:
    // Vereiste 30: 30. default values in function definition
    // Zonder argument begint elk vak op T{}. SlimmeComputer::kiesSchot() maakt zo een kansenkaart waarop alles op 0
    // staat. Bord geeft wel een beginwaarde mee (Vak::Water), zodat je daar meteen leest waarmee het bord begint.
    explicit Raster(const T& beginwaarde = T{}) { vakken.fill(beginwaarde); }

    T& op(const Coordinaat& c) { return vakken[index(c)]; }
    const T& op(const Coordinaat& c) const { return vakken[index(c)]; }

    void vul(const T& waarde) { vakken.fill(waarde); }

private:
    static std::size_t index(const Coordinaat& c) {
        return static_cast<std::size_t>(c.getRij() * Coordinaat::GROOTTE + c.getKolom());
    }

    // Vereiste 45: 45. useful container class
    // De 100 vakken van een rooster staan in één std::array. De grootte is altijd 10x10 en dus al bij het compileren
    // gekend: er is geen dynamisch geheugen nodig zoals bij std::vector, en een Raster kopiëren kopieert vanzelf alle
    // vakken mee.
    std::array<T, Coordinaat::GROOTTE * Coordinaat::GROOTTE> vakken;
};

}  // namespace zeeslag::logica
