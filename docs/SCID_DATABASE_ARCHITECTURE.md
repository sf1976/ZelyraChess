# ZelyraChess – Professionelle Schachdatenbank (SCID-Niveau)
## Bestandsaufnahme, Architektur & Implementierungsplan

---

## 1. Bestandsaufnahme der bestehenden Architektur

ZelyraChess ist eine native **C++23 / Qt 6 / SQLite 3**-Desktopanwendung für Linux mit klarer Schichttrennung zwischen Qt-freiem Schachkern, SQLite-Datenbankmodul, Eröffnungs-/Endspiel-/Engine-Modulen und Qt-Widgets-UI.

### 1.1 Wiederverwendbare Bestandskomponenten (keine Parallelimplementierung)
| Bereich | Bestehende Module | Wiederverwendung im SCID-Ausbau |
|---|---|---|
| **Schachkern & Notation** | `src/core/chess/{position,position_key}.*`, `src/core/game/{game,session,time_control}.*`, `src/core/notation/{pgn,game_pgn,san,uci,epd}.*` | Einzige Quelle der Wahrheit für Zuglegalität, Variantenbäume, Kommentare, NAGs, FEN, Chess960, Zobrist- & Material-Keys. |
| **SQLite-Datenbankkern** | `src/database/database.{h,cpp}` (Schema v7, WAL, Integritätsprüfung, atomares Backup/Restore), `src/database/database_collection.{h,cpp}` | Basis für Schema v8+, Multi-DB-Verwaltung, Soft-Delete, Merge, Copy/Move und Statistiken. |
| **PGN-Import & Export** | `src/database/pgn_import.{h,cpp}` (Batch-Transaktionen, SHA-256-Deduplikation, `resume` mit Byte-Offset, ECO-Klassifizierung, Fehlerprotokoll), `Database::exportPgnFile()` | Erweiterung um rekursiven Verzeichnis-Import, Importvorschau, `move_hash`-Berechnung und erweiterte PGN-Tag-Extraktion (`TimeControl`, `Source`, `Arbiter`, `Opening`). |
| **Suchmaschine & Indizes** | `src/database/game_search.{h,cpp}` (AND/OR/AND-NOT-Regeln, Multi-DB-Suche, `compareGameDatabases`), `src/database/position_search.{h,cpp}` (`game_positions`, Materialsuche, `searchPgnPatterns`) | Erweiterung um Teilstring-Spielersuche, Weiß/Schwarz/Gegner-Filter, Turnierkategorie, Bauernstruktur-/Stellungsmodi und farb-unabhängige Zugfolgen. |
| **Eröffnung & Repertoire** | `src/opening/{opening_catalog,opening_statistics,polyglot_book,repertoire}.*`, `src/ui/opening/opening_dialog.*` | Direkte Kopplung von Eröffnungsbaum, ECO-Katalog und Partieliste. |
| **Engine & Analyse** | `src/engine/*`, `src/analysis/*`, `src/database/engine_analysis.{h,cpp}` (`game_analysis`), 6 Debian-13-UCI-Engines, Live +5/−5 Graph | Direkte Speicherung & Wiederherstellung von Engine-Analysen pro Datenbankpartie. |
| **Benutzeroberfläche** | `Board`, `GameWindow`, `GameSearchDialog`, `PositionSearchDialog`, `DatabaseRegistryDialog` | Nahtlose Einbettung neuer Datenbank-Manager-, Spielerlexikon- und Duplikat-Bereinigungsdialoge. |

---

## 2. Notwendige neue Komponenten & Schema-Erweiterung (v8)

1. **Migration `0008_scid_database_extensions.sql` (Schema v7 → v8, 100 % abwärtskompatibel):**
   - `games`:
     - `deleted_at TEXT` (Soft-Delete / Papierkorb, Index `games_deleted_at_idx`)
     - `time_control TEXT`, `source_name TEXT`, `arbiter TEXT`, `opening_name TEXT`
     - `custom_fields_json TEXT` (benutzerdefinierte Felder als JSON-Objekt)
     - `move_hash TEXT` (SHA-256 über die kanonische Hauptvarianten-Zugfolge für Duplikaterkennung bei unterschiedlichen Metadaten, Index `games_move_hash_idx`)
   - `players`:
     - `fide_id TEXT` (Index `players_fide_id_idx`)
   - `player_aliases`:
     - `alias_name TEXT PRIMARY KEY COLLATE NOCASE`, `canonical_player_id INTEGER NOT NULL REFERENCES players(id) ON DELETE CASCADE` (non-destruktive Spieler-Zusammenführung ohne PGN-Änderung)
2. **Neues Modul `src/database/database_maintenance.{h,cpp}` (Phase 1):**
   - Datenbankstatistiken (`computeStatistics`: aktive/gelöschte Partien, Spieler, Turniere, Datumsbereich, Durchschnitts-Elo, ECO-Abdeckung, DB-Dateigröße, ausstehende Positionsindizes).
   - Soft-Delete & Papierkorb (`softDeleteGames`, `restoreDeletedGames`, `purgeDeletedGames`, `listDeletedGames`).
   - Partien kopieren/verschieben (`copyGamesToDatabase`, `moveGamesToDatabase`) & Datenbanken zusammenführen (`mergeDatabase`) inkl. transaktionssicherer Duplikatprüfung.
   - Rekursiver Verzeichnis-PGN-Import (`importPgnDirectory`) mit Fortschritt, Abbruch, Gesamtstatistik und Fehlerprotokoll.
   - Metadaten-Bearbeitung (`updateGameMetadata` inkl. `custom_fields_json`).
