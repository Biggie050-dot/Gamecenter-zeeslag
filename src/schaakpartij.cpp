#include "schaakpartij.h"

#include <algorithm>

namespace schaken {

namespace {
/// De FEN zonder de twee tellers op het einde: twee stellingen zijn gelijk als dit deel gelijk is.
std::string zonderTellers(const Stelling& stelling) {
    const std::string fen = stelling.fen();
    return fen.substr(0, fen.rfind(' ', fen.rfind(' ') - 1));
}
}  // namespace

SchaakPartij::SchaakPartij(const Stelling& begin)
    : stelling(begin), zetten(), vorigeStellingen{zonderTellers(begin)} {}

Status SchaakPartij::getStatus() const {
    if (stelling.geldigeZetten().empty()) {
        return stelling.staatSchaak() ? Status::Schaakmat : Status::Pat;
    }
    if (stelling.isTeWeinigMateriaal()) {
        return Status::TeWeinigMateriaal;
    }
    if (aantalKeer(stelling) >= 3) {
        return Status::DrieKeerDezelfdeStelling;
    }
    return stelling.getRustigeZetten() >= 100 ? Status::VijftigZetten : Status::Bezig;  // 100 halve zetten = elk 50
}

int SchaakPartij::aantalKeer(const Stelling& gezocht) const {
    return static_cast<int>(std::count(vorigeStellingen.begin(), vorigeStellingen.end(), zonderTellers(gezocht)));
}

void SchaakPartij::speel(const Zet& zet) {
    if (isGedaan()) {
        throw OngeldigeZet("De partij is al gedaan");
    }
    stelling.speel(zet);
    zetten.push_back(zet);
    vorigeStellingen.push_back(zonderTellers(stelling));
}

}  // namespace schaken
