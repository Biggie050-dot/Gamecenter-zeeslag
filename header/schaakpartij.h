#pragma once

#include <string>
#include <vector>

#include "stelling.h"

namespace schaken {

enum class Status { Bezig, Schaakmat, Pat, TeWeinigMateriaal, DrieKeerDezelfdeStelling, VijftigZetten };

/// Een volledige partij: de huidige stelling en alles wat ervoor kwam. Alleen zo kun je zien of een stelling al drie keer
/// voorkwam.
class SchaakPartij {
public:
    explicit SchaakPartij(const Stelling& begin = Stelling());

    const Stelling& getStelling() const { return stelling; }
    const std::vector<Zet>& getZetten() const { return zetten; }
    Status getStatus() const;
    /// Hoe vaak kwam deze stelling al voor in de partij?
    int aantalKeer(const Stelling& gezocht) const;
    bool isGedaan() const { return getStatus() != Status::Bezig; }
    /// Gooit OngeldigeZet als de zet niet mag of als de partij al gedaan is.
    void speel(const Zet& zet);

private:
    Stelling stelling;
    std::vector<Zet> zetten;
    std::vector<std::string> vorigeStellingen;
};

}  // namespace schaken
