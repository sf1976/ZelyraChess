# Tests

`cmake -S . -B build/core -DZELYRACHESS_BUILD_GUI=OFF && cmake --build build/core && ctest --test-dir build/core --output-on-failure` testet den Qt-unabhängigen Kern. Für den vollständigen Build Qt 6 und Ninja installieren, dann `cmake --preset debug`, `cmake --build --preset debug`, `ctest --preset debug`. Tests umfassen mehrere veröffentlichte Perft-Referenzstellungen, Sonderzüge, Regelzustände, Parser, GUI, Integration und deterministische Mutationseingaben. Auch diese Testmenge beweist keine vollständige Implementierung sämtlicher Schachregeln.

Der Release-Preset führt `perft_deep` einschließlich Startstellung Tiefe 5 aus; der Debug-Preset führt die kürzeren Perft-Fälle aus. Referenzwerte und tatsächliche Ergebnisse stehen in docs/development/STATUS.md. Ein deterministischer FEN-Mutationstest ist vorhanden; Coverage-gesteuertes Langzeit-Fuzzing fehlt.

Ist Python 3 und ein lokales Stockfish ausführbar vorhanden, registriert CMake den deterministischen Test `stockfish_differential`; er vergleicht legale Züge für 1.444 Stellungen mit Stockfish. Ohne diese Programme wird der Test nicht registriert; CTest-Zählungen allein belegen ihn dann nicht. Stockfish ist ausschließlich eine optionale Testabhängigkeit und wird nicht in das Programm eingebunden.

Sanitizer: `cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers` baut den Core-only-Build mit ASan und UBSan. Der Mutationstest verwendet 30.000 Fälle mit Seed 0xFE4F00D; er ersetzt kein Coverage-gesteuertes Fuzzing.

FEN-Tests unterscheiden Syntaxprüfung von struktureller Prüfung und testen Widersprüche bei Königen, Rochade, En passant und Bauernpositionen sowie ungültige Zahlen und Rangformate. Keine der Prüfungen beweist die Erreichbarkeit.

UCI-Zugnotation: `uci_tests` prüft Roundtrips, illegale und fehlerhafte Eingaben, Rochade, En passant und Umwandlungen. Der Stockfish-Vergleich nutzt denselben Formatierer. Nullzüge und Chess960 sind nicht unterstützt.

`san_tests` prüft kanonische SAN-Roundtrips, Mehrdeutigkeiten, Schlagen, Rochade, Umwandlung, Schach und Matt; ein unabhängiger SAN-Differentialtest ist optional verfügbar; toleranter PGN-Import fehlt.

`game_tests` prüft Remisansprüche anhand der aktuellen Stellung und eines angekündigten Zugs, falsche Ansprüche, Bauernzüge, Undo/Redo und neue Verzweigungen. GUI-Anspruchsdialog ist noch nicht interaktiv automatisiert getestet.

`board_tests` prüft Klickzug, ungültigen Klick, Undo/Redo, Drag-and-drop, Tastatur und weitere GUI-Workflows. CTest verwendet das Offscreen-Plugin; X11- und isolierte Weston-Wayland-Ergebnisse sind mit den Einschränkungen in `docs/development/STATUS.md` dokumentiert.

Der Qt-Bretttest prüft Laufzeitwechsel zwischen Deutsch und Englisch und die Vollständigkeit des deutschen Übersetzungskatalogs. `lrelease`-Ergebnis und UI-Testumfang stehen in `docs/development/STATUS.md`.

Der Qt-Bretttest lädt alle zwölf SVG-Ressourcen und prüft sichtbare gerenderte Pixel. Dies ersetzt keine visuelle Prüfung verschiedener Auflösungen und Themes.

Der Qt-Bretttest prüft Theme-Paletten, gespeicherte Auswahl und die Wiederherstellung der beim Start erfassten Systempalette mit einer isolierten temporären QSettings-Datei. Ein visueller Barrierefreiheits- oder Live-Systemwechseltest fehlt.

