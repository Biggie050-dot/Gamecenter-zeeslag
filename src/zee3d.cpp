#include "zee3d.h"

#include <QPainter>
#include <cmath>

namespace zeeslag::gui {

using gamecenter::voegVlakToe;
using gamecenter::Vorm;
using logica::Coordinaat;

namespace {

constexpr float HALF_BORD = Coordinaat::GROOTTE / 2.0F;  // één vak is 1 breed in de 3D-wereld
constexpr float MIDDEN_EIGEN = -5.9F;                    // jouw bord ligt links, dat van de vijand rechts
constexpr float MIDDEN_VIJAND = 5.9F;

// De shaders zijn kleine programma's (in GLSL) die op de videokaart lopen.
const char* const WATER_VERTEX = R"(#version 330 core
layout(location = 0) in vec3 punt;
uniform mat4 camera;
uniform float tijd;
out vec3 plaats;
out vec3 normaal;
void main() {
    float a = 1.1 * punt.x + 1.3 * tijd;
    float b = 1.7 * punt.z - 0.6 * punt.x + 1.1 * tijd;
    plaats = vec3(punt.x, 0.07 * sin(a) + 0.05 * sin(b), punt.z);
    // De helling van de golf in x en z geeft de richting van het oppervlak.
    float hellingX = 0.07 * 1.1 * cos(a) - 0.05 * 0.6 * cos(b);
    float hellingZ = 0.05 * 1.7 * cos(b);
    normaal = normalize(vec3(-hellingX, 1.0, -hellingZ));
    gl_Position = camera * vec4(plaats, 1.0);
}
)";

const char* const WATER_FRAGMENT = R"(#version 330 core
in vec3 plaats;
in vec3 normaal;
uniform vec3 oog;
uniform vec3 zon;
uniform vec3 lucht;
uniform float middens[2];
uniform float actief[2];
out vec4 kleur;
void main() {
    vec3 n = normalize(normaal);
    vec3 kijk = normalize(oog - plaats);
    vec3 water = vec3(0.03, 0.20, 0.34);
    for (int i = 0; i < 2; ++i) {
        vec2 opBord = vec2(plaats.x - middens[i], plaats.z);
        float rand = max(abs(opBord.x), abs(opBord.y));
        if (rand < 5.03) {
            water = vec3(0.07, 0.38, 0.56);
            vec2 totLijn = abs(fract(opBord + 0.5) - 0.5) / fwidth(opBord);  // afstand tot de lijn in pixels
            water = mix(vec3(0.75, 0.90, 1.0), water, smoothstep(0.6, 1.8, min(totLijn.x, totLijn.y)));
        } else if (rand < 5.18) {
            water = mix(water, vec3(1.0, 0.78, 0.20), actief[i]);  // gouden rand: hier moet je klikken
        }
    }
    float licht = 0.45 + 0.65 * max(dot(n, zon), 0.0);
    float glans = pow(max(dot(n, normalize(zon + kijk)), 0.0), 120.0);
    float spiegeling = 0.35 * pow(1.0 - max(dot(n, kijk), 0.0), 3.0);
    vec3 resultaat = mix(water * licht, lucht, spiegeling) + vec3(0.6) * glans;
    float mist = smoothstep(45.0, 95.0, length(oog - plaats));
    kleur = vec4(mix(resultaat, lucht, mist), 1.0);
}
)";

constexpr QColor LUCHT(190, 215, 235);

/// Hoogte van het water op een plaats. Zelfde formule als in de vertex shader, zodat de schepen mee deinen.
float golfHoogte(float x, float z, float tijd) {
    return 0.07F * std::sin(1.1F * x + 1.3F * tijd) + 0.05F * std::sin(1.7F * z - 0.6F * x + 1.1F * tijd);
}

Vorm waterVorm() {
    constexpr int VAKJES = 240;
    constexpr float KANT = 120.0F;
    Vorm uit;
    uit.reserve(static_cast<std::size_t>(VAKJES) * VAKJES * 36);
    const auto punt = [](int i, int j) {
        return QVector3D((static_cast<float>(i) / VAKJES - 0.5F) * KANT, 0.0F,
                         (static_cast<float>(j) / VAKJES - 0.5F) * KANT);
    };
    for (int i = 0; i < VAKJES; ++i) {
        for (int j = 0; j < VAKJES; ++j) {
            voegVlakToe(uit, punt(i, j), punt(i, j + 1), punt(i + 1, j + 1), punt(i + 1, j));
        }
    }
    return uit;
}

