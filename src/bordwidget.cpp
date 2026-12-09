#include "bordwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>

namespace zeeslag::gui {

using logica::Coordinaat;
using logica::Vak;

BordWidget::BordWidget(bool toonSchepen, QWidget* parent)
    : QWidget(parent), bord(nullptr), toonSchepen(toonSchepen), voorbeeld(), voorbeeldGeldig(false), actief(false) {
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BordWidget::setBord(const logica::Bord* nieuwBord) {
    bord = nieuwBord;
    update();
}

void BordWidget::setVoorbeeld(const std::vector<Coordinaat>& vakken, bool geldig) {
    voorbeeld = vakken;
    voorbeeldGeldig = geldig;
    update();
}

void BordWidget::wisVoorbeeld() {
    if (!voorbeeld.empty()) {
        voorbeeld.clear();
        update();
    }
}

void BordWidget::setActief(bool isActief) {
    actief = isActief;
    update();
}

double BordWidget::vakGrootte() const {
    return std::max(1.0, std::min(width() - MARGE - 4.0, height() - MARGE - 4.0) / Coordinaat::GROOTTE);
}

QRectF BordWidget::vakRechthoek(int rij, int kolom) const {
    const double grootte = vakGrootte();
    return {MARGE + kolom * grootte, MARGE + rij * grootte, grootte, grootte};
}

bool BordWidget::vakOnder(const QPointF& punt, int& rij, int& kolom) const {
    const double grootte = vakGrootte();
    kolom = static_cast<int>((punt.x() - MARGE) / grootte);
    rij = static_cast<int>((punt.y() - MARGE) / grootte);
    return punt.x() >= MARGE && punt.y() >= MARGE && Coordinaat::ligtOpBord(rij, kolom);
}

void BordWidget::paintEvent(QPaintEvent* /*event*/) {
    // Vaste kleuren als statics in de functie: geen globals, en ze worden maar één keer aangemaakt.
    static const QColor kleurWater(214, 232, 248);
    static const QColor kleurRaster(150, 178, 204);
    static const QColor kleurSchip(96, 110, 128);
    static const QColor kleurRaak(232, 93, 63);
    static const QColor kleurGezonken(140, 32, 32);
    static const QColor kleurMis(90, 120, 150);
    static const QColor kleurActief(37, 99, 235);

    QPainter schilder(this);
    schilder.setRenderHint(QPainter::Antialiasing);
    const double grootte = vakGrootte();

    // Letters links (rijen A-J) en cijfers boven (kolommen 1-10).
    schilder.setPen(palette().color(QPalette::WindowText));
    for (int i = 0; i < Coordinaat::GROOTTE; ++i) {
        schilder.drawText(QRectF(0, MARGE + i * grootte, MARGE - 4, grootte), Qt::AlignRight | Qt::AlignVCenter,
                          QString(QChar('A' + i)));
        schilder.drawText(QRectF(MARGE + i * grootte, 0, grootte, MARGE - 2), Qt::AlignHCenter | Qt::AlignBottom,
                          QString::number(i + 1));
    }

    for (int rij = 0; rij < Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < Coordinaat::GROOTTE; ++kolom) {
            const Coordinaat c(rij, kolom);
            const QRectF vak = vakRechthoek(rij, kolom);
            schilder.fillRect(vak, kleurWater);

            if (bord == nullptr) {
                continue;
            }
            const Vak toestand = bord->getVak(c);
            const logica::Schip* schip = bord->schipOp(c);
            const bool gezonken = schip != nullptr && schip->isGezonken();

            if ((toonSchepen && schip != nullptr) || gezonken) {
                schilder.fillRect(vak.adjusted(2, 2, -2, -2), gezonken ? kleurGezonken : kleurSchip);
            }
            if (toestand == Vak::Mis) {
                schilder.setPen(Qt::NoPen);
                schilder.setBrush(kleurMis);
                schilder.drawEllipse(vak.center(), grootte * 0.12, grootte * 0.12);
            } else if (toestand == Vak::Raak) {
                schilder.setPen(QPen(gezonken ? Qt::white : kleurRaak, std::max(2.0, grootte * 0.1), Qt::SolidLine,
                                     Qt::RoundCap));
                const QRectF kruis = vak.adjusted(grootte * 0.25, grootte * 0.25, -grootte * 0.25, -grootte * 0.25);
                schilder.drawLine(kruis.topLeft(), kruis.bottomRight());
                schilder.drawLine(kruis.topRight(), kruis.bottomLeft());
            }
        }
    }

    // Voorbeeld van het schip dat geplaatst wordt.
    // Vereiste 38: 38. at least 4 useful const references for variables
    // We tekenen elk voorbeeldvak alleen; een const referentie vermijdt een kopie per vak en per hertekening.
    for (const Coordinaat& c : voorbeeld) {
        QColor kleur = voorbeeldGeldig ? QColor(34, 160, 90) : QColor(220, 50, 50);
        kleur.setAlpha(150);
        schilder.fillRect(vakRechthoek(c.getRij(), c.getKolom()).adjusted(2, 2, -2, -2), kleur);
    }

    // Rasterlijnen en rand.
    schilder.setBrush(Qt::NoBrush);
    schilder.setPen(QPen(kleurRaster, 1));
    for (int i = 0; i <= Coordinaat::GROOTTE; ++i) {
        schilder.drawLine(QPointF(MARGE + i * grootte, MARGE), QPointF(MARGE + i * grootte, MARGE + 10 * grootte));
        schilder.drawLine(QPointF(MARGE, MARGE + i * grootte), QPointF(MARGE + 10 * grootte, MARGE + i * grootte));
    }
    if (actief) {
        schilder.setPen(QPen(kleurActief, 3));
        schilder.drawRect(QRectF(MARGE, MARGE, 10 * grootte, 10 * grootte));
    }
}

void BordWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton) {
        emit rechtsGeklikt();
        return;
    }
    int rij = 0;
    int kolom = 0;
    if (event->button() == Qt::LeftButton && vakOnder(event->position(), rij, kolom)) {
        emit vakGeklikt(Coordinaat(rij, kolom));
    }
}

void BordWidget::mouseMoveEvent(QMouseEvent* event) {
    int rij = 0;
    int kolom = 0;
    if (vakOnder(event->position(), rij, kolom)) {
        emit vakAangewezen(Coordinaat(rij, kolom));
    } else {
        wisVoorbeeld();
    }
}

void BordWidget::leaveEvent(QEvent* /*event*/) {
    wisVoorbeeld();
}

}  // namespace zeeslag::gui
