# Wettbewerbsvergleich & Unabhängiger Workflow-Audit (Phase 3.0)

**Prüfdatum:** 22. Dezember 2026
**Geprüfter ZelyraChess-Stand:** **ZelyraChess v3.0.0** (Linux x86-64, Debian 13 trixie, Qt 6.8.2, GCC 14.2.0, SQLite 3.46, Schema v8)
**Gemeinsames Audit-Fixture:** [`tests/fixtures/workflow_audit_fixture.pgn`](tests/fixtures/workflow_audit_fixture.pgn) (verifiziert durch [`phase_3_0_tests`](tests/integration/phase_3_0_tests.cpp))

> **Methodik & Ehrlichkeit:** Diese Matrix belegt Funktionsbereiche ausschließlich anhand konkreter Produktversionen, offizieller Handbücher/Quellen sowie für ZelyraChess v3.0.0 direkt anhand automatisierter Tests. „Unbekannt“ bedeutet, dass die geprüften Quellen die Funktion nicht sicher belegen – nicht, dass sie fehlt. Es werden **keine unbelegten Marktführerschaftsbehauptungen** aufgestellt; offene Lücken von ZelyraChess sind unten ausdrücklich benannt.

## 1. Zehn reproduzierbare Pflicht-Workflows (Scid-vs.-PC-Paritätsaudit)

Alle 10 Kernworkflows werden in `phase_3_0_tests::scidParityTenCoreWorkflowsAudit()` reproduzierbar gegen `tests/fixtures/workflow_audit_fixture.pgn` geprüft:

| # | Pflicht-Workflow | Erwartetes Ergebnis | Status ZelyraChess v3.0.0 | Nachweis |
|---:|---|---|---|---|
| 1 | Mehrere Datenbanken gemeinsam durchsuchen | Seitenweise, sortierte Trefferliste über 2 geöffnete DBs | **Bestanden** | `searchGameDatabases` (`phase_3_0_tests`) |
| 2 | Zusammengesetzte Filterregeln (`AND` / `OR` / `AND NOT`) | Deterministische Links-nach-rechts-Auswertung ohne Verlust | **Bestanden** | `GameSearchRule` (`phase_3_0_tests`) |
| 3 | Exakte Positionssuche (Zobrist-Index) | Exakter Treffer nach `1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4` | **Bestanden** | `searchPosition` (`phase_3_0_tests`) |
| 4 | Materialsuche (Min/Max-Figurenanzahl) | Exakte Treffer für 7w/7s Bauern | **Bestanden** | `searchMaterial` (`phase_3_0_tests`) |
| 5 | Zugfolgen-, Motiv- & Ähnlichkeitssuche | Exakte Treffer für `e2e4 e7e5 g1f3 b8c6 f1b5` + 6 Motive + 0–100-%-Ähnlichkeit | **Bestanden** | `searchPgnPatterns` (`phase_2_8_tests`, `phase_3_0_tests`) |
| 6 | Spielerlexikon & nicht-destruktive Alias-Zusammenführung | `Carlsen, M.` wird `Carlsen, Magnus` ohne PGN-Änderung zugeordnet | **Bestanden** | `buildPlayerProfile` + `addPlayerAlias` (`phase_3_0_tests`) |
| 7 | Exakte & wahrscheinliche Duplikate, Merge & Papierkorb-Restore | Duplikat erkannt, zusammengeführt, reversibel aus Papierkorb wiederhergestellt | **Bestanden** | `scanDatabaseQuality` + `mergeDuplicatePair` + `restoreDeletedGames` |
| 8 | Integritätsprüfung, Pflicht-Backup & Reparatur/Reindex | Unverändertes Vorab-Backup, Integritätsprüfung & Neuaufbau Positionsindex | **Bestanden** | `repairAndReindexDatabase` (`phase_2_8_tests`, `phase_3_0_tests`) |
| 9 | Verlustfreier PGN-Export/Import-Roundtrip | Kommentare (`{Berlin Defense}`), Varianten (`(4... d6 5. c3)`), NAGs (`$1`) erhalten | **Bestanden** | `exportPgnFile` (`phase_2_8_tests`, `phase_3_0_tests`) |
| 10 | Strukturierte Berichte mit Provenienz | `zelyra-report/v1` in HTML, JSON und RFC-4180-CSV | **Bestanden** | `ReportEngine` (`phase_2_8_tests`, `phase_3_0_tests`) |

## 2. Vergleichsmatrix nach konkreten Produktversionen & Plattformen

Statuswerte: **verifiziert** = in ZelyraChess automatisiert getestet; **belegt** = durch offizielle Produkt-/Handbuchquelle dokumentiert; **teilweise** = nur Teilbereich belegt/umgesetzt; **unbekannt** = in den geprüften Quellen nicht eindeutig belegt.

