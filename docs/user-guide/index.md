# ZelyraChess v3.0 – Benutzerhandbuch (DE / EN)

[English version below](#zelyrachess-v30--user-guide)

---

## 1. Spielen, Zeitkontrollen & Varianten

- **Neue Partie:** Über **Datei → Neue Partie** (`Strg+N`) startest du eine lokale Partie (2 Spieler am Brett), Mensch gegen UCI-Engine oder Engine gegen Engine. Chess960, Material-/Stellungsvorgaben und Multi-Stage-Zeitkontrollen (Fischer, Bronstein, Klassisch) wählst du direkt im Startdialog. [Schachuhr](game-clock.md) · [Partievorgaben](game-presets.md)
- **Spielstärke:** Der Dialog **Engine → Spielstärke…** zeigt transparent an, welche UCI-Optionen (`UCI_LimitStrength`, `UCI_Elo`, `Skill Level`) die aktuell gewählte Engine unterstützt, und bietet 5 Profile sowie eigene Ziel-Elo-/Skill-Level-Werte.
- **Varianten & Xiangqi:** Über das Menü **Varianten** stehen 8 Schachvarianten (u. a. Crazyhouse, Atomic, King of the Hill, Three-Check, Antichess, Horde, Racing Kings) sowie **Xiangqi (Chinesisches Schach)** mit eigener KI bereit. Beim Wechsel zurück zum Standardbrett wird dein Dock-Layout exakt wiederhergestellt.
- **Tastatur & Barrierefreiheit:** Pfeiltasten navigieren auf dem Brett, Leertaste wählt und zieht, `Esc` hebt die Auswahl auf. `Strg+Umschalt+M` maximiert den aktiven Dialog; `QT_SCALE_FACTOR=2 zelyrachess` verdoppelt die UI-Skalierung. [Arbeitsbereiche & Tastenkürzel](workspaces.md)

## 2. Ansicht, Spielsignale & Arbeitsbereiche

- **Einstellungen:** Unter **Datei → Einstellungen…** konfigurierst du Anwendungsthema (Hell/Dunkel), Figurensätze, Feldfarben je Brettprofil sowie die **Spielsignale** (Zug, Schlagen, Schach, Matt — neue Profile starten stumm). **Datei → Sprache** wechselt zwischen Deutsch, Englisch und Systemsprache.
- **Arbeitsbereiche:** Im Menü **Ansicht** wechselst du mit einem Klick zwischen *Studio-Layout*, *Brettfokus*, *Partieanalyse* und dem dedizierten *Datenbank- & Statistik-Arbeitsbereich* (`actionWorkspaceDatabase`). Benannte Sitzungsprofile sichern Dock-Positionen und Fenstergeometrie.

## 3. Analyse, Berichte & Datenbank (SCID-Parität)

- **Multi-Engine-Analyse:** Wähle ein UCI-Profil (6 vorinstallierte Debian-13-Engines wie Stockfish, Fairy-Stockfish, Ethereal u. a.), starte Live-Analyse, Vollpartieanalyse, Rückwärtsanalyse, Matt-/Drohungssuche oder Datenbank-Batchanalyse (`AnalysisQueue`). Bewertungen, Zugqualität, Genauigkeit/ACPL und +5/−5-Bewertungsgraph werden getrennt von Original-PGNs gespeichert. [Analyse](analysis.md)
- **Datenbank-Verwaltung (`Datenbank → Datenbank-Verwaltung…`):**
  - Statistiken, rekursiver PGN-Verzeichnisimport (mit Byte-Offset-Resume & SHA-256-Deduplikation), Kopieren/Verschieben/Zusammenführen von Datenbanken, Soft-Delete-Papierkorb, Kompaktierung (`VACUUM`), **Backup, Reparatur & Reindex** (mit unverändertem Pflicht-Vorab-Backup) sowie **Zentrale Berichts-Engine** (`zelyra-report/v1` in HTML, JSON und CSV).
  - **Datenpakete & Schlüssel (`Datenbank → Datenpakete & Schlüssel`):** Offline-Installation signierter Pakete, Katalog-URLs und Verwaltung vertrauenswürdiger Publisher-Schlüssel.
- **Suchen (`Datenbank → Partien suchen…` & `Stellungssuche…`):**
  - Datenbankübergreifende Suche mit kombinierten `UND` / `ODER` / `UND NICHT`-Regeln, gespeicherten Abfragen, Spaltenwahl und Mehrfachauswahl.
  - Exakte Positionssuche, Materialsuche, Bauernstruktur, farb-unabhängige Zugfolgen, **10 exakte Endspieltypen**, **6 taktische/strategische Motive** (entgegengesetzte Rochade, IQP, Freibauer, Doppelschach, Gabel, Figurenopfer) sowie **Ähnlichkeitssuche** (0–100 % mit erklärter Teilpunktzahl).
- **Spielerlexikon & Duplikate:** `Datenbank → Spielerlexikon…` zeigt FIDE-ID, Elo-Verlauf, Weiß-/Schwarz-Bilanz, Top-Eröffnungen und unterstützt nicht-destruktive Spieler-Aliase. `Datenbank → Duplikate & Datenbereinigung…` trennt exakte Zug-Duplikate von wahrscheinlichen Metadaten-Duplikaten mit sicherem Papierkorb-Merge.
- **Partieberichte:** Exportiere die aktuelle Partie über das Menü **Partie** als **PDF**, **HTML**, **JSON** (`zelyrachess-game-report/v1`) oder **PGN**.
- **Altformate:** Beim Öffnen proprietärer Dateien (`.cbf`, `.cbh`, `.ctg`) oder Scid-Indizes (`.si4`/`.si5`) zeigt ZelyraChess automatisch den sicheren Migrationspfad über PGN bzw. Polyglot `.bin`. [Altformate](../formats/LEGACY_PROPRIETARY_FORMATS.md)

## 4. Lernzentrum, Eröffnung & Endspiel

- **Eröffnungsberater & Repertoire:** Polyglot-`.bin`-Bücher, lokale Datenbank-Statistiken und optionaler Lichess-Abgleich mit eigenem Variantenbrett, Repertoire-Aufbau und Repertoire-Drill. [Eröffnung & Endspiel](../opening-and-endgame.md)
- **Endspiel-Tablebases:** Integrierte Syzygy 3-4-Steiner sowie optionaler 5-Steiner-Download über den Katalog.
- **Lernzentrum & Interaktive Bibliothek:** Offline-Grundlagen-, Taktik-, Strategie- und Endspielkurse, 6 freie ZelyraChess-Diplomstufen mit druckbarer Urkunde sowie lokaler Import eigener Bücher (EPUB, PDF, Markdown, PGN u. a.) ohne DRM-Umgehung. [Training](../training-studio.md)

## 5. Online-Spiel (Fair-Play), Live-Broadcast & Elektronische Bretter

- **Online-Spiel:** Optionale Verbindungen zu `zelyra.eu`, Lichess und **FICS**. Während laufender gewerteter Onlinepartien greift automatisch die **Fair-Play-Engine-Sperre** (keine lokale Engine-Analyse im laufenden Spiel).
- **Live-PGN & Multi-Brett-Broadcast:** Verfolge eine einzelne Live-PGN-Datei (**Datei → Live-PGN verfolgen…**) oder ganze Turniere über **Datei → Multi-Brett-Live-Broadcast…** (Multi-Partie-PGN oder Verzeichnis) mit Live-Brettern, Live-Tabelle, Vorschau und SQLite-Archivierung.
- **Elektronische Schachbretter:** Über **Partie → Elektronisches Schachbrett…** stehen der Linux-Seriell-Transport für DGT (inkl. DGT-Uhr) sowie Protokoll-Parser für Millennium ChessLink, Certabo RFID und Chessnut bereit (*Hinweis: Protokolle & serieller Transport sind automatisiert getestet; reale Hardware-Abnahme durch Community-Tester ist noch offen, `hardwareVerified = false`*). [DGT-Adapter](../hardware/DGT_ADAPTER.md)

## 6. Hilfe, Wartung & Fehlerberichte

- Version anzeigen: **Hilfe → Über ZelyraChess** oder `zelyrachess --version`.
- Langzeit-Wartungsplan & Schnittstellenverträge: [LTS_AND_MAINTENANCE.md](../releases/LTS_AND_MAINTENANCE.md) · Fehler melden: [GitHub Issues](https://github.com/sf1976/ZelyraChess/issues).

---

# ZelyraChess v3.0 – User Guide

[Deutsche Version oben](#zelyrachess-v30--benutzerhandbuch-de--en)

## 1. Playing, Time Controls & Variants

- **New Game:** Open **File → New game** (`Ctrl+N`) for local two-player games, human vs. UCI engine, or engine vs. engine, including Chess960, handicaps/presets, and multi-stage clocks (Fischer, Bronstein, Classical). [Game clock](game-clock.md) · [Game presets](game-presets.md)
- **Playing Strength:** **Engine → Playing strength…** explicitly displays which UCI options (`UCI_LimitStrength`, `UCI_Elo`, `Skill Level`) the selected engine supports, with 5 presets plus custom target Elo / Skill Level.
- **Variants & Xiangqi:** Play 8 chess variants and Xiangqi with built-in AI; switching back to the standard board restores your exact dock layout.
- **Keyboard & Accessibility:** Arrow keys navigate squares, Space selects/moves, `Esc` cancels, `Ctrl+Shift+M` toggles dialog maximization, and `QT_SCALE_FACTOR=2 zelyrachess` scales the interface. [Workspaces & shortcuts](workspaces.md)

## 2. Appearance, Sounds & Workspaces

- Configure light/dark theme, piece sets, per-profile board colors, and game sounds (muted by default for new profiles) under **File → Settings…**. Change language under **File → Language**.
- Switch layouts under **View** (*Studio*, *Board focus*, *Game analysis*, and *Database & statistics workspace*). Named session profiles preserve your dock geometry.

## 3. Analysis, Reports & Database (SCID Parity)

- **Multi-Engine Analysis:** Analyze positions, full games, backward analysis, mate/threat hunts, or queued database batches (`AnalysisQueue`) with 6 bundled Debian 13 UCI engines. Engine evaluations, accuracy/ACPL, and the evaluation graph are stored separately from original PGNs. [Analysis](analysis.md)
- **Database Manager (`Database → Database manager…`):** Statistics, recursive PGN directory import (resumable with SHA-256 deduplication), merge/copy/move, soft-delete trash, `VACUUM`, **Backup, Repair & Reindex** (mandatory unmodified pre-backup), and the **Unified Report Engine** (`zelyra-report/v1` in HTML, JSON, CSV).
- **Search (`Database → Search games…` & `Position search…`):** Multi-database search with `AND` / `OR` / `AND NOT` rules, saved filters, exact positions, material, pawn structure, color-independent move sequences, **10 exact endgame types**, **6 tactical/strategic motifs**, and **0–100% position similarity search** with explained breakdown.
- **Player Encyclopedia & Duplicate Cleanup:** FIDE IDs, Elo history, White/Black splits, non-destructive `player_aliases`, and separate handling of exact move duplicates vs. probable metadata duplicates with safe trash merge.
- **Legacy Formats:** Opening `.cbf`, `.cbh`, `.ctg`, `.si4`, or `.si5` files displays an explicit explanation and recommended open-format migration path (PGN / Polyglot `.bin`).

## 4. Learning Center, Opening & Endgame

- **Opening Advisor & Repertoire:** Polyglot `.bin` books, local database statistics, optional Lichess lookups, repertoire builder, and repertoire drill. Built-in 3-4-piece Syzygy tablebases with optional 5-piece catalog download.
- **Learning Center & Interactive Book Library:** Offline fundamentals/tactics/strategy/endgame courses, 6 ZelyraChess diploma tracks with printable certificates, and local book import (EPUB, PDF, Markdown, PGN) without DRM bypass.

## 5. Online Play (Fair-Play), Live Broadcast & Electronic Boards

- Optional online adapters for `zelyra.eu`, Lichess, and **FICS** with automatic **Fair-Play Engine Lock** during active online games.
- **Multi-Board Live Broadcast (`File → Multi-board live broadcast…`):** Watch multi-game PGN files or PGN directories with live boards, live standings, preview board, main-board opening, and one-click SQLite archiving.
- **Electronic Chessboards (`Game → Electronic chessboard…`):** Linux POSIX serial transport for DGT (with DGT clock decoding) plus protocol parsers for Millennium ChessLink, Certabo RFID, and Chessnut (*software & protocol unit-tested; physical hardware verification remains open for community testers, `hardwareVerified = false`*).

## 6. Support, Maintenance & Issue Reporting

- Check your version via **Help → About ZelyraChess** or `zelyrachess --version`.
- Long-term support & interface stability: [LTS_AND_MAINTENANCE.md](../releases/LTS_AND_MAINTENANCE.md) · Report bugs: [GitHub Issues](https://github.com/sf1976/ZelyraChess/issues).
