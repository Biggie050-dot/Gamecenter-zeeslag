#include "schaakserver.h"

#include <QJsonArray>
#include <QMap>
#include <algorithm>

namespace schaken {

using gamecenter::Geweigerd;

namespace {

constexpr Kleur KLEUR_GAST = Kleur::Zwart;

Soort leesPromotie(const QString& naam) {
    const QMap<QString, Soort> soorten{{"", Soort::Geen},
                                       {"dame", Soort::Dame},
                                       {"toren", Soort::Toren},
                                       {"loper", Soort::Loper},
                                       {"paard", Soort::Paard}};
    if (!soorten.contains(naam)) {
        throw Geweigerd(Geweigerd::Soort::Fout, QObject::tr("Je pion kan geen %1 worden").arg(naam));
    }
    return soorten[naam];
}

/// Eén letter per veld, van a8 tot h1. Hoofdletters zijn wit, een punt is een leeg veld.
QString stukkenAlsTekst(const Stelling& stelling) {
    static const QString LETTERS = ".pnbrqk";  // op volgorde van Soort
    QString tekst;
    for (int rij = 7; rij >= 0; --rij) {
        for (int kolom = 0; kolom < 8; ++kolom) {
            const Stuk stuk = stelling.getStuk({kolom, rij});
            const QChar letter = LETTERS[static_cast<int>(stuk.soort)];
            tekst += stuk.kleur == Kleur::Wit ? letter.toUpper() : letter;
        }
    }
    return tekst;
}

QJsonObject alsJson(const Zet& zet) {
    return {{"van", QString::fromStdString(zet.van.naam())},
            {"naar", QString::fromStdString(zet.naar.naam())},
            {"promotie", zet.promotie != Soort::Geen}};
}

QString uitslag(const SchaakPartij& partij) {
    if (partij.getStatus() != Status::Schaakmat) {
        return "gelijk";
    }
    return partij.getStelling().getBeurt() == KLEUR_GAST ? "verloren" : "gewonnen";  // wie mat staat, is aan zet
}

}  // namespace

SchaakServer::SchaakServer(QObject* parent) : GastServer(parent), partij(nullptr) {}

bool SchaakServer::isGastAanZet() const {
    return partij != nullptr && !partij->isGedaan() && partij->getStelling().getBeurt() == KLEUR_GAST;
}

QJsonObject SchaakServer::getToestand() const {
    if (partij == nullptr) {
        return {{"fase", "wachten"}};
    }
    const Stelling& stelling = partij->getStelling();
    QJsonObject toestand{{"fase", partij->isGedaan() ? "gedaan" : "spelen"},
                         {"jouwBeurt", isGastAanZet()},
                         {"stukken", stukkenAlsTekst(stelling)},
                         {"witAanZet", stelling.getBeurt() == Kleur::Wit},
                         {"schaak", stelling.staatSchaak()}};
    if (partij->isGedaan()) {
        toestand["uitslag"] = uitslag(*partij);
    }
    if (!partij->getZetten().empty()) {
        toestand["laatsteZet"] = alsJson(partij->getZetten().back());
    }
    QJsonArray zetten;
    if (isGastAanZet()) {
        for (const Zet& zet : stelling.geldigeZetten()) {
            // Een promotie staat vier keer in de lijst, één keer per stuk. De site vraagt zelf welk stuk het wordt.
            if (zet.promotie == Soort::Geen || zet.promotie == Soort::Dame) {
                zetten.append(alsJson(zet));
            }
        }
    }
    toestand["zetten"] = zetten;
    return toestand;
}

void SchaakServer::verwerkActie(const QString& actie, const QJsonObject& gegevens) {
    if (actie != "zet") {
        throw Geweigerd(Geweigerd::Soort::Onbekend, tr("Deze actie bestaat niet"));
    }
    if (!isGastAanZet()) {
        throw Geweigerd(Geweigerd::Soort::NuNiet, tr("Je bent nu niet aan zet"));
    }
    Zet zet;
    try {
        zet.van = Veld::vanTekst(gegevens["van"].toString().toStdString());
        zet.naar = Veld::vanTekst(gegevens["naar"].toString().toStdString());
    } catch (const std::invalid_argument& fout) {
        throw Geweigerd(Geweigerd::Soort::Fout, QString::fromStdString(fout.what()));
    }
    zet.promotie = leesPromotie(gegevens["promotie"].toString());
    const std::vector<Zet> zetten = partij->getStelling().geldigeZettenVan(zet.van);
    if (std::find(zetten.begin(), zetten.end(), zet) == zetten.end()) {
        throw Geweigerd(Geweigerd::Soort::Fout, tr("Deze zet mag niet"));
    }
    emit zetGekozen(zet);
}

}  // namespace schaken
