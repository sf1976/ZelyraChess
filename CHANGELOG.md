# Changelog

## [3.3.0] – 2026-12-22

- UX (Werkzeugleiste neu gestaltet): Die Leiste „Game“ ist jetzt kompakt und in vier Gruppen gegliedert – **Partie** (*Neue Partie* mit Beschriftung, *Rückgängig*, *Wiederholen*), **Brett** (*Brett drehen*, *Stellung bearbeiten*), **Gegner & Analyse** (*Gegen Engine spielen*, *Stellung analysieren*, *Partie pausieren*) und **Export** (ein Dropdown *Exportieren & Teilen* mit PGN, PDF, HTML, JSON und Links). Alle Schaltflächen außer „Neue Partie“ sind reine Symbole mit Tooltip inkl. Tastenkürzel.
- Entfernt: die zwei getrennten Export-Schaltflächen (*Export PGN…*, *PDF Export*) – sie stecken jetzt im Export-Dropdown.

## [3.2.9] – 2026-12-22

- Fix (Zugliste-Buttons): Starre `24 px`-Höhe entfernt und kompaktes eigenes Button-Padding (`3px 8px`, `9 pt`, `minHeight 26 px`) für `↑ N → 1` / `↓ 1 → N` sowie `♞ Figuren` / `Klassisch` ergänzt – kein abgeschnittener Text mehr.
- UX (Menü „Ansicht“ aufgeräumt): Übersichtliche Gruppierung mit *Brett drehen* direkt oben sowie klaren Untermenüs (**Duale Anzeige**, **Brett & Darstellung**, **Bereiche & Leisten**, **Layout-Vorlagen**, **Arbeitsbereiche**, **Tastenkürzel…**).
- UX (Menü „Datenbank“ aufgeräumt): Kernaktionen (*Eigene Partien…*, *Datenbank durchsuchen…*, *Lokale Datenbibliothek…*) direkt oben, darunter vier logische Untermenüs (**Spieler & Vorbereitung**, **Verwaltung & Wartung**, **Datenbankdateien**, **Datenpakete & Schlüssel**) und die aktive Datenbank-Schnellauswahl.

## [3.2.8] – 2026-12-22

- Fix (Duale Anzeige – symmetrisches Layout): In der dualen Anzeige wird die Partie-Tableiste (`gameTabs`-TabBar + Rahmen) ausgeblendet und die 2. Ansicht (Schwarz) erhält spiegelsymmetrisch ebenfalls die beiden Leisten für geschlagene Figuren (`● Weiß` oben, `○ Schwarz` unten). Beide Schachbretter liegen dadurch auf exakt gleicher Höhe (Y-Ausrichtung ≤ 2 px) und haben dieselbe volle Größe – auch auf einem zweiten Monitor.

## [3.2.7] – 2026-12-22

- UX (Zugliste einstellbar): Reihenfolge (**Von oben nach unten `1 → N`** oder **Von unten nach oben `N → 1`**) sowie Stil (**Mit Figurensymbolen** oder **Klassische Zugliste**) direkt oben in der Zugliste, per Rechtsklick-Kontextmenü und unter **Ansicht → Zugliste-Darstellung** umschaltbar und persistent gespeichert.
- UX (Menü „Partie“ aufgeräumt): Das Menü **Partie** übersichtlich strukturiert – die wichtigsten Direktaktionen bleiben oben (*Neue Partie*, *Chess960*, *Tabs*, *Rückgängig/Wiederholen*), alle weiteren Punkte sind logisch in vier Untermenüs gruppiert (**Spielverlauf & Uhr**, **Stellung & Notizen**, **Exportieren & Teilen**, **Bretter & Hardware**).

## [3.2.6] – 2026-12-22

- UX (Schachuhr-Position): Schachuhren lassen sich jetzt wahlweise aus der Statusleiste entfernen und als zwei übersichtliche Uhr-Boxen direkt rund um das Hauptbrett platzieren – **Rechts neben dem Hauptbrett** (Weiß oben, Schwarz darunter), **Links neben dem Hauptbrett** (untereinander), **Über dem Hauptbrett** (nebeneinander) oder **Unter dem Hauptbrett** (nebeneinander) – oder wieder in der **Statusleiste (Standard)**.
- UX (Verschiebbar & Rechtsklick-Menü): Die Uhr-Boxen lassen sich direkt per Mausziehen (Drag-and-Drop über die 4 Brettkanten oder zurück auf die Statusleiste), per Rechtsklick-Kontextmenü sowie über **Ansicht → Schachuhr-Position** umsetzen und werden persistent gespeichert (`ui/clockPlacement_v1`).

## [3.2.5] – 2026-12-22

- UX (Duale Anzeige): Rechte Spalte (Zugliste & Engine-Analyse) bleibt in der dualen Anzeige standardmäßig eingeblendet und lässt sich jederzeit per Button **Rechte Spalte aus / ein** direkt im Dual-View-Kopf oder über **Ansicht → Rechte Spalte in dualer Anzeige** ein- und ausblenden (persistent gespeichert).
- Fix (Duale Anzeige): Beide Schachbretter (Ansicht Weiß & Ansicht Schwarz) werden per synchronisiertem 50/50-Splitter und einheitlicher Brettgröße (`Board::setMaxBoardSide`) immer exakt gleich groß dargestellt – sowohl mit eingeblendeter als auch mit ausgeblendeter rechter Spalte sowie nach jedem Fenster- oder Dock-Resize.

## [3.2.4] – 2026-12-22

- UX (Dunkles Design): Hohe Kontrastfarben für `+`/`-`/ausgeglichen-Werte in den MultiPV-Analyse-Linien (`#4ade80` / `#f87171` / `#cbd5e1` im dunklen Design, `#15803d` / `#b91c1c` / `#334155` im hellen Design) inkl. sofortiger Neuberechnung bei Theme-Wechsel.
- UX (Engine-Protokoll): Engine-Protokoll standardmäßig als eigener **`Log`**-Reiter in der rechten Spalte integriert (mit „Leeren“- und „Als Fenster abdocken“-Button; kein störendes Extra-Dock beim Start).

## [3.2.3] – 2026-12-22

- UX (Zugliste): Figurensymbole in `MoveFigurineDelegate` rechtsbündig senkrecht untereinander am rechten Rand jeder Zugspalte ausgerichtet (kein Zickzack-Versatz mehr bei unterschiedlich langen Zügen).

## [3.2.2] – 2026-12-22

- Fix: MultiPV-Auswahl im rechten Analyse-Bereich auf robuste `QComboBox` (`1 Linie` … `5 Linien`) umgestellt und automatische Neuberechnung beim Erhöhen der Linienzahl nach abgeschlossener Analyse ergänzt (End-to-End mit Stockfish `3 → 2 → 4` in `board_tests` verifiziert).

## [3.2.1] – 2026-12-22

- Übersetzung: Alle Strings in **Trainer-, Schul- & Vereinsmodus** (`AcademyDialog`), **Prüfungseditor & Prüfungsmodus** (`ExamStudioDialog`) sowie 67 zuvor falsch einsortierte `QObject`-Einträge vollständig im `QObject`-Kontext von `zelyrachess_de.ts` auf Deutsch vervollständigt (`0` fehlende Strings).
- UX (Engine-Optionen): Neuer professioneller Engine-Optionen-Dialog mit Engine-Kopfbox, Live-Suchfilter, 4 thematischen `QGroupBox`-Kategorien, verständlichen Erklärungen zu jedem UCI-Feld (inkl. Standardwert & Bereich) und Button „Standardwerte wiederherstellen“.
- UX (Rechte Seitenleiste): „Seitenleiste anpassen…“ als kompaktes Zahnrad-Symbol (`⚙`) mit Tooltip ganz rechts in die Registerzeile (`Qt::TopRightCorner`) verschoben für mehr vertikalen Platz.

## [3.2.0] – 2026-12-22

- Fix: SpinBox-Pfeil-nach-oben (`Linien: 1–5` u. a.) in `theme_controller.h` behoben (explizite nicht-überlappende `up-button`/`down-button`-Geometrie, per echtem Mausklick-Test auf `SC_SpinBoxUp`/`SC_SpinBoxDown` in `board_tests` verifiziert).
- 3.2: Prüfungseditor, gewichtete Fragepools & protokollierter Prüfungsmodus (`ExamEditorStore` & `ExamStudioDialog`, Schema `zelyra-exam-studio/v1`) mit kernvalidierten Regel-/Stellungs-/Zugfolgefragen, eingefrorenen SHA-256-Revisionen, deterministischer SplitMix64-Ziehung, manueller Nachbewertung mit Audit-Log, Fair-Play-Engine-Sperre, ehrlicher Offline-Grenzen-Kommunikation und druckbaren PDF-/HTML-Prüfungsbögen.

## [3.1.2] – 2026-12-22

- Design/Theme: Bewertungsbalken unter „Grundstellung“ (`AdvantageGaugeWidget`) und Eröffnungs-Badge passen sich jetzt dynamisch der aktiven Theme-Akzentfarbe an (im Standarddesign harmonisches Zelyra-Grün statt Blau).
- UX: `Linien: 1–5`-SpinBox verbreitert (`minWidth 118 px`, `minHeight 32 px`) für klare Lesbarkeit und Bedienung; `engineStatus` als schlanke Statuszeile ohne aufgeblasenen Balken; Schriftgröße der MultiPV-Analyse-Linien auf `10,5 pt` vergrößert.
- Layout: Neue Funktionen **Ansicht → Aktuelles Layout als Standard sichern / exportieren…** (`zelyra-layout/v1`) und **Layout-Vorlage importieren…**.

## [3.1.1] – 2026-12-22

- Fix: Sofortigen Analyseabbruch („Could not start analysis.“) nach Aktivierung der MultiPV-Auswahl im rechten Panel behoben (`applyRightPanelMultiPvToEngine()` belässt `UciProcess` in `State::Ready`; automatischer Start nach `readyok`). End-to-End-Regressionstest mit Stockfish (`MultiPV = 3`) in `board_tests` ergänzt.
- UX: Rechtes Analyse-Panel kompakt & aufgeräumt gestaltet (Status, Bewertung und `Linien:`-Auswahl in einer Kopfzeile; MultiPV-Linien als kompakte farbcodierte Tabelle mit max. 6 Halbzügen pro Zeile; Engine-Buttons in sauberem 2-Spalten-Raster ohne gequetschten Spalten-Stretch).

## [3.1.0] – 2026-12-22

- Rechtes Analyse-Panel: MultiPV-Auswahl (`Analyse-Linien (MultiPV): 1–5`, Standard 3) direkt im rechten Bereich, gleichzeitige mehrzeilige Anzeige aller Varianten (`#1`..`#N`) mit Bewertung & Tiefe, stabile Hauptbewertung ohne Flackern sowie bis zu 3 abgestufte Kandidatenzug-Pfeile auf dem Brett.
- 3.1: Lokaler Trainer-, Schul- & Vereinsmodus (`AcademyStore` & `AcademyDialog`, Schema `zelyra-academy/v1`) mit Rollen (Trainer/Schüler inkl. optionaler gesalzener SHA-256-PIN), Gruppen-/Schülerverwaltung, Hausaufgaben mit Fristen, individuellen Lernplänen, druckbaren PDF-/HTML-Arbeitsblättern mit Schachdiagrammen, SHA-256-geprüftem Voll-Backup/Restore und datenschutzkonformer Einzellöschung einzelner Schülerdaten.

