#pragma once

class QWidget;

namespace gamecenter {

class GastServer;

/// Toont de link en de code die je naar je vriend stuurt, met een knop om de link te kopiëren.
void toonLink(QWidget* venster, const GastServer& server);

}  // namespace gamecenter
