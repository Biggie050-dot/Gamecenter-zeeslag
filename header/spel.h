#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <array>
#include <memory>

#include "bord.h"
#include "coordinaat.h"
#include "speler.h"

namespace zeeslag {

// Vereiste 51: 51. useful Qt class (self made)
// Spel is een eigen QObject: het houdt de beurten bij en meldt via signalen wat er gebeurt. De GUI hoeft de
// spelregels niet te kennen, ze luistert alleen naar schotGelost, beurtGewisseld en spelGedaan.
//
// Vereiste 6: 6. useful and correct object composition (explain why)
// Een Spel bestaat uit precies twee spelers en is er eigenaar van (unique_ptr). Elke speler heeft zijn eigen Bord,
// en elk bord zijn eigen schepen. Als het spel verdwijnt, verdwijnen spelers, borden en schepen automatisch mee.
class Spel : public QObject {
    Q_OBJECT

public:
    Spel(std::unique_ptr<spelers::Speler> speler1, std::unique_ptr<spelers::Speler> speler2, QObject* parent = nullptr);

    // Vereiste 24: 24. at least 2 destructors
    // Terwijl de computer zijn schot berekent, leest een achtergrondthread het bord van de tegenstander en het
    // object van de computerspeler. Als het spel wordt afgesloten (nieuw spel of venster dicht), wacht de destructor
    // tot die thread klaar is; anders zou de thread verder werken op spelers die al opgeruimd zijn.
    ~Spel() override;

    /// Start het spel. Beide vloten moeten compleet zijn. Een nieuw spel begint bij jou (0); bij een geladen spel geef
    /// je mee wie er aan de beurt was.
    void start(int eersteBeurt = 0);

    spelers::Speler& getSpeler(int index) { return *spelers[static_cast<std::size_t>(index)]; }
    const spelers::Speler& getSpeler(int index) const { return *spelers[static_cast<std::size_t>(index)]; }
    int getBeurt() const { return beurt; }
    bool isGestart() const { return gestart; }
    bool isGedaan() const { return gedaan; }
    bool isBeurtVanMens() const;

    /// Een mens (0 = jij, 1 = je vriend) schiet op een vak. Geeft false terug als hij niet aan de beurt is
    /// of als het vak al beschoten is; er verandert dan niets.
    bool schietAls(int speler, const logica::Coordinaat& vak);

public slots:
    /// De GUI meldt dat jij (speler 0) op een vak van het doelbord klikte.
    // Vereiste 39: 39. at least 4 useful const references for functions
    // Het aangeklikte vak komt binnen als const referentie: het signaal vakGeklikt van BordWidget levert het aan, en
    // het slot hoeft het alleen door te geven aan de speler, zonder het te wijzigen.
    void verwerkKlik(const zeeslag::logica::Coordinaat& vak);

signals:
    void schotGelost(int doelSpeler, zeeslag::logica::Coordinaat vak, zeeslag::logica::SchotResultaat resultaat);
    void beurtGewisseld(int beurt);
    void spelGedaan(int winnaar);
    void melding(int speler, QString tekst);

private:
    void speelBeurt();
    bool voerSchotUit(const logica::Coordinaat& vak);
    spelers::Speler& huidige() { return getSpeler(beurt); }
    spelers::Speler& tegenstander() { return getSpeler(1 - beurt); }

    // Vereiste 40: 40. 2 useful and correct smart pointers
    // Het spel is de enige eigenaar van zijn twee spelers. Met std::unique_ptr<Speler> kunnen we elk soort speler
    // bewaren (mens, makkelijke of slimme computer) en worden ze automatisch en in de juiste volgorde opgeruimd,
    // zonder één delete in de code.
    std::array<std::unique_ptr<spelers::Speler>, 2> spelers;
    QFutureWatcher<logica::Coordinaat>* computerDenkt;
    int beurt;
    bool gestart;
    bool gedaan;
};

}  // namespace zeeslag
