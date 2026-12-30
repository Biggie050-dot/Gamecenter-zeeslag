#include "schaakbord3d.h"

#include <QPainter>
#include <QPolygonF>
#include <QVector2D>
#include <algorithm>
#include <cmath>
#include <utility>

namespace schaken {

using gamecenter::voegDriehoekToe;
using gamecenter::voegVlakToe;
using gamecenter::Vorm;

namespace {

constexpr float PI = 3.14159265F;
constexpr qint64 ZET_DUUR = 260;  // milliseconden
constexpr std::array<float, 7> HOOGTE{0.0F, 0.64F, 0.88F, 0.95F, 0.74F, 1.12F, 1.26F};  // op volgorde van Soort

/// Omtrek van een stuk van onder naar boven: straal en hoogte.
using Omtrek = std::vector<std::pair<float, float>>;

/// Midden van een veld in de 3D-wereld. Wit staat vooraan (z positief).
QVector3D midden(const Veld& veld, float hoogte = 0.0F) {
    return {static_cast<float>(veld.kolom) - 3.5F, hoogte, 3.5F - static_cast<float>(veld.rij)};
}

/// Elk stuk staat op dezelfde soort voet; alleen de grootte verschilt.
Omtrek voet(float straal) {
    return {{straal, 0.0F},          {straal, 0.06F},         {straal * 0.88F, 0.10F}, {straal * 0.92F, 0.13F},
            {straal * 0.66F, 0.18F}, {straal * 0.48F, 0.26F}};
}

void voegBolToe(Omtrek& omtrek, float hoogte, float straal, float vanHoek = -60.0F) {
    for (int stap = 0; stap <= 10; ++stap) {
        const float hoek = (vanHoek + (90.0F - vanHoek) * static_cast<float>(stap) / 10) * PI / 180;
        omtrek.emplace_back(straal * std::cos(hoek), hoogte + straal * std::sin(hoek));
    }
}

/// Draait een omtrek rond de as, zoals een houtdraaier een schaakstuk maakt.
void voegDraaivormToe(Vorm& vorm, const Omtrek& omtrek) {
    constexpr int KANTEN = 28;
    for (std::size_t i = 0; i + 1 < omtrek.size(); ++i) {
        const auto [straal1, hoogte1] = omtrek[i];
        const auto [straal2, hoogte2] = omtrek[i + 1];
        const QVector2D helling = QVector2D(hoogte2 - hoogte1, straal1 - straal2).normalized();
        const auto voegPuntToe = [&vorm, &helling](float straal, float hoogte, float hoek) {
            // De normaal wijst recht van de as weg, zodat het stuk mooi rond lijkt.
            vorm.insert(vorm.end(), {straal * std::cos(hoek), hoogte, straal * std::sin(hoek),
                                     helling.x() * std::cos(hoek), helling.y(), helling.x() * std::sin(hoek)});
        };
        for (int kant = 0; kant < KANTEN; ++kant) {
            const float hoek1 = 2 * PI * static_cast<float>(kant) / KANTEN;
            const float hoek2 = 2 * PI * static_cast<float>(kant + 1) / KANTEN;
            voegPuntToe(straal1, hoogte1, hoek1);
            voegPuntToe(straal2, hoogte2, hoek1);
            voegPuntToe(straal2, hoogte2, hoek2);
            voegPuntToe(straal1, hoogte1, hoek1);
            voegPuntToe(straal2, hoogte2, hoek2);
            voegPuntToe(straal1, hoogte1, hoek2);
        }
    }
}

/// Voegt een blok toe met het opgegeven midden (onderaan) en de opgegeven afmetingen.
void voegBlokToe(Vorm& vorm, const QVector3D& plaats, const QVector3D& grootte) {
    const Vorm blok = gamecenter::blokVorm();
    for (std::size_t i = 0; i < blok.size(); i += 6) {
        vorm.insert(vorm.end(), {plaats.x() + blok[i] * grootte.x(), plaats.y() + blok[i + 1] * grootte.y(),
                                 plaats.z() + blok[i + 2] * grootte.z(), blok[i + 3], blok[i + 4], blok[i + 5]});
    }
}

Vorm pionVorm() {
    Omtrek omtrek = voet(0.29F);
    omtrek.insert(omtrek.end(), {{0.09F, 0.40F}, {0.17F, 0.42F}, {0.17F, 0.44F}, {0.08F, 0.46F}});
    voegBolToe(omtrek, 0.52F, 0.13F);
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);
    return vorm;
}

Vorm torenVorm() {
    Omtrek omtrek = voet(0.33F);
    omtrek.insert(omtrek.end(), {{0.17F, 0.50F}, {0.24F, 0.54F}, {0.24F, 0.64F}, {0.16F, 0.64F}, {0.16F, 0.60F}, {0.0F, 0.60F}});
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);
    for (int i = 0; i < 6; ++i) {  // kantelen
        const float hoek = 2 * PI * static_cast<float>(i) / 6;
        voegBlokToe(vorm, {0.195F * std::cos(hoek), 0.63F, 0.195F * std::sin(hoek)}, {0.10F, 0.10F, 0.10F});
    }
    return vorm;
}

