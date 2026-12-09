#include "slimmecomputer.h"

#include <algorithm>

namespace zeeslag::spelers {

using logica::Coordinaat;

namespace {
std::vector<int> lengtesVanVloot() {
    std::vector<int> lengtes;
    for (const logica::Schip& schip : logica::Schip::standaardVloot()) {
        lengtes.push_back(schip.getLengte());
    }
    return lengtes;
}
}  // namespace

// Vereiste 26: 26. constructor forwarding
// SlimmeComputer zet zelf niets op voor de random-generator of het bord: dat stuurt hij door naar de
// constructor van ComputerSpeler. Hij initialiseert alleen zijn eigen kennis over de vloot van de tegenstander.
SlimmeComputer::SlimmeComputer(const std::string& naam)
    : ComputerSpeler(naam), resterendeLengtes(lengtesVanVloot()), openTreffer(false), uitgesloten(false) {}

// Vereiste 43: 43. 2 useful (modern) call-by-references
// kaart wordt als referentie meegegeven en hier ingevuld: de oproeper bezit het rooster en kan het daarna lezen
// (kiesSchot kiest het hoogste vak, de unit test controleert de waarden). Een Raster<int> van 100 getallen wordt
// zo niet bij elke beurt gekopieerd.
void SlimmeComputer::berekenKansen(const logica::Bord& doelBord, logica::Raster<int>& kaart) const {
    kaart.vul(0);
    bool aanHetJagen = false;
    for (int rij = 0; rij < Coordinaat::GROOTTE && !aanHetJagen; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            if (openTreffer.op(Coordinaat(rij, kolom))) {
                aanHetJagen = true;
                break;
            }
        }
    }

    for (int lengte : resterendeLengtes) {
        for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
            for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
                for (int verticaal = 0; verticaal <= 1; ++verticaal) {
                    const int eindRij = rij + (verticaal ? lengte - 1 : 0);
                    const int eindKolom = kolom + (verticaal ? 0 : lengte - 1);
                    if (!Coordinaat::ligtOpBord(eindRij, eindKolom)) {
                        continue;
                    }
                    // Kan het schip hier liggen, gegeven wat we al weten?
                    bool mogelijk = true;
                    int treffersInPositie = 0;
                    for (int i = 0; i < lengte && mogelijk; ++i) {
                        const Coordinaat vak(rij + (verticaal ? i : 0), kolom + (verticaal ? 0 : i));
                        if (openTreffer.op(vak)) {
                            ++treffersInPositie;
                        } else if (doelBord.isBeschoten(vak) || uitgesloten.op(vak)) {
                            mogelijk = false;
                        }
                    }
                    if (!mogelijk || (aanHetJagen && treffersInPositie == 0)) {
                        continue;
                    }
                    const int gewicht = aanHetJagen ? 10 * treffersInPositie : 1;
                    for (int i = 0; i < lengte; ++i) {
                        const Coordinaat vak(rij + (verticaal ? i : 0), kolom + (verticaal ? 0 : i));
                        if (!doelBord.isBeschoten(vak)) {
                            kaart.op(vak) += gewicht;
                        }
                    }
                }
            }
        }
    }
}

logica::Coordinaat SlimmeComputer::kiesSchot(const logica::Bord& doelBord) {
    logica::Raster<int> kaart(0);
    berekenKansen(doelBord, kaart);

    int hoogste = 0;
    std::vector<Coordinaat> besteVakken;
    for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            const Coordinaat vak(rij, kolom);
            const int kans = kaart.op(vak);
            if (kans > hoogste) {
                hoogste = kans;
                besteVakken.clear();
            }
            if (kans == hoogste && kans > 0) {
                besteVakken.push_back(vak);
            }
        }
    }
    if (besteVakken.empty()) {
        return ComputerSpeler::kiesSchot(doelBord);  // zou niet mogen voorkomen; val terug op willekeurig
    }
    return kiesWillekeurig(besteVakken);
}

void SlimmeComputer::verwerkResultaat(const logica::Coordinaat& schot, logica::SchotResultaat resultaat) {
    if (resultaat == logica::SchotResultaat::Mis) {
        return;
    }
    openTreffer.op(schot) = true;
    if (resultaat == logica::SchotResultaat::Gezonken) {
        verwerkGezonken(schot);
    }
}

void SlimmeComputer::verwerkGezonken(const logica::Coordinaat& schot) {
    // Schepen raken elkaar niet, dus alle open treffers die aan dit schot vastzitten horen bij het gezonken schip.
    std::vector<Coordinaat> schip{schot};
    openTreffer.op(schot) = false;
    for (std::size_t i = 0; i < schip.size(); ++i) {
        const Coordinaat huidig = schip[i];
        const int buren[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        for (const auto& buur : buren) {
            const int rij = huidig.getRij() + buur[0];
            const int kolom = huidig.getKolom() + buur[1];
            if (Coordinaat::ligtOpBord(rij, kolom) && openTreffer.op(Coordinaat(rij, kolom))) {
                openTreffer.op(Coordinaat(rij, kolom)) = false;
                schip.emplace_back(rij, kolom);
            }
        }
    }

    // Rond een gezonken schip kan geen ander schip liggen.
    // Vereiste 38: 38. at least 4 useful const references for variables
    // vak verwijst naar een vak van het zojuist gezonken schip. We lezen alleen rij en kolom om de buren uit te sluiten,
    // dus een const referentie volstaat en voorkomt dat we de lijst per ongeluk wijzigen terwijl we erover lopen.
    for (const Coordinaat& vak : schip) {
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dk = -1; dk <= 1; ++dk) {
                if (Coordinaat::ligtOpBord(vak.getRij() + dr, vak.getKolom() + dk)) {
                    uitgesloten.op(Coordinaat(vak.getRij() + dr, vak.getKolom() + dk)) = true;
                }
            }
        }
    }

    const auto gevonden = std::find(resterendeLengtes.begin(), resterendeLengtes.end(), static_cast<int>(schip.size()));
    if (gevonden != resterendeLengtes.end()) {
        resterendeLengtes.erase(gevonden);
    }
}

}  // namespace zeeslag::spelers
