# ZelyraChess 0.4.1

**Die erste Foundation-Version einer nativen, offline nutzbaren Schachanwendung für Linux.**

ZelyraChess verbindet ein Qt-6-Desktopfenster mit einem von der Oberfläche unabhängigen C++-Schachkern. Version 0.4.1 ergänzt einen navigierbaren Variantenbaum mit Undo/Redo, Umordnung der Hauptvariante per Drag-and-drop sowie vollständiger Wiederherstellung gespeicherter Varianten. Der Qt-freie PGN-Kern liest einzelne Standardpartien samt legalen Zügen, Kommentaren, NAGs und rekursiven Varianten ein und erhält diese semantisch. Die [Roadmap](ROADMAP.md) beschreibt die langfristigen Ziele und der [Entwicklungsstand](docs/development/STATUS.md) nennt offene Arbeiten.

## Was heute funktioniert

- Lokale Partie auf einem skalierbaren Brett: Figuren und Zielfeld anklicken oder per Drag-and-drop (mit visueller Vorschau) ziehen; mit Pfeiltasten, Leertaste und Escape spielen, Umwandlungsfigur auswählen, Brett drehen und Züge zurücknehmen oder wiederholen.
- Brettkoordinaten, die Markierung des letzten Zuges und die Hervorhebung des im Schach stehenden Königs unterstützen die Orientierung; beendete Partien sperren weitere Eingaben auf dem Brett.
- Standardzüge einschließlich Rochade, En passant und Bauernumwandlung. Der Kern erkennt Schach, Matt, Patt, unzureichendes Material sowie nachweisbare tote Stellungen (blockierte König-und-Bauern-Barrieren und kleine vollständig erschöpfte Zustandsräume).
- Remisanspruch bei dreifacher Stellungswiederholung oder nach 50 Zügen, auch mit angekündigtem legalem Zug (mit Matt-Vorrang). Fünffache Wiederholung und die 75-Züge-Regel werden automatisch erkannt.
- Remisvereinbarung wird in einer lokalen Partie nach ausdrücklicher Bestätigung eingetragen; Aufgabe beendet die Partie gegen Mensch oder Engine. Bei Engine-Partien wird kein UCI-Remisangebot als angenommen ausgegeben, weil UCI dafür keine verlässliche Standardantwort bereitstellt.
- Automatische Partiewiederherstellung: Laufende Partien werden atomar als versionierte Sitzungsdatei (`ZELYRA_SESSION_V2`) gesichert und nach einem unerwarteten Abbruch beim nächsten Start zur Wiederherstellung angeboten; V1-Sitzungen bleiben lesbar. V2 speichert auch vereinbartes Remis und Aufgabe; Laden und Speichern erfolgen im Hintergrund; beschädigte oder nicht lesbare Sicherungen bleiben erhalten.
- Installierte UCI-Engines werden erkannt; eigene Engines lassen sich auswählen und als lokale Profile mit getrennten Startargumenten speichern. Standardoptionen wie Threads, Hash und MultiPV werden nur gesetzt, wenn die Engine sie selbst im UCI-Handshake anbietet.
- Engine-Analyse kann als Tiefensuche oder fortlaufend laufen und lässt sich stoppen. Bewertung wird aus Weißsicht angezeigt (Centipawn- und Mattwerte samt Grenzen), Hauptvarianten werden legal geprüft und in SAN dargestellt. Der begrenzte Engine-Log bleibt verfügbar; alte Ergebnisse nach einem Stellungswechsel werden verworfen. Ein gefundener Zug wird angezeigt, aber nicht automatisch gespielt.
- Neue Engine-Partien lassen sich nach der Auswahl einer verfügbaren UCI-Engine starten. Wähle Weiß, Schwarz oder eine zufällige Seite. Die Engine berechnet ihre Antwort in einem separaten Prozess; der Zug wird erneut gegen die unveränderte Partie und das Regelwerk geprüft. Bei Engine-Fehlern wird die Eingabe wieder freigegeben und die Partie in den lokalen Modus zurückgesetzt.
- Engine-gegen-Engine-Partien starten zwei getrennte UCI-Prozesse und verwenden sie streng abwechselnd. Züge werden an der gesicherten Stellung legal geprüft; veraltete oder ungültige Antworten werden nicht übernommen. Ein Stopp beendet die Suche kontrolliert. Beide Engines erhalten dieselbe FEN, vollständige Zugfolge und bei aktivierter Uhr die passenden Zeitdaten.
- Engine-Partien werden nach jedem Zug mit dem bestehenden atomaren Recovery-Mechanismus gesichert. Eine wiederhergestellte Partie öffnet lokal und pausiert; ausführbare Engine-Programme werden nach einem Neustart nie automatisch gestartet. Vor dem Fortsetzen müssen beide Programme erneut ausgewählt werden.
- Zeitkontrollen: 3+2 und 5+3 Fischer, 10 Minuten Fischer, 90/40 mit 30 Minuten Zusatzzeit sowie 5 Minuten mit 2 Sekunden Bronstein-Verzögerung. Beide Uhren verwenden monotone Zeit; Flagfall sperrt das Brett und stoppt die Suche. Das gewählte Preset wird lokal gespeichert. Uhrenstände werden mit Undo/Redo zurückgesetzt; bei Partiewiederherstellung startet die Uhr neu und weist darauf hin.
- Engine-Spielstärkeprofile verwenden dynamisch angekündigte `Skill Level`, `UCI_Elo` und `UCI_LimitStrength`-Optionen. Profilstufen sind relativ zum Wertebereich der konkreten Engine und stellen keine FIDE-Elo-Angabe dar. Profile werden pro Engine lokal gespeichert.
- Optionales Pondering nutzt eine legale Engine-Vorhersage, sofern die Engine die UCI-Option `Ponder` anbietet. Bei passender menschlicher Antwort verwendet ZelyraChess `ponderhit`; bei abweichendem Zug wird die Spekulation gestoppt und auf der aktuellen Stellung neu gesucht.
- UCI-Optionen werden dynamisch erkannt, validiert und lokal pro Engine gespeichert. Profile, Ressourcenwerte und Einstellungen bleiben im Benutzerprofil; Engines laufen als getrennte Prozesse ohne Shell.
- Ein andockbarer, verschachtelter Variantenbaum zeigt alle Fortsetzungen und erlaubt Stellungsauswahl sowie das Umordnen von Varianten per Drag-and-drop. Undo erhält vorhandene Fortsetzungen; Redo folgt der Hauptvariante. Autosave stellt den gesamten Spielbaum und ausgewählten Knoten wieder her. Eine verschiebbare Werkzeugleiste bietet Neue Partie, Undo, Redo und Brett drehen; Fenster-, Dock- und Brettfarb-Einstellungen werden lokal gespeichert. FEN-Import/-Export und SAN/UCI-Notation sind Kernschnittstellen. Der Qt-freie PGN-Kern verarbeitet einzelne Partien mit legalen SAN-Zügen, Tags, Kommentaren, NAGs und verschachtelten Varianten; ein PGN-Dateidialog folgt später.
- Ein eigener skalierbarer SVG-Figurensatz sowie helle und dunkle Brettfarbsätze sind enthalten. Das Anwendungsdesign (System/Hell/Dunkel) und die Sprache (System/English/Deutsch) lassen sich zur Laufzeit umstellen und werden lokal gespeichert. `--version` gibt die Programmversion aus.

**Noch nicht vorhanden:** Turnierplaner und parallele Engine-Partien, Mehrzeilen-MultiPV, PGN-Dateiverwaltung in der GUI, Datenbank, vollständige FIDE-5.2.2-Erkennung beliebiger komplexer Festungen, Chess960 und Distributionspakete (DEB/AppImage/Flatpak). Uhrstände werden bei Absturz-Wiederherstellung noch nicht gespeichert. Vor einer neuen Partie oder dem Schließen fragt ZelyraChess nach, wenn ein nicht gespeicherter Verlauf verworfen würde.

## Voraussetzungen

Linux, ein C++23-fähiger Compiler, CMake ab 3.25, Ninja und Qt 6 Widgets und Qt SVG ab 6.2 sowie Qt Linguist (`lrelease`) für die Übersetzungen. Für die automatisierten GUI-Tests wird zusätzlich Qt Test benötigt. Python 3, eine lokal installierte Stockfish-Engine und python-chess sind optionale Testabhängigkeiten für unabhängige Zug- und SAN-Vergleiche; sie sind für die Anwendung nicht erforderlich. SQLite ist derzeit noch nicht eingebunden.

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
cmake --p