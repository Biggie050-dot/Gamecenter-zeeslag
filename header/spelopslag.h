#pragma once

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#include "spel.h"
#include "speler.h"

namespace zeeslag::opslag {

/// Het spel kan niet bewaard of geladen worden, bv. omdat het bestand ontbreekt of beschadigd is.
class OpslagFout : public std::runtime_error {
public:
    explicit OpslagFout(const std::string& reden) : std::runtime_error(reden) {}
};

/// Alles wat nodig is om een bewaard spel verder te spelen.
struct BewaardSpel {
    std::unique_ptr<spelers::Speler> jij;
    std::unique_ptr<spelers::Speler> computer;
    bool moeilijk;
    int beurt;  // geef dit door aan Spel::start()
};

/// Bewaart één spel tegen de computer in een JSON-bestand en leest het weer in.
class SpelOpslag {
public:
    explicit SpelOpslag(const std::filesystem::path& bestand);

    bool bestaat() const;
    /// Overschrijft het vorige bewaarde spel. Gooit OpslagFout als het spel niet bezig is of het schrijven mislukt.
    void bewaar(const Spel& spel, bool moeilijk) const;
    /// Gooit OpslagFout als er geen bruikbaar bewaard spel is.
    BewaardSpel laad() const;
    void verwijder() const;

private:
    std::filesystem::path bestand;
};

}  // namespace zeeslag::opslag
