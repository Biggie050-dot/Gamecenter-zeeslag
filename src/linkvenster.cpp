#include "linkvenster.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMessageBox>
#include <QPushButton>

#include "gastserver.h"

namespace gamecenter {

void toonLink(QWidget* venster, const GastServer& server) {
    const QString link = server.getLink();
    QMessageBox bericht(QMessageBox::Information, QObject::tr("Speel tegen een vriend"),
                        QObject::tr("Stuur deze link naar je vriend:\n\n%1\n\nHij moet op hetzelfde netwerk (wifi) zitten. "
                                    "De code om mee te doen is %2.").arg(link, server.getCode()),
                        QMessageBox::Close, venster);
    bericht.setTextInteractionFlags(Qt::TextSelectableByMouse);
    const QPushButton* kopieer = bericht.addButton(QObject::tr("Link kopiëren"), QMessageBox::AcceptRole);
    bericht.exec();
    if (bericht.clickedButton() == kopieer) {
        QGuiApplication::clipboard()->setText(link);
    }
}

}  // namespace gamecenter
