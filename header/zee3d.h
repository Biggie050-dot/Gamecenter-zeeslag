#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QMatrix4x4>
#include <QOffscreenSurface>
#include <QOpenGLBuffer>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QTimer>
#include <QWidget>
#include <memory>
#include <vector>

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

/// Een 3D-vorm die in het geheugen van de videokaart staat.
struct Model {
    QOpenGLVertexArrayObject opbouw;
    QOpenGLBuffer punten;
    int aantal = 0;
};

// Vereiste 57: 57. usage of OpenGL or other 3D engine
// Het spel wordt in 3D getekend met OpenGL 3.3: links jouw vloot, rechts het water van je tegenstander. De vertex shader laat
// het water golven en berekent voor elk punt de normaal, de fragment shader zorgt voor het licht en tekent het rooster.
// Schepen, vlammen en boeien zijn eigen 3D-modellen, die met matrices op hun vak gezet worden en meedeinen op dezelfde
// golven. Je speelt ook in 3D: bij een klik rekenen we met de omgekeerde cameramatrix uit welk vak onder de muis ligt.
class Zee3D : public QWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit Zee3D(QWidget* parent = nullptr);
    ~Zee3D() override;

    /// Kan deze pc in 3D tekenen? Zet OpenGL klaar als dat nog niet gebeurd is.
    bool isBruikbaar();
    /// De borden die getekend worden. nullptr = nog geen spel: er wordt alleen water getekend.
    void setBorden(const logica::Bord* eigen, const logica::Bord* vijand);
    /// Markeert het bord waarop je nu iets moet doen.
    void setActief(bool eigen, bool vijand);
    /// Laat zien waar een schip zou komen tijdens het plaatsen (groen = mag, rood = mag niet).
    void setVoorbeeld(const std::vector<logica::Coordinaat>& vakken, bool geldig);
    void wisVoorbeeld();
    /// Meldt opnieuw welk vak onder de muis ligt, bv. nadat het schip gedraaid is.
    void meldMuis();
    /// Waar het midden van een vak op het scherm staat.
    QPointF plaatsOpScherm(bool opEigenBord, const logica::Coordinaat& vak) const;

    QSize sizeHint() const override { return {900, 480}; }
    QSize minimumSizeHint() const override { return {520, 280}; }

signals:
    void eigenVakGeklikt(zeeslag::logica::Coordinaat vak);
    void eigenVakAangewezen(zeeslag::logica::Coordinaat vak);
    void vijandVakGeklikt(zeeslag::logica::Coordinaat vak);
    void rechtsGeklikt();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    bool startOpenGL();
    void werkCameraBij();
    QPointF naarScherm(float x, float z) const;
    bool vakOnder(const QPointF& punt, bool& opEigenBord, logica::Coordinaat& vak) const;

    std::unique_ptr<Model> maakModel(const std::vector<float>& gegevens);
    void tekenBeeld();
    void tekenWater(float tijd);
    void tekenBord(const logica::Bord& bord, bool toonSchepen, float middenX, float tijd);
    void tekenSchip(const Voorwerp& schip, float x, float z, float tijd);
    void tekenPlaat(bool opEigenBord, const logica::Coordinaat& vak, const QColor& kleur);
    void tekenModel(Model& model, const QMatrix4x4& plaats, const QColor& kleur, float gloed = 0.0F);

    const logica::Bord* eigenBord;
    const logica::Bord* vijandBord;
    bool eigenActief;
    bool vijandActief;
    std::vector<logica::Coordinaat> voorbeeld;
    bool voorbeeldGeldig;

    // We tekenen in een onzichtbaar beeld (het doek) en zetten dat daarna met QPainter in het venster. Zo ziet het er op elke
    // videokaart hetzelfde uit en blijft het gewone venster werken op een pc zonder OpenGL.
    QOpenGLContext context;
    QOffscreenSurface oppervlak;
    enum class Toestand { NietGestart, Klaar, Mislukt };
    Toestand toestand;

    // Vereiste 40: 40. 2 useful and correct smart pointers
    // Het doek, de shaders en de modellen staan op de videokaart. Ze kunnen pas gemaakt worden als OpenGL klaar is en moeten
    // weg zijn vóór OpenGL stopt. Een gewoon lid kan dat niet: dat bestaat even lang als het venster. Met std::unique_ptr
    // kiezen we zelf het moment (zie de destructor), blijft er één duidelijke eigenaar en is er nergens een delete nodig.
    std::unique_ptr<QOpenGLFramebufferObject> doek;
    std::unique_ptr<QOpenGLShaderProgram> waterShader;
    std::unique_ptr<QOpenGLShaderProgram> modelShader;
    std::unique_ptr<Model> water;
    std::unique_ptr<Model> romp;
    std::unique_ptr<Model> blok;
    std::unique_ptr<Model> kegel;

    QMatrix4x4 camera;  // van de 3D-wereld naar het scherm
    QVector3D cameraPlaats;
    float draaiing;  // in graden
    float helling;
    float zoom;
    QPointF muis;
    QPointF muisBegin;  // waar de linkermuisknop ingedrukt werd
    bool muisOpZee;
    bool cameraDraait;
    QElapsedTimer klok;
    QTimer beeldTimer;
};

}  // namespace zeeslag::gui
