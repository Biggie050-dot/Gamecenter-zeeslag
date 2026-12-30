#pragma once

#include <QJsonObject>
#include <QPointer>
#include <QString>

#include "bord.h"
#include "gastserver.h"
#include "spel.h"

namespace zeeslag::netwerk {

/// De website van Zeeslag. Je vriend kan hiermee:
///   POST /api/vloot         {"schepen": [{"rij": 0, "kolom": 0, "verticaal": false}, ...]}
///   POST /api/willekeurig   zet de vloot op willekeurige plaatsen
///   POST /api/wis           haalt de vloot weer weg
///   POST /api/schot         {"vak": "B7"}
/// Waar jouw schepen liggen, sturen we nooit mee.
class WebServer : public gamecenter::GastServer {
    Q_OBJECT

public:
    explicit WebServer(QObject* parent = nullptr);

    /// Het spel waaraan de gast meedoet, als speler 1. nullptr = er is nu geen spel voor hem.
    void setSpel(Spel* nieuwSpel);

signals:
    void vlootGewijzigd();

protected:
    QString getPagina() const override { return ":/web/index.html"; }
    QJsonObject getToestand() const override;
    void verwerkActie(const QString& actie, const QJsonObject& gegevens) override;

private:
    void verwerkVloot(const QString& actie, const QJsonObject& gegevens);
    void verwerkSchot(const QJsonObject& gegevens);
    void bewaarSchot(int doelSpeler, const logica::Coordinaat& vak, logica::SchotResultaat resultaat);

    static logica::Bord leesVloot(const QJsonObject& gegevens);
    static QString bordAlsTekst(const logica::Bord& bord, bool toonSchepen);

    QPointer<Spel> spel;       // wordt vanzelf nullptr als het spel verwijderd wordt
    QJsonObject laatsteSchot;  // voor de melding op de site
};

}  // namespace zeeslag::netwerk