/// Romp van een schip: 1 lang (langs z), 1 breed en 1 hoog, met een spitse boeg en een smallere onderkant.
Vorm rompVorm() {
    const std::vector<std::pair<float, float>> doorsneden = {
        {-0.50F, 0.36F}, {-0.38F, 0.48F}, {0.10F, 0.50F}, {0.32F, 0.34F}, {0.50F, 0.0F}};  // z en halve breedte
    Vorm uit;
    for (std::size_t i = 0; i + 1 < doorsneden.size(); ++i) {
        const auto [z1, b1] = doorsneden[i];
        const auto [z2, b2] = doorsneden[i + 1];
        voegVlakToe(uit, {-b1, 1, z1}, {b1, 1, z1}, {b2, 1, z2}, {-b2, 1, z2});  // dek
        for (float kant : {-1.0F, 1.0F}) {
            voegVlakToe(uit, {kant * b1, 1, z1}, {kant * b2, 1, z2}, {kant * b2 * 0.6F, 0, z2},
                        {kant * b1 * 0.6F, 0, z1});
        }
    }
    const auto [z, b] = doorsneden.front();
    voegVlakToe(uit, {-b, 1, z}, {b, 1, z}, {b * 0.6F, 0, z}, {-b * 0.6F, 0, z});  // achterkant
    return uit;
}

}  // namespace

std::vector<Voorwerp> zichtbareVoorwerpen(const logica::Bord& bord, bool toonSchepen) {
    std::vector<Voorwerp> uit;
    for (const logica::Schip& schip : bord.getSchepen()) {
        if (!toonSchepen && !schip.isGezonken()) {
            continue;
        }
        const Coordinaat& begin = schip.getVakken().front();
        const Coordinaat& einde = schip.getVakken().back();
        uit.push_back({Voorwerp::Soort::Schip, static_cast<float>(begin.getRij() + einde.getRij() + 1) / 2,
                       static_cast<float>(begin.getKolom() + einde.getKolom() + 1) / 2, schip.getLengte(),
                       begin.getKolom() == einde.getKolom(), schip.isGezonken()});
    }
    for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            const Coordinaat vak(rij, kolom);
            if (bord.isBeschoten(vak)) {
                const bool raak = bord.getVak(vak) == logica::Vak::Raak;
                uit.push_back({raak ? Voorwerp::Soort::Treffer : Voorwerp::Soort::Misser,
                               static_cast<float>(rij) + 0.5F, static_cast<float>(kolom) + 0.5F, 1, false, false});
            }
        }
    }
    return uit;
}

Zee3D::Zee3D(QWidget* parent)
    : Beeld3D({11.7F, HALF_BORD, 58.0F}, LUCHT, parent),
    eigenBord(nullptr),
    vijandBord(nullptr),
    eigenActief(false),
    vijandActief(false),
    voorbeeld(),
    voorbeeldGeldig(false),
    waterShader(nullptr),
    water(nullptr),
    romp(nullptr),
    blok(nullptr),
    kegel(nullptr) {}

bool Zee3D::bouwWereld() {
    waterShader = maakShader(WATER_VERTEX, WATER_FRAGMENT);
    water = &maakModel(waterVorm());
    romp = &maakModel(rompVorm());
    blok = &maakModel(gamecenter::blokVorm());
    kegel = &maakModel(gamecenter::kegelVorm());
    return waterShader != nullptr;
}

void Zee3D::setBorden(const logica::Bord* eigen, const logica::Bord* vijand) {
    eigenBord = eigen;
    vijandBord = vijand;
    wisVoorbeeld();
}

void Zee3D::setActief(bool eigen, bool vijand) {
    eigenActief = eigen;
    vijandActief = vijand;
}

void Zee3D::setVoorbeeld(const std::vector<Coordinaat>& vakken, bool geldig) {
    voorbeeld = vakken;
    voorbeeldGeldig = geldig;
}