## [3.0.0] – 2026-12-22

- 3.0.0: Reproduzierbare Referenzbenchmark-Suite (`benchmark_suite_v3` & `scripts/run-v3-benchmarks.sh`) mit 5+ Wiederholungen, Median/p95, Kalt-/Warm-Cache und kontinuierlichem RSS-Peak; reale 100.000-Partien-Messung (10-Halbzug-Korpus) in `PERFORMANCE.md` veröffentlicht.
- 3.0.1: Kontrollierter 15-Runden-A/B/C-Speicher- und Indexvergleich (SQLite Baseline vs. WAL/64M/mmap/`AS MATERIALIZED` — 2,53× schneller beim Paged-Join — vs. 2-Byte-Binär-Zugblock-Prototyp) sowie sichere Cache-Optimierung (`temp_store=MEMORY`, `cache_size=-32768`) in `Database::open()` / `openReadOnly()`.
- 3.0.2: Gemeinsames Audit-Fixture (`tests/fixtures/workflow_audit_fixture.pgn`), automatisierte 10-Punkte-Scid-Paritätsprüfung (`phase_3_0_tests`) und aktualisierte, ehrliche `COMPETITIVE_MATRIX.md` (Stand 22.12.2026) mit offen ausgewiesenen Lücken.
- 3.0.3: Automatisierte Schema-Upgrade-Tests ab Schema v1/v4/v7 → v8, Langzeit-Wartungs- und Schnittstellen-Stabilitätsplan (`docs/releases/LTS_AND_MAINTENANCE.md`), vollständig aktualisiertes DE/EN-Handbuch (`docs/user-guide/index.md`) und AppStream-Metadaten für `3.0.0`.

## [2.9.0] – 2026-12-22

- 2.9.0 & 2.9.1: Vollständiger Linux-Seriell-Transport (`DgtSerialBoardAdapter`, 9600 8N1 raw `termios` + `QSocketNotifier`), DGT-Uhr-Dekodierung (`DGT_MSG_BWTIME 0x8d`), modulare Protokoll-Parser für Millennium ChessLink, Certabo RFID und Chessnut sowie neuer Dialog „Partie → Elektronisches Schachbrett…“ inkl. Protokoll-Selbsttest (`hardwareVerified = false` transparent ausgewiesen — Community-Hardwaretest auf echtem Gerät willkommen).
- 2.9.2: Multi-Brett-Turnier-Broadcast (`MultiBoardBroadcastDialog` & `multi_board_broadcast.h`) für Multi-Partie-PGN-Dateien und PGN-Verzeichnisse mit Live-Bretter-Übersicht, Live-Tabelle, Vorschau-Brett, Hauptbrett-Übernahme und SQLite-Archivierung.
- 2.9.3: Rechtliche und technische Einzelbewertung proprietärer Altformate (`docs/formats/LEGACY_PROPRIETARY_FORMATS.md`) sowie sichere Header-Erkennung (`probeLegacyChessFormat`) für CBF, CBH/CBG/CBP, CTG und SI4/SI5 mit klarem Migrationshinweis im Hauptfenster.

## [2.8.0] – 2026-12-22

- 2.8.0: Automatisierter Datenbank-Reparatur- & Reindex-Workflow (`repairAndReindexDatabase`) mit zwingendem unverändertem Vorab-Backup, PGN-/Integritätsprüfung, `ply_count`-/`move_hash`-Reparatur und Neuaufbau des Stellungsindex direkt im Datenbankmanager.
- 2.8.1: Ähnlichkeitssuche (gewichtete 0–100-%-Heuristik mit erklärter Teilpunktzahl & deterministischem Ranking) sowie 6 taktische/strategische Motive (entgegengesetzte Rochade, IQP, Freibauer, Doppelschach, Gabel, Figurenopfer) in `PositionSearchDialog`.
- 2.8.2: Zentrale Berichts-Engine (`ReportEngine`, Schema `zelyra-report/v1`) für Datenbank- und lernbezogene Schwächen-Analyseberichte in HTML, JSON und RFC-4180-CSV inkl. Stichprobe, Unsicherheitshinweis und konkreter Empfehlungsbegründung.
- 2.8.3: Offene Austauschformate dokumentiert (`docs/formats/INTEROPERABILITY.md`) und über automatisierte Roundtrip-Suite (`phase_2_8_tests`) für Lichess-/Scid-/ChessBase-PGN, EPD und CSV verifiziert.

## [2.7.0] – 2026-12-22

- 1.6.0 & 1.6.1: Priorisierter lokaler Worker-Pool (`LocalWorkerPool`) mit CPU-/Speicherbudget, Telemetrie und JSON-Checkpoint-Wiederanlauf sowie erweiterte `AnalysisQueue` (v5) & `DatabaseBatchAnalyzer` mit Prioritäten, Ressourcenbudget und persistenter Auftragsprovenienz.
- 1.7.0 & 1.7.1: mTLS-Netzwerk-Worker (`NetworkWorkerTrustStore` mit SHA-256-Pinning, `MutualTlsWorkerServer`/`Client`, strikte `zelyra-worker/v1`-Allowlist) und `DistributedJobCoordinator` mit Leases, begrenzten Eingaben, Schachkern-PV-Validierung und Netzwerkausfall-Wiederherstellung.
- 1.8.0–1.8.2: Prozessisoliertes Pluginprotokoll (`zelyra-plugin/v1`, `IsolatedPluginHost` via `QProcess` ohne Shell, Capability-Grenzen, SPDX-Lizenzpflicht), Adapterverträge (`docs/plugins/ADAPTER_CONTRACTS.md`, ADR-0046) und Referenz-SDK-Adapter (`docs/plugins/examples/echo_epd_adapter.py`) inkl. Kompatibilitäts-/Crash-Tests.
- 1.9.0–1.9.3: DGT-Protokollbasis (`IElectronicBoardAdapter`, `DgtStreamParser`, reale Hardwareprüfung transparent offen), Datenbank- & Statistik-Arbeitsbereich (`actionWorkspaceDatabase`), `MoveSyncReconciler` für sicheren Zugabgleich/Reconnect sowie gehärteter FICS-Client inkl. Fair-Play-Engine-Sperre während laufender Onlinepartien.

## [2.6.1] – 2026-12-22

- Fix: Linke und rechte Seitenleiste werden nach Rückkehr aus Schachvarianten oder Xiangqi exakt wiederhergestellt und lassen sich wieder normal verschieben (`ActivePageStackedWidget` + Zustandswiederherstellung).
- Fix: Untermenü „Datenbank → Datenpakete & Schlüssel“ wird nach Aktions-Initialisierung korrekt gefüllt und ist sofort ab Start benutzbar.
- Spielstärke-Dialog überarbeitet: klarer Hinweis zur Engine-spezifischen Gültigkeit, Anzeige der unterstützten UCI-Optionen, 5 Profile mit konkreten Werten sowie eigene Ziel-Elo- und Skill-Level-Auswahl.
- Duplikaterkennung & Datenbereinigung grundlegend überarbeitet: Datenbank-Auswahl, Auto-Scan beim Öffnen, exakte Zug-Duplikate + wahrscheinliche Metadaten-Duplikate, Tausch von Behalten/Duplikat, Sammel-Zusammenführung exakter Duplikate und Papierkorb-Aktionen für alle Fehler-Reiter.

## [2.6.0] – 2026-12-22

- Obere und untere Leiste der geschlagenen Schachfiguren vergrößert (`44 px` Höhe, `32×32 px` SVG-Figuren, größere Schrift für Namen und Materialvorteil) sowie größere Figurensymbole (`32 px`) und höhere Zeilen (`44 px`) in der Zugliste.
- Endspieltyp-Suche (Roadmap 2.1.1) in der Stellungs- und Mustersuche ergänzt (10 exakt klassifizierte Endspieltypen inklusive gleich- und ungleichfarbiger Läufer).
- Strukturierte HTML- und JSON-Partieberichte (Roadmap 2.5.1) mit Provenienzdaten, optionaler Genauigkeitsauswertung, Zugnotizen und druckfreundlichem Layout ergänzt.
- Live-PGN-Dateiübertragung (Roadmap 2.9.2) zum schreibgeschützten, inkrementellen Mitverfolgen laufender lokaler PGN-Übertragungen ergänzt.

## Unveröffentlicht

- Beim Quellcode-Update erklärt der Build, wie sich das fehlende Qt-Multimedia-Entwicklungspaket installieren lässt. Der temporäre Git-Checkout und der Beginn des Build-Protokolls sind übersichtlicher.

## [1.3.6] – 2026-12-21

- Das Datenbankregister verdoppelt Breite und Höhe der Rollenauswahl. Gefilterte und ausgewählte Partien lassen sich als PGN exportieren. Der EPD-Export übernimmt ausgewählte Standardstellungen.
- Der PGN-Import liest legale Züge mit ausgeschriebenem Startfeld. Ein erneuter Import prüft alte Importstände einmal ab Dateianfang und speichert bereits vorhandene Partien ohne Duplikate.
- Der Online-Katalog lädt große Dateien in geprüften Bytebereichen und setzt unterbrochene Downloads beim erneuten Auswählen fort.
- Die Update-Vorschau enthält die Änderungen aller übersprungenen stabilen Releases. Der Abschlussdialog bietet direkt die Aktion zum Beenden.
- Einstellungen und Sprache stehen unter Datei. Die GUI-Pakete enthalten Spielsignale, und „Neue Partie“ startet im Vollbild.
- Das Offline-Training liefert 500 Lichess-Taktikstellungen mit. Die Engine-Verwaltung führt durch die Einrichtung von Lc0, Maia Chess, Berserk, PlentyChess und RubiChess.

## [1.3.5] – 2026-12-20

- Eigene Spielsignale für Zug, Schlagen, Schach und Matt. Neue Profile starten stumm. Die Einstellungen bieten Lautstärke und Hörproben.
- Der Syzygy-Installer lädt den geprüften Fünf-Figuren-Satz von zelyra.eu. Linux-Programmpakete stehen als DEB und AppImage bereit.
- PGN-Importe erhalten eine Vorschau, bytegenaue Fehler und eine wiederaufnehmbare Position im Zielbestand. Das Datenbankregister zeigt Quelle, Lizenzangaben und die Prüfsummen bekannter Importe.
- Die Stellungssuche findet genaue Stellungen, gleiches Material und zusammenhängende UCI-Zugfolgen. Sie kann Varianten einbeziehen und ausgewählte Stellungen als EPD exportieren. Die Partiensuche exportiert ausgewählte oder gefilterte Partien als PGN.
- Das Datenbankmenü unterstützt nachvollziehbare Wechsel des registrierten Dateipfads und eine schreibgeschützte Vergleichsvorschau für Duplikate und Konflikte.
- Die Engine-Verwaltung zeigt einen lokalen Katalog, prüft gespeicherte UCI-Profile mit einer legalen Antwort und bietet eine Vorschau für Änderungen über APT.

## [1.3.4] – 2026-12-20

