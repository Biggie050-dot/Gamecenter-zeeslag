#pragma once

#include <QApplication>

#include "hoofdvenster.h"

namespace zeeslag {

/// Bouwt de applicatie op, zodat main() niets anders hoeft te doen dan App aanmaken en run() oproepen.
class App {
public:
    App(int& argc, char** argv);
    int run();

private:
    QApplication qtApp;          // moet eerst bestaan, vóór er widgets gemaakt worden
    gui::HoofdVenster venster;
};

}  // namespace zeeslag
