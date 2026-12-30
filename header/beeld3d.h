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

class QPainter;

// Alles wat de spellen van het Gamecenter met elkaar delen.
namespace gamecenter {

/// Een 3D-vorm die in het geheugen van de videokaart staat.
struct Model {
    QOpenGLVertexArrayObject opbouw;
    QOpenGLBuffer punten;
    int aantal = 0;
};

/// Een lijst met getallen die een 3D-vorm beschrijft: per hoekpunt de plaats en de richting waarin het vlak kijkt.
using Vorm = std::vector<float>;

QVector3D alsVector(const QColor& kleur);
void voegDriehoekToe(Vorm& vorm, const QVector3D& a, const QVector3D& b, const QVector3D& c);
void voegVlakToe(Vorm& vorm, const QVector3D& a, const QVector3D& b, const QVector3D& c, const QVector3D& d);
/// Kubus van 1x1x1 die op het nulpunt staat.
Vorm blokVorm();
Vorm kegelVorm();

/// Hoe de camera staat als het spel begint, en hoe groot het gebied is dat in beeld moet passen.
struct CameraStand {
    float halveBreedte;
    float halveDiepte;
    float helling;  // in graden: 90 = recht van boven
};

// Vereiste 8: 8. useful and correct abstract base class
// Zeeslag en schaken tekenen iets helemaal anders, maar hebben allebei OpenGL, een camera die je met de muis draait, en een
// onzichtbaar doek nodig. Dat staat hier één keer. Wat elk spel zelf moet invullen (de modellen maken, de wereld tekenen, een
// klik verwerken) is pure virtual: zonder die functies is er niets om te tonen, dus een los Beeld3D kan niet bestaan.
class Beeld3D : public QWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    Beeld3D(const CameraStand& stand, const QColor& achtergrond, QWidget* parent = nullptr);
    ~Beeld3D() override;

    /// Kan deze pc in 3D tekenen? Zet OpenGL klaar als dat nog niet gebeurd is.
    bool isBruikbaar();

    QSize sizeHint() const override { return {900, 480}; }
    QSize minimumSizeHint() const override { return {520, 280}; }

protected:
    /// Maakt de modellen en shaders. Wordt één keer opgeroepen. Geeft false terug als de videokaart iets niet aankan.
    virtual bool bouwWereld() = 0;
    virtual void tekenWereld(float tijd) = 0;
    /// Letters en cijfers die bovenop het 3D-beeld komen.
    virtual void tekenTekst(QPainter& schilder) = 0;
    /// Wordt gebruikt in plaats van tekenWereld() op een pc zonder OpenGL.
    virtual void tekenPlat(QPainter& schilder);
    virtual void verwerkKlik(const QPointF& punt) = 0;
    virtual void verwerkRechtsklik() {}
    /// De muis bewoog over het beeld of ging eraf (zie isMuisOpBeeld()).
    virtual void verwerkMuis() {}
    /// Moet er 30 keer per seconde opnieuw getekend worden?
    virtual bool isInBeweging() const { return true; }

    Model& maakModel(const Vorm& vorm);
    /// Geeft nullptr terug als de shader niet werkt op deze videokaart.
    QOpenGLShaderProgram* maakShader(const char* vertex, const char* fragment);
    void tekenModel(Model& model, const QMatrix4x4& plaats, const QColor& kleur, float gloed = 0.0F,
                    float glans = 0.0F);

    /// Een lijn van de camera door een punt op het scherm.
    struct Straal {
        QVector3D begin;
        QVector3D richting;
        /// Waar de lijn het vlak y = 0 raakt. Geeft false terug als ze naar de lucht wijst.
        bool raaktGrond(QVector3D& punt) const;
    };
    Straal straalDoor(const QPointF& punt) const;
    QPointF naarScherm(const QVector3D& plaats) const;
    void schrijf(QPainter& schilder, const QString& tekst, const QVector3D& plaats) const;
    /// Van welke kant je kijkt: 0 = van voren, 180 = van achteren. Slepen draait daar links en rechts van.
    void setKijkrichting(float graden);

    const QMatrix4x4& getCamera() const { return camera; }
    const QVector3D& getCameraPlaats() const { return cameraPlaats; }
    const QColor& getAchtergrond() const { return achtergrond; }
    const QPointF& getMuis() const { return muis; }
    /// Wijst de speler iets aan? Tijdens het draaien van de camera niet.
    bool isMuisOpBeeld() const { return muisOpBeeld && !cameraDraait; }

    static constexpr QVector3D ZON{0.478F, 0.796F, 0.372F};  // richting naar de zon, lengte 1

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
    std::vector<std::unique_ptr<QOpenGLShaderProgram>> shaders;
    std::vector<std::unique_ptr<Model>> modellen;
    QOpenGLShaderProgram* modelShader;

    CameraStand stand;
    QColor achtergrond;
    QMatrix4x4 camera;  // van de 3D-wereld naar het scherm
    QVector3D cameraPlaats;
    float kijkrichting;  // in graden
    float draaiing;
    float helling;
    float zoom;
    QPointF muis;
    QPointF muisBegin;  // waar de linkermuisknop ingedrukt werd
    bool muisOpBeeld;
    bool cameraDraait;
    QElapsedTimer klok;
    QTimer beeldTimer;
};

}  // namespace gamecenter
