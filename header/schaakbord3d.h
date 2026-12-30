#pragma once

#include <QElapsedTimer>
#include <array>
#include <optional>
#include <vector>

#include "beeld3d.h"
#include "stelling.h"

namespace schaken {

// Vereiste 4: 4. useful and correct inheritance (explain why)
// SchaakBord3D is een Beeld3D: het erft het tekenen met OpenGL, de camera en het klikken, die voor Zeeslag al bestonden. Hier
// staat alleen wat eigen is aan schaken: de vorm van de stukken, het bord en welk veld bij een klik hoort.
class SchaakBord3D : public gamecenter::Beeld3D {
    Q_OBJECT

public:
    explicit SchaakBord3D(QWidget* parent = nullptr);

    /// Toont een stelling. Geef je de laatste zet mee, dan schuift dat stuk zichtbaar naar zijn nieuwe veld.
    void setStelling(const Stelling& nieuweStelling, const std::optional<Zet>& zet = std::nullopt);
    /// Markeert het gekozen stuk en de velden waar het naartoe mag.
    void setKeuze(const Veld& veld, const std::vector<Zet>& zetten);
    void wisKeuze();
    void setZwartOnderaan(bool zwart);
    /// Waar het midden van een veld op het scherm staat, eventueel op een bepaalde hoogte boven het bord.
    QPointF plaatsOpScherm(const Veld& veld, float hoogte = 0.0F) const;

signals:
    void veldGeklikt(schaken::Veld veld);

protected:
    bool bouwWereld() override;
    void tekenWereld(float tijd) override;
    void tekenPlat(QPainter& schilder) override;
    void tekenTekst(QPainter& schilder) override;
    void verwerkKlik(const QPointF& punt) override;
    bool isInBeweging() const override;

private:
    std::optional<Veld> veldOnder(const QPointF& punt) const;
    bool isDoel(const Veld& veld) const;
    QColor veldKleur(const Veld& veld) const;
    void tekenBord();
    void tekenStuk(const Stuk& stuk, const QVector3D& plaats);

    Stelling stelling;
    std::optional<Zet> laatsteZet;
    std::optional<Veld> gekozen;
    std::vector<Zet> doelen;
    QElapsedTimer sindsZet;

    gamecenter::Model* blok;
    gamecenter::Model* schijf;
    std::array<gamecenter::Model*, 7> stukken;  // op volgorde van Soort; Soort::Geen heeft geen model
};

}  // namespace schaken
