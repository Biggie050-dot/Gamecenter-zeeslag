#pragma once

#include "speler.h"

namespace zeeslag::spelers {

// Vereiste 4: 4. useful and correct inheritance (explain why)
// MensSpeler is een Speler: hij erft naam, eigen bord en de getters/setters en voegt alleen toe wat eigen is aan
// een mens: wachten op een klik. Spel kan hem daardoor behandelen als elke andere speler.
class MensSpeler : public Speler {
public:
    explicit MensSpeler(const std::string& naam);

    logica::Coordinaat kiesSchot(const logica::Bord& doelBord) override;
    bool wachtOpInvoer() const override { return true; }
    void ontvangInvoer(const logica::Coordinaat& vak) override;

private:
    logica::Coordinaat keuze;
    bool heeftKeuze;
};

}  // namespace zeeslag::spelers
