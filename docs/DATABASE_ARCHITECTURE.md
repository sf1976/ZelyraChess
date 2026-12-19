# Datenbankarchitektur

## Ist-Zustand

Der Datenbankkern ist Qt-frei und verwendet SQLite 3.35 oder neuer. Schema und Migrationen sind versioniert; Zugriffe nutzen Prepared Statements und Transaktionen. 0.6.4 ergänzt mehrere lokale Datenbanken, gespeicherte Filter, PGN-Export, Positionssuche sowie persistierte Engine-Analysen. Der in Arbeit befindliche 0.6.5-Zweig importiert verifizierte PGN-Pakete in eine neue SQLite-Datei und registriert Versionen in einem separaten, atomar ersetzten JSON-Index. Lange Import-, Planungs- und Analyseaufträge laufen außerhalb des GUI-Threads.

Wichtige Tabellen sind `games`, `players`, `events`, `game_positions`, `saved_game_filters` und `game_analysis`. Positionssuche verwendet einen Hash als Kandidatenindex und prüft danach einen vollständigen kanonischen Stellungsschlüssel. Engine-Ergebnisse speichern Score-Typ, Weißperspektive, FEN, PV und Provenienz.

Große Suchergebnisse werden seitenweise materialisiert: zuerst werden passende Partie-IDs in stabiler Reihenfolge paginiert, danach werden Spielerdaten und Ereignisdetails nur für diese Seite geladen. Dies nutzt SQLite `AS MATERIALIZED` (ab SQLite 3.35). Der Leistungsgewinn ist noch nicht durch einen kontrollierten A/B-Benchmark belegt; siehe `PERFORMANCE.md`.

## Zielbild

- SQLite bleibt zunächst die transaktionale lokale Arbeitsdatenbank für Partie- und Benutzeränderungen.
- Import und Indexierung bleiben streamingfähig und abbrechbar; Updates werden transaktional und wiederaufnehmbar.
- Paketarchive werden in privates Staging entpackt und in eine neue SQLite-Datenbank importiert. Verifizierte Paketdatei, Manifest und Lizenztext bleiben je installierter Version erhalten; die Registry verweist auf aktive und rückrollbare Versionen.
- Für großvolumige analytische Scans werden DuckDB und Parquet als mögliche getrennte Lese-/Analyseebene untersucht. Sie ersetzen SQLite nicht, bevor Vergleichsbenchmarks konkrete Vorteile für reale ZelyraChess-Abfragen zeigen.
- Ein spezialisiertes binäres Partienformat wird nur mit dokumentiertem Interoperabilitätsgewinn, Versionsschema, Upgradeweg und PGN-Roundtrip eingeführt.

## Technologievergleich

| Technologie | Lizenz/Status | Erwartete Stärke | Zu messende Risiken |
|---|---|---|---|
| SQLite | Public Domain, bereits integriert | transaktionale Einzeldateien, schnelle indizierte Lookups, einfache Backups | Schreibkonkurrenz, Index-/Dateigröße, Milliarden-Zeilen-Import |
| DuckDB | MIT, noch nicht integriert | analytische Scans und Aggregationen, Parquet-Verarbeitung | Update-/Transaktionsmuster, Paketgröße, parallele Writer, Integration |
| Parquet | offenes Spaltenformat | komprimierte, scanorientierte Paket-/Archivdaten | Positions-/Partiepunkt-Lookups, Mutationen, externer Index nötig |
| Eigenes Binärformat | noch keine Entscheidung | kompakte Züge und gezielte Schachindizes | Interoperabilität, Migrationen, Korruption, Wartungskosten |

SQLite ist Public Domain; DuckDB wird unter MIT entwickelt. Diese Lizenzfakten begründen keine Leistungsentscheidung. Quellen: [SQLite Copyright](https://www.sqlite.org/copyright.html), [DuckDB FAQ](https://duckdb.org/faq).

## Benchmark-Gate für Architekturänderungen

Vergleiche bei identischem Datensatz und gleicher Hardware 100k, 1M, 10M und später 100M Partien. Messe Import, Indexaufbau, Positions-/Metadaten-/Eröffnungssuche, Datenbankgröße, residenten Speicher, Backup/Restore und Abbruch/Wiederaufnahme. Veröffentliche Rohdaten und Skripte in `docs/PERFORMANCE_BENCHMARKS.md`. Keine Architekturänderung nur aufgrund veröffentlichter Hersteller-Benchmarks.

## Integritätsregeln

- Primärdaten und Indizes werden gemeinsam transaktional aktualisiert oder nach Abbruch reproduzierbar neu aufgebaut.
- Externe Paketinstallation schreibt in Staging und wird erst nach kompletter Prüfung atomar als installiert markiert.
- Hashes dienen zur Kandidatensuche; Gleichheit wird bei Kollisionsrisiko anhand des vollständigen Schlüssels geprüft.
- Datenbankmigrationen sichern vor Änderungen und rollen bei Fehlern zurück.
