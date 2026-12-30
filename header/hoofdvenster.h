#pragma once

#include <QMainWindow>
#include <memory>
#include <random>
#include <vector>

#include "coordinaat.h"
#include "schip.h"
#include "spel.h"
#include "spelopslag.h"
#include "webserver.h"

class QAction;
class QLabel;
class QPushButton;
class QStackedWidget;

namespace zeeslag::gui {

class BordWidget;
class Zee3D;

/// Tegen wie je speelt.
enum class Tegenstander { MakkelijkeComputer, SlimmeComputer, Vriend };

// Vereiste 56: 56. meaningful usage of a GUI (not just a screen that shows some text and a textfield)
// Het hele spel speel je met de muis in een 3D-beeld: je schuift een schip over het water en ziet meteen in het groen
// of rood of het daar mag liggen, je draait het met een rechtsklik, en je schiet door op het bord van de tegenstander
// te klikken. Je ziet treffers branden en schepen zinken, en een gouden rand toont waar je nu moet klikken. Via het
// menu kies je je tegenstander en kun je een spel bewaren en later verderspelen.
//
/// Hoofdvenster: menu, twee borden, knoppen om de vloot te plaatsen en een statusbalk.
class HoofdVenster : public QMainWindow {
    Q_OBJECT

public:
    explicit HoofdVenster(QWidget* parent = nullptr);

signals:
    /// Het venster gaat dicht: het startscherm mag terugkomen.
    void gesloten();

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void nieuwSpel(zeeslag::gui::Tegenstander soort);
    void nieuwSpelMetVriend();
    void bewaarSpel();
    void laadSpel();
    void toonVoorbeeld(const zeeslag::logica::Coordinaat& vak);
    void plaatsVolgendSchip(const zeeslag::logica::Coordinaat& vak);
    void draai();
    void plaatsWillekeurig();
    void wisVloot();
    void startSpel();
    void verwerkSchot(int doelSpeler, zeeslag::logica::Coordinaat vak, zeeslag::logica::SchotResultaat resultaat);
    void verwerkBeurt(int beurt);
    void toonWinnaar(int winnaar);
    void verwerkGast(const QString& naam);

private:
    void bouwMenu();
    /// Vervangt het huidige spel door een spel tussen deze twee spelers.
    void zetSpelKlaar(std::unique_ptr<spelers::Speler> jij, std::unique_ptr<spelers::Speler> ander, Tegenstander soort);
    void werkMenuBij();
    /// Markeert in beide beelden het bord waarop je nu iets moet doen.
    void markeer(bool eigen, bool vijand);
    void setVoorbeeld(const std::vector<logica::Coordinaat>& vakken, bool geldig);
    void wisVoorbeeld();
    void werkPlaatsingBij();
    void werkVijandTitelBij();
    bool isAanHetPlaatsen() const;
    logica::Bord& mijnBord();

    Spel* spel;
    BordWidget* eigenBord;
    BordWidget* vijandBord;
    Zee3D* zee3d;
    QStackedWidget* beelden;  // het 3D-beeld, of het gewone beeld als deze pc geen OpenGL 3.3 heeft
    QLabel* eigenTitel;
    QLabel* vijandTitel;
    QPushButton* draaiKnop;
    QPushButton* willekeurigKnop;
    QPushButton* wisKnop;
    QPushButton* startKnop;
    QAction* bewaarActie;
    QAction* laadActie;

    std::vector<logica::Schip> tePlaatsen;
    std::size_t volgendSchip;
    logica::Richting richting;
    Tegenstander tegenstander;
    std::mt19937 rng;
    netwerk::WebServer webServer;
    opslag::SpelOpslag spelOpslag;
};

}  // namespace zeeslag::gui