void Zee3D::wisVoorbeeld() {
    voorbeeld.clear();
}

QPointF Zee3D::plaatsOpScherm(bool opEigenBord, const Coordinaat& vak) const {
    return naarScherm({static_cast<float>(vak.getKolom()) + 0.5F - HALF_BORD + (opEigenBord ? MIDDEN_EIGEN : MIDDEN_VIJAND),
                       0.0F, static_cast<float>(vak.getRij()) + 0.5F - HALF_BORD});
}

bool Zee3D::vakOnder(const QPointF& punt, bool& opEigenBord, Coordinaat& vak) const {
    QVector3D raakpunt;
    if (!straalDoor(punt).raaktGrond(raakpunt)) {
        return false;
    }
    for (bool eigen : {true, false}) {
        const int rij = static_cast<int>(std::floor(raakpunt.z() + HALF_BORD));
        const int kolom =
            static_cast<int>(std::floor(raakpunt.x() - (eigen ? MIDDEN_EIGEN : MIDDEN_VIJAND) + HALF_BORD));
        if (Coordinaat::ligtOpBord(rij, kolom)) {
            opEigenBord = eigen;
            vak = Coordinaat(rij, kolom);
            return true;
        }
    }
    return false;
}

void Zee3D::tekenTekst(QPainter& schilder) {
    schilder.setPen(Qt::white);
    for (float middenX : {MIDDEN_EIGEN, MIDDEN_VIJAND}) {
        for (int i = 0; i < Coordinaat::GROOTTE; ++i) {
            const float plaats = static_cast<float>(i) + 0.5F - HALF_BORD;
            schrijf(schilder, QString(QChar('A' + i)), {middenX - HALF_BORD - 0.45F, 0, plaats});
            schrijf(schilder, QString::number(i + 1), {middenX + plaats, 0, -HALF_BORD - 0.5F});
        }
    }
}

void Zee3D::tekenWereld(float tijd) {
    tekenWater(tijd);
    if (eigenBord == nullptr || vijandBord == nullptr) {
        return;
    }
    tekenBord(*eigenBord, true, MIDDEN_EIGEN, tijd);
    tekenBord(*vijandBord, false, MIDDEN_VIJAND, tijd);
    for (const Coordinaat& vak : voorbeeld) {
        tekenPlaat(true, vak, voorbeeldGeldig ? QColor(70, 200, 110) : QColor(225, 70, 60));
    }
    bool opEigenBord = false;
    Coordinaat vak;
    if (vijandActief && isMuisOpBeeld() && vakOnder(getMuis(), opEigenBord, vak) && !opEigenBord) {
        tekenPlaat(false, vak, QColor(255, 200, 50));  // hier zou je schieten
    }
}

void Zee3D::tekenWater(float tijd) {
    const float middens[2] = {MIDDEN_EIGEN, MIDDEN_VIJAND};
    const float actief[2] = {eigenActief ? 1.0F : 0.0F, vijandActief ? 1.0F : 0.0F};
    waterShader->bind();
    waterShader->setUniformValue("camera", getCamera());
    waterShader->setUniformValue("tijd", tijd);
    waterShader->setUniformValue("oog", getCameraPlaats());
    waterShader->setUniformValue("zon", ZON);
    waterShader->setUniformValue("lucht", gamecenter::alsVector(LUCHT));
    waterShader->setUniformValueArray("middens", middens, 2, 1);
    waterShader->setUniformValueArray("actief", actief, 2, 1);
    water->opbouw.bind();
    glDrawArrays(GL_TRIANGLES, 0, water->aantal);
    water->opbouw.release();
    waterShader->release();
}

