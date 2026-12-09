#include "app.h"

namespace zeeslag {

App::App(int& argc, char** argv) : qtApp(argc, argv), venster() {
    QApplication::setApplicationName("Zeeslag");
}

int App::run() {
    venster.show();
    return QApplication::exec();
}

}  // namespace zeeslag
