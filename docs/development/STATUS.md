# Entwicklungsstand

Stand vom 22. Dezember 2026 · **[v3.3.0](../releases/v3.3.0.md)**

## Release v3.3.0 (Professionelle, gruppierte Werkzeugleiste)

- Werkzeugleiste in vier Gruppen (Partie | Brett | Gegner & Analyse | Export) mit Symbol-Buttons, Tooltips mit Tastenkürzel und einem gemeinsamen Export-Dropdown statt zwei Einzelbuttons.

## Release v3.2.9 (Zugliste-Buttons nicht mehr abgeschnitten & aufgeräumte Menüs „Ansicht“ + „Datenbank“)

- Zuglisten-Buttons (`↑ N → 1` / `↓ 1 → N`, `♞ Figuren` / `Klassisch`) ohne Text-Abschnitt gestaltet sowie die Menüs **Ansicht** und **Datenbank** logisch gruppiert und entschlackt.

## Release v3.2.8 (Duale Anzeige: spiegelsymmetrische Bretter ohne Tab-Versatz)

- Partie-Tableiste und Rahmen in der dualen Anzeige ausgeblendet sowie identische Leisten für geschlagene Figuren auch in der Schwarz-Ansicht ergänzt – beide Schachbretter stehen exakt bündig auf derselben Höhe und in voller identischer Größe.

## Release v3.2.7 (Einstellbare Zugliste & aufgeräumtes Menü „Partie“)

- Zugliste jetzt direkt umschaltbar zwischen *Von oben nach unten (1 → N)* und *Von unten nach oben (neuester Zug oben)* sowie zwischen *Mit Figurensymbolen* und *Klassische Zugliste*; Menü **Partie** logisch in vier Untermenüs gruppiert.

## Release v3.2.6 (Flexible, verschiebbare Schachuhr-Boxen rund um das Hauptbrett)

- Schachuhren lassen sich wahlweise aus der Statusleiste entfernen und als 2 Uhr-Boxen rechts (Weiß oben, Schwarz darunter), links (untereinander), oben (nebeneinander) oder unten (nebeneinander) am Hauptbrett anzeigen — direkt per Mausziehen (verschiebbar), Rechtsklick-Menü oder unter *Ansicht → Schachuhr-Position*.

## Release v3.2.5 (Duale Anzeige: wahlweise rechte Spalte & exakt gleich große Bretter)

- Rechte Spalte in der dualen Anzeige standardmäßig eingeblendet und jederzeit per Klick („Rechte Spalte aus / ein“) bzw. unter *Ansicht → Rechte Spalte in dualer Anzeige* umschaltbar; beide Schachbretter werden in beiden Modi pixelgenau gleich groß gehalten.

## Release v3.2.4 (Dunkles Design: Analyse-Kontrast & `Log`-Reiter)

- Theme-adaptive, kontrastreiche `+`/`-`-Bewertungsfarben in den MultiPV-Analyse-Linien für dunkles (`#4ade80` / `#f87171`) und helles Design (`#15803d` / `#b91c1c`) sowie Integration des Engine-Protokolls als eigener **`Log`**-Reiter in der rechten Spalte (mit Abdocken-Funktion).

## Release v3.2.3 (Zugliste: rechtsbündige Figurensymbole)

- `MoveFigurineDelegate`: Figurensymbole in der Zugliste exakt rechtsbündig senkrecht untereinander in der Weiß- und Schwarz-Spalte ausgerichtet.

## Release v3.2.2 (Hotfix MultiPV-Linienauswahl `3 → 2 → 4`)

- MultiPV-Auswahl im rechten Bereich als direkt klickbares Dropdown (`1 Linie` … `5 Linien`) mit sofortiger automatischer Neuberechnung beim Hochstellen; mit echtem Stockfish (`3 → 2 → 4`) in `board_tests` verifiziert.

## Release v3.2.1 (Design-Feinschliff, DE-Übersetzung & Engine-Optionen)

- Vollständige deutsche Übersetzung für Trainer-/Schul-/Vereinsmodus & Prüfungseditor (`QObject`-Kontext korrigiert, 0 fehlende Strings), professionell gruppierter Engine-Optionen-Dialog mit Erklärungen & Suchfilter sowie Zahnrad-Symbol (`⚙`) rechtsbündig in der Registerzeile der rechten Spalte.

## Release v3.2.0 (SpinBox-Up-Fix & Phase 3.2 Prüfungseditor / Prüfungsmodus)

- Fix: `QSpinBox`-Up-Button-Geometrie global in `theme_controller.h` behoben und per echtem Mausklick-Test (`SC_SpinBoxUp`/`SC_SpinBoxDown`) in `board_tests` verifiziert.
- Phase `3.2` vollständig umgesetzt und automatisiert getestet (`phase_3_2_tests`, `board_tests`): visueller Prüfungseditor, gewichtete Fragepools, eingefrorene SHA-256-Prüfungsrevisionen, deterministische Ziehung, manuelle Nachbewertung mit Audit-Log, druckbare PDF-/HTML-Prüfungsbögen und protokollierter Prüfungsmodus mit Engine-Sperre & klarer Offline-Grenze.

## Release v3.1.2 (Design-Feinschliff rechtes Panel & Layout-Vorlagen)

- Theme-adaptiver Bewertungsbalken (Grün im Standarddesign, dynamisch bei jedem Farbwechsel), voll les-/bedienbare `Linien: 1–5`-SpinBox, schlanke Engine-Statuszeile, größere `10,5 pt`-Schrift für Analyse-Linien sowie Export/Import des eigenen Standard-Layouts (`zelyra-layout/v1`).

## Release v3.1.1 (Hotfix MultiPV-Analyse)

- Fix: Sofortiger Analyseabbruch („Could not start analysis.“) behoben; realer Stockfish-MultiPV-End-to-End-Test (`#1`, `#2`, `#3` gleichzeitig im rechten Panel) in `board_tests` bestanden.

## Release v3.1.0 (MultiPV-Analyse-Linien & Phase 3.1 Trainer-/Schul-/Vereinsmodus)

- Mehrere Analyse-Linien (MultiPV 1–5, Standard 3) direkt im rechten Analyse-Panel inkl. mehrzeiliger Bewertung/Tiefe/Züge und abgestufter Kandidatenzug-Pfeile (`board_tests::v310RightPanelMultiPvAndAcademyMode`).
- Phase `3.1` vollständig umgesetzt und automatisiert getestet (`phase_3_1_tests`, `board_tests`): lokaler Trainer-, Schul- & Vereinsmodus mit Rollen, Gruppen/Schülern, Hausaufgaben mit Fristen, individuellen Lernplänen, PDF-/HTML-Arbeitsblättern mit Schachdiagrammen, SHA-256-Backup/Restore und rückstandsfreier Einzellöschung.

## Release v3.0.0 (Phase 3.0 — Stabilitätsmeilenstein komplett)

- Abgeschlossen und verifiziert (`phase_3_0_tests`, `benchmark_suite_v3`, `database_tests`, `board_tests`):
  - `3.0.0`: Reproduzierbare Referenzbenchmark-Suite (`benchmark_suite_v3` & `scripts/run-v3-benchmarks.sh`) mit real gemessenen 100.000-Partien-Ergebnissen (5 Wiederholungen, Median/p95, Kalt/Warm, kontinuierlicher RSS-Peak) in `PERFORMANCE.md`.
  - `3.0.1`: Kontrollierter 15-Runden-A/B/C-Speicher-/Index-Architekturvergleich (`WAL+64M+mmap+AS MATERIALIZED` 2,53× schneller beim Paged-Join; 2-Byte-Binär-Zugblock `1,91 MiB` / `0,08 ms` Scan) sowie sichere SQLite-Cache-Optimierung in `database.cpp`.
  - `3.0.2`: 10-Punkte-Scid-Workflow-Audit (`workflow_audit_fixture.pgn`, `phase_3_0_tests`) und aktualisierte `COMPETITIVE_MATRIX.md` mit offen ausgewiesenen Lücken.
  - `3.0.3`: Automatisierte Schema-Upgrades v1/v4/v7 → v8, Langzeit-Wartungsplan & stabile `v1`-Schnittstellenverträge (`LTS_AND_MAINTENANCE.md`), aktualisiertes DE/EN-Handbuch (`docs/user-guide/index.md`) und Linux-Paketabnahme (`DEB`, `AppImage`, AppStream-Metadaten, APT).

## Release v2.9.0 (Phase 2.9 – Hardware-Ökosystem, Live-Broadcast & Altformate)

- Abgeschlossen und automatisiert getestet (`phase_2_9_tests`, `board_tests`): `2.9.2` (Multi-Brett-Turnier-Broadcast mit Live-Brettern, Live-Tabelle, Vorschau & SQLite-Archivierung), `2.9.3` (Einzelbewertung proprietärer Altformate `CBF`/`CBH`/`CTG`/`SI4`/`SI5` inkl. sicherer Read-Only-Format-Probe und Migrationshinweis).
- Software-, Protokoll-, Transport- & UI-seitig vollständig umgesetzt und automatisiert getestet (`phase_2_9_tests`, `board_tests`): `2.9.0` (DGT-Seriell-Transport `9600 8N1`, DGT-Uhr `0x8d`, Zugableitung & `ElectronicBoardDialog`) und `2.9.1` (Millennium ChessLink, Certabo RFID, Chessnut Nibble-Parser). Physische Hardwareabnahme bleibt mangels realem Gerät ehrlich als `[~]` / `hardwareVerified = false` für Community-Tester offen ([DGT_ADAPTER.md](../hardware/DGT_ADAPTER.md)).

## Release v2.8.0 (Phase 2.8 komplett)

- Abgeschlossen und automatisiert getestet (`phase_2_8_tests`, `position_search_tests`, `extensions_and_ops_tests`, `board_tests`): `2.8.0` (Reparatur & Reindex mit Pflicht-Backup), `2.8.1` (Ähnlichkeits- & Motivsuche), `2.8.2` (Zentrale Berichts-Engine `zelyra-report/v1` HTML/JSON/CSV), `2.8.3` (Interoperabilitäts-Prüfsuite & Formatdokumentation).

## Release v2.7.0 (Phasen 1.6–1.9 & Master-Roadmap 2.7–5.0)

- Abgeschlossen und automatisiert getestet (`extensions_and_ops_tests`, `analysis_manager_tests`, `database_batch_analyzer_tests`, `board_tests`): `1.6.0`, `1.6.1`, `1.7.0`, `1.7.1`, `1.8.0`, `1.8.1`, `1.8.2`, `1.9.1`, `1.9.2`, `1.9.3`.
- Teilweise umgesetzt / Hardware offen: `1.9.0` (DGT-Adapter-Schnittstelle & binärer Stream-Parser inkl. legaler Zugableitung implementiert und protokollarisch getestet; reale DGT-Hardwareabnahme auf physischem Gerät in Phase `2.9.0` der Master-Roadmap 2.7–5.0 übernommen).
- Master-Roadmap in `ROADMAP.md` auf **0.1 bis 5.0** fortgeschrieben: alle historischen Punkte aus 0.1–2.7 sind sauber als `[x]` (abgeschlossen) oder `[~]` (teilweise umgesetzt / übernommen) markiert; alle offenen und zukünftigen Ziele sind strukturiert in die Phasen **2.8 → 5.0** überführt.

## Release v2.6.1

- Fix: Linke und rechte Dock-Spalten nach Wechsel aus Schachvarianten oder Xiangqi zurück zum Standardbrett wiederhergestellt und frei verschiebbar (`ActivePageStackedWidget` + `saveState`/`restoreState`).
- Fix: Untermenü „Datenbank → Datenpakete & Schlüssel“ (`dataPackagesSubMenu`) wird sauber wiederverwendet und enthält ab Start alle 6 Paket-/Schlüsselaktionen.
- Überarbeiteter Spielstärke-Dialog mit klarer Aussage zur Engine-spezifischen Gültigkeit, unterstützten UCI-Optionen (`UCI_LimitStrength`, `UCI_Elo`, `Skill Level`), 5 Profilen sowie eigener Ziel-Elo- und Skill-Level-Eingabe.
- Generalüberholte Duplikaterkennung & Datenbereinigung (Roadmap 2.2.1): Datenbank-Auswahl, Auto-Scan, getrennte Exakte Zug-Duplikate und Wahrscheinliche Metadaten-Duplikate, Behalten/Duplikat tauschen, Sammel-Zusammenführung und Papierkorb-Aktionen.

## Release v2.6.0

- Vergrößerte Leisten der geschlagenen Schachfiguren oben und unten (`44 px`, `32×32 px` SVG-Figuren, größere Schrift `12 pt`/`11 pt`) sowie größere Zuglisten-Symbole (`32 px` bei `44 px` Zeilenhöhe) und größere Zuglisten-Schrift (`10,5 pt`).
- Roadmap 2.1.1: Exakte Endspieltyp-Suche (`EndgameType`) für 10 Endspieltypen in Datenbanksuche und `PositionSearchDialog`.
- Roadmap 2.5.1 (Partieberichte): Strukturierte HTML- und JSON-Partieberichte (`zelyrachess-game-report/v1`) mit Provenienz, Genauigkeit/ACPL und persönlichen Zugnotizen.
- Roadmap 2.9.2 (Live-PGN): Schreibgeschützter, größenbegrenzter Live-PGN-Datei-Watcher (`QFileSystemWatcher` + Fallback-Timer) zum inkrementellen Verfolgen laufender PGN-Übertragungen.

## Früherer Stand (v1.3.6)

## Roadmap-Erweiterung für Lernen und Ausbildung

Die Lernroadmap plant auf Basis des lokalen Trainingsstudios ein Lernzentrum, optionale Aufgabenbibliotheken, interaktive Schachbücher, reproduzierbare Prüfungen, eigene Diplomstufen, adaptive Pläne und späteren lokalen Trainerbetrieb. Es handelt sich um geplante Funktionen. Die vorhandenen Lernfunktionen und aktuellen Quell-/Lizenzprüfungen stehen in [Trainingsstudio](../training-studio.md) und [Lernquellen](learning-sources.md).

## In Entwicklung nach 1.2.0