Vorm loperVorm() {
    Omtrek omtrek = voet(0.32F);
    omtrek.insert(omtrek.end(), {{0.10F, 0.54F}, {0.19F, 0.57F}, {0.19F, 0.60F}, {0.10F, 0.62F}, {0.15F, 0.68F},
                                 {0.155F, 0.73F}, {0.12F, 0.81F}, {0.06F, 0.88F}});
    voegBolToe(omtrek, 0.91F, 0.045F);
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);
    return vorm;
}

Vorm dameVorm() {
    Omtrek omtrek = voet(0.36F);
    omtrek.insert(omtrek.end(), {{0.12F, 0.66F}, {0.22F, 0.70F}, {0.22F, 0.73F}, {0.12F, 0.76F}, {0.21F, 0.99F}, {0.13F, 0.97F}});
    voegBolToe(omtrek, 1.03F, 0.08F, -40.0F);
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);
    for (int i = 0; i < 8; ++i) {  // punten van de kroon
        const float hoek = 2 * PI * static_cast<float>(i) / 8;
        voegBlokToe(vorm, {0.185F * std::cos(hoek), 0.96F, 0.185F * std::sin(hoek)}, {0.065F, 0.08F, 0.065F});
    }
    return vorm;
}

Vorm koningVorm() {
    Omtrek omtrek = voet(0.37F);
    omtrek.insert(omtrek.end(), {{0.13F, 0.70F}, {0.23F, 0.74F}, {0.23F, 0.77F}, {0.13F, 0.80F}, {0.21F, 1.00F}, {0.18F, 1.04F}, {0.0F, 1.08F}});
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);
    voegBlokToe(vorm, {0, 1.05F, 0}, {0.06F, 0.22F, 0.06F});  // kruis
    voegBlokToe(vorm, {0, 1.14F, 0}, {0.18F, 0.06F, 0.06F});
    return vorm;
}

