#include "app.h"

namespace gamecenter {

App::App(int& argc, char** argv) : qtApp(argc, argv), venster() {
    QApplication::setApplicationName("Gamecenter");
}

int App::run() {
    venster.show();
    return QApplication::exec();
}

}  // namespace gamecenter
