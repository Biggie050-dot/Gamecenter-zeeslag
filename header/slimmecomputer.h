#pragma once

#include <vector>

#include "computerspeler.h"
#include "raster.h"

namespace zeeslag::spelers {

/// Moeilijke tegenstander. Berekent voor elk vrij vak hoeveel nog mogelijke posities van de resterende schepen erover
/// lopen (kansenkaart) en schiet op het vak met de hoogste kans. Na een treffer telt hij alleen posities die door
/// die treffer lopen, zodat hij het schip afmaakt. Hij gebruikt enkel wat een echte speler ook weet: mis, raak
/// en welke schepen gezonken zijn.
class SlimmeComputer : public ComputerSpeler {
public:
    explicit SlimmeComputer(const std::string& naam = "Slimme computer");

    logica::Coordinaat kiesSchot(const logica::Bord& doelBord) override;
    void verwerkResultaat(const logica::Coordinaat& schot, logica::SchotResultaat resultaat) override;

    /// Vult kaart met het gewicht van elk vak. Publiek zodat de unit tests het kunnen nakijken.
    void berekenKansen(const logica::Bord& doelBord, logica::Raster<int>& kaart) const;

private:
    void verwerkGezonken(const logica::Coordinaat& schot);

    std::vector<int> resterendeLengtes;
    logica::Raster<bool> openTreffer;   // geraakt, maar het schip is nog niet gezonken
    logica::Raster<bool> uitgesloten;   // naast een gezonken schip: daar kan geen schip meer liggen
};

}  // namespace zeeslag::spelers