/// Het paard is het enige stuk dat niet rond is: een voet met daarop een uitgesneden paardenhoofd dat naar -z kijkt.
Vorm paardVorm() {
    Omtrek omtrek = voet(0.32F);
    omtrek.emplace_back(0.0F, 0.27F);
    Vorm vorm;
    voegDraaivormToe(vorm, omtrek);

    const std::vector<QPointF> silhouet{{-0.17, 0.22}, {0.17, 0.22}, {0.15, 0.34}, {0.09, 0.46}, {0.20, 0.47},
                                        {0.28, 0.52},  {0.29, 0.59}, {0.20, 0.68}, {0.10, 0.79}, {0.05, 0.88},
                                        {-0.01, 0.80}, {-0.11, 0.73}, {-0.19, 0.58}, {-0.20, 0.38}};  // vooruit en hoogte
    const QPointF hart(-0.03, 0.54);
    const auto punt = [&hart](const QPointF& p, float dikte, double krimp) {
        const QPointF q = hart + (p - hart) * krimp;
        return QVector3D(dikte, static_cast<float>(q.y()), static_cast<float>(-q.x()));
    };
    for (std::size_t i = 0; i < silhouet.size(); ++i) {
        const QPointF& a = silhouet[i];
        const QPointF& b = silhouet[(i + 1) % silhouet.size()];
        voegVlakToe(vorm, punt(a, -0.07F, 1), punt(b, -0.07F, 1), punt(b, 0.07F, 1), punt(a, 0.07F, 1));
        for (float kant : {-1.0F, 1.0F}) {
            voegVlakToe(vorm, punt(a, kant * 0.07F, 1), punt(b, kant * 0.07F, 1), punt(b, kant * 0.12F, 0.8),
                        punt(a, kant * 0.12F, 0.8));  // schuine rand
            voegDriehoekToe(vorm, punt(a, kant * 0.12F, 0.8), punt(b, kant * 0.12F, 0.8), punt(hart, kant * 0.12F, 1));
        }
    }
    return vorm;
}

Vorm schijfVorm() {
    Vorm vorm;
    voegDraaivormToe(vorm, {{1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}});
    return vorm;
}

QColor meng(const QColor& a, const QColor& b, float deel) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * deel, a.greenF() + (b.greenF() - a.greenF()) * deel,
                            a.blueF() + (b.blueF() - a.blueF()) * deel);
}

}  // namespace

SchaakBord3D::SchaakBord3D(QWidget* parent)
    : Beeld3D({5.6F, 4.0F, 50.0F}, QColor(36, 41, 50), parent),
    stelling(),
    laatsteZet(),
    gekozen(),
    doelen(),
    sindsZet(),
    blok(nullptr),
    schijf(nullptr),
    stukken{} {}

void SchaakBord3D::setStelling(const Stelling& nieuweStelling, const std::optional<Zet>& zet) {
    stelling = nieuweStelling;
    laatsteZet = zet;
    if (zet) {
        sindsZet.start();
    } else {
        sindsZet.invalidate();
    }
    wisKeuze();
}

void SchaakBord3D::setKeuze(const Veld& veld, const std::vector<Zet>& zetten) {
    gekozen = veld;
    doelen = zetten;
    update();
}

void SchaakBord3D::wisKeuze() {
    gekozen.reset();
    doelen.clear();
    update();
}

void SchaakBord3D::setZwartOnderaan(bool zwart) {
    setKijkrichting(zwart ? 180.0F : 0.0F);
}

QPointF SchaakBord3D::plaatsOpScherm(const Veld& veld, float hoogte) const {
    return naarScherm(midden(veld, hoogte));
}

bool SchaakBord3D::isInBeweging() const {
    return sindsZet.isValid() && sindsZet.elapsed() < ZET_DUUR + 100;  // even langer, zodat het laatste beeld klopt
}

bool SchaakBord3D::isDoel(const Veld& veld) const {
    return std::any_of(doelen.begin(), doelen.end(), [&veld](const Zet& zet) { return zet.naar == veld; });
}

