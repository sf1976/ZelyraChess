# ZelyraChess – Master-Roadmap 0.1 bis 3.0

**Verbindlich:** Produkt- und Entwicklungsziele. Der Projektname lautet ZelyraChess. Die unten stehenden Punkte sind geplant; nur verifizierte Aufgaben werden abgehakt. Der tatsächliche Stand steht in [STATUS.md](docs/development/STATUS.md). **Lizenz:** GPL-3.0-or-later. **Plattform:** Linux First. **Stack:** C++23, Qt 6 Widgets, CMake/Ninja, SQLite, versionierte SQL-Dateien, UCI. Versionsnummern und Leistungsgrenzen sind Zielwerte.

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
- [ ] 0.7.13 Offizieller Datenpaketkatalog, Publisher-Schlüsselverwaltung und erstes verteilbares CC0-Partienpaket; HTTPS-Installation und Offlinepfad. Paketmanager, konfigurierbarer Katalog und Downloadtechnik sind vorhanden; offizieller Katalog, Erstanbieter-Vertrauensanker und CC0-Partienpaket fehlen weiterhin ([Arbeitspaket](docs/development/issues/0.7.13.md), GitHub-Issue #16).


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
- [x] 0.9.9 Optionales Syzygy-5-Steine-Paket als 1.2.1 umgesetzt und verifiziert; keine eigene v0.9.9-Veröffentlichung. PR [#35](https://github.com/sf1976/ZelyraChess/pull/35) in `main` gemergt; Debug 56/56, Release 57/57 und PR-CI [50591353295](https://github.com/sf1976/ZelyraChess/actions/runs/50591353295) bestanden.

**Release-Gate 0.9 (lokal erfüllt):** Aufgabenlösungen sind legal und enginegeprüft; alternative Lösungen und gespeicherter Fortschritt sind getestet; interne Stärkestufen werden nicht als FIDE-Elo ausgegeben. Debug und Release geprüft; [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) bestanden. Reale Desktop-Abnahme steht aus. [Bedienung](docs/training-studio.md)

**Datenpaket-Gate:** Für optionale Bestände gelten weiterhin getrenntes Hosting, HTTPS, feste Größenlimits, gepinnte SHA-256-Werte, abbrechbare Downloads und atomare Installation. Die Prüfung dieses Pakets läuft im Arbeitspaket 1.2.1; die Versionsnummer 0.9.9 wird nicht veröffentlicht.

### 1.0 – Professional Release

**Abhängigkeiten:** 0.1–0.9.

- [ ] 1.0.0 Feature-Freeze, UX-Audit, Fehlerbehebung, Datenkompatibilität
- [ ] 1.0.1 DEB, AppImage, Flatpak, Desktop-Integration, reproduzierbare Build-Anleitung
- [ ] 1.0.2 Benutzerhandbuch DE/EN, Barrierearmut, HiDPI, Wayland/X11
- [ ] 1.0.3 Release Candidate, externe Testphase, Sicherheits- und Lizenzprüfung
- [x] 1.0.4 Spielablauf-Restpunkte aus dem Funktionsaudit: zeitloses Spiel, Blitz-/Schnell-/Turnierpresets, explizites Unterbrechen/Fortsetzen und robuste Uhr-/Zugrücknahme-Konsistenz ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.4.md), [Bedienung DE/EN](docs/user-guide/game-clock.md))
- [x] 1.0.5 Vorgabepartien und Figuren-/Zugvorgaben; Zugvorschläge und Spieltrainer-Hilfen bleiben konfigurierbar ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.5.md), [Bedienung DE/EN](docs/user-guide/game-presets.md))
- [x] 1.0.6 EPD-Import/-Export und CSV-Export von Stellungstests ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.0.6.md), [Bedienung DE/EN](docs/user-guide/position-tests.md))

**Abschluss der Version 1.0:** Bereitstellung der vorgesehenen DEB-, AppImage- und Flatpak-Pakete sowie der DE/EN-Benutzerdokumentation. Kontinuierliche Tests, Prüfung von Fehlerberichten und Fehlerbehebung gelten für alle Entwicklungsphasen und Releases. Sie sind ein dauerhafter Entwicklungsprozess und kein einmaliges 1.0-Release-Gate. Bekannte Einschränkungen werden transparent dokumentiert.

### 1.1–1.4 – Professional Refinement

**Abhängigkeiten:** 1.0.

