#pragma once

#include <vector>

#include "beeld3d.h"
#include "bord.h"

namespace zeeslag::gui {

/// Iets dat in het 3D-zicht op het water staat.
struct Voorwerp {
    enum class Soort { Schip, Treffer, Misser };
    Soort soort;
    float rij;    // midden van het voorwerp, in vakken vanaf de rand van het bord
    float kolom;
    int lengte;
    bool verticaal;
    bool gezonken;
};

/// Bepaalt wat er van een bord te zien is. Met toonSchepen = false (het bord van de tegenstander) staan er alleen
/// gezonken schepen in de lijst, zodat het 3D-zicht nooit verklapt waar de andere schepen liggen.
std::vector<Voorwerp> zichtbareVoorwerpen(const logica::Bord& bord, bool toonSchepen);

// Vereiste 57: 57. usage of OpenGL or other 3D engine
// Zeeslag wordt in 3D getekend met OpenGL 3.3: links jouw vloot, rechts het water van je tegenstander. De vertex shader
// laat het water golven en berekent voor elk punt de normaal, de fragment shader zorgt voor het licht en tekent het
// rooster. Schepen, vlammen en boeien zijn eigen 3D-modellen, die met matrices op hun vak gezet worden en meedeinen op
// dezelfde golven. Je speelt ook in 3D: bij een klik rekenen we met de omgekeerde cameramatrix uit welk vak onder de
// muis ligt. Het schaakbord (SchaakBord3D) gebruikt dezelfde basis, Beeld3D.
class Zee3D : public gamecenter::Beeld3D {
    Q_OBJECT

public:
    explicit Zee3D(QWidget* parent = nullptr);

    /// De borden die getekend worden. nullptr = nog geen spel: er wordt alleen water getekend.
    void setBorden(const logica::Bord* eigen, const logica::Bord* vijand);
    /// Markeert het bord waarop je nu iets moet doen.
    void setActief(bool eigen, bool vijand);
    /// Laat zien waar een schip zou komen tijdens het plaatsen (groen = mag, rood = mag niet).
    void setVoorbeeld(const std::vector<logica::Coordinaat>& vakken, bool geldig);
    void wisVoorbeeld();
    /// Meldt opnieuw welk vak onder de muis ligt, bv. nadat het schip gedraaid is.
    void meldMuis() { verwerkMuis(); }
    /// Waar het midden van een vak op het scherm staat.
    QPointF plaatsOpScherm(bool opEigenBord, const logica::Coordinaat& vak) const;

signals:
    void eigenVakGeklikt(zeeslag::logica::Coordinaat vak);
    void eigenVakAangewezen(zeeslag::logica::Coordinaat vak);
    void vijandVakGeklikt(zeeslag::logica::Coordinaat vak);
    void rechtsGeklikt();

protected:
    bool bouwWereld() override;
    void tekenWereld(float tijd) override;
    void tekenTekst(QPainter& schilder) override;
    void verwerkKlik(const QPointF& punt) override;
    void verwerkRechtsklik() override;
    void verwerkMuis() override;

private:
    bool vakOnder(const QPointF& punt, bool& opEigenBord, logica::Coordinaat& vak) const;

    void tekenWater(float tijd);
    void tekenBord(const logica::Bord& bord, bool toonSchepen, float middenX, float tijd);
    void tekenSchip(const Voorwerp& schip, float x, float z, float tijd);
    void tekenPlaat(bool opEigenBord, const logica::Coordinaat& vak, const QColor& kleur);

    const logica::Bord* eigenBord;
    const logica::Bord* vijandBord;
    bool eigenActief;
    bool vijandActief;
    std::vector<logica::Coordinaat> voorbeeld;
    bool voorbeeldGeldig;

    // Beeld3D is de eigenaar van de shader en de modellen; hier onthouden we alleen welke welke is.
    QOpenGLShaderProgram* waterShader;
    gamecenter::Model* water;
    gamecenter::Model* romp;
    gamecenter::Model* blok;
    gamecenter::Model* kegel;
};

}  // namespace zeeslag::gui
