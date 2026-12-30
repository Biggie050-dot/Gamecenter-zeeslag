#pragma once

#include <string>

#include "bord.h"
#include "coordinaat.h"

namespace zeeslag::spelers {

// Vereiste 8: 8. useful and correct abstract base class
// Een "algemene speler" kan geen schot kiezen: een mens klikt (in het venster of op de website) en de computer rekent.
// Daarom is kiesSchot() pure virtual en kan Speler zelf niet aangemaakt worden. Wat wél voor iedereen hetzelfde is
// (naam, eigen bord), staat hier één keer.
//
// Vereiste 2: 2. useful and correct abstraction (explain why)
// Spel werkt alleen met deze interface: "geef me een schot" en "dit was het resultaat". Hoe een speler zijn schot
// bepaalt, zit verborgen in de subklassen. Daardoor bevat Spel geen enkele if op het type speler.
class Speler {
public:
    explicit Speler(const std::string& naam);

    // Vereiste 24: 24. at least 2 destructors
    // De destructor is virtual omdat Spel zijn spelers bewaart als std::unique_ptr<Speler>. Bij het opruimen moet
    // de destructor van de echte subklasse (bv. SlimmeComputer met zijn resterende scheepslengtes) lopen; zonder virtual zou
    // alleen ~Speler() lopen en is het gedrag ongedefinieerd.
    virtual ~Speler() = default;

    Speler(const Speler&) = delete;
    Speler& operator=(const Speler&) = delete;

    /// Kiest het volgende vak om op te schieten. doelBord is het bord van de tegenstander.
    virtual logica::Coordinaat kiesSchot(const logica::Bord& doelBord) = 0;

    // Vereiste 9: 9. useful and correct virtual function
    // Na elk schot krijgt de schutter het resultaat te horen. Standaard doet een speler daar niets mee (een mens
    // ziet het op het scherm), maar SlimmeComputer overschrijft deze functie om na een treffer rond dat vak te
    // gaan zoeken. Spel roept altijd dezelfde functie op, ongeacht wie er schoot.
    virtual void verwerkResultaat(const logica::Coordinaat& schot, logica::SchotResultaat resultaat);

    /// Moet Spel wachten op een klik in de GUI? Alleen voor MensSpeler.
    virtual bool wachtOpInvoer() const { return false; }
    /// Geeft een klik uit de GUI door. Spelers die niet op invoer wachten, negeren die.
    virtual void ontvangInvoer(const logica::Coordinaat& vak);

    // Vereiste 32: 32. useful getters and setters for member variables
    // getNaam() geeft de naam terug voor de statusbalk en de overwinningsmelding. Met setNaam() krijgt je tegenstander
    // de naam die je vriend op de website invulde. Ze doet meer dan gewoon toekennen: spaties vooraan en achteraan gaan
    // weg, een lege naam wordt geweigerd en een te lange naam wordt ingekort tot 20 bytes, zodat hij altijd in het
    // venster past.
    const std::string& getNaam() const { return naam; }
    void setNaam(const std::string& nieuweNaam);

    logica::Bord& getBord() { return bord; }
    const logica::Bord& getBord() const { return bord; }

private:
    std::string naam;
    logica::Bord bord;
};

}  // namespace zeeslag::spelers
