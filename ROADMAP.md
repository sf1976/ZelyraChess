# ZelyraChess – Master-Roadmap 0.1 bis 5.0

**Verbindlich:** Produkt- und Entwicklungsziele. Der Projektname lautet ZelyraChess. **Legende:** `[x]` verifiziert abgeschlossen · `[~]` teilweise umgesetzt und konkret in die Roadmap 2.7–5.0 übernommen · `[ ]` geplant ab v2.8. Der tatsächliche Stand steht in [STATUS.md](docs/development/STATUS.md) (aktuell **[v2.7.0](docs/releases/v2.7.0.md)**). **Lizenz:** GPL-3.0-or-later. **Plattform:** Linux First (Plattformports ab 3.7). **Stack:** C++23, Qt 6 Widgets, CMake/Ninja, SQLite, versionierte SQL-Dateien, UCI. Versionsnummern und Leistungsgrenzen sind Zielwerte.

## 1. Produktmission

ZelyraChess soll eine native, offline nutzbare professionelle Schachplattform werden, die Shredder in nachprüfbaren Kernworkflows übertrifft und langfristig mit Fritz und ChessBase konkurriert. Kein Kontozwang, keine verpflichtende Cloud, kein Electron. Spielstärke der eingebundenen Engine ist nicht mit Qualität der GUI gleichzusetzen.

Zielgruppen: Anfänger, Vereinsspieler, Trainer, Turnierspieler, Datenbanknutzer und Engine-Entwickler. Priorität: korrekte Schachlogik, zuverlässige Bedienung, reproduzierbare Analyse, Datenintegrität, Geschwindigkeit, Erweiterbarkeit.

## 2. Verbindliche Architektur

- `core/chess`: Qt-unabhängige Regeln, Position, Zug, Hashing, Varianten; keine GUI-Abhängigkeit.
- `core/game`: Variantenbaum, Partieereignisse, Zeitkontrolle, Ergebnis und Remisansprüche.
- `engine`: asynchrone Prozessadapter, UCI-Zustandsautomat, dynamische Optionen, Ressourcenbudget.
- `analysis`: Auftragsplanung, Bewertungstypen, Cache, Provenienz und Abbruch.
- `database`: Repository-Schnittstellen, SQLite, SQL-Schema und SQL-Upgrades; Transaktionen, Backups, Suchindizes.
- `opening`, `tablebase`, `tournament`, `training`, `statistics`: fachlich getrennte Dienste.
- `ui`: Qt-Widgets, Dock-Panels, Aktionen, Arbeitsbereiche, Übersetzungen; keine blockierende Arbeit im GUI-Thread.
- `network`, `plugins`, `integrations`: optionale, isolierbare Adapter; keine Pflichtabhängigkeit des Offline-Kerns.
- `tests`: Unit-, Integrations-, Perft-, GUI-, Fuzz-, Regression- und Performance-Tests.

Abhängigkeiten zeigen vom UI und den Adaptern zu fachlichen Schnittstellen, nicht umgekehrt. Keine zyklischen Modulabhängigkeiten. Verwende RAII, typsichere IDs, monotone Zeitmessung und explizite Fehlerzustände. Versioniere Datenformate und Schnittstellen. Dokumentiere Entscheidungen als ADR.

## 3. Entwicklungsphasen

Jede Phase ist zunächst **geplant**. Ein Release ist erst nach bestandenem Gate abgeschlossen. Unterversionen sind eigenständige Arbeitspakete; bei Bedarf Patch-Releases für Fehlerkorrekturen.

Für alle neu konkretisierten 1.3–3.0-Pakete gilt: Das zugehörige Issue benennt Benutzerablauf, Abhängigkeit, Priorität, automatisierte Unit-/Integrations-/GUI-/Datenfixtures, Performancefall (falls relevant), Abbruch-/Fehlerverhalten und Abschlussartefakt. Ein Punkt bleibt offen, bis diese Kriterien im Status mit nachvollziehbarem CI-/Testnachweis geschlossen sind.

Die verbindliche Mindest-Featureliste und ihre Zuordnung stehen in [FEATURE_ROADMAP.md](docs/FEATURE_ROADMAP.md); der erweiterte Zielkatalog mit KI, Varianten, Onlinefunktionen, Hardware, Wissenschaft und Automatisierung in [ADVANCED_FEATURE_ROADMAP.md](docs/ADVANCED_FEATURE_ROADMAP.md). Beide Dokumente sind bis 3.0 Teil dieser Roadmap. Ziele gelten erst nach Integration und Verifikation als umgesetzt.

### 0.1 – Foundation

**Abhängigkeiten:** Keine.

- [x] 0.1.0 Repository, AGENTS.md, CMake-Presets, Debian-Bootstrap, CI und Lizenzinventar (Grundlagen lokal und in GitHub Actions verifiziert; externe Distributions-/Drittanbieter-Lizenzprüfungen bleiben ein fortlaufendes Release-Thema)
- [x] 0.1.1 Position, Zugtypen, legale Zugerzeugung, Rochade, en passant und Umwandlung (Perft-Referenzen, Sonderzug- und Engine-Differentialtests verifiziert; zusätzliche Langzeit-Fuzzingläufe sind in den Post-3.0-Kontrollen gebündelt)
- [x] 0.1.2 FEN, SAN, UCI-Notation, Undo/Redo und Remisregeln (validierende Parser, Anspruchs- und automatische Remisfälle, versionierte Sitzungswiederherstellung und Tests vorhanden; allgemeine FIDE-5.2.2-Festungen bleiben als bekannte Regelgrenze dokumentiert)
- [x] 0.1.3 Qt-Hauptfenster, skalierbares SVG-Brett, Drag-and-drop, Tastatur, Themes und Übersetzungsgrundlagen (interaktive Tests unter Offscreen/X11/Weston-Wayland; reale Desktop-, Screenreader- und visuelle HiDPI-Prüfungen folgen im 1.0-/Post-3.0-Qualitätsaudit)
- [x] 0.1.4 Perft, Parser-Fuzzing, Sanitizer und DE/EN-Übersetzungsgrundlagen (Release-Gates und Remote-CI verifiziert; längere Fuzzingkampagnen sind im Post-3.0-Kontrollpaket vorgesehen)

