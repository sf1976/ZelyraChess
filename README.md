# ZelyraChess

**Eine native, offline nutzbare Schachanwendung für Linux – im Aufbau.**

ZelyraChess verbindet ein Qt-6-Desktopfenster mit einem von der Oberfläche unabhängigen C++-Schachkern. Das Projekt ist noch nicht veröffentlicht und befindet sich in der Foundation-Phase. Die [Roadmap](ROADMAP.md) beschreibt die langfristigen Ziele; der [Entwicklungsstand](docs/development/STATUS.md) unterscheidet implementierte Funktionen von offenen Arbeiten.

## Was heute funktioniert

- Lokale Partie auf einem skalierbaren Brett: Figuren und Zielfeld anklicken oder per Drag-and-drop ziehen; mit Pfeiltasten und Leertaste spielen, Umwandlungsfigur auswählen, Brett drehen und Züge zurücknehmen oder wiederholen.
- Standardzüge einschließlich Rochade, En passant und Bauernumwandlung. Der Kern erkennt Schach, Matt, Patt und einige tote Materialstellungen.
- Remisanspruch bei dreifacher Stellungswiederholung oder nach 50 Zügen, auch mit angekündigtem legalem Zug. Fünffache Wiederholung und die 75-Züge-Regel werden automatisch erkannt.
- FEN-Import und -Export sowie strikte SAN- und UCI-Zugnotation sind als Kernschnittstellen vorhanden; eine Oberfläche für FEN oder Notation gibt es noch nicht.
- Ein eigener skalierbarer SVG-Figurensatz sowie ein heller und ein dunkler Brettfarbsatz sind enthalten. Bei deutscher Systemsprache wird die deutsche Oberfläche geladen; ansonsten dient Englisch als Ausgangssprache.

**Noch nicht vorhanden:** Engine-Anbindung, Spiel gegen den Computer, PGN-Dateien, Datenbank, dauerhafte Speicherung, vollständige Erkennung toter Stellungen, Chess960, vollständige Mehrsprachigkeit und Installationspakete. Eine neue Partie verwirft den bisherigen Verlauf ohne Rückfrage.

## Voraussetzungen

Linux, ein C++23-fähiger Compiler, CMake ab 3.25, Ninja und Qt 6 Widgets und Qt SVG ab 6.2 sowie Qt Linguist (`lrelease`) für die Übersetzungen. Für die automatisierten GUI-Tests wird zusätzlich Qt Test benötigt. Python 3 und eine lokal installierte Stockfish-Engine sind optionale Testabhängigkeiten für den unabhängigen Vergleich legaler Züge; sie sind für die Anwendung nicht erforderlich. SQLite ist derzeit noch nicht eingebunden.

Unter Debian und Ubuntu prüft das Bootstrap-Skript die benötigten Entwicklungspakete:

```sh
./scripts/bootstrap-debian.sh --check
```

Falls Pakete fehlen, installiert der ausdrücklich aufgerufene Installationsmodus sie systemweit über `sudo`:

```sh
./scripts/bootstrap-debian.sh --install
```

## Bauen und starten

```sh
cmake --preset release
cmake --build --preset release
./build/zelyra-release/zelyrachess
```

Zum Testen:

```sh
ctest --preset release
```

Der Release-Testlauf enthält einen längeren Perft-Test der Startstellung bis Tiefe 5. Für einen Debug-Build die drei Befehle mit dem Preset `debug` verwenden. Der Qt-unabhängige Kern lässt sich separat bauen:

```sh
cmake -S . -B build/core -G Ninja -DZELYRACHESS_BUILD_GUI=OFF
cmake --build build/core
ctest --test-dir build/core --output-on-failure
```

Die erzeugte Datei `translations/zelyrachess_de.qm` muss neben dem Programm im Unterordner `translations` bleiben. Es gibt bislang keine veröffentlichten Pakete oder Release-Artefakte. Die obigen Befehle bauen aus dem Quellcode.

## Qualitätsstand

Die Tests umfassen Referenz-Perftwerte, Sonderzüge, einen begrenzten deterministischen FEN-Mutationstest und, falls Stockfish und Python verfügbar sind, einen Vergleich legaler Züge mit Stockfish. Ein automatisierter Qt-Test prüft Klick, Drag-and-drop, Tastatur sowie Undo/Redo; er lief lokal auch unter X11. Der Stockfish-Test wird ohne seine optionalen Abhängigkeiten nicht registriert; eine erfolgreiche CTest-Zählung allein bestätigt daher nicht, dass er lief.

Die vollständige Schachregelkonformität, die Erreichbarkeit importierter Stellungen, reales Wayland-/X11-Verhalten und sämtliche Roadmap-Gates sind noch nicht nachgewiesen. Testbefehle und Grenzen stehen in [TESTING.md](TESTING.md), tatsächliche Ergebnisse in [STATUS.md](docs/development/STATUS.md).

## Mitwirken und Dokumentation

[Mitwirken](CONTRIBUTING.md) · [Architektur](ARCHITECTURE.md) · [Roadmap](ROADMAP.md) · [Tests](TESTING.md) · [Sicherheit](SECURITY.md) · [Drittanbieter-Lizenzen](THIRD_PARTY_LICENSES.md)

ZelyraChess steht unter der [GNU General Public License, Version 3.0 only](LICENSE). Rechte und Lizenzbedingungen zusätzlich eingebundener Komponenten werden im Lizenzinventar dokumentiert.
