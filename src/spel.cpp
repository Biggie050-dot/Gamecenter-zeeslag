#include "spel.h"

#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <stdexcept>

#include "fouten.h"

namespace zeeslag {

// Vereiste 41: 41. dynamic memory allocation (new)
// De QFutureWatcher wordt met new aangemaakt met het spel als Qt-parent. Hij moet even lang leven als het spel,
// omdat hij bij elke computerbeurt het resultaat van de achtergrondthread terug naar de GUI-thread brengt.
Spel::Spel(std::unique_ptr<spelers::Speler> speler1, std::unique_ptr<spelers::Speler> speler2, QObject* parent)
    : QObject(parent),
    spelers{std::move(speler1), std::move(speler2)},
    computerDenkt(new QFutureWatcher<logica::Coordinaat>(this)),
    beurt(0),
    gestart(false),
    gedaan(false) {
    connect(computerDenkt, &QFutureWatcher<logica::Coordinaat>::finished, this,
            [this] { voerSchotUit(computerDenkt->result()); });
}

Spel::~Spel() {
    computerDenkt->waitForFinished();
}

void Spel::start() {
    if (!spelers[0]->getBord().vlootCompleet() || !spelers[1]->getBord().vlootCompleet()) {
        throw std::logic_error("Beide vloten moeten compleet zijn voor het spel kan starten");
    }
    gestart = true;
    beurt = 0;
    speelBeurt();
}

bool Spel::isBeurtVanMens() const {
    return gestart && !gedaan && getSpeler(beurt).wachtOpInvoer();
}

// Vereiste 5: 5. useful and correct polymorphism (explain why)
// Spel kent zijn spelers alleen als Speler&. Dezelfde beurtlus werkt daardoor voor een mens (wachtOpInvoer() is
// true: we wachten op een klik) en voor elke computer (kiesSchot() berekent het schot). Een nieuwe soort speler,
// bv. later NetwerkSpeler, vraagt geen enkele aanpassing aan deze functie.
void Spel::speelBeurt() {
    if (gedaan) {
        return;
    }
    emit beurtGewisseld(beurt);
    if (huidige().wachtOpInvoer()) {
        return;  // verwerkKlik() gaat verder zodra de mens klikt
    }

    // Vereiste 28: 28. useful usage of "this" (if the code does not work without it)
    // QTimer::singleShot krijgt this als context-object: als het spel intussen verwijderd wordt (nieuw spel),
    // annuleert Qt de timer en loopt de lambda niet meer. De lambda vangt this om bij huidige() en computerDenkt te
    // kunnen; zonder this kan dit niet compileren.
    //
    // Vereiste 49: 49. useful usage of a lambda function
    // De lambda beschrijft ter plaatse wat er na de korte pauze moet gebeuren. Een aparte slot-functie zou alleen
    // hier gebruikt worden en de logica van de beurt over twee plaatsen verspreiden.
    QTimer::singleShot(450, this, [this] {
        if (gedaan) {
            return;
        }
        spelers::Speler* schutter = &huidige();
        const logica::Bord* doelBord = &tegenstander().getBord();

        // Vereiste 50: 50. useful usage of threads
        // De SlimmeComputer overloopt alle mogelijke posities van alle resterende schepen. Dat gebeurt met
        // QtConcurrent::run in een thread uit de threadpool, zodat de GUI-thread intussen blijft tekenen en
        // reageren. De QFutureWatcher meldt het resultaat terug in de GUI-thread (finished-signaal), waar het schot
        // veilig uitgevoerd wordt. Tijdens de berekening wijzigt niemand de borden: klikken worden genegeerd
        // omdat het geen beurt van de mens is.
        computerDenkt->setFuture(QtConcurrent::run([schutter, doelBord] { return schutter->kiesSchot(*doelBord); }));
    });
}

void Spel::verwerkKlik(const logica::Coordinaat& vak) {
    if (!isBeurtVanMens()) {
        return;
    }
    huidige().ontvangInvoer(vak);
    voerSchotUit(huidige().kiesSchot(tegenstander().getBord()));
}

void Spel::voerSchotUit(const logica::Coordinaat& vak) {
    logica::SchotResultaat resultaat = logica::SchotResultaat::Mis;

    // Vereiste 48: 48. useful exception handling
    // Klikt de speler op een vak dat al beschoten is, dan gooit Bord::schiet() een OngeldigSchot. We vangen die hier
    // op, tonen de uitleg in de statusbalk en laten dezelfde speler opnieuw kiezen. Het bord bewaakt zo zelf de regel,
    // en het spel crasht niet en verliest de beurt niet.
    try {
        resultaat = tegenstander().getBord().schiet(vak);
    } catch (const logica::OngeldigSchot& fout) {
        emit melding(QString::fromStdString(fout.what()) + ". Kies een ander vak.");
        return;
    }

    // Vereiste 27: 27. useful proven (dynamic) polymorphism
    // huidige() is een Speler&, maar welke verwerkResultaat() hier loopt, wordt pas tijdens het uitvoeren beslist:
    // voor een MensSpeler of ComputerSpeler doet ze niets, voor een SlimmeComputer onthoudt ze de treffer en
    // schakelt ze over op jagen. Je ziet het verschil in het spel: na een treffer schiet de slimme computer ernaast.
    huidige().verwerkResultaat(vak, resultaat);
    emit schotGelost(1 - beurt, vak, resultaat);

    if (tegenstander().getBord().alleSchepenGezonken()) {
        gedaan = true;
        emit spelGedaan(QString::fromStdString(huidige().getNaam()));
        return;
    }
    beurt = 1 - beurt;
    speelBeurt();
}

}  // namespace zeeslag