Game-Tests prüfen die Markierungshistorie bei Undo/Redo, Reset und neuem Zug. Der Qt-Test vergleicht die Farbmarkierung des letzten Zuges vor und nach Undo/Redo. Eine pixelbasierte Prüfung der Schachhervorhebung ist vorhanden; eine umfassende visuelle Prüfung der Koordinaten und Schachhervorhebung steht aus.

Der Qt-Test simuliert Abbrechen und Bestätigen beim Verwerfen der Partie sowie beim Fensterschließen. Game-Tests prüfen den Zustand auch nach Undo. Zum aktuellen Implementierungs- und Teststand der Wiederherstellung siehe unten und STATUS.md.

Die Qt-Sonderfalltests laden gültige Stellungen, testen Züge bei gedrehtem Brett und bestätigen Abbruch und Auswahl im Umwandlungsdialog einschließlich Undo.

`game_tests` prüft SAN-Zugliste nach Zug, Undo/Redo, Reset und Verzweigung; der Qt-Test prüft die tatsächliche Anzeige im Hauptfenster nach Zug und Undo/Redo. Eine interaktive Variantenverwaltung existiert noch nicht.

Qt-Tests prüfen die Speicherung und Wiederherstellung der Fenster-/Dockanordnung mit temporären Einstellungen, beschädigte Daten und abgebrochenes Schließen. Reale Mehrmonitor- und Wayland-Tests fehlen.

Für den optionalen SAN-Differentialtest kann `python3 -m pip install --target build/test-oracle chess==1.11.2` eine separate Testreferenz installieren. Danach `cmake --preset debug -DZELYRACHESS_PYTHON_CHESS_PATH="$PWD/build/test-oracle"`, bauen und `ctest --preset debug` ausführen. Ohne importierbares Modul wird der Test nicht registriert und CMake meldet dies. Der deterministische Vergleich umfasst 485 Stellungen und 13.774 Züge; keine Garantie vollständiger SAN-Konformität.

`install_smoke` installiert in ein Build-Unterverzeichnis und prüft Programm, Desktop-Eintrag, Icon, Lizenzhinweise und Übersetzungs-Hash. `desktop_file_validate` wird bei vorhandenem `desktop-file-validate` registriert. Der Qt-Test prüft den installierten Übersetzungssuchpfad. Diese Tests ersetzen keine Prüfung von Distributionspaketen oder der Desktop-Menüeinbindung.

Der Qt-Test prüft gemeinsame Werkzeugleistenaktionen, die Verfügbarkeit von Undo/Redo und die Wiederherstellung der Werkzeugleistenposition. Die Game-Tests prüfen die Zustände auch bei Remisansprüchen.

Coverage-gesteuertes FEN-Fuzzing: `ZELYRACHESS_FUZZ_CXX=/pfad/zu/clang++ scripts/fuzz-fen.sh` baut einen separaten Clang/libFuzzer- und ASan/UBSan-Target und startet höchstens 100.000 Eingaben bzw. 30 Sekunden mit 8.192 Byte Eingabe- und 1.024 MB RSS-Limit. Jede Ausführung erhält ein eigenes Build-Korpus und speichert Ergebnisse unter einem compilerabhängigen Verzeichnis `build/fuzz-*`. Der Test prüft bei Folge-FEN über 4096 Bytes keinen Reimport; diese explizite Parsergrenze ist als offener Randfall dokumentiert.

Wayland-Integrationstest: Debug-Build, Weston und Qt-6-Wayland-Plattformplugin vorausgesetzt, `scripts/test-wayland.sh`. Das Skript startet einen isolierten Headless-Compositor mit Software-Rendering und führt QtTest-Ereignisse aus. Es setzt generische Desktop-/Theme-Variablen und deaktiviert Qt-Accessibility, da kein physischer Seat vorhanden ist. Es ersetzt keine reale Wayland-Desktop-, Hardware-, HiDPI- oder Accessibility-Prüfung. Bei einem ersten Lauf mit geerbter Cinnamon/GTK3-Integration trat eine GDK-Seat-Warnung auf; das isolierte Setup umgeht diese Host-Integration.

