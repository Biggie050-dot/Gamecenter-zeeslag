#include "mensspeler.h"

#include <stdexcept>

namespace zeeslag::spelers {

// Vereiste 25: 25. member initialization in constructors (the stuff behind a colon)
// De basisklasse Speler kan alleen via de initialisatielijst een naam krijgen (ze heeft geen standaardconstructor).
// keuze en heeftKeuze krijgen er ook meteen hun beginwaarde, zodat kiesSchot() nooit een onbepaalde waarde leest.
MensSpeler::MensSpeler(const std::string& naam) : Speler(naam), keuze(), heeftKeuze(false) {}

void MensSpeler::ontvangInvoer(const logica::Coordinaat& vak) {
    keuze = vak;
    heeftKeuze = true;
}

logica::Coordinaat MensSpeler::kiesSchot(const logica::Bord& /*doelBord*/) {
    if (!heeftKeuze) {
        throw std::logic_error("MensSpeler heeft nog geen vak gekozen");
    }
    heeftKeuze = false;
    return keuze;
}

}  // namespace zeeslag::spelers
