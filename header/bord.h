#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "coordinaat.h"
#include "raster.h"
#include "schip.h"

namespace zeeslag::logica {

/// Toestand van één vak. Water en Schip zijn nog niet beschoten, Mis en Raak wel.
enum class Vak : std::uint8_t { Water, Schip, Mis, Raak };

enum class SchotResultaat { Mis, Raak, Gezonken };

// Vereiste 6: 6. useful and correct object composition (explain why)
// Een Bord bestaat uit een Raster<Vak> (de 100 vakken) en een std::vector<Schip> (de vloot). Het bord is eigenaar
// van beide: ze worden mee aangemaakt, gekopieerd en opgeruimd met het bord. Zo kan Bord::schiet() in één
// functie het vak aanpassen én de treffer aan het juiste schip doorgeven.
//
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// vakken en schepen zijn private. Van buitenaf kan het bord alleen via plaatsSchip() en schiet() veranderen,
// en die controleren alle spelregels (niet overlappen, niet tegen elkaar, niet twee keer op hetzelfde vak).
// Daardoor kan een bord nooit in een ongeldige toestand raken, wat de GUI of de computer ook probeert.
class Bord {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // Een nieuw bord is leeg: 100 vakken water en nog geen schepen. Elke Speler krijgt zo'n leeg bord en
    // plaatst daarna zijn vloot.
    Bord();

    // Vereiste 23: 23. at least 2 copy constructors
    // De SlimmeComputer en de unit tests werken op een kopie van een bord, zodat ze kunnen uitproberen zonder het
    // echte spelbord te wijzigen. De kopie neemt vakken en schepen over; omdat het bord geen pointers naar zijn
    // schepen bewaart, is een gewone ledenkopie veilig.
    Bord(const Bord& ander);
    Bord& operator=(const Bord& ander) = default;

    /// Gooit OngeldigePlaatsing als het schip niet geplaatst is, overlapt of tegen een ander schip ligt.
    void plaatsSchip(const Schip& schip);
    bool kanPlaatsen(const Schip& schip) const;
    /// Plaatst de vijf schepen van de standaardvloot op willekeurige geldige plaatsen.
    void plaatsWillekeurig(std::mt19937& rng);
    void wis();

    /// Gooit OngeldigSchot als het vak al beschoten werd.
    SchotResultaat schiet(const Coordinaat& doel);

    Vak getVak(const Coordinaat& c) const { return vakken.op(c); }
    bool isBeschoten(const Coordinaat& c) const;
    const Schip* schipOp(const Coordinaat& c) const;
    bool alleSchepenGezonken() const;
    bool vlootCompleet() const { return schepen.size() == Schip::standaardVloot().size(); }
    void vulVrijeVakken(std::vector<Coordinaat>& uit) const;
    const std::vector<Schip>& getSchepen() const { return schepen; }

private:
    Schip* zoekSchip(const Coordinaat& c);

    Raster<Vak> vakken;
    std::vector<Schip> schepen;
};

}  // namespace zeeslag::logica
