#include "schaakvenster.h"

#include <QAction>
#include <QCloseEvent>
#include <QFutureWatcher>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <array>

#include "schaakbord3d.h"

namespace schaken {

SchaakVenster::SchaakVenster(QWidget* parent)
    : QMainWindow(parent),
    partij(),
    bord(new SchaakBord3D()),
    beurtTekst(new QLabel()),
    gekozen(),
    zwartOnderaan(false),
    tegenstander(Tegenstander::MakkelijkeComputer),
    spelNummer(0),
    denkwerk(),
    stopSein(std::make_shared<std::atomic<bool>>(false)) {
    setWindowTitle(tr("Schaken"));

    QFont lettertype = beurtTekst->font();
    lettertype.setPointSizeF(lettertype.pointSizeF() * 1.25);
    lettertype.setBold(true);
    beurtTekst->setFont(lettertype);

    auto* centraal = new QWidget(this);
    auto* layout = new QVBoxLayout(centraal);
    layout->addWidget(beurtTekst);
    layout->addWidget(bord, 1);
    setCentralWidget(centraal);
    bouwMenu();

    connect(bord, &SchaakBord3D::veldGeklikt, this, &SchaakVenster::verwerkKlik);
    resize(900, 760);
    nieuwSpel(Tegenstander::MakkelijkeComputer);
}

SchaakVenster::~SchaakVenster() {
    stopDenken();
    denkwerk.waitForFinished();
}

void SchaakVenster::bouwMenu() {
    QMenu* spelMenu = menuBar()->addMenu(tr("&Spel"));
    QAction* makkelijk = spelMenu->addAction(tr("Nieuw spel: &makkelijk"));
    makkelijk->setShortcut(QKeySequence::New);
    connect(makkelijk, &QAction::triggered, this, [this] { nieuwSpel(Tegenstander::MakkelijkeComputer); });
    QAction* moeilijk = spelMenu->addAction(tr("Nieuw spel: m&oeilijk"));
    connect(moeilijk, &QAction::triggered, this, [this] { nieuwSpel(Tegenstander::MoeilijkeComputer); });
    QAction* metTwee = spelMenu->addAction(tr("Nieuw spel: met &twee op deze pc"));
    connect(metTwee, &QAction::triggered, this, [this] { nieuwSpel(Tegenstander::Mens); });
    spelMenu->addSeparator();
    QAction* draai = spelMenu->addAction(tr("Bord &draaien"));
    draai->setShortcut(Qt::Key_R);
    connect(draai, &QAction::triggered, this, &SchaakVenster::draaiBord);
    spelMenu->addSeparator();
    QAction* terug = spelMenu->addAction(tr("Terug naar het &Gamecenter"));
    connect(terug, &QAction::triggered, this, &QWidget::close);
}

void SchaakVenster::nieuwSpel(Tegenstander soort) {
    stopDenken();
    tegenstander = soort;
    ++spelNummer;
    partij = SchaakPartij();
    gekozen.reset();
    bord->setStelling(partij.getStelling());
    werkTekstBij();
    statusBar()->showMessage(tr("Klik op een stuk en daarna op het veld waar het naartoe moet."));
}

void SchaakVenster::draaiBord() {
    zwartOnderaan = !zwartOnderaan;
    bord->setZwartOnderaan(zwartOnderaan);
}

void SchaakVenster::verwerkKlik(const Veld& veld) {
    if (partij.isGedaan() || isComputerAanZet()) {
        return;
    }
    const Stelling& stelling = partij.getStelling();
    if (gekozen) {
        const std::vector<Zet> zetten = stelling.geldigeZettenVan(*gekozen);
        const auto zet = std::find_if(zetten.begin(), zetten.end(), [&veld](const Zet& z) { return z.naar == veld; });
        if (zet != zetten.end()) {
            speel(*zet);
            return;
        }
    }
    const Stuk stuk = stelling.getStuk(veld);
    if (stuk.isLeeg() || stuk.kleur != stelling.getBeurt() || gekozen == veld) {
        gekozen.reset();
        bord->wisKeuze();
        return;
    }
    gekozen = veld;
    bord->setKeuze(veld, stelling.geldigeZettenVan(veld));
}

void SchaakVenster::speel(Zet zet) {
    if (zet.promotie != Soort::Geen && !isComputerAanZet()) {
        zet.promotie = vraagPromotie();
        if (zet.promotie == Soort::Geen) {
            return;
        }
    }
    try {
        partij.speel(zet);
    } catch (const OngeldigeZet& fout) {
        statusBar()->showMessage(QString::fromStdString(fout.what()), 3000);
        return;
    }
    gekozen.reset();
    bord->setStelling(partij.getStelling(), zet);
    statusBar()->showMessage(tr("%1 speelde %2 - %3")
                                 .arg(naamVan(tegenpartij(partij.getStelling().getBeurt())),
                                      QString::fromStdString(zet.van.naam()), QString::fromStdString(zet.naar.naam())));
    werkTekstBij();
    if (partij.isGedaan()) {
        QTimer::singleShot(500, this, &SchaakVenster::toonEinde);  // laat eerst de laatste zet zien
    } else if (isComputerAanZet()) {
        laatComputerSpelen();
    }
}

bool SchaakVenster::isComputerAanZet() const {
    return tegenstander != Tegenstander::Mens && partij.getStelling().getBeurt() == Kleur::Zwart;
}

void SchaakVenster::laatComputerSpelen() {
    // Wacht even, zodat je eerst je eigen zet ziet.
    QTimer::singleShot(400, this, [this, nummer = spelNummer] {
        if (nummer == spelNummer) {
            startDenken();
        }
    });
}

// Vereiste 50: 50. useful usage of threads
// De moeilijke computer bekijkt duizenden stellingen. Dat gebeurt in een andere thread, zodat je intussen het bord kunt draaien
// en het venster niet vastloopt. Het denkwerk krijgt een kopie van de partij: de twee threads delen dus geen gegevens, behalve
// het stopsein, en dat is een std::atomic. Het resultaat komt via een signaal terug in de GUI-thread.
void SchaakVenster::startDenken() {
    const Niveau niveau = tegenstander == Tegenstander::MoeilijkeComputer ? Niveau::Moeilijk : Niveau::Makkelijk;
    denkwerk = QtConcurrent::run([niveau, kopie = partij, sein = stopSein] {
        return SchaakComputer(niveau).kiesZet(kopie, *sein);
    });
    auto* wachter = new QFutureWatcher<Zet>(this);
    connect(wachter, &QFutureWatcher<Zet>::finished, this, [this, wachter, nummer = spelNummer] {
        wachter->deleteLater();
        if (nummer == spelNummer) {  // anders begon je intussen een nieuw spel
            speel(wachter->result());
        }
    });
    wachter->setFuture(denkwerk);
}

void SchaakVenster::stopDenken() {
    *stopSein = true;
    stopSein = std::make_shared<std::atomic<bool>>(false);  // een nieuw sein voor het volgende spel
}

QString SchaakVenster::naamVan(Kleur kleur) const {
    if (tegenstander == Tegenstander::Mens) {
        return kleur == Kleur::Wit ? tr("Wit") : tr("Zwart");
    }
    return kleur == Kleur::Wit ? tr("Jij") : tr("De computer");
}

Soort SchaakVenster::vraagPromotie() {
    QMessageBox vraag(QMessageBox::Question, tr("Promotie"), tr("Je pion is aan de overkant. Wat moet hij worden?"),
                      QMessageBox::Cancel, this);
    const std::array<std::pair<QString, Soort>, 4> keuzes{
        {{tr("Dame"), Soort::Dame}, {tr("Toren"), Soort::Toren}, {tr("Loper"), Soort::Loper}, {tr("Paard"), Soort::Paard}}};
    std::vector<std::pair<QAbstractButton*, Soort>> knoppen;
    for (const auto& [naam, soort] : keuzes) {
        knoppen.emplace_back(vraag.addButton(naam, QMessageBox::AcceptRole), soort);
    }
    vraag.exec();
    for (const auto& [knop, soort] : knoppen) {
        if (vraag.clickedButton() == knop) {
            return soort;
        }
    }
    return Soort::Geen;
}

void SchaakVenster::werkTekstBij() {
    const Kleur beurt = partij.getStelling().getBeurt();
    switch (partij.getStatus()) {
    case Status::Bezig:
        if (partij.getStelling().staatSchaak()) {
            beurtTekst->setText(tr("%1 staat schaak!").arg(naamVan(beurt)));
        } else if (tegenstander == Tegenstander::Mens) {
            beurtTekst->setText(tr("%1 is aan zet").arg(naamVan(beurt)));
        } else {
            beurtTekst->setText(isComputerAanZet() ? tr("De computer denkt na...") : tr("Jij bent aan zet"));
        }
        break;
    case Status::Schaakmat:
        beurtTekst->setText(tr("Schaakmat! %1 wint.").arg(naamVan(tegenpartij(beurt))));
        break;
    case Status::Pat:
        beurtTekst->setText(tr("Pat: %1 kan niets meer spelen. Gelijkspel.").arg(naamVan(beurt)));
        break;
    case Status::TeWeinigMateriaal:
        beurtTekst->setText(tr("Gelijkspel: niemand kan nog schaakmat zetten."));
        break;
    case Status::DrieKeerDezelfdeStelling:
        beurtTekst->setText(tr("Gelijkspel: drie keer dezelfde stelling."));
        break;
    case Status::VijftigZetten:
        beurtTekst->setText(tr("Gelijkspel: 50 zetten zonder slaan of pionzet."));
        break;
    }
}

void SchaakVenster::toonEinde() {
    if (!partij.isGedaan()) {
        return;  // je begon intussen al een nieuw spel
    }
    const auto knop =
        QMessageBox::question(this, tr("Spel gedaan"), beurtTekst->text() + "\n\n" + tr("Nog een spel?"));
    if (knop == QMessageBox::Yes) {
        nieuwSpel(tegenstander);
    }
}

void SchaakVenster::closeEvent(QCloseEvent* event) {
    emit gesloten();
    event->accept();
}

}  // namespace schaken