- Aktive und inaktive Partie-Tabs lassen sich einzeln schließen. Wer die letzte Partie schließt, erhält ein frisches Brett. Ungespeicherte Änderungen erfordern eine Rückfrage. Beim Wiederherstellen mehrerer Tabs wird jede gesicherte Partie verarbeitet.
- Partien lassen sich datenbankübergreifend sortieren und seitenweise durchsuchen. Spalten sind einstellbar. Mehrere Treffer können gemeinsam in Partie-Tabs geöffnet werden.
- Benannte Abfragen, Suchverlauf und zusätzliche Filter mit UND, ODER und UND NICHT sind lokal verfügbar.

## [1.3.3] – 2026-12-20

- „Datenbank → Partien suchen …“ durchsucht eigene und importierte Partien in ausgewählten lokalen Datenbanken. Treffer zeigen die Quelle und können im Partieeditor geöffnet werden.
- Die Suche kombiniert Metadaten mit Filtern für Länge der Hauptvariante, Kommentare, Varianten und PGN-Tags. Sie läuft im Hintergrund und lässt sich abbrechen.
- Die GitHub-Updateprüfung und das Installationsskript akzeptieren stabile Versionen mit drei oder vier numerischen Bestandteilen. Im Flatpak verweist die Aktion „Nach Aktualisierungen suchen …“ auf die Flatpak-Quelle.

## [1.3.2.1] – 2026-12-20

- Übernimmt die auf `main` zusammengeführten Bibliotheks- und optionalen Syzygy-Paketänderungen; der Download bleibt ausdrücklich und hashgeprüft.
- Engine-Profile lösen ab zwei Teilnehmern automatisch eine Paarungsvorschau aus. Der Engine-Prozess startet weiterhin erst nach Startklick und Bestätigung.
- Setzreihenfolge kann über die Tabellenzeilen geändert werden. Das Protokoll-Auswahlfeld ist verbreitert; Dateiprüfung und Engine-Start zeigen getrennte Statusmeldungen.
- Die Wiedergabe gespeicherter PGN-Partien ist integriert. Auswahländerungen aktualisieren den Knopf zuverlässig; ausstehende oder zuglose Ergebnisse zeigen den Grund für die Deaktivierung.

## [1.3.2] – veröffentlicht

- Das Engine-Labor führt mit nummerierten Schritten durch Einrichtung, Vorschau, Start, Fortsetzen und Auswertung. Die Startbestätigung fasst Zeitmodus, Teilnehmer und Ressourcen zusammen.
- Größere Argument- und Protokollfelder erleichtern die Einrichtung. Gespeicherte Partien lassen sich aus der Turnierauswertung in einem neuen Partie-Tab nachspielen.
- Der Engine-Katalog ist mit Profilfeldern, Prüfkriterien und offenen Lizenz-/Quellenentscheidungen dokumentiert. Die Spezifikation liefert keine neuen Engines oder Netze aus.

## [1.3.1] – Release-Vorbereitung

- Der Erstanbieter-Katalog bietet ein signiertes CC0-Paket mit 1.000 Lichess-Partien. Abgebrochene Paketdownloads lassen sich fortsetzen. Gespeicherte Paketdateien können offline geprüft und installiert werden.
- Unter „Ansicht → Einstellungen…“ lassen sich Anwendungsthema, Figurensätze und Brettfarben konfigurieren. Hauptpartie, Doppelansicht, Trainingsstudio, Eröffnungsberater und Stellungseditor speichern eigene Profile.
- Spielsignale für Zug, Schach und Schachmatt lassen sich in den Einstellungen einschalten.
- Die Bibliothek lädt freie Datensätze von zelyra.eu, prüft die heruntergeladenen Dateien und übergibt sie an Partiedatenbank, Eröffnungsbuch, Endspielabfrage oder Trainingsstudio. Eigene PGNs und aktuelle Partien lassen sich lokal in „Eigene Partien“ ablegen.
- Das Datenbankregister zeigt mehrere lokale Sammlungen und speichert ihre Rollen, Schlagwörter und Favoriten. Die Dateiverwaltung erstellt und prüft neue Datenbanken, Kopien und Sicherungen.

- Die lokale Datenbibliothek aktiviert Polyglot-Bücher, Syzygy-Sätze und Partiedatenbanken über ein gemeinsames Fenster. PGN-Sammlungen können vollständig oder als Stichprobe im Hintergrund importiert werden.
- Der PGN-Import liest in Blöcken. Eine dauerhafte Warteschlange erfasst Partien, deren Stellungsindex fehlt oder nach einer Änderung neu aufgebaut werden muss.

## [1.2.0] - 2026-12-20

- Anwendungsdialoge bieten normale Fenstersteuerung zum Maximieren und Wiederherstellen. Strg+Umschalt+M schaltet die Ansicht auch per Tastatur um.
- Der Eröffnungsberater bietet ein eigenes Brett für Varianten, Buchgewichte und farbige Balken für Partiestatistiken. Das Lichess-Token lässt sich im Desktop-Schlüsselbund speichern und entfernen.

## [1.1.0] - 2026-12-20

- Arbeitsbereiche und benannte Sitzungsprofile ergänzen die Ansicht. Tastenkürzel lassen sich ändern, auf Konflikte prüfen und in Profilen speichern. Hauptfenster und Analyse-Dock können für getrennte Bildschirme angeordnet werden.
- Die Analyseleiste zeigt Eröffnung, Endspiel und Training in eigenen Registern.
- Im Dialog „Neue Partie“ lassen sich Materialvorgaben, eigene FEN-Startstellungen und legale Vorgabezüge kombinieren. Benannte Vorgaben werden lokal gespeichert.
- Stellungstest-Sätze lassen sich als EPD öffnen, prüfen und exportieren. Der CSV-Export enthält Positionen, erwartete und zu vermeidende Züge sowie Metadaten.
- Partien mit und ohne Uhr lassen sich unterbrechen und fortsetzen. Die Pause gilt pro Tab und verspätete Züge aus einer abgebrochenen Engine-Suche werden verworfen.
- Blitz-, Schnellschach- und Turniervorgaben sind im Partiedialog benannt. Eine neue Vorgabe wirkt erst ab der nächsten Partie. Rücknahme und Wiederholung verwenden den Uhrenstand des gewählten Zugs und Bronstein-Verzögerungen werden bei einer Pause anteilig erhalten.

## [0.9.8] - 2026-12-20

- Ein Polyglot-Standardbuch aus dem gepinnten CC0-Lichess-Eröffnungskatalog wird reproduzierbar gebaut und erstmals beim Öffnen der Buchverwaltung in den beschreibbaren Benutzerbereich kopiert. Bereits ausgewählte eigene Bücher bleiben erhalten.
- Die Standardinstallation enthält 35 Syzygy-WDL- und 35 DTZ-Dateien für Standardstellungen mit drei oder vier Figuren. Sie werden bei fehlender Nutzereinstellung automatisch als Tablebase-Pfad verwendet; eine bewusst leere Einstellung wird respektiert.
- Herkunft, Abrufdatum, Bytezahlen und SHA-256-Werte der Daten sind manifestiert und werden mit einem Integritätstest geprüft. Die Datenrechte bleiben von GPL-3.0-or-later getrennt.
- Größere optionale Buch- und Tablebase-Bestände erhalten einen getrennten Hosting- und GUI-Installationsweg in 0.9.9; der vorhandene `.zcp`-Installer bleibt auf PGN-Datenbanken beschränkt.

## [0.9.7] - 2026-12-21

- Rechte Analyseleiste in speicherbare Register für Stellung, Partie und Engines aufgeteilt; lange Engine-Metriken umbrechen ohne horizontales Scrollen.
- Engine-Menü in Spielen/Turniere, Analyse, Engine-Verwaltung und Eröffnung/Endspiel geordnet. Alle Aktionen haben eindeutige Tastenkürzel. „Ziehe jetzt“ fordert den aktuellen legalen Bestzug der Engine an und lässt sie bei ihren nächsten Zügen sofort antworten. Die Einstellung gilt für die Farbe der Engine in der laufenden Partie und lässt sich erneut ausschalten.
- UCI-Zeitkontrolle meldet die echten Restzeiten und Inkremente; Schwierigkeitsbegrenzungen verfälschen nicht länger die Engine-Uhr. Flagfall beendet die Partie oder lässt sie nach Wahl ohne Uhr weiterlaufen.
- Abgeschlossene Partien werden in „Eigene Partien“ gespeichert; geteilte PGNs können aus dem Dialog direkt als neue Partie geöffnet werden.
- Große Funktionsdialoge wie Trainingsstudio, Eröffnungsberater, Endspielberater und Engine-Labor lassen sich über die native Fensterschaltfläche maximieren und über den Größenänderungsgriff anpassen.

## [0.9.6] - 2026-12-20

- Polyglot-Buchverwaltung, lokaler Eröffnungsberater mit optionaler Lichess-Abfrage und erweiterte Syzygy-Fortsetzungen.
- Engine-Labor mit Turnierplanung, begrenzten parallelen UCI-/CECP-Partien, Autosave, Wiederaufnahme, Ergebnisstatistik und Export.
- Lokales Trainingsstudio mit legal geprüften Aufgaben, Wiederholungsplan, Fortschrittsprofil und enginegestützten Übungspartien.
- Die zugrunde liegenden Feature-Branches werden hier erstmals zusammengeführt; die Zwischenversionen 0.7.10–0.9.6 wurden nicht separat veröffentlicht.

## [0.7.9] - 2026-12-20

- Lokale Mensch-gegen-Mensch-Partien können in DualView auf zwei synchronisierten Brettern gespielt werden: Weiß zieht links, Schwarz rechts.
- Der Dialog „Neue Partie“ vereinheitlicht Feldmaße und Typografie über lokale, Engine- und Engine-Match-Modi. Deutsche Labels verwenden „Spieler Weiß“, „Spieler Schwarz“ und „Zeiteinstellung“.
- Partieprofil erhält eine verbundene Bewertungskurve mit Zugmarken, Positionsanzeige und symmetrischer +5/−5-Skala.

## [0.7.8] - 2026-12-19

- Behebt falsche Qt-Übersetzungskontexte für „Partie → Geteilte Partien …“ und das Fenster geteilter Partien. Menü, Dialogtitel, Tabellenköpfe und Aktionen erscheinen in Deutsch; der GUI-Test prüft die tatsächliche Menübeschriftung.
- Erhöht das Zeitlimit der GUI-Integrationstests für CI-Läufe mit Sanitizern.
## [0.7.7] - 2026-12-19

- Engine-Partien unterstützen sichere Premove-Züge: Eingaben können während der Engine-Suche vorgemerkt und abgebrochen werden; nach der Engineantwort wird ausschließlich ein auf der neuen Stellung legaler Zug ausgeführt. Ungültige Vormerkungen werden verworfen.
- Geteilte Partien werden nach erfolgreichem Upload samt PGN, öffentlichem Viewer-Link und Zeitstempel in einer privaten lokalen SQLite-Bibliothek abgelegt. Einträge lassen sich ansehen, kopieren, öffnen, exportieren und löschen.
- PGN-Ausgabe ergänzt erkannte ECO-, Eröffnungs- und Varianten-Tags; Chess960-Stellungen verwenden X-FEN-kompatible Rochaderechte. Spielernamen werden in PGN und Sitzungswiederherstellung gespeichert.
- Neue-Partie-Dialog zeigt Spielernamen, kompaktere Auswahlfelder, Zeitkontrolle und sichtbare Schachuhren. FEN-Einfügen akzeptiert zusätzlich `FEN:` und PGN-FEN-Tag-Präfixe.
- Bewertungsgraph erhält klare Markierungen je vollem Zug; Fensterleisten bleiben nach Minimieren und Wiederherstellen synchron.
- Behebt einen Release-Updatefehler: CMake las die App-Version fest aus einem veralteten Literal statt aus `VERSION`. Installierte Updates konnten deshalb intern weiterhin 0.7.5 melden. Build und Updateinstallation prüfen jetzt die erwartete Versionsnummer.
- `--version` wird als CTest-Releaseprüfung gegen `VERSION` ausgeführt.

