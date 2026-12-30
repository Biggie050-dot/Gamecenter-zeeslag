#include "coordinaat.h"

#include <cctype>
#include <stdexcept>

namespace zeeslag::logica {

// Vereiste 26: 26. constructor forwarding
// De standaardconstructor stuurt door naar Coordinaat(0, 0). Zo staat de controle of een vak op het bord ligt
// op één enkele plek, in de constructor met parameters.
Coordinaat::Coordinaat() : Coordinaat(0, 0) {}

// Vereiste 25: 25. member initialization in constructors (the stuff behind a colon)
// rij en kolom worden in de initialisatielijst gezet in plaats van eerst standaard aangemaakt en daarna
// overschreven. Voor de omzetting naar uint8_t controleren we eerst het bereik, anders zou bv. -1 stilletjes 255 worden.
Coordinaat::Coordinaat(int rij, int kolom)
    : rij(static_cast<std::uint8_t>(rij)), kolom(static_cast<std::uint8_t>(kolom)) {
    if (!ligtOpBord(rij, kolom)) {
        throw std::out_of_range("Vak (" + std::to_string(rij) + ", " + std::to_string(kolom) + ") ligt buiten het bord");
    }
}

Coordinaat::Coordinaat(const Coordinaat& ander) : rij(ander.rij), kolom(ander.kolom) {}

bool Coordinaat::ligtOpBord(int rij, int kolom) {
    return rij >= 0 && rij < GROOTTE && kolom >= 0 && kolom < GROOTTE;
}

// Vereiste 44: 44. useful string class usage (c++ functionality)
// naam() bouwt met std::string "B7" op voor de statusbalk, het bewaarde spel en de website. vanTekst() doet het
// omgekeerde en controleert de invoer met size(), toupper en std::stoi, want een schot van de website of uit een
// bestand kan onzin bevatten.
std::string Coordinaat::naam() const {
    std::string resultaat(1, static_cast<char>('A' + rij));
    resultaat += std::to_string(kolom + 1);
    return resultaat;
}

Coordinaat Coordinaat::vanTekst(const std::string& tekst) {
    if (tekst.size() < 2 || tekst.size() > 3) {
        throw std::invalid_argument("Ongeldige coördinaat: '" + tekst + "'");
    }
    const int rij = std::toupper(static_cast<unsigned char>(tekst.front())) - 'A';
    const std::string cijfers = tekst.substr(1);
    for (char teken : cijfers) {
        if (!std::isdigit(static_cast<unsigned char>(teken))) {
            throw std::invalid_argument("Ongeldige coördinaat: '" + tekst + "'");
        }
    }
    const int kolom = std::stoi(cijfers) - 1;
    if (!ligtOpBord(rij, kolom)) {
        throw std::invalid_argument("Coördinaat buiten het bord: '" + tekst + "'");
    }
    return Coordinaat(rij, kolom);
}

bool operator==(const Coordinaat& a, const Coordinaat& b) {
    return a.rij == b.rij && a.kolom == b.kolom;
}

std::ostream& operator<<(std::ostream& uit, const Coordinaat& c) {
    return uit << static_cast<char>('A' + c.rij) << (c.kolom + 1);
}

}  // namespace zeeslag::logica
