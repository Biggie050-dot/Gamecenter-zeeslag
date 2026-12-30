#include "startvenster.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "hoofdvenster.h"
#include "schaakvenster.h"

namespace gamecenter {

StartVenster::StartVenster(QWidget* parent) : QWidget(parent) {
    setWindowTitle(tr("Gamecenter"));
    setObjectName("startvenster");
    setStyleSheet(R"(
        #startvenster { background: #12304a; }
        QLabel { color: white; }
        QPushButton {
            background: #1d4a6e; color: white; border: 2px solid #2f6b9a; border-radius: 12px; padding: 24px;
        }
        QPushButton:hover, QPushButton:focus { background: #26608d; border-color: #ffc733; }
    )");

    auto* titel = new QLabel(tr("Gamecenter"));
    QFont lettertype = titel->font();
    lettertype.setPointSizeF(lettertype.pointSizeF() * 2.6);
    lettertype.setBold(true);
    titel->setFont(lettertype);
    titel->setAlignment(Qt::AlignCenter);
    auto* vraag = new QLabel(tr("Welk spel wil je spelen?"));
    vraag->setAlignment(Qt::AlignCenter);

    QPushButton* zeeslagKnop = maakKnop("zeeslag", QStringLiteral("\u2693"), tr("Zeeslag"), tr("Laat de vloot van je tegenstander zinken"));
    QPushButton* schaakKnop = maakKnop("schaken", QStringLiteral("\u265E"), tr("Schaken"), tr("Zet de koning van je tegenstander schaakmat"));
    connect(zeeslagKnop, &QPushButton::clicked, this, [this] { open<zeeslag::gui::HoofdVenster>(); });
    connect(schaakKnop, &QPushButton::clicked, this, [this] { open<schaken::SchaakVenster>(); });

    auto* knoppen = new QHBoxLayout();
    knoppen->setSpacing(20);
    knoppen->addWidget(zeeslagKnop);
    knoppen->addWidget(schaakKnop);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 32, 40, 40);
    layout->setSpacing(16);
    layout->addWidget(titel);
    layout->addWidget(vraag);
    layout->addLayout(knoppen, 1);
    resize(720, 400);
}

QPushButton* StartVenster::maakKnop(const QString& naam, const QString& symbool, const QString& titel,
                                    const QString& uitleg) {
    auto* knop = new QPushButton();
    knop->setObjectName(naam);
    knop->setAccessibleName(titel);
    knop->setCursor(Qt::PointingHandCursor);
    knop->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    knop->setMinimumSize(260, 180);

    auto* symboolLabel = new QLabel(symbool);
    QFont lettertype = symboolLabel->font();
    lettertype.setPointSizeF(lettertype.pointSizeF() * 4);
    symboolLabel->setFont(lettertype);
    auto* titelLabel = new QLabel(titel);
    lettertype = titelLabel->font();
    lettertype.setPointSizeF(lettertype.pointSizeF() * 1.8);
    lettertype.setBold(true);
    titelLabel->setFont(lettertype);
    auto* uitlegLabel = new QLabel(uitleg);
    uitlegLabel->setWordWrap(true);

    auto* layout = new QVBoxLayout(knop);
    layout->addStretch();
    for (QLabel* label : {symboolLabel, titelLabel, uitlegLabel}) {
        label->setAlignment(Qt::AlignCenter);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);  // een klik op de tekst is een klik op de knop
        layout->addWidget(label);
    }
    layout->addStretch();
    return knop;
}

}  // namespace gamecenter