Erweiterte 0.1-Tests (2026-12-16):
- `perft_tests` und `perft_deep` decken jetzt zusätzlich die Standard-Referenzpositionen 4, 5 und 6 ab; `move_tests` prüft horizontale En-passant-Fesselung, Turmschlag-Rochadeverlust, Doppel-Schach und Fesselungslinien; `game_tests` prüft Material- und tote Stellungen (positiv und negativ) sowie den Matt-Vorrang bei angekündigten Remisansprüchen.
- `session_tests` prüft die versionierte Sitzungsserialisierung (`ZELYRA_SESSION_V1`) inkl. Undo/Redo, Remisansprüchen mit angekündigtem Zug, langes Start-FEN und Abweisung manipulierter/beschädigter Dateien.
- `parser_mutation_tests` führt 45.000 deterministische Mutationen für SAN, UCI und Sitzungsformat aus (läuft auch im `sanitizers`-Preset unter ASan/UBSan).
- `ZELYRACHESS_FUZZ_CXX=/usr/bin/clang++-16 scripts/fuzz-session.sh` startet coverage-gesteuertes libFuzzer-Fuzzing mit ASan/UBSan für die Sitzungswiederherstellung und die Notationsparser (50.000 Eingaben, 2048 Byte Limit, 1024 MB RSS-Limit).
- `board_tests` prüft zusätzlich den interaktiven Remisanspruchsdialog, die Eingabesperre bei beendeten Partien, die automatische Absturz-Wiederherstellung (Wiederherstellen, Verwerfen, beschädigte Datei, sauberes Schließen), die Laufzeit-Sprachumschaltung inkl. Übersetzungsvollständigkeit sowie persistentes dunkles Brett, Escape-Abbruch, gedrehte Tastaturnavigation und `accessibleDescription`. `install_smoke` prüft zusätzlich `zelyrachess --version`.
- Weiterhin nicht automatisiert geprüft: reale Wayland-Desktop-Sitzung, reale Screenreader-/AT-SPI-Nutzung, visuelle HiDPI-/Kontrastprüfung und mehrstündiges Langzeit-Fuzzing. Für ZC-0.5.0 wurden Engine- und Bretttests zusätzlich lokal mit GUI-ASan/UBSan ausgeführt; GitHub Actions Run `49968047823` bestand Debug/Wayland, Release/Perft, Core-ASan/UBSan, Fuzzing und Publish.

GUI-Wiederherstellungstests prüfen, dass eine ungültige Sicherungsdatei nach Fehlermeldung, weiterem Zug und Schließen bytegleich erhalten bleibt, sowie die Anzeige eines simulierten Schreibfehlers und die Unterscheidung von Lesefehlern. Weitere Tests blockieren einen Hintergrundauftrag gezielt, prüfen die weiterhin laufende GUI-Ereignisschleife, das Zusammenfassen von Aufträgen, die Reihenfolge von Speichern und Löschen sowie Schließen während des Ladens. Zusätzlich prüfen ein separater Prozess und ein GUI-Fenster den Sperrkonflikt, die Warnung, den Erhalt der Sicherung und erneuten Erwerb nach Freigabe. Ein weiterer GUI-Test prüft wiederholten Konflikt, Schutz einer veränderten Partie einschließlich Redo und die Wiederherstellung nach Freigabe. Ein Kindprozess schreibt eine Partie, hält die Sperre und wird hart beendet; anschließend prüft das Anwendungsfenster die unveränderte Datei und die Wiederherstellung nach Erkennung der verwaisten Sperre. Der Qt-Test blockiert einen Hintergrundauftrag und prüft verzögerte Statusmeldung, wiederholte Statusaktualisierung, Abschluss, Fehlerpriorität sowie deutschen Sprachwechsel. Ein real hängendes Dateisystem und Netzdateisysteme sind damit nicht getestet.

