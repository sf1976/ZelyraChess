# ZelyraChess

**Native, offline nutzbare Schachsoftware für Linux – mit Eröffnungsdaten, Analyse und Partievorbereitung.**

Quellcode, veröffentlichte Versionen und Installationshinweise findest du im [GitHub-Projekt](https://github.com/sf1976/ZelyraChess). Die fortlaufende Entwicklung folgt der [Roadmap](ROADMAP.md), der [Mindest-Featureliste](docs/FEATURE_ROADMAP.md) und dem [erweiterten Zielkatalog bis 3.0](docs/ADVANCED_FEATURE_ROADMAP.md).

## Herunterladen und installieren

**ZelyraChess 1.8.2** vervollständigt die deutschen Übersetzungen (Duplikaterkennung & Spielerlexikon), erklärt Speicherort und Zusammenspiel von **Lokaler Datenbibliothek** & **Datenbankregister** samt Direktverlinkung und vereint **Partien-, Stellungs-, Material- & Zugfolgensuche** in einem gemeinsamen Dialog (`v1.8.1`), aufbauend auf den Live-Panels für **Eröffnung**, **Endspiel** & **Training** (`v1.8.0`), der **SCID-Schachdatenbank** (`v1.7.0`) und **Online-Schach über FICS & Lichess** (`v1.6.0`). [Release 1.8.2](https://github.com/sf1976/ZelyraChess/releases/tag/v1.8.2) · [SCID-Architektur](docs/SCID_DATABASE_ARCHITECTURE.md) · [Datenbibliothek](https://zelyra.eu/downloads/zelyrachess-library/index.html)

### Linux-Pakete (x86-64)

- **Debian-13-APT-Repository (automatische Updates).** Richte einmalig den signierten Schlüssel und `/etc/apt/sources.list.d/zelyra.sources` ein (Anleitung auf [zelyra.eu/software/zelyrachess](https://zelyra.eu/software/zelyrachess#installation)) und aktualisiere künftig einfach per `sudo apt update && sudo apt upgrade`.
- **DEB für Debian 13 (Direktdownload).** Installiere die heruntergeladene Datei aus ihrem Ordner mit `sudo apt install ./zelyrachess_1.8.2_amd64.deb`. [DEB herunterladen](https://github.com/sf1976/ZelyraChess/releases/download/v1.8.2/zelyrachess_1.8.2_amd64.deb)
- **AppImage.** Mache die Datei ausführbar und starte sie direkt. Der Build setzt eine zu Debian 13 kompatible glibc voraus. [AppImage herunterladen](https://github.com/sf1976/ZelyraChess/releases/download/v1.8.2/ZelyraChess-1.8.2-x86_64.AppImage)
- [SHA-256-Prüfsummen](https://github.com/sf1976/ZelyraChess/releases/download/v1.8.2/SHA256SUMS-v1.8.2.txt)

Unter **Datenbank → Lokale Datenbibliothek…** lassen sich lokale Bücher, Tablebases und Partiensammlungen öffnen. [Bedienung der lokalen Bibliothek](docs/local-data-library.md)

Version 1.1.0 ergänzt Arbeitsbereiche, benannte Sitzungsprofile, anpassbare Tastenkürzel und eigene Register für Eröffnung, Endspiel und Training. Partien lassen sich pro Tab pausieren. Gespeicherte Startstellungen und Zugfolgen stehen als Partievorgaben zur Verfügung. Stellungstests lassen sich als EPD importieren und als EPD oder CSV exportieren. [Release-Hinweise](docs/releases/v1.1.0.md)

Der Paketmanager aus der 0.6.5-Entwicklung ist in `main` enthalten: lokale signierte Pakete, Offlineinstallation, nutzerkonfigurierbare HTTPS-Kataloge, geprüfte Downloads und Versionsverwaltung. Ein offizieller ZelyraChess-Katalog, Publisher-Schlüssel und verteilbare Erstanbieter-Datenpakete fehlen noch; die Oberfläche kontaktiert keinen Dienst automatisch. Die Anwendung steht unter GPL-3.0-or-later; die vendorten Lichess-Eröffnungsdaten sind getrennt als CC0-1.0 gekennzeichnet. Externe Datensätze behalten ihre belegte Originallizenz.

ZelyraChess verbindet ein Qt-6-Desktopfenster mit einem von der Oberfläche unabhängigen C++-Schachkern. Version 0.9.8 liefert ein sofort nutzbares Polyglot-Eröffnungsbuch und lokale Syzygy-WDL/DTZ-Daten für Endspiele mit drei oder vier Figuren mit. Das Buch wird beim ersten Öffnen der Buchverwaltung automatisch in den beschreibbaren Benutzerbereich kopiert; vorhandene Buchauswahlen und ausdrücklich leere Tablebase-Einstellungen bleiben erhalten. Die Eröffnungszüge stammen aus gepinnten CC0-Lichess-Referenzlinien; ihre Gewichte sind keine Spielstatistik. Die unveröffentlichte 1.2.1-Entwicklung ergänzt einen ausdrücklich gestarteten, fortsetzbaren Download des optionalen Syzygy-Pakets bis fünf Figuren; das separate Paket wird erst bei manueller Release-Freigabe bereitgestellt. 0.9.7 ordnet die Analyseleiste in speicherbare Register, gruppiert das Engine-Menü samt Tastenkürzeln und verbessert den Partieablauf mit Engine-Uhrkorrektur, „Ziehe jetzt“ und wählbarer Fortsetzung nach Flagfall. Abgeschlossene Partien landen in „Eigene Partien“; geteilte PGNs lassen sich direkt in einem neuen Partietab öffnen. Große Funktionsdialoge wie Trainingsstudio und Eröffnungsberater können maximiert und in der Größe angepasst werden. 0.9.6 ergänzte das Engine-Labor für lokale Engine-Turniere und das Trainingsstudio mit Aufgaben, Wiederholungsplan und Übungspartien. Das Engine-Labor speichert bestätigte Partien und kann unterbrochene Turniere fortsetzen; Trainingsprofile und Lernhistorie bleiben lokal gespeichert. Die Datenbankmodule verlangen SQLite 3.35 oder neuer. Die Anwendung steht unter GPL-3.0-or-later; Daten und Drittkomponenten behalten ihre belegten Originallizenzen.

Chess960, Variantenbaum, Partietabs, automatische Wiederherstellung, FEN-Editor und Qt-freier PGN-Kern bleiben integriert. Die Zugliste richtet die Hauptvariante bündig aus; Nebenvarianten bleiben erkennbar. Deutsch und Englisch verwenden jeweils passende Beschriftungen sowie Zahlen- und Datumsformate. Die [Roadmap](ROADMAP.md) beschreibt die langfristigen Ziele und der [Entwicklungsstand](docs/development/STATUS.md) nennt offene Arbeiten.

Weitere Details stehen im [Eröffnungs- und Endspielhandbuch](docs/opening-and-endgame.md), im [Engine-Labor-Handbuch](docs/tournament-lab.md), im [Trainingsstudio-Handbuch](docs/training-studio.md) und im [Entwicklungsstand](docs/development/STATUS.md).

## Screenshots

| Helles Design | Dunkles Design |
|---|---|
| ![ZelyraChess im hellen Design](docs/screenshots/zelyrachess-main.png) | ![ZelyraChess im dunklen Design](docs/screenshots/zelyrachess-main-dark.png) |

| Lernzentrum & Mehrbenutzer-Profile (ab 1.5) | Grafischer Stellungseditor |
|---|---|
| ![ZelyraChess Lernzentrum](docs/screenshots/zelyrachess-learning-center.png) | ![ZelyraChess Stellungseditor](docs/screenshots/zelyrachess-position-editor.png) |

Die Zugliste zeigt Weiß und Schwarz pro Zugnummer nebeneinander. Das **Lernzentrum** vereint interaktive, gegen den Schachkern geprüfte Grundlagenkurse mit lokalen Mehrbenutzer-Profilen, Tages-/Wochenzielen und Schwächenanalyse. Der [grafische Stellungseditor](docs/screenshots/zelyrachess-position-editor.png) nutzt den eingebetteten SVG-Figurensatz. Weitere Bilder werden in [`docs/screenshots`](docs/screenshots/) gesammelt.

## Was heute funktioniert

- Lokale Partie auf einem skalierbaren Brett: Figuren und Zielfeld anklicken oder per Drag-and-drop (mit visueller Vorschau) ziehen; mit Pfeiltasten, Leertaste und Escape spielen, Umwandlungsfigur auswählen, Brett drehen und Züge zurücknehmen oder wiederholen.
- Brettkoordinaten, die Markierung des letzten Zuges und die Hervorhebung des im Schach stehenden Königs unterstützen die Orientierung; beendete Partien sperren weitere Eingaben auf dem Brett.
- Standardzüge und Chess960 einschließlich Rochade, En passant und Bauernumwandlung. Chess960-Aufstellungen lassen sich über Scharnagl-Indizes 0–959 erstellen; Index 518 verwendet die orthodoxe Figurenaufstellung mit aktivierter Chess960-Variante. Der Kern erkennt Schach, Matt, Patt, unzureichendes Material sowie nachweisbare tote Stellungen (blockierte König-und-Bauern-Barrieren und kleine vollständig erschöpfte Zustandsräume).
- Remisanspruch bei dreifacher Stellungswiederholung oder nach 50 Zügen, auch mit angekündigtem legalem Zug (mit Matt-Vorrang). Fünffache Wiederholung und die 75-Züge-Regel werden automatisch erkannt.
- Remisvereinbarung wird in einer lokalen Partie nach ausdrücklicher Bestätigung eingetragen; Aufgabe beendet die Partie gegen Mensch oder Engine. Bei Engine-Partien wird kein UCI-Remisangebot als angenommen ausgegeben, weil UCI dafür keine verlässliche Standardantwort bereitstellt.
- Automatische Partiewiederherstellung: Laufende Partien werden atomar als versionierte Sitzungsdatei (`ZELYRA_SESSION_V4`) gesichert und nach einem unerwarteten Abbruch beim nächsten Start zur Wiederherstellung angeboten; Sitzungen V1–V3 bleiben lesbar. V4 speichert Schachvariante, Variantenbaum, Ergebnis und ausgewählten Knoten; Laden und Speichern erfolgen im Hintergrund; beschädigte oder nicht lesbare Sicherungen bleiben erhalten.
- Installierte UCI-Engines werden erkannt; eigene Engines lassen sich auswählen und als lokale Profile mit getrennten Startargumenten speichern. Standardoptionen wie Threads, Hash und MultiPV werden nur gesetzt, wenn die Engine sie selbst im UCI-Handshake anbietet.
- Engine-Analyse kann als Tiefensuche oder fortlaufend laufen und lässt sich stoppen. Bewertung wird aus Weißsicht angezeigt (Centipawn- und Mattwerte samt Grenzen), Hauptvarianten werden legal geprüft und in SAN dargestellt. Der begrenzte Engine-Log bleibt verfügbar; alte Ergebnisse nach einem Stellungswechsel werden verworfen. Ein gefundener Zug wird angezeigt, aber nicht automatisch gespielt.
- Mehrere unabhängige UCI-Engines analysieren dieselbe Stellung gleichzeitig. MultiPV wird je Engine anhand ihrer UCI-Optionen und Wertebereiche gesetzt. Die Anzeige enthält Engine, Rang, legale SAN-Variante, Tiefe und Weißsicht-Bewertung; ein Doppelklick übernimmt die Variante in den Partienbaum. Für Chess960 wird `UCI_Chess960` nur aktiviert, wenn die Engine die Option anbietet. Bis zu acht zusätzliche Analyseprozesse sind möglich.
- Der Bewertungsgraph zeigt tatsächlich gelieferte Werte entlang der ausgewählten Variantenlinie. Fehlende Messpunkte bleiben als Lücken sichtbar; ein Klick auf einen Messpunkt wählt die zugehörige Stellung. WDL-Werte werden aus der Engine übernommen und in Weißperspektive angezeigt; Mattwerte bleiben von Centipawnwerten getrennt.
- Vollpartieanalysen speichern die Warteschlange und den bestätigten Fortschritt atomar. Nach einem Neustart wird ein laufender Auftrag pausiert wiederhergestellt und kann mit demselben Partiebaum sowie erneut gestarteten Engines fortgesetzt werden. Die Analysewerte des Vollpartie-Berichts bleiben flüchtig; abgeschlossene Einzelstellungs-Tiefensuchen können über den separaten Cache wiederverwendet werden.
- Abgeschlossene endliche Engine-Tiefensuchen können nach einem Neustart wiederverwendet werden, wenn Engine-Binärdatei, erkennbare Netzdateien, effektive Optionen, Ausgangsstellung, Zugpfad, MultiPV und Tiefe übereinstimmen. Endlos-, abgebrochene und unvollständige Suchen werden nicht gecacht; der begrenzte Cache ist lokal und wird bei Fehlern ignoriert.
- „Neue Partie“ öffnet einen Partie-Assistenten für lokale Partien, Mensch gegen Engine und Engine gegen Engine. Dort lassen sich UCI-Profile, Farbe, Spielstärke, Standard/Chess960 und Bedenkzeit auswählen. Dynamisch unterstützte Skill-/Elo-Optionen werden verwendet; andere Engines erhalten abgestimmte Suchlimits. Der Start wartet auf den UCI-Handshake, die Engine macht bei Bedarf den ersten Zug. Die Engine-Verwaltung listet erkannte und gespeicherte Engines, erlaubt manuelles Hinzufügen und bietet eine optionale Fairy-Stockfish-Installation über den System-Paketmanager.
- Engine-gegen-Engine-Partien starten zwei getrennte UCI-Prozesse und verwenden sie streng abwechselnd. Züge werden an der gesicherten Stellung legal geprüft; veraltete oder ungültige Antworten werden nicht übernommen. Ein Stopp beendet die Suche kontrolliert. Beide Engines erhalten dieselbe FEN, vollständige Zugfolge und bei aktivierter Uhr die passenden Zeitdaten.
- Engine-Partien werden nach jedem Zug mit dem bestehenden atomaren Recovery-Mechanismus gesichert. Eine wiederhergestellte Partie öffnet im lokalen Modus. Ausführbare Engine-Programme werden nach einem Neustart nur auf ausdrückliche Auswahl gestartet.
- [Schachuhr und Spielpausen (DE/EN)](docs/user-guide/game-clock.md) beschreibt Blitz-, Schnellschach- und Turniervorgaben, Partien ohne Uhr und die Uhrenstände bei Rücknahme und Wiederholung.
- [Partievorgaben (DE/EN)](docs/user-guide/game-presets.md) erklärt Materialvorgaben, eigene Startstellungen und gespeicherte Zugfolgen.
- [Stellungstests (DE/EN)](docs/user-guide/position-tests.md) beschreibt EPD und CSV.
- [Arbeitsbereiche (DE/EN)](docs/user-guide/workspaces.md) beschreibt Sitzungsprofile, Tastaturbelegung und die neuen Fachregister.
- Engine-Spielstärkeprofile verwenden dynamisch angekündigte `Skill Level`, `UCI_Elo` und `UCI_LimitStrength`-Optionen. Profilstufen sind relativ zum Wertebereich der konkreten Engine und stellen keine FIDE-Elo-Angabe dar. Profile werden pro Engine lokal gespeichert.
- Optionales Pondering nutzt eine legale Engine-Vorhersage, sofern die Engine die UCI-Option `Ponder` anbietet. Bei passender menschlicher Antwort verwendet ZelyraChess `ponderhit`; bei abweichendem Zug wird die Spekulation gestoppt und auf der aktuellen Stellung neu gesucht.
- Der Qt-freie Polyglot-Kern prüft Buchdateien, berechnet kompatible Stellungsschlüssel und gibt ausschließlich legale Buchzüge aus. PGN-Hauptlinien lassen sich zu Eröffnungszug- und Ergebnisstatistiken aus Sicht der ziehenden Seite zusammenfassen. Der Entwicklungszweig 0.7.10–0.7.12 ergänzt [Buchverwaltung, Eröffnungsberater und die erweiterte Syzygy-Anzeige](docs/opening-and-endgame.md).
- UCI-Optionen werden dynamisch erkannt, validiert und lokal pro Engine gespeichert. Profile, Ressourcenwerte und Einstellungen bleiben im Benutzerprofil; Engines laufen als getrennte Prozesse ohne Shell.
- Ein andockbarer Variantenbaum zeigt alle Fortsetzungen, hält die Hauptvariante bündig und erlaubt Stellungsauswahl sowie das Umordnen von Varianten per Drag-and-drop. Undo erhält vorhandene Fortsetzungen; Redo folgt der Hauptvariante. Autosave stellt den gesamten Spielbaum und ausgewählten Knoten wieder her. Eine verschiebbare Werkzeugleiste bietet Neue Partie, Undo, Redo und Brett drehen; Fenster-, Dock- und Brettfarb-Einstellungen werden lokal gespeichert. Der Qt-freie PGN-Kern verarbeitet einzelne Partien mit legalen SAN-Zügen, Tags, Kommentaren, NAGs, verschachtelten Varianten und Chess960-Variantentags; ein PGN-Dateidialog folgt später.
- DualView für lokale Partien zeigt dieselbe Position gleichzeitig aus Weiß- und Schwarzsicht. Der aktive Spieler zieht auf seinem Brett; Züge, Navigation und Rücknahmen bleiben synchron. Linke und rechte Seitenleisten werden temporär ausgeblendet und danach wiederhergestellt.
- Chess960-Engines werden nur verwendet, wenn sie im UCI-Handshake eine boolesche `UCI_Chess960`-Option melden. Rochadezüge werden positionsabhängig in König-zu-Turm-UCI-Notation kodiert; Engines ohne Unterstützung erhalten keine irreführenden Standardzüge.
- Ein eigener skalierbarer SVG-Figurensatz sowie helle und dunkle Brettfarbsätze sind enthalten. Das Anwendungsdesign (System/Hell/Dunkel) und die Sprache (System/English/Deutsch) lassen sich zur Laufzeit umstellen und werden lokal gespeichert. `--version` gibt die Programmversion aus.
- Das Menü „Hilfe“ zeigt die Versionsnummer und den Lizenzhinweis. Bei einer Quellcodeinstallation prüft „Nach Aktualisierungen suchen…“ den neuesten stabilen GitHub-Release-Tag. Nach Bestätigung wird der Quellcode lokal gebaut und unter `~/.local` installiert. Dafür werden Git, CMake, Ninja und die C++-/Qt-Entwicklungsabhängigkeiten benötigt.

## Veröffentlicht und geprüft

0.7.3 bündelt die responsive Engine-Seitenleiste, korrigierte deutsche Menübezeichnungen und den grafischen Stellungseditor. Der Editor übernimmt nur strukturell gültige FEN-Stellungen. Prüfergebnisse und bekannte Grenzen stehen in [docs/development/STATUS.md](docs/development/STATUS.md).

Das [Benutzerhandbuch DE/EN](docs/user-guide/index.md) beschreibt Spiel, Tastaturbedienung, Analyse und lokale Partiensammlungen. [Entwicklungsstand](docs/development/STATUS.md) und [Linux-Paketbau](docs/linux-packaging.md) führen den aktuellen Prüfstand und die Distributionsformate auf.

## Voraussetzungen

Linux, ein C++23-fähiger Compiler, CMake ab 3.25, Ninja und Qt 6 Widgets, Qt SVG, Qt Concurrent, Qt Network und Qt Multimedia ab 6.2 sowie Qt Linguist (`lrelease`) für die Übersetzungen. Für die automatisierten GUI-Tests wird zusätzlich Qt Test benötigt. Python 3, eine lokal installierte Stockfish-Engine und python-chess sind optionale Testabhängigkeiten für unabhängige Zug- und SAN-Vergleiche; sie sind für die Anwendung nicht erforderlich. Für den Build werden SQLite 3.35 oder neuer (`libsqlite3-dev`), OpenSSL 3 (`libssl-dev`), pkg-config und libzip 1.7+ (`libzip-dev`) benötigt. ZelyraChess 0.6.4 enthält versionierte Datenbankschemata, Backup/Restore, PGN-Import und -Export, Metadaten- und Stellungssuche sowie gespeicherte Engine-Analysen als Qt-freie APIs. Die Oberfläche bietet Datenbankauswahl und Batchanalyse; ein vollständiger GUI-Datenbankbrowser ist noch nicht integriert.

Aktualisierst du eine bestehende Quellcodeinstallation auf 1.3.6 oder neuer, installiere bei fehlendem Qt Multimedia zuerst `qt6-multimedia-dev` und starte dann das Update erneut. [Update-Anleitung](docs/releases/v1.3.6.md#quellcode-update-auf-debian-und-ubuntu)

Unter Debian und Ubuntu prüft das Bootstrap-Skript die benötigten Entwicklungspakete:

```sh
./scripts/bootstrap-debian.sh --check
```

Unter **Datei → Einstellungen… → Spielsignale** lassen sich Zug-, Schlag-, Schach- und Mattgeräusche aktivieren, in der Lautstärke einstellen und einzeln anhören. Neue Profile starten stumm.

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

Im Build-Verzeichnis muss `translations/zelyrachess_de.qm` neben dem Programm im Unterordner `translations` bleiben. Optional kann der gebaute Release-Stand ohne Administratorrechte für den eigenen Benutzer installiert werden:

```sh
./scripts/install.sh               # installiert standardmäßig nach ~/.local
# Alternativ: ./scripts/install.sh /pfad/zum/praefix
```

Das Skript installiert Programm, Desktop-Eintrag, Icon, Übersetzung und Lizenzhinweise unter dem gewählten Präfix. Damit der Desktop-Eintrag das Programm findet, muss dessen `bin`-Verzeichnis im `PATH` der Desktop-Sitzung liegen. Für diesen Installationsweg müssen die Qt-Laufzeitbibliotheken auf dem Zielsystem vorhanden sein. Vorgebaute Pakete findest du im Abschnitt [Herunterladen und installieren](#herunterladen-und-installieren).

## Qualitätsstand

Die Tests umfassen Referenz-Perftwerte, Sonderzüge, Parser-Mutationen, mehrere UCI-Fake-Engines, GUI-Integration und, falls Stockfish/Python verfügbar sind, unabhängige Zugvergleiche. Der Release-Build führt `perft_deep` bis Startstellung Tiefe 5 aus. X11-, isolierte Weston-Wayland- und gezielte GUI-ASan/UBSan-Ergebnisse sowie ihre Einschränkungen stehen in [STATUS.md](docs/development/STATUS.md). Optionale Differentialtests werden ohne ihre Abhängigkeiten nicht registriert.

Die vollständige Schachregelkonformität, die Erreichbarkeit importierter Stellungen, reales Wayland-/X11-Verhalten und sämtliche Roadmap-Gates sind noch nicht nachgewiesen. Testbefehle und Grenzen stehen in [TESTING.md](TESTING.md), tatsächliche Ergebnisse in [STATUS.md](docs/development/STATUS.md).

## Mitwirken und Dokumentation

[Benutzerhandbuch: Mehrere Engines analysieren](docs/user-guide/analysis.md) · [Mitwirken](CONTRIBUTING.md) · [Architektur](ARCHITECTURE.md) · [Roadmap](ROADMAP.md) · [Datenbankarchitektur](docs/DATABASE_ARCHITECTURE.md) · [Datenquellen & Lizenzen](docs/DATA_SOURCES.md) · [Paketformat](docs/PACKAGE_FORMAT.md) · [Tests](TESTING.md) · [Sicherheit](SECURITY.md) · [Drittanbieter-Lizenzen](THIRD_PARTY_LICENSES.md)

## Entwicklung freiwillig unterstützen

ZelyraChess ist und bleibt kostenlos und quelloffen unter GPL-3.0-or-later. Wer möchte, kann die Entwicklung freiwillig über [PayPal.Me](https://paypal.me/siedelmann) unterstützen. Die Unterstützung erfolgt ohne Gegenleistung und ist keine steuerlich abzugsfähige gemeinnützige Spende. Alle Programmfunktionen bleiben unabhängig davon verfügbar.

Die Desktop-App öffnet PayPal ausschließlich nach einer ausdrücklichen Auswahl durch dich im Standardbrowser. Es gibt keine PayPal-SDK- oder Zahlungs-API-Integration, keine Verarbeitung oder Speicherung von Zahlungsdaten, keine Telemetrie und keine automatische Verbindung zu PayPal. Der Link wird zentral über `ZELYRACHESS_PAYPAL_ME_URL` konfiguriert; Distributionen und Forks können ihn beim Konfigurieren ändern oder mit `-DZELYRACHESS_PAYPAL_ME_URL=` vollständig deaktivieren.

Weitere Informationen: <https://zelyra.eu/donations>.

ZelyraChess steht unter der [GNU General Public License, Version 3 oder einer späteren Version nach Wahl](LICENSE) (**GPL-3.0-or-later**). Diese Lizenz gilt für unsere selbst entwickelten Programmteile und Grafiken. Eingebundene Drittkomponenten und externe Daten behalten ihre jeweils dokumentierten Lizenzen; siehe das Lizenzinventar.