## [0.7.6] - 2026-12-19

- Optionale PayPal.Me-Unterstützung mit frei wählbarem Betrag und Währung; nur nach ausdrücklicher Nutzeraktion, keine Zahlungs-API, SDK oder Speicherung von Zahlungsdaten. Build-Link für Distributionen und Forks konfigurierbar oder deaktivierbar.
- Das Updatefenster zeigt lange Release-Notizen scrollbar an und hält „Build and install“ sichtbar.
- Die Engine-Analyse kommt ohne horizontales Scrollen aus: Aktionsknöpfe stapeln sich schmal, die Bewertung steht getrennt von den Suchdaten, lange Bewertungen umbrechen und Multi-Engine-Varianten werden in die verfügbare Breite eingepasst; vollständige Varianten bleiben per Tooltip lesbar. „Depth“ wird auf Deutsch als „Tiefe“ angezeigt. Notationsglyphen übermalen den Zugtext nicht.

## [0.7.5] - 2026-12-19

- Engine-gegen-Engine: einstellbare Pause zwischen Zügen von 0 bis 5 Sekunden, bereits beim Spielstart auswählbar und während der Partie änderbar. Anzeigezeit wird nicht von der Schachuhr abgezogen.
- Zugliste: die Hauptvariante läuft neueste Züge oben und ältere darunter; Weiß und Schwarz bleiben nebeneinander, aktive Halbzüge sind einzeln markiert und Links/Rechts navigiert zurück/vor. Kleine SVG-Figuren zeigen nach der Notation, welche Figur gezogen wurde, falls die Spaltenbreite ausreicht.
- Schachbrett: zentrierte, quadratische Darstellung skaliert auf die verfügbare Fläche und kann bei schmaleren Docks weiter verkleinert werden.
- Menü „Ansicht“: alle Docks, die Partie-Werkzeugleiste und die Statusleiste sind ein-/ausblendbar; der Menüstatus folgt den Dock-Sichtbarkeitsschaltern.
- Die Zugliste kann über den Dock-Schließknopf verborgen und über „Ansicht“ wieder eingeblendet werden. „Hilfe → ZelyraChess im Internet“ öffnet den offiziellen Online-Bereich; die Bezeichnung passt sich der Anwendungssprache an.
- Beendete Engine-Partien starten die angehaltene Schachuhr nicht erneut. Beim PGN-Teilen wird ein Zeitüberschreitungs-Ergebnis nur für denselben Hauptvarianten-Endknoten ausgegeben; ein Remis durch fehlendes Mattmaterial bleibt ein Remis.
- Nach Ende der Engine-Partie kann der Match-Modus verlassen werden, um Tabs und Partiehistorie wieder zu verwenden.
- Fällt eine Engine während der Zugpause einer Engine-Partie aus, wird die Partie lokal fortgesetzt und die Uhr wieder aufgenommen.
- Engine-Seitenleiste: klare Text-/Pfeilüberschriften klappen Analysegruppen ein und merken den Zustand; Stellungsanalyse bleibt im frischen Profil sichtbar. Beschriftete Hauptaktionen bleiben erhalten.
- **Partie teilen:** bewusster Upload im Partiemenü mit deutlicher Öffentlichkeitseinwilligung; aktueller Partiebaum wird durch den vorhandenen PGN-Serializer exportiert und asynchron als einziges JSON-Feld `pgn` gesendet. Anfrage auf 32 KiB begrenzt; 422, 429, Netzwerkfehler und ungültige Antworten werden unterschieden. Sichere Viewer-Links lassen sich kopieren oder öffnen. Der aktuelle Game-Core speichert noch keine Kommentare oder bearbeitbaren Metadaten-Tags; diese Grenze ist dokumentiert.

## [0.7.4] - 2026-12-19

- Lokale Syzygy-Tablebases über Fathom (MIT, auf Upstream-Commit gepinnt); WDL/DTZ bleiben getrennt von Engine-Centipawns.
- Engine-Seitenleiste zeigt asynchron das Ergebnis für die aktuelle Stellung, DTZ, legal geprüften besten Zug und die verfügbare Figurenanzahl.
- Mehrere lokale Tablebase-Verzeichnisse lassen sich einrichten; automatische Downloads sind nicht enthalten.
- KQvK-Referenzdaten, Herkunft, Prüfsummen, 50-/75-Züge-Kontext und Chess960-Grenze sind dokumentiert und getestet.

## [0.7.3] - 2026-12-19

- Engine-Aktionen im rechten Dock behalten klare Textbeschriftungen und ordnen sich abhängig von der verfügbaren Breite in einer oder zwei Spalten an. Helle und dunkle Themes stimmen Gruppen, Primäraktionen, Fokus, Hover und deaktivierte Zustände aufeinander ab.
- Deutsche Bezeichnungen für „Neuer Partie-Tab“, „Stellung bearbeiten…“ und „Gegner vorbereiten…“ verwenden den passenden Übersetzungskontext. Der Partie-/Stellungseditor ist deutsch und englisch beschriftet.
- „Stellung bearbeiten…“ öffnet einen grafischen Editor mit dem ZelyraChess-SVG-Figurensatz. Figuren lassen sich platzieren und entfernen; Zugrecht, Rochaderechte, en-passant-Feld, Halbzugzähler und Zugnummer sind einstellbar. Die FEN-Vorschau wird validiert und nur nach Bestätigung übernommen.
- GUI-Regressionen prüfen Figurenplatzierung, Ablehnung unvollständiger Stellungen, responsive Engine-Aktionen, deutsche Menütexte und Screenshots.
- Bild-, Foto- und Kameraerkennung sind nicht enthalten; diese bleiben ein Forschungsziel nach 3.0.

## [0.7.2] - 2026-12-19

- **Zugliste:** Weiß und Schwarz werden pro Zugnummer in einer gemeinsamen Zeile gezeigt; bei deutscher Spracheinstellung verwendet die sichtbare SAN-Notation K, D, T, L und S, auch für Umwandlungen.
- **Engine-Seitenleiste:** Aktionen sind kompakte, klar beschriftete Schaltflächen mit lokalisierten Texten und zugänglichen Namen. Die Steuerelemente bleiben in einem schmalen Dock sichtbar.
- **GitHub-README:** echte Screenshots des hellen und dunklen Anwendungsfensters sowie ein reproduzierbarer Capture-Test ergänzt.
- **Gegnervorbereitung und Repertoirekern:** lokale PGN-Repertoires erfassen Haupt- und Nebenvarianten pro vollständiger Stellung; eine Datenbankanalyse streamt gegnerbezogene Partien asynchron und gruppiert ungedeckte Antworten mit Ergebniszahlen. Anzeige weist Stichprobengrößen aus und gibt keine Enginebewertung vor.
- **Dialog „Neue Partie“:** alle Auswahlfelder wurden auf einheitliche 48-px-Mindesthöhe und 13-pt-Schrift gesetzt. Scrollbarer responsiver Bereich verhindert abgeschnittene Einstellungen; Theme-Regeln respektieren nun die Feldhöhe.
- Roadmap-Audit: abgeschlossene Punkte 0.1.0–0.6.5 als verifiziert markiert; nicht umgesetzte Erweiterungen in zukünftige Releases verschoben. Veraltete GitHub-Issues #1, #2, #5 und #8 geschlossen; der verbleibende Datenpaket-Umfang ist als ZC-DATA-CATALOG / Issue #16 für Release 0.7.10 offen.

## [0.7.1] - 2026-12-19

- **Polyglot-Eröffnungsbücher:** Qt-freier ZelyraChess-Opening-Kern liest/schreibt Standard-Polyglot-Dateien, prüft Layout/Sortierung/Größenlimit und gibt nur legale Buchzüge aus. Hashing und Zugcodierung bestehen offizielle Polyglot-Referenzvektoren; Chess960 wird klar zurückgewiesen.
- **Eröffnungsbaum und Ergebnisse:** positionsbasierte Baumaggregation zählt PGN-Hauptlinien aus Sicht der jeweils ziehenden Seite; unbekannte Resultate bleiben zählbar, fließen aber nicht in die Prozentwertung ein. Umsetzung und Grenzen stehen in ADR 0038 und `docs/opening/POLYGLOT.md`.
- **Neue Partie:** Auswahlfelder für Variante, Bedenkzeit, Engine, Farbe und beide Engines sind jetzt mindestens 52 px hoch und nutzen 14-pt-Schrift. Die aufgeklappten Listen übernehmen die größere Schrift. Der GUI-Regressionstest prüft beide Spielmodi.
- **Roadmap:** Die vom Projektverantwortlichen festgelegten Mindest- und erweiterten Funktionswünsche sind bis Version 3.0 nach Entwicklungsphasen geordnet. Lizenz- und Machbarkeitsfragen für proprietäre Formate, Hardware, Online-Dienste und optionale KI sind ausdrücklich ausgewiesen; geplante Ziele werden nicht als implementierte Funktionen dargestellt.

## [0.7.0] - 2026-12-19

- **Dialog „Neue Partie“:** Auswahlfelder für Engine, Farbe, Variante, Bedenkzeit und beide Engines sind jetzt mindestens 44 logische Pixel hoch und nutzen gut lesbare 12-pt-Schrift. Ein GUI-Regressionstest prüft die Felder sowohl für „Gegen Engine spielen“ als auch „Engine gegen Engine“.
- **Engine-Bewertungsdiagramm:** ±5-Bauern-Skala mit abgestuften Achsenmarken, farblich getrennten Vorteilszonen, deutlicher Nulllinie und hervorgehobenen Analysepunkten. Weiß-/Schwarz-Beschriftung wird übersetzt; Klickauswahl und nicht analysierte Zuglücken bleiben erhalten.
- **Zugliste:** ruhigere, höhere Zeilen mit alternierenden Flächen, klarer Hervorhebung der gewählten Stellung und kursiv markierten Nebenvarianten. Hauptlinie bleibt bündig; die Zugbaum-Navigation und Drag-and-drop-Umsortierung bleiben erhalten.
- **Fensteranordnung:** die lokal verwendete Dockanordnung ist als Standard-Fallback eingebettet. Gespeicherte persönliche Fensterlayouts bleiben vorrangig.
- **Hilfe → Nach Aktualisierungen suchen:** prüft stabile Releases von `github.com/sf1976/ZelyraChess` und lädt den exakt geprüften Tag direkt von diesem Repository. Nach ausdrücklicher Bestätigung wird der Quellcode lokal gebaut und unter `~/.local` mit Dateisicherungen und Rollback installiert. Der Download-/Build-/Installpfad bestand einen echten Lauf für `v0.6.5` in einem temporären Präfix; ein Update einer bestehenden Installation und Rollback sind noch nicht Ende-zu-Ende geprüft. Fehlende Buildwerkzeuge oder Qt-Entwicklungsabhängigkeiten werden ausgewiesen, nicht automatisch systemweit installiert.
- **Opening Core:** Lichess ECO-Eröffnungsnamen und Referenzlinien werden als geprüfte CC0-1.0-Daten aus einem gepinnten Upstream-Commit eingebettet. Der Qt-unabhängige Katalog klassifiziert standardisierte Schachstellungen einschließlich Transpositionen. PGN-Import kann fehlende oder ungültige ECO-Angaben ergänzen und bewahrt gültige explizite ECO-Tags.
- Opening-Datenregister, SHA-256-Manifest, Original-CC0-Lizenztext sowie Integritäts- und Klassifikationsprüfungen ergänzt.