UCI-Prozessprüfungen verwenden `fake_uci_engine` ohne externe Engine-Abhängigkeit. Sie prüfen asynchronen Handshake und Suche, FEN-/Zugvalidierung, bestmove, Timeout-/Prozessfehler und kontrolliertes Beenden. UCI-Optionstests decken alle fünf Optionstypen, Grenzen, ungültige Werte und mehrteilige Werte ab. GUI-Tests prüfen die dynamische Optionsliste, Optionsvalidierung, lokale Speicherung und Wiederanwendung beim nächsten Start. Ein ergänzender lokaler Stockfish-16-Lauf prüfte `uci`/`uciok`, `isready`/`readyok`, Zugfolge und Suche bis Tiefe 4; GNU Chess 6.2.7 wurde ebenfalls per separatem UCI-Protokollskript geprüft. Das GUI mit Fake-Engine lief unter Offscreen, X11 und isoliertem Wayland. Eine manuelle Dateiauswahlprüfung mit realer Engine im GUI steht noch aus.

Der AnalysisManager verwendet unabhängige UCI-Prozesse und Request-IDs. `analysis_manager_tests` prüft den Grenzwert von acht Engines, Mehrfachprozesse, MultiPV-Grenzen, Chess960-Unterstützung, Positions-/Zugvalidierung, Abbruch mit „latest request wins“ und Engine-Absturz. Der GUI-Test für Multi-Engine-Analyse prüft parallele PV-Anzeige, Weißperspektive, Profilentfernung und die Aufnahme einer Variante per Doppelklick in den Partienbaum. Die lokalen Debug-, Release- und gezielten GUI-Sanitizer-Ergebnisse stehen in `docs/development/STATUS.md`.

Optionaler echter GUI-Engine-Smoke-Test: `ZELYRACHESS_REAL_UCI_ENGINE=/usr/games/stockfish QT_QPA_PLATFORM=offscreen ./build/zelyra-debug/board_tests realEngineAnalyzesThroughGui`. Für GNU Chess zusätzlich `ZELYRACHESS_REAL_UCI_ARGS=--uci` setzen. Der Test startet eine echte Engine über die GUI-Schnittstelle und wartet auf einen legalen bestmove; ohne `ZELYRACHESS_REAL_UCI_ENGINE` wird er als optionaler Test übersprungen.
# ZC-0.6.4 Datenbankfunktionen

Die zielgerichteten Regressionstests für Filtermigration, Filter-CRUD, Mehrdatenbankverbindungen und PGN-Export laufen mit:

```sh
ctest --test-dir build/zelyra-debug --output-on-failure -R '^(database_tests|game_search_tests|database_collection_tests)$'
```

`game_search_tests` prüft zusätzlich Export-Abbruch, Größenlimit und den Erhalt einer vorhandenen Zieldatei. Für vollständige lokale Prüfläufe sind Debug, Release und Core-Sanitizer-Presets zu verwenden.

`database_analysis_plan_tests` prüft Streaming aller passenden Partien ohne UI-Pagination, Startstellung und Hauptlinie, Spielerfilter, fehlerhafte PGNs, Grenzwerte und Abbruch ohne Teilergebnis. `database_batch_analyzer_tests` nutzt standardmäßig eine Fake-UCI-Engine, prüft Weißperspektive, Provenienz, Pause während einer Suche und Wiederaufnahme aus einer neu geladenen Queue. Ein zusätzlicher echter Stockfish-Lauf ist optional:

```sh
ZELYRACHESS_REAL_UCI_ENGINE=/usr/games/stockfish ctest --test-dir build/zelyra-release --output-on-failure -R '^database_batch_analyzer_tests$'
```

