#include "beeld3d.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QSurfaceFormat>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace gamecenter {

namespace {

constexpr float PI = 3.14159265F;

// De shaders zijn kleine programma's (in GLSL) die op de videokaart lopen. Deze twee tekenen een gewoon model met licht.
const char* const MODEL_VERTEX = R"(#version 330 core
layout(location = 0) in vec3 punt;
layout(location = 1) in vec3 richting;
uniform mat4 camera;
uniform mat4 model;
uniform mat3 normaalMatrix;
out vec3 plaats;
out vec3 normaal;
void main() {
    plaats = vec3(model * vec4(punt, 1.0));
    normaal = normaalMatrix * richting;
    gl_Position = camera * vec4(plaats, 1.0);
}
)";

const char* const MODEL_FRAGMENT = R"(#version 330 core
in vec3 plaats;
in vec3 normaal;
uniform vec3 oog;
uniform vec3 zon;
uniform vec3 verf;
uniform float gloed;
uniform float glans;
out vec4 kleur;
void main() {
    vec3 n = normalize(normaal);
    if (dot(n, oog - plaats) < 0.0) {
        n = -n;  // beide kanten van een vlak krijgen licht
    }
    float licht = 0.40 + 0.75 * max(dot(n, zon), 0.0);
    vec3 halverwege = normalize(zon + normalize(oog - plaats));
    float blink = glans * pow(max(dot(n, halverwege), 0.0), 40.0);
    kleur = vec4(verf * mix(licht, 1.0, gloed) + vec3(blink), 1.0);
}
)";

}  // namespace

QVector3D alsVector(const QColor& kleur) {
    return {kleur.redF(), kleur.greenF(), kleur.blueF()};
}

void voegDriehoekToe(Vorm& vorm, const QVector3D& a, const QVector3D& b, const QVector3D& c) {
    const QVector3D normaal = QVector3D::normal(b - a, c - a);
    for (const QVector3D& punt : {a, b, c}) {
        vorm.insert(vorm.end(), {punt.x(), punt.y(), punt.z(), normaal.x(), normaal.y(), normaal.z()});
    }
}

void voegVlakToe(Vorm& vorm, const QVector3D& a, const QVector3D& b, const QVector3D& c, const QVector3D& d) {
    voegDriehoekToe(vorm, a, b, c);
    voegDriehoekToe(vorm, a, c, d);
}

Vorm blokVorm() {
    constexpr float H = 0.5F;
    Vorm uit;
    voegVlakToe(uit, {-H, 1, -H}, {H, 1, -H}, {H, 1, H}, {-H, 1, H});
    for (float kant : {-H, H}) {
        voegVlakToe(uit, {-H, 0, kant}, {H, 0, kant}, {H, 1, kant}, {-H, 1, kant});
        voegVlakToe(uit, {kant, 0, -H}, {kant, 0, H}, {kant, 1, H}, {kant, 1, -H});
    }
    return uit;
}

Vorm kegelVorm() {
    constexpr int KANTEN = 16;
    Vorm uit;
    for (int i = 0; i < KANTEN; ++i) {
        const float hoek1 = 2 * PI * static_cast<float>(i) / KANTEN;
        const float hoek2 = 2 * PI * static_cast<float>(i + 1) / KANTEN;
        voegDriehoekToe(uit, {0, 1, 0}, {0.5F * std::cos(hoek1), 0, 0.5F * std::sin(hoek1)},
                        {0.5F * std::cos(hoek2), 0, 0.5F * std::sin(hoek2)});
    }
    return uit;
}

Beeld3D::Beeld3D(const CameraStand& stand, const QColor& achtergrond, QWidget* parent)
    : QWidget(parent),
    context(),
    oppervlak(),
    toestand(Toestand::NietGestart),
    doek(),
    shaders(),
    modellen(),
    modelShader(nullptr),
    stand(stand),
    achtergrond(achtergrond),
    camera(),
    cameraPlaats(),
    kijkrichting(0.0F),
    draaiing(0.0F),
    helling(stand.helling),
    zoom(1.0F),
    muis(),
    muisBegin(),
    muisOpBeeld(false),
    cameraDraait(false),
    klok(),
    beeldTimer() {
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    klok.start();
    beeldTimer.setInterval(33);  // ongeveer 30 beelden per seconde
    connect(&beeldTimer, &QTimer::timeout, this, [this] {
        if (isInBeweging()) {
            update();
        }
    });
    werkCameraBij();
}