- [x] 1.1 Arbeitsbereiche, Tastaturbelegung, Mehrmonitor und Sitzungsprofile; Fachregister für Eröffnung, Endspiel und Training ([Arbeitspaket und lokale Verifikation](docs/development/issues/1.1.md), [Bedienung DE/EN](docs/user-guide/workspaces.md), [Quellcode-Release 1.1.0](docs/releases/v1.1.0.md))
- [ ] 1.2 Datenbank- und Importoptimierung, inkrementelle Indizes
- [x] 1.2 Eigenes Variantenbrett und Ergebnisbalken im Eröffnungsberater, Lichess-Token im Desktop-Schlüsselbund und native Fenstersteuerung für Anwendungsdialoge ([Arbeitspaket](docs/development/issues/1.2-opening-advisor.md), [Quellcode-Release 1.2.0](docs/releases/v1.2.0.md))
- [x] 1.2.1 Optionales Syzygy-5-Steine-Paket mit GUI-Download, Wiederaufnahme, Hashprüfung, sicherer Installation und Entfernen. Implementierung und reproduzierbare Assetvorbereitung sind nach PR [#35](https://github.com/sf1976/ZelyraChess/pull/35) in `main` und mit Debug 56/56, Release 57/57 sowie PR-CI [50591353295](https://github.com/sf1976/ZelyraChess/actions/runs/50591353295) verifiziert. v1.2.0 bleibt unverändert; v1.2.1 und sein Release-Asset sind noch nicht veröffentlicht ([Arbeitspaket](docs/development/issues/1.2.1-syzygy-package.md)).
- [ ] 1.3 optionale Lichess/Chess.com-Importe mit API-Limits
- [ ] 1.4 erweiterte Repertoire- und Gegnerberichte, Regressionen und UX-Verbesserungen
- [ ] 1.4.1 Multi-Stage-Zeitkontrollen, Uhrenanzeige für verbleibende/verstrichene Zeit, Sound/Ansage, Animationssteuerung und vollständige Spielpausen-Wiederherstellung
- [ ] 1.4.2 Analyse- und Engine-Bedienung vervollständigen: Engine-Wechsel während Analyse, persistente Engine-Profile, Lernfunktionen nur sofern Engine-seitig unterstützt
- [ ] 1.4.3 Eröffnungsbuch-Lernen, einstellbare Buchtiefe, Eröffnungs- und Endspielberater im Offlinebetrieb
- [ ] 1.4.4 Erweiterte Analyseprofile: ausgewählte Züge/Abschnitte und Seite, Zug-Ausschlüsse, Shootout, Matt-/Drohungsanalyse, Rückwärtsanalyse, Knoten-/Geschwindigkeitsdaten und exportierbare Kommentare
- [ ] 1.4.5 Partieeditor-Erweiterungen: Historienvergleich, Varianten zwischen Partien kopieren/zusammenführen, Lesezeichen, Notiz- und Kommentierungsvorlagen

**Release-Gate:** Offline-Kern bleibt unabhängig; keine Analysehilfe für laufende Online-Partien; messbare Verbesserung gegenüber 1.0.

### 1.5 – Explainable Chess

**Abhängigkeiten:** 1.4.

- [ ] 1.5.0 deterministische Stellungsmerkmale und taktische Motive
- [ ] 1.5.1 evidenzbasierte Zugerklärungen mit legalen Varianten
- [ ] 1.5.2 optionale lokale/externe Sprachmodelle, explizite Einwilligung für externe Daten
- [ ] 1.5.3 personalisierte Lernempfehlungen, Engine-gestützte Validierung
- [ ] 1.5.4 strategische/taktische Stellungsvisualisierung, Engine-Konsens/Gegenprüfung und adaptive Vertiefung unsicherer Analysen
- [ ] 1.5.5 fortgeschrittene Mustererkennung: Wendepunkte, einzige Züge, Festungen, Opferarten und Fehlertoleranz mit ausgewiesener Unsicherheit
- [ ] 1.5.6 Triple-Brain-Analyse und Vergleich von Suchparametern mit getrennter Engine-Provenienz

**Release-Gate:** Keine illegalen Varianten in freigegebenen Erklärungen; Unsicherheit sichtbar; vollständig offline nutzbare Basiserklärungen; menschliche Stichprobenprüfung.

### 1.6–1.9 – Advanced Platform

**Abhängigkeiten:** 1.5.

- [ ] 1.6 lokale Worker und priorisierte Ressourcenplanung
- [ ] 1.7 Netzwerk-Worker, TLS, Authentifizierung, Job-Leases und Wiederanlauf
- [ ] 1.8 versioniertes Plugin-Protokoll, Prozessisolation und SDK-Beispiele
- [ ] 1.9 elektronische Bretter (zuerst ein dokumentiertes DGT-Modell), Zugabgleich und Wiederverbindung

**Release-Gate:** Netzwerkausfall ohne Verlust bestätigter Ergebnisse; Plugin-Fehler isoliert; keine ungeprüften Remote-Befehle; Hardwaretests oder ausdrücklich ausgewiesene Testlücken.

### 2.0 – Beyond Shredder

**Abhängigkeiten:** 1.9.

- [ ] 2.0.0 Vergleichsmatrix mit konkreten Shredder-Versionen und Plattformen
- [ ] 2.0.1 Vergleichsbenchmarks und Nutzeraufgaben
- [ ] 2.0.2 Schließen kritischer Funktionslücken, Stabilitäts- und UX-Sprint
- [ ] 2.0.3 Veröffentlichung nachvollziehbarer Vergleichsergebnisse

**Release-Gate:** Alle vereinbarten Kernworkflows mindestens gleichwertig; nachweisbarer Vorteil in mindestens drei Kernbereichen; keine kritischen Regressionen. Bei Nichterreichen Releaseziel verschieben.

### 2.1–2.9 – ChessBase/Fritz Challenger

**Abhängigkeiten:** 2.0.

- [ ] 2.1 skalierbare Positions- und Mustersuche
- [ ] 2.2 Spieleridentitäten, Turniernormalisierung, Datenbereinigung
- [ ] 2.3 professionelle Gegnerdossiers und Repertoireberichte
- [ ] 2.4 Trainerbibliotheken, Aufgabenpakete und Schülerprofile lokal
- [ ] 2.5 erweiterte Berichte und druckbare Partiekommentare
- [ ] 2.6 optionale verschlüsselte Synchronisation mit Konfliktlösung
- [ ] 2.7 Windows-Port
- [ ] 2.8 macOS-Port
- [ ] 2.9 SDK-Stabilisierung, Import/Export-Interoperabilität
- [ ] 2.9.1 DGT- und weitere externe Brettadapter nach Geräte-/Protokolltests; Live-Partieübertragung über Dateien mit sicherem inkrementellem PGN-Import
- [ ] 2.9.2 Kompatibilitätsprüfung für Legacy-CBF und weitere proprietäre Formate; Unterstützung nur bei rechtlich und technisch geklärter Grundlage

**Release-Gate:** Großdatenbank-Benchmarks; reproduzierbare Berichte; Datenschutz- und Sync-Konflikttests; native Paket- und GUI-Tests auf jeder unterstützten Plattform.

### 3.0 – Professional Chess Platform

**Abhängigkeiten:** 2.9.

- [ ] 3.0.0 integrierte Arbeitsabläufe für Spieler, Trainer und Engine-Entwickler
- [ ] 3.0.1 unabhängige Qualitätsprüfung und Wettbewerbsvergleich
- [ ] 3.0.2 stabile öffentliche Schnittstellen, Upgrade- und Supportstrategie
- [ ] 3.0.3 Release, Dokumentation und langfristige Wartung
- [ ] 3.0.4 Export von Stellungstest-/Analyseergebnissen und vollständiger Funktionsabgleich mit [FEATURE_ROADMAP.md](docs/FEATURE_ROADMAP.md)

**Release-Gate:** Veröffentlichte Vergleichsmatrix gegen konkrete Fritz-/ChessBase-Versionen; dokumentierte Stärken und verbleibende Lücken; keine unbelegte Marktführerschaft behaupten.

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

## 10. Post-3.0: Qualitätskontrollen und Verbesserungen

Nach 3.0 folgt ein eigener Validierungs- und Optimierungsabschnitt auf dokumentierter, leistungsfähiger Referenzhardware. Diese Prüfungen werden nicht als schon erreicht dargestellt und blockieren die funktionalen Zwischenreleases nicht.

- [ ] Referenzhardware für Einsteiger- und Profilsysteme festlegen (CPU, Kerne, RAM, Massenspeicher, Distribution, Kernel, Qt und SQLite); Vergleichsgeräte und Testdatum dokumentieren.
- [ ] Such- und Importbenchmarks mit realistischen Datensätzen bei 100k, 1M, 10M und 100M Partien wiederholen; Cachezustand, CPU-Last, Stromprofil und Hintergrunddienste dokumentieren.
- [ ] Mindestens fünf Wiederholungen, Median und geeignetes p95 berichten; kalte und warme Caches trennen; Speicherpeak kontinuierlich messen.
- [ ] Materialisierte Suchseiten per kontrolliertem A/B-Test auf 100k/1M/10M bewerten; Treffer, Sortierung und Pagination gegen Referenz prüfen.
- [ ] SQLite, DuckDB/Parquet und mögliche kompakte Datenbankformate mit identischen Daten und Suchfällen vergleichen.
- [ ] Darauf basierend Leistungsbudgets aktualisieren, Engpässe priorisieren, Optimierungen umsetzen und dieselbe Testsuite wiederholen.
- [ ] Ergebnisse, Rohdaten, Hardwareinventar und verbleibende Einschränkungen in `PERFORMANCE.md`, `docs/PERFORMANCE_BENCHMARKS.md` und `docs/development/STATUS.md` veröffentlichen.

**Abschlusskriterium:** Reproduzierbare Messungen auf den vereinbarten Rechnern, dokumentierte Verbesserungen und offene Grenzen; keine unbelegten Konkurrenz- oder Leistungsbehauptungen.
