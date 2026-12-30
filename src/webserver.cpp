#include "webserver.h"

#include <QJsonArray>
#include <random>

#include "fouten.h"

namespace zeeslag::netwerk {

using gamecenter::Geweigerd;

WebServer::WebServer(QObject* parent) : GastServer(parent), spel(), laatsteSchot() {}

void WebServer::setSpel(Spel* nieuwSpel) {
    if (spel != nullptr) {
        disconnect(spel, nullptr, this, nullptr);
    }
    spel = nieuwSpel;
    laatsteSchot = {};
    if (spel != nullptr) {
        connect(spel, &Spel::schotGelost, this, &WebServer::bewaarSchot);
    }
}

QJsonObject WebServer::getToestand() const {
    QJsonObject toestand;
    if (spel == nullptr) {
        toestand["fase"] = "wachten";
        return toestand;
    }

    const logica::Bord& eigenBord = spel->getSpeler(1).getBord();
    if (spel->isGestart()) {
        // Alleen wat de gast mag weten: van jouw bord ziet hij zijn eigen schoten, niet waar je schepen liggen.
        toestand["fase"] = spel->isGedaan() ? "gedaan" : "spelen";
        toestand["jouwBeurt"] = !spel->isGedaan() && spel->getBeurt() == 1;
        toestand["gewonnen"] = spel->isGedaan() && spel->getBeurt() == 1;  // wie wint, was als laatste aan de beurt
        toestand["vijandBord"] = bordAlsTekst(spel->getSpeler(0).getBord(), false);
        toestand["laatsteSchot"] = laatsteSchot;
    } else {
        toestand["fase"] = eigenBord.vlootCompleet() ? "klaar" : "plaatsen";
    }
    toestand["eigenBord"] = bordAlsTekst(eigenBord, true);
    QJsonArray vloot;
    for (const logica::Schip& schip : logica::Schip::standaardVloot()) {
        vloot.append(QJsonObject{{"naam", QString::fromStdString(schip.getNaam())}, {"lengte", schip.getLengte()}});
    }
    toestand["vloot"] = vloot;
    return toestand;
}

void WebServer::verwerkActie(const QString& actie, const QJsonObject& gegevens) {
    if (actie == "vloot" || actie == "willekeurig" || actie == "wis") {
        verwerkVloot(actie, gegevens);
    } else if (actie == "schot") {
        verwerkSchot(gegevens);
    } else {
        throw Geweigerd(Geweigerd::Soort::Onbekend, tr("Deze actie bestaat niet"));
    }
}

void WebServer::verwerkVloot(const QString& actie, const QJsonObject& gegevens) {
    if (spel == nullptr || spel->isGestart()) {
        throw Geweigerd(Geweigerd::Soort::NuNiet, tr("Je kunt nu geen schepen plaatsen"));
    }
    // Werk op een nieuw bord en neem het pas over als alles klopt: een ongeldige vloot verandert dan niets.
    logica::Bord nieuwBord;
    if (actie == "willekeurig") {
        std::mt19937 rng(std::random_device{}());
        nieuwBord.plaatsWillekeurig(rng);
    } else if (actie == "vloot") {
        try {
            nieuwBord = leesVloot(gegevens);
        } catch (const std::exception& fout) {  // van Bord, Schip of Coordinaat
            throw Geweigerd(Geweigerd::Soort::Fout, QString::fromStdString(fout.what()));
        }
    }
    spel->getSpeler(1).getBord() = nieuwBord;
    emit vlootGewijzigd();
}

void WebServer::verwerkSchot(const QJsonObject& gegevens) {
    if (spel == nullptr || !spel->isBeurtVanMens() || spel->getBeurt() != 1) {
        throw Geweigerd(Geweigerd::Soort::NuNiet, tr("Je bent nu niet aan de beurt"));
    }
    logica::Coordinaat vak;
    try {
        vak = logica::Coordinaat::vanTekst(gegevens["vak"].toString().toStdString());
    } catch (const std::invalid_argument& fout) {
        throw Geweigerd(Geweigerd::Soort::Fout, QString::fromStdString(fout.what()));
    }
    if (!spel->schietAls(1, vak)) {
        throw Geweigerd(Geweigerd::Soort::NuNiet, tr("Op dit vak heb je al geschoten"));
    }
}

void WebServer::bewaarSchot(int doelSpeler, const logica::Coordinaat& vak, logica::SchotResultaat resultaat) {
    laatsteSchot = {{"vanJou", doelSpeler == 0}, {"vak", QString::fromStdString(vak.naam())}};
    switch (resultaat) {
    case logica::SchotResultaat::Mis:
        laatsteSchot["resultaat"] = "mis";
        break;
    case logica::SchotResultaat::Raak:
        laatsteSchot["resultaat"] = "raak";
        break;
    case logica::SchotResultaat::Gezonken:
        laatsteSchot["resultaat"] = "gezonken";
        laatsteSchot["schip"] = QString::fromStdString(spel->getSpeler(doelSpeler).getBord().schipOp(vak)->getNaam());
        break;
    }
}

logica::Bord WebServer::leesVloot(const QJsonObject& gegevens) {
    const QJsonArray plaatsen = gegevens["schepen"].toArray();
    std::vector<logica::Schip> vloot = logica::Schip::standaardVloot();
    if (plaatsen.size() != static_cast<qsizetype>(vloot.size())) {
        throw logica::OngeldigePlaatsing("De vloot is niet compleet");
    }
    logica::Bord bord;
    qsizetype nummer = 0;
    for (logica::Schip& schip : vloot) {
        const QJsonObject plaats = plaatsen[nummer++].toObject();
        const logica::Coordinaat begin(plaats["rij"].toInt(-1), plaats["kolom"].toInt(-1));
        schip.plaats(begin, plaats["verticaal"].toBool() ? logica::Richting::Verticaal : logica::Richting::Horizontaal);
        bord.plaatsSchip(schip);
    }
    return bord;
}

QString WebServer::bordAlsTekst(const logica::Bord& bord, bool toonSchepen) {
    // Eén letter per vak, rij na rij: . = water, S = schip, m = mis, r = raak, g = gezonken.
    QString tekst;
    for (int rij = 0; rij < logica::Coordinaat::GROOTTE; ++rij) {
        for (int kolom = 0; kolom < logica::Coordinaat::GROOTTE; ++kolom) {
            const logica::Coordinaat c(rij, kolom);
            switch (bord.getVak(c)) {
            case logica::Vak::Water:
                tekst += '.';
                break;
            case logica::Vak::Schip:
                tekst += toonSchepen ? 'S' : '.';
                break;
            case logica::Vak::Mis:
                tekst += 'm';
                break;
            case logica::Vak::Raak:
                tekst += bord.schipOp(c)->isGezonken() ? 'g' : 'r';
                break;
            }
        }
    }
    return tekst;
}

}  // namespace zeeslag::netwerk
