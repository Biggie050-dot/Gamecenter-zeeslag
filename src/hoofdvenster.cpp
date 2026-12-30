#include "hoofdvenster.h"

#include <QAction>
#include <QClipboard>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>

#include "bordwidget.h"
#include "computerspeler.h"
#include "fouten.h"
#include "mensspeler.h"
#include "slimmecomputer.h"
#include "zee3d.h"

namespace zeeslag::gui {

using logica::Coordinaat;
using logica::SchotResultaat;

namespace {
/// Het bewaarde spel staat in de map voor programmagegevens van de gebruiker, op Windows bv. AppData\Local\Zeeslag.
std::filesystem::path opslagBestand() {
    const QString map = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return std::filesystem::path(map.toStdWString()) / "Zeeslag" / "spel.json";
}
}  // namespace

// Vereiste 41: 41. dynamic memory allocation (new)
// Alle widgets worden met new aangemaakt met een Qt-parent. Ze moeten blijven bestaan zolang het venster open is,
// dus ze kunnen geen lokale variabelen van de constructor zijn. Het aantal en de soort widgets liggen pas vast
// tijdens het uitvoeren (bv. een nieuw Spel bij elke menukeuze).
HoofdVenster::HoofdVenster(QWidget* parent)
    : QMainWindow(parent),
    spel(nullptr),
    eigenBord(new BordWidget(true)),
    vijandBord(new BordWidget(false)),
    zee3d(new Zee3D()),
    beelden(new QStackedWidget()),
    eigenTitel(new QLabel(tr("Jouw vloot"))),
    vijandTitel(new QLabel(tr("Vijandelijke wateren"))),
    draaiKnop(new QPushButton(tr("Draaien (R)"))),
    willekeurigKnop(new QPushButton(tr("Willekeurig plaatsen"))),
    wisKnop(new QPushButton(tr("Wissen"))),
    startKnop(new QPushButton(tr("Start spel"))),
    bewaarActie(new QAction(tr("Spel o&pslaan"), this)),
    laadActie(new QAction(tr("Spel &laden"), this)),
    tePlaatsen(),
    volgendSchip(0),
    richting(logica::Richting::Horizontaal),
    tegenstander(Tegenstander::MakkelijkeComputer),
    rng(std::random_device{}()),
    webServer(),
    spelOpslag(opslagBestand()) {
    setWindowTitle(tr("Zeeslag"));

    QFont titelLettertype = eigenTitel->font();
    titelLettertype.setPointSizeF(titelLettertype.pointSizeF() * 1.25);
    titelLettertype.setBold(true);
    eigenTitel->setFont(titelLettertype);
    vijandTitel->setFont(titelLettertype);

    auto* centraal = new QWidget(this);
    auto* hoofdLayout = new QVBoxLayout(centraal);
    auto* titelLayout = new QHBoxLayout();
    auto* gewoonBeeld = new QWidget();
    auto* bordenLayout = new QHBoxLayout(gewoonBeeld);
    auto* knoppenLayout = new QHBoxLayout();

    titelLayout->addWidget(eigenTitel, 1);
    titelLayout->addSpacing(24);
    titelLayout->addWidget(vijandTitel, 1);
    bordenLayout->setContentsMargins(0, 0, 0, 0);
    bordenLayout->addWidget(eigenBord, 1);
    bordenLayout->addSpacing(24);
    bordenLayout->addWidget(vijandBord, 1);
    beelden->addWidget(gewoonBeeld);
    beelden->addWidget(zee3d);
    if (zee3d->isBruikbaar()) {
        beelden->setCurrentWidget(zee3d);  // anders blijft het gewone beeld staan, zodat je ook zonder OpenGL kunt spelen
    }

    knoppenLayout->addWidget(draaiKnop);
    knoppenLayout->addWidget(willekeurigKnop);
    knoppenLayout->addWidget(wisKnop);
    knoppenLayout->addStretch();
    knoppenLayout->addWidget(startKnop);

    hoofdLayout->addLayout(titelLayout);
    hoofdLayout->addWidget(beelden, 1);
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
    connect(zee3d, &Zee3D::eigenVakGeklikt, this, &HoofdVenster::plaatsVolgendSchip);
    connect(zee3d, &Zee3D::eigenVakAangewezen, this, &HoofdVenster::toonVoorbeeld);
    connect(zee3d, &Zee3D::rechtsGeklikt, this, &HoofdVenster::draai);
    connect(draaiKnop, &QPushButton::clicked, this, &HoofdVenster::draai);
    connect(willekeurigKnop, &QPushButton::clicked, this, &HoofdVenster::plaatsWillekeurig);
    connect(wisKnop, &QPushButton::clicked, this, &HoofdVenster::wisVloot);
    connect(startKnop, &QPushButton::clicked, this, &HoofdVenster::startSpel);

    connect(&webServer, &netwerk::WebServer::gastVerbonden, this, &HoofdVenster::verwerkGast);
    connect(&webServer, &netwerk::WebServer::gastWeg, this, [this](const QString& naam) {
        statusBar()->showMessage(tr("%1 is weggevallen. Het spel gaat verder zodra hij de site opnieuw opent.").arg(naam));
    });
    connect(&webServer, &netwerk::WebServer::vlootGewijzigd, this, &HoofdVenster::werkPlaatsingBij);

    resize(960, 600);
    nieuwSpel(Tegenstander::MakkelijkeComputer);
}

void HoofdVenster::bouwMenu() {
    QMenu* spelMenu = menuBar()->addMenu(tr("&Spel"));
    // Vereiste 49: 49. useful usage of a lambda function
    // Makkelijk en moeilijk roepen hetzelfde slot op, alleen met een ander argument. Een korte lambda geeft dat
    // argument mee, zodat we geen twee bijna identieke slots nieuwSpelMakkelijk() en nieuwSpelMoeilijk() nodig hebben.
    QAction* makkelijk = spelMenu->addAction(tr("Nieuw spel: &makkelijk"));
    makkelijk->setShortcut(QKeySequence::New);
    connect(makkelijk, &QAction::triggered, this, [this] { nieuwSpel(Tegenstander::MakkelijkeComputer); });
    QAction* moeilijk = spelMenu->addAction(tr("Nieuw spel: m&oeilijk"));
    connect(moeilijk, &QAction::triggered, this, [this] { nieuwSpel(Tegenstander::SlimmeComputer); });
    QAction* vriend = spelMenu->addAction(tr("Nieuw spel: tegen een &vriend"));
    connect(vriend, &QAction::triggered, this, &HoofdVenster::nieuwSpelMetVriend);
    spelMenu->addSeparator();
    spelMenu->addAction(bewaarActie);
    bewaarActie->setShortcut(QKeySequence::Save);
    connect(bewaarActie, &QAction::triggered, this, &HoofdVenster::bewaarSpel);
    spelMenu->addAction(laadActie);
    laadActie->setShortcut(QKeySequence::Open);
    connect(laadActie, &QAction::triggered, this, &HoofdVenster::laadSpel);
    spelMenu->addSeparator();
    QAction* terug = spelMenu->addAction(tr("&Terug naar het Gamecenter"));
    connect(terug, &QAction::triggered, this, &QWidget::close);
}

void HoofdVenster::nieuwSpel(Tegenstander soort) {
    std::unique_ptr<spelers::Speler> speler2;
    if (soort == Tegenstander::Vriend) {
        const QString naam = webServer.getGastNaam();
        speler2 = std::make_unique<spelers::MensSpeler>(naam.isEmpty() ? "Je vriend" : naam.toStdString());
    } else {
        std::unique_ptr<spelers::ComputerSpeler> computer;
        if (soort == Tegenstander::SlimmeComputer) {
            computer = std::make_unique<spelers::SlimmeComputer>();
        } else {
            computer = std::make_unique<spelers::ComputerSpeler>();
        }
        computer->plaatsVloot();
        speler2 = std::move(computer);
    }
    zetSpelKlaar(std::make_unique<spelers::MensSpeler>("Jij"), std::move(speler2), soort);
}

void HoofdVenster::zetSpelKlaar(std::unique_ptr<spelers::Speler> jij, std::unique_ptr<spelers::Speler> ander,
                                Tegenstander soort) {
    // Vereiste 42: 42. dynamic memory removing (delete or kill children)
    // Het vorige spel wordt opgeruimd met deleteLater(): Qt verwijdert het pas als de huidige gebeurtenis afgehandeld
    // is, zodat er geen slot meer loopt op een object dat al weg is. Spel was een child van dit venster en ruimt
    // op zijn beurt zijn spelers en zijn QFutureWatcher op. De widgets zelf zijn children van het venster en
    // worden door Qt verwijderd wanneer het venster sluit ("kill children").
    if (spel != nullptr) {
        spel->disconnect(this);
        eigenBord->setBord(nullptr);
        vijandBord->setBord(nullptr);
        zee3d->setBorden(nullptr, nullptr);
        spel->deleteLater();
        spel = nullptr;
    }

    spel = new Spel(std::move(jij), std::move(ander), this);
    connect(vijandBord, &BordWidget::vakGeklikt, spel, &Spel::verwerkKlik);
    connect(zee3d, &Zee3D::vijandVakGeklikt, spel, &Spel::verwerkKlik);
    connect(spel, &Spel::schotGelost, this, &HoofdVenster::verwerkSchot);
    connect(spel, &Spel::beurtGewisseld, this, &HoofdVenster::verwerkBeurt);
    // Queued: toonWinnaar() wacht op je antwoord. Zo krijgt je vriend eerst nog het resultaat van zijn laatste schot.
    connect(spel, &Spel::spelGedaan, this, &HoofdVenster::toonWinnaar, Qt::QueuedConnection);
    connect(spel, &Spel::melding, this, [this](int speler, const QString& tekst) {
        if (speler == 0) {  // meldingen voor je tegenstander horen niet in jouw venster
            statusBar()->showMessage(tekst, 4000);
        }
    });

    eigenBord->setBord(&spel->getSpeler(0).getBord());
    vijandBord->setBord(&spel->getSpeler(1).getBord());
    zee3d->setBorden(&spel->getSpeler(0).getBord(), &spel->getSpeler(1).getBord());

    tegenstander = soort;
    webServer.setSpel(soort == Tegenstander::Vriend ? spel : nullptr);
    werkVijandTitelBij();
    tePlaatsen = logica::Schip::standaardVloot();
    volgendSchip = 0;
    richting = logica::Richting::Horizontaal;
    werkPlaatsingBij();
    werkMenuBij();
}

void HoofdVenster::werkVijandTitelBij() {
    QString uitleg;
    switch (tegenstander) {
    case Tegenstander::MakkelijkeComputer:
        uitleg = tr("makkelijk");
        break;
    case Tegenstander::SlimmeComputer:
        uitleg = tr("moeilijk");
        break;
    case Tegenstander::Vriend:
        uitleg = QString::fromStdString(spel->getSpeler(1).getNaam());
        break;
    }
    vijandTitel->setText(tr("Vijandelijke wateren (%1)").arg(uitleg));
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
    const bool tegenstanderKlaar = spel->getSpeler(1).getBord().vlootCompleet();
    draaiKnop->setEnabled(plaatsen && !klaar);
    willekeurigKnop->setEnabled(plaatsen);
    wisKnop->setEnabled(plaatsen && volgendSchip > 0);
    startKnop->setEnabled(plaatsen && klaar && tegenstanderKlaar);
    if (!plaatsen) {
        return;  // tijdens het spel bepaalt verwerkBeurt() welk bord gemarkeerd is
    }
    markeer(true, false);

    if (klaar && !tegenstanderKlaar) {
        statusBar()->showMessage(tr("Je vloot staat klaar. Wacht tot %1 ook klaar is.")
                                     .arg(QString::fromStdString(spel->getSpeler(1).getNaam())));
    } else if (klaar) {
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
        wisVoorbeeld();
        return;
    }
    logica::Schip schip = tePlaatsen[volgendSchip];
    try {
        schip.plaats(vak, richting);
        setVoorbeeld(schip.getVakken(), mijnBord().kanPlaatsen(schip));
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
        setVoorbeeld(zichtbaar, false);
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
        wisVoorbeeld();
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
    if (eigenBord->isVisible() && eigenBord->rect().contains(muis)) {
        QMouseEvent beweging(QEvent::MouseMove, QPointF(muis), eigenBord->mapToGlobal(QPointF(muis)), Qt::NoButton,
                             Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(eigenBord, &beweging);  // voorbeeld meteen in de nieuwe richting tonen
    }
    if (zee3d->isVisible()) {
        zee3d->meldMuis();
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
        statusBar()->showMessage(tr("Jij begint. Klik op een vak van het rechterbord."));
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
    werkMenuBij();
    markeer(false, beurt == 0);
    vijandBord->setCursor(beurt == 0 ? Qt::CrossCursor : Qt::WaitCursor);
    const QString naam = QString::fromStdString(spel->getSpeler(1).getNaam());
    eigenTitel->setText(beurt == 0 ? tr("Jouw vloot") : tr("Jouw vloot (%1 is aan de beurt)").arg(naam));
}

void HoofdVenster::toonWinnaar(int winnaar) {
    werkMenuBij();
    markeer(false, false);
    vijandBord->unsetCursor();
    eigenTitel->setText(tr("Jouw vloot"));
    const QString naam = QString::fromStdString(spel->getSpeler(winnaar).getNaam());
    const QString tekst = winnaar == 0 ? tr("Gewonnen! Je hebt de hele vijandelijke vloot laten zinken.")
                                       : tr("Verloren. %1 heeft je vloot laten zinken.").arg(naam);
    statusBar()->showMessage(tekst);
    const auto knop = QMessageBox::question(this, tr("Spel gedaan"), tekst + "\n\n" + tr("Nog een spel?"));
    if (knop == QMessageBox::Yes) {
        nieuwSpel(tegenstander);
    }
}

void HoofdVenster::werkMenuBij() {
    bewaarActie->setEnabled(spel->isGestart() && !spel->isGedaan() && tegenstander != Tegenstander::Vriend);
    laadActie->setEnabled(spelOpslag.bestaat());
}

void HoofdVenster::bewaarSpel() {
    try {
        spelOpslag.bewaar(*spel, tegenstander == Tegenstander::SlimmeComputer);
        statusBar()->showMessage(tr("Spel bewaard. Met Spel > Spel laden speel je later verder."), 4000);
    } catch (const opslag::OpslagFout& fout) {
        statusBar()->showMessage(QString::fromStdString(fout.what()));
    }
    werkMenuBij();
}

void HoofdVenster::laadSpel() {
    try {
        // Eerst laden, dan pas vervangen: is het bestand beschadigd, dan speel je gewoon verder met het huidige spel.
        opslag::BewaardSpel bewaard = spelOpslag.laad();
        zetSpelKlaar(std::move(bewaard.jij), std::move(bewaard.computer),
                     bewaard.moeilijk ? Tegenstander::SlimmeComputer : Tegenstander::MakkelijkeComputer);
        volgendSchip = tePlaatsen.size();  // je vloot staat al op het bord
        spel->start(bewaard.beurt);
        werkPlaatsingBij();
        statusBar()->showMessage(bewaard.beurt == 0 ? tr("Spel geladen. Jij bent aan de beurt.")
                                                    : tr("Spel geladen. De computer is aan de beurt."));
    } catch (const opslag::OpslagFout& fout) {
        statusBar()->showMessage(QString::fromStdString(fout.what()));
    }
    werkMenuBij();
}

void HoofdVenster::markeer(bool eigen, bool vijand) {
    eigenBord->setActief(eigen);
    vijandBord->setActief(vijand);
    zee3d->setActief(eigen, vijand);
}

void HoofdVenster::setVoorbeeld(const std::vector<Coordinaat>& vakken, bool geldig) {
    eigenBord->setVoorbeeld(vakken, geldig);
    zee3d->setVoorbeeld(vakken, geldig);
}

void HoofdVenster::wisVoorbeeld() {
    eigenBord->wisVoorbeeld();
    zee3d->wisVoorbeeld();
}

void HoofdVenster::nieuwSpelMetVriend() {
    if (!webServer.start()) {
        QMessageBox::warning(this, tr("Website"), tr("De website kon niet gestart worden."));
        return;
    }
    nieuwSpel(Tegenstander::Vriend);
    if (webServer.isGastAanwezig()) {
        return;  // je vriend doet al mee en kan meteen opnieuw plaatsen
    }
    toonLink();
}

void HoofdVenster::toonLink() {
    const QString link = webServer.getLink();
    QMessageBox venster(QMessageBox::Information, tr("Speel tegen een vriend"),
                        tr("Stuur deze link naar je vriend:\n\n%1\n\nHij moet op hetzelfde netwerk (wifi) zitten. "
                           "De code om mee te doen is %2.").arg(link, webServer.getCode()),
                        QMessageBox::Close, this);
    venster.setTextInteractionFlags(Qt::TextSelectableByMouse);
    const QPushButton* kopieer = venster.addButton(tr("Link kopiëren"), QMessageBox::AcceptRole);
    venster.exec();
    if (venster.clickedButton() == kopieer) {
        QGuiApplication::clipboard()->setText(link);
    }
}

void HoofdVenster::verwerkGast(const QString& naam) {
    if (tegenstander == Tegenstander::Vriend) {
        spel->getSpeler(1).setNaam(naam.toStdString());
        werkVijandTitelBij();
    }
    statusBar()->showMessage(tr("%1 doet mee via de website!").arg(naam), 4000);
    QTimer::singleShot(4000, this, &HoofdVenster::werkPlaatsingBij);  // toon daarna weer wat jij moet doen
}

void HoofdVenster::closeEvent(QCloseEvent* event) {
    emit gesloten();
    event->accept();
}

void HoofdVenster::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_R) {
        draai();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

}  // namespace zeeslag::gui