Der optionale echte UCI-Lauf prüft, dass Analyseergebnisse für Startstellung und beide Halbzüge in SQLite landen. Die Release-CI führt weiterhin Fake-Engine-Tests aus; der echte Stockfish-Batchtest muss lokal explizit aktiviert werden.

Die Datenbank-Stapelanalyse prüft gefilterte Planung ohne UI-Pagination, Start- und Hauptvariantenstellungen, Abbruch und Grenzwerte, atomare Ergebnisse in Weiß-Perspektive, Pause und Fortsetzung nach erneutem Laden, die Ablehnung einer anderen Datenbank sowie optional das Speichern mit einem echten Stockfish-Prozess (`ZELYRACHESS_REAL_UCI_ENGINE=/pfad/zu/stockfish`).

Die UI-Regressionen für ZC-0.6.4 prüfen zusätzlich die persistierte Datenbankauswahl und -entfernung sowie die Zustände der Stapelanalyseaktionen. Die beiden GUI-Befehle sind `ctest --test-dir build/zelyra-debug --output-on-failure -R '^board_tests$'` und analog mit `zelyra-release`. Der Weston-Smoke-Test ist `scripts/test-wayland.sh`.


## ZC-0.7.10–0.7.12 Eröffnungs- und Endspielberater

- `polyglot_book_tests` und `opening_advisors_tests` prüfen Polyglot-Einträge, Gewichtung, die beiden Rochade-Schreibweisen, PGN-Import, reinen Lesezugriff auf SQLite, Stichproben und die Anfrage-/Antwortverarbeitung für Lichess.
- `tablebase_tests` prüft alle legalen WDL-/DTZ-Fortsetzungen anhand der KQ-K-Referenz und den WDL-Fallback. `opening_advisors_tests` prüft die Anzeige der empfohlenen Fortsetzung und ein bereits feststehendes automatisches Remis.
- `board_tests openingAndEndgameActionsInGerman` prüft deutsche Beschriftungen, Menüintegration und Live-Bezug zur Hauptpartie.
- Live-Test ohne Konto erwartungsgemäß HTTP 401. Die erfolgreiche Live-Abfrage mit persönlichem Lichess-Zugriffstoken steht aus. Die Tests enthalten nur künstliche Token und synthetische API-Daten.

## ZC-0.8.0 Turnierplanung

Der Qt-freie Turniertest deckt feste Spielpläne, Rückspiele mit Farbwechsel, K.-o.-Setzung und Wiederholungsspiele, Schweizer Folgerunden mit Freilosen, Rückwärtssuche und explizitem Fehler bei einer nicht paarbaren Runde ab. Zusätzlich prüft er Eingabevalidierung, eindeutige Partie-IDs und den Schutz vor doppelter Ergebnismeldung.

```sh
cmake --preset debug -DZELYRACHESS_BUILD_GUI=OFF
cmake --build --preset debug --target tournament_plan_tests game_tests move_tests session_tests perft_tests
ctest --preset debug -R '^(tournament_plan_tests|game_tests|move_tests|session_tests|perft_tests)$'

cmake --preset release -DZELYRACHESS_BUILD_GUI=OFF
cmake --build --preset release --target tournament_plan_tests game_tests move_tests session_tests perft_tests
ctest --preset release -R '^(tournament_plan_tests|game_tests|move_tests|session_tests|perft_tests)$'

cmake --preset sanitizers
cmake --build --preset sanitizers --target tournament_plan_tests
ctest --preset sanitizers -R '^tournament_plan_tests$'
```

Der dokumentierte Lauf nutzte die Debian-Pakete für CMake, Ninja und SQLite-Header in einem lokalen Build-Verzeichnis. Für den CMake-Fund von SQLite wurden dort `SQLite3_INCLUDE_DIR` und `SQLite3_LIBRARY` explizit gesetzt. Der Test startet keine Engines und öffnet keine GUI.

## ZC-0.8.1–0.8.5 Engine-Labor