## Historische Implementierungsnotizen vor 0.7.0

- 0.6.5-Grundlage: signierte Datenpaket-Manifeste, lokaler Ed25519-Vertrauensabgleich, maschinenlesbares Quellen-/Datenlizenzregister, lesende `.zcp`-ZIP-Prüfung, abbrechbare hashverifizierte Extraktion und PGN-Import in eine isolierte SQLite-Staging-Datenbank. Das Paket wird dabei erneut verifiziert; ungültige Partien, abweichende signierte Spielzahlen, Abbruch und nicht unterstützte Pakettypen entfernen das Staging.
- `zelyrachess_package_install` und `zelyrachess_package_store` sind getrennte Backends ohne Qt-Widgets-Abhängigkeit. Versionen werden nebeneinander abgelegt; Registry-Schreibvorgänge sind atomar, Updates aktivieren die neue Version erst nach erfolgreichem Commit, Aktivieren prüft SQLite-Integrität und Entfernen unterstützt Registry-Rollback bei Commitfehlern. Die GUI führt Installationen in einem Worker aus. Lokale Vorversionen lassen sich wieder aktivieren; bestätigte inaktive Versionen lassen sich entfernen.
- Paketstore-Recovery ergänzt: unter Store-Lock werden vor Registry-Commit verschobene aktive Versionen aus vollständigen Trash-Backups wiederhergestellt. Bestätigter Trash, verwaistes Staging und vollständige unregistrierte Promotions werden nach 24 Stunden entfernt; bei beschädigter Registry bleibt der Dateibestand unangetastet. Ausführung erfolgt beim Store-Listing oder Installieren, nicht beim App-Start.
- Der Ed25519-Vertrauensspeicher verlangt einen unabhängig abgeglichenen SHA-256-Fingerprint, speichert nur rohe öffentliche Schlüssel, begrenzt Einträge, schützt parallele Änderungen mit `QLockFile` und schreibt atomar mit Eigentümer-Lese-/Schreibrechten. Im Datei-Menü lassen sich separate `.zkey`-JSON-Dateien mit Fingerprintbestätigung vertrauen und widerrufen.
- **Paketkatalog und Download in der GUI:** Datei → Datenpaketkatalog durchsuchen lädt nach Nutzeraktion ein begrenztes HTTPS-Katalogformat, zeigt Anbieter/Lizenz/Partien/Downloadgröße und erlaubt Abbruch. Der atomare Download prüft Dateigröße und SHA-256, danach wird derselbe offline verfügbare Signatur-/Quellenlizenz-/PGN-Pfad wie bei lokalem Import verwendet. Katalogmetadaten begründen kein Vertrauen.
- **Lokale Paketversionen:** installierte Versionen können gelistet, nach SQLite-Integritätsprüfung aktiviert und nach Bestätigung entfernt werden. Aktive und ausgewählte Datenbanken werden geschützt.
- **Offline-Paketinstallation in der GUI:** Datei → Datenpaket installieren prüft `.zcp`-Signatur, Quelle/Lizenz und Inhalte, importiert asynchron in den lokalen Paketstore, zeigt einen abbrechbaren Fortschrittsdialog und fügt die aktive Datenbank anschließend der Datenbankauswahl hinzu. Die geprüfte Quellenliste wird als Anwendungsressource eingebunden. Der optionale Katalogbrowser und HTTPS-Download wurden ergänzt; die Adresse wird vom Nutzer eingegeben, und kein Server wird automatisch kontaktiert.
- Paketstore-Zieltests (`package_manifest_tests`, `pgn_import_tests`, `database_tests`, `board_tests`, `install_smoke`) bestanden in Debug und Release jeweils **5/5**. Nach Integration des Datei-Menüs wurden Anwendung und GUI-Tests erneut in Debug und Release gebaut; `board_tests`, `package_manifest_tests` und `install_smoke` bestanden jeweils **3/3**. `lrelease` erzeugt **454 vollständige Übersetzungen**. Vollständige Projektsuiten bestanden: Debug **32/32**, Release **33/33**. GUI-ASan/UBSan (Paketmanifest, Katalog, Download und Board) **4/4**; X11 **64/0/2 Skips** und Weston-Wayland **63/0/3 Skips**. GitHub Remote-CI für den aktuellen Arbeitsstand ist noch offen.
- Unveröffentlichte UI-Überarbeitung: konsistente helle/dunkle Oberflächenfarben, überarbeitete Menütypografie und -abstände, kontrastreichere deaktivierte Menüeinträge, abgestimmte Panels und ein gerahmtes Schachbrett mit klarerer Feldpalette.
- Menüleiste neu geordnet: **Datei** ganz links mit Neue Partie und Beenden; danach Partie, Ansicht, Engine, Datenbank und Hilfe. Datenbank steht unmittelbar vor Hilfe. Deutsche und englische Menüreihenfolge und Beschriftung sind GUI-getestet.
- Neuer Partie-Assistent mit lokaler Partie, Mensch gegen Engine und Engine gegen Engine; wählbare Farbe, Standardschach/Chess960, Chess960-Startnummer, Bedenkzeit und fünf Spielstärkestufen. Optionen der Engine werden dynamisch erkannt; andernfalls begrenzen Such-Tiefe und Zeitbudget die Stärke. Einstellungen werden für die nächste Partie gespeichert.
- Engine-Verwaltung zeigt automatisch erkannte und gespeicherte UCI-Engines, erlaubt lokale Profile und bietet auf Debian/Ubuntu eine optionale Fairy-Stockfish-Installation über PolicyKit. Fairy-Stockfish 11.1-1 wurde lokal installiert; es wird nicht mit ZelyraChess gebündelt. Die Engine-Auswahl unterstützt Engine-gegen-Engine-Spiele.
- GUI-Regressionen ergänzt: Partie-Assistent startet eine Partie mit gewählter Engine, Farbe, niedriger Stärke und Fischer-Bedenkzeit; Uhrwahl ohne persistente QSettings bleibt erhalten; Engine-gegen-Engine startet zwei ausgewählte Prozesse. `board_tests` und das Anwendungsziel bestehen gezielt in Debug und Release. Vollständige Projektsuiten, Wayland und Remote-CI für diesen Zwischenstand stehen noch aus.

## [0.6.4] – 2026-12-17

