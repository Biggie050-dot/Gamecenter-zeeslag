#pragma once

#include <QFuture>
#include <QMainWindow>
#include <atomic>
#include <memory>
#include <optional>

#include "schaakcomputer.h"
#include "schaakpartij.h"
#include "schaakserver.h"

class QLabel;

namespace schaken {

class SchaakBord3D;

/// Tegen wie je speelt. Je speelt zelf met wit, behalve met twee op deze pc: dan speel je allebei met dezelfde muis.
enum class Tegenstander { MakkelijkeComputer, MoeilijkeComputer, Vriend, TweeOpDezePc };

/// Venster van het schaakspel: je speelt tegen de computer, tegen een vriend via de website of met twee op dezelfde pc.
class SchaakVenster : public QMainWindow {
    Q_OBJECT

public:
    explicit SchaakVenster(QWidget* parent = nullptr);
    ~SchaakVenster() override;

    const SchaakPartij& getPartij() const { return partij; }

signals:
    /// Het venster gaat dicht: het startscherm mag terugkomen.
    void gesloten();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void nieuwSpel(schaken::Tegenstander soort);
    void nieuwSpelMetVriend();
    void draaiBord();
    void verwerkKlik(const schaken::Veld& veld);
    void toonEinde();

private:
    void bouwMenu();
    /// Komt de volgende zet van de computer of van de website, en dus niet van een klik op het bord?
    bool isAnderAanZet() const;
    bool isTegenComputer() const;
    void laatComputerSpelen();
    void startDenken();
    void stopDenken();
    QString naamVan(Kleur kleur) const;
    void speel(Zet zet);
    /// Vraagt welk stuk een pion wordt. Geeft Soort::Geen terug als de speler zich bedenkt.
    Soort vraagPromotie();
    void werkTekstBij();

    SchaakPartij partij;
    SchaakBord3D* bord;
    QLabel* beurtTekst;
    std::optional<Veld> gekozen;
    bool zwartOnderaan;

    Tegenstander tegenstander;
    int spelNummer;         // telt de spellen, zodat een zet uit een vorig spel herkend wordt
    QFuture<Zet> denkwerk;  // de berekening die nu op de achtergrond loopt
    // Vereiste 40: 40. 2 useful and correct smart pointers
    // Dit stopsein wordt door twee threads gebruikt: het venster zet het aan, het denkwerk leest het. Je weet niet wie het laatst
    // klaar is, dus zijn ze samen eigenaar met std::shared_ptr. Pas als allebei klaar zijn, wordt het opgeruimd.
    std::shared_ptr<std::atomic<bool>> stopSein;
    SchaakServer* server;
};

}  // namespace schaken
