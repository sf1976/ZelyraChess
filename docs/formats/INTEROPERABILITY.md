# Offene Austauschformate & Interoperabilität (Roadmap 2.8.3)

Stand: 22. Dezember 2026 · Release: **v2.8.0**

## 1. Stabilisierte Austauschformate

| Format / Schema | Version | Einsatzzweck | Integrität / Validierung |
|---|---|---|---|
| **PGN** (Seven Tag Roster + Varianten + Kommentare + NAGs) | Standard + Chess960 (`SetUp`/`FEN`) | Partieimport/-export, Live-Broadcast, Datenbanktausch | Vollständige Schachkern-Legalitätsprüfung je Halbzug; UTF-8-Prüfung; Größenlimit |
| **EPD** | `epd/1.0` | Stellungstests, Stellungs- & Mustersuche-Export | FEN-Validierung, legale SAN-Operationen (`bm`, `am`, `pv`, `id`, `ce`) |
| **JSON Game Report** | `zelyrachess-game-report/v1` | Einzelpartie-Analysebericht | Schema-Kennung, Provenienz (Version, UTC-Zeitstempel, Engine), Züge, Notizen |
| **JSON Unified Report** | `zelyra-report/v1` | Datenbank-, Statistik- & Lern-Analyseberichte | Schema-Kennung, Stichprobengröße, Unsicherheitshinweis, begründete Empfehlungen |
| **CSV (RFC 4180)** | `csv/rfc4180` | Tabellenkalkulation, Turnier- & Berichtsexport | Vollständiges Quoting & Escaping (`""`) für Kommata, Anführungszeichen & Zeilenumbrüche |
| **Plugin-RPC** | `zelyra-plugin/v1` | Prozessisolierte Daten-/Export-Adapter | Pflicht-SPDX-Lizenz, Capability-Allowlist, 256-KiB-Limit |
| **Netzwerk-Worker** | `zelyra-worker/v1` | Verteilte mTLS-Analysejobs | SHA-256-Pinning, Befehls-Allowlist, 64-KiB-Limit |
| **Datenpaket-Manifest** | `package-catalog-v1` | Signierte Offline-/Online-Datenpakete | SHA-256-Prüfsummen, vertrauenswürdige Publisher-Schlüssel, Lizenzmetadaten |

## 2. Geprüfte Fremdprogramm-Interoperabilität (`phase_2_8_tests`)

Automatisierte Roundtrip-Fixtures in `tests/integration/phase_2_8_tests.cpp` prüfen:
- **Lichess-PGN:** `[%eval ...]`, `[%clk ...]`, benutzerdefinierte Tags (`LichessURL`, `Termination`, `UTCDate`, `UTCTime`) bleiben beim Parse→Format-Roundtrip erhalten.
- **Scid vs. PC / ChessBase-PGN:** Grafische Brettannotationen (`[%cal ...]`, `[%csl ...]`), NAG-Bewertungen (`$1`–`$6`), verschachtelte Varianten (RAV) und Kommentare bleiben verlustfrei erhalten.
- **Chess960 / Fischer Random PGN:** `[Variant "Chess960"]`, `[SetUp "1"]` und X-FEN/Shredder-FEN-Rochaden überstehen den Roundtrip deterministisch.
- **EPD:** Mehrzeilige EPD-Dateien mit `bm`, `id` und `ce` bestehen Parse→Format→Parse ohne Verlust.
- **CSV:** Sonderzeichen (Kommata, doppelte Anführungszeichen, Umlaute) werden streng nach RFC 4180 maskiert.

## 3. Versionierungs- & Fehlerregeln
- Unbekannte oder inkompatible Hauptversionen von JSON-Schemata werden deterministisch abgewiesen.
- Fehlerhafte PGN-Datensätze werden protokolliert und niemals stillschweigend korrumpiert; Reparaturprozesse erzeugen vor jeder Änderung ein unverändertes SQLite-Backup (`repairAndReindexDatabase`).
