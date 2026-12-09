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
    // Zonder argument staat elk vak op T{} (Vak::Water voor het bord, 0 voor de kansenkaart). Wie een andere
    // beginwaarde wil, geeft ze gewoon mee.
    explicit Raster(const T& beginwaarde = T{}) { vakken.fill(beginwaarde); }

    T& op(const Coordinaat& c) { return vakken[index(c)]; }
    const T& op(const Coordinaat& c) const { return vakken[index(c)]; }

    void vul(const T& waarde) { vakken.fill(waarde); }

private:
    static std::size_t index(const Coordinaat& c) {
        return static_cast<std::size_t>(c.getRij() * Coordinaat::GROOTTE + c.getKolom());
    }

    // Vereiste 45: 45. useful container class
    // std::array heeft een vaste grootte (100 vakken) die al bij het compileren gekend is: geen dynamisch
    // geheugen nodig, en kopiëren (bv. bij Bord(const Bord&)) gaat vanzelf.
    std::array<T, Coordinaat::GROOTTE * Coordinaat::GROOTTE> vakken;
};

}  // namespace zeeslag::logica
