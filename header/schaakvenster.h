#pragma once

#include <QMainWindow>
#include <optional>

#include "schaakpartij.h"

class QLabel;

namespace schaken {

class SchaakBord3D;

/// Venster van het schaakspel. Twee mensen spelen om beurten op dezelfde pc.
class SchaakVenster : public QMainWindow {
    Q_OBJECT

public:
    explicit SchaakVenster(QWidget* parent = nullptr);

    const SchaakPartij& getPartij() const { return partij; }

signals:
    /// Het venster gaat dicht: het startscherm mag terugkomen.
    void gesloten();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void nieuwSpel();
    void draaiBord();
    void verwerkKlik(const schaken::Veld& veld);
    void toonEinde();

private:
    void bouwMenu();
    void speel(Zet zet);
    /// Vraagt welk stuk een pion wordt. Geeft Soort::Geen terug als de speler zich bedenkt.
    Soort vraagPromotie();
    void werkTekstBij();

    SchaakPartij partij;
    SchaakBord3D* bord;
    QLabel* beurtTekst;
    std::optional<Veld> gekozen;
    bool zwartOnderaan;
};

}  // namespace schaken