void Zee3D::tekenBord(const logica::Bord& bord, bool toonSchepen, float middenX, float tijd) {
    for (const Voorwerp& voorwerp : zichtbareVoorwerpen(bord, toonSchepen)) {
        const float x = voorwerp.kolom - HALF_BORD + middenX;
        const float z = voorwerp.rij - HALF_BORD;
        const float y = golfHoogte(x, z, tijd);
        QMatrix4x4 plaats;
        plaats.translate(x, y, z);
        switch (voorwerp.soort) {
        case Voorwerp::Soort::Schip:
            tekenSchip(voorwerp, x, z, tijd);
            break;
        case Voorwerp::Soort::Treffer: {
            const float flakker = 1.0F + 0.18F * std::sin(9.0F * tijd + 5.0F * x + 3.0F * z);
            plaats.translate(0, 0.1F, 0);
            QMatrix4x4 buiten = plaats;
            buiten.scale(0.55F, 1.15F * flakker, 0.55F);
            tekenModel(*kegel, buiten, QColor(235, 70, 20), 1.0F);
            // De gele kern staat een beetje naar de camera toe, zodat je hem vanuit elke hoek ziet.
            const QVector3D naarCamera = QVector3D(getCameraPlaats().x() - x, 0, getCameraPlaats().z() - z).normalized();
            plaats.translate(0.18F * naarCamera);
            plaats.scale(0.34F, 0.8F / flakker, 0.34F);
            tekenModel(*kegel, plaats, QColor(255, 200, 60), 1.0F);
            break;
        }
        case Voorwerp::Soort::Misser:
            plaats.scale(0.36F, 0.42F, 0.36F);
            tekenModel(*kegel, plaats, Qt::white, 0.3F);
            break;
        }
    }
}

void Zee3D::tekenSchip(const Voorwerp& schip, float x, float z, float tijd) {
    const float lengte = static_cast<float>(schip.lengte) - 0.2F;
    const QColor rompKleur = schip.gezonken ? QColor(60, 52, 50) : QColor(105, 115, 125);
    const QColor brugKleur = schip.gezonken ? QColor(80, 70, 66) : QColor(165, 175, 185);

    QMatrix4x4 basis;
    basis.translate(x, golfHoogte(x, z, tijd) - 0.12F, z);
    if (!schip.verticaal) {
        basis.rotate(90, 0, 1, 0);  // de romp ligt standaard langs de rijen
    }
    if (schip.gezonken) {
        basis.translate(0, -0.12F, 0);
        basis.rotate(24, 0, 0, 1);
        basis.rotate(5, 1, 0, 0);
    } else {
        basis.rotate(2.0F * std::sin(1.2F * tijd + x), 0, 0, 1);  // zachtjes schommelen
    }

    QMatrix4x4 deel = basis;
    deel.scale(0.72F, 0.42F, lengte);
    tekenModel(*romp, deel, rompKleur);

    deel = basis;
    deel.translate(0, 0.42F, -0.12F * lengte);
    deel.scale(0.34F, 0.3F, 0.26F * lengte);
    tekenModel(*blok, deel, brugKleur);

    deel = basis;
    deel.translate(0, 0.7F, -0.15F * lengte);
    deel.scale(0.16F, 0.28F, 0.16F);
    tekenModel(*blok, deel, brugKleur.darker(130));  // schoorsteen
}

void Zee3D::tekenPlaat(bool opEigenBord, const Coordinaat& vak, const QColor& kleur) {
    QMatrix4x4 plaats;
    plaats.translate(static_cast<float>(vak.getKolom()) + 0.5F - HALF_BORD + (opEigenBord ? MIDDEN_EIGEN : MIDDEN_VIJAND),
                     0.0F, static_cast<float>(vak.getRij()) + 0.5F - HALF_BORD);
    plaats.scale(0.86F, 0.16F, 0.86F);  // net hoog genoeg om boven de golven uit te komen
    tekenModel(*blok, plaats, kleur, 0.4F);
}

void Zee3D::verwerkMuis() {
    bool opEigenBord = false;
    Coordinaat vak;
    if (isMuisOpBeeld() && vakOnder(getMuis(), opEigenBord, vak) && opEigenBord) {
        emit eigenVakAangewezen(vak);
    } else {
        wisVoorbeeld();
    }
}

void Zee3D::verwerkRechtsklik() {
    emit rechtsGeklikt();
}

void Zee3D::verwerkKlik(const QPointF& punt) {
    bool opEigenBord = false;
    Coordinaat vak;
    if (!vakOnder(punt, opEigenBord, vak)) {
        return;
    }
    if (opEigenBord) {
        emit eigenVakGeklikt(vak);
    } else {
        emit vijandVakGeklikt(vak);
    }
}

}  // namespace zeeslag::gui