**Release-Gate (erfüllt):** Startposition Perft Tiefe 1–5 und Kiwipete/Spezialstellungen bestanden; illegale Züge werden abgewiesen; Build und GUI-Smoke unter Linux sowie Debug/Release/Core-ASan/UBSan/X11/Weston-Wayland verifiziert. GitHub Actions Run [50474112213](https://github.com/sf1976/ZelyraChess/actions/runs/50474112213) bestand alle Prüfjobs. Reale Desktop-/Screenreader-/HiDPI-Prüfung ist eine ausgewiesene externe Qualitätsaufgabe, kein offener Foundation-Implementierungspunkt.

### 0.2 – Engine Integration

**Abhängigkeiten:** 0.1.

- [x] 0.2.0 UCI-Handshake, readyok, bestmove, Prozesszustände und Timeouts (Prozessadapter, getrennte Argumente, Fake-Engine-Fehlerfälle und echte Stockfish-/GNU-Chess-GUI-Smokes verifiziert; Debug/Release/Sanitizer/Wayland/Fuzz GitHub Actions erfolgreich)
- [x] 0.2.1 Engine-Erkennung, Profile, dynamische Optionen, Threads/Hash/MultiPV (bekannte Binaries, lokale Profile/Argumente, fünf dynamische Optionstypen, Ressourcenwerte und UCI-Metadatenvalidierung lokal und auf GitHub getestet)
- [x] 0.2.2 Live-Analyse, Bewertungsanzeige, Engine-Log (Tiefen- und Endlossuche; begrenzter UCI-Info-Parser; Weißperspektive für Centipawn/Matt samt Bounds; legale PV-Konvertierung zu SAN; Parser-/GUI-Tests und echte Engine-Smokes erfolgreich)
- [x] 0.2.3 Abbruch, Neustart, Ressourcenlimits, veraltete Antworten verwerfen (Stop, Positionswechsel-Abbruch, Suchgenerationen und kontrollierter Enginewechsel implementiert; GUI-Fake-Tests erfolgreich)

**Release-Gate (erfüllt):** Stockfish und GNU Chess GUI-Smokes lokal bestanden; Fake-Engine-Tests für Hänger, Absturz, fehlerhafte Ausgaben, Stop und Shutdown; lokaler Release-Testlauf 18/18; GitHub Actions Run `49887906701` (Debug, Release, Sanitizer, Weston-Wayland, Fuzz und Publish) erfolgreich. GitHub Release [v0.2.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.2.0) veröffentlicht.

### 0.3 – Playing Studio

**Abhängigkeiten:** 0.2.

- [x] 0.3.0 Mensch/Mensch und Mensch/Engine, Seitenwahl, Neustart (implementiert, verifiziert und veröffentlicht als [v0.3.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.0))
- [x] 0.3.1 Fischer-, Bronstein- und klassische Zeitkontrollen, Zeitüberschreitung (lokal und auf GitHub verifiziert; veröffentlicht als [v0.3.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.1))
- [x] 0.3.2 Spielstärkeprofile, Pondering, Remisangebot, Aufgabe (GitHub Actions Run `49906005869` vollständig erfolgreich; veröffentlicht als [v0.3.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.2))
- [x] 0.3.3 Engine/Engine, Autosave, Sitzungswiederherstellung (lokale und GitHub-Gates bestanden; veröffentlicht als [v0.3.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.3), Actions Run `49915528443`)

**Release-Gate:** Vollständige Partien in allen Modi; deterministische Uhrentests; korrekte Ergebnisse bei Zeitablauf und Remis; Wiederherstellung nach Prozessabbruch.

### 0.4 – Game Studio

**Abhängigkeiten:** 0.3.

- [x] 0.4.0 PGN-Parser und Export mit Tags, Kommentaren, NAGs und RAV (lokal und auf GitHub verifiziert; veröffentlicht als [v0.4.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.0), Actions Run `49920778801`)
- [x] 0.4.1 Variantenbaum, Drag-and-drop von Varianten, Undo/Redo (lokale Release-Gates und GitHub Actions Run `49927932672` erfolgreich; veröffentlicht als [v0.4.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.1))
- [x] 0.4.2 Stellungseditor, FEN-Zwischenablage, Partietabs (Debug/Release/Perft/Sanitizer, X11/Wayland und GitHub Actions Run `49932995212` erfolgreich; veröffentlicht als [v0.4.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.2))
- [x] 0.4.3 Chess960 inklusive Rochade, PGN-Variantentags und UCI_Chess960 (lokale Debug/Release/Perft/Sanitizer-, Fuzz-, X11- und Wayland-Gates sowie GitHub Actions Run `49960281748` erfolgreich; veröffentlicht als [v0.4.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.3))

**Release-Gate:** Semantischer PGN-Roundtrip mit verschachtelten Varianten; beschädigte Dateien liefern verständliche Fehler; Chess960-Spezialtests.

### 0.5 – Analysis Studio

**Abhängigkeiten:** 0.4.

- [x] 0.5.0 MultiPV, mehrere Engines, klickbare Hauptvarianten (lokale Debug/Release/Perft/GUI-ASan/UBSan-, X11- und Wayland-Gates sowie GitHub Actions Run `49968047823` erfolgreich; veröffentlicht als [v0.5.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.0))
- [x] 0.5.1 Bewertungsgraph, WDL, Mattwerte, eindeutige Weißperspektive (lokale Debug/Release/Perft/ASan/UBSan/Fuzz/X11/Wayland-Gates sowie GitHub Actions Run `49974150933` erfolgreich; veröffentlicht als [v0.5.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.1))
- [x] 0.5.2 Vollpartieanalyse, kritische Stellungen, Fehlerklassifikation (**veröffentlicht** als [v0.5.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.2); Actions Run [49984008049](https://github.com/sf1976/ZelyraChess/actions/runs/49984008049) erfolgreich)
- [x] 0.5.3 persistente Analysewarteschlange, Pause/Abbruch/Fortsetzung (**veröffentlicht** als [v0.5.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.3); Actions Run [49989635570](https://github.com/sf1976/ZelyraChess/actions/runs/49989635570) erfolgreich)
- [x] 0.5.4 Cache mit Engine-Binary/Netz/Optionen/Position/Suchbudget und Provenienz (lokale Debug/Release/Perft/Core- und Engine-Manager-ASan/UBSan/Fuzz/X11/Wayland-Gates sowie GitHub Actions Run `49997438937` erfolgreich; veröffentlicht als [v0.5.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.4))

**Release-Gate:** Keine veralteten Analyseergebnisse nach Stellungswechsel; Mattwerte korrekt; reproduzierbare Auftragsmetadaten; Abbruch ohne Datenverlust.

### 0.6 – Database Studio

**Abhängigkeiten:** 0.4, 0.5.

- [x] 0.6.0 SQL-Schema, Schema-Versionen, Backup/Restore, atomare Upgrades (Debug 22/22, Release/Perft 23/23, Core-ASan/UBSan 14/14; GitHub Actions Run `50002748371`; veröffentlicht als [v0.6.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.0))
- [x] 0.6.1 Streaming-PGN-Import, Batch-Transaktionen, Fehlerprotokoll, Dubletten (lokal und GitHub Actions Run `50009223789` verifiziert; veröffentlicht als [v0.6.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.1); 10k synthetische Spiele: 5 Release-Läufe, median 6.581,70 Partien/s; noch kein 100k/1M/10M-Roadmap-Benchmark)
- [x] 0.6.2 Filter nach Spielern, Elo, ECO, Datum, Ergebnis und Turnier plus gemeldete GUI-Korrekturen (lokal und GitHub Actions Run `50013675536` verifiziert; veröffentlicht als [v0.6.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.2); Abfragepläne auf 100k geprüft, keine Latenzmessung)
- [x] 0.6.3 Stellungssuche mit Kollisionsprüfung, Material- und Mustersuche (lokale Debug/Release/Perft/ASan/UBSan-/Wayland-Gates und GitHub Actions Run [`50020134116`](https://github.com/sf1976/ZelyraChess/actions/runs/50020134116) bestanden; veröffentlicht als [v0.6.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.3))
- [x] 0.6.4 Mehrere Datenbanken, gespeicherte Filter, Export und Batch-Analyse (Debug/Release, relevante Datenbanktests, Core-/GUI-Sanitizer, Fuzzing und Wayland in GitHub Actions Run [`50162384901`](https://github.com/sf1976/ZelyraChess/actions/runs/50162384901) bestanden; veröffentlicht als [v0.6.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.4). Explorative Suchmessungen sind dokumentiert, aber wegen Referenzhardware/Last nicht als Leistungsnachweis gewertet; abschließende Hardware- und Performancekontrollen stehen unter Post-3.0.)
- [x] 0.6.5 Open Chess Database & Package Management – Kernversion veröffentlicht als [v0.6.5](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.5), Actions Run [50447465091](https://github.com/sf1976/ZelyraChess/actions/runs/50447465091) erfolgreich. Quellenregister, Lizenzanzeige, signiertes Paketformat, Offlineinstallation, optionale Kataloge, geprüfter Download, Versionierung und Rollback sind implementiert. Die noch fehlenden Erstanbieter-Pakete und der öffentliche Katalog sind als Folgepaket 0.7.10 eingeplant; [Datenbank-Roadmap](docs/DATABASE_ROADMAP.md).

**Release-Gate:** Build und relevante Funktionstests; Abbruch und Wiederanlauf; keine stillen Datenverluste; Treffer gegen Referenzsuche prüfen. Formale Performance- und Hardwarevergleiche sind kein Gate dieses Releases und werden unter Post-3.0 kontrolliert nachgeholt.

Die verbindliche Datenbank- und Paketmanager-Erweiterung mit Zielen bis 100 Millionen Partien steht in [docs/DATABASE_ROADMAP.md](docs/DATABASE_ROADMAP.md). Paketgrößen und Leistungswerte darin sind Ziele, keine Behauptungen über den heutigen Stand.

### 0.7 – Opening & Endgame

**Abhängigkeiten:** 0.6.

- [x] 0.7.0 ECO-Klassifikation und Transpositionen (lokale Debug/Release/Sanitizer/GUI-Gates und GitHub Actions Run [50466800294](https://github.com/sf1976/ZelyraChess/actions/runs/50466800294) bestanden; veröffentlicht als [v0.7.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.0))
- [x] 0.7.1 Eröffnungsbaum, Polyglot lesen/schreiben, Statistiken (PR [#13](https://github.com/sf1976/ZelyraChess/pull/13); Release [v0.7.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.1); Release-CI [50475365440](https://github.com/sf1976/ZelyraChess/actions/runs/50475365440) mit Debug, Release, Sanitizer, Fuzzing, GUI-ASan/UBSan und Wayland bestanden; Details im [Arbeitspaket](docs/development/issues/0.7.1.md))
- [x] 0.7.2 Repertoires, Lückenanalyse, Gegnervorbereitung (Release [v0.7.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.2); Release-CI [50489983930](https://github.com/sf1976/ZelyraChess/actions/runs/50489983930) mit Debug, Release, Sanitizer, Fuzzing und Publish bestanden; Details im [Arbeitspaket](docs/development/issues/0.7.2.md))
- [x] 0.7.3 Responsive Engine-Seitenleiste, fehlende Menüübersetzungen und grafischer Stellungseditor mit validierter FEN-Eingabe (Release [v0.7.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.3); GitHub Actions [50501547672](https://github.com/sf1976/ZelyraChess/actions/runs/50501547672) mit Debug, Release, Sanitizern, Fuzzing, Wayland und Publish bestanden)
- [x] 0.7.4 Syzygy lokal, WDL/DTZ, 50-/75-Züge-Kontext und optimale Züge ([Arbeitspaket](docs/development/issues/0.7.4.md); [ADR-0021](docs/architecture/decisions/ADR-0021-syzygy-probing.md); veröffentlicht als [v0.7.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.4), GitHub Actions [50506865976](https://github.com/sf1976/ZelyraChess/actions/runs/50506865976))
- [x] 0.7.5 Bedienung und Layout: Engine-Partien mit verstellbarer Zugpause, aktive Halbzugmarkierung und Pfeiltastennavigation, umgekehrt chronologische Zugliste mit SVG-Figurenglyphen bei verfügbarem Platz, zentriertes/responsives Brett beim Dock-Layoutwechsel, schließbare und wiederherstellbare Leisten, Hilfe-Link zum Online-Bereich, Ansicht-Menü für alle Leisten und einklappbare Analysegruppen ([Arbeitspaket](docs/development/issues/0.7.5.md); veröffentlicht als [v0.7.5](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.5); GitHub Actions [50523064962](https://github.com/sf1976/ZelyraChess/actions/runs/50523064962) bestanden); ergänzt: bestätigungspflichtiges öffentliches PGN-Teilen mit 32-KiB-Limit, asynchronem Qt-Network-Upload und Linkprüfung
- [x] 0.7.6 Update- und Engine-Seitenleisten-Verbesserungen, fehlerfreie Zugnotation und freiwillige PayPal.Me-Unterstützung ([Arbeitspaket](docs/development/issues/ZC-0.7.6-paypal-support.md); veröffentlicht als [Release v0.7.6](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.6); Release-CI [50533389030](https://github.com/sf1976/ZelyraChess/actions/runs/50533389030) mit Debug, Release, Sanitizern, Fuzzing und Publish bestanden)
- [x] 0.7.7 Premove gegen Engine, lokale Bibliothek geteilter Partien, automatische ECO/Eröffnungs-/Varianten-Tags samt Chess960-X-FEN, Bewertungsgraph-Zugmarkierungen, kompakter Partie-Setup-Dialog mit Spielernamen, sichtbare Schachuhr, robustes FEN-Einfügen und stabile Fensterleisten nach Minimieren/Wiederherstellen (PR [#26](https://github.com/sf1976/ZelyraChess/pull/26); [v0.7.7 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.7); Release-CI [50544300802](https://github.com/sf1976/ZelyraChess/actions/runs/50544300802) vollständig bestanden)
- [x] 0.7.8 Korrektur der Qt-Übersetzungskontexte; „Partie → Shared games…“ erscheint in Deutsch als „Geteilte Partien …“ ([Arbeitspaket](docs/development/issues/0.7.8.md); [PR #27](https://github.com/sf1976/ZelyraChess/pull/27); [v0.7.8](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.8), GitHub Actions [50548520004](https://github.com/sf1976/ZelyraChess/actions/runs/50548520004) bestanden)
- [x] 0.7.9 DualView für lokale Partien, einheitliche Feldmaße und Beschriftungen im Dialog „Neue Partie“ sowie überarbeitete Partie-Bewertungskurve ([Arbeitspaket](docs/development/issues/0.7.9.md); [PR #28](https://github.com/sf1976/ZelyraChess/pull/28); [v0.7.9](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.9); Release-CI [50554180376](https://github.com/sf1976/ZelyraChess/actions/runs/50554180376) mit Debug, Release, Sanitizern, Fuzzing, Wayland und Publish bestanden)
- [x] 0.7.10 Polyglot-Buchverwaltung in der GUI: laden, erstellen, bearbeiten, importieren/exportieren, bereinigen/optimieren und Partien übernehmen ([Arbeitspaket](docs/development/issues/0.7.10.md); integriert und mit Debug/Release verifiziert in v0.9.6)
- [x] 0.7.11 Eröffnungsberater mit Buchzugwahrscheinlichkeiten und W/D/L-Statistiken; optionale Onlinequelle nach API-/Lizenzprüfung ([Arbeitspaket](docs/development/issues/0.7.11.md); integriert und mit Debug/Release verifiziert in v0.9.6)
- [x] 0.7.12 Erweiterte Syzygy-Fortsetzungen mit WDL/DTZ, Zugkontext und legalen Zügen ([Arbeitspaket](docs/development/issues/0.7.12.md); integriert und mit Debug/Release verifiziert in v0.9.6)
- [x] 0.7.13 Offizieller Datenpaketkatalog, Publisher-Schlüsselverwaltung und erstes verteilbares CC0-Partienpaket; HTTPS-Installation und Offlinepfad ([Arbeitspaket](docs/development/issues/0.7.13.md), GitHub-Issue #16)


**Release-Gate 0.7.3:** Engine-Aktionen bleiben bei schmalen und breiten Dockgrößen lesbar; responsive Größenwechsel und deutsche/englische Beschriftungen bestehen GUI-Tests; der Editor setzt Figuren, passt FEN-Metadaten an und übernimmt nur strukturell gültige Stellungen; hell/dunkel GUI-Tests und Screenshots bestehen.

**Release-Gate 0.7.4:** Syzygy-WDL/DTZ und 50-Züge-Kontext werden gegen Referenzstellungen geprüft; fehlende, unvollständige und unlesbare Tablebases liefern einen verständlichen Zustand.

**Release-Gate 0.7.5:** Spieltempo lässt sich während Engine-Partien ändern und die Pausen verbrauchen keine Bedenkzeit; eine beendete Partie startet die Uhr nicht erneut und erlaubt das Verlassen des Match-Modus; ein Engine-Ausfall während der Zugpause setzt die lokale Partie samt Uhr fort; Zeitüberschreitungen und Remis durch fehlendes Mattmaterial werden im PGN-Ergebnis berücksichtigt. Zugliste zeigt die Hauptvariante neueste zuerst, markiert einzelne Halbzüge und Links/Rechts navigiert sicher im Variantenbaum; SVG-Figurenglyphen werden nur bei ausreichendem Platz gerendert; das Brett bleibt zentriert und skaliert beim Ändern der verfügbaren Fläche, ohne von Dockleisten überlagert zu werden; geschlossene Leisten sind über „Ansicht“ wiederherstellbar; Analysegruppen lassen sich einklappen und merken ihre Auswahl; „ZelyraChess im Internet“ öffnet den offiziellen Online-Bereich. „Partie teilen …“ verlangt eine öffentliche Upload-Bestätigung, sendet asynchron nur PGN in höchstens 32 KiB und behandelt 422/429/Netzwerk-/Antwortfehler; erlaubte Viewer-Links sind auf HTTPS/zelyra.eu begrenzt. Tests prüfen Sichtbarkeit, Tastaturbedienung, PGN-Baum, Anfrageformat/-größe und Antwortbehandlung. PGN-Kommentare und frei bearbeitbare Tags sind mangels Feldern im Game-Core weiterhin nicht Teil einer laufenden Partie.

**Release-Gate 0.7.6:** Lange Updatehinweise bleiben scrollbar und die Installationsaktion sichtbar; Engine-Aktionen passen sich der Scroll-Viewport-Breite an; der Engine-Analysebereich und der Multi-Engine-Variantenbaum haben auch bei langen Ausgaben keinen horizontalen Scrollbereich; Bewertung und Suchdaten stehen getrennt, vollständige Varianten bleiben per Tooltip zugänglich. Zugtext und Figurenglyphen werden nicht doppelt gezeichnet. Unterstützung öffnet PayPal.Me nur nach ausdrücklicher Auswahl; ungültige oder leere Build-URLs werden abgewiesen beziehungsweise deaktivieren die Funktion; DE/EN („Tiefe“), hell/dunkel sowie die Website-Informationen sind geprüft. Debug, Release, Sanitizer, Fuzzing und GUI-Tests bestehen.

**Release-Gate 0.7.7:** Premove wird erst nach Engineantwort gegen die resultierende Stellung legal aufgelöst; Spielerangaben überstehen Session-Recovery; lokal gespeicherte Share-Datensätze erhalten PGN und sichere Viewer-URL atomar und sind über die GUI verwaltbar; Eröffnungsanzeige und ECO/Opening/Variation-Tags stimmen mit dem Katalog überein; Chess960-X-FEN ist roundtripfähig; Bewertungsgraph markiert jeden vollen Zug; der Startdialog bietet kompakte Felder, Spielernamen und Zeitkontrolle ohne sichtbare Scrollleisten bei unterstützter Fenstergröße; aktive Uhr ist sichtbar; FEN-Clipboard-Prefixe funktionieren und Fehlermeldungen folgen der UI-Sprache; Minimieren/Wiederherstellen verändert keine Dock- oder Werkzeugleisten-Sichtbarkeit. Relevante Debug-/Release- und GUI-Tests bestehen.

**Release-Gate 0.7.8:** Der Menüeintrag „Geteilte Partien …“ wird nach expliziter deutscher Sprachauswahl und nach Sprachwechsel aus dem Englischen korrekt angezeigt. Die Regression prüft die tatsächliche QAction-Beschriftung gegen den kompilierten Qt-Katalog.

### 0.8 – Engine Laboratory

**Abhängigkeiten:** 0.3, 0.5, 0.7.

- [x] 0.8.0 Turnierplanung für Rundenturnier, Gauntlet, K.-o. und Schweizer System mit Desktop-Vorschau ([Arbeitspaket](docs/development/issues/0.8.0.md))
- [x] 0.8.1 Parallele Partien, CPU-/Adressraumbudget und gepaarte Eröffnungen ([Arbeitspaket](docs/development/issues/0.8.1.md))
- [x] 0.8.2 Persistente Turniere, Absturzregeln und konfigurierbare Adjudikation ([Arbeitspaket](docs/development/issues/0.8.2.md))
- [x] 0.8.3 Elo-Schätzung, Konfidenzintervall, LOS und sequenzieller SPRT mit dokumentierten Annahmen ([Arbeitspaket](docs/development/issues/0.8.3.md))
- [x] 0.8.4 PGN-/CSV-Berichte, Engine-Versionsvergleich und CECP-v2-Adapter für Standardschach ([Arbeitspaket](docs/development/issues/0.8.4.md))
- [x] 0.8.5 Turnierablauf mit Partienzahl, Farben, Eröffnungsdateien, Tabellen, Autosave und Wiederaufnahme; [Auto232-Machbarkeitsprüfung](docs/protocols/auto232-feasibility.md) ([Arbeitspaket](docs/development/issues/0.8.5.md))

**Release-Gate 0.8 (lokal erfüllt):** Turnier nach Abbruch ohne doppelte bestätigte Partien fortsetzen; Paarungen validieren; Statistik gegen Referenzdaten; CPU-/Adressraumbudget einhalten. In Debug und Release geprüft; [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) bestanden. Hardware-/Auto232-Prüfungen bleiben als Grenzen dokumentiert.

### 0.9 – Training Studio

**Abhängigkeiten:** 0.5, 0.7.

- [x] 0.9.0 Taktik- und Mattaufgaben, alternative korrekte Lösungen ([Arbeitspaket](docs/development/issues/0.9.0.md))
- [x] 0.9.1 Eröffnungs- und Endspieltraining, Wiederholungsplanung ([Arbeitspaket](docs/development/issues/0.9.1.md))
- [x] 0.9.2 Aufgaben aus eigenen Partien, Qualitätssicherung durch Engine ([Arbeitspaket](docs/development/issues/0.9.2.md))
- [x] 0.9.3 Spielerprofil, Fehler nach Phase, Zeitmanagement, Fortschritt ([Arbeitspaket](docs/development/issues/0.9.3.md))
- [x] 0.9.4 adaptive Trainingspläne, lokale Lernhistorie ([Arbeitspaket](docs/development/issues/0.9.4.md))
- [x] 0.9.5 Spieltrainer: Fehlerwarnung und bessere Züge optional anzeigen, automatische Engine-Stärkenanpassung und explizite Elo-Zielstufe ([Arbeitspaket](docs/development/issues/0.9.5.md))
- [x] 0.9.6 Vorgabetraining und simulierte menschliche Profile, nur mit dokumentierten Engine-Optionen und ohne zugesicherte Spielstärkegenauigkeit ([Arbeitspaket](docs/development/issues/0.9.6.md))
- [x] 0.9.7 Analyse-Seitenleiste als Register für Stellung/Partie/Engines; Engine-Menü in passende Untermenüs mit eindeutigen Tastenkürzeln; „Ziehe jetzt“ gilt bis zum Ausschalten für alle Folgezüge derselben Engine-Farbe; echte UCI-Restzeit statt vorgetäuschter Schwierigkeitsuhr; Flagfall mit Ende oder optionaler Fortsetzung ohne Uhr; automatische „Eigene Partien“-Datenbank; geteilte PGNs direkt laden; große Funktionsdialoge maximierbar machen ([Arbeitspaket](docs/development/issues/0.9.7.md); Debug CTest 52/52, Release CTest 53/53 und GitHub Actions Run [50572058138](https://github.com/sf1976/ZelyraChess/actions/runs/50572058138) bestanden; veröffentlicht als [v0.9.7](https://github.com/sf1976/ZelyraChess/releases/tag/v0.9.7); PR [#31](https://github.com/sf1976/ZelyraChess/pull/31) in `main` gemergt)
- [x] 0.9.8 mitgeliefertes Polyglot-Standardbuch aus gepinnten CC0-Eröffnungsreferenzen; automatische Buchauswahl; gebündelte Syzygy-WDL/DTZ-Dateien für drei und vier Figuren; eindeutige Datenlizenzen und Datei-Hashes ([Arbeitspaket](docs/development/issues/0.9.8.md); Debug 53/53, Release 54/54; GitHub Actions Runs [50580588719](https://github.com/sf1976/ZelyraChess/actions/runs/50580588719) und [50581466489](https://github.com/sf1976/ZelyraChess/actions/runs/50581466489) bestanden; veröffentlicht als [v0.9.8](https://github.com/sf1976/ZelyraChess/releases/tag/v0.9.8); PR [#32](https://github.com/sf1976/ZelyraChess/pull/32) in `main` gemergt)
- [x] 0.9.9 optionale größere Eröffnungs-/Syzygy-Datenpakete über einen projektkontrollierten GitHub-Release-Asset oder Webserver direkt aus der GUI herunterladen, Hashes prüfen, sicher installieren, pausieren/fortsetzen und entfernen; Release-Hosting erst nach vollständiger Datei- und Größenprüfung *(über den öffentlichen Online-Katalog `zelyra.eu/downloads/zelyrachess-library/` mit fortsetzbarem Byte-Range-Download, SHA-256-Prüfung, Syzygy-5-Figuren-Paket und CC0-Eröffnungsbüchern seit v1.3.5/v1.3.6 umgesetzt und im Einsatz).*

**Release-Gate 0.9 (lokal erfüllt):** Aufgabenlösungen sind legal und enginegeprüft; alternative Lösungen und gespeicherter Fortschritt sind getestet; interne Stärkestufen werden nicht als FIDE-Elo ausgegeben. Debug und Release geprüft; [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) bestanden. Reale Desktop-Abnahme steht aus. [Bedienung](docs/training-studio.md)

**Datenpaket-Gate 0.9.9:** Optionale Bestände werden getrennt von Git und der Standardinstallation gehostet. Downloads verwenden ausschließlich Projekt-kontrollierte HTTPS-Assets mit festem Größenlimit und geprüften SHA-256-Werten; Download und Installation sind abbrechbar, atomar und aus der Oberfläche bedienbar. Keine Installation allein anhand eines veränderlichen Verzeichnislistings.

### 1.0 – Professional Release

**Abhängigkeiten:** 0.1–0.9.

- [x] 1.0.0 Feature-Freeze, UX-Audit, Fehlerbehebung, Datenkompatibilität *(abgeschlossen mit v1.0–v2.7; laufende Qualitätssicherung und Migrationskompatibilität ab Schema v1).*
- [x] 1.0.1 Linux-Pakete, Desktop-Integration und reproduzierbare Build-Anleitung ([Arbeitspaket und lokale Paketprüfung](docs/development/issues/1.0.1.md))
- [x] 1.0.2 Benutzerhandbuch DE/EN, Barrierearmut, HiDPI, Wayland/X11 ([Arbeitspaket und GUI-Prüfung](docs/development/issues/1.0.2.md))
- [x] 1.0.3 Release-Candidate- und externe Testphase als laufenden Feedbackprozess berücksichtigen. Rückmeldungen fließen fortlaufend in Fehlerbehebung und Releases ein; daraus folgt keine zusätzliche Freigabe durch externe Tester.
- [x] 1.0.3.1 Sicherheits- und Lizenzprüfung als reguläre interne Release-Gates fortführen. Sie sind keine separate externe Freigabephase. *(Fortlaufend über `THIRD_PARTY_LICENSES.md`, `package-publication-check.yml`, ASan/UBSan & Fuzz-CI integriert).*
- [x] 1.0.4 Spielablauf-Restpunkte aus dem Funktionsaudit: zeitloses Spiel, Blitz-/Schnell-/Turnierpresets, explizites Unterbrechen/Fortsetzen und robuste Uhr-/Zugrücknahme-Konsistenz ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.4.md), [Bedienung DE/EN](docs/user-guide/game-clock.md))
- [x] 1.0.5 Vorgabepartien und Figuren-/Zugvorgaben; Zugvorschläge und Spieltrainer-Hilfen bleiben konfigurierbar ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.5.md), [Bedienung DE/EN](docs/user-guide/game-presets.md))
- [x] 1.0.6 EPD-Import/-Export und CSV-Export von Stellungstests ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.6.md), [Bedienung DE/EN](docs/user-guide/position-tests.md))

**Abschluss der Version 1.0:** Bereitstellung der Linux-Pakete und der DE/EN-Benutzerdokumentation. Die externe Testphase ist ein laufender Feedbackprozess und benötigt keine gesonderte Freigabe. Kontinuierliche Tests, Prüfung von Fehlerberichten und Fehlerbehebung gelten für alle Entwicklungsphasen und Releases. Sie sind ein dauerhafter Entwicklungsprozess und kein einmaliges 1.0-Release-Gate. Sicherheits- und Lizenzprüfungen bleiben normale interne Release-Gates. Bekannte Einschränkungen werden transparent dokumentiert.

### 1.1–1.4 – Professional Refinement

**Abhängigkeiten:** 1.0.

- [x] 1.1 Arbeitsbereiche, Tastaturbelegung, Mehrmonitor und Sitzungsprofile; Fachregister für Eröffnung, Endspiel und Training ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.1.md), [Bedienung DE/EN](docs/user-guide/workspaces.md), [Quellcode-Release 1.1.0](docs/releases/v1.1.0.md))
- [x] 1.2 Datenbank- und Importoptimierung, inkrementelle Indizes ([Stellungsindex, Import und Messstand](docs/development/issues/1.2.md); Schema v5 Warteschlange für ausstehende Stellungsindizes, blockweiser Import und gepaarte Messwerte in `PERFORMANCE.md` verifiziert).
- [x] 1.2 Lokale Datenbibliothek für Eröffnungsbücher, Tablebases und Partiensammlungen ([Bedienung](docs/local-data-library.md))
- [x] 1.2 Eigenes Variantenbrett und Ergebnisbalken im Eröffnungsberater, Lichess-Token im Desktop-Schlüsselbund und native Fenstersteuerung für Anwendungsdialoge ([Arbeitspaket](docs/development/issues/1.2-opening-advisor.md), [Quellcode-Release 1.2.0](docs/releases/v1.2.0.md))

#### 1.2.1 – Abschluss und Qualitätskorrekturen

**Abhängigkeiten:** v1.2.0 und bestehende Bibliotheks- und Paketmanager-Grundlagen. Diese Patchfolge schließt verifizierte Integrationslücken. Sie übernimmt keine späteren Roadmap-Ziele als schon umgesetzt.

- [x] 1.2.1.0 Arbeitspaket 0.7.13 abschließen: offiziellen signierten Katalog bereitstellen, fest verankerten ZelyraChess-Publisherschlüssel und separat geprüfte Drittanbieterschlüssel unterscheiden, ein verteilbares CC0-Partienpaket katalogbasiert anbieten sowie Signatur, Quelle, Lizenz, Hash, Speicherplatz, Abbruch, Fortsetzen und Offlineinstallation prüfen ([Arbeitspaket](docs/development/issues/0.7.13.md), GitHub-Issue [#16](https://github.com/sf1976/ZelyraChess/issues/16))
- [x] 1.2.1.1 zentrale Darstellungseinstellungen mit Anwendungsthema, freien Figurensätzen und Brettfarben pro Hauptpartie, Doppelansicht, Trainingsstudio, Eröffnungsberater und Stellungseditor fertigstellen ([Arbeitspaket](docs/development/issues/1.3-appearance.md), [Abschlussprüfung](docs/development/issues/1.2.1.md))
- [x] 1.2.1.2 öffentliche Bibliothek um stabile Dateiprüfung, gezielte Übernahme durch Fachfunktionen, klare Quellen-/Lizenzanzeige und reproduzierbaren Aufbau ergänzen ([Arbeitspaket](docs/development/issues/1.3-library.md), [Abschlussprüfung](docs/development/issues/1.2.1.md))
- [x] 1.2.1.3 eigene PGNs und aktuelle Partien vollständig in eine auswählbare private Sammlung integrieren. Import, Duplikate, Wiederholung, Indexierung und Neustart überprüfen ([Abschlussprüfung](docs/development/issues/1.2.1.md)).
- [x] 1.2.1.4 die beiden Debug-/Release-Profile und relevante GUI-, Datenbank- und Offlinepfade für diese Änderungen verifizieren. Im Status verbleibende CI-, Plattform- und Hardwarelücken festhalten ([Abschlussprüfung](docs/development/issues/1.2.1.md)).

**Abnahmekriterien:** Installierte Daten bestehen kryptografische und semantische Prüfung und sind offline nutzbar. Änderungen an Brettprofilen wirken nur auf das gewählte Profil und bleiben nach Neustart erhalten. Eigene Partien lassen sich importieren, speichern, auswählen und im Eröffnungsberater durchsuchen. Jeder abgeschlossene Unterpunkt hat einen ausführbaren Test oder einen dokumentierten, konkreten Grund für eine offene Plattformprüfung.

#### 1.3 – Suche und persönliche Partiebibliothek

**Abhängigkeiten:** abgeschlossene Datenbankindizes, lokale Bibliothek und sichere PGN-Importe aus 1.2.1. Die Arbeitspakete erhalten die SQLite-/SQL-Migrationsarchitektur aus `ARCHITECTURE.md`; kein ORM.

- [x] 1.3.0 Datenbankregister und Browser für mehrere lokale Datenbanken: Pfad, Format, Größe, Partienzahl, Änderungszeit, Rolle (persönlich, Referenz, Training), Tags, Favoriten und schreibgeschützter Zustand ([Arbeitspaket und Debug-/Release-Prüfung](docs/development/issues/1.3.0.md)).
- [x] 1.3.1 Datenbankdateien anlegen, registrieren, schließen, kopieren, sichern und wiederherstellen. Umbenennung und Ersatz eines Registereintrags erfolgen über eine geprüfte neue Datei mit Rücknahmeprotokoll. [Arbeitspaket](docs/development/issues/1.3.1.md)
- [x] 1.3.2 Blockweiser PGN-Import mit UTF-8-Prüfung, Vorschau, Fehlerprotokoll, Fortschritt, Abbruch und Fortsetzung. Varianten, Kommentare, NAGs, FEN-Startstellungen und benutzerdefinierte Tags bleiben erhalten. [Arbeitspaket](docs/development/issues/1.3.2.md)
- [x] 1.3.10 Lokaler Engine-Katalog für Stockfish, GNU Chess, Lc0 und Fairy-Stockfish. Profile verwalten und mit einer legalen UCI-Antwort testen. Installieren, Aktualisieren und Entfernen von unterstützten APT-Paketen nach Paketvorschau und Bestätigung. [Arbeitspaket und Quellen](docs/development/issues/1.3-engine-catalog.md)
- [x] 1.3.11 Engine-Labor-Turniere mit automatischer Paarungsvorschau, nachvollziehbarer Start-/Pause-/Fortsetzen-Bedienung und Wiederöffnung aufgezeichneter Partien ([Release 1.3.2.1](docs/releases/v1.3.2.1.md), [Abnahmekriterien](docs/development/issues/1.3.11.md)).
- [x] 1.3.3 Gemeinsame Suche in eigenen Partien, importierten PGNs und ausgewählten lokalen Datenbanken. Filter nach Spielern, Elo-Bereich, Datum, Ort, Turnier, Runde, Ergebnis, ECO, Partielänge, Kommentaren, Varianten und Tags. [Abnahme](docs/development/issues/1.3.3.md) · [Release 1.3.3](docs/releases/v1.3.3.md)
- [x] 1.3.4 Paginierte, sortierbare Partieliste mit konfigurierbaren Spalten, Mehrfachauswahl, gespeicherten Abfragen, Verlauf und UND/ODER/UND NICHT. Partie-Tabs einzeln schließen. [Abnahme](docs/development/issues/1.3.4.md) · [Release 1.3.4](docs/releases/v1.3.4.md)
- [x] 1.3.5 Stellungs-, Material- und Zugfolgensuche mit sichtbarer Trefferstellung, Zugrecht und wählbarer Einbeziehung von Varianten. [Abnahme](docs/development/issues/1.3-abschluss.md#zc-135--stellung-material-und-zugfolge)
- [x] 1.3.6 Gefilterte oder ausgewählte Partien als PGN und gewählte Standard-Schachstellungen als EPD exportieren. Varianten, Kommentare, NAGs und benutzerdefinierte Tags bleiben im PGN erhalten. [Abnahme](docs/development/issues/1.3-abschluss.md#zc-136--export)
- [x] 1.3.7 Schreibgeschützte Vergleichsvorschau mit Herkunft, Partie-IDs, Konflikten und Duplikatkandidaten. [Abnahme](docs/development/issues/1.3-abschluss.md#zc-137--vergleichsvorschau)
- [x] 1.3.8 Separate Planung für optionale Importe abgeschlossener Partien und zulässiger Studien über Lichess und Chess.com einschließlich Einwilligung, API-Limits und Schlüsselbund. [Plan und offizielle Quellen](docs/development/issues/1.3.md)
- [x] 1.3.9 Sammlungen mit bekannter Quelle, Lizenz, Abruf- oder Importdatum und Prüfsumme verknüpfen. [Abnahme](docs/development/issues/1.3-abschluss.md#zc-139--herkunft)

**Abnahmekriterien:** deterministische Suchtreffer auf fixierten PGN-Fixtures; abgebrochene/unterbrochene Importe hinterlassen einen konsistenten letzten Commit und können sicher fortgesetzt werden; PGN-Roundtrip erhält unterstützte Inhalte; Mehrdatenbankaktionen überschreiben Quellen nicht; UI-Thread bleibt während Suche/Import frei; SQL-Bindings für sämtliche Nutzereingaben.

**Release-Gate 1.3:** Schema-Upgrade und Rücksicherung auf unterstützten Ausgangsversionen, Parser-/Integritäts-/GUI-Smokes und reproduzierbare Suchfälle bestehen. Laufzeiten werden gemessen, aber ohne Referenzhardware nicht als allgemeines Leistungsversprechen veröffentlicht.

**Release-Zuschnitt v1.3.2:** Das Engine-Labor-Turnierpaket aus 1.3.11 wurde in v1.3.2 ausgeliefert und in v1.3.2.1 nachgebessert. Streaming-/Batch-PGN-Import und Engine-Studio gehören zum Abschluss in [v1.3.5](docs/releases/v1.3.5.md).

**Release-Zuschnitt v1.3.3:** Gemeinsame Partiensuche aus Arbeitspunkt 1.3.3 und Updateprüfung für drei oder vier numerische Versionsbestandteile. [Arbeitspaket zur Updateprüfung](docs/development/issues/update-version-components.md)

**Spielsignale und Linux-Pakete:** Die Einstellungen bieten standardmäßig deaktivierte Spielsignale mit Lautstärke und Hörprobe. Neue Linux-Pakete sind DEB für Debian 13 und AppImage für kompatible x86-64-Systeme. [Arbeitspaket](docs/development/issues/1.3-sound.md)

**Release-Zuschnitt v1.3.6:** Der PGN- und EPD-Export aus 1.3.6 ist Teil des Releases. Das Wartungsrelease ergänzt kompatiblen PGN-Import, fortsetzbare Bibliotheksdownloads, kumulative Update-Hinweise, zentrale Einstellungen, Trainingsaufgaben und weitere Engine-Profile. [Arbeitspaket](docs/development/issues/1.3.6.md)

**Release-Zuschnitt v1.3.7:** Paketbewusste Update-Prüfung (getrennte Hinweise für Debian-APT-Pakete, AppImage und Quellcode-Installationen) sowie Unterstützung für das signierte Debian-13-APT-Repository unter `https://zelyra.eu/apt`. [Release 1.3.7](docs/releases/v1.3.7.md)

**Release-Zuschnitt v1.3.8:** Automatisches Schließen des Update-Fensters und direkter Neustart nach Klick auf OK. Alle Arbeitspunkte der 1.3-Roadmap (`1.3.0`–`1.3.11`) sind abgeschlossen. [Release 1.3.8](docs/releases/v1.3.8.md)

**Release-Zuschnitt v1.3.9:** Vollständige Desktop-, Startmenü-, Taskleisten- und AppImage-Symbole (`16×16` bis `512×512` + SVG), direkte `.pgn`-Dateizuordnung (`Exec=zelyrachess %f`) und direkter Feedback-Link im Hilfe-Menü. [Release 1.3.9](docs/releases/v1.3.9.md)

**Quellcode-Updates ab v1.3.6:** Der Desktop-Build verlangt Qt Multimedia für die Spielsignale. Bestehende Debian- und Ubuntu-Installationen können die Build-Abhängigkeit anhand des Hinweises nachinstallieren. [Update-Anleitung](docs/releases/v1.3.6.md#quellcode-update-auf-debian-und-ubuntu)

#### 1.4 – Analyse, Repertoire und Spielablauf

**Abhängigkeiten:** 1.3-Suche, verlässliche Spielindizes, Engineverwaltung und Variantenbaum.

- [x] 1.4.0 Analyseauftrag für Partien und ausgewählte Zugabschnitte mit Engine, Seite, Tiefe oder Zeitlimit und MultiPV erstellen und fortsetzen. ([Release 1.4.0](docs/releases/v1.4.0.md))
- [x] 1.4.1 Multi-Stage-Zeitkontrollen, Anzeigen verbleibender und verbrauchter Zeit, Sound/Ansage, Animationssteuerung und Wiederherstellung von Spielpausen. ([Release 1.4.2](docs/releases/v1.4.2.md))
- [x] 1.4.2 Enginewechsel während der Analyse und gespeicherte Engineprofile. Lernfunktionen nur unterstützen, wenn die gewählte Engine sie nachweislich bereitstellt. ([Release 1.4.0](docs/releases/v1.4.0.md))
- [x] 1.4.3 Eröffnungsbuchlernen, wählbare Buchtiefe und lokale Eröffnungs-/Endspielabfragen weiterentwickeln. ([Release 1.4.3](docs/releases/v1.4.3.md))
- [x] 1.4.4 Analyseprofile für Züge, Abschnitte und Seiten; Zugausschlüsse, Shootout, Matt- und Drohungsanalyse, Rückwärtsanalyse sowie exportierbare Kommentare. ([Release 1.4.1](docs/releases/v1.4.1.md))
- [x] 1.4.5 Partiehistorien vergleichen. Varianten zwischen Partien kopieren oder zusammenführen. Lesezeichen und Notizvorlagen hinzufügen. ([Release 1.4.2](docs/releases/v1.4.2.md))
- [x] 1.4.6 Repertoires aus eigenen Partien aufbauen und pflegen. Häufigkeiten, Resultate, Stichprobengröße und Quelle getrennt ausweisen. ([Release 1.4.3](docs/releases/v1.4.3.md))
- [x] 1.4.7 Gegnerberichte ausschließlich aus ausdrücklich ausgewählten lokalen Partien erstellen. ([Release 1.4.3](docs/releases/v1.4.3.md))
- [x] 1.4.8 Analysebefunde und automatisch erzeugte Kommentare getrennt von Original-PGN und Nutzerkommentaren speichern; Engine-Binary/Version, Netz, Optionen, Budget, Position und Zeit festhalten. ([Release 1.4.0](docs/releases/v1.4.0.md))
- [x] 1.4.9 Partien und Varianten vergleichen, Differenzen vor Übernahme zeigen und lokale Änderungshistorie mit Rücknahme führen. ([Release 1.4.2](docs/releases/v1.4.2.md))
- [x] 1.4.10 Eröffnungsbaumstatistik nach Datenbank, Zeitraum, Elo und Bedenkzeit ausweisen; Stichprobe, Quelle und Datenbankstatistik klar von Enginewertung trennen. ([Release 1.4.3](docs/releases/v1.4.3.md))
- [x] 1.4.11 Partiekommentierung anhand Bewertungskontext, Mattwert, Suchbudget und WDL-Kontext klassifizieren; Unsicherheit und alternative Engineurteile sichtbar halten. ([Release 1.4.1](docs/releases/v1.4.1.md))

**Abnahmekriterien:** Jede Analyse zeigt Engine, Version, Parameter, Perspektive und Ergebnisart. Abbruch lässt bestätigte Analyse erhalten. Eröffnungsgewichte bleiben von beobachteten Resultaten unterscheidbar. Variantenänderungen überschreiben Originalpartien nicht ohne Nutzerentscheidung.

**Release-Gate 1.4:** Offline-Kern bleibt selbstständig nutzbar. Für laufende Onlinepartien erscheint keine unzulässige Analysehilfe. Datenbank- und GUI-Verbesserungen sind gegen festgehaltene 1.0-/1.2-Basiswerte gemessen.

**Release-Gate 1.4 Daten/Analyse:** Analyse darf Ursprungsdaten nicht verändern; gleiche Engine-/Option-/Budget-/Positions-Eingabe erzeugt einen nachvollziehbaren Analysebeleg; Vergleich/Übernahme ist reversibel; Stichprobengrößen und Datenquellen stehen in jedem statistischen Bericht.

### 1.5 – Erklärbares Schach und Lernzentrum ([Quellen- und Lizenzplanung](docs/development/learning-sources.md))

**Abhängigkeiten:** überprüfbare Stellungsmerkmale und legale Varianten aus 1.4. Bestehende Trainingsstudio-, Profil-, PGN- und Spaced-Repetition-Funktionen aus 0.9 sind Grundlage; sie werden erweitert.

- [x] 1.5.0 gemeinsames Inhaltsmodell für Kurs, Lektion, Kapitel, Lernziel, Stellung, Antwort, Erklärung, Quelle, Lizenz, Sprache und Version festlegen. ([Release 1.5.0](docs/releases/v1.5.0.md))
- [x] 1.5.1 Lernzentrum mit Kursübersicht, Lernpfaden, Fortschritt, Wiederholungen und nächsten Lektionen in die bestehende GUI integrieren. ([Release 1.5.0](docs/releases/v1.5.0.md))
- [x] 1.5.2 interaktive Grundlagenkurse zu Brett, Koordinaten, legalen Zügen, Sonderzügen, Schachmatt, Remis, Notation, Uhr und Turnierregeln erstellen. Regeln gegen den bestehenden Schachkern prüfen. ([Release 1.5.1](docs/releases/v1.5.1.md))
- [x] 1.5.3 vorhandene Aufgabenprofile erweitern um mehrere lokale Lernende, Einstufung, optionale Tages-/Wochenziele, Schwächen nach Thema und nachvollziehbare Schwierigkeitsanpassung. ([Release 1.5.1](docs/releases/v1.5.1.md))
- [x] 1.5.4 Lichess-Taktikdaten selektiv oder vollständig in eine optionale, indexierte Aufgabenbibliothek importieren. Themen, Spielphase, Rating, Quelle und Antworten durch Engine/Kern prüfen. ([Release 1.5.2](docs/releases/v1.5.2.md))
- [x] 1.5.5 Trainingsmodule für Taktik, Mattbilder, Koordinaten, Kandidatenzüge, Variantenberechnung, Verteidigung, Angriff, Zeitmanagement, Bauernstrukturen und Stellungsbewertung ausbauen. ([Release 1.5.2](docs/releases/v1.5.2.md))
- [x] 1.5.6 strategische, Eröffnungs- und Endspielkurse ergänzen, darunter Opposition, Schlüsselfelder, Zugzwang und lizenzgeprüfte tablebasegestützte Aufgaben. ([Release 1.5.2](docs/releases/v1.5.2.md))
- [x] 1.5.7 historische Partien und Lehrtexte als interaktive Lektionen aufnehmen. Kapitel, Varianten und Kommentare auf dem Brett abspielen, mit Lesezeichen und privaten Notizen versehen. ([Release 1.5.2](docs/releases/v1.5.2.md))
- [x] 1.5.8 Prüfungsgrundlage mit versionierten Fragearten für Regeln, Text, Stellung, Einzelzug und Zugfolge entwerfen. Zeitlimit, Gewicht, Teilpunkte, Bestehensgrenze, Wiederholung und reproduzierbare Auswahl festlegen. ([Release 1.5.3](docs/releases/v1.5.3.md))
- [x] 1.5.9 freie Diplomstufen als konfigurierbare lokale Lernpfade und Prüfungen modellieren. Ziele, Pflichtlektionen, Vorbereitung, Ergebnis und druckbare Urkunde kenntlich als ZelyraChess-eigene Lernnachweise ausweisen. ([Release 1.5.3](docs/releases/v1.5.3.md))
- [x] 1.5.10 barrierearme, übersetzbare und vollständig offline nutzbare Lernabläufe für Tastatur, Screenreader, skalierte Darstellung und mehrere Sprachen entwerfen. ([Release 1.5.0](docs/releases/v1.5.0.md))

**Abnahmekriterien:** Jede Aufgabe speichert Quelle, Lizenz, Datenversion und geprüfte akzeptierte Züge. Lernpfadfortschritt und Prüfungswiederholung überstehen Neustart. Dieselbe Prüfungsrevision und derselbe Zufallsstart erzeugen dieselbe Auswahl. Keine lokale Prüfungsoberfläche behauptet Manipulationssicherheit gegen externe Hilfsmittel. Urkunden erwecken keinen Eindruck einer Verbands- oder FIDE-Anerkennung.

#### 1.5.1 – Interaktive Schachbibliothek und Autorwerkzeuge

**Abhängigkeiten:** Inhaltsmodell 1.5.0, Kursansicht und Lernpaketprüfung.

- [x] 1.5.1.0 eigene Bücher und Lernmaterialien in gängigen Formaten importieren: EPUB 2/3 (vorrangig), FB2 sowie unverschlüsselte MOBI/AZW3 nach Machbarkeits- und Lizenzprüfung; außerdem PDF, HTML, Markdown, TXT, DOCX/ODT, schachspezifische PGN/FEN/EPD und versioniertes natives Lernpaket. Importvorschau, Format-/Kodierungserkennung, Inhaltsverzeichnis, Bilder, Metadaten, Kapitel, Schachstellungen und Varianten soweit zuverlässig extrahierbar übernehmen; nicht unterstützte, DRM-geschützte oder fehlerhafte Inhalte klar melden und keinen DRM-Schutz umgehen. PDF/DOCX-Zugfolgen nur dann als interaktive Schachnotation übernehmen, wenn sie sicher erkannt und validiert wurden; OCR als optionale spätere Erweiterung evaluieren. ([Release 1.5.4](docs/releases/v1.5.4.md))
- [x] 1.5.1.1 Bücher mit Inhaltsverzeichnis, Zugbaum, Diagramm, Variationen, Annotationen und eingebetteten Übungen navigieren. ([Release 1.5.5](docs/releases/v1.5.5.md))
- [x] 1.5.1.2 Volltextsuche, Lesezeichen, Fortschritt und private Notizen unterstützen. Nutzernotizen getrennt von Quellmaterial speichern. ([Release 1.5.5](docs/releases/v1.5.5.md))
- [x] 1.5.1.3 Kapitelstellungen analysieren und nach ausdrücklicher Auswahl ins Training übernehmen. ([Release 1.5.5](docs/releases/v1.5.5.md))
- [x] 1.5.1.4 freien Bucheditor mit Vorschau, Regelprüfung, Rechte-/Quellenfeldern und Export schaffen. Mehrsprachige Ausgaben und Übersetzungsherkunft abbilden. ([Release 1.5.6](docs/releases/v1.5.6.md))
- [x] 1.5.1.5 Versionen vergleichen und Updates als sichtbare Änderungen anbieten. Bereits markierte Stellen bei Aktualisierungen nachvollziehbar zuordnen. ([Release 1.5.6](docs/releases/v1.5.6.md))
- [x] 1.5.1.6 kuratierte Buchbibliothek mit getrennten Bereichen und Filtern für Deutsch und Englisch aufbauen. Werke nur aufnehmen, wenn Zugriff, konkrete Ausgabe, Verbreitungsrechte und Lizenz/Gemeinfreiheit pro Werk und Rechtsraum geprüft und Herkunft dokumentiert sind; „kostenlos abrufbar“ allein reicht nicht. ([Release 1.5.6](docs/releases/v1.5.6.md))
- [x] 1.5.1.7 komfortablen Lesebereich gestalten: klare Typografie und Zeilenlänge, skalierbare Schrift, Inhaltsverzeichnis, Kapitel-/Seitenwechsel, Lesefortschritt, Lesezeichen und private Notizen; Buchstellungen und Zugfolgen im gekoppelten Brett interaktiv abspielen. Nach lokalem Import vollständig offline nutzbar. ([Release 1.5.5](docs/releases/v1.5.5.md))
- [x] 1.5.1.8 bibliografische Angaben, Sprache, Autor/Übersetzer, Erscheinungsjahr/Ausgabe, Quelle, Lizenzstatus, Download-/Importdatum und Prüfsumme anzeigen. Ungeklärte oder nur online lesbare Werke nicht als frei weiterverteilbar kennzeichnen. ([Release 1.5.4](docs/releases/v1.5.4.md))
- [x] 1.5.1.9 eigene Dateien und Verzeichnisse in die lokale Bibliothek aufnehmen, mehrere Bücher stapelweise importieren, Metadaten vor Übernahme bearbeiten und Dubletten erkennen. Originaldateien standardmäßig unverändert lassen; importierte Kopie, Quelle und persönliche Notizen getrennt verwalten. Eigene Bücher dürfen unabhängig von der öffentlichen Sammlung hinzugefügt und gelesen werden. ([Release 1.5.4](docs/releases/v1.5.4.md))

**Abnahmekriterien:** Import verarbeitet externe Inhalte begrenzt und sicher. Für jedes freigegebene Format existieren repräsentative Import-/Fehlerfixtures und eine dokumentierte Supportmatrix; Kapitel, Bilder, Stellung und Zugfolgen werden verlustfrei oder mit ausgewiesenen Einschränkungen übernommen. Schachzüge aus Dokumenttext werden nur nach Parser-/Legalitätsprüfung interaktiv. Batchimport ist abbrechbar und wiederholbar; Originaldateien bleiben unverändert. Kapitel und Stellungen sind referenzierbar. Fremde Notizen oder Quellen werden nie stillschweigend entfernt. Export bewahrt erforderliche Herkunfts- und Lizenzangaben. Deutsch und Englisch lassen sich unabhängig browsen und filtern. Jeder bereitgestellte Titel zeigt eine geprüfte Rechtekategorie und Quelle; bei fehlender Weiterverteilungsberechtigung ist höchstens ein rechtmäßiger Verweis vorgesehen. Reader-Layout bleibt bei großen Schriften und schmalen Fenstern nutzbar, und importierte Bücher sind offline lesbar.

### 1.6–1.9 – Betrieb, Erweiterungen und Hardware

**Abhängigkeiten:** stabile Analyse-, Ressourcen- und Bibliotheksfunktionen aus 1.4 und 1.5. Die Phasen bleiben optionale Linux-Erweiterungen und setzen keinen Wechsel des Offlinekerns voraus.

- [x] 1.6.0 lokale Worker mit priorisierter, messbarer CPU-/Speicherzuteilung. Abbruch und Wiederanlauf bestätigter Aufgaben unterstützen (`LocalWorkerPool` mit Prioritätswarteschlange, CPU-/MiB-Budget, Telemetrie, Abbruch und JSON-Checkpoint-Wiederanlauf in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `extensions_and_ops_tests`).
- [x] 1.6.1 Analysewarteschlange auf Datenbank-Batchjobs ausweiten: Prioritäten, Pause/Fortsetzen, Abbruch, Ressourcenbudget und persistente Auftragsprovenienz (`AnalysisQueue` v5 & `DatabaseBatchAnalyzer` in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `extensions_and_ops_tests` und `analysis_queue_tests`).
- [x] 1.7.0 Netzwerk-Worker mit TLS, gegenseitiger Authentifizierung und expliziter Vertrauensverwaltung; keine ungeprüften Remote-Befehle (`NetworkWorkerTrustStore`, `MutualTlsWorkerServer`/`Client` mit `VerifyPeer` & SHA-256-Pinning und strikter `zelyra-worker/v1`-Allowlist in [v2.7.0](docs/releases/v2.7.0.md), Loopback-mTLS-Test in `extensions_and_ops_tests`).
- [x] 1.7.1 verteilte Jobs mit Leases, begrenzten Eingaben, Ergebnisvalidierung und Wiederanlauf nach Netzwerkausfall (`DistributedJobCoordinator` mit Kern-Legalitätsprüfung und persistenter Wiederherstellung in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `extensions_and_ops_tests`).
- [x] 1.8.0 versioniertes Pluginprotokoll mit Prozessisolation, Capability-Grenzen und Lizenzanforderungen (`zelyra-plugin/v1`, `IsolatedPluginHost` via `QProcess` ohne Shell, SPDX-Prüfung & Crash-Isolation in [v2.7.0](docs/releases/v2.7.0.md)).
- [x] 1.8.1 dokumentierte Adapterverträge für Datenquellen, PGN/EPD-Import und -Export evaluieren; API- und Dateiformatversionen sowie Fehler-/Capability-Modell festlegen ([Adapterverträge](docs/plugins/ADAPTER_CONTRACTS.md), [ADR-0046](docs/architecture/decisions/0046-plugin-protocol-and-adapters.md)).
- [x] 1.8.2 SDK-Beispiele, Kompatibilitätstests und Upgrade-/Deprecationregeln für externe Adapter veröffentlichen ([Referenzadapter](docs/plugins/examples/echo_epd_adapter.py), Kompatibilitäts-/Crash-Tests in `extensions_and_ops_tests`).
- [~] 1.9.0 dokumentierte elektronische Brettadapter. Zuerst ein konkret benanntes DGT-Modell auf echter Hardware prüfen. *(Teilweise umgesetzt: `IElectronicBoardAdapter` & `DgtStreamParser` inkl. legaler Zugableitung in [v2.7.0](docs/releases/v2.7.0.md) verifiziert; reale DGT-Hardwareabnahme übernommen nach **2.9.0** — siehe [DGT_ADAPTER.md](docs/hardware/DGT_ADAPTER.md)).*
- [x] 1.9.1 Datenbankarbeitsbereich mit mehreren Analyse-/Statistikpanels und wiederherstellbaren Layouts integrieren; keine Import-, Index- oder Enginearbeit im GUI-Thread (`actionWorkspaceDatabase` in `WorkspaceController` & Sitzungsprofile in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `board_tests`).
- [x] 1.9.2 Züge sicher abgleichen und nach Verbindungsabbruch kontrolliert wiederherstellen (`MoveSyncReconciler` in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `extensions_and_ops_tests`).
- [x] 1.9.3 FICS-Onlineclient als optionalen Netzwerkadapter ergänzen: Verbindung und Login (Gast und registriertes Konto), Serverstatus, Seek-/Herausforderungslisten, Partieannahme, Livebrett mit Schachuhr, Beobachtung, Chat sowie PGN-Übernahme eigener Partien. Den dokumentierten ICS/Telnet-Strom robust und ohne GUI-Blockierung verarbeiten; Zugangsdaten nur nach Prüfung des tatsächlich verfügbaren Transportschutzes speichern. Keine Enginehilfe während laufender Onlinepartien; keine automatisierten Spielzüge. Server-/Protokollstatus, Fair-Play-Regeln und unterstützte Funktionen gegen die offiziellen [FICS-Verbindungsinformationen](https://www.freechess.org/login.html) und [FICS-Clienthinweise](https://fics.freechess.org/interfaces.html) prüfen. *(Gehärteter `FicsClient` mit fragmentiertem/zusammengefasstem TCP-Parsing, Loginfehler-, Zeitüberschreitungs- & Partieende-Tests, PGN-Export, ohne unverschlüsselte Passwortspeicherung sowie Fair-Play-Engine-Sperre im Hauptfenster in [v2.7.0](docs/releases/v2.7.0.md), verifiziert via `extensions_and_ops_tests` und `board_tests`).*

**Abnahmekriterien:** Netzwerkausfall kostet keine bestätigten Ergebnisse. Pluginfehler isoliert Prozesse. Hardwareunterstützung wird nur für getestete Geräte zugesagt. Fehlende Geräte oder Plattformen werden als offene Prüfung dokumentiert. FICS-Protokolltests decken fragmentierte/zusammengefasste Nachrichten, Loginfehler, Verbindungsabbruch, Zeitüberschreitung und Partieabschluss ab; Brett, Uhr und Ergebnis stimmen mit Servermeldungen überein. Zugangsdaten werden nicht unverschlüsselt dauerhaft gespeichert. Analyse/Engineaktionen sind während laufender FICS-Partien gesperrt.

### 2.0–2.7 – Historischer Übergang & ausgelieferte Releases bis v2.7.0

> **Hinweis zur Versionsfortschreibung:** Zwischen v1.5 und v2.7.0 wurden zahlreiche Funktionspakete ausgeliefert (u. a. 8 Schachvarianten, Xiangqi mit KI, 11.000+ Lerninhalte, zelyra.eu/FICS/Lichess Online-Spiel mit Fair-Play-Sperre, Live-Tabs, Genauigkeit/ACPL, Soundsystem & Musik, überarbeitete Eröffnungsanalyse, vergrößerte UI, Endspieltypsuche, HTML/JSON/PDF-Berichte, Live-PGN, Duplikatbereinigung v2, lokale/mTLS-Worker, prozessisolierte Plugins & DGT-Protokoll). Alle noch offenen oder teilweise umgesetzten Punkte der ursprünglichen 2.0–3.0-Planung sind unten ehrlich als `[x]` oder `[~]` (teilweise umgesetzt / übernommen) dokumentiert und geordnet in die **neue Master-Roadmap 2.7 bis 5.0** überführt.

#### Status der ursprünglichen 2.0–3.0-Planungspunkte (Stand v2.7.0)

- [~] 2.0.0 Vergleichsmatrix mit konkreten Produktversionen, Betriebssystemen, Quellen, Prüfdatum und Status pflegen *(Grundlage `COMPETITIVE_MATRIX.md` angelegt; vollständiger Audit übernommen nach **3.0.2**).*
- [~] 2.0.1–2.0.2 Scid-vs.-PC-Kernworkflows & gemeinsame Fixtures *(Kernfunktionen umgesetzt; formaler Vergleichs-Audit übernommen nach **3.0.2**).*
- [x] 2.0.3 Backup, Restore, Kopie, Kompaktierung/Optimierung, Dublettenvorschau und Integritätsprüfung *(in `DatabaseManagerDialog` & `DuplicateCleanupDialog` bis [v2.6.1](docs/releases/v2.6.1.md) umgesetzt; automatisierter Reparatur-Workflow ergänzt in **2.8.0**).*
- [~] 2.0.4 Referenzbenchmarks für Import, Export, Suche, Baum, Indexaufbau, Merge und Batchanalyse *(erste 10k/25k-Messungen in `PERFORMANCE.md`; systematische 100k–100M-Benchmark-Suite übernommen nach **3.0.0**).*
- [~] 2.0.5–2.0.6 Shredder-/Fritz-/ChessBase-Workflow-Prüfung & UX-Lückenabschluss *(übernommen nach **3.0.2**).*
- [x] 2.1.0 Position-, Zugfolge- und Materialsuche über Datenbanken mit definierten Suchmodi und Variantenoptionen *(umgesetzt in `searchPgnPatterns` und `PositionSearchDialog`).*
- [x] 2.1.1 Bauernstruktur-/Figurenmuster-/Endspieltypsuche *(10-fach exakte Endspieltypsuche in [v2.6.0](docs/releases/v2.6.0.md) umgesetzt und getestet).*
- [~] 2.1.2 Ähnliche Stellung/Partie, Zugmanöver und Motivsuche *(übernommen nach **2.8.1**).*
- [x] 2.1.3 Zusammengesetzte Suchabfragen und gespeicherte Filter über Datenbankgrenzen (`GameSearchDialog` seit v1.3.4).
- [x] 2.2.0 Spieler-/Turnieridentitäten, Aliase und Datenbereinigung (`PlayerEncyclopediaDialog` & `DuplicateCleanupDialog`).
- [x] 2.2.1 Exakte und wahrscheinliche Dubletten getrennt behandeln und reversibel zusammenführen ([v2.6.1](docs/releases/v2.6.1.md)).
- [~] 2.2.2 Validierung defekter PGN/Indizes und Reparatur-/Reindex-Workflow *(Validierung, Diagnose & Integritätsprüfung vorhanden; automatisierte Reparatur-Orchestrierung übernommen nach **2.8.0**).*
- [x] 2.3.0 Spielerstatistiken (`PlayerEncyclopediaDialog`).
- [x] 2.3.1 Gegnerdossiers, Repertoirevergleich und Vorbereitungstraining (`OpponentPreparation`, `RepertoireReportDialog`, `RepertoireDrillDialog`).
- [x] 2.4.0 Lernzentrum mit Datenbank, Partieeditor, Aufgabenbibliothek und Analyse verbunden (seit v1.5–v2.4).
- [x] 2.4.2 Ausbildungsstufen und 6 freie Diplomcurricula mit lokaler Urkunde (seit v1.5.3/v2.4.4).
- [~] 2.4.1 / 2.4.3–2.4.5 Trainer-/Schulmodus, Prüfungseditor & Prüfungs-Zugangsschutz *(Basis-Lernprofile & Prüfungsengine vorhanden; Mehrbenutzer-Trainer-/Schulmodus & Prüfungseditor übernommen nach **3.1** und **3.2**).*
- [~] 2.5.0 / 2.5.2 Berichte zu Partie, Spieler, Turnier, Eröffnung, Gegner, Analyse & lernbezogene Analyseberichte *(Partie-, Spieler-, Turnier- und Gegnerberichte vorhanden; vereinheitlichte Berichts-Engine & Lern-Analyseberichte übernommen nach **2.8.2**).*
- [x] 2.5.1 Druckbare/PDF/HTML/CSV/JSON-Berichte mit Provenienz ([v2.6.0](docs/releases/v2.6.0.md)).
- [~] 2.5.3 Zertifikate, Prüfungshistorie und Lernportfolios mit eindeutiger Seriennummer & Curriculumrevision *(Urkunden vorhanden; maschinenlesbarer Portfolio-Export & Seriennummern übernommen nach **3.3**).*
- [~] 2.6.0 Optionale verschlüsselte Synchronisation *(übernommen nach **3.6**).*
- [~] 2.7.0–2.8.1 Windows- & macOS-Ports *(übernommen nach **3.7** und **3.8**).*
- [~] 2.9.0–2.9.1 Offene Austauschformate & Fremdprogramm-Interoperabilität *(Plugin v1, Report JSON v1, PGN/EPD vorhanden; formale Interop-Prüfsuite übernommen nach **2.8.3**).*
- [~] 2.9.2 Externe Brettadapter & Live-PGN-Dateiübertragung *(Live-PGN-Watcher in [v2.6.0](docs/releases/v2.6.0.md) & DGT-Protokoll in [v2.7.0](docs/releases/v2.7.0.md) umgesetzt; physische DGT-Hardware & Multi-Brett-Broadcast übernommen nach **2.9.0–2.9.2**).*
- [~] 2.9.3 Bewertung proprietärer Altformate (CBF etc.) *(übernommen nach **2.9.3**).*
- [x] 3.0.0 / 3.0.4 / 3.0.5 Integrierte Kern-Arbeitsabläufe, vollständige Exporte und Daten-/Engine-Provenienz *(im Offline-Kern bis v2.7.0 umgesetzt).*
- [~] 3.0.1–3.0.3 / 3.0.6–3.0.12 Übergreifende Audits, Plattformabnahmen & Langzeit-Wartungsplan *(strukturiert übernommen nach **3.0**, **3.1–3.9** und **4.9–5.0**).*

---

## 3B. Master-Roadmap v2.7 bis v5.0

Ausgangsbasis ist das verifizierte Release **[v2.7.0](docs/releases/v2.7.0.md)** (Linux-First, C++23, Qt 6 Widgets, SQLite, GPL-3.0-or-later, Offline-First ohne Kontozwang oder Electron). Jede Phase definiert klare Abnahmekriterien; Punkte werden erst nach Implementierung, Integration und automatisierter bzw. realer Prüfung abgehakt.

### Phase 2.8 – Datenbank-Reparatur, Ähnlichkeitssuche & Zentrale Berichts-Engine

**Abhängigkeiten:** v2.7.0 (`DatabaseManagerDialog`, `DuplicateCleanupDialog`, `PositionSearchDialog`, `pdf_game_report.h`).

- [x] 2.8.0 **Automatisierter Reparatur- & Reindex-Workflow** *(aus 2.2.2)*: Validierung defekter PGN-/Positionsindizes, zwingendes unverändertes Vorab-Backup, schrittweise Reparatur/Reindexierung mit transparentem Diagnose- und Integritätsbericht sowie Rollback bei Fehler (`repairAndReindexDatabase` & `DatabaseManagerDialog` in [v2.8.0](docs/releases/v2.8.0.md), verifiziert via `phase_2_8_tests`).
- [x] 2.8.1 **Ähnlichkeits-, Zugmanöver- & Motivsuche** *(aus 2.1.2)*: Suche nach ähnlichen Stellungen/Partien (gewichtete Signatur aus Bauernstruktur, Materialprofil, Königssicherheit & Figurenaktivität) und typischen Zugmanövern mit dokumentierter Bewertungsfunktion, reproduzierbarer Sortierung und expliziter Trefferbegründung (`computePositionSimilarity`, `matchesPositionMotif` & `PositionSearchDialog` in [v2.8.0](docs/releases/v2.8.0.md), verifiziert via `phase_2_8_tests`).
- [x] 2.8.2 **Zentrale Berichts-Engine & lernbezogene Analyseberichte** *(aus 2.5.0, 2.5.2)*: Vereinheitlichter Berichtsgenerator für Partie, Spieler, Turnier, Eröffnung, Gegner, Datenbank und persönliche Lern-Schwächenanalysen (PDF, HTML, CSV, JSON) mit Datensatzherkunft, Stichprobengröße, Unsicherheitshinweis und Engineprovenienz (`ReportEngine` `zelyra-report/v1` & `DatabaseManagerDialog` in [v2.8.0](docs/releases/v2.8.0.md), verifiziert via `phase_2_8_tests`).
- [x] 2.8.3 **Stabilisierte offene Austauschformate & Interoperabilitäts-Prüfsuite** *(aus 2.9.0, 2.9.1)*: Dokumentierte Schemata (`zelyra-pack/v1`, `zelyrachess-game-report/v1`, `zelyra-report/v1`, PGN, EPD, CSV, JSON) mit automatisierten Roundtrip- und Referenztests gegen Scid vs. PC, Lichess-PGN und ChessBase-PGN ([INTEROPERABILITY.md](docs/formats/INTEROPERABILITY.md), verifiziert via `phase_2_8_tests`).

**Release-Gate 2.8:** Reparatur zerstört nie die Ausgangsdatenbank; Ähnlichkeits-Ranking ist deterministisch und erklärbar; Berichte weisen Stichprobe und Engineprovenienz aus; Interop-Fixtures bestehen verlustfrei.

### Phase 2.9 – Hardware-Ökosystem, Live-Turnierbetrieb & Altformate

**Abhängigkeiten:** 1.9.0 (`DgtStreamParser`), 1.9.2 (`MoveSyncReconciler`), 2.6.0 (Live-PGN).

- [~] 2.9.0 **DGT-Live-Brett-Integration & reale Hardwareabnahme** *(aus 1.9.0, 2.9.2)*: Vollständiger Linux-Seriell-/USB-/Bluetooth-RFCOMM-Transport (`DgtSerialBoardAdapter`, 9600 8N1), DGT-Uhr-Dekodierung (`0x8d`), Hauptbrett-Zugübernahme und UI-Dialog in [v2.9.0](docs/releases/v2.9.0.md) vollständig umgesetzt und über `phase_2_9_tests` automatisiert getestet; physische Hardware-Abnahme auf realem DGT-Brett bleibt mangels eigenem Gerät transparent als Community-Test offen (`hardwareVerified = false`, siehe [DGT_ADAPTER.md](docs/hardware/DGT_ADAPTER.md)).
- [~] 2.9.1 **Erweiterte elektronische Brettadapter (Millennium / Certabo / Chessnut)**: Modulare Protokoll-Parser für Millennium ChessLink (7-Bit-Odd-Parity), Certabo (64-Feld-RFID-Kalibrierung) und Chessnut (`0x01 0x24`-Nibble-Pakete) auf Basis von `IElectronicBoardAdapter` & UI-Integration in [v2.9.0](docs/releases/v2.9.0.md) umgesetzt und über `phase_2_9_tests` getestet; reale Hardware-Freigabe erfolgt erst nach Community-Test auf realen Geräten (`hardwareVerified = false`).
- [x] 2.9.2 **Multi-Brett-Turnier-Broadcast (Live-PGN-Studio)**: Gleichzeitiges Verfolgen mehrerer PGN-Livebretter (Multi-Partie-Datei oder PGN-Verzeichnis) mit Brettübersicht, Live-Tabelle, Vorschau-Brett, Direktübernahme aufs Hauptbrett und SQLite-Archivierung (`MultiBoardBroadcastDialog` & `multi_board_broadcast.h` in [v2.9.0](docs/releases/v2.9.0.md), verifiziert via `phase_2_9_tests` & `board_tests`).
- [x] 2.9.3 **Einzelbewertung proprietärer Altformate (CBF/CBH/CTG/SI4/SI5)** *(aus 2.9.3)*: Rechtliche und technische Machbarkeitsprüfung inkl. dokumentierter Supportgrenzen ([LEGACY_PROPRIETARY_FORMATS.md](docs/formats/LEGACY_PROPRIETARY_FORMATS.md)) sowie sicherer Read-Only-Format-Probe (`probeLegacyChessFormat`) mit Migrationshinweis beim Dateiöffnen (verifiziert via `phase_2_9_tests`).

**Release-Gate 2.9:** Keine Hardware-Freigabe ohne realen Gerätetest (`hardwareVerified = false` strikt eingehalten); Multi-Brett-Broadcast bleibt im GUI-Thread blockierungsfrei und verliert bei Verbindungsabbruch keine bestätigten Züge.

### Phase 3.0 – Scid-Parität, Referenzbenchmarks & 3.0-Stabilitätsmeilenstein

**Abhängigkeiten:** 2.8, 2.9.

- [x] 3.0.0 **Referenzhardware & reproduzierbare Benchmark-Suite (100k–100M Partien)** *(aus 2.0.4 & Post-3.0)*: Dokumentierte Referenzhardware (CPU, RAM, Speicher, Distribution, Kernel, Qt, SQLite), reproduzierbare Suite (`benchmark_suite_v3` + `scripts/run-v3-benchmarks.sh`) mit ≥ 5 Wiederholungen (Median & p95), kaltem vs. warmem Cache und kontinuierlichem RSS-Peak; reale 100k-Referenzmessung veröffentlicht in [PERFORMANCE.md](PERFORMANCE.md) *(1M–100M-Läufe auf dedizierter 32-GiB-NVMe-Hardware über dasselbe Skript in Phase 4.0)*.
- [x] 3.0.1 **Speicher- & Index-Architekturvergleich** *(aus Post-3.0)*: Kontrollierter 15-Runden-A/B/C-Test (SQLite Baseline vs. WAL/64M/mmap/`AS MATERIALIZED` vs. 2-Byte-Binär-Zugblock `CompactMoveBlock`) auf 100k Partien durchgeführt, messbasierte Leistungsbudgets in [PERFORMANCE.md](PERFORMANCE.md) aktualisiert und sichere Cache-Optimierung (`temp_store=MEMORY`, `cache_size=-32768`) in `database.cpp` integriert.
- [x] 3.0.2 **Unabhängiger Scid-vs.-PC-, Shredder-, Fritz- & ChessBase-Workflow-Audit** *(aus 2.0.0–2.0.6, 3.0.1, 3.0.11)*: Gemeinsames Audit-Fixture (`tests/fixtures/workflow_audit_fixture.pgn`), 10 automatisierte Pflicht-Workflows in `phase_3_0_tests` verifiziert und [COMPETITIVE_MATRIX.md](COMPETITIVE_MATRIX.md) mit konkreten Produktversionen, Plattformen, Prüfdatum (`22.12.2026`) und offen ausgewiesenen Lücken aktualisiert.
- [x] 3.0.3 **3.0-Stabilitäts-, Upgrade- & Langzeit-Wartungsplan** *(aus 3.0.2–3.0.3, 3.0.6, 3.0.10, 3.0.12)*: Schema-Migrationspfade ab Schema v1/v4/v7 → v8 automatisiert getestet (`phase_3_0_tests`), stabile öffentliche `v1`-Schnittstellen & Supportzeiträume in [LTS_AND_MAINTENANCE.md](docs/releases/LTS_AND_MAINTENANCE.md) festgelegt, Linux-Pakete (DEB, AppImage, AppStream-Metadaten) abgenommen und DE/EN-Handbuch ([docs/user-guide/index.md](docs/user-guide/index.md)) aktualisiert.

**Release-Gate 3.0:** Alle 3.0-Benchmarks auf benannter Hardware gemessen und in `PERFORMANCE.md` veröffentlicht; Vergleichsmatrix belegt jeden Eintrag direkt ohne unbelegte Marktführerschaftsbehauptungen; Schema-Upgrades ab v1 und alle 10 Kernworkflows automatisiert bestanden ([Release v3.0.0](docs/releases/v3.0.0.md)).

### Phase 3.1–3.4 – Akademie, Verein, Trainer-Studio & Erklärbarer Coach

**Abhängigkeiten:** 3.0.

- [x] 3.1 **Lokaler Trainer-, Schul- & Vereinsmodus** *(aus 2.4.1, 2.4.3, 3.0.8)*: Mehrbenutzerfähige lokale Schüler-/Gruppenverwaltung mit Rollen (Trainer/Schüler inkl. optionaler Trainer-PIN), Hausaufgaben mit Fristen, individuellen Lernplänen, druckbaren Arbeitsblättern (PDF/HTML mit SVG-Schachdiagrammen) sowie SHA-256-geprüftem Voll-Backup und rückstandsfreier datenschutzkonformer Einzellöschung (`AcademyStore` & `AcademyDialog` in [v3.1.0](docs/releases/v3.1.0.md), verifiziert via `phase_3_1_tests` & `board_tests`).
- [x] 3.2 **Prüfungseditor, gewichtete Fragepools & Prüfungsmodus** *(aus 2.4.4, 2.4.5)*: Visueller Editor für Regel-, Stellungs- und Zugfolgefragen mit manueller Nachbewertung, gewichteten Pools, reproduzierbaren Prüfungsrevisionen (SHA-256 + SplitMix64-Seed), druckbaren Prüfungsbögen/PDF und protokolliertem Anwendungs-Prüfungsmodus inkl. Fair-Play-Engine-Sperre und klarer Kommunikation der Offline-Grenze (`ExamEditorStore` & `ExamStudioDialog` in [v3.2.0](docs/releases/v3.2.0.md), verifiziert via `phase_3_2_tests` & `board_tests`).
- [ ] 3.3 **Verifizierbare lokale Zertifikate & Lernportfolios** *(aus 2.5.3, 3.0.7)*: Export von Urkunden, Prüfungshistorien und kompletten Lernportfolios (PDF/Druck/JSON) mit einmaliger lokaler Seriennummer, festgehaltener Curriculumrevision und lokaler Prüfsumme/Signatur (klar als ZelyraChess-Lernnachweis ausgewiesen).
- [ ] 3.4 **Erklärbare Stellungsanalyse & deterministischer Strategie-Coach**: Kerngeprüfte, 100 % offline laufende Erklärungen von Bauernstrukturen, schwachen Feldern, Figurenaktivität, taktischen Motiven, Endspielplänen und konkreten Gegenbeispielen — jeder vorgeschlagene Zug wird durch den Schachkern und echte Engine-Evidenz verifiziert.

**Release-Gate 3.1–3.4:** Durchgängiger Trainer-/Schüler-Ablauf offline getestet (Erstellen, Zuweisen, Prüfen, Zertifizieren, Sichern, vollständiges Löschen); keine unprüfbaren Zugerklärungen.

### Phase 3.5–3.9 – Verteilte Analyse, Optionale Synchronisation & Multi-Plattform

**Abhängigkeiten:** 1.7 (mTLS-Worker), 3.0.

- [ ] 3.5 **GUI-Leitstand für verteilte mTLS-Analysecluster**: Grafische Verwaltung vertrauenswürdiger LAN-/Server-Worker (`NetworkWorkerTrustStore`), Fingerprint-Bestätigung, Live-Auslastung (CPU/RAM/Leases), Prioritäts-Warteschlangen-Dashboard und Energiespar-/Leistungsprofile.
- [ ] 3.6 **Optionale Ende-zu-Ende-verschlüsselte Synchronisation** *(aus 2.6.0, 3.0.9)*: Streng freiwilliger Sync für eigene Partien, Repertoires, Notizen und Lernfortschritt mit clientseitiger Verschlüsselung vor dem Upload, Self-Hosting- und `zelyra.eu`-Option, transparenter Konfliktvorschau und uneingeschränkter Offline-Nutzbarkeit.
- [ ] 3.7 **Windows-Port & native Windows-Abnahme** *(aus 2.7.0, 2.7.1)*: Vollständiger nativer Qt6/C++23-Build für Windows 11 (x64/ARM64), signierter MSI/MSIX-/Portable-Installer, reale Windows-Datenbank-/PGN-Upgrade- und Engine-Integrationstests.
- [ ] 3.8 **macOS-Port (Apple Silicon & Intel) & Notarisierung** *(aus 2.8.0, 2.8.1)*: Universelles `.app`/`.dmg`-Bundle, Apple-Notarisierung, macOS-Schlüsselbund-Integration und reale macOS-Datenbank-/Engine-Tests.
- [ ] 3.9 **Erweitertes Linux-Ökosystem & Barrierefreiheit-Goldstandard**: Offizielle Flathub-Veröffentlichung, native Pakete für Debian, Ubuntu, Fedora und Arch, vollständiges WCAG-AA-Kontrast-/Tastatur-/Screenreader-Audit sowie Wayland-Fractional-HiDPI-Abnahme.

**Release-Gate 3.5–3.9:** Jede Zielplattform (Linux, Windows, macOS) auf realem System getestet; Sync-Konflikte überschreiben niemals lokale Daten ohne ausdrückliche Nutzerentscheidung.

### Phase 4.0–4.5 – Großdatenbanken (10M–100M), Profi-Repertoire & Ökosystem

**Abhängigkeiten:** 3.0 (Architekturvergleich), 3.5, 3.9.

- [ ] 4.0 **Hochleistungs-Datenbankengine für 10M–100M Partien**: Speicherarme komprimierte Partien- & Stellungsindizes (auf Basis der Messungen aus 3.0.1), mehrkerniger Streaming-PGN-Import, inkrementelle Eröffnungsbäume und schnelle Stellungs-/Mustersuche mit veröffentlichten Benchmarks.
- [ ] 4.1 **Profi-Repertoire- & Vorbereitungs-Suite**: Automatische Neuerungs-Erkennung (*Novelties*), mehrstufige Repertoire-Abdeckungsmatrizen, Gegner-Stilprofile (Eröffnungsbreite, Endspielquote, Zeitnotmuster) und gezieltes Anti-Vorbereitungs-Training.
- [ ] 4.2 **Engine-Labor 2.0 & Verteilte Turnier-Orchestrierung**: Verteilte mTLS-Engine-Turniere über mehrere Rechner, Pentanomial-SPRT, automatische Eröffnungsbuch-/Suite-Ausbalancierung, Live-Kreuztabellen und reproduzierbare Turnierpakete.
- [ ] 4.3 **Plugin-Katalog & Sandboxed Ökosystem (`zelyra-plugin/v2`)**: Signierter, lizenzgeprüfter Adapter-Katalog direkt in der GUI, verschärfte Prozess-Sandbox (Linux Landlock/Seccomp/Namespaces wo unterstützt) sowie C++-, Python- und Rust-SDK-Vorlagen.
- [ ] 4.4 **Erweiterte Varianten- & Tischspiel-Plattform**: Tiefere Fairy-Stockfish-Integration für alle 8 Schachvarianten & Xiangqi (inkl. Datenbank- und Multi-Engine-Analyse) sowie optionale Unterstützung für Shogi nach eigenständiger Regelkern- und Perft-Abnahme.
- [ ] 4.5 **Studio-Publishing & Multimedia-Schachbücher**: Interaktiver Buch- und Kurs-Export (EPUB 3, eigenständiges interaktives Offline-HTML, druckreifes PDF mit professionellem Diagrammsatz) und versionierte Patch-Workflows für freie Schachliteratur.

**Release-Gate 4.0–4.5:** 10M+-Datenbank-Benchmarks auf Referenzhardware reproduzierbar dokumentiert; Plugin-Sandbox isoliert Dateisystem-/Netzwerkzugriffe außerhalb gewährter Capabilities.

### Phase 4.6–5.0 – ZelyraChess 5.0: Offene Profi-Referenzplattform

**Abhängigkeiten:** 4.0–4.5.

- [ ] 4.6 **Optionaler Offline-KI-Trainingsassistent (Kern- & Engine-verifiziert)**: Streng optionales, vollständig offline laufendes lokales Sprachmodell (über prozessisolierten Adapter) für natürlichsprachliche Partiebesprechungen und Trainingsrückmeldungen — strikt gekoppelt an den ZelyraChess-Kern und echte Engine-Evidenz, sodass keine illegalen Züge oder unbelegten Bewertungen ausgegeben werden.
- [ ] 4.7 **Vollständige Barrierefreiheits-, Blindenschach- & Sprachsteuerung**: Braille-/Screenreader-optimierter Spiel-, Analyse- und Prüfungsmodus, mehrsprachige Zugansage und vollständige Tastaturnavigation für alle Module.
- [ ] 4.8 **Vereins- & Verbands-Offline-Turnierpaket**: Schweizer-System-Paarungsassistent nach FIDE-Regeln, lokale Ergebnis-/DWZ-/Elo-Exportformate (TRF/PGN/CSV), druckbare Spielberichtsbögen und Multi-Brett-Liveanzeige ohne Cloud-Abhängigkeit.
- [ ] 4.9 **Plattformübergreifendes Sicherheits-, Lizenz- & Performance-Audit**: Unabhängig reproduzierbare Sicherheitsprüfung (Langzeit-Fuzzing, mTLS, Kryptografie, Sandboxing), vollständiges Lizenz- und SBOM-Audit sowie aktualisierte Wettbewerbs- und Benchmark-Berichte über Linux, Windows und macOS.
- [ ] 5.0 **ZelyraChess 5.0 LTS – Langzeitstabile offene Schachplattform**:
  - Nachweisbare Parität und dokumentierte Stärken in Kernworkflows gegenüber proprietären Desktop-Suites (belegt per veröffentlichter Audit-Matrix).
  - Durchgängige, datenschutzfreundliche Offline-First-Plattform für Einsteiger, Vereinsspieler, Trainer, Autoren, Turnierleiter und Engine-Entwickler unter GPL-3.0-or-later mit dokumentiertem LTS-Wartungs- und Upgrade-Versprechen.

**Release-Gate 5.0:** Vollständiger plattformübergreifender Audit (Sicherheit, Lizenzen, Benchmarks, Barrierefreiheit, Datenmigrationen) bestanden und öffentlich dokumentiert; stabile öffentliche Schnittstellen und garantierte Offline-Nutzbarkeit ohne Kontozwang.

## 4. Wettbewerbsstrategie und messbare Ziele

Erstelle `COMPETITIVE_MATRIX.md` bereits in 0.1. Erfasse pro Produkt die Version, Plattform, Testdatum, Quelle, Funktionsumfang und Messmethode. Vergleiche Shredder, Fritz, ChessBase, En Croissant, BanksiaGUI und Scid vs. PC. Unbekannte Funktionen bleiben unbekannt. Keine Wettbewerbsbehauptung allein aufgrund einer Feature-Liste.

| Workflow | Messgröße | Ziel für 2.0 |
|---|---|---|
| Partie gegen Engine starten | Zeit, Klicks, Fehlerquote | mindestens gleichwertig |
| Komplexe Partie analysieren | Zeit bis Ergebnis, Variantenbedienung | mindestens gleichwertig |
| Mehrere Engines vergleichen | Bedienbarkeit, Ressourcenverbrauch | messbarer Vorteil angestrebt |
| PGN importieren und durchsuchen | Durchsatz, RAM, Suchlatenz | mindestens gleichwertig |
| Engine-Turnier durchführen | Wiederanlauf, Statistik, Bedienung | messbarer Vorteil angestrebt |
| Aus eigenen Fehlern lernen | Aufgabenqualität, Nutzeraufwand | messbarer Vorteil angestrebt |
| Eröffnungsrepertoire pflegen | Suchzeit, Transpositionen, Export | mindestens gleichwertig |
| Absturz und Wiederherstellung | Datenverlust, Wiederanlaufzeit | kein Verlust bestätigter Daten |

Benchmark-Entwurf: dokumentierte Referenzhardware, identische Engine-Version und Einstellungen, identische Eingaben, mindestens fünf Wiederholungen für Zeitmessungen, Median und p95 soweit Stichprobe ausreichend. Warm-/Kaltcache trennen. GUI-Usability durch standardisierte Aufgaben und mehrere Testpersonen prüfen. Proprietäre Vergleichssoftware nur legal beschaffen und nutzen.

### Vorläufige interne Leistungsbudgets

- Kaltstart: Ziel <= 2 s auf definierter Referenzhardware ohne Engine-Start.
- GUI: p95 Reaktionslatenz <= 100 ms bei paralleler Analyse und Import.
- Zugdarstellung: Ziel 60 FPS bei aktivierten Animationen auf Referenzhardware.
- Datenbank: p95 <= 500 ms für typische indizierte Metadatenfilter bei 1 Mio. Partien; Positionssuche separat benchmarken.
- PGN-Import: Streaming ohne mit Dateigröße linear wachsenden Arbeitsspeicher; Durchsatzbudget nach Baseline festlegen.
- Engine-Abbruch: kontrollierte Eskalation von stop über quit bis Prozessbeendigung mit dokumentierten Timeouts.

Diese Budgets sind Vorschläge, keine Messwerte. In 0.1 Referenzhardware festlegen; Änderungen an Budgets begründen.

## 5. Qualitätssicherung und Release-Prozess

Qualitätssicherung läuft während des gesamten Projekts: jede Änderung erhält passende automatisierte Tests; CI und Regressionstests laufen fortlaufend; Nutzerberichte werden kontinuierlich erfasst, priorisiert und zur Fehlerbehebung bearbeitet. Fehlerbehebung und wiederholte Überprüfung passieren releaseübergreifend und werden nicht auf einen abschließenden Prüfpunkt vor Version 1.0 verschoben.

- Jeder Pull Request: Build, Unit-Tests, Integrations- und Regressionstests der betroffenen Module; Formatierung und statische Analyse.
- Debug und Release testen; ASan/UBSan, gezielt TSan für nebenläufige Komponenten. Parser-Fuzzing mit Ressourcenlimits.
- Linux-Matrix: mindestens Debian Stable und Ubuntu LTS; weitere Distributionen nach dokumentiertem Supportumfang. Compiler- und Qt-Versionen vorab prüfen; C++23-Features nur bei verfügbarer Toolchain.
- GUI-Tests headless sowie reale Wayland-/X11-Tests; Hardwaretests nicht durch Mocks als bestanden ausgeben.
- Datenbank-Upgrades mit alten Fixtures, Backup, Transaktionsrollback und beschädigten Dateien testen.
- Releases: signierte Tags/Prüfsummen nach eingerichteter Schlüsselverwaltung, SBOM, Drittanbieterhinweise, Installations- und Upgrade-Anleitung.
- GPL-Pflichten bei Weitergabe von Binärdateien erfüllen; Quellcode, Build-Skripte und Lizenztexte bereitstellen. Lizenz jeder Figur, Schrift, Datenbank und Engine separat prüfen.
- Keine kritischen Sicherheits- oder Datenverlustfehler in stabilen Releases. Bekannte nichtkritische Einschränkungen veröffentlichen.

## 6. Risikoregister

| Risiko | Gegenmaßnahme |
|---|---|
| Fehlerhafte Schachregeln | Perft, Referenzpositionen, Differentialtests, FIDE-Regelprüfung |
| UCI-Race-Conditions | Zustandsautomat, Request-Generationen, Prozessisolation, Fake-Engines |
| Datenverlust | atomare Speicherung, SQL-Transaktionen, Backup/Restore-Tests |
| Schlechte Datenbankskalierung | frühe Benchmarks, Indexstrategie, Streaming, Profiling |
| Zu großer Projektumfang | vertikale funktionsfähige Inkremente, Release-Gates, keine Platzhalter als fertig |
| Lizenzkonflikte | Lizenzinventar, Prüfung vor Integration, keine ungeklärten Assets |
| Unzuverlässige KI-Erklärungen | legale Varianten prüfen, Evidenz anzeigen, Unsicherheit kennzeichnen |
| Sicherheitsrisiken durch Engines/Plugins | explizites Vertrauen, isolierte Prozesse, optionale Sandbox, keine Shell-Interpolation |
| Unfaire Wettbewerbsvergleiche | gleiche Testbedingungen, dokumentierte Versionen, unabhängige Prüfung |

## 7. Dauerhafte Steuerung durch Codex

`AGENTS.md` enthält verbindliche Regeln. `ROADMAP.md` definiert Ziele. `docs/development/STATUS.md` enthält tatsächlichen Zustand und nächste Aufgaben. `CHANGELOG.md` dokumentiert ausgelieferte Änderungen. `docs/architecture/decisions/` enthält ADRs. `TESTING.md`, `PERFORMANCE.md`, `SECURITY.md`, `THIRD_PARTY_LICENSES.md` und `COMPETITIVE_MATRIX.md` werden laufend gepflegt.

Für jedes Arbeitspaket ein Issue mit ID, Ziel, Abhängigkeiten, Akzeptanzkriterien, Testplan, Nicht-Zielen und Status erstellen. Status: geplant / in Arbeit / blockiert / implementiert / verifiziert / veröffentlicht. Nur verifizierte Aufgaben abhaken. Testergebnisse mit Befehl, Umgebung und Ergebnis dokumentieren.

Codex darf eigenständig reversible Entscheidungen treffen. Keine Lizenzänderung, destruktiven Git-Befehle, Remote-Pushes, Veröffentlichung, Root-Installation oder externe Übertragung privater Daten ohne Zustimmung. Keine erfundenen Testergebnisse. Keine funktionslosen Menüpunkte als fertige Features ausgeben.

### Wiederverwendbarer Arbeitsauftrag

> Lies AGENTS.md, ROADMAP.md, ARCHITECTURE.md und docs/development/STATUS.md. Prüfe Repository, Git-Status und vorhandene Tests. Wähle das nächste nicht abgeschlossene Arbeitspaket, dessen Abhängigkeiten erfüllt sind. Definiere konkrete Akzeptanzkriterien, implementiere es vollständig, baue das Projekt, führe die relevanten Tests aus und behebe Regressionen. Aktualisiere Status, Roadmap, Changelog und ADRs. Dokumentiere nicht ausgeführte Tests und Blocker. Beginne keine neue Phase, bevor das Release-Gate erfüllt ist. Keine Veröffentlichung ohne Zustimmung.

## 8. Erster Sprint – sofort ausführbarer Auftrag

1. Repository und Toolchain inventarisieren; vorhandene Dateien erhalten.
2. AGENTS.md und Architektur-Dokumente erstellen; Lizenztext prüfen.
3. CMake-Targets für Core, GUI und Tests, Debug/Release-Presets und CI anlegen.
4. Bootstrap-Script für Debian mit Abhängigkeitsprüfung und optionaler Installation nach Zustimmung.
5. Position/Move-API, FEN und Zugerzeugung als unabhängigen Core entwickeln.
6. Perft und Spezialregeln testen, bevor die GUI Schachzüge ausführt.
7. Interaktives Brett, Undo/Redo, Themes und Übersetzungsgrundlagen integrieren.
8. Build, Tests und manuelle GUI-Prüfung dokumentieren; offene Regel- oder Plattformlücken nicht verschweigen.
9. 0.1-Gate prüfen und erst danach 0.2 vorbereiten.

## 9. Zeitplanung und offene Entscheidungen

Unverbindliche Planung für einen erfahrenen Entwickler mit KI-Unterstützung: 0.1–0.4 etwa 1–3 Monate, 0.5–1.0 weitere 5–12 Monate, 1.x–2.0 weitere 6–18 Monate, 3.0 weitere 12–24 Monate. Aufwand hängt stark von verfügbarer Arbeitszeit, Bibliotheken, Testhardware und Qualitätsanspruch ab. Keine Termingarantie.

Offen: Markenverfügbarkeit ZelyraChess, konkrete unterstützte Distributionen und Qt-Versionen, Auswahl und Lizenz des Chess Core, Rechte an Figurensätzen und Datenbeständen, verfügbare Vergleichslizenzen, DGT-Hardware, Release-Infrastruktur. Diese Punkte vor der jeweils betroffenen Phase klären. Die Roadmap ist Planung und belegt weder Implementierung noch Benchmarks; Ergebnisse sind im Status festzuhalten.

**Aktuelles Qualitätsrisiko:** Die geordnete Wiederherstellung läuft im Hintergrund, verwendet eine prozessübergreifende Sperre für kooperierende Instanzen mit manuellem Wiederholungsversuch bei unveränderter Partie; die Wiederherstellung nach hartem Prozessabbruch wird auf lokalem temporärem Dateisystem getestet; ausstehende Sicherungen können bei abruptem Abbruch verloren gehen und hängende Datei-I/O kann das reguläre Schließen verzögern; eine Statusmeldung weist darauf hin, beendet die Operation aber nicht. Latenzbudgets sind nicht gemessen.

## 10. Übergreifende Qualitätskontrollen (überführt in Phase 3.0 & 4.0)

Die früheren Post-3.0-Benchmark- und Architektur-Prüfpunkte sind vollständig in die verbindlichen Phasen **3.0.0**, **3.0.1**, **4.0** und **4.9** der Master-Roadmap 2.7–5.0 integriert:

- [~] Referenzhardware für Einsteiger- und Profilsysteme festlegen *(übernommen in **3.0.0**)*.
- [~] Such- und Importbenchmarks bei 100k, 1M, 10M und 100M Partien mit ≥5 Wiederholungen, Median/p95, kaltem/warmem Cache und Speicherpeak *(übernommen in **3.0.0** & **4.0**)*.
- [~] Materialisierte Suchseiten per A/B-Test sowie Vergleich SQLite vs. DuckDB/Parquet/kompakte Formate *(übernommen in **3.0.1**)*.
- [~] Leistungsbudgets aktualisieren, Engpässe optimieren und Rohdaten in `PERFORMANCE.md`, `docs/PERFORMANCE_BENCHMARKS.md` und `docs/development/STATUS.md` veröffentlichen *(übernommen in **3.0.1**, **4.0** & **4.9**)*.

**Abschlusskriterium:** Reproduzierbare Messungen auf den vereinbarten Rechnern, dokumentierte Verbesserungen und offene Grenzen; keine unbelegten Konkurrenz- oder Leistungsbehauptungen.