std::optional<Veld> SchaakBord3D::veldOnder(const QPointF& punt) const {
    const Straal straal = straalDoor(punt);
    const QVector3D richting = straal.richting.normalized();

    // Een stuk steekt boven zijn veld uit. Kijk dus eerst of de lijn een stuk raakt, en neem het stuk dat vooraan staat.
    std::optional<Veld> gevonden;
    float dichtst = 0.0F;
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        const Stuk stuk = stelling.getStuk(veld);
        if (stuk.isLeeg()) {
            continue;
        }
        const float hoogte = HOOGTE[static_cast<std::size_t>(stuk.soort)];
        for (float deel = 0.1F; deel < 1.0F; deel += 0.1F) {
            const QVector3D opStuk = midden(veld, deel * hoogte);
            const float afstand = QVector3D::dotProduct(opStuk - straal.begin, richting);
            const float ernaast = (straal.begin + afstand * richting).distanceToPoint(opStuk);
            if (ernaast < (deel < 0.35F ? 0.28F : 0.17F) && (!gevonden || afstand < dichtst)) {
                gevonden = veld;
                dichtst = afstand;
            }
        }
    }
    if (gevonden) {
        return gevonden;
    }
    QVector3D grond;
    if (!straal.raaktGrond(grond)) {
        return std::nullopt;
    }
    const Veld veld{static_cast<int>(std::floor(grond.x() + 4)), static_cast<int>(std::floor(4 - grond.z()))};
    return veld.ligtOpBord() ? std::optional<Veld>(veld) : std::nullopt;
}

void SchaakBord3D::verwerkKlik(const QPointF& punt) {
    if (const std::optional<Veld> veld = veldOnder(punt)) {
        emit veldGeklikt(*veld);
    }
}

QColor SchaakBord3D::veldKleur(const Veld& veld) const {
    QColor kleur = (veld.kolom + veld.rij) % 2 == 0 ? QColor(118, 84, 60) : QColor(226, 205, 172);
    if (laatsteZet && (laatsteZet->van == veld || laatsteZet->naar == veld)) {
        kleur = meng(kleur, QColor(225, 190, 60), 0.45F);
    }
    const Stuk stuk = stelling.getStuk(veld);
    if (stuk == Stuk{Soort::Koning, stelling.getBeurt()} && stelling.staatSchaak()) {
        kleur = QColor(215, 60, 50);
    }
    if (gekozen == veld) {
        kleur = QColor(105, 180, 95);
    } else if (isDoel(veld) && !stuk.isLeeg()) {
        kleur = meng(kleur, QColor(220, 60, 50), 0.6F);  // dit stuk kun je slaan
    }
    return kleur;
}

bool SchaakBord3D::bouwWereld() {
    blok = &maakModel(gamecenter::blokVorm());
    schijf = &maakModel(schijfVorm());
    stukken = {nullptr,
               &maakModel(pionVorm()),
               &maakModel(paardVorm()),
               &maakModel(loperVorm()),
               &maakModel(torenVorm()),
               &maakModel(dameVorm()),
               &maakModel(koningVorm())};
    return true;
}

void SchaakBord3D::tekenWereld(float) {
    tekenBord();
    const float gedaan =
        isInBeweging() ? std::min(1.0F, static_cast<float>(sindsZet.elapsed()) / static_cast<float>(ZET_DUUR)) : 1.0F;
    const float vlot = gedaan * gedaan * (3 - 2 * gedaan);  // traag beginnen en traag eindigen
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        const Stuk stuk = stelling.getStuk(veld);
        if (stuk.isLeeg()) {
            continue;
        }
        QVector3D plaats = midden(veld);
        if (laatsteZet && laatsteZet->naar == veld && gedaan < 1.0F) {
            plaats = midden(laatsteZet->van) + vlot * (plaats - midden(laatsteZet->van));
            plaats.setY((stuk.soort == Soort::Paard ? 0.9F : 0.15F) * std::sin(PI * vlot));  // een paard springt
        }
        tekenStuk(stuk, plaats);
    }
}

