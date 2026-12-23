#pragma once

#include <QMainWindow>
#include <random>
#include <vector>

#include "coordinaat.h"
#include "schip.h"
#include "spel.h"
#include "webserver.h"

class QLabel;
class QPushButton;

namespace zeeslag::gui {

class BordWidget;

/// Hoofdvenster: menu, twee borden, knoppen om de vloot te plaatsen en een statusbalk.
class HoofdVenster : public QMainWindow {
    Q_OBJECT

public:
    explicit HoofdVenster(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void nieuwSpel(bool moeilijk);
    void toonVoorbeeld(const zeeslag::logica::Coordinaat& vak);
    void plaatsVolgendSchip(const zeeslag::logica::Coordinaat& vak);
    void draai();
    void plaatsWillekeurig();
    void wisVloot();
    void startSpel();
    void verwerkSchot(int doelSpeler, zeeslag::logica::Coordinaat vak, zeeslag::logica::SchotResultaat resultaat);
    void verwerkBeurt(int beurt);
    void toonWinnaar(int winnaar);
    void openWebsite();

private:
    void bouwMenu();
    void werkPlaatsingBij();
    bool isAanHetPlaatsen() const;
    logica::Bord& mijnBord();

    Spel* spel;
    BordWidget* eigenBord;
    BordWidget* vijandBord;
    QLabel* eigenTitel;
    QLabel* vijandTitel;
    QPushButton* draaiKnop;
    QPushButton* willekeurigKnop;
    QPushButton* wisKnop;
    QPushButton* startKnop;

    std::vector<logica::Schip> tePlaatsen;
    std::size_t volgendSchip;
    logica::Richting richting;
    bool moeilijkeModus;
    std::mt19937 rng;
    netwerk::WebServer webServer;
};

}  // namespace zeeslag::gui
