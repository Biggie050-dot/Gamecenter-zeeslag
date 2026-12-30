#pragma once

#include <QWidget>

class QPushButton;

namespace gamecenter {

/// Het eerste scherm: kies welk spel je wilt spelen.
class StartVenster : public QWidget {
    Q_OBJECT

public:
    explicit StartVenster(QWidget* parent = nullptr);

private:
    QPushButton* maakKnop(const QString& naam, const QString& symbool, const QString& titel,
                           const QString& uitleg);

    // Vereiste 34: 34. useful template function or class
    // Elk spel heeft zijn eigen soort venster, maar openen gaat altijd hetzelfde: het venster maken, het startscherm verbergen en
    // het terug tonen als het spel sluit. Met een template schrijven we dat één keer. Voor een nieuw spel volstaat
    // open<NieuwVenster>(), en de compiler controleert zelf of dat venster een signaal gesloten() heeft.
    template <typename Venster>
    void open() {
        auto* spel = new Venster();
        spel->setAttribute(Qt::WA_DeleteOnClose);
        connect(spel, &Venster::gesloten, this, &QWidget::show);
        spel->show();
        hide();
    }
};

}  // namespace gamecenter
