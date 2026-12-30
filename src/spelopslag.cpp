#include "spelopslag.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

#include "computerspeler.h"
#include "mensspeler.h"
#include "slimmecomputer.h"

namespace zeeslag::opslag {

using logica::Bord;
using logica::Coordinaat;
using nlohmann::json;

namespace {

constexpr int VERSIE = 1;  // verhoog dit getal als de opbouw van het bestand verandert

std::vector<std::string> beschotenVakken(const Bord& bord) {
    std::vector<std::string> namen;
    for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            const Coordinaat vak(rij, kolom);
            if (bord.isBeschoten(vak)) {
                namen.push_back(vak.naam());
            }
        }
    }
    return namen;
}

json spelerNaarJson(const spelers::Speler& speler) {
    json schepen = json::array();
    for (const logica::Schip& schip : speler.getBord().getSchepen()) {
        const std::vector<Coordinaat>& vakken = schip.getVakken();
        schepen.push_back({{"lengte", schip.getLengte()},
                           {"begin", vakken.front().naam()},
                           {"verticaal", vakken.front().getKolom() == vakken.back().getKolom()}});
    }
    return {{"naam", speler.getNaam()}, {"schepen", schepen}, {"schoten", beschotenVakken(speler.getBord())}};
}

/// Zet de vloot van een speler terug op zijn bord.
void leesVloot(const json& gegevens, spelers::Speler& speler) {
    const json& schepen = gegevens.at("schepen");
    std::vector<logica::Schip> vloot = logica::Schip::standaardVloot();
    if (schepen.size() != vloot.size()) {
        throw OpslagFout("Het bewaarde spel heeft niet het juiste aantal schepen");
    }
    for (std::size_t i = 0; i < vloot.size(); ++i) {
        if (schepen.at(i).at("lengte").get<int>() != vloot[i].getLengte()) {
            throw OpslagFout("Het bewaarde spel heeft een onbekend schip");
        }
        vloot[i].plaats(Coordinaat::vanTekst(schepen.at(i).at("begin").get<std::string>()),
                        schepen.at(i).at("verticaal").get<bool>() ? logica::Richting::Verticaal
                                                                  : logica::Richting::Horizontaal);
        speler.getBord().plaatsSchip(vloot[i]);
    }
}

/// Speelt de bewaarde schoten opnieuw af. De schutter hoort elk resultaat, zodat de slimme computer opnieuw leert welke
/// schepen hij al geraakt of gezonken heeft. Geeft terug hoeveel schoten er gelost zijn.
int speelSchotenAf(const json& gegevens, spelers::Speler& doelwit, spelers::Speler& schutter) {
    for (const json& tekst : gegevens.at("schoten")) {
        const Coordinaat vak = Coordinaat::vanTekst(tekst.get<std::string>());
        schutter.verwerkResultaat(vak, doelwit.getBord().schiet(vak));
    }
    return static_cast<int>(gegevens.at("schoten").size());
}

}  // namespace

SpelOpslag::SpelOpslag(const std::filesystem::path& bestand) : bestand(bestand) {}

bool SpelOpslag::bestaat() const {
    std::error_code fout;
    return std::filesystem::is_regular_file(bestand, fout);
}

// Vereiste 47: 47. useful usage of (modern) file-I/O
// Het spel wordt bewaard met std::filesystem (C++17) en std::ofstream. We schrijven eerst een tijdelijk bestand en geven
// dat pas de echte naam als alles geschreven is. Valt de pc uit tijdens het bewaren, dan blijft het vorige bewaarde spel
// heel. ofstream sluit het bestand zelf aan het einde van zijn blok, ook als er een fout optreedt.
void SpelOpslag::bewaar(const Spel& spel, bool moeilijk) const {
    if (!spel.isGestart() || spel.isGedaan()) {
        throw OpslagFout("Je kunt alleen een spel bewaren dat bezig is");
    }
    try {
        const json gegevens = {{"versie", VERSIE},
                               {"moeilijk", moeilijk},
                               {"jij", spelerNaarJson(spel.getSpeler(0))},
                               {"computer", spelerNaarJson(spel.getSpeler(1))}};

        std::filesystem::create_directories(bestand.parent_path());
        std::filesystem::path tijdelijk = bestand;
        tijdelijk += ".tmp";
        {
            std::ofstream uit(tijdelijk);
            uit.exceptions(std::ios::failbit | std::ios::badbit);
            uit << gegevens.dump(4) << std::endl;
        }
        std::filesystem::rename(tijdelijk, bestand);
    } catch (const std::exception& fout) {
        throw OpslagFout(std::string("Het spel kon niet bewaard worden: ") + fout.what());
    }
}

// Vereiste 58: 58. useful (non trivial) usage of an external library (not Qt)
// nlohmann/json zet het hele spel om naar leesbare JSON en terug: een object met twee spelers, elk met een lijst schepen
// en een lijst schoten. De bibliotheek controleert ook het bestand: ontbreekt er een veld of heeft het een verkeerd type,
// dan gooien at() en get() een fout. De schepen en schoten gaan daarna door Bord, dat de spelregels nakijkt. Een kapot of
// aangepast bestand geeft zo een duidelijke melding, en nooit een onmogelijk spel.
BewaardSpel SpelOpslag::laad() const {
    if (!bestaat()) {
        throw OpslagFout("Er is geen bewaard spel");
    }
    try {
        std::ifstream in(bestand);
        const json gegevens = json::parse(in);
        if (gegevens.at("versie").get<int>() != VERSIE) {
            throw OpslagFout("Het bewaarde spel komt van een andere versie van Zeeslag");
        }
        const json& jij = gegevens.at("jij");
        const json& computer = gegevens.at("computer");

        BewaardSpel spel{std::make_unique<spelers::MensSpeler>(jij.at("naam").get<std::string>()), nullptr,
                         gegevens.at("moeilijk").get<bool>(), 0};
        const std::string naam = computer.at("naam").get<std::string>();
        if (spel.moeilijk) {
            spel.computer = std::make_unique<spelers::SlimmeComputer>(naam);
        } else {
            spel.computer = std::make_unique<spelers::ComputerSpeler>(naam);
        }
        leesVloot(jij, *spel.jij);
        leesVloot(computer, *spel.computer);

        // Jij begint altijd en daarna schiet je om beurten. Uit het aantal schoten volgt dus wie er aan de beurt is.
        const int jouwSchoten = speelSchotenAf(computer, *spel.computer, *spel.jij);
        const int computerSchoten = speelSchotenAf(jij, *spel.jij, *spel.computer);
        spel.beurt = jouwSchoten - computerSchoten;
        if (spel.beurt != 0 && spel.beurt != 1) {
            throw OpslagFout("Het aantal schoten in het bewaarde spel klopt niet");
        }
        if (spel.jij->getBord().alleSchepenGezonken() || spel.computer->getBord().alleSchepenGezonken()) {
            throw OpslagFout("Het bewaarde spel is al gedaan");
        }
        return spel;
    } catch (const OpslagFout&) {
        throw;
    } catch (const std::exception&) {
        throw OpslagFout("Het bewaarde spel is beschadigd");  // de technische uitleg helpt de speler niet
    }
}

void SpelOpslag::verwijder() const {
    std::error_code fout;  // bestaat het bestand niet, dan is er niets te doen
    std::filesystem::remove(bestand, fout);
}

}  // namespace zeeslag::opslag
