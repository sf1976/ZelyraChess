# Tests

`cmake -S . -B build/core -DZELYRACHESS_BUILD_GUI=OFF && cmake --build build/core && ctest --test-dir build/core --output-on-failure` testet den Qt-unabhängigen Kern. Für den vollständigen Build Qt 6 und Ninja installieren, dann `cmake --preset debug`, `cmake --build --preset debug`, `ctest --preset debug`. Drei Perft-Referenzfälle, Sonderzugtests und Tests ausgewählter Spielend- und Remiszustände sind vorhanden; erste GUI-, Integrations- und Mutationstests sind vorhanden; weitere Regressionstests und Coverage-gesteuertes Fuzzing fehlen. Der aktuelle Test belegt keine vollständige FEN- oder Schachregelkonformität.

Der Release-Preset führt `perft_deep` einschließlich Startstellung Tiefe 5 aus; der Debug-Preset führt die kürzeren Perft-Fälle aus. Referenzwerte und tatsächliche Ergebnisse stehen in docs/development/STATUS.md. Ein deterministischer FEN-Mutationstest ist vorhanden; Coverage-gesteuertes Langzeit-Fuzzing fehlt.

Ist Python 3 und ein lokales Stockfish ausführbar vorhanden, registriert CMake den deterministischen Test `stockfish_differential`; er vergleicht legale Züge für 1.444 Stellungen mit Stockfish. Ohne diese Programme wird der Test nicht registriert; CTest-Zählungen allein belegen ihn dann nicht. Stockfish ist ausschließlich eine optionale Testabhängigkeit und wird nicht in das Programm eingebunden.

Sanitizer: `cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers` baut den Core-only-Build mit ASan und UBSan. Der Mutationstest verwendet 30.000 Fälle mit Seed 0xFE4F00D; er ersetzt kein Coverage-gesteuertes Fuzzing.

FEN-Tests unterscheiden Syntaxprüfung von struktureller Prüfung und testen Widersprüche bei Königen, Rochade, En passant und Bauernpositionen sowie ungültige Zahlen und Rangformate. Keine der Prüfungen beweist die Erreichbarkeit.

UCI-Zugnotation: `uci_tests` prüft Roundtrips, illegale und fehlerhafte Eingaben, Rochade, En passant und Umwandlungen. Der Stockfish-Vergleich nutzt denselben Formatierer. Nullzüge und Chess960 sind nicht unterstützt.

`san_tests` prüft kanonische SAN-Roundtrips, Mehrdeutigkeiten, Schlagen, Rochade, Umwandlung, Schach und Matt; unabhängige SAN-Differentialtests und toleranter PGN-Import fehlen.

`game_tests` prüft Remisansprüche anhand der aktuellen Stellung und eines angekündigten Zugs, falsche Ansprüche, Bauernzüge, Undo/Redo und neue Verzweigungen. GUI-Anspruchsdialog ist noch nicht interaktiv automatisiert getestet.

`board_tests` prüft Klickzug, ungültigen Klick, Undo/Redo, Drag-and-drop und Tastatur. CTest verwendet das Offscreen-Plugin; ein X11-Test ist über `QT_QPA_PLATFORM=xcb build/zelyra-debug/board_tests` möglich. Wayland und Anspruchsdialog bleiben gesondert zu prüfen.

Der Qt-Bretttest lädt die erzeugte deutsche QM-Datei und prüft Menütext sowie Spielstatus. Die automatische Sprachwahl anhand der Systemlocale und jede einzelne Übersetzung sind nicht separat automatisiert geprüft.

Der Qt-Bretttest lädt alle zwölf SVG-Ressourcen und prüft sichtbare gerenderte Pixel. Dies ersetzt keine visuelle Prüfung verschiedener Auflösungen und Themes.