Beeld3D::~Beeld3D() {
    if (toestand == Toestand::NietGestart || !context.makeCurrent(&oppervlak)) {
        return;
    }
    // OpenGL is nu actief: haal alles van de videokaart voor de context zelf verdwijnt.
    doek.reset();
    shaders.clear();
    modellen.clear();
    context.doneCurrent();
}

bool Beeld3D::isBruikbaar() {
    if (toestand == Toestand::NietGestart) {
        toestand = startOpenGL() ? Toestand::Klaar : Toestand::Mislukt;
    }
    return toestand == Toestand::Klaar;
}

bool Beeld3D::startOpenGL() {
    QSurfaceFormat formaat;
    formaat.setVersion(3, 3);
    formaat.setProfile(QSurfaceFormat::CoreProfile);
    context.setFormat(formaat);
    if (!context.create() || context.format().version() < qMakePair(3, 3)) {
        return false;
    }
    oppervlak.setFormat(context.format());
    oppervlak.create();
    if (!context.makeCurrent(&oppervlak)) {
        return false;
    }
    initializeOpenGLFunctions();
    modelShader = maakShader(MODEL_VERTEX, MODEL_FRAGMENT);
    const bool gelukt = modelShader != nullptr && bouwWereld();
    context.doneCurrent();
    return gelukt;
}

QOpenGLShaderProgram* Beeld3D::maakShader(const char* vertex, const char* fragment) {
    auto shader = std::make_unique<QOpenGLShaderProgram>();
    if (!shader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertex) ||
        !shader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragment) || !shader->link()) {
        return nullptr;
    }
    shaders.push_back(std::move(shader));
    return shaders.back().get();
}

Model& Beeld3D::maakModel(const Vorm& vorm) {
    constexpr int STAP = 6 * sizeof(float);  // per punt: plaats (3 getallen) en normaal (3 getallen)
    auto model = std::make_unique<Model>();
    model->aantal = static_cast<int>(vorm.size() / 6);
    model->opbouw.create();
    model->opbouw.bind();
    model->punten.create();
    model->punten.bind();
    model->punten.allocate(vorm.data(), static_cast<int>(vorm.size() * sizeof(float)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STAP, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, STAP, reinterpret_cast<const void*>(3 * sizeof(float)));
    model->opbouw.release();
    model->punten.release();
    modellen.push_back(std::move(model));
    return *modellen.back();
}

void Beeld3D::werkCameraBij() {
    constexpr float OPENING = 24.0F;  // een kleine hoek vervormt minder, dus het bord blijft goed leesbaar
    const float verhouding = static_cast<float>(width()) / static_cast<float>(std::max(height(), 1));
    const float hoek = (kijkrichting + draaiing) * PI / 180;
    const float hoogte = helling * PI / 180;
    // Ga zo ver achteruit dat het hele speelveld in het venster past.
    const float helft = std::tan(OPENING / 2 * PI / 180);
    const float afstand = zoom * (std::max(stand.halveBreedte / verhouding, (stand.halveDiepte + 1.3F) * std::sin(hoogte)) / helft +
                                  stand.halveDiepte * std::cos(hoogte));

    cameraPlaats =
        afstand * QVector3D(std::sin(hoek) * std::cos(hoogte), std::sin(hoogte), std::cos(hoek) * std::cos(hoogte));
    camera.setToIdentity();
    camera.perspective(OPENING, verhouding, 0.5F, 200.0F);
    camera.lookAt(cameraPlaats, QVector3D(0, 0, 0), QVector3D(0, 1, 0));
}

void Beeld3D::setKijkrichting(float graden) {
    kijkrichting = graden;
    draaiing = 0.0F;
    werkCameraBij();
    update();
}

QPointF Beeld3D::naarScherm(const QVector3D& plaats) const {
    const QVector3D punt = camera.map(plaats);  // tussen -1 en 1
    return {(punt.x() + 1) / 2 * static_cast<float>(width()), (1 - punt.y()) / 2 * static_cast<float>(height())};
}

Beeld3D::Straal Beeld3D::straalDoor(const QPointF& punt) const {
    const QMatrix4x4 terug = camera.inverted();
    const float schermX = 2 * static_cast<float>(punt.x()) / static_cast<float>(width()) - 1;
    const float schermY = 1 - 2 * static_cast<float>(punt.y()) / static_cast<float>(height());
    const QVector3D begin = terug.map(QVector3D(schermX, schermY, -1));
    return {begin, terug.map(QVector3D(schermX, schermY, 1)) - begin};
}

bool Beeld3D::Straal::raaktGrond(QVector3D& punt) const {
    if (richting.y() >= 0) {
        return false;
    }
    punt = begin - begin.y() / richting.y() * richting;
    return true;
}

void Beeld3D::schrijf(QPainter& schilder, const QString& tekst, const QVector3D& plaats) const {
    schilder.drawText(QRectF(naarScherm(plaats) - QPointF(20, 20), QSizeF(40, 40)), Qt::AlignCenter, tekst);
}

void Beeld3D::paintEvent(QPaintEvent*) {
    QPainter schilder(this);
    schilder.setRenderHint(QPainter::Antialiasing);
    if (!isBruikbaar() || !context.makeCurrent(&oppervlak)) {
        schilder.fillRect(rect(), achtergrond);
        tekenPlat(schilder);
        tekenTekst(schilder);
        return;
    }
    const QSize grootte = size() * devicePixelRatio();
    if (doek == nullptr || doek->size() != grootte) {
        QOpenGLFramebufferObjectFormat formaat;
        formaat.setAttachment(QOpenGLFramebufferObject::Depth);
        formaat.setSamples(4);  // gladde randen
        doek = std::make_unique<QOpenGLFramebufferObject>(grootte, formaat);
    }
    doek->bind();
    glViewport(0, 0, grootte.width(), grootte.height());
    glClearColor(achtergrond.redF(), achtergrond.greenF(), achtergrond.blueF(), 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    tekenWereld(static_cast<float>(klok.elapsed()) / 1000.0F);
    doek->release();
    const QImage beeld = doek->toImage();
    context.doneCurrent();

    schilder.drawImage(rect(), beeld);
    tekenTekst(schilder);
}

void Beeld3D::tekenPlat(QPainter&) {}

void Beeld3D::tekenModel(Model& model, const QMatrix4x4& plaats, const QColor& kleur, float gloed,
                         float glans) {
    modelShader->bind();
    modelShader->setUniformValue("camera", camera);
    modelShader->setUniformValue("model", plaats);
    modelShader->setUniformValue("normaalMatrix", plaats.normalMatrix());
    modelShader->setUniformValue("oog", cameraPlaats);
    modelShader->setUniformValue("zon", ZON);
    modelShader->setUniformValue("verf", alsVector(kleur));
    modelShader->setUniformValue("gloed", gloed);
    modelShader->setUniformValue("glans", glans);
    model.opbouw.bind();
    glDrawArrays(GL_TRIANGLES, 0, model.aantal);
    model.opbouw.release();
    modelShader->release();
}

void Beeld3D::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    werkCameraBij();
}

void Beeld3D::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    beeldTimer.start();
}

