// Vereiste 13: 13. correct protections (for header files)
// #pragma once zorgt dat elke header maar één keer per vertaaleenheid wordt ingelezen. coordinaat.h wordt
// bijvoorbeeld via raster.h, schip.h én bord.h ingesloten; zonder bescherming zou de klasse dubbel gedefinieerd zijn.
#pragma once

#include <cstdint>
#include <ostream>
#include <string>

// Vereiste 36: 36. everything in one or more self-made useful namespace(s)
// Elk spel heeft zijn eigen namespace: zeeslag en schaken. Wat ze delen, staat in namespace gamecenter. Zeeslag is nog eens
// opgesplitst in logica (spelregels, zonder Qt), spelers, gui, netwerk en opslag.
// Zo botst bv. onze klasse Spel of Vak nooit met namen uit Qt of de standaardbibliotheek, en zie je meteen
// tot welke laag een klasse behoort.
namespace zeeslag::logica {

/// Eén vak op het 10x10-bord, bv. "B7" (rij B, kolom 7).
class Coordinaat {
public:
    static constexpr int GROOTTE = 10;  // het bord is GROOTTE x GROOTTE vakken

    // Vereiste 21: 21. at least 2 default constructors
    // Een standaardcoördinaat (A1) is nodig omdat containers zoals std::array<Coordinaat, N> en QFuture<Coordinaat>
    // (het schot van de computer, berekend in een thread) eerst een leeg object aanmaken.
    Coordinaat();

    // Vereiste 22: 22. at least 2 parameterized constructors
    // Maakt een vak aan uit rij en kolom en controleert meteen of het op het bord ligt, zodat er nooit een
    // coördinaat buiten het bord kan bestaan.
    Coordinaat(int rij, int kolom);

    // Vereiste 23: 23. at least 2 copy constructors
    // Coördinaten worden voortdurend gekopieerd: in de vakkenlijst van een Schip, als resultaat van kiesSchot()
    // en als argument van het signaal schotGelost. De kopie neemt rij en kolom gewoon over.
    Coordinaat(const Coordinaat& ander);
    Coordinaat& operator=(const Coordinaat& ander) = default;

    int getRij() const { return rij; }
    int getKolom() const { return kolom; }

    static bool ligtOpBord(int rij, int kolom);

    /// "B7"-notatie voor statusbalk, log en (later) netwerkberichten.
    std::string naam() const;
    /// Omgekeerde van naam(): "B7" -> Coordinaat(1, 6). Gooit std::invalid_argument bij ongeldige tekst.
    static Coordinaat vanTekst(const std::string& tekst);

    bool operator==(const Coordinaat& ander) const;
    bool operator!=(const Coordinaat& ander) const { return !(*this == ander); }

    // Vereiste 35: 35. useful friend function or class
    // operator<< moet als vrije functie bestaan (links staat de stream, niet de Coordinaat). Als friend mag hij
    // rechtstreeks de private velden rij en kolom lezen om "B7" te schrijven, zonder dat we daarvoor extra
    // publieke functies moeten toevoegen.
    friend std::ostream& operator<<(std::ostream& uit, const Coordinaat& c);

private:
    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // Rij en kolom liggen altijd tussen 0 en 9; std::uint8_t (1 byte) volstaat dus in plaats van int (4 bytes).
    // Een Coordinaat is daardoor 2 bytes groot; de computer kopieert er bij elke beurt honderden van.
    std::uint8_t rij;
    std::uint8_t kolom;
};

}  // namespace zeeslag::logica
