#pragma once

#include <QWidget>
#include <vector>

#include "bord.h"
#include "coordinaat.h"

namespace zeeslag::gui {

// Vereiste 51: 51. useful Qt class (self made)
// BordWidget is een eigen QWidget die een Bord zelf tekent in paintEvent (water, schepen, mis, raak, gezonken) en
// muisklikken vertaalt naar een Coordinaat. Je ziet hem op een pc zonder OpenGL, waar het 3D-beeld niet kan. Dezelfde
// klasse wordt twee keer gebruikt: voor je eigen vloot (schepen zichtbaar) en voor het water van de tegenstander
// (schepen verborgen tot ze zinken).
class BordWidget : public QWidget {
    Q_OBJECT

public:
    explicit BordWidget(bool toonSchepen, QWidget* parent = nullptr);

    /// Het bord dat getekend wordt. nullptr = nog geen spel: er wordt een leeg rooster getekend.
    void setBord(const logica::Bord* nieuwBord);
    /// Laat zien waar een schip zou komen tijdens het plaatsen (groen = mag, rood = mag niet).
    void setVoorbeeld(const std::vector<logica::Coordinaat>& vakken, bool geldig);
    void wisVoorbeeld();
    /// Markeert het bord waarop nu geschoten moet worden.
    void setActief(bool isActief);

    QSize sizeHint() const override { return {440, 440}; }
    QSize minimumSizeHint() const override { return {260, 260}; }

signals:
    void vakGeklikt(zeeslag::logica::Coordinaat vak);
    void vakAangewezen(zeeslag::logica::Coordinaat vak);
    void rechtsGeklikt();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    bool vakOnder(const QPointF& punt, int& rij, int& kolom) const;
    double vakGrootte() const;
    QRectF vakRechthoek(int rij, int kolom) const;

    static constexpr int MARGE = 26;  // ruimte voor de letters en cijfers rond het rooster

    const logica::Bord* bord;
    bool toonSchepen;
    std::vector<logica::Coordinaat> voorbeeld;
    bool voorbeeldGeldig;
    bool actief;
};

}  // namespace zeeslag::gui
