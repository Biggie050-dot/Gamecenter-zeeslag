#pragma once

#include "gastserver.h"
#include "schaakpartij.h"

namespace schaken {

// Vereiste 4: 4. useful and correct inheritance (explain why)
// SchaakServer is een GastServer: HTTP, de code en het bijhouden van de gast bestonden al voor Zeeslag en worden geërfd. Hier
// staat alleen wat bij schaken hoort: hoe de stelling naar de site gaat en welke zet je vriend mag doen.
//
/// De website van het schaakspel. Je vriend speelt met zwart en stuurt zijn zetten met:
///   POST /api/zet   {"van": "e7", "naar": "e5", "promotie": ""}   promotie: dame, toren, loper of paard
class SchaakServer : public gamecenter::GastServer {
    Q_OBJECT

public:
    explicit SchaakServer(QObject* parent = nullptr);

    /// De partij waaraan de gast meedoet. nullptr = er is nu geen partij voor hem.
    void setPartij(const SchaakPartij* nieuwePartij) { partij = nieuwePartij; }

signals:
    /// De gast koos een zet. Hij is al nagekeken en mag dus zeker gespeeld worden.
    void zetGekozen(schaken::Zet zet);

protected:
    QString getPagina() const override { return ":/web/schaken.html"; }
    QJsonObject getToestand() const override;
    void verwerkActie(const QString& actie, const QJsonObject& gegevens) override;

private:
    bool isGastAanZet() const;

    const SchaakPartij* partij;
};

}  // namespace schaken
