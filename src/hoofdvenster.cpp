#include "hoofdvenster.h"

#include <QAction>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QUrl>
#include <QVBoxLayout>

#include "bordwidget.h"
#include "computerspeler.h"
#include "fouten.h"
#include "mensspeler.h"
#include "slimmecomputer.h"

namespace zeeslag::gui {

using logica::Coordinaat;
using logica::SchotResultaat;

// Vereiste 41: 41. dynamic memory allocation (new)
// Alle widgets worden met new aangemaakt met een Qt-parent. Ze moeten blijven bestaan zolang het venster open is,
// dus ze kunnen geen lokale variabelen van de constructor zijn. Het aantal en de soort widgets liggen pas vast
// tijdens het uitvoeren (bv. een nieuw Spel bij elke menukeuze).
HoofdVenster::HoofdVenster(QWidget* parent)
    : QMainWindow(parent),
    spel(nullptr),
    eigenBord(new BordWidget(true)),
    vijandBord(new BordWidget(false)),
    eigenTitel(new QLabel(tr("Jouw vloot"))),
    vijandTitel(new QLabel(tr("Vijandelijke wateren"))),
    draaiKnop(new QPushButton(tr("Draaien (R)"))),
    willekeurigKnop(new QPushButton(tr("Willekeurig plaatsen"))),
    wisKnop(new QPushButton(tr("Wissen"))),
    startKnop(new QPushButton(tr("Start spel"))),
    tePlaatsen(),
    volgendSchip(0),
    richting(logica::Richting::Horizontaal),
    moeilijkeModus(false),
    rng(std::random_device{}()),
    webServer() {
    setWindowTitle(tr("Zeeslag"));

    QFont titelLettertype = eigenTitel->font();
    titelLettertype.setPointSizeF(titelLettertype.pointSizeF() * 1.25);
    titelLettertype.setBold(true);
    eigenTitel->setFont(titelLettertype);
    vijandTitel->setFont(titelLettertype);

    auto* centraal = new QWidget(this);
    auto* hoofdLayout = new QVBoxLayout(centraal);
    auto* bordenLayout = new QHBoxLayout();
    auto* linksLayout = new QVBoxLayout();
    auto* rechtsLayout = new QVBoxLayout();
    auto* knoppenLayout = new QHBoxLayout();

    linksLayout->addWidget(eigenTitel);
    linksLayout->addWidget(eigenBord, 1);
    rechtsLayout->addWidget(vijandTitel);
    rechtsLayout->addWidget(vijandBord, 1);
    bordenLayout->addLayout(linksLayout);
    bordenLayout->addSpacing(24);
    bordenLayout->addLayout(rechtsLayout);

    knoppenLayout->addWidget(draaiKnop);
    knoppenLayout->addWidget(willekeurigKnop);
    knoppenLayout->addWidget(wisKnop);
    knoppenLayout->addStretch();
    knoppenLayout->addWidget(startKnop);

    hoofdLayout->addLayout(bordenLayout, 1);
    hoofdLayout->addLayout(knoppenLayout);
    setCentralWidget(centraal);
    bouwMenu();

    // Vereiste 52: 52. useful usage of signals/slots
    // De borden weten niets van het spel: ze zenden alleen "er is op dit vak geklikt" uit. Hier koppelen we die
    // signalen aan de juiste slots: op je eigen bord plaats je schepen, op het vijandelijke bord schiet je (zie ook
    // de koppeling met Spel in nieuwSpel()). Zo blijven BordWidget en Spel los van elkaar en herbruikbaar.
    //
    // Vereiste 28: 28. useful usage of "this" (if the code does not work without it)
    // connect() moet weten welk object het slot ontvangt: this, dit venster. Zonder this kan Qt de lidfunctie
    // plaatsVolgendSchip niet oproepen en verbreekt het de verbinding niet automatisch als het venster verdwijnt.
    connect(eigenBord, &BordWidget::vakGeklikt, this, &HoofdVenster::plaatsVolgendSchip);
    connect(eigenBord, &BordWidget::vakAangewezen, this, &HoofdVenster::toonVoorbeeld);
    connect(eigenBord, &BordWidget::rechtsGeklikt, this, &HoofdVenster::draai);
    connect(draaiKnop, &QPushButton::clicked, this, &HoofdVenster::draai);
    connect(willekeurigKnop, &QPushButton::clicked, this, &HoofdVenster::plaatsWillekeurig);
    connect(wisKnop, &QPushButton::clicked, this, &HoofdVenster::wisVloot);
    connect(startKnop, &QPushButton::clicked, this, &HoofdVenster::startSpel);

    connect(&webServer, &netwerk::WebServer::gastVerbonden, this,
            [this](const QString& naam) { statusBar()->showMessage(tr("%1 doet mee via de website!").arg(naam)); });

    resize(960, 600);
    nieuwSpel(false);
}

void HoofdVenster::bouwMenu() {
    QMenu* spelMenu = menuBar()->addMenu(tr("&Spel"));
    // Vereiste 49: 49. useful usage of a lambda function
    // Beide menu-items roepen hetzelfde slot op, alleen met een ander argument. Een korte lambda geeft dat argument
    // mee, zodat we geen twee bijna identieke slots nieuwSpelMakkelijk() en nieuwSpelMoeilijk() nodig hebben.
    QAction* makkelijk = spelMenu->addAction(tr("Nieuw spel: &makkelijk"));
    makkelijk->setShortcut(QKeySequence::New);
    connect(makkelijk, &QAction::triggered, this, [this] { nieuwSpel(false); });
    QAction* moeilijk = spelMenu->addAction(tr("Nieuw spel: m&oeilijk"));
    connect(moeilijk, &QAction::triggered, this, [this] { nieuwSpel(true); });
    QAction* website = spelMenu->addAction(tr("&Website openen"));
    connect(website, &QAction::triggered, this, &HoofdVenster::openWebsite);
    spelMenu->addSeparator();
    QAction* afsluiten = spelMenu->addAction(tr("&Afsluiten"));
    afsluiten->setShortcut(QKeySequence::Quit);
    connect(afsluiten, &QAction::triggered, this, &QWidget::close);
}

void HoofdVenster::nieuwSpel(bool moeilijk) {
    // Vereiste 42: 42. dynamic memory removing (delete or kill children)
    // Het vorige spel wordt opgeruimd met deleteLater(): Qt verwijdert het pas als de huidige gebeurtenis afgehandeld
    // is, zodat er geen slot meer loopt op een object dat al weg is. Spel was een child van dit venster en ruimt
    // op zijn beurt zijn spelers en zijn QFutureWatcher op. De widgets zelf zijn children van het venster en
    // worden door Qt verwijderd wanneer het venster sluit ("kill children").
    if (spel != nullptr) {
        spel->disconnect(this);
        eigenBord->setBord(nullptr);
        vijandBord->setBord(nullptr);
        spel->deleteLater();
        spel = nullptr;
    }

    std::unique_ptr<spelers::ComputerSpeler> computer;
    if (moeilijk) {
        computer = std::make_unique<spelers::SlimmeComputer>();
    } else {
        computer = std::make_unique<spelers::ComputerSpeler>();
    }
    computer->plaatsVloot();

    spel = new Spel(std::make_unique<spelers::MensSpeler>("Jij"), std::move(computer), this);
    connect(vijandBord, &BordWidget::vakGeklikt, spel, &Spel::verwerkKlik);
    connect(spel, &Spel::schotGelost, this, &HoofdVenster::verwerkSchot);
    connect(spel, &Spel::beurtGewisseld, this, &HoofdVenster::verwerkBeurt);
    connect(spel, &Spel::spelGedaan, this, &HoofdVenster::toonWinnaar);
    connect(spel, &Spel::melding, this, [this](int speler, const QString& tekst) {
        if (speler == 0) {  // meldingen voor je tegenstander horen niet in jouw venster
            statusBar()->showMessage(tekst, 4000);
        }
    });

    eigenBord->setBord(&spel->getSpeler(0).getBord());
    vijandBord->setBord(&spel->getSpeler(1).getBord());
    vijandTitel->setText(moeilijk ? tr("Vijandelijke wateren (moeilijk)") : tr("Vijandelijke wateren (makkelijk)"));

    moeilijkeModus = moeilijk;
    tePlaatsen = logica::Schip::standaardVloot();
    volgendSchip = 0;
    richting = logica::Richting::Horizontaal;
    werkPlaatsingBij();
}

logica::Bord& HoofdVenster::mijnBord() {
    return spel->getSpeler(0).getBord();
}

bool HoofdVenster::isAanHetPlaatsen() const {
    return spel != nullptr && !spel->isGestart();
}

void HoofdVenster::werkPlaatsingBij() {
    const bool plaatsen = isAanHetPlaatsen();
    const bool klaar = volgendSchip >= tePlaatsen.size();
    draaiKnop->setEnabled(plaatsen && !klaar);
    willekeurigKnop->setEnabled(plaatsen);
    wisKnop->setEnabled(plaatsen && volgendSchip > 0);
    startKnop->setEnabled(plaatsen && klaar);
    eigenBord->setActief(plaatsen);
    vijandBord->setActief(false);

    if (!plaatsen) {
        return;
    }
    if (klaar) {
        statusBar()->showMessage(tr("Je vloot staat klaar. Klik op 'Start spel'."));
    } else {
        // Vereiste 38: 38. at least 4 useful const references for variables
        // We lezen alleen naam en lengte van het volgende schip voor de statusbalk; een const referentie naar het
        // element in de vector vermijdt een kopie van het Schip (met zijn string en vakkenlijst).
        const logica::Schip& schip = tePlaatsen[volgendSchip];
        statusBar()->showMessage(tr("Plaats je %1 (%2 vakken). Rechtsklik of R om te draaien.")
                                     .arg(QString::fromStdString(schip.getNaam()))
                                     .arg(schip.getLengte()));
    }
}

void HoofdVenster::toonVoorbeeld(const Coordinaat& vak) {
    if (!isAanHetPlaatsen() || volgendSchip >= tePlaatsen.size()) {
        eigenBord->wisVoorbeeld();
        return;
    }
    logica::Schip schip = tePlaatsen[volgendSchip];
    try {
        schip.plaats(vak, richting);
        eigenBord->setVoorbeeld(schip.getVakken(), mijnBord().kanPlaatsen(schip));
    } catch (const logica::OngeldigePlaatsing&) {
        // Het schip valt van het bord: toon het deel dat nog op het bord ligt, in het rood.
        std::vector<Coordinaat> zichtbaar;
        for (int i = 0; i < schip.getLengte(); ++i) {
            const int rij = vak.getRij() + (richting == logica::Richting::Verticaal ? i : 0);
            const int kolom = vak.getKolom() + (richting == logica::Richting::Horizontaal ? i : 0);
            if (Coordinaat::ligtOpBord(rij, kolom)) {
                zichtbaar.emplace_back(rij, kolom);
            }
        }
        eigenBord->setVoorbeeld(zichtbaar, false);
    }
}

void HoofdVenster::plaatsVolgendSchip(const Coordinaat& vak) {
    if (!isAanHetPlaatsen() || volgendSchip >= tePlaatsen.size()) {
        return;
    }
    // Vereiste 48: 48. useful exception handling
    // Schip::plaats() en Bord::plaatsSchip() gooien een OngeldigePlaatsing als het schip van het bord valt of te
    // dicht bij een ander schip ligt. We tonen de reden in de statusbalk en laten de speler opnieuw proberen.
    // De regels staan zo maar op één plek (in de logica), en de GUI hoeft ze niet te herhalen.
    try {
        logica::Schip schip = tePlaatsen[volgendSchip];
        schip.plaats(vak, richting);
        mijnBord().plaatsSchip(schip);
        ++volgendSchip;
        eigenBord->wisVoorbeeld();
        eigenBord->update();
        werkPlaatsingBij();
    } catch (const logica::OngeldigePlaatsing& fout) {
        statusBar()->showMessage(QString::fromStdString(fout.what()), 3000);
    }
}

void HoofdVenster::draai() {
    if (!isAanHetPlaatsen()) {
        return;
    }
    richting = richting == logica::Richting::Horizontaal ? logica::Richting::Verticaal : logica::Richting::Horizontaal;
    const QPoint muis = eigenBord->mapFromGlobal(QCursor::pos());
    if (eigenBord->rect().contains(muis)) {
        QMouseEvent beweging(QEvent::MouseMove, QPointF(muis), eigenBord->mapToGlobal(QPointF(muis)), Qt::NoButton,
                             Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(eigenBord, &beweging);  // voorbeeld meteen in de nieuwe richting tonen
    }
}

void HoofdVenster::plaatsWillekeurig() {
    if (!isAanHetPlaatsen()) {
        return;
    }
    mijnBord().plaatsWillekeurig(rng);
    volgendSchip = tePlaatsen.size();
    eigenBord->update();
    werkPlaatsingBij();
}

void HoofdVenster::wisVloot() {
    if (!isAanHetPlaatsen()) {
        return;
    }
    mijnBord().wis();
    volgendSchip = 0;
    eigenBord->update();
    werkPlaatsingBij();
}

void HoofdVenster::startSpel() {
    try {
        spel->start();
    } catch (const std::logic_error& fout) {
        statusBar()->showMessage(QString::fromStdString(fout.what()), 3000);
    }
    werkPlaatsingBij();
}

void HoofdVenster::verwerkSchot(int doelSpeler, Coordinaat vak, SchotResultaat resultaat) {
    const logica::Bord& doelBord = spel->getSpeler(doelSpeler).getBord();
    const QString schutter = QString::fromStdString(spel->getSpeler(1 - doelSpeler).getNaam());
    QString uitkomst;
    switch (resultaat) {
    case SchotResultaat::Mis:
        uitkomst = tr("mis");
        break;
    case SchotResultaat::Raak:
        uitkomst = tr("raak!");
        break;
    case SchotResultaat::Gezonken: {
        const logica::Schip* schip = doelBord.schipOp(vak);
        uitkomst = tr("%1 gezonken!").arg(schip != nullptr ? QString::fromStdString(schip->getNaam()) : tr("schip"));
        break;
    }
    }
    statusBar()->showMessage(tr("%1 schiet op %2: %3").arg(schutter, QString::fromStdString(vak.naam()), uitkomst));
    eigenBord->update();
    vijandBord->update();
}

void HoofdVenster::verwerkBeurt(int beurt) {
    eigenBord->setActief(false);
    vijandBord->setActief(beurt == 0);
    vijandBord->setCursor(beurt == 0 ? Qt::CrossCursor : Qt::WaitCursor);
    eigenTitel->setText(beurt == 0 ? tr("Jouw vloot") : tr("Jouw vloot (de computer denkt na...)"));
}

void HoofdVenster::toonWinnaar(int winnaar) {
    vijandBord->setActief(false);
    vijandBord->unsetCursor();
    eigenTitel->setText(tr("Jouw vloot"));
    const QString naam = QString::fromStdString(spel->getSpeler(winnaar).getNaam());
    const QString tekst = winnaar == 0 ? tr("Gewonnen! Je hebt de hele vijandelijke vloot laten zinken.")
                                       : tr("Verloren. %1 heeft je vloot laten zinken.").arg(naam);
    statusBar()->showMessage(tekst);
    const auto knop = QMessageBox::question(this, tr("Spel gedaan"), tekst + "\n\n" + tr("Nog een spel?"));
    if (knop == QMessageBox::Yes) {
        nieuwSpel(moeilijkeModus);
    }
}

void HoofdVenster::openWebsite() {
    if (!webServer.start()) {
        QMessageBox::warning(this, tr("Website"), tr("De website kon niet gestart worden."));
        return;
    }
    const QString adres = QString("http://localhost:%1/").arg(webServer.getPoort());
    QMessageBox::information(this, tr("Website"),
                             tr("De website draait op %1\n\nCode om mee te doen: %2").arg(adres, webServer.getCode()));
    QDesktopServices::openUrl(QUrl(adres));
}

void HoofdVenster::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_R) {
        draai();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

}  // namespace zeeslag::gui