Der Integrationstest startet lokale Prozess-Fixtures für UCI und CECP. Er prüft Parallelität, Budgetgrenzen, Paarung derselben Eröffnung mit wechselnden Farben, Fixsuchtiefe und Fischer-Uhr, automatische und konfigurierbare Ergebnisse, korrekte Versionstags, Export sowie die Wiederaufnahme nach einem harten Prozessabbruch. Die simulierten Programme liefern definierte Protokollantworten für Tests und sind keine Laufzeitbestandteile.

```sh
cmake --preset debug
cmake --build --preset debug --target zelyrachess engine_lab_tests tournament_plan_tests tournament_statistics_tests board_tests
ctest --preset debug --output-on-failure -R '^(application_version|engine_lab_tests|tournament_plan_tests|tournament_statistics_tests)$'
QT_QPA_PLATFORM=offscreen ZELYRACHESS_FAKE_UCI_ENGINE="$PWD/build/zelyra-debug/fake_uci_engine" \
  build/zelyra-debug/board_tests engineLaboratoryPreviewsTournament
```

Für den Release-Lauf das Preset und den Build-Pfad entsprechend ersetzen. Die optionalen Echt-Engine-Spiele laufen im selben Integrationstest, wenn `ZELYRACHESS_LAB_REAL_UCI` auf Stockfish und `ZELYRACHESS_LAB_REAL_CECP` auf GNU Chess gesetzt sind. Ohne diese Variablen werden nur die Protokoll-Fixtures ausgeführt.

`tournament_plan_tests` und `tournament_statistics_tests` laufen auch unter ASan/UBSan. Instrumentierte Prozesse benötigen einen großen virtuellen Adressraum und eignen sich nicht als Engine-Fixtures unter `RLIMIT_AS`. Das Linux-Prozessintegrationsziel ist deshalb in Sanitizer-Builds ausgenommen.

## ZC-0.9.0–0.9.6 Trainingsstudio

- `training_tests` prüft sämtliche eingebauten Aufgaben, echte Mattalternativen samt legalen Verteidigungen, beanspruchbares Remis, PGN-Varianten, Bewertungsschwellen, Wiederholungen, Phasenstatistik und adaptive Stufen.
- `training_integration_tests` läuft mit Qt und isolierten Profilen. Es prüft atomare Speicherung, konkurrierende Revisionen, beschädigte Dateien, Start aus Materialvorgabe sowie den Fortschritt nach Wiedereröffnung. Ein synthetischer UCI-Prozess prüft die Ablehnung illegaler Engine-Züge und die Elo-Begrenzung. Mit `ZELYRACHESS_TRAINING_STOCKFISH` auf einem ausführbaren Stockfish prüft derselbe Test die Generation einer Aufgabe aus einer Partie und einen vollständigen menschlichen Zug mit Engine-Antwort und gespeichertem Verlauf.
- `board_tests trainingStudioOpensFromGermanMenu` prüft Menüintegration, deutsche Übersetzung, Dialog-Wiederverwendung und den unabhängigen Brettzustand.
- Desktop-Abnahme auf realer Hardware: Helles und dunkles Theme prüfen. Aufgaben und Profile über Tastatur bedienen. UCI-Fehler, Abbruch, Signal für eine geänderte Profilrevision und eigene FEN mit Rochaderechten durchspielen. Diese Abnahme steht aus.
- Lokale Abnahme unter Debian 13 x86-64 mit GCC 14.2, Qt 6.8.2 und Stockfish 17.1. Die vollständigen CTest-Läufe mit `ctest --test-dir build/lab-gui-debug -j 2 --output-on-failure` und dem entsprechenden Release-Verzeichnis liefen mit 49 von 49 beziehungsweise 50 von 50 erfolgreichen Testzielen. Der Qt-freie Test lief außerdem unter ASan/UBSan. Unter virtuellem X11 mit Xvfb und Qt-xcb bestanden `training_integration_tests` und der deutsche Menütest.