| Workflow / Funktion | ZelyraChess v3.0.0 (Linux Debian 13) | Scid vs. PC 4.27 (Linux/Win/macOS) | Shredder 13 (Win/macOS/Linux-Classic) | Fritz 19 (Windows) | ChessBase 17 / 18 (Windows) | Lucas Chess R2 (Win/Linux) | En Croissant 0.11+ (Linux/Win/macOS) |
|---|---|---|---|---|---|---|---|
| Mehrere Datenbanken verwalten & durchsuchen | **verifiziert** (SQLite v8, Multi-DB) | belegt (bis 9 Bases) | teilweise (PGN/EPD-Listen) | teilweise | belegt | teilweise | teilweise |
| PGN Import / Export (Varianten, Kommentare, NAGs) | **verifiziert** (inkl. Byte-Offset-Resume) | belegt | belegt | belegt | belegt | belegt | teilweise |
| Header-, Spieler-, Turnier- & kombinierte Filter | **verifiziert** (`AND`/`OR`/`AND NOT`, gespeichert) | belegt | teilweise | belegt | belegt | teilweise | teilweise |
| Position-, Material-, Bauernstruktur-, Endspiel-, Motiv- & Ähnlichkeitssuche | **verifiziert** (10 Endspiele, 6 Motive, Ähnlichkeit) | belegt (Position/Material/Muster) | teilweise | teilweise | belegt | unbekannt | belegt (Position) |
| Eröffnungsbaum, Polyglot-Buch & Repertoire-Drill | **verifiziert** (Polyglot `.bin` + DB + Lichess) | belegt | belegt | belegt | belegt (CTG/LiveBook) | belegt | belegt |
| Spielerlexikon, Statistiken & Alias-Merge | **verifiziert** (`player_aliases`, Elo-Verlauf) | belegt | unbekannt | teilweise | belegt | teilweise | teilweise |
| Duplikaterkennung, Papierkorb & Reparatur mit Pflicht-Backup | **verifiziert** (exakt + wahrscheinlich + Backup) | teilweise (Compact/Wartung) | unbekannt | unbekannt | belegt (DB-Wartung) | unbekannt | unbekannt |
| Multi-Engine-UCI-Analyse, Batchqueue & mTLS-Cluster-Backend | **verifiziert** (lokale Worker + mTLS-Protokoll) | belegt (lokal) | belegt (lokal) | belegt | belegt (inkl. Cloud) | belegt (lokal) | belegt (Multi-Engine) |
| Lernzentrum, Kurse, Prüfungen, interaktive Bücher (EPUB/PDF/PGN) | **verifiziert** (offline, 6 Diplomstufen) | nicht im Kernumfang | teilweise (Training) | belegt (Training/Coach) | teilweise (CB-Medien) | belegt (umfangreich) | teilweise (Puzzles) |
| Live-Broadcast & e-Boards (DGT/ChessLink/Certabo/Chessnut) | **teilweise** (Multi-Board-PGN verifiziert; e-Board-Protokoll & Linux-Seriell implementiert, `hardwareVerified = false`) | belegt (FICS/DGT-Hilfen) | teilweise (DGT) | belegt (DGT/Live) | belegt (Live/Broadcast) | belegt (DGT) | unbekannt |
| Offline-Nutzbarkeit ohne Konto / Abo | **verifiziert** (100 % offline, GPL-3.0-or-later) | belegt (GPL) | belegt (Kaufsoftware) | teilweise (Online-Dienste/Abo) | teilweise (LiveDB/Abo) | belegt (GPL) | belegt (GPL-3.0) |
| Betriebssysteme | **Linux (x86-64 DEB/AppImage)** *(Win/macOS geplant in 3.7/3.8)* | Linux, Windows, macOS | Windows, macOS, Linux (älter) | Windows | Windows | Windows, Linux | Linux, Windows, macOS |

## 3. Offen ausgewiesene Lücken von ZelyraChess v3.0.0

1. **Betriebssysteme:** ZelyraChess v3.0.0 ist produktiv für **Linux (x86-64)** paketiert und abgenommen. Native Windows- und macOS-Ports folgen gezielt in **Phase 3.7** und **Phase 3.8**.
2. **Proprietäre Altformate:** Kein direktes binäres Lesen von ChessBase `.cbh`/`.cbf`/`.ctg` oder Scid `.si4`/`.si5` (bewusste Architekturentscheidung; sichere Format-Erkennung mit Migrationshinweis nach PGN/Polyglot `.bin` in v2.9.0 umgesetzt, siehe [LEGACY_PROPRIETARY_FORMATS.md](docs/formats/LEGACY_PROPRIETARY_FORMATS.md)).
3. **Physische e-Board-Abnahme:** DGT-Seriell-Transport, DGT-Uhr sowie Millennium/Certabo/Chessnut-Parser sind vollständig implementiert und per Unit-Tests verifiziert, mangels eigener Hardware jedoch noch nicht auf einem physischen Gerät abgenommen (`hardwareVerified = false`).
4. **10M–100M-Großdatenbanken:** Die reproduzierbare Benchmark-Suite ist vorhanden (`benchmark_suite_v3`), reale 100k-Referenzmessungen sind in [PERFORMANCE.md](PERFORMANCE.md) dokumentiert; eine spezialisierte Spalten-/Binär-Storage-Engine für 10M–100M Partien mit Sub-Sekunden-Suchlatenzen ist Gegenstand von **Phase 4.0**.
5. **Trainer-/Schulmodus & optionale E2E-Synchronisation:** Geplant in **Phase 3.1–3.3** bzw. **Phase 3.6**.

## 4. Quellen (geprüft am 22.12.2026)

- Scid vs. PC 4.27 Projektseite & Handbücher: [Project](https://scidvspc.sourceforge.net/index.html) · [Searches](https://scidvspc.sourceforge.net/doc/Searches.htm) · [GameList](https://scidvspc.sourceforge.net/doc/GameList.htm) · [Sorting](https://scidvspc.sourceforge.net/doc/Sorting.htm) · [Menus](https://scidvspc.sourceforge.net/doc/Menus.htm)
- Shredder Chess: [Shredder Computer Chess](https://www.shredderchess.com/)
- ChessBase & Fritz Produkt-/Supportseiten: [Differences Fritz / ChessBase](https://en.chessbase.com/support-kb/content/details/278/Differences%20Fritz%20ChessBase) · [Fritz Produktübersicht](https://shop.chessbase.com/en/shopping_advisor_Fritz)
- Lucas Chess R2: [Repository](https://github.com/lukasmonk/lucaschessR2) · [Releases](https://github.com/lukasmonk/lucaschessR2/releases)
- En Croissant: [Repository](https://github.com/franciscoBSalgueiro/en-croissant)