3. **Erweiterte Such- & Index-Engine (Phase 2):**
   - Teilstring-Spielersuche, Weiß-/Schwarz-/Gegner-Filter, Jahrzehnt/Jahr-Filter, Turnierkategorie.
   - Positions-Hash ohne Zugrecht/Rochade, Bauernstruktur-Hash, Figurenanordnung & farb-unabhängige Zugfolgensuche.
4. **Spielerlexikon & Statistik-Engine `src/database/player_encyclopedia.{h,cpp}` (Phase 3):**
   - Automatisch berechnete Spielerprofile (FIDE-ID, Elo-Verlauf, W/D/L gesamt & Weiß/Schwarz, häufigste Eröffnungen/Gegner, Turnierhistorie) + Alias-Verwaltung.
5. **Duplikaterkennung & Bereinigung `src/database/duplicate_detector.{h,cpp}` (Phase 5):**
   - Identische Partien (`source_sha256`), identische Zugfolgen bei abweichenden Metadaten (`move_hash`), abweichende Spielernamen, unvollständige/widersprüchliche Partien – mit manueller Bestätigung statt blinder Löschung.
6. **UI-Integration (`src/ui/library/database_manager_dialog.h` u. a.):**
   - Zentraler, nicht-modaler **Datenbank-Manager** (Statistiken, Verzeichnis-Import, Zusammenführen, Papierkorb, Integritätsprüfung, Backup/Kompaktierung) unter **Datenbank → Datenbank-Verwaltung…**.

---

## 3. Phasenplan & Teststrategie

| Phase | Umfang | Verifikation / Tests |
|---|---|---|
| **Phase 1 – Fundament** | Schema v8, `database_maintenance` (Statistiken, Soft-Delete/Papierkorb, Copy/Move, Merge, Verzeichnis-PGN-Import, Metadaten-Edit), `DatabaseManagerDialog` | Migration v1..v7 → v8, PGN-Roundtrip ohne Verlust, Merge/Copy/Move/Restore/Purge in `database_tests` & `board_tests` |
| **Phase 2 – Suchsystem** | Weiß/Schwarz/Gegner/Teilstring-Suche, Turnierkategorie, erweiterte Positions-/Bauernstruktur- & farb-unabhängige Zugfolgensuche | `game_search_tests`, `position_search_tests` |
| **Phase 3 – Eröffnungen, Statistiken & Spielerlexikon** | `player_encyclopedia`, Spieler-Aliase, Elo-Verlauf, erweiterte Filter-Statistiken & Diagramme, Live-Kopplung Eröffnungsbaum ↔ Brett | Unit- & UI-Tests mit synthetischen Multi-Jahr-Turnierdatensätzen |
| **Phase 4 – Analyse-Integration** | DB-gespeicherte Engine-Analysen direkt im Brett laden, Multi-Engine-Vergleich pro DB-Partie | `database_batch_analyzer_tests`, `board_tests` |
| **Phase 5 – Professionalisierung & Performance** | `duplicate_detector`, manuelle Bereinigung, reale Benchmark-Messungen (`pgn_import_benchmark`, `database_search_benchmark`) | Duplikat-Tests + dokumentierte reale Messwerte |
| **Phase 6 – Integration & Abnahme** | Vollständige Regression (`56+` CTest-Suiten), vollständige SCID-Vergleichsmatrix | Komplett-Build, CTest, Paketierung |

---

## 4. Laufende SCID-Vergleichsmatrix (Status)

| SCID-Funktion | Status in ZelyraChess |
|---|---|
| Mehrere Datenbanken öffnen/verwalten (`DatabaseCollection`, Registry) | **Vorhanden** (erweitert in Phase 1) |
| PGN-Import/Export (Varianten, Kommentare, NAGs, FEN, Resume) | **Vorhanden** (Verzeichnis-Import in Phase 1) |
| Datenbanken zusammenführen, Partien kopieren/verschieben, Papierkorb | **In Umsetzung (Phase 1)** |
| Mehrdimensionale Partiensuche (AND/OR/AND-NOT, Multi-DB) | **Vorhanden** (erweitert in Phase 2) |
| Positions- & Materialsuche (`game_positions`) | **Vorhanden** (Bauernstruktur/Relaxed-Modi in Phase 2) |
| Interaktiver Eröffnungsbaum & Repertoire | **Vorhanden** (Live-Kopplung & Statistiken in Phase 3) |
| Zentrales Spielerlexikon & Alias-Merge | **Geplant (Phase 3)** |
| UCI-Multi-Engine-Analyse, Live +5/−5 Graph, Variantenbaum | **Vorhanden & erweitert** (DB-Analyse-Reload in Phase 4) |
| Intelligente Duplikat- & Datenbereinigung | **Geplant (Phase 5)** |