void Beeld3D::hideEvent(QHideEvent* event) {
    beeldTimer.stop();  // niet blijven rekenen voor een beeld dat niemand ziet
    QWidget::hideEvent(event);
}

void Beeld3D::leaveEvent(QEvent* event) {
    QWidget::leaveEvent(event);
    muisOpBeeld = false;
    verwerkMuis();
    update();
}

void Beeld3D::mousePressEvent(QMouseEvent* event) {
    muis = event->position();
    if (event->button() == Qt::LeftButton) {
        muisBegin = muis;
        cameraDraait = false;
    } else if (event->button() == Qt::RightButton) {
        verwerkRechtsklik();
    }
}

void Beeld3D::mouseMoveEvent(QMouseEvent* event) {
    const QPointF verschil = event->position() - muis;
    muis = event->position();
    muisOpBeeld = true;
    if (event->buttons() & Qt::LeftButton) {
        // Pas als je echt sleept, draait de camera. Een klik met een trillende hand blijft gewoon een klik.
        const bool sleept = (muis - muisBegin).manhattanLength() >= QApplication::startDragDistance();
        cameraDraait = cameraDraait || sleept;
        if (cameraDraait) {
            draaiing = std::clamp(draaiing - 0.3F * static_cast<float>(verschil.x()), -75.0F, 75.0F);
            helling = std::clamp(helling + 0.25F * static_cast<float>(verschil.y()), 15.0F, 88.0F);  // nooit onder de grond
            werkCameraBij();
            update();
        }
        return;
    }
    verwerkMuis();
}

void Beeld3D::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const bool wasKlik = !cameraDraait;
    cameraDraait = false;
    if (wasKlik) {
        verwerkKlik(event->position());
    }
}

void Beeld3D::wheelEvent(QWheelEvent* event) {
    zoom = std::clamp(zoom - 0.0006F * static_cast<float>(event->angleDelta().y()), 0.45F, 1.6F);
    werkCameraBij();
    update();
}

}  // namespace gamecenter
