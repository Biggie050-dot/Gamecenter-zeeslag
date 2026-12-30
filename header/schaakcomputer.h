#pragma once

#include <atomic>
#include <random>
#include <vector>

#include "schaakpartij.h"

namespace schaken {

enum class Niveau { Makkelijk, Moeilijk };

/// Kiest zetten voor de computer. Hij kijkt een aantal zetten vooruit en gaat ervan uit dat jij telkens je beste zet speelt.
/// Elke stelling krijgt een score in honderdsten van een pion: positief is goed voor wie er aan zet is.
class SchaakComputer {
public:
    explicit SchaakComputer(Niveau niveau);

    /// Kiest een zet voor wie er aan zet is. Wordt gestopt true (vanuit een andere thread), dan stopt het zoeken meteen en
    /// krijg je de beste zet tot dan toe. Gooit std::logic_error als er geen enkele zet meer mogelijk is.
    Zet kiesZet(const SchaakPartij& partij, const std::atomic<bool>& gestopt);

private:
    struct Kandidaat {
        Zet zet;
        int score;
    };

    /// Zoekt met alfa-beta: zodra een zet zo goed is dat je tegenstander deze stelling nooit zou toelaten (score >= beta),
    /// hoeven we de andere zetten niet meer te bekijken. Dat scheelt het meeste werk.
    int zoek(const Stelling& stelling, int resterend, int alfa, int beta, int zettenDiep,
             const std::atomic<bool>& gestopt) const;
    /// Rekent aan het einde alle slagen nog uit, zodat de computer niet stopt midden in een ruil.
    int zoekSlagen(const Stelling& stelling, int alfa, int beta, const std::atomic<bool>& gestopt) const;

    int diepte;        // hoeveel zetten vooruit
    int marge;         // zetten die hoogstens zoveel slechter zijn dan de beste, maken ook kans
    bool rekentRuilUit;
    std::mt19937 rng;
};

}  // namespace schaken