- Lizenzangabe für selbst entwickelte ZelyraChess-Bestandteile auf GPL-3.0-or-later geändert; Komponenten und Inhalte Dritter behalten ihre jeweiligen Lizenzen.
- UI-Korrektur: Themewechsel aktualisiert auch bereits geöffnete Widgets. Das helle Theme verwendet jetzt dunklere, besser lesbare Disabled-Texte.
- UI-Korrektur: „Copy FEN“/„Paste FEN“ verwenden den passenden QWidget-Übersetzungskontext und erscheinen auf Deutsch als „FEN kopieren“/„FEN einfügen“.
- Standardarbeitsbereich: Brett und Informationsspalte teilen die Breite ungefähr hälftig; Engine-Informationen und Zugliste stehen rechts übereinander, das Engine-Protokoll in einem unteren zentralen Dock. Das Layout wird unter `docks_v2` gespeichert; frühere benutzerdefinierte `docks_v1`-Anordnungen werden einmalig durch die neue Vorgabe ersetzt.
- SQLite-Schema v4 speichert benannte Partiefilter je Datenbank; Filter können validiert gespeichert, aktualisiert, abgerufen und entfernt werden.
- `DatabaseCollection` hält mehrere Datenbankverbindungen parallel offen und erlaubt deren Auswahl und Schließen. Ein Datenbankmenü speichert zusätzlich einen lokalen Katalog mit Hinzufügen, Auswählen und Entfernen von Datenbanken.
- Gefilterter PGN-Export streamt in eine private temporäre Datei, unterstützt Abbruch und Größenlimits und installiert die Zieldatei atomar.
- Ein begrenzender PGN-Visitor streamt alle Partien eines Filters ohne Pagination in einen Callback und unterstützt sauberen Abbruch sowie Fehlerbehandlung.
- Temporäre Exportdateien werden auch bei geworfenen Callback-Exceptions per RAII entfernt; Exceptions werden als Fehler gemeldet und ersetzen die Zieldatei nicht.
- Batch-Analyse plant gefilterte Partien begrenzt und ohne UI-Pagination; Warteschlangenformat v3 speichert Quellpartie-IDs und bindet Datenbankaufträge an ihren Quelldateipfad. Ältere Warteschlangenformate v1 und v2 bleiben lesbar.
- Der UCI-Batchdienst schreibt Bewertungen, Varianten, normalisierte Weiß-Perspektive und Engine-Provenienz atomar in SQLite; Queue- und Analysearbeit laufen außerhalb des GUI-Threads.
- Im Engine-Menü sind Datenbankanalyse, Filter nach Spieler, Suchtiefe, MultiPV, Pause, Abbruch und Wiederaufnahme verfügbar.
- Die Datenbankanalyse verwendet die ausgewählte Datei aus dem dauerhaft gespeicherten Datenbankkatalog.
- Verifiziert lokal: Debug CTest 29/29; Release CTest 30/30 inklusive tiefem Perft; Core ASan/UBSan 19/19; GUI ASan/UBSan 4/4 für AnalysisManager, Planer, Batchdienst und Boardtests; Wayland GUI 61 bestanden, 0 Fehler, 3 erwartete Skips.
- Mit echtem Stockfish zusätzlich verifiziert: selektierte DB analysiert Startstellung und beide Halbzüge; drei SQLite-Ergebnisse mit einem Engine-Fingerprint gespeichert. Fake-Engine-Tests decken Pause in aktiver Suche und Wiederaufnahme aus gespeicherter Queue ab.
- Frühere Einzelmessungen des synthetischen Release-Benchmarks: 100.000 Partien in 23,2656 s und 1.000.000 in 309,921 s; durch die aktualisierte Wiederholungsserie überholt.
- Ergänzte Benchmarkserie: 100k und 1M synthetische PGNs je fünfmal; Mediane 34,763 s (2.876,67 Partien/s) und 335,606 s (2.979,68 Partien/s). Ein 10M-Lauf: 4.385,14 s (2.280,43 Partien/s). Messbedingungen und Speichergrenzen stehen in `PERFORMANCE.md`.
- Neuer Release-Suchbenchmark mit 30 Wiederholungen pro Abfrage auf 100k und 1M Partien; breite Spielersuche, ECO-Suche und Stellungssuche verfehlen bei 1M das vorläufige p95-Ziel von 500 ms. Details und Einschränkungen stehen in `PERFORMANCE.md`.
- Exakte Positionssuche nutzt die Eindeutigkeit des Positionsindex pro Partie und vermeidet redundantes `DISTINCT`/`GROUP BY`; Ergebnisreihenfolge und Trefferprüfung bleiben erhalten.
- Metadaten- und Positionssuche paginieren Ergebnis-IDs jetzt vor den Detail-Joins über eine materialisierte SQLite-CTE. SQLite 3.35+ wird beim Build verlangt; der Leistungseffekt bleibt bis zu kontrollierten 1M-Vergleichsläufen offen.
- Verifiziert: Release-Datenbanktests 7/7; Suchtests jeweils 2/2 in Debug, Release und ASan/UBSan bestanden. Der vollständige Release-Build war erfolgreich.
- GitHub Actions Run [50162384901](https://github.com/sf1976/ZelyraChess/actions/runs/50162384901) bestand Debug, Release, Core- und GUI-Sanitizer, Fuzzing und Wayland; der Publish-Schritt war für den Arbeitsbranch übersprungen.
- Neuer optionaler Stockfish-Integrationstest prüft Pause, Neustart des Engine-Prozesses und Wiederaufnahme einer gespeicherten Datenbankwarteschlange; gezielter Debug-Lauf mit Stockfish bestanden.
- GitHub Actions Run [50128138322](https://github.com/sf1976/ZelyraChess/actions/runs/50128138322) bestand Fuzzing, Debug, Release/Perft, Core- und GUI-Sanitizer sowie Wayland; Publish wurde für den Arbeitsbranch übersprungen.
- Nach der GPL-3.0-or-later-Umstellung bestand GitHub Actions Run [50132445309](https://github.com/sf1976/ZelyraChess/actions/runs/50132445309) erneut alle Build-, Test-, Sanitizer-, Fuzzing- und Wayland-Jobs.
- GitHub Actions Run [50143485751](https://github.com/sf1976/ZelyraChess/actions/runs/50143485751) bestand nach dem Stockfish-Neustarttest Debug/Release, Core- und GUI-Sanitizer, Fuzzing sowie Wayland; optionale Stockfish-Tests waren in der GUI-Teststufe aktiviert.
- Die Such- und Importmessungen in `PERFORMANCE.md` sind explorativ und nicht auf schnellerer Referenzhardware validiert. Umfassende Hardware-, Skalierungs- und Wettbewerbsbenchmarks werden am Ende der Roadmap als eigener Kontroll- und Verbesserungsabschnitt durchgeführt; dies ist keine Behauptung, dass Leistungsziele bereits erreicht sind.
- GitHub Actions Run [50162384901](https://github.com/sf1976/ZelyraChess/actions/runs/50162384901) bestand Debug, Release, Core- und GUI-Sanitizer, Fuzzing und Wayland. [v0.6.4 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.4); Quellcodearchive, kein vorgebautes Binärpaket.

## [0.6.3] – 2026-12-17

- Schema v3 ergänzt einen transaktional migrierten Index für kanonische Schachstellungen und Materialsignaturen; bestehende Partiedaten bleiben erhalten.
- Import indexiert Startstellungen, Hauptvarianten und verschachtelte PGN-Varianten im selben Batch wie die Partie. Ein begrenzter, abbrechbarer Rebuild indiziert ältere Datenbanken nach.
- Stellungssuche verwendet einen deterministischen Zobrist-Kandidatenindex und vergleicht danach den vollständigen kanonischen Stellungsschlüssel, sodass Hash-Kollisionen keine falschen Treffer liefern.
- Materialsuche unterstützt exakte Signaturen und begrenzte Figurenanzahlen; SQL-Werte werden gebunden, Pagination ist begrenzt und stabil.
- Verifiziert: lokal Debug 26/26, Release 27/27 inklusive `perft_deep`, Core-ASan/UBSan 18/18 und Weston-Wayland 59/0/3 erwartete Skips; GitHub Actions Run [50020134116](https://github.com/sf1976/ZelyraChess/actions/runs/50020134116) bestand Debug, Release/Perft, Core-Sanitizer, GUI-Sanitizer, Wayland und Fuzzing. [v0.6.3 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.3).

## [0.6.2] – 2026-12-17

- SQLite-Metadatenfilter nach Spielern, Elo, ECO, Datum, Ergebnis und Turnier mit stabiler Pagination.
- Release-Suiten prüfen zusätzlich die bündige Zugliste, deutsche/englische Beschriftungen sowie „Hilfe → Über“ mit Versionsnummer.
- Debug 24/24, Release 25/25, Core-ASan/UBSan 16/16, Weston-Wayland 59/0/3 erwartete Skips und GitHub Actions Run [50013675536](https://github.com/sf1976/ZelyraChess/actions/runs/50013675536) bestanden; [v0.6.2 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.2).

## [0.6.1] – 2026-12-17

- Speicherschonender Mehrpartien-PGN-Import mit begrenztem Partie-Puffer, legaler Wiederverwendung des bestehenden PGN-Parsers und zeilenweisen Partietrennern.
- Batch-Transaktionen, Abbruch mit Rollback des aktiven Batches, Fehlerberichte mit Partie-/Byteposition und fortgesetzter Import nach ungültigen Partien.
- Kanonische PGN-SHA-256-Fingerprints, exakter Inhaltsvergleich vor dem Verwerfen und Behandlung erkannter Hash-Kollisionen.
- Transaktionale Schema-Migration v1→v2 mit indizierten Spieler-/Ereignisabfragen; OpenSSL 3 für SHA-256 ergänzt.
- Debug 23/23, Release 24/24, Core-ASan/UBSan 15/15, Weston-Wayland 59/0/3 erwartete Skips und GitHub Actions Run [50009223789](https://github.com/sf1976/ZelyraChess/actions/runs/50009223789) bestanden; [v0.6.1 veröffentlicht](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.1).

## [0.6.0] – 2026-12-17

- Qt-freier SQLite-Datenbankkern mit versioniertem Schema v1 und transaktionaler Initialmigration.
- Atomare SQLite-Online-Backups und geprüfte Restore-Stagingdateien mit Ersetzung erst nach erfolgreicher Integritätsprüfung.
- Tests für Transaktionsrollback, Fremd-/beschädigte/neuere Datenbanken, Backup-/Restore-Roundtrip und Erhalt des Ziels bei Fehlern.
- Tests für Schema, Fremd-/Neu-Datenbanken, Migrationsrollback, Integritätsprüfung, Backup/Restore und beschädigte Sicherungen.
- GitHub Actions Run [50002748371](https://github.com/sf1976/ZelyraChess/actions/runs/50002748371) bestand Debug/Wayland, Release/Perft, Core- und GUI-Engine-Manager-ASan/UBSan, Fuzzing und Publish; [v0.6.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.0) veröffentlicht.

## [0.5.4] – 2026-12-17

- Persistenter Analyse-Cache mit SHA-256-Fingerabdruck von Engine-Binärdatei, UCI-Optionsschema, Startargumenten und erkannten externen Netzdateien.
- Cache-Schlüssel binden Stellungs-FEN, vollständigen UCI-Pfad, Variante, effektive Analyseoptionen, MultiPV und endliche Suchtiefe ein.
- Treffer liefern dieselben UCI-Infozeilen zurück und laufen durch vorhandene Parser und Score-Anzeige; unendliche und vorzeitig beendete Suchen werden nicht gespeichert.
- Cache-Provenienz wird mit der Analyse gespeichert und bei Treffern in der Engine-Ausgabe ausgewiesen.
- Cache-Einträge sind versioniert, an SHA-256-Provenienz und Inhaltsdigest gebunden, atomar und mengenmäßig begrenzt; beschädigte oder unvollständige Einträge werden als Miss behandelt.
- Nur vollständige endliche Tiefensuchen mit exaktem Score je erwartetem MultiPV-Rang werden gespeichert. Abbruch, Endlossuche, gebundene Scores und unvollständige Varianten werden ausgeschlossen.
- Lokal verifiziert auf Linux Mint 22.3: Debug 21/21, Release 22/22 inklusive `perft_deep`, Core-ASan/UBSan 13/13, Engine-Manager-ASan/UBSan 1/1; X11 60/0/2 Skips, headless Weston-Wayland 59/0/3 Skips. GitHub-Actions-Gate läuft mit dem Release-Branch.
- GitHub Actions Run [49997438937](https://github.com/sf1976/ZelyraChess/actions/runs/49997438937) bestand Debug/Wayland, Release/Perft, Core- und Engine-Manager-Sanitizer, Fuzzing und Publish; [v0.5.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.4) veröffentlicht.

## [0.5.3] – 2026-12-17

- Vollpartieanalyse als versionierte, atomar gespeicherte Warteschlange mit Fortschrittsstand und legal validierten Stellungsaufträgen.
- Pause und Fortsetzen innerhalb der Sitzung sowie Wiederaufnahme nach Neustart; gespeicherte Aufträge werden nur mit dem passenden Partieverlauf ausgeführt.
- Abbruch ist als eigener Befehl verfügbar. Beschädigte oder zu große Warteschlangendateien werden abgewiesen und nicht überschrieben.
- Unit- und GUI-Tests für Persistenz, Wiederherstellung, Pause, Fortsetzung und Abbruch.
- Lokal verifiziert auf Linux Mint 22.3: Debug 21/21, Release 22/22 inkl. `perft_deep`, Core-ASan/UBSan 13/13, GUI-ASan/UBSan 2/2; X11 60/0/2 Skips; Weston-Wayland 59/0/3 Skips. GitHub Actions Run [49989635570](https://github.com/sf1976/ZelyraChess/actions/runs/49989635570) bestand Debug/Wayland, Release/Perft, Sanitizer, Fuzzing und Publish; [v0.5.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.3) veröffentlicht.

## [0.5.2] – 2026-12-17

- Mehr-Engine-Vollpartieanalyse über den vollständigen Variantenbaum, mit asynchronem Fortschritt und Abbruch.
- Zugqualität vergleicht erwartete Punkte aus Spielerperspektive; UCI-WDL wird nur bei beiden Stellungen gemeinsam verwendet, sonst eine dokumentierte Centipawn-Heuristik. Mattwerte und ungenaue Grenzen bleiben typisiert.
- Bericht zeigt Engine, Halbzug, Bewertung, geschätzten Punktverlust und heuristische Einordnung; fehlende Bewertungen bleiben als nicht verfügbar gekennzeichnet.
- Unit- und GUI-Regressionen für Score-Perspektive, Matt, WDL, Bounds und Analyse mehrerer Varianten ergänzt.
- Lokal verifiziert auf Linux Mint 22.3, GCC 13.3, Qt 6.4.2: Debug 21/21, Release 22/22 inkl. `perft_deep`, Core-ASan/UBSan 13/13. Nach der letzten GUI-Speicheroptimierung bestanden die gezielten Debug- und Release-Tests (Board, AnalysisManager, MoveQuality) jeweils 3/3 sowie GUI-ASan/UBSan 2/2. X11: 59 bestanden/2 erwartete Skips; Weston-Wayland: 58 bestanden/3 erwartete Skips. FEN 100.000, Sitzung 50.000 und PGN 50.000 libFuzzer-Eingaben ohne Fund. 277 deutsche Übersetzungen vollständig. GitHub-Releaseworkflow steht noch aus.

## [0.5.1] – 2026-12-17

- Bewertungsgraph für tatsächlich analysierte Knoten der ausgewählten Variantenlinie; fehlende Stellungen bleiben als Lücken sichtbar, Klicks navigieren zum Partieknoten.
- UCI-WDL-Werte werden validiert, bei unterstützenden Engines aktiviert und getrennt von Centipawn- und Mattbewertungen in Weißperspektive dargestellt.
- Graph und Multi-Engine-Tabelle zeigen W/D/L-Wahrscheinlichkeiten nur bei echter Engine-Ausgabe. Mattwerte bleiben typisiert und werden nicht in Centipawns umgerechnet.
- Lange Hauptvarianten bleiben in der Zugliste bündig ausgerichtet; Varianten bleiben verschachtelt und auswählbar.
- Deutsche Sprachressourcen um fehlende Oberflächestexte ergänzt; Hilfe → Über zeigt Produktname, Laufzeitversion und Lizenz.
- Tests für WDL-Perspektive, Optionsaktivierung, Graphlücken, Knotennavigation, lange Zuglisten und deutsche Texte ergänzt.
- Debug 20/20, Release 21/21 inklusive `perft_deep`, Core-ASan/UBSan 12/12, GUI-ASan/UBSan 2/2, X11 57/0/2 Skips, Weston-Wayland 56/0/3 Skips sowie FEN-/Sitzungs-/PGN-Fuzzing bestanden.
- GitHub Actions Run [49974150933](https://github.com/sf1976/ZelyraChess/actions/runs/49974150933) bestand Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish; veröffentlicht als [v0.5.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.1).

## [0.5.0] – 2026-12-17

- Neuer AnalysisManager verwaltet bis zu acht zusätzliche UCI-Analyseprozesse getrennt von der Engine einer laufenden Partie.
- Gemeinsame Positionsaufträge unterstützen Tiefe oder unendliche Suche; neuere Stellungen brechen ältere Suchen ab und verwerfen veraltete Antworten anhand von Anfrage-ID und UCI-Suchgeneration.
- MultiPV wird pro Engine dynamisch aus deren UCI-Optionen ermittelt und innerhalb der gemeldeten Grenzen gesetzt.
- Analysefenster zeigt Engines, Varianten, Weißperspektive-Bewertungen und Tiefe. Doppelklick fügt eine legal geprüfte PV als Fortsetzung in den Partienbaum ein.
- Hinzufügen/Entfernen mehrerer Engines, maximal acht zusätzliche Prozesse, Chess960-Optionsprüfung und kontrolliertes Prozessende.
- Wiederholte UCI-Stop-Anforderungen werden unterdrückt, damit ein direkt folgender Suchauftrag nicht durch ein verspätetes `bestmove` beendet wird.
- Fake-Engine-Tests für MultiPV-Grenzen, mehrere Prozesse, Abbruch, veraltete Ergebnisse, ungültige Aufträge und Engine-Absturz ergänzt.
- Veröffentlicht als [v0.5.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.5.0); GitHub Actions Run [49968047823](https://github.com/sf1976/ZelyraChess/actions/runs/49968047823) einschließlich Publish erfolgreich.

## [0.4.3] – 2026-12-17

- Chess960-Startstellungen nach Scharnagl-Index 0–959; Index 518 bildet die orthodoxe Aufstellung mit expliziter Chess960-Variante ab.
- Chess960-Rochade behandelt überlappende König-/Turmfelder. Shredder-FEN-Dateirechte sowie SAN- und UCI_Chess960-Notation werden unterstützt.
- PGN bewahrt `Variant "Chess960"` mit SetUp/FEN und lehnt unbekannte oder widersprüchliche Varianten ab.
- Sitzungsformat V4 speichert die Variante; ältere V1–V3-Sitzungen bleiben lesbar.
- Menüeintrag für Chess960 mit Indexwahl; Engines erhalten `UCI_Chess960=true` nur, wenn sie die dynamische Check-Option melden.
- Hauptvarianten-Zugliste bleibt linksbündig; Einrückung zeigt Abzweigungen statt Partietiefe.
- Die Sprachwahl steuert auch Zahlen- und Datumsformat; die Oberfläche wird beim Wechsel vollständig neu beschriftet und per GUI-Test auf konsistente deutsche/englische Kernmenüs geprüft.
- Hilfe-Menü mit „Über ZelyraChess“ zeigt die aus der Build-Version stammende Versionsnummer.
- Tests für Rochade-Spezialstellungen, PGN/Sitzungs-Roundtrip, Engine-Option und GUI-Einstieg ergänzt; Debug, Release/Perft, Core-ASan/UBSan, Fuzzing, X11 und Weston-Wayland bestanden.
- Veröffentlicht auf GitHub als [v0.4.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.3); GitHub Actions Run [49960281748](https://github.com/sf1976/ZelyraChess/actions/runs/49960281748) erfolgreich.

## [0.4.2] – 2026-12-17

- Mehrere unabhängige Partietabs mit je eigener Stellung und Zughistorie; bis zu 32 Tabs.
- Absturzwiederherstellung speichert und restauriert jede Partie separat und erhält beschädigte Tab-Sicherungen.
- FEN lässt sich aus der Zwischenablage laden und kopieren; ein Editor übernimmt Stellungen erst nach erfolgreicher Validierung.
- Ungültige FEN-Eingaben lassen die aktive Partie unverändert; veränderte Ausgangsstellungen lösen den Verlustschutz aus.
- Neue Qt-Integrationstests für Tabwechsel, FEN-Aktionen und Wiederherstellung nach simuliertem Programmabbruch.
- Lokal verifiziert: Debug 20/20, Release 21/21 inklusive `perft_deep`, Core-ASan/UBSan 13/13, X11 53 bestanden (2 erwartete Skips), Weston-Wayland 52 bestanden (3 erwartete Skips). Der Weston-Test hat keinen `wl_seat`; daher lässt sich dort der Clipboard-Test nicht ausführen.
- GitHub Actions Run `49932995212` bestand Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish; [v0.4.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.2) veröffentlicht.

## [0.4.1] – 2026-12-17

- `game::Game` speichert alternative Zugfolgen als Knotenbaum; Undo bewahrt Abzweigungen, Redo folgt der gewählten Hauptvariante. Pfadbasierte Wiederholungs- und Remisprüfung bleibt erhalten.
- Die Zugliste ist nun ein verschachtelter, auswählbarer Variantenbaum. Ziehen innerhalb derselben Geschwistergruppe ändert die Hauptvariante; Spielbaum-Uhrenstände sind knotenbezogen.
- Sitzungsformat V3 sichert Varianten, Hauptvariantenreihenfolge und ausgewählten Knoten atomar. V1/V2 bleiben lesbar.
- Tests für Verzweigungen, Auswahl, Undo/Redo, Sitzungs-Roundtrip und GUI-Navigation. Deutsch/Englisch: 200 Übersetzungseinträge vollständig.
- Lokal und auf GitHub verifiziert: Debug 20/20, Release 21/21 einschließlich `perft_deep`, Core-ASan/UBSan 13/13, X11 49 bestanden (2 optionale Skips), Weston-Wayland 49 bestanden (2 optionale Skips). GitHub Actions Run `49927932672` (Debug, Release/Perft, Sanitizer, Fuzzing, Weston-Wayland und Publish) erfolgreich; [v0.4.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.1) veröffentlicht.

## [0.4.0] – 2026-12-16

- Ein Qt-freier PGN-Kern liest und schreibt einzelne Standardpartien mit Tags, legalen SAN-Zügen, Kommentaren, NAGs und verschachtelten RAV-Varianten. Parsergrenzen, Formatregeln und Fehlerverhalten siehe `docs/protocols/pgn.md`.
- CMake integriert `pgn_tests` mit semantischen Roundtrips, Fehlerfällen, Ressourcengrenzen und deterministischem Mutationslauf. Clang/libFuzzer prüft den Parser in CI.
- Lokale Debug-, Release/Perft- und Core-ASan/UBSan-Suiten bestanden; 50.000 PGN-Fuzz-Eingaben liefen ohne Fehler. GitHub Actions Run `49920778801` (Debug, Release/Perft, Sanitizer, Fuzz und Weston-Wayland) vollständig erfolgreich; [v0.4.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.4.0) veröffentlicht.

## [0.3.3] – 2026-12-16

- Engine-gegen-Engine-Partien laufen über zwei separat gestartete UCI-Prozesse und jeweils eine Suche zur Zeit.
- Jeder Engine-Zug wird anhand von Seite, Suchgeneration, Position und legaler UCI-Notation validiert. Ungültige Antworten, Prozessfehler und Abbruch beenden die Partie sicher.
- Beide Prozesse erhalten identische FEN- und Zugverlaufsdaten sowie passende Zeitkontrollgrenzen. Wiederhergestellte Partien bleiben pausiert und starten Engines nicht automatisch.
- Automatische Recovery-Sicherung bewahrt die Partiezüge und Ergebnisse jeder Engine-Partie atomar.
- Fake-Engine-Tests spielen eine vollständige Partie bis zum Matt; weitere Tests decken Uhrenlimits, Flagfall mit Verwerfen verspäteter Züge, illegale Züge, Shutdown und UI-Recovery ab.

Lokale Debug-, Release-, Sanitizer-, X11- und Weston-Wayland-Prüfungen bestanden. GitHub Actions Run `49915528443` einschließlich Publish erfolgreich; [v0.3.3](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.3) veröffentlicht.

## [0.3.2] – 2026-12-16

- Lokale Remisvereinbarung und Aufgabe als typisierte Spielergebnisse im Game Core ergänzt; Ergebnisse werden in der atomaren Wiederherstellung gespeichert.
- Sitzungsformat V2 speichert das Ergebnis. Der Parser bleibt mit vorhandenen V1-Sitzungen rückwärtskompatibel.
- Engine-Spielstärkeprofile werden nur aus dynamisch angekündigten Skill-/Elo-Optionen erzeugt, pro Engine gespeichert und nicht als FIDE-Elo ausgegeben.
- Optionales UCI-Pondering: korrekte Vorhersage mit `ponderhit`, abweichender Zug mit kontrolliertem Stop und Neusuche; Engine-Antworten auf veraltete Stellungen werden verworfen.
- Fake-Engine-Tests für angenommene und falsche Ponder-Vorhersagen, Stärkeprofil-Optionen, Ergebniszustände, Session-V1/V2 und GUI-Aktionen ergänzt.

GitHub-Release [v0.3.2](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.2) veröffentlicht; GitHub Actions Run `49906005869` vollständig erfolgreich.

## [0.3.1] – 2026-12-16

- Fischer-, Bronstein- und klassische 40-Züge-Zeitkontrolle; beide Uhren sind im Statusbereich sichtbar.
- Zeitkontroll-Preset wird in QSettings gespeichert und beim nächsten Start wiederhergestellt.
- Flagfall stoppt die Uhr, sperrt weitere Züge und verwirft nachlaufende Engine-Züge.
- Undo/Redo stellt zugehörige Uhrstände wieder her; eine neue Partie setzt beide Uhren zurück.
- UCI-Suche erhält `wtime`, `btime`, `winc`, `binc` und bei klassischen Perioden `movestogo`.
- Deterministische Uhrtests und Qt-/Fake-UCI-Integration für Zeitgrenzen, Wiederherstellung und verspätete Engine-Antworten.

GitHub-Release [v0.3.1](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.1) veröffentlicht; GitHub Actions Run `49899798699` erfolgreich.

## [0.3.0] – 2026-12-16

- Engine-Partien: Weiß, Schwarz oder Zufall wählen; die Engine spielt ihre Züge asynchron über UCI.
- Engine-Züge werden nur nach Prüfung von Generation, Ausgangsstellung und legaler Zugfolge angewendet. Während die Engine am Zug ist, nimmt das Brett keine menschlichen Züge an.
- Neue lokale Partie beendet den Engine-Spielmodus; Engine-Ausfälle geben das Brett frei und zeigen einen Fehlerhinweis.
- Neustart, Zugliste, Undo/Redo und Partiewiederherstellung bleiben mit dem bestehenden Partieablauf verbunden.
- GUI-Integrationstest spielt mit einer deterministischen Fake-Engine die Folge 1. e4 e5.

GitHub-Release [v0.3.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.3.0) veröffentlicht; GitHub Actions Run `49895837358` erfolgreich.

## [0.2.0] – 2026-12-16

- Installierte UCI-Engines werden in einem Erkennungsverzeichnis angeboten; eigene Engines können mit Namen und getrennten Startargumenten als lokale Profile gespeichert und ausgewählt werden.
- Konfigurierbare Ressourcenwerte für Threads, Hash und MultiPV werden sicher gespeichert und beim Start nur auf die passenden, tatsächlich von der Engine gemeldeten UCI-Optionen angewendet.
- UCI-Infozeilen werden begrenzt und typisiert geparst. Analyse-Dock zeigt Tiefe, Knoten, Geschwindigkeit, Zeit, Weißsicht-Bewertungen in Centipawns oder Mattzügen sowie legal validierte Varianten in SAN.
- Fortlaufende Analyse kann gestoppt werden; ein Positionswechsel fordert den Suchabbruch an. Ergebnisse tragen eine Suchgeneration und veraltete Varianten werden verworfen.
- Tests ergänzen UCI-Score-/PV-Parsing, Perspektivwechsel, Engine-Erkennung, Profilpersistenz, Ressourceneinstellungen und GUI-Integration.

GitHub-Release [v0.2.0](https://github.com/sf1976/ZelyraChess/releases/tag/v0.2.0) veröffentlicht nach erfolgreichen lokalen und Remote-Prüfungen.

## [0.1.0] – 2026-12-16

- Lokale UCI-Engine-Auswahl, asynchroner Prozessadapter und einfaches Analyse-Dock ergänzt. Der Adapter prüft FEN, UCI-Züge und bestmove-Form, begrenzt Protokolltext und verwaltet Handshake, Timeout, Suche und Shutdown. Fake-Engine-Basisprüfungen und Stockfish-16-Handschlag-/Tiefensuche liefen erfolgreich; weitergehende Fehler- und Live-GUI-Prüfungen bleiben offen.
- UCI-Optionen werden dynamisch erkannt und nach Typ und Wertebereich validiert. Ein GUI-Dialog verwendet die von der Engine gemeldeten Check-, Spin-, Combo-, Button- und String-Optionen. Einstellungen werden lokal pro Engine gespeichert und beim Neustart erneut geprüft und angewendet; illegale oder veraltete Engine-Züge werden verworfen.
- Engine-Prozesse können optionale Startargumente als getrennte Prozessargumente erhalten (ohne Shell); damit wurden GUI-Analysen mit Stockfish 16 und GNU Chess 6.2.7 (`--uci`) erfolgreich geprüft.
- SVG-Figurensatz auf ein einheitliches 45×45-Ansichtsfenster mit klaren Konturen und besserer Skalierung überarbeitet.

- Die maximale FEN-Eingabegröße wurde von 256 auf 4096 Byte angehoben; der Grenzfall eines Folge-FEN genau am absoluten Maximum bleibt in ADR 0002 dokumentiert.
- Bei länger als fünf Sekunden laufender Wiederherstellung zeigt die Statusleiste eine Verzögerungsmeldung; laufende Dateioperationen werden dadurch nicht abgebrochen.
- Prozessabbruchtest für die Wiederherstellung ergänzt: Ein Kindprozess wird mit gehaltener Sperre beendet und die gesicherte Partie anschließend über das Anwendungsfenster wiederhergestellt.
- Nach einem Sperrkonflikt kann die Wiederherstellung bei unveränderter aktueller Partie manuell erneut angefordert werden.
- Eine exklusive Sperre schützt die Wiederherstellungsdatei vor gleichzeitigem Zugriff durch weitere Anwendungsinstanzen; bei Konflikt ist die automatische Sicherung bis zum erfolgreichen Wiederholungsversuch deaktiviert.
- Wiederherstellung lädt, rekonstruiert und speichert über eine geordnete Hintergrundwarteschlange; reguläres Schließen wartet auf das abschließende Löschen. Fuzz-Buildverzeichnisse werden anhand des Compilerpfads getrennt.
- Nicht lesbare oder ungültige Wiederherstellungsdateien bleiben erhalten; Schreib- und Löschfehler werden angezeigt. Automatische Sicherung wird bei ungültiger Datei für die Sitzung ausgesetzt.

Die folgenden Einträge beschreiben historische Zwischenstände; der aktuelle Zustand steht in `docs/development/STATUS.md`.

- Lokales Projektgerüst, CMake-Kernbibliothek und erste Architektur- und Entwicklungsdokumentation angelegt.
- Begrenzt syntaktischer FEN-Import/-Export und erster Unit-Test; keine Prüfung der Stellungslegalität.
- Qt-Startpunkt ist ein nicht spielbarer Platzhalter; vollständiger Debug-Build mit Qt 6 und Ninja erfolgreich.
- Erste Standardzugerzeugung mit Sonderzügen und drei Perft-Referenzstellungen ergänzt; vollständige Regelkonformität noch nicht nachgewiesen.
- Skalierbares klickbares Brett mit Auswahl legaler Ziele, Umwandlungsdialog, Drehen und Sitzungsverlauf ergänzt; GUI-Interaktion noch nicht automatisiert geprüft.
- Linearer Game Core mit Undo/Redo und Anzeige ausgewählter Spielend- und Remiszustände; Remisansprüche sind noch nicht ausführbar.
- Optionale strukturelle FEN-Prüfung ergänzt; sie beweist keine Erreichbarkeit.
- Verbindliche Master-Roadmap und GPL-3.0-or-later nach Bestätigung dokumentiert; Debug-/Release-Presets, Bootstrap-Prüfung, CI-Matrix und Lizenzinventar ergänzt. CI noch nicht ausgeführt.
- Perft-Referenzen um Startstellung Tiefe 1–5 und Kiwipete Tiefe 3 erweitert; zusätzliche Regressionstests für illegale Züge und Rochaderechte.
- Deterministischen Differentialtest für legale Züge gegen ein lokal verfügbares Stockfish ergänzt; Test und CI-Installation sind optional für die Anwendung.
- Deterministischen FEN-Mutationstest und optionalen Core-only-ASan/UBSan-Build ergänzt; Coverage-gesteuertes Fuzzing bleibt offen.
- FEN-Syntaxprüfung lehnt benachbarte Ziffern ab; separater Einstieg zur strukturellen Validierung und zusätzliche Fehlertests ergänzt.
- UCI-Zugnotation für legale Standardschachzüge mit Validierung und Sonderzugtests hinzugefügt; keine Engine-Protokollintegration.
- Strikten kanonischen SAN-Parser und -Formatierer für legale Standardzüge mit Sonderzug- und Mehrdeutigkeitstests ergänzt; keine PGN-Integration.
- Remisansprüche nach dreifacher Wiederholung und 50-Züge-Regel einschließlich angekündigtem Zug, Undo/Redo und Menüaktion ergänzt; Persistenz und GUI-Interaktionstests fehlen.
- Brettbedienung um Drag-and-drop und Tastatur erweitert; erster Qt-Interaktionstest läuft offscreen und lokal unter X11.
- Deutsche Übersetzungen vorhandener UI-Texte, automatisches Laden bei deutscher Systemlocale und Qt-Test ergänzt.
- Eigenen skalierbaren SVG-Figurensatz als Qt-Ressource und Renderprüfung für alle zwölf Figuren ergänzt.
- Projekt und lokale Arbeitskopie auf ZelyraChess umbenannt; GitHub-Repository und lokale Remote-Adresse ebenfalls umbenannt.
- Grundlegende Anwendungsthemes System/Hell/Dunkel mit lokal gespeicherter Auswahl und Qt-Tests ergänzt.
- Brettkoordinaten sowie Markierungen für letzten Zug und Schach ergänzt; Zugmarkierung berücksichtigt Undo/Redo und Verzweigung.
- Bestätigungsdialog vor Verwerfen einer ungespeicherten Partie beim Neustart oder Schließen ergänzt.
- GUI-Regressionstests für Brettdrehung, Umwandlungsdialog und Schachhervorhebung ergänzt.
- Andockbare SAN-Zugliste und zugehörigen linearen Notationsverlauf mit Undo-/Redo-Tests ergänzt.
- Fenstergeometrie und Dockanordnung werden bei bestätigtem Schließen gespeichert und beim Start wiederhergestellt.
- Unabhängigen SAN-Differentialtest gegen optionales python-chess und entsprechende CI-Konfiguration ergänzt.
- CMake-Installationsziel mit Desktop-Eintrag, Icon, Übersetzung, Lizenzhinweisen und Testpräfix-Smoke-Test ergänzt.
- Verschiebbare Werkzeugleiste mit gemeinsamen Menüaktionen und zustandsabhängigem Undo/Redo ergänzt.
- Coverage-gesteuertes FEN-Fuzzing und Fuzz-CI-Ziel ergänzt; Überlauf großer FEN-Zugzähler behoben und Grenzfälle dokumentiert.
- Reproduzierbaren isolierten Wayland-Qt-Test mit Weston und optionalen CI-Schritt ergänzt.
- Erkennung nachweisbar toter Stellungen (`Outcome::DeadPosition`) um blockierte König-und-Bauern-Barrieren und begrenzte vollständige Zustandsraumsuche erweitert; Remisansprüche mit angekündigtem Mattzug werden abgelehnt.
- Perft-Testsuite um die Standard-Referenzpositionen 4, 5 und 6 (inkl. Tiefenläufen im Release-Build) sowie zusätzliche Sonderzug-Regressionstests (horizontale En-passant-Fesselung, Rochaderechtsverlust durch Turmschlag, Doppel-Schach, Fesselungslinien) erweitert.
- Versionierte, Qt-unabhängige Sitzungsserialisierung (`ZELYRA_SESSION_V1`, ADR 0003) und atomare automatische Partiewiederherstellung (`QSaveFile`) mit Wiederherstellungsabfrage, Bereinigung und Fehlerbehandlung beschädigter Sicherungen ergänzt.
- GUI-Fehler behoben: Beendete Partien sperren Figurenauswahl, Zugpunkte und Dialoge; zusätzlich Schutz bei kleiner Geometrie, visuelles Drag-Feedback, Escape-Abbruch, dynamische Barrierefreiheitsbeschreibungen, persistentes dunkles Brett, Laufzeit-Sprachumschaltung (`System`/`English`/`Deutsch`), `--version`-Ausgabe sowie automatisierte Qt-Tests (inkl. Remisanspruchsdialog und Absturzwiederherstellung) ergänzt.
- Parser-Fuzzing auf SAN, UCI und Sitzungswiederherstellung erweitert (`parser_mutation_tests` und Clang/libFuzzer-Ziel `session_fuzzer`); `parseSan` durch strikt äquivalente Vorfilterung beschleunigt.