void SchaakBord3D::tekenBord() {
    QMatrix4x4 rand;
    rand.translate(0, -0.35F, 0);
    rand.scale(9.1F, 0.34F, 9.1F);
    tekenModel(*blok, rand, QColor(72, 48, 34), 0.0F, 0.15F);
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        QMatrix4x4 plaats;
        plaats.translate(midden(veld, -0.2F));
        plaats.scale(1.0F, 0.2F, 1.0F);
        tekenModel(*blok, plaats, veldKleur(veld), 0.0F, 0.1F);

        const bool leeg = stelling.getStuk(veld).isLeeg();
        if (leeg && !isDoel(veld)) {
            continue;
        }
        QMatrix4x4 opVeld;
        opVeld.translate(midden(veld));
        const float straal = leeg ? 0.16F : 0.41F;
        opVeld.scale(straal, leeg ? 0.03F : 0.004F, straal);
        // Een groene schijf waar je naartoe mag, of een donkere vlek als schaduw onder een stuk.
        tekenModel(*schijf, opVeld, leeg ? QColor(80, 165, 85) : veldKleur(veld).darker(135));
    }
}

void SchaakBord3D::tekenStuk(const Stuk& stuk, const QVector3D& plaats) {
    QMatrix4x4 model;
    model.translate(plaats);
    if (stuk.kleur == Kleur::Zwart) {
        model.rotate(180, 0, 1, 0);  // de paarden kijken naar de tegenstander
    }
    if (stuk.soort == Soort::Paard) {
        model.rotate(55, 0, 1, 0);  // schuin, want recht van voren herken je een paard niet
    }
    const QColor kleur = stuk.kleur == Kleur::Wit ? QColor(238, 226, 200) : QColor(58, 50, 52);
    tekenModel(*stukken[static_cast<std::size_t>(stuk.soort)], model, kleur, 0.0F, 0.35F);
}

void SchaakBord3D::tekenPlat(QPainter& schilder) {
    // Zelfde camera, maar dan met gewone vlakken en letters in plaats van 3D-modellen.
    schilder.setPen(Qt::NoPen);
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        const QVector3D hart = midden(veld);
        QPolygonF vlak;
        for (const auto& [x, z] : {std::pair{-0.5F, -0.5F}, {0.5F, -0.5F}, {0.5F, 0.5F}, {-0.5F, 0.5F}}) {
            vlak << naarScherm(hart + QVector3D(x, 0, z));
        }
        const bool leegDoel = isDoel(veld) && stelling.getStuk(veld).isLeeg();
        schilder.setBrush(leegDoel ? meng(veldKleur(veld), QColor(80, 165, 85), 0.6F) : veldKleur(veld));
        schilder.drawPolygon(vlak);
    }
    static const QString TEKENS = QStringLiteral(" \u265F\u265E\u265D\u265C\u265B\u265A");  // op volgorde van Soort
    const double grootte = naarScherm(midden({4, 4})).x() - naarScherm(midden({3, 4})).x();
    QFont lettertype = font();
    lettertype.setPixelSize(std::max(8, static_cast<int>(std::abs(grootte) * 0.75)));
    schilder.setFont(lettertype);
    for (int i = 0; i < 64; ++i) {
        const Veld veld{i % 8, i / 8};
        const Stuk stuk = stelling.getStuk(veld);
        if (!stuk.isLeeg()) {
            schilder.setPen(stuk.kleur == Kleur::Wit ? Qt::white : Qt::black);
            const QRectF vak(plaatsOpScherm(veld) - QPointF(60, 60), QSizeF(120, 120));
            schilder.drawText(vak, Qt::AlignCenter, TEKENS.mid(static_cast<int>(stuk.soort), 1));
        }
    }
    schilder.setFont(font());
}

void SchaakBord3D::tekenTekst(QPainter& schilder) {
    schilder.setPen(QColor(235, 220, 195));
    const float voorkant = getCameraPlaats().z() >= 0 ? 4.28F : -4.28F;  // de letters staan altijd aan jouw kant
    const float linkerkant = getCameraPlaats().z() >= 0 ? -4.28F : 4.28F;
    for (int i = 0; i < 8; ++i) {
        const float plaats = static_cast<float>(i) - 3.5F;
        schrijf(schilder, QString(QChar('a' + i)), {plaats, 0, voorkant});
        schrijf(schilder, QString::number(i + 1), {linkerkant, 0, -plaats});
    }
}

}  // namespace schaken