- v1.3.6 behebt den Import langer PGN-Zugformen und prüft alte Importstände beim nächsten Import erneut. Der große Bibliotheksdownload ist fortsetzbar. Hinzu kommen Einstellungen unter Datei, kumulative Update-Hinweise, Vollbild für neue Partien, der erweiterte Engine-Dialog und 500 Offline-Aufgaben. [Abnahme](issues/1.3.6.md) · [Release-Hinweise](../releases/v1.3.6.md)
- Beim Quellcode-Update auf v1.3.6 zeigt die Release-Seite den Installationsschritt für Qt Multimedia. Der Quellstand ergänzt die Build-Diagnose und die Prüfung von Installationspfaden mit Leerzeichen. [Nachprüfung](issues/1.3.6.md#nachprüfung-des-quellcode-updates)
- v1.3.2.1 behebt Probleme bei Turnierstart und Wiedergabe. Die Release-CI einschließlich Wayland-Smoke ist bestanden. [Release-CI](https://github.com/sf1976/ZelyraChess/actions/runs/50638701994) · [Arbeitspaket](issues/1.3.11.md)
- v1.3.3 verbindet die gemeinsame Partiensuche aus Arbeitspunkt 1.3.3 mit der Updatekorrektur für drei und vier Versionsbestandteile. Die Suche liest bestehende SQLite-Schemata direkt und durchsucht bei Bedarf Kommentare, Varianten und PGN-Tags mit dem vorhandenen PGN-Parser. [Suche](issues/1.3.3.md) · [Updater](issues/update-version-components.md) · [Release-Hinweise](../releases/v1.3.3.md)
- v1.3.4 behebt das Schließen und Wiederherstellen mehrerer Partie-Tabs. Nach dem Schließen des letzten Tabs erscheint die Grundstellung. Die Partiensuche erhält Seiten, Sortierung, Spaltenauswahl, Mehrfachauswahl, gespeicherte Abfragen, Verlauf und logische Filterregeln. [Abnahme](issues/1.3.4.md) · [Release-Hinweise](../releases/v1.3.4.md)
- v1.3.5 schließt die lokalen 1.3-Arbeitspakete ab. Die Partiebibliothek bietet fortsetzbaren PGN-Import, Vergleichsvorschau, Herkunftsdaten, Stellungssuche und Export. Dazu kommen Engine-Studio und Spielsignale. Arbeitspunkt 1.3.8 liefert den Plan für spätere Online-Importe. [Abnahme der Partiebibliothek](issues/1.3-abschluss.md) · [Online-Importplan](issues/1.3.md) · [Release-Hinweise](../releases/v1.3.5.md)
- Das optionale Syzygy-Paket wird von zelyra.eu geladen. Im Live-Test wurden der Bytebereich ab einem vorhandenen 4096-Byte-Teilarchiv und die Installation aller 220 Dateien geprüft. [Arbeitspaket](issues/1.2.1-syzygy-package.md)

- v1.3.1 ist veröffentlicht. Debug, Release, Sanitizer, Fuzzing und Wayland-CI bestanden; DEB, AppImage und Flatpak sind mit SHA256-Datei verfügbar. Umbenennen/Ersetzen einer registrierten Datenbank bleibt als 1.3.1 offen. [Release](https://github.com/sf1976/ZelyraChess/releases/tag/v1.3.1) · [Release-Hinweise](../releases/v1.3.1.md) · [Arbeitspaket](issues/1.3.1.md)

- Der Online-Katalog stellt sechs Datensätze mit insgesamt 5,8 GB auf zelyra.eu bereit. ZelyraChess lädt die Auswahl, prüft die Dateiintegrität und aktiviert die Daten in der passenden lokalen Funktion. Eigene PGNs und aktuelle Partien bleiben in der privaten Partiedatenbank. [Öffentlicher Katalog](https://zelyra.eu/downloads/zelyrachess-library/index.html) · [Arbeitspaket](issues/1.3-library.md)
- Die zentralen Einstellungen bieten drei Figurensätze, zwei konfigurierbare Feldfarben und eine Vorschau je Brettprofil. Das Anwendungsthema ist appweit. [Arbeitspaket](issues/1.3-appearance.md)

- Die lokale Bibliothek aktiviert fertig abgelegte Bücher, Tablebases und Spielarchive. PGN-Sammlungen lassen sich im Hintergrund ganz oder als Stichprobe in eine lokale Datenbank übernehmen. [Bedienung](../local-data-library.md)
- Schema v5 führt eine dauerhafte Warteschlange für ausstehende Stellungsindizes ein. Ein abgebrochener Durchlauf übernimmt bereits bestätigte Batches. Der blockweise PGN-Import und die Datenbankintegration sind lokal verifiziert. Fünf gepaarte Läufe zeigen auf 25.000 synthetischen Zweizugpartien eine um 27,0 % kürzere Importzeit gegenüber v1.2.0; reale große Archive bleiben separat zu messen. [Arbeitspaket](issues/1.2.md) · [Messung](../../PERFORMANCE.md)

## Release v1.2.0

- Anwendungsdialoge erhalten die regulären Fenstersteuerungen. Strg+Umschalt+M schaltet im aktiven Dialog zwischen maximierter und normaler Ansicht um.
- Der Eröffnungsberater zeigt ein eigenständiges Variantenbrett, Buchgewichte und Ergebnisbalken. Die lokale Datenbank und Lichess liefern getrennte Abfragen zur dargestellten Stellung. Der Linux-Desktop-Schlüsselbund kann den Lichess-Token für spätere Sitzungen speichern. [Bedienung](../opening-and-endgame.md#eröffnungsberater) · [Arbeitspaket und Prüfung](issues/1.2-opening-advisor.md)

## Release v1.1.0

- Studio-Layout, Brettfokus und Partieanalyse sind im Ansichtsmenü abrufbar. Benannte Sitzungsprofile speichern Dockpositionen, Fenstergeometrie, Analyseregister, Anzeigeeinstellungen und Tastenkürzel. Eröffnung, Endspiel und Training haben eigene Register. [Arbeitspaket](issues/1.1.md) · [Bedienung DE/EN](../user-guide/workspaces.md)
- Pull Request #34 integrierte die Arbeitsstände 1.0.4 bis 1.1 auf Basis von v0.9.8 in `main`. GitHub Actions prüfte Debug, Release, Core- und GUI-Sanitizer, Fuzzing und den Wayland-Smoke-Test. [Pull Request #34](https://github.com/sf1976/ZelyraChess/pull/34) · [CI-Lauf](https://github.com/sf1976/ZelyraChess/actions/runs/50582820284)
- Die Veröffentlichung umfasst den Quellcode. Die Roadmap führt Distributionspakete und die externe Testphase als offene Aufgaben. [GitHub-Release](https://github.com/sf1976/ZelyraChess/releases/tag/v1.1.0)

## Integration von 0.9.8 mit 1.0.4 bis 1.0.6

- Der Merge `43cb501` verband v0.9.8 mit den Schachuhr-, Vorgabe- und EPD-Arbeitspaketen. Unter Debian 13 mit Qt 6.8.2 und GCC 14.2 bestanden in Debug 56/56 und in Release 57/57 CTest-Einträge. [Merge auf GitHub](https://github.com/sf1976/ZelyraChess/commit/43cb501)

## Lokaler Entwicklungsstand – 1.0.5

- „Neue Partie“ unterstützt Materialvorgaben, benutzerdefinierte FEN, legale Zugfolgen und eine lokale Vorgabenbibliothek. Die Partie beginnt nach der Zugfolge mit der gewählten Uhr und Engine-Spielstärke. [Arbeitspaket](issues/1.0.5.md)

## Lokaler Entwicklungsstand – 1.0.6

- „Datei → Stellungstests…“ bietet EPD-Import und -Export sowie CSV-Export von Testdefinitionen. Der Dialog prüft Dateigröße, Operationen und legale SAN-Züge. [Arbeitspaket](issues/1.0.6.md)

## Lokaler Entwicklungsstand – 1.0.4

- Auf Basis von v0.9.7 unterstützen Partien im Hauptfenster eine tabbezogene Pause. Zeitlose Partien können ebenfalls unterbrochen werden. Ein Zug nach Flagfall wird vor einer Stellungsänderung abgefangen.
- Die Bedenkzeit bei Rücknahme und Wiederholung folgt dem Variantenbaum. Die Bronstein-Verzögerung bleibt nach einer Pause anteilig erhalten. Die bestehenden Zeitvorgaben behalten ihre gespeicherten Werte, Schnellschach 15+10 ergänzt die Auswahl.
- Die [Prüfergebnisse](issues/1.0.4.md) und die [Bedienung DE/EN](../user-guide/game-clock.md) sind dokumentiert. Die Wiederherstellung von Restzeiten und Spielpausen nach einem Neustart ist in 1.4.1 vorgesehen.

## Verifizierter Stand – Release v0.9.8

- Der Release-Merge `c8ef160` enthält auch die vorbereiteten Arbeitsstände 0.7.10–0.7.12 und 0.8.0–0.9.6. [Pull Request #32](https://github.com/sf1976/ZelyraChess/pull/32)
- Das Standard-Polyglot-Buch wird deterministisch aus 3.865 gepinnten CC0-Lichess-Referenzlinien gebaut. Es enthält 8.192 Records; seine Gewichte sind Linienüberlappungen, keine Partiestatistik. Beim ersten Öffnen der Buchverwaltung wird die Datei atomar in den beschreibbaren Benutzerbereich kopiert. Ein vorher gewähltes Buch bleibt unangetastet.
- Die Standarddistribution enthält 35 Syzygy-WDL- und 35 DTZ-Dateien für Standardschach mit drei oder vier Figuren. Die automatische Standardpfadwahl respektiert gespeicherte Nutzerpfade, einschließlich einer bewusst leeren Liste.
- Herkunft, Rechtehinweis, Bytezahlen und SHA-256-Werte sind für jeden Datenbestand dokumentiert. Die Datendateien werden nicht als GPL-Code gekennzeichnet.
- Linux Mint 22.3, GCC 13.3.0, CMake 3.28.3, Ninja 1.11.1, Qt 6.4.2, SQLite 3.45.1: Debug CTest **53/53** und Release CTest **54/54** bestanden; Release enthält `perft_deep`. `application_version` meldet 0.9.8.
- Buch-Regeneration ergab dieselbe SHA-256-Prüfsumme; `scripts/validate-bundled-chess-data.py` prüfte 70 Tablebase-Dateien, 4.346.080 Bytes und alle SHA-256-Werte. Release-Installation unter `/tmp/zelyra-0.9.8-install` enthielt alle Daten und startete mit Versionsausgabe 0.9.8.
- Remote verifiziert: PR-Run [50580588719](https://github.com/sf1976/ZelyraChess/actions/runs/50580588719) und Release-Run [50581466489](https://github.com/sf1976/ZelyraChess/actions/runs/50581466489) bestanden Debug, Release, Core-/GUI-Sanitizer, Fuzzing und Wayland; der Release-Run veröffentlichte [v0.9.8](https://github.com/sf1976/ZelyraChess/releases/tag/v0.9.8). PR #32 ist in `main` gemergt.
- Der lokale optionale SAN-Differentialtest war nicht registriert, weil `python-chess` nicht installiert war; Remote-CI installierte die festgelegte Referenzversion. Eine manuelle Desktop-Abnahme auf Wayland/X11 wurde lokal nicht durchgeführt.
- Nächster Schritt 0.9.9: größere optionale Datenbestände separat hosten und eine hashgeprüfte, unterbrechbare GUI-Installation samt Entfernen/Fehler-Rollback ergänzen. Diese Funktion ist noch nicht implementiert.

## Verifizierter Stand – Release v0.9.7

- Umgesetzt: Analyse-Dock mit persistenten Registern Stellung/Partie/Engines; Engine-Menü in vier Gruppen; alle Engine-Aktionen besitzen eindeutige Tastenkürzel. Eine GUI-Regression prüft Menüebenen, Gruppierung und Kürzel.
- Umgesetzt: „Ziehe jetzt“ stoppt die laufende Suche kontrolliert und übernimmt den legal validierten UCI-Bestzug. Danach sucht dieselbe Engine-Farbe auf Tiefe 1, bis die Option ausgeschaltet oder eine neue Partie gestartet wird.
- Umgesetzt: zeitgesteuerte Engine-Züge erhalten echte Restzeiten und Inkremente. Die Spielstärkebegrenzung wird als Tiefenlimit übertragen und verkürzt nicht mehr künstlich die gemeldete Uhr.
- Umgesetzt: Flagfall zeigt „Partie beenden“ oder „Ohne Zeit fortsetzen“. Bei Ende wird das Uhr-Ergebnis als PGN-Resultat gespeichert; eine Fortsetzung setzt die Uhr für diese Partie aus.
- Umgesetzt: automatisch gespeicherte lokale „Eigene Partien“ mit Liste/Laden; ausgewählte PGNs aus „Geteilte Partien“ lassen sich in einem neuen Partietab öffnen.
- Umgesetzt: große Funktionsdialoge sind maximierbar und verfügen über den nativen Größenänderungsgriff. GUI-Regressionen decken Trainingsstudio, Eröffnungsberater, Endspielberater, Engine-Labor und Stellungseditor ab.
- Lokal verifiziert auf Linux Mint 22.3 mit Qt 6.4.2: Debug-Build erfolgreich, CTest **52/52** bestanden (103,28 s); Release-Build erfolgreich, CTest **53/53** bestanden (102,09 s, davon `perft_deep` 53,79 s). Enthalten sind GUI-Regressionsprüfungen, `application_version` und Stockfish-Differentialtest. `git diff --check` ist erfolgreich.
- Remote verifiziert: Release-Run [50572058138](https://github.com/sf1976/ZelyraChess/actions/runs/50572058138) bestand Debug, Release, Core-Sanitizer, GUI-ASan/UBSan, Fuzzing und Wayland-Smoke-Test und veröffentlichte v0.9.7. PR-Run [50573038393](https://github.com/sf1976/ZelyraChess/actions/runs/50573038393) bestand dieselbe Matrix; PR #31 ist gemergt.
- Lokal installiert unter `/home/stefan/.local`; `/home/stefan/.local/bin/zelyrachess --version` meldet `ZelyraChess 0.9.7`. Eine manuelle Desktop-Abnahme auf Wayland/X11 wurde lokal nicht durchgeführt; CI führte den Wayland-Smoke-Test aus. Laufzeiten sind keine Hardware-Performance-Benchmarks.
- Datenbankstand: SQLite-Kern mit PGN-Streamingimport/-export, Metadatenfiltern, Positions-/Materialsuche, Sammlungen, Analysepersistenz, mehreren Datenbanken, Sicherung und Paketdaten. GUI: Datenbankkatalog, Gegner-Vorbereitung, „Eigene Partien“ und Paketverwaltung. SCID-ähnlicher Partie-Browser, beliebige PGN-Dateiimportdialoge, erweiterte Mehrdatenbanksuche und offizieller Erstanbieter-Datenkatalog bleiben offen.

## Verifizierter Stand – Release v0.9.6

- Enthält Polyglot-Buchverwaltung, Eröffnungs-/Endspielberater, Engine-Labor (Turnierplanung, begrenzte parallele UCI-/CECP-Partien, Autosave/Fortsetzen, Statistik/Export) und lokales Trainingsstudio mit Aufgaben, Wiederholungen und enginegestützten Übungspartien.
- Lokal: Debug CTest **52/52**, Release CTest **53/53** bestanden (Linux Mint 22.3, GCC 13.3, Qt 6.4.2). Release enthält `perft_deep`; Stockfish-Differentialtest bestanden. Der optionale `python-chess`-Test war lokal nicht registriert.
- Remote: [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) bestand Debug, Release, Core-Sanitizer, GUI-ASan/UBSan, Fuzzing, Wayland-Smoke-Test und automatisierte Veröffentlichung.
- Lokal installiert unter `/home/stefan/.local`; `/home/stefan/.local/bin/zelyrachess --version` meldet `ZelyraChess 0.9.6`; Desktopdatei ist gültig.
- Hardware-/GUI-Abnahme auf realem Desktop, Auto232-Gerätetest und Performance-Benchmarks sind nicht Teil dieser Prüfung und bleiben dokumentierte Folgeprüfungen.

## Verifizierter Stand – Release 0.7.9

- Implementiert: DualView für lokale Partien mit zwei synchronisierten Ansichten (Weiß links, Schwarz rechts); nur linke und rechte Seitenleisten werden ausgeblendet, Menü, Werkzeug- und Statusleisten bleiben verfügbar.
- Implementiert: visuelle Überarbeitung des Dialogs „Neue Partie“. Auswahlfelder, Spielernamen und Chess960-Positionsfeld teilen nun Schriftgröße und feste Feldhöhe in sämtlichen Modi; deutsche Beschriftungen lauten „Spieler Weiß“, „Spieler Schwarz“ und „Zeiteinstellung“.
- Implementiert: Partieprofil mit symmetrischer +5/−5-Skala, Nulllinie, ruhiger verbundener Bewertungsfläche, Zugmarken und aktueller Zugposition.
- Lokal: Debug CTest **46/46** (118,96 s), Release CTest **47/47** (171,25 s einschließlich `perft_deep` 118,41 s); Qt 6.4.2 erzeugte 715 fertige Übersetzungen. Der optionale SAN-Differentialtest mit `python-chess` war lokal nicht verfügbar.
- GitHub Actions: Release Run [50554180376](https://github.com/sf1976/ZelyraChess/actions/runs/50554180376) und PR Run [50554184981](https://github.com/sf1976/ZelyraChess/actions/runs/50554184981) bestanden Debug, Release, Core-/GUI-Sanitizer und Fuzzing; der Release-Run bestand zusätzlich den Wayland-Smoke-Test und veröffentlichte v0.7.9. Ein zuerst entdeckter Qt-6.8-Testkompatibilitätsfehler wurde behoben und beide vollständigen CI-Läufe danach bestanden.
- Reale X11-Desktopbedienung und Hardware-Performance wurden lokal nicht geprüft. Die tiefen Perft-Zeiten spiegeln die aktuelle, begrenzte Entwicklungsmaschine wider und sind keine Performance-Referenz.
- Die dauerhafte Qualitätssicherung ist für alle Phasen festgehalten und kein einmaliges Version-1.0-Gate.

## Verifizierter Stand – Release v0.7.3

- Responsives Textbutton-Layout der Engine-Seitenleiste für schmale und breite Docks; abgestimmte helle/dunkle Zustände und Gruppierung in Stellungs- und Partieanalyse.
- Übersetzungskontexte korrigiert: „Neuer Partie-Tab“, „Stellung bearbeiten…“ und „Gegner vorbereiten…“ sind in Deutsch und Englisch konsistent.
- Grafischer Stellungseditor mit SVG-Figuren, Platzieren/Löschen, Brett leeren/Grundstellung sowie bearbeitbaren FEN-Metadaten. Strukturell ungültige oder unvollständige Stellungen werden nicht übernommen. Bild-/Foto-/Kameraerkennung und OCR bleiben Forschungsarbeit nach 3.0.
- Lokal verifiziert: Release CTest 41/41 und Debug CTest 40/40; GUI-Responsive-/Sprache-/Editor-Tests bestanden; 549 deutsche Übersetzungen; aktuelle Screenshots hell, dunkel und Editor. Optionaler SAN-Differentialtest war lokal nicht registriert (`python-chess` fehlte), lief jedoch in GitHub CI.
- GitHub Actions [50501547672](https://github.com/sf1976/ZelyraChess/actions/runs/50501547672) bestand Debug, Release, Core- und GUI-Sanitizer, Fuzzing, Wayland und Publish. [v0.7.3 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.3); GitHub stellt Quellcodearchive bereit, keine vorgebauten Binärpakete.

## Verifizierter Stand – Release v0.7.4

- Lokale Syzygy-WDL/DTZ mit 50-/75-Züge-Kontext, regelgeprüftem Zugvorschlag und nicht blockierender Anzeige in der Engine-Seitenleiste.
- Fathom MIT ist auf Upstream-Commit `c9c6fef0dddc05d2e242c183acf5833149ab676d` gepinnt; KQvK-Referenzfixtures sind samt Herkunft und SHA-256 dokumentiert.
- Lokal verifiziert: Release CTest 42/42, Debug 41/41, Core-ASan/UBSan 26/26, GUI-ASan/UBSan 2/2. Optionaler SAN-Differentialtest mangels `python-chess` lokal nicht registriert.
- GitHub Actions [50506865976](https://github.com/sf1976/ZelyraChess/actions/runs/50506865976) bestand Debug, Release, Core-/GUI-Sanitizer, Fuzzing, Wayland und Publish. [v0.7.4 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.4).

## Verifizierter Stand – Release v0.7.5

- Engine-Partien erhalten eine einstellbare, während des Spiels veränderbare Zugpause ohne Verbrauch der Bedenkzeit.
- Zugliste stellt Hauptvarianten neueste zuerst dar, markiert den aktiven Halbzug und unterstützt Links/Rechts-Navigation. SVG-Figuren hinter der Notation werden nur angezeigt, wenn der Zellplatz reicht.
- Brett passt seine zentrierte, quadratische Geometrie dynamisch an die verfügbare Fläche an.
- „Ansicht“ erhält Schalter für alle Docks, Partie-Werkzeugleiste und Statusleiste.
- Zuglisten-Dock ist per Schließsymbol schließbar und via „Ansicht“ wiederherstellbar. „Hilfe → ZelyraChess im Internet“ öffnet den offiziellen Online-Bereich in der passenden Sprache.
- Beendete Engine-Partien können die Uhr nicht versehentlich wieder aufnehmen; der Match-Modus kann trotzdem beendet werden, um Tabs und Partiehistorie zu aktivieren. Zeitüberschreitungs-Ergebnis einschließlich Remis wegen fehlendem Mattmaterial wird beim PGN-Teilen nur für den passenden Hauptvarianten-Endknoten übergeben.
- Bei Engine-Ausfall während der Engine-Zugpause wird lokal weitergespielt und die zuvor pausierte Uhr wieder gestartet; Regressionstest in Debug und Release bestanden.
- Rechte Analyseleiste erhält einklappbare, klar betitelte Gruppen; die erweiterte Partieanalyse startet eingeklappt, während Stellungsanalyse und beschriftete Hauptaktionen zugänglich bleiben.
- „Partie teilen …“ im Partiemenü: Upload nur nach expliziter Einwilligung, Warnhinweis auf öffentlichen Link, kanonischer PGN-Serializer für den vollständigen Variantenbaum, asynchrones JSON mit höchstens 32 KiB, Fehlerpfade 422/429/Netzwerk/ungültige Antwort; URL nur HTTPS auf zelyra.eu, danach Kopieren oder Browser. Die aktive Game-Sitzung besitzt derzeit keine Kommentar-/PGN-Tag-Felder; Status siehe `docs/protocols/pgn-sharing.md`.
- Vollständige lokale Verifikation nach Neubau aller Targets: Debug CTest **42/42** (96,40 s), Release CTest **43/43** (128,87 s einschließlich `perft_deep`, 90,69 s); nach Dock- und Zeitkontrollkorrekturen `board_tests` und `pgn_share_tests` nochmals in Debug und Release bestanden. Builds erfolgreich.
- Neue `pgn_share_tests` prüfen den PGN-Baum-Roundtrip, JSON mit ausschließlich `pgn`, Anfragegrenze 32 KiB, lokale asynchrone HTTP-Übertragung samt Methode/Pfad/Body sowie erfolgreiche, fehlerhafte und unsichere API-Antworten. Das öffentliche API wurde bewusst nicht angerufen, damit kein öffentlicher Testeintrag entsteht. Optionaler SAN-Differentialtest wurde mangels `python-chess` lokal nicht registriert; GitHub Actions [50522413936](https://github.com/sf1976/ZelyraChess/actions/runs/50522413936) bestand Debug, Release, Sanitizer, Fuzzing und Wayland. Release-Workflow [50523064962](https://github.com/sf1976/ZelyraChess/actions/runs/50523064962) veröffentlichte v0.7.5 erfolgreich.
- Unter „Hilfe“ führt „ZelyraChess Online“ zu `https://zelyra.eu/software/zelyrachess`; DE/EN-Aktionsname und Ziel-URL werden im GUI-Test geprüft.
- Umgebung: Linux Mint 22.3, GCC 13.3, Qt 6.4.2. Übersetzungscompiler erzeugte zuvor 606 vollständig übersetzte Einträge. Die finale GitHub-CI bestand Debug, Release, Core-/GUI-Sanitizer, Fuzzing und Wayland; Release-CI veröffentlichte v0.7.5. Fokusregressionen nach den letzten Korrekturen: `board_tests` und `pgn_share_tests` je 2/2 in Debug und Release.


## Verifizierter Stand – Release v0.7.6

- PR [#24](https://github.com/sf1976/ZelyraChess/pull/24) und PR [#25](https://github.com/sf1976/ZelyraChess/pull/25) sind in `main` übernommen; vollständige GitHub-CI bestand für Debug, Release, Sanitizer, Fuzzing und Wayland.
- Im Update-Dialog bleiben lange Release-Notizen scrollbar; die Installationsaktion bleibt sichtbar. Die GUI-Regression prüft 100 Zeilen Release-Notizen.
- Die gesamte Engine-Analyse bleibt ohne horizontales Scrollen: Aktionsleiste stapelt sich schmal, die Bewertung steht getrennt von den Suchdaten, Status und Bewertungen umbrechen, Variantenbaum passt seine Spalten ein und kürzt lange Ein-Zeilen-PVs mit Ellipse. Vollständige PVs bleiben über Tooltips lesbar. Regression prüft Scrollbar-Maxima und Widgetbreite bei langen Bewertungszeilen mit Tiefe/Knoten/NPS; lokale Debug- und Release-`board_tests` bestanden. Deutsche Übersetzungsregression prüft „Tiefe“ und „Selektive Tiefe“.
- Der Figurendelegate zeichnet den Zugtext nicht ein zweites Mal, wenn eine SVG-Figur daneben angezeigt wird.
- Die Website `https://zelyra.eu/donations` antwortete am 2026-12-19 mit HTTP 200; die Seite enthält freiwillige Unterstützungsinformationen und den PayPal.Me-Einstieg.
- Release [v0.7.6](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.6) wurde aus `release/v0.7.6` veröffentlicht. Release-CI [50533389030](https://github.com/sf1976/ZelyraChess/actions/runs/50533389030) bestand Debug, Release, Sanitizer, Fuzzing und Publish. Lokale Umgebung: Linux Mint 22.3, GCC 13.3, Qt 6.4.2; optionale `python-chess`-SAN-Prüfung war lokal nicht registriert.

## Verifizierter Stand – Release v0.7.7

- Diagnose des gemeldeten In-App-Updates 0.7.5 → 0.7.6: Die tatsächlich installierte `~/.local/bin/zelyrachess` hatte den Zeitstempel des soeben beendeten Updaters, meldete danach jedoch `ZelyraChess 0.7.5`. In v0.7.6 war `project(... VERSION 0.7.5)` in CMake noch fest codiert. Der Quellstand wurde also gebaut/installiert, aber die App zeigte eine falsche Versionsnummer. Ab jetzt wird die Version ausschließlich aus `VERSION` gelesen; CTest vergleicht `--version` mit diesem Wert und der Updater prüft die installierte Binärdatei, bevor er den Austausch als erfolgreich meldet.
- Premove gegen Engine wird nach `bestmove` anhand der resultierenden Stellung vollständig legal geprüft; ungültige Vormerkungen werden verworfen. Lokale Bibliothek geteilter PGNs, ECO-/Eröffnungstags, Chess960-X-FEN, Spielernamen/Recovery V5, Uhren und FEN-Präfixe sind integriert.
- Minimieren/Wiederherstellen erhält die Sichtbarkeit von Zugliste, Engine-Seitenleiste, Engine-Protokoll und Werkzeugleiste; Regression in lokalen Debug/Release und CI.
- Debug CTest **46/46**, Release CTest **47/47** bestanden (Linux Mint 22.3, GCC 13.3, Qt 6.4.2, SQLite 3.45.1). Release enthält Perft Tiefe 5. GitHub-CI [50544300802](https://github.com/sf1976/ZelyraChess/actions/runs/50544300802) bestand Debug, Release, Sanitizer, Fuzzing, Wayland und Publish; PR [#26](https://github.com/sf1976/ZelyraChess/pull/26) wurde in `main` übernommen.
- Der vollständige In-App-Updater wurde nach der Veröffentlichung mit Tag `v0.7.7` gegen `/home/stefan/.local` ausgeführt. Er klonte den exakten Tag, baute, installierte atomar und verifizierte `Installed ZelyraChess v0.7.7`; anschließend meldet `/home/stefan/.local/bin/zelyrachess --version` `ZelyraChess 0.7.7`. `desktop-file-validate` bestand.
- Die Ursache des vorherigen 0.7.5→0.7.6-Berichts war die in v0.7.6 fest codierte CMake-Version `0.7.5`; v0.7.7 liest die Version aus `VERSION` und prüft sie nach Installation.

## Arbeitsstand – nächster Release 0.7.8

- Qt-Übersetzungen der Aktion und des Fensters „Shared games“ lagen unter `QDialog`, obwohl die Aktion `QObject::tr` und das Fenster `QWidget::tr` verwendet. Menütitel, Dialogtitel, Tabellenköpfe und Aktionen sind jetzt korrekt zugeordnet.
- Gezielter GUI-Test `languageSelectionAndCompleteness`: **3/3 QtTest-Fälle in Debug und Release bestanden**. `lrelease` erzeugte 704 vollständige Übersetzungen. Der vollständige GUI-Test überschritt in CI das 60-Sekunden-CTest-Limit, nachdem seine Fälle weiterliefen; das Budget wurde auf 120 Sekunden erhöht. Lokaler GUI-ASan/UBSan-Build und `board_tests`: **bestanden, 82,20 s**. Vollständige Release-CI und Veröffentlichung stehen noch aus.
- Reale X11-/Wayland-Minimierung und Hardware-Performance bleiben nicht durch Offscreen-/Buildtests belegt.

## Verifizierter Stand – Release v0.7.2

- Implementiert: Qt-freies, benanntes Weiß-/Schwarzrepertoire mit vollständigen Stellungskennungen, Haupt- und Nebenvarianten, legaler PGN-Validierung und atomarem Import. Gegnervorbereitung streamt lokale SQLite-Partien asynchron und zeigt beobachtete, im eigenen Repertoire fehlende Antworten samt Ergebniszahlen und Stichprobengrößen.
- UI: Partieassistent mit 48-px-Auswahlfeldern, 13-pt-Schrift und scrollbarem Layout; Weiß-/Schwarz-Züge stehen pro Zugnummer nebeneinander; deutsche Figurensymbole; kompakte zugängliche Engine-Aktionen. Helle und dunkle Screenshots liegen in [`docs/screenshots/`](../../screenshots/).
- Grenzen: je Import eine Standard-PGN-Datei mit Varianten; Repertoiredateien werden noch nicht dauerhaft gespeichert. Die Gegnervorbereitung enthält keine Enginebewertung, Namensalias-Normalisierung oder Chess960-Unterstützung. Keine vorgebauten Binärpakete.
- Lokal verifiziert (Linux Mint 22.3, GCC 13.3, Qt 6.4.2, SQLite 3.45.1): Release-Build erfolgreich; CTest **41/41** einschließlich `perft_deep` (Suite 121,24 s; `perft_deep` 81,41 s). Debug-Suite **40/40** und Core ASan/UBSan **2/2** wurden zuvor während der Feature-Verifikation ausgeführt. Deutsche Übersetzungen: 515 vollständig.
- GitHub Actions Release-Run [50489983930](https://github.com/sf1976/ZelyraChess/actions/runs/50489983930) bestand Debug, Release, Sanitizer, Fuzzing und Publish. [v0.7.2 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.2); das Release enthält Quellcodearchive und keine Binärpakete.
- Hardware- und Datenbank-Performanceprüfungen bleiben wie beschlossen für den Roadmap-Abschlusspunkt zurückgestellt.

## Verifizierter Stand – Release v0.7.1

- Die Mindest- und erweiterten Funktionskataloge sind in [FEATURE_ROADMAP.md](../FEATURE_ROADMAP.md) und [ADVANCED_FEATURE_ROADMAP.md](../ADVANCED_FEATURE_ROADMAP.md) bis 3.0 eingeordnet. Premove ist als ZC-0.7.7 geplant.
- Roadmap-Audit: 0.1.0–0.6.5 wurden mit dem verifizierten Stand abgeglichen; erledigte Arbeitspakete sind geschlossen. Nicht umgesetzte Erweiterungen sind auf spätere Versionen verteilt. GitHub-Issues [#1](https://github.com/sf1976/ZelyraChess/issues/1), [#2](https://github.com/sf1976/ZelyraChess/issues/2), [#5](https://github.com/sf1976/ZelyraChess/issues/5) und [#8](https://github.com/sf1976/ZelyraChess/issues/8) sind abgeschlossen; der fehlende öffentliche Datenkatalog und das CC0-Erstanbieterpaket sind als [ZC-0.7.10 / Issue #16](https://github.com/sf1976/ZelyraChess/issues/16) offen.

- Implementiert: Standard-Polyglot-Hash, 16-Byte-Binärdateien lesen/schreiben, Sortier-/Größen-/Zugcodierungsprüfung, legale Buchzugdekodierung und Ergebnisstatistiken aus Sicht der ziehenden Seite. PGN-Hauptlinien lassen sich aggregieren; fehlerhafte PGNs verändern den Baum nicht. Chess960 wird für den Standardhash explizit abgewiesen.
- Lokal verifiziert: Debug Build/Test **38/38** (123,48 s); Release Build/Test **39/39** (170,40 s), inklusive `perft_deep` (130,84 s); gezielter Polyglot-Test **1/1**. Testumgebung: Linux Mint 22.3, GCC 13.3, Qt 6.4.2 (wie der vorhandene lokale Build).
- Review-Fund zur Lebensdauer der FEN-Ansichten behoben. Polyglot-Test mit Datei-, Malformed-Input- und Symlinkfällen danach in Debug, Release und ASan/UBSan jeweils **1/1** bestanden.
- GUI-Auswahlfelder im Dialog „Neue Partie“ auf 52 px/14 pt (inklusive Popup-Listen) vergrößert. `board_tests` mit Engine-Modi in Debug **1/1** und Release **1/1** bestanden.
- Nutzerinstallation aktualisiert: veröffentlichter GitHub-Tag `v0.7.1` direkt geklont, als Release gebaut und in `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet `ZelyraChess 0.7.1`. `desktop-file-validate` bestand für den installierten Desktop-Eintrag.
- PR [#13](https://github.com/sf1976/ZelyraChess/pull/13) wurde in `main` übernommen (Merge-SHA `446b709a6e649029f7d3572c629686994ce89b2b`). GitHub Actions Run [50471305203](https://github.com/sf1976/ZelyraChess/actions/runs/50471305203) bestand Debug, Release, Sanitizer, Fuzzing, GUI-ASan/UBSan und Wayland. Version v0.7.1 ist veröffentlicht; die lokale Installation meldet `ZelyraChess 0.7.1`.
- Noch nicht in die GUI integriert: Buchauswahl und grafische Eröffnungsbaumansicht; die Arbeitspaketgrenze ist in [ZC-0.7.1](issues/0.7.1.md) beschrieben.
- ADR 0038 dokumentiert Polyglot-Format, Hash-/Chess960-Grenze und die Trennung von internen Positionsschlüsseln. Referenzvektoren und Herkunft stehen in [`docs/opening/POLYGLOT.md`](../opening/POLYGLOT.md).

## Verifizierter Stand – ZC-0.7.0 und GitHub-Updater

- Updater-Quelle geprüft: lokales `origin` und Update-API zeigen auf **`sf1976/ZelyraChess`**; das Installationsskript klont Releases per HTTPS direkt aus `https://github.com/sf1976/ZelyraChess.git`. Der direkte GitHub-Tag-Download wurde mit v0.6.5 erprobt; veröffentlicht ist nun v0.7.0.
- Opening-Core lokal geprüft: Debug 37/37, Release 38/38; Core-ASan/UBSan 20/22 im Voll-Lauf plus die beiden wegen Instrumentierung verlängerten Opening-Tests gezielt bestanden. X11: 66/0/2 Skips; Weston-Wayland: 65/0/3 Skips. GitHub Actions Run [50464203251](https://github.com/sf1976/ZelyraChess/actions/runs/50464203251) bestand Debug, Release, Sanitizer, Fuzzing, GUI-ASan/UBSan und Weston-Wayland. Details und Testlücken in [ZC-0.7.0](issues/0.7.0.md).
- PR [#9](https://github.com/sf1976/ZelyraChess/pull/9) ist gemergt (Squash-Commit `35b7a32803cf5562d454d6987377a3fe99cbe46e`). Der aktuelle CI-Lauf [50464981358](https://github.com/sf1976/ZelyraChess/actions/runs/50464981358) bestand Debug, Release, Sanitizer, GUI-ASan/UBSan, Fuzzing und Wayland; der Publish-Job wurde im PR erwartungsgemäß übersprungen. Veröffentlicht als [GitHub-Release v0.7.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.7.0), Zielcommit `97371de3b27c83227019f46630edea254824c21d`; Publish-Job in Actions Run 50466800294 erfolgreich. Hardware-/Performanceprüfungen bleiben bis nach 3.0 zurückgestellt.
- UI: ±5-Bewertungsdiagramm, überarbeitete bündige Zugliste, größere Felder im Partieassistenten sowie lokal gespeichertes Docklayout als eingebetteter Standard-Fallback.
- Updater: Versionen werden nur nach expliziter Bestätigung lokal unter `~/.local` gebaut/installiert. Der direkte GitHub-Quellcode-Download, Build und Erstinstallation wurden mit `v0.6.5` in einem temporären Präfix erfolgreich erprobt (`ZelyraChess 0.6.5`). Austausch einer vorhandenen Installation samt Rollback und GUI-gestarteter Ende-zu-Ende-Test bleiben offen; kein Systempfad und kein `sudo`.

## Verifizierter Release ZC-0.6.3 – Stellungssuche

- **Status:** veröffentlicht; Commit `4cf081fe3b22cb2c73df617852f0b48d4f4c30f7` ist auf `main`.
- **Änderungen:** Schema v3 mit atomarer Migration, Positionsindex für importierte PGNs und Variationen, wiederaufnehmbarer Batch-Rebuild, kollisionsgeprüfte FEN-Suche und Materialfilter.
- **Lokale Tests (final nach Schlüsselkanonisierung):** Debug 26/26 (38,33 s); Release 27/27 (76,71 s, `perft_deep` 56,65 s); Core-ASan/UBSan 18/18 (66,19 s); Weston-Wayland 59 bestanden, 0 Fehler, 3 erwartete Skips.
- **Remote-CI:** GitHub Actions Run [`50020134116`](https://github.com/sf1976/ZelyraChess/actions/runs/50020134116) bestand Debug (inklusive GUI-ASan/UBSan und Wayland), Release/Perft, Core-ASan/UBSan, Fuzzing und Publish.
- **Installiert:** Release-Build unter `/home/stefan/.local`; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.6.3**.
- **Testlücken:** Keine Positionssuche-Latenz auf 100k/1M/10M Partien gemessen; Phasenbenchmark bleibt für das Database-Studio-Gate offen. GitHub CI installierte `python-chess` und führte SAN-Differentialprüfungen im Debug- und Release-Preset aus.
- **Nächster Schritt:** [ZC-0.6.4, Issue #4](https://github.com/sf1976/ZelyraChess/issues/4) – mehrere Datenbanken, gespeicherte Filter, PGN-Export und Batch-Analyse.

## Verifizierter Release ZC-0.6.4 – Mehrdatenbank- und Exportgrundlagen

- **Status:** veröffentlicht als [v0.6.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.4); GitHub Actions Run [50168454568](https://github.com/sf1976/ZelyraChess/actions/runs/50168454568) bestand alle Jobs einschließlich Publish.
- **Implementiert:** SQLite-Schema v4 mit Migration 0004 für gespeicherte Partiefilter und Engine-Analysen; Filter lassen sich je Verbindung validiert speichern, aktualisieren, auflisten und löschen.
- **Implementiert:** `DatabaseCollection` für mehrere gleichzeitig geöffnete SQLite-Dateien mit Auswahl/Schließen. Das Datenbankmenü speichert zusätzlich einen Katalog mit Hinzufügen, Auswählen und Entfernen von Datenbankdateien.
- **Implementiert:** gefilterter, speicherschonender PGN-Export mit Größenlimit, Abbruch, privater temporärer Datei, fsync und atomarer Installation.
- **Implementiert:** Begrenzter PGN-zu-Analyseplan für alle passenden Partien (ohne Filter-Pagination), mit Quellpartie-IDs, Abbruch und Verwerfen unvollständiger Pläne.
- **Implementiert:** UCI-Datenbank-Batchdienst mit MultiPV, persistenter fortsetzbarer Warteschlange, Abbruch/Pause und asynchroner transaktionaler Ergebnisspeicherung samt Engine-Fingerprint, Suchmetadaten und Weiß-Perspektive.
- **Implementiert:** Warteschlangenformat v3 bindet Datenbankanalysen an den kanonischen Quelldatenbankpfad; Fortsetzen mit einer anderen Datei wird verhindert, damit kollidierende Partie-IDs keine falsche Datenbank verändern.
- **Implementiert:** Menüaktion „Datenbank analysieren…“ mit Spielerfilter, Suchtiefe, Variantenanzahl, Fortschritt, Pause, Abbruch und Wiederaufnahme nach Neustart; Datenbankpfad und Analyseparameter werden in lokalen Anwendungseinstellungen gespeichert.
- **Benchmark:** 100k und 1M synthetische PGNs je fünfmal gemessen; Mediane 34,763 s bzw. 335,606 s. Ein 10M-Lauf: 4.385,14 s, größter Partie-Puffer 119 Byte; externe VmRSS-Stichprobe 11.756 KiB maximal beobachtet, nicht kontinuierlich. Details und alle Laufzeiten stehen in [PERFORMANCE.md](../../PERFORMANCE.md).
- **Suchbenchmark:** Release-Läufe mit 100k und 1M Partien, jeweils 30 Abfragen pro Filter. Bei 1M: Spielersuche 2,341 s Median / 10,097 s p95; ECO 1,483 s / 1,662 s; Stellung nach 1.e4 4,373 s / 11,190 s; selektive Ereignissuche 0,093 ms / 0,143 ms. Breite Suche verfehlt das vorläufige p95-Ziel von 500 ms deutlich. Details, Datenbankgrößen und Einschränkungen in [PERFORMANCE.md](../../PERFORMANCE.md).
- **Suchseiten-Optimierung enthalten:** Ergebnis-IDs werden in einer materialisierten CTE sortiert und paginiert, Detail-Joins erfolgen danach nur für die Seite. SQLite 3.35+ ist Build-Voraussetzung. Der Leistungsgewinn ist noch nicht belegt.
- **Leistungsprüfungen verschoben:** Die vorhandenen 100k/1M/10M-Import- und 100k/1M-Suchmessungen sind explorativ. Ein 100k-Folgelauf mit fünf Wiederholungen fand unter hoher Fremdlast statt und ist kein A/B-Nachweis. Finale Cache-, 1M/10M/100M-, Positions-/Filter- und Speicherprüfungen sind im Post-3.0-Abschnitt der Roadmap gesammelt.
- **Verifikation:** vollständiger Release-Build; Release-Datenbanktests 7/7; `game_search_tests` und `position_search_tests` jeweils 2/2 in Debug, Release und ASan/UBSan. GitHub Actions Run [`50162384901`](https://github.com/sf1976/ZelyraChess/actions/runs/50162384901) bestand Debug, Release, Core-/GUI-Sanitizer, Fuzzing und Wayland.
- **Lokale Prüfläufe (Linux Mint 22.3, GCC 13.3, Qt 6.4.2, SQLite 3.45.1):** vollständiger Debug-Build und CTest **29/29** (61,81 s); vollständiger Release-Build und CTest **30/30** (130,79 s), einschließlich `perft_deep` (100,97 s; parallel lief der große Importbenchmark); Core-ASan/UBSan **19/19**. Die gezielten GUI-ASan/UBSan-Tests nach aktueller Integration bestehen **4/4** (`analysis_manager_tests`, `database_analysis_plan_tests`, `database_batch_analyzer_tests`, `board_tests`) mit installiertem Stockfish für den optionalen echten Engine-Test. Der Planungsgrenzfall mit mehreren Startstellungen über dem Positionslimit ist als Regressionstest in Debug, Release und GUI-ASan/UBSan bestanden.
- **Wayland:** `scripts/test-wayland.sh` bestand zuletzt mit **61 bestanden, 0 Fehler, 3 erwartete Skips**. Skips: Zwischenablage ohne `wl_seat`, optionaler realer Engine-Test und separater Lock-Probe. Der Lauf enthält den persistenten Datenbankkatalog; nach der jüngsten Änderung wurden keine weiteren UI-Änderungen vorgenommen.
- **Echte Engine:** separater Release-Test der Batchanalyse mit Stockfish bestand; Startstellung und zwei Halbzüge wurden gespeichert. Der erneute GUI-ASan-Lauf nutzt ebenfalls `/usr/games/stockfish`.
- **GitHub-CI:** Run [`50143485751`](https://github.com/sf1976/ZelyraChess/actions/runs/50143485751) bestand Fuzzing, Debug und Release einschließlich tiefem Perft, Core- und GUI-ASan/UBSan sowie Weston-Wayland. Die GUI-Teststufe setzte `ZELYRACHESS_REAL_UCI_ENGINE=/usr/games/stockfish`, sodass der optionale Neustarttest tatsächlich aktiviert war. Der Publish-Job wurde erwartungsgemäß für einen normalen Branch-Push übersprungen.
- **Nach jüngster Export-Exception-Sicherheitskorrektur erneut getestet:** Datenbank-Zieltests in Debug, Release und Core-ASan/UBSan jeweils **3/3** bestanden; `git diff --check` erfolgreich.
- **Stockfish-Wiederaufnahme:** neuer optionaler Test pausiert eine Datenbankanalyse, entfernt den Engine-Prozess, startet Stockfish neu und setzt die gespeicherte Queue bis zum Abschluss fort. Gezielter Debug-CTest mit `/usr/games/stockfish`: **1/1 Test bestanden** (7,46 s), einschließlich Analysepersistenz und Fake-Engine-Regressionen.
- **Nächster Schritt:** [ZC-0.7.0, Issue #8](https://github.com/sf1976/ZelyraChess/issues/8) – ECO-Klassifikation und transpositionsfähiger Opening Core. Issue #5 bleibt für offizielle Schlüssel, Katalog, verteilbare Datensätze und den echten HTTPS-Ende-zu-Ende-Test offen. Formale Hardware-Leistungsprüfung folgt nach 3.0.
- **Folgepaket in Arbeit:** [ZC-0.6.5, Issue #5](https://github.com/sf1976/ZelyraChess/issues/5) – signierter Offlineimport, versionierter lokaler Paketstore, fingerprintbestätigter Vertrauensschlüsselspeicher, Store-Recovery, nutzerkonfigurierter HTTPS-Katalog, abbrechbarer Größen-/SHA-256-geprüfter Download und GUI-Verwaltung installierter Versionen sind implementiert. Es gibt noch keinen offiziellen ZelyraChess-Katalog oder ein Erstanbieter-Datenpaket; Recovery erfolgt beim Storezugriff, nicht automatisch beim Programmstart.
- **Veröffentlichter Release 0.6.5:** [GitHub Release](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.5), Tag auf Commit `4214f5fb1702281d54339ac339de89b97eaa07d6`, GitHub Actions Release-Run [50447465091](https://github.com/sf1976/ZelyraChess/actions/runs/50447465091) vollständig erfolgreich. PR-Lauf [50446914169](https://github.com/sf1976/ZelyraChess/actions/runs/50446914169) bestand Debug, Release, Sanitizer, Fuzzing und Wayland; Push-Lauf [50447443716](https://github.com/sf1976/ZelyraChess/actions/runs/50447443716) bestand Debug, Release, Sanitizer und Fuzzing. Lokal: Debug 32/32 und Release 33/33. Release-Asset: nur Quellcode, keine Binärpakete oder Datensätze. Ein nachträglicher Push auf den Release-Branch führte in Run [50447909310](https://github.com/sf1976/ZelyraChess/actions/runs/50447909310) zum erwarteten Duplicate-Tag-Fehler; der Release selbst blieb unverändert und erfolgreich. Der Workflow wird in 0.7.0 idempotent gemacht.
- **Stand der 0.6.5-Bausteine:** `zelyrachess_packages`, `zelyrachess_package_install` und `zelyrachess_package_store` werden ohne Qt Widgets gebaut. Die GUI liest das Datenquellenregister aus einer eingebetteten Ressource; lokaler Import, Katalogabruf und Download laufen abbrechbar im Hintergrund. Schlüsseldateien `.zkey` bestätigen einen separat bezogenen SHA-256-Fingerprint. Deutsche Übersetzungen sind vollständig (**456 Einträge**). GUI-ASan/UBSan: relevante Pakettests und `board_tests` **4/4**. Release-X11 GUI: **64 bestanden, 0 Fehler, 2 erwartete Skips**; Weston-Wayland: **63 bestanden, 0 Fehler, 3 erwartete Skips**. Remote-CI-Ergebnisse siehe Release-Kandidaten-Eintrag oben.
- **Paketstore-Recovery:** Crash-Fixtures prüfen Wiederherstellung vor Registry-Commit, Bereinigung alter Staging-/Promotions-/Trash-Verzeichnisse, 24-Stunden-Schutzfrist und Abbruch ohne Dateibereinigung bei beschädigter Registry. Debug und Release: `package_manifest_tests`, `board_tests`, `install_smoke` jeweils 3/3 bestanden. Recovery ist bewusst lazy beim Store-Listing oder Installieren; ein automatischer App-Start-Hook fehlt. End-to-End-Test eines echten HTTPS-Katalogs/Downloads und ein veröffentlichter Erstanbieter-Datensatz fehlen.
- **Zusätzliche UI-Fehlerbehebungen:** Themepalette wird beim Wechsel auf vorhandene Widgets angewandt; FEN-Menütexte nutzen nun den tatsächlich vorhandenen `QWidget`-Übersetzungskontext; Disabled-Texte im hellen Theme haben stärkeren Kontrast.
- **Menüstruktur ergänzt:** Datei-Menü links mit Neue Partie und Beenden; Reihenfolge Datei, Partie, Ansicht, Engine, Datenbank, Hilfe. Datenbank steht direkt vor Hilfe. GUI-Tests prüfen die Reihenfolge und DE/EN-Texte.
- **Optische Überarbeitung in Arbeit:** gemeinsames helles/dunkles Oberflächendesign mit neuer Menütypografie, kontrastreichen deaktivierten Einträgen, ruhigeren Panel-Flächen und klar hervorgehobenem Analysewert; Brett mit Einfassung, Tiefenwirkung und wärmerer Feldpalette. Das Bewertungsdiagramm zeigt die ±5-Bauern-Skala mit kontrastierten Vorteilszonen, markanter Nulllinie und sichtbaren Analysepunkten. Die Partieauswahlfelder sind mindestens 44 logische Pixel hoch und auf 12 pt gesetzt. Die Zugliste hat höhere wechselnde Zeilen, eine klare Positionsauswahl und kursiv markierte Varianten; Hauptlinie und Varianten bleiben bündig ausgerichtet. Die aktuelle lokale Dockanordnung (Zugliste links, Engine-Panel und Protokoll rechts) ist als Standard-Fallback eingebettet; gültige persönliche Layouts bleiben vorrangig. GUI-Regressionen zu Zugliste, Partieauswahl, Bewertungsbereich und lokalem Standardlayout bestehen in Debug und Release. Das Release-Install-Smoke und die beiden Updater-Skriptprüfungen bestehen in Release (**4/4** gezielte Tests). `lrelease` erzeugt 480 deutsche Übersetzungen. Ein vollständiger Netzwerk-Download/Build-Update wurde noch nicht Ende-zu-Ende ausgeführt; vollständige Projektsuite nach den Änderungen, aktueller Wayland-Lauf und Remote-CI sind noch offen.
- **Neuer Partie-Assistent:** „Neue Partie“, „Gegen Engine spielen“ und „Engine gegen Engine“ öffnen einen gemeinsamen Dialog. Er übernimmt Modus, Engine-Profile, Farbe, Spielstärke, Variante, Chess960-Startnummer und Bedenkzeit in die Partie. Engine-Partien starten erst nach erfolgreichem UCI-Handshake; Engine-Züge beginnen automatisch, wenn die Engine Weiß spielt. Auswahlfelder in beiden Engine-Modi wurden auf 12 pt und mindestens 44 px Höhe vergrößert; ein GUI-Regressionstest prüft die Maße und Schriftgröße. Engine-Verwaltung erkennt installierte UCI-Engines und gespeicherte Profile; manuelles Hinzufügen und optionale PolicyKit-Installation von Fairy-Stockfish sind verfügbar.
- **Zusätzliche Engine lokal installiert:** Fairy-Stockfish 11.1-1, GPL-3.0, separat als Systempaket und nicht gebündelt. Stockfish, GNU Chess (UCI-Modus) und Fairy-Stockfish liegen unter `/usr/games`; Fairy-Stockfish meldet `uciok` und `readyok`. Diese Tests sind manuelle Installations-/Handshake-Prüfungen, kein Engine-gegen-Engine-Qualitätsbenchmark.
- **Verifikation des Partie-Assistenten:** `board_tests` besteht nach den neuen Tests in Debug und Release jeweils **1/1 CTest-Ziel**; das vollständige App-Ziel `zelyrachess` wurde in beiden Build-Konfigurationen gebaut. `lrelease` erzeugt **370 vollständig übersetzte Einträge**; die Sprachvollständigkeitsprüfung besteht. Stockfish 16, GNU Chess 6.2.7 im UCI-Modus und Fairy-Stockfish 11.1 melden `uciok`/`readyok`. Die Engine-gegen-Engine-GUI-Regression spielt mit zwei Fake-UCI-Prozessen zwei legale Züge. Noch nicht ausgeführt: vollständige Projektsuiten, Match mit zwei realen Produktionsengines, Wayland-/X11-Sichtprüfung und Remote-CI. Keine Aussage über abgeschlossene 0.6.5 oder Release-Gates.
- **Standardlayout umgesetzt:** Brett/Informationsspalte ungefähr 1:1, Engine-Panel über Zugliste und unteres Engine-Protokoll-Dock; gespeicherte Layoutversion auf `docks_v2` erhöht. Qt-Regressionen für Dark/Light-Palette, deutsche FEN-Menüs, Dockbereiche und Layoutverhältnisse bestehen gezielt.
- **GUI-Regression nach Layout-/Theme-Fix:** vollständige Debug- und Release-`board_tests` bestehen; isolierter Wayland-Lauf **60 bestanden, 0 Fehler, 3 erwartete Skips**. Skips: Zwischenablage ohne `wl_seat`, optionaler echter Engine-Test, separater Lock-Probe.

## Verifizierter Release ZC-0.6.2 – Metadatenfilter und GUI-Regressionen

- Implementiert: kombinierbare, Qt-freie Metadatenfilter, stabile sortierte Pagination, Gesamttrefferzahl, validierte Grenzen und ausschließlich gebundene SQL-Parameter.
- Verifiziert: Debug 24/24, Release 25/25, Core-ASan/UBSan 16/16, Weston-Wayland 59/0/3 erwartete Skips und GitHub Actions Run [`50013675536`](https://github.com/sf1976/ZelyraChess/actions/runs/50013675536); [v0.6.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.2) veröffentlicht und auf `main` übernommen.
- Release-Build nach `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.6.2**.
- Abfragepläne auf 100.000 synthetischen Partien geprüft; keine Latenzbenchmarks und keine 1M/10M-Messung.
- Nächster Schritt: [ZC-0.6.3, Issue #3](https://github.com/sf1976/ZelyraChess/issues/3) – Stellungssuche, Kollisionsprüfung und Materialfilter.

## Verifizierter Release ZC-0.6.1 – Streaming-PGN-Import

- Implementiert: gebundener zeilenweiser Mehrpartien-Import, bestehender legaler PGN-Parser pro Partie und explizite Partieabschlussprüfung.
- Implementiert: vorbereitete SQLite-Statements, Spieler-/Ereignis-Lookup-Indizes, Schema-Upgrade v1→v2, Batch-Transaktionen und Abbruch mit Rollback des aktiven Batches.
- Implementiert: kanonische, tag-sortierte PGN-SHA-256-Fingerprints. Gleicher Fingerprint wird durch exakten Textvergleich verifiziert; erkannte Kollisionen werden gespeichert und nicht als Duplikate verworfen.
- Importtest deckt ungültige Partien, Kommentare/Varianten, Hash-Kollision, Batch-Abbruch, übergroße Partie, Abbruch bei langer Zeile, Fehlerprotokollgrenze und v1-Upgrade ab.
- Verifiziert lokal unter Linux Mint 22.3, GCC 13.3, Qt 6.4.2, SQLite 3.45.1, OpenSSL 3.0.13: Debug **23/23** (37,41 s); Release **24/24** (75,79 s), `perft_deep` Tiefe 5 **57,21 s**; Core-ASan/UBSan **15/15** (65,29 s).
- Weston headless: **59 bestanden, 0 Fehler, 3 erwartete Skips** (Clipboard mangels `wl_seat`, optionaler echter Engine-Test und separater Lock-Probe). `scripts/bootstrap-debian.sh --check` und `git diff --check` erfolgreich.
- `python-chess` war lokal nicht verfügbar, daher kein optionaler SAN-Differentialtest; Stockfish-Differentialtest in Debug, Release und Core-Sanitizer bestanden.
- Release-PGN-Benchmark: fünf Läufe zu je 10.000 synthetischen Partien; Median **6.581,70 Partien/s**, **1,51936 s**, ausgewiesener Peak-RSS-Zuwachs median **4.736 KiB**, maximaler Partie-Puffer **116 Byte**. Dieser kleine Benchmark ersetzt nicht die Roadmap-Benchmarks mit 100k/1M/10M Partien.
- GitHub Actions Run [`50009223789`](https://github.com/sf1976/ZelyraChess/actions/runs/50009223789) bestand Debug, Release/Perft, Core-Sanitizer, GUI-Engine-Manager-Sanitizer, Wayland und Fuzzing; [v0.6.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.1) veröffentlicht und auf `main` übernommen.
- Release-Build nach `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.6.1**.
- Nächster Schritt: [ZC-0.6.2, Issue #2](https://github.com/sf1976/ZelyraChess/issues/2) – Datenbank-Metadatenfilter und GUI-Korrekturen.
- Nicht im Umfang: GUI-Dateidialog, Suche, mehrere Datenbanken, Export und Batch-Analyse.

## Verifizierter Release ZC-0.6.0 – SQLite-Schema und atomare Backups

- Implementiert: Qt-freies SQLite-Target mit Schema v1 für Spieler, Ereignisse und Partien; `application_id`/`user_version`, eingebettete nummerierte Migration und transaktionaler Rollback.
- Implementiert: Online-Backup und Restore über geprüfte Stagingdateien und atomare Umbenennung. Abgewiesene fremde oder unvollständige Dateien bleiben unangetastet.
- Tests: Migration, fremde/neuere/unvollständige Datenbanken, Schemafehler, Rollback, Integritätsprüfung, Backup/Restore, beschädigte Sicherung und unverändertes Ziel.
- Verifiziert auf Linux Mint 22.3, GCC 13.3, Qt 6.4.2, SQLite 3.45.1: Debug **22/22** (56,84 s); Release **23/23** (121,80 s), `perft_deep` Tiefe 5 **103,54 s**; Core-ASan/UBSan **14/14** (148,28 s).
- Weston headless: **59 bestanden, 0 Fehler, 3 erwartete Skips**; der Zwischenablage-Test wurde wegen fehlendem `wl_seat` übersprungen. `bootstrap-debian.sh --check` und `git diff --check` erfolgreich.
- Optionaler SAN-Vergleich gegen python-chess wurde mangels python-chess lokal nicht registriert; Stockfish-Differentialtest lief in Debug, Release und Core-Sanitizer erfolgreich.
- GitHub Actions Run [`50002748371`](https://github.com/sf1976/ZelyraChess/actions/runs/50002748371) bestand alle Jobs; [v0.6.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.0) ist veröffentlicht und `main` enthält den Release-Commit.
- GitHub-Release enthält Quellcodearchive ohne Binärpakete. Release-Build lokal nach `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.6.0**.
- Nicht im Umfang: PGN-Import/-Export, GUI, Suchfilter und Stellungssuche; folgen in 0.6.1–0.6.3.

## Verifizierter Release 0.5.4 – Analyse-Cache mit Provenienz

- Implementiert: Engine-Fingerabdruck mit SHA-256 des ausführbaren Programms, Startargumenten, UCI-Optionsschema sowie erkannten externen Dateien/Netzen. Datei-Hashing läuft asynchron.
- Implementiert: endliche Analyseanforderungen binden Wurzel-FEN, legalen UCI-Pfad, Chess960, Tiefe, MultiPV und effektive Optionen im Cache-Schlüssel.
- Implementiert: nur abgeschlossene Suchen mit Score pro erwartetem PV-Rang mindestens in Ziel-Tiefe werden atomar und begrenzt gespeichert. Endlossuche, Abbruch und unvollständige Suchen werden nicht gecacht.
- Implementiert: Treffer geben gespeicherte UCI-Infozeilen über dieselben Manager-Signale zurück; Anfrage-ID wird vor Wiedergabe geprüft. Engine- und Anfrageprovenienz liegt im Eintrags-JSON und wird im Engine-Log angezeigt.
- Implementiert: Cache-Formatversion 1, Größen-/Eintragsgrenzen, SHA-256-Dateinamen und Inhaltsdigest, Provenienz-Key-Prüfung, QSaveFile und beschädigungstoleranter Miss. Cachefehler verhindern Engine-Suche nicht.
- Verifiziert auf Linux Mint 22.3, GCC 13.3, Qt 6.4.2: finaler Debug `cmake --build --preset debug --parallel 2 && ctest --preset debug` **21/21**; Release entsprechender Preset **22/22** inklusive `perft_deep` (69,89 s); Core ASan/UBSan **13/13**; gezielter GUI-Engine-Manager unter ASan/UBSan **1/1**.
- GUI-Plattformläufe am finalen Stand: X11 (`QT_QPA_PLATFORM=xcb` plus Fake-UCI-Pfad) **60 bestanden, 0 Fehler, 2 erwartete Skips**; Weston headless (`scripts/test-wayland.sh`) **59 bestanden, 0 Fehler, 3 erwartete Skips** (Clipboard mangels `wl_seat`, optionaler echter Engine-Test und Recovery-Lock-Probe).
- Cache-Integrationstests prüfen persistente Treffer, identische Ergebniszeilen und Provenienz; Miss bei geändertem Netz, Tiefe oder Stellung; unvollständiges MultiPV, Abbruch, Endlossuche, beschädigte JSON und manipulierte Zeilen. `lrelease` erzeugte **291 vollständige Übersetzungen**, `desktop-file-validate` und `git diff --check` erfolgreich.
- Optionaler SAN-Differentialtest gegen python-chess wurde lokal mangels dieser Testreferenz nicht registriert; GitHub Actions installierte python-chess und bestand den vollständigen Debug-/Release-Gate. Stockfish-Differentialtest war lokal in Debug, Release und Core-Sanitizer erfolgreich.
- GitHub Actions Run [`49997438937`](https://github.com/sf1976/ZelyraChess/actions/runs/49997438937) bestand alle Jobs und veröffentlichte [v0.5.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.4). Der Release-Commit wurde fast-forward auf `main` gesetzt.
- Nach `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.5.4**. Nächster Release-Schritt: [ZC-0.6.1, Issue #1](https://github.com/sf1976/ZelyraChess/issues/1) – speicherschonender PGN-Import mit Batch-Transaktionen, Fehlerprotokoll und Dublettenerkennung.

## Verifizierter Release 0.5.3 – persistente Analysewarteschlange

- Implementiert: eigenständiges `AnalysisQueue`-Modell mit JSON-Formatversion, atomarer Speicherung via `QSaveFile`, Job-/Datei-/Pfadlängenbegrenzungen und vollständiger legaler UCI-Pfadvalidierung.
- Implementiert: Pause, Resume, Abbruch, Abschlusscursor und Neustart-Wiederherstellung; laufende Aufgaben kommen sicher als pausiert zurück.
- Integriert: Vollpartieanalyse speichert Start-/Ziel-FEN, UCI-Pfad und Baumknoten; Resume prüft den wiederhergestellten Partiebaum; aktueller Auftrag wird nach Pause erneut berechnet.
- GUI-Aktionen: Pause, Fortsetzen und separater Abbruch; Datei-/Persistenzfehler werden gemeldet. Analysewerte selbst bleiben flüchtig.
- Verifiziert auf Linux Mint 22.3, GCC 13.3, Qt 6.4.2: Debug `ctest --preset debug --output-on-failure` **21/21** (58,57 s); Release `ctest --preset release --output-on-failure` **22/22** inklusive `perft_deep` (135,69 s); Core-ASan/UBSan **13/13** (79,10 s); finale gezielte Debug- und Release-Tests `analysis_manager_tests`/`board_tests` jeweils **2/2**; GUI-ASan/UBSan **2/2** (12,83 s).
- GUI-Plattformläufe am finalen Stand: X11 `QT_QPA_PLATFORM=xcb ... board_tests`: **60 bestanden, 0 Fehler, 2 erwartete Skips**; Weston headless `scripts/test-wayland.sh`: **59 bestanden, 0 Fehler, 3 erwartete Skips** (Clipboard mangels `wl_seat`, optionaler echter Engine-Test und Recovery-Lock-Probe).
- Warteschlangentests decken atomare Persistenz, Cursor, Pause, Resume, Abschluss, fehlerhafte JSON-Erhaltung und Fortsetzung nach einem simulierten Neustart mit passendem Partiebaum ab. `lrelease`: **290 Übersetzungen vollständig**, `desktop-file-validate` und `git diff --check` erfolgreich. Release-Binary meldet 0.5.3.
- GitHub Actions Run [`49989635570`](https://github.com/sf1976/ZelyraChess/actions/runs/49989635570) bestand Debug einschließlich Wayland, Release/Perft, Sanitizer, Fuzzing und Publish; [v0.5.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.3) veröffentlicht.
- Nach `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.5.3**. Nächster konkreter Schritt: ZC-0.5.4 – Analyse-Cache mit Engine-/Netz-/Options-/Positions-/Suchbudget-Provenienz.

## Verifizierter Release 0.5.2 – Vollpartieanalyse

- Implementiert: asynchrone Tiefensuche über alle Knoten des Variantenbaums; mehrere Analyse-Engines bearbeiten je Stellung parallel. Der Plan speichert legale UCI-Pfade und FEN-Snapshots, zeigt Fortschritt und erlaubt Abbruch.
- Implementiert: flüchtige Scorezuordnung nach Engine und Knoten; Bewertung nutzt WDL nur, wenn beide verglichenen Stellungen WDL liefern, andernfalls logistische Centipawn-Punktwertkurve. Mattwerte und nicht exakte Bounds bleiben typisiert; unbekannte Scores werden ausgewiesen.
- Implementiert: Ergebnistabelle für Halbzug, SAN, Engine, Bewertung, geschätzten Punktverlust und heuristische Qualität. Schwellen und Grenzen sind in AD…2459 tokens truncated… können per Drag-and-drop umgeordnet werden, wodurch die Hauptvariante wechselt. Undo erhält Züge als Fortsetzungen, Redo folgt der Hauptvariante. Wiederholungsstatus wird für die ausgewählte Linie ermittelt. Autosave-Sitzungsformat V3 sichert Baum, Reihenfolge, Resultate und aktuellen Knoten; Sitzungen V1/V2 bleiben lesbar. Uhr-Snapshots sind innerhalb der laufenden Sitzung knotenbezogen, aber Uhrstände werden nach Neustart weiterhin nicht wiederhergestellt.

Verifikation (Linux Mint 22.3, GCC 13.2, Qt 6.4.2): Debug **20/20** (34,15 s), Release **21/21** inklusive `perft_deep` (**67,07 s**, Gesamtlauf 81,33 s), Core-ASan/UBSan **13/13** (66,32 s), X11 **49 bestanden, 0 Fehler, 2 erwartete Skips** (10,11 s), isoliertes Weston-Wayland **49 bestanden, 0 Fehler, 2 erwartete Skips** (8,67 s). Deutsche Übersetzung: **200 vollständig, 0 unvollständig**. Lokales Clang/libFuzzer-Skript war mangels Clang nicht ausführbar; die GitHub-Fuzz-Jobs liefen erfolgreich. GitHub Actions Run `49927932672`: Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish erfolgreich. Veröffentlicht unter [v0.4.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.1). Unter `/home/stefan/.local` installiert; `/home/stefan/.local/bin/zelyrachess --version` meldet **0.4.1**, `desktop-file-validate` ist erfolgreich.

## Verifizierter Release 0.4.0

`core/notation/pgn` verarbeitet einzelne Standardpartien in einem eigenen Qt-freien RAV-Baum. Unterstützt sind geordnete Tags, SetUp/FEN, legale SAN-Züge, Zugnummern, Kommentare, NAGs, Ergebnisse, semantischer Export/Roundtrip sowie Fehleroffsets. Importgrößen, Tokens, Tags, Kommentare, Halbzüge und Verschachtelung sind begrenzt. Es gibt noch keinen PGN-Dateidialog oder Variantenbaum in der GUI; mehrere Partien und Bulkimport sind Phase 0.6. Siehe [Arbeitspaket](issues/0.4.0.md), [PGN-Protokollnotiz](../protocols/pgn.md) und [ADR 0010](../architecture/decisions/0010-pgn-game-tree.md).

Prüfungen (Linux Mint 22.3, GCC 13.2, Qt 6.4.2): Debug **20/20** (33,86 s); Release **21/21** inklusive `perft_deep` (**67,14 s**, Gesamtlauf 81,46 s); Core-ASan/UBSan **13/13** (67,42 s); deterministischer PGN-Test mit **5.000 Mutationen** und Exportgrößenlimits bestanden; Clang 16/libFuzzer **50.000 Eingaben**, 23 s, Peak RSS **258 MiB**. GitHub Actions Run `49920778801`: Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish erfolgreich. Unter `/home/stefan/.local` installiert; Programm meldet 0.4.0 und `desktop-file-validate` ist erfolgreich. Reale Desktop-/Screenreader-Tests und GUI-Dateiimport/-export sind nicht ausgeführt beziehungsweise nicht enthalten.

Vorhanden: unabhängiger Standardschachkern mit legalen Zügen und Sonderregeln, FEN, SAN und UCI-Zugnotation; Qt-Brett mit SVG-Figuren, Maus-/Tastaturbedienung, Werkzeugleiste, Variantenbaum, DE/EN, Themes und Layoutspeicherung. Partiebäume mit Undo/Redo und Remisansprüchen werden in einer atomaren Wiederherstellungsdatei gesichert. Die Erkennung toter Stellungen deckt nachweisbare Fälle ab, nicht alle möglichen Festungen.

Wiederherstellung: Beschädigte, nicht lesbare oder unbekannte Sicherungen bleiben erhalten; automatische Sicherung wird in dieser Sitzung ausgesetzt und der Dateipfad angezeigt. Schreib-/Löschfehler werden gemeldet. Laden, Rekonstruktion, Serialisierung und Datei-I/O laufen über eine geordnete Hintergrundwarteschlange; zwischenzeitliche Speicheraufträge werden zusammengefasst. Beim regulären Schließen wird das Ende ausstehender Operationen abgewartet. Eine exklusive QLockFile-Sperre schützt die gemeinsame Wiederherstellungsdatei vor weiteren ZelyraChess-Instanzen. Kann die Sperre nicht erworben werden, bleibt die Anwendung spielbar und die Wiederherstellung ist ausgesetzt. Unter „Partie → Wiederherstellung erneut versuchen“ kann sie nach Freigabe erneut aktiviert werden, solange die aktuelle Partie keine ungespeicherten Änderungen einschließlich Redo-Verlauf enthält. Die Sperre gilt bis zur Zerstörung des Fensters beziehungsweise bis alle gestarteten Dateioperationen beendet sind. Bei abruptem Abbruch kann die letzte noch ausstehende Sicherung fehlen; langsame oder hängende I/O kann das Schließen verzögern; nach fünf Sekunden weist die Statusleiste auf die Verzögerung hin. Ein sicherer Abbruch hängender I/O ist nicht implementiert. Das Erstellen des Schnappschusses und andere GUI-Arbeit wurden nicht auf Latenz gemessen.

Weitere offene Punkte: 4096-Byte-FEN-Importgrenze bei extrem langen Zählern am absoluten Maximum (ADR 0002), allgemeine Erkennung toter Stellungen, reale Wayland-/HiDPI-/Mehrmonitor- und Screenreader-Tests, Langzeit-Fuzzing, Performance-Benchmarks, Distributionspakete und abschließende Lizenzprüfung. Engine-Analyse zeigt derzeit eine PV-Zeile; mehrere MultiPV-Zeilen, Bewertungsgraph, Cache und Partieklassifikation fehlen. Engine-gegen-Engine-Partien sind manuell startbar; Turnierplanung, parallele Partien und Ressourcenbudget fehlen. Uhrstände werden bei Absturz-Wiederherstellung nicht gesichert. PGN-Dateidialoge und Datenbank fehlen; die UI-Historie ist keine dauerhafte Partiedatenbank.

## Verifizierter Release 0.3.1

Implementiert sind monotone Fischer-, Bronstein- und klassische Uhren, fünf Zeitkontroll-Presets, Uhrenanzeige, lokale Preset-Persistenz, UCI-Zeitlimits sowie Undo/Redo-Wiederherstellung der Uhr-Schnappschüsse. Zeitablauf stoppt Eingabe und Engine-Suche; verspätete Engine-Antworten werden verworfen. Wiederhergestellte Partien starten die gewählte Uhr neu, da Session-Dateien noch keine Uhrdaten enthalten.

Verifikation: Debug **18/18**; Release **19/19** einschließlich `perft_deep` (83,74 s); Core-ASan/UBSan **12/12**; X11 und isoliertes Headless-Wayland jeweils **41 bestanden, 2 erwartete Hilfstests übersprungen**. GitHub Actions Run `49899798699` erfolgreich. Installation unter `/home/stefan/.local`, Programmversion 0.3.1 und `desktop-file-validate` erfolgreich. Echte interaktive Zeitmessung, reale Wayland-Desktop-/HiDPI-/Screenreader-Tests und Distributionspakete sind nicht verifiziert.

## Verifizierter Release 0.3.3

Engine-gegen-Engine-Partien verwenden zwei getrennte UCI-Prozesse und nur eine gleichzeitige Suche. UCI-Züge werden serverseitig gegen Seite, Generation, Ausgangsposition und legale Züge geprüft. Das Fenster erlaubt explizite Auswahl zweier Programme, Start/Stop, Zeitkontrolle und automatische Wiederherstellung der Partie. Bei Wiederherstellung startet die Partie lokal und pausiert; keine Engine wird automatisch gestartet. Fake-Engine-Tests decken die vollständige Mattpartie `1. f3 e5 2. g4 Qh4#`, Uhrenlimits, illegale Züge, verspätete Ergebnisse, Shutdown und Recovery ab. Turnierplaner, parallele Bretter, Ressourcenbudget und persistente Uhrstände sind nicht enthalten.

Prüfungen (Linux Mint 22.3, GCC 13.2, Qt 6.4.2): Debug **19/19** (29,97 s); Release **20/20** einschließlich `perft_deep` (**68,51 s**, Gesamtlauf 82,49 s); Core-ASan/UBSan **12/12** (51,97 s); GUI-ASan/UBSan UCI-Prozess/Engine-Match und vollständige `board_tests` **2/2 CTest-Ziele bestanden** (10,44 s); X11 `board_tests` **48 bestanden, 2 erwartete Hilfstest-Skips** (9,85 s); isoliertes Weston-Wayland **48 bestanden, 2 erwartete Hilfstest-Skips** (7,87 s). Übersetzung `lrelease`: **198 vollständig, 0 unvollständig**. GitHub Actions Run `49915528443`: Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish erfolgreich. Unter `/home/stefan/.local` installiert; `--version` meldet 0.3.3 und `desktop-file-validate` ist erfolgreich. Nicht ausgeführt: reale Engine-gegen-Engine-Partie mit zwei Produktionsengines, reale Wayland-Desktop-/HiDPI-/Screenreader-Tests, Uhrfortsetzung nach Recovery, Distributionspakete.

## Release 0.3.2 (veröffentlicht)

Umgesetzt, lokal und remote verifiziert: typisierte Ergebnisse für Remisvereinbarung/Aufgabe; Sitzungsformat V2 mit Rückwärtslesbarkeit von V1; dynamische, engine-spezifische Skill-/Elo-Profile; UCI-Ponder-Suche mit `ponderhit` bei korrekter und Stop/Neusuche bei falscher Vorhersage. Debug **18/18**; Release **19/19** einschließlich `perft_deep` (**71,39 s**); Core-ASan/UBSan **12/12**; X11 und isoliertes Headless-Wayland jeweils **45 bestanden, 2 erwartete Hilfstest-Skips**. Umgebung: Linux Mint 22.3, GCC 13.2, Qt 6.4.2. GitHub Actions Run `49906005869`: Debug, Release, Sanitizer, Fuzzing und Publish erfolgreich. Lokal unter `/home/stefan/.local` installiert; `--version` meldet 0.3.2 und der Desktop-Eintrag besteht die Validierung. Nicht ausgeführt: reale Wayland-Desktop-/HiDPI-/Screenreader-Tests, Distributionspakete und Echt-Engine-Pondering gegen mehrere Engines.

Prüfungen für Release 0.3.0 (Linux Mint 22.3, GCC 13.2, Qt 6.4.2): Debug **17/17**; Release **18/18** einschließlich `perft_deep` (67,46 s); Core-ASan/UBSan **11/11**. `board_tests`: X11 und isoliertes Headless-Wayland jeweils **35 bestanden, 2 erwartete Hilfstests übersprungen**. Neue Fake-UCI-Integration prüft die Partie 1. e4 e5 nach Wahl von Weiß. Stockfish- und SAN-Differentialtests bestanden. Nicht ausgeführt: GUI-ASan/UBSan, realer interaktiver Engine-Spieltest gegen Stockfish, echte Wayland-Desktop-Sitzung, Screenreader, HiDPI und reale Grafikhardware. GitHub-Actions-Lauf steht noch aus.

Historische Prüfungen für Release 0.2.0 (Linux Mint 22.3, GCC 13, Qt 6.4.2): Release **18/18** einschließlich `perft_deep` (69,31 s); Debug **17/17** ohne `perft_deep`; Core-ASan/UBSan **11/11** ohne `perft_deep`; GUI-ASan/UBSan **16/16** ohne `perft_deep`. X11 und isoliertes Headless-Wayland jeweils **34 Qt-Prüfungen bestanden, 2 erwartete Hilfstests übersprungen**. Fake-Engine-Tests prüfen Liveanzeige, Stop, gespeicherte Profilauswahl, Ressourcenwerte, veraltete Antworten und UCI-Eingabegrenzen. `scripts/fuzz-fen.sh` mit Clang 16: 100.000 Eingaben ohne Befund; `scripts/fuzz-session.sh`: 50.000 Eingaben ohne Befund, Peak RSS 102 MB. GUI-Smokes mit Stockfish (`/usr/games/stockfish`) und GNU Chess (`/usr/games/gnuchess --uci`) bestanden. GitHub Actions Run `49887906701`: Debug, Release, Sanitizer, Weston-Wayland, Fuzz und Publish erfolgreich. Echter Wayland-Desktop, Screenreader, HiDPI und reale Grafikhardware bleiben ungeprüft.

Nächstes Arbeitspaket nach Veröffentlichung von 0.3.3: ZC-0.4.0 – PGN-Parser und Export mit Tags, Kommentaren, NAGs und verschachtelten Varianten. 0.3.3 stellt kein DEB/AppImage/Flatpak-Paket bereit; die GitHub-Releases enthalten Quellcodearchive und Buildanleitung.

## Historische Arbeitsberichte

Roadmap-Steuerung: Master-Roadmap 0.1–3.0 übernommen, Release-Gate 0.1 nicht erfüllt. ZC-0.1.0 ist in Arbeit: Debug und Release lokal gebaut und je 4/4 Tests bestanden; Bootstrap `scripts/bootstrap-debian.sh --check` erfolgreich. GitHub Actions: erster Lauf für Commit 1cc9650 erfolgreich (Debug, Release und Sanitizer). Lokale Arbeitspaket-Issues unter docs/development/issues; technische Kriterien vor Ausführung konkretisieren. GPL-3.0-or-later vom Projektverantwortlichen bestätigt. Keine Veröffentlichung.

ZC-0.1.1 in Arbeit: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`: 4/4 erfolgreich. `cmake --preset release && cmake --build --preset release && ctest --preset release`: 5/5 erfolgreich, einschließlich Perft-Tiefentest. Nach Ergänzung von Sonderzugtests Release-Build und `ctest --test-dir build/release --output-on-failure -E perft_deep`: 4/4 erfolgreich; Perft-Code seit dem Tiefentest unverändert. GCC 13.3, Qt 6.4.2, CMake 3.28.3, Ninja unter Linux Mint/Ubuntu-Basis. Kein Coverage-gesteuertes Fuzzing ausgeführt; GUI-Smoke bisher nur Offscreen-Start ohne Interaktion.

ZC-0.1.1: unabhängiger Differentialtest gegen lokal installiertes Stockfish 16 ergänzt: 1.444 Positionen (Seed 0xC4E55; 24 deterministische Partien und vier Sonderpositionen) ohne Abweichung der legalen Zugmengen. `ctest --test-dir build/release -V -R ^stockfish_differential$`: bestanden. `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`: 5/5 bestanden. Release nach Neubau: `ctest --test-dir build/release --output-on-failure -E perft_deep`: 5/5 bestanden; unveränderter Tiefentest wurde zuvor bestanden. Test wird nur bei erkanntem Python 3 und Stockfish registriert; CI ist entsprechend konfiguriert, aber noch nicht ausgeführt. Weitere Fuzzverfahren und unabhängige Prüfungen bleiben offen.

ZC-0.1.4 in Arbeit: deterministischer FEN-Mutationstest mit 30.000 Eingaben und Seed 0xFE4F00D, begrenzten Eingaben und Roundtrip-Prüfung ergänzt. GCC 13.3 ASan/UBSan, Core-only: `cmake -S . -B build/sanitizers -G Ninja -DCMAKE_BUILD_TYPE=Debug -DZELYRACHESS_BUILD_GUI=OFF -DZELYRACHESS_SANITIZERS=ON && cmake --build build/sanitizers && ctest --test-dir build/sanitizers --output-on-failure`: 6/6 bestanden. Debug 6/6, Release ohne unveränderten Tiefentest 6/6 bestanden. Dies ist ein kurzer deterministischer Mutationstest, kein Coverage-gesteuertes Langzeit-Fuzzing; GUI und externe Engine sind nicht sanitizer-instrumentiert. CI-Sanitizer-Job konfiguriert, nicht ausgeführt. Zum späteren Übersetzungsstand siehe unten.

ZC-0.1.2 in Arbeit: FEN lehnt benachbarte Ziffern in einem Rang ab. `fromValidatedFen` kombiniert Syntax und vorhandene strukturelle Prüfung; keine vollständige Erreichbarkeitsprüfung. Tests ergänzt für ungültige Königsstellungen, Rochade- und En-passant-Rechte, Bauern auf Grundreihen, Zählergrenzen, Formatierung und Roundtrip. Ein fehlerhaftes Testfixture wurde nach erstem fehlgeschlagenem Lauf korrigiert. Aktuelle Testergebnisse siehe nächsten Eintrag.

ZC-0.1.2 Prüflauf: `cmake --build --preset debug && ctest --preset debug` 6/6; `cmake --preset release && cmake --build --preset release && ctest --preset release` 7/7 einschließlich Perft-Tiefe 5; `cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers` 6/6. GCC 13.3, Qt 6.4.2, Stockfish 16. Kein manueller GUI-Test oder Coverage-gesteuertes Fuzzing. Vollständige Erkennung toter Stellungen bleibt offen.

ZC-0.1.2 UCI-Zugnotation: legale Standardzüge werden geprüft eingelesen und ausgegeben; Rochade, En passant und vier Umwandlungen abgedeckt. Nullzug und UCI_Chess960 fehlen bewusst, Engine-Protokoll ist nicht implementiert. Debug 7/7, Release ohne den unveränderten Perft-Tiefentest 7/7, ASan/UBSan Core-only 7/7; der Stockfish-Differentialtest nutzt die neue Ausgabe. GCC 13.3, Qt 6.4.2, Stockfish 16. Kein GUI-Workflow für UCI-Notation vorhanden.

ZC-0.1.2 SAN: kanonischer Standard-SAN-Parser und -Formatierer mit Mehrdeutigkeitsauflösung, Rochade, En passant, Umwandlung, Schach und Matt. Parser akzeptiert ausschließlich exakt kanonische Schreibweisen; keine PGN-Annotationen, alternativen Schreibweisen oder Chess960. Debug 8/8, Release ohne den unveränderten Perft-Tiefentest 8/8, ASan/UBSan Core-only 8/8. Damals noch keine unabhängige SAN-Differentialprüfung oder GUI-Integration; spätere Ergebnisse siehe unten. GCC 13.3, Qt 6.4.2, Stockfish 16.

ZC-0.1.2 Remisansprüche: Dreifachwiederholung und 50-Züge-Regel lassen sich für aktuelle Stellung oder angekündigten legalen Zug beanspruchen; der angekündigte Zug wird nicht ausgeführt. Anspruch kann separat zurückgenommen/wiederholt werden; neue Verzweigung verwirft den rückgängig gemachten Anspruch. Ein Menü bietet berechtigte Ansprüche an. Debug 8/8, Release ohne unveränderten Perft-Tiefentest 8/8, ASan/UBSan Core-only 8/8; nach Erweiterung der Bauernzug-Regression `game_tests` in allen drei Builds erneut bestanden. Qt-Offscreen-Start zwei Sekunden erfolgreich; Der Anspruchsdialog und tatsächliche Wayland-Sitzungen nicht getestet; spätere X11-Bretttests siehe unten. Weder Ansprüche noch angekündigte Züge werden persistent gespeichert.

GUI-Fortschritt: Board in `src/ui/board/board.h` ausgelagert; Ziehen mit der Maus und Brettbedienung mit Pfeiltasten/Leertaste ergänzt. Qt-Test für Klickzug, illegalen Klick, Undo/Redo, Drag-and-drop und Tastatur im Offscreen-Modus bestanden (`ctest --test-dir build/debug --output-on-failure -R ^board_tests$`); derselbe Test unter vorhandener X11-Sitzung mit `QT_QPA_PLATFORM=xcb build/debug/board_tests` bestanden (3 QtTest-Prüfungen). Wayland, Remisanspruchsdialog und manuelle GUI-Prüfung bleiben offen. Release-Tests vor den letzten GUI-Änderungen: 10/10 einschließlich Perft-Tiefe 5; danach Release-Build und aktualisierter GUI-Test erneut erfolgreich; vollständiger Debug-Lauf 9/9 bestanden.

Übersetzungsgrundlagen: 32 bestehende UI-Texte in `resources/translations/zelyrachess_de.ts`; bei deutscher Systemlocale lädt die Anwendung die erzeugte QM-Datei aus dem Unterordner `translations`, Englisch ist Ausgangssprache. `lrelease` ist Build-Voraussetzung für die GUI. Qt-Test prüft Laden und übersetzten Status, aber nicht jede Zeichenfolge oder reale Systemlocale; manuelle Sprachwahl und veröffentlichte Installationspakete fehlen; ein später ergänztes Installationsziel installiert die QM-Datei. `cmake --build --preset debug && ctest --preset debug`: 9/9 bestanden; Release-Build und `ctest --test-dir build/release --output-on-failure -E perft_deep`: 9/9 bestanden. Core und Perft-Tiefentest unverändert. GUI-Build GCC 13.3 und Qt 6.4.2; CI nicht ausgeführt.

SVG-Figuren: eigener Satz mit zwölf Dateien in resources/pieces, als Qt-Ressourcen eingebunden und mit Qt SVG gerendert. Qt-Test validiert alle SVG-Dateien und prüft, dass sie sichtbare Pixel liefern; Brettinteraktion und Übersetzung bleiben getestet. Debug 9/9 und Release 9/9 ohne unveränderten Perft-Tiefentest bestanden; derselbe Qt-Test unter X11 bestanden. Keine umfassende visuelle Qualitätsprüfung, HiDPI-/Wayland- oder Benutzerstudie. Qt SVG ist neue GUI-Abhängigkeit; Core-only bleibt unabhängig.

Umbenennung: Quellcode, C++-Namensraum, CMake-Ziele und Optionen, Qt-Ressourcen, Übersetzungen und lokale Arbeitskopie heißen ZelyraChess. Neue Presets nutzen build/zelyra-debug, build/zelyra-release und build/zelyra-sanitizers. Das GitHub-Repository wurde vom Projektverantwortlichen in sf1976/ZelyraChess umbenannt; origin wurde entsprechend aktualisiert. Noch kein Release.

Umbenennung überprüft: frische Builds `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`: 9/9; entsprechender Release-Preset: 10/10 einschließlich Perft-Tiefe 5; Sanitizer-Preset: 8/8. Qt-Bretttest unter X11 mit `QT_QPA_PLATFORM=xcb build/zelyra-debug/board_tests`: 5/5 QtTest-Prüfungen. GCC 13.3, Qt 6.4.2, Stockfish 16. Das Remote wurde nach der bestätigten GitHub-Umbenennung aktualisiert.

GitHub Actions: Lauf 1 für den ersten vollständigen Projektcommit `1cc9650d841637d83b17aa12f1183e6417cdd349` erfolgreich (Debug, Release, Sanitizer). Ein späterer Dokumentationscommit kann einen neuen Lauf auslösen.

Anwendungsthemes: Ansicht → Anwendungsdesign bietet System, Hell und Dunkel. Auswahl wird über QSettings lokal gespeichert. System stellt die beim Start erfasste Palette wieder her; ein Wechsel der Systempalette während der Laufzeit wird noch nicht automatisch übernommen. QT-Offscreen-Test prüft Paletten, Speicherung und Wiederherstellung; derselbe Test läuft unter X11. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest, X11-QtTest 6/6. Kein visueller Barrierefreiheits-, HiDPI- oder Wayland-Audit. Änderungen nach GitHub-Commit d1fac23 sind noch lokal.

Brettorientierung: Koordinaten folgen der Brettdrehung, letzter Zug und im Schach stehender König werden markiert. Der Game Core speichert den letzten Zug pro Verlaufszustand; Tests prüfen Undo/Redo, Reset und eine neue Variante. Qt-Test prüft die Farbänderung des letzten Zuges nach Undo/Redo; X11-Test bestanden. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest, ASan/UBSan 8/8; X11-QtTest 6/6. Visuelle Prüfung der Koordinaten und Schachmarkierung auf HiDPI und Wayland steht aus. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Verlustschutz (2026-12-16): Neue Partie und Fensterschließen fragen bei vorhandenem Verlauf oder einem Remisanspruch nach; Abbrechen ist voreingestellt. Der Schutz erkennt auch einen vollständig zurückgenommenen Verlauf mit möglichem Redo. Qt-Test bestätigt Abbrechen und Verwerfen, inklusive Schließen; Kern-Tests prüfen die Verlaufszustände. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest, ASan/UBSan 8/8; X11-QtTest 7/7. Kein Autosave, Absturzschutz oder PGN-Speichern. Änderungen seit GitHub-Commit d1fac23 sind lokal.

GUI-Sonderfalltests (2026-12-16): Qt-Test bestätigt Zugausführung nach Brettdrehung, Abbruch des Umwandlungsdialogs ohne Stellungsänderung, Springerumwandlung mit Undo sowie Schachstatus und eine sichtbare rote Königshervorhebung. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest; QtTest unter X11 10/10 einschließlich Initialisierung/Aufräumen. Weitere visuelle Prüfungen, Wayland und umfassende Randfälle bleiben offen. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Zugliste (2026-12-16): Das Hauptfenster zeigt die ausgeführten Züge in SAN in einem andockbaren Bereich. Game Core speichert SAN je Verlaufszustand; Undo, Redo, Reset und ein neuer Zug nach Undo werden berücksichtigt. Keine Navigation oder Bearbeitung in der Liste, keine Varianten oder Persistenz. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest, ASan/UBSan 8/8; X11-QtTest 10/10 inklusive Initialisierung/Aufräumen. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Fensteranordnung (2026-12-16): Fenstergeometrie und Zuglisten-Dockzustand werden beim bestätigten Schließen über versionierte QSettings-Schlüssel gespeichert und beim Start geladen. Fehlende oder beschädigte Daten verwenden Standardwerte; abgebrochenes Schließen speichert kein Layout. Qt-Test nutzt temporäre Einstellungen und prüft Wiederherstellung, beschädigte Daten und Abbruch. Debug 9/9, Release 9/9 ohne unveränderten Perft-Tiefentest; X11-QtTest 11/11 einschließlich Initialisierung/Aufräumen. Kein Wayland-/Mehrmonitor-Test, keine explizite Meldung bei Schreibfehlern der Einstellungen. Die Partie wird nicht gespeichert. Änderungen seit GitHub-Commit d1fac23 sind lokal.

SAN-Differentialtest (2026-12-16): Gegen separat installiertes python-chess 1.11.2 (GPL-3.0-or-later, nur Testreferenz) wurden 13.774 legale Züge in 485 deterministischen Stellungen verglichen, einschließlich Rochade, En passant, Umwandlung und Mehrdeutigkeit. Debug 10/10, Release 10/10 ohne unveränderten Perft-Tiefentest, ASan/UBSan 9/9. Ohne python-chess wird der Test nicht registriert; dies wird bei CMake-Konfiguration gemeldet. CI-Konfiguration für den optionalen Test ergänzt, noch nicht ausgeführt. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Lokale Installation (2026-12-16): CMake-Installationsziel und `scripts/install.sh` installieren Programm, Desktop-Eintrag, SVG-Icon, Übersetzung und Lizenzhinweise unter einem wählbaren Präfix; beim installierten Programm wird der relative Datenpfad für Übersetzungen berücksichtigt. Qt-Test prüft den Suchpfad; CTest installiert in ein Build-Testverzeichnis und prüft Dateien/Übersetzungs-Hash. Installiertes Debug-Programm lief zwei Sekunden offscreen; `desktop-file-validate` erfolgreich. Nach abschließender Ergänzung der Lizenzdateien: Release 12/12 ohne unveränderten Perft-Tiefentest; Debug 3/3 relevante GUI-/Installations-/Desktop-Tests, zuvor 11/11 voller Debug-Lauf. Keine Installation ins Benutzerprofil oder System, keine echten DEB/AppImage/Flatpak-Pakete, keine Prüfung der Desktop-Menüeinbindung oder Wayland. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Werkzeugleiste (2026-12-16): Neue Partie, Undo, Redo und Brett drehen verwenden gemeinsame Menü-/Toolbar-Aktionen; Undo/Redo sind abhängig vom Game-Core-Verlauf aktiviert. Die Leistenposition wird mit dem Fensterlayout gespeichert. Qt-Test prüft Aktivierung, Ausführung und Wiederherstellung; Game-Tests prüfen die Verfügbarkeit auch für Remisansprüche. Debug 12/12, Release 12/12 ohne unveränderten Perft-Tiefentest, ASan/UBSan 9/9; X11-QtTest 13/13 einschließlich Initialisierung/Aufräumen. Keine frei konfigurierbare Aktionsauswahl und kein Wayland-Test. Änderungen seit GitHub-Commit d1fac23 sind lokal.

FEN-Fuzzing (2026-12-16): Coverage-gesteuerter Clang-16/libFuzzer-Lauf mit ASan/UBSan, Seed 62467 und sechs Korpusdateien: 100.000 Eingaben in 3 Sekunden, keine weiteren Fehler nach Behebung eines 32-Bit-Zählerüberlaufs. Regressionsfall für 4294967295 ergänzt. FEN-Zähler sind jetzt normalisierte Dezimalzeichenfolgen; `halfmoveClock()` sättigt am unsigned-Maximum. Offene Grenze: Bereits 256 Byte lange Eingaben können nach einem Zug einen Export über der Importgrenze erzeugen; dann ist dieser Export nicht reimportierbar (ADR 0002). Debug 12/12, Release 13/13 einschließlich Perft-Tiefe 5 und Sanitizer 9/9; nach Ergänzung des Längenrandtests `position_tests` in allen drei Konfigurationen erneut bestanden. Fuzz-CI konfiguriert, nicht ausgeführt; Langzeit-Fuzzing fehlt. Änderungen seit GitHub-Commit d1fac23 sind lokal.

Wayland-Test (2026-12-16): Weston 13 wurde als lokales Testwerkzeug installiert. `scripts/test-wayland.sh` startet einen isolierten Headless-Weston mit Software-Rendering und führt Qt-Bretttests über `QT_QPA_PLATFORM=wayland` aus: 13/13 QtTest-Prüfungen einschließlich Initialisierung/Aufräumen; Debug-Ctest 12/12. Der Test verwendet generisches Theme, deaktivierte Qt-Accessibility und synthetische Qt-Eingaben; keine echten Eingabegeräte, Hardwarebeschleunigung, HiDPI oder reale Desktop-Sitzung geprüft. Ein erster Headless-Lauf mit übernommener Cinnamon/GTK3-Integration meldete eine GDK-Seat-Warnung und EGL-Warnungen; ohne diese Host-Integration blieb der isolierte Lauf warnungsfrei. Reale GTK-/Desktopintegration bleibt ungeprüft. Ein CI-Schritt ist konfiguriert, aber noch nicht auf GitHub ausgeführt. Änderungen seit GitHub-Commit d1fac23 sind lokal.

0.1-Weiterentwicklung: Tote Stellungen, Partiewiederherstellung, GUI-Korrekturen und erweitertes Fuzzing (2026-12-16):
- **Regelkern & Perft (ZC-0.1.1 / ZC-0.1.2):** `Outcome::DeadPosition` ergänzt für mathematisch nachweisbare tote Stellungen ohne falsch-positive Meldungen: vollständig blockierte König-und-Bauern-Barrieren (inkl. Königs-Erreichbarkeits-Flood-Fill und En-passant-Prüfung) sowie begrenzte vollständige Zustandsraumsuche (<= 64 Zustände, fängt u. a. erzwungene Schlagzüge in unzureichendes Material). Remisansprüche mit angekündigtem Mattzug werden gemäß FIDE-Vorrang abgelehnt. Perft um die Standard-Referenzpositionen 4, 5 und 6 erweitert (alle Werte vorab gegen Stockfish 16 verifiziert); zusätzliche Sonderzugtests für horizontale En-passant-Fesselung, Rochaderechtsverlust durch Turmschlag, Doppel-Schach und Fesselungslinien. `parseSan` durch strikt äquivalente Zeichen-/Figuren-Vorfilterung beschleunigt. Offene Grenze: Allgemeine FIDE-5.2.2-Erkennung beliebiger komplexer Festungen bleibt unvollständig; die Eingabegrenze wurde auf 4096 Byte erweitert; ein Folge-FEN am absoluten Maximum kann weiter anwachsen (ADR 0002).
- **Automatische Partiewiederherstellung (ADR 0003):** Qt-unabhängiges versioniertes Format `ZELYRA_SESSION_V1` in `src/core/game/session.h/.cpp` mit Größen- und Zuglimits (256 KiB / 20.000 Züge), `fromValidatedFen`, vollständigem legalem Zug-Replay und erneuter Regelprüfung von Remisansprüchen (inkl. angekündigter Züge und langes Start-FEN). Atomare Speicherung per `QSaveFile` in `SessionStore` (`src/ui/board/session_store.h`), Wiederherstellungsabfrage beim Start, Bereinigung bei bestätigtem Verwerfen/Schließen sowie Fehlerbehandlung beschädigter Sicherungen.
- **GUI, Zugänglichkeit, Sprache & CLI (ZC-0.1.3 / ZC-0.1.4):** Behobener GUI-Fehler: Beendete Partien (z. B. Remis/tote Stellung) sperren jetzt Figurenauswahl, Zugpunkte und Dialoge. Schutz vor Division durch Null bei extrem kleiner Geometrie, visuelles Drag-Feedback, `Escape`-Abbruch, dynamische `accessibleName`/`accessibleDescription` auf dem Brett, persistente Einstellung `Dunkles Brett`, Laufzeit-Sprachumschaltung (`System`/`English`/`Deutsch`) über `LanguageController` mit `retranslateUi()`, 48 deutsche Übersetzungen (0 offen) sowie `--version`-Option (im `install_smoke`-Test geprüft). Interaktive Qt-Tests ergänzt für Remisanspruchsdialog, Eingabesperre bei beendeter Partie, Absturz-Wiederherstellung, Sprachumschaltung/Vollständigkeit, dunkles Brett und Tastatur/Barrierefreiheit.
- **Parser-Fuzzing (ZC-0.1.4):** Deterministischer `parser_mutation_tests` (45.000 Mutationen für SAN, UCI und Session unter ASan/UBSan) sowie coverage-gesteuerter Clang-16/libFuzzer `session_fuzzer` (`scripts/fuzz-session.sh`, 2 Korpusdateien, CI-Schritt ergänzt).
- **Verifizierte Prüfläufe (GCC 13.3, Clang 16.0.6, Qt 6.4.2, CMake 3.28.3, Ninja, Stockfish 16, python-chess 1.11.2, Weston 13, Linux Mint 22.3, Intel i7-7600U, 0 Compiler-Warnungen):**
  - `./scripts/bootstrap-debian.sh --check`: bestanden.
  - Debug (`cmake --preset debug -DZELYRACHESS_PYTHON_CHESS_PATH="$PWD/build/test-oracle" && cmake --build --preset debug && ctest --preset debug`): **14/14 bestanden** (64,04 s).
  - Release vollständig (`cmake --preset release -DZELYRACHESS_PYTHON_CHESS_PATH="$PWD/build/test-oracle" && cmake --build --preset release && ctest --preset release`): **15/15 bestanden** (223,89 s) inkl. erweitertem `perft_deep` (195,83 s: Startstellung 1–5 = 20/400/8902/197281/4865609; Kiwipete 2–3 = 2039/97862; Pos 3 Tiefe 3–4 = 2812/43238; Pos 4 Tiefe 3–4 = 9467/422333; Pos 5 Tiefe 2–4 = 1486/62379/2103487; Pos 6 Tiefe 2–3 = 2079/89890); nach abschließender `san.cpp`-Optimierung inkrementeller Release-Build und `ctest --test-dir build/zelyra-release --output-on-failure -E '^perft_deep$'`: **14/14 bestanden** (13,58 s; `position.cpp` / `perft_deep` unverändert).
  - Core-only Release (`cmake -S . -B build/core-verify -G Ninja -DCMAKE_BUILD_TYPE=Release -DZELYRACHESS_BUILD_GUI=OFF && cmake --build build/core-verify && ctest --test-dir build/core-verify --output-on-failure -E 'perft_deep|differential'`): **9/9 bestanden** (3,99 s).
  - ASan/UBSan Core-only (`cmake --preset sanitizers -DZELYRACHESS_PYTHON_CHESS_PATH="$PWD/build/test-oracle" && cmake --build --preset sanitizers && ctest --preset sanitizers`): **11/11 bestanden** (222,23 s).
  - X11 (`QT_QPA_PLATFORM=xcb ./build/zelyra-debug/board_tests`): **18/18 QtTest-Prüfungen bestanden** (4,06 s).
  - Isoliertes Wayland (`./scripts/test-wayland.sh` mit Weston 13): **18/18 QtTest-Prüfungen bestanden** (4,01 s, warnungsfrei).
  - Release-Binärdatei: `./build/zelyra-release/zelyrachess --version` -> `ZelyraChess 0.1.0`; Offscreen-Start lief 2 s sauber bis Timeout.
  - Coverage-Fuzzing Clang 16/libFuzzer + ASan/UBSan: `scripts/fuzz-fen.sh` (100.000 Eingaben, Seed 62467, 0 Funde) und `scripts/fuzz-session.sh` (50.000 Eingaben, Seed 62467, 8 s, 6.250 exec/s, Peak RSS 103 MB, 2.038 Edges / 7.234 Features, 0 Funde).
- **Nicht ausgeführte Prüfungen (offen vor Release-Freigabe):**
  - GitHub-Actions-CI-Lauf für sämtliche lokalen Änderungen nach Commit `d1fac23` (kein Remote-Push ohne Zustimmung).
  - Reale Wayland-Desktop-Sitzung (nicht-headless Compositor, Hardware-GPU, echte Eingabegeräte, HiDPI, Mehrmonitor, reale GTK-/Desktop-Menüeinbindung).
  - Reale Screenreader-/AT-SPI-Zugänglichkeitsprüfung (z. B. Orca; isolierter Weston-Lauf deaktiviert `QT_ACCESSIBILITY=0`).
  - Visuelle Qualitätsprüfung von SVG-Figuren, Koordinaten, Kontrasten und Themes unter realen Auflösungen.
  - Mehrstündiges Langzeit-Fuzzing und sanitizer-instrumentierter GUI-Build.
  - Reproduzierbare Performance-Benchmarks (Kaltstart, FPS, Latenz mit >= 5 Wiederholungen).
  - Distributionspakete (DEB/AppImage/Flatpak) und abschließende Drittanbieter-Lizenzprüfung einer fertigen Binärdistribution.


## Integrierte Pakete 0.7.10–0.7.12

- Die [Buchverwaltung und Analyseberater](../opening-and-endgame.md) sind auf Basis von 0.7.8 integriert. Die parallel bearbeitete Datenpaketversion 0.7.9 ist ein eigener Arbeitsschritt.
- Der externe Lichess-Parser, das Tokenformat, Fehlerpfade und die Auswertung sind lokal prüfbar. Die authentifizierte Live-Abfrage benötigt einen persönlichen Lichess-Token. Die Lizenz- und Formatprüfung für Nalimov und Shredderbases steht in der Bedienungsdokumentation.

## Integrierte Pakete 0.8 – Engine Laboratory

- ZC-0.8.0 bis ZC-0.8.5 sind lokal integriert. Das Engine-Labor verbindet Turnierplanung, parallele Partien im CPU-/Adressraumbudget, Fischer-Uhr oder feste Tiefe, gepaarte Eröffnungen, Autosave, Wiederaufnahme, Ergebnisregeln, Vergleich und Export.
- Der lokale Prozessabbruchtest erhielt einen bestätigten Datensatz und setzte nur die verbleibende Begegnung fort. UCI-/CECP-v2-Farbwechselspiele mit Stockfish 17.1 und GNU Chess 6.2.9 bestanden. Die PGN- und CSV-Ausgabe sowie statistische Referenzfälle sind geprüft.
- Debug und Release: vier einschlägige CTest-Targets und Qt-Offscreen-Paarungsvorschau. ASan/UBSan: Turnierplanung und Statistik. Umgebung: Debian 13, GCC 14.2, Qt 6.8.2, CMake 3.31 und Ninja 1.12.
- In [v0.9.6](https://github.com/sf1976/ZelyraChess/releases/tag/v0.9.6) integriert; lokale Debug-/Release-Tests sowie [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) bestanden. Reale Desktop-/Hardware-Abnahme und Auto232-Gerätetest bleiben aus. Bedienung und Grenzen: [Engine-Labor](../tournament-lab.md).

## Integrierte Pakete 0.9 – Training Studio

- ZC-0.9.0 bis ZC-0.9.6 sind im nativen Trainingsstudio integriert. Aufgaben, Eröffnungs-PGN, Partiezuganalyse, Wiederholungen und Vorgabepartien verwenden das gemeinsame Regelmodell.
- Das lokale Profil speichert Wissensstand, Lernzeiten und Wiederholungen in einer versionierten, atomar geschriebenen Datei. Die Aufgabenbibliothek enthält legale Stellungen und Antworten. Der UCI-Trainer trennt Bewertung und begrenzte Spielstärke.
- Die Bedienung ist in [Trainingsstudio](../training-studio.md), die Testabdeckung in [TESTING.md](../../TESTING.md) beschrieben. [v0.9.6](https://github.com/sf1976/ZelyraChess/releases/tag/v0.9.6) wurde lokal und per [GitHub Actions Run 50559526829](https://github.com/sf1976/ZelyraChess/actions/runs/50559526829) verifiziert. Reale Desktop-Abnahme steht aus.
