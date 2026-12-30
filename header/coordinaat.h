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
    // Soms is er al een Coordinaat nodig voor er een vak gekozen is. MensSpeler heeft bijvoorbeeld een lid keuze dat
    // pas echt ingevuld wordt als je klikt, en Zee3D::vakOnder() vult een bestaande Coordinaat in. Die starten allebei
    // op het geldige vak A1.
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

    /// "B7"-notatie voor de statusbalk, het bewaarde spel en de website.
    std::string naam() const;
    /// Omgekeerde van naam(): "B7" -> Coordinaat(1, 6). Gooit std::invalid_argument bij ongeldige tekst.
    static Coordinaat vanTekst(const std::string& tekst);

    // Vereiste 35: 35. useful friend function or class
    // Twee vakken zijn gelijk als rij en kolom gelijk zijn. operator== is een vrije functie, zodat links en rechts van
    // == op dezelfde manier behandeld worden. Als friend mag hij de private velden rij en kolom rechtstreeks
    // vergelijken. Schip::ligtOp() heeft dit nodig: std::find zoekt met == of een schot op een vak van het schip valt.
    friend bool operator==(const Coordinaat& a, const Coordinaat& b);
    friend bool operator!=(const Coordinaat& a, const Coordinaat& b) { return !(a == b); }
    /// Schrijft "B7" naar een stream.
    friend std::ostream& operator<<(std::ostream& uit, const Coordinaat& c);

private:
    // Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
    // Rij en kolom liggen altijd tussen 0 en 9; std::uint8_t (1 byte) volstaat dus in plaats van int (4 bytes).
    // Een Coordinaat is daardoor 2 bytes groot; de computer kopieert er bij elke beurt honderden van.
    std::uint8_t rij;
    std::uint8_t kolom;
};

}  // namespace zeeslag::logica
