# Datenbank-Benchmarks

## Messregeln

Jede veröffentlichte Messung nennt CPU/RAM, Datenträger, OS/Kernel, Compiler, Buildtyp, DB-/Engine-Version, Datensatzversion/Lizenz, Fixture-Hash und Kommando. Zeitmessungen mindestens fünfmal wiederholen und Median angeben; p95 erst bei ausreichender Stichprobe. Kalt- und Warmcache trennen. Import und Indexbau getrennt messen. RSS aus `/proc/<pid>/status` oder einer isolierten Peak-Messung erfassen; Differenz eines bereits gesetzten `ru_maxrss`-Werts ist kein gültiger Verbrauchsnachweis.

## Zielgrößen

100.000, 1 Million, 10 Millionen und später 100 Millionen valide, nicht künstlich duplizierte Partien. Messen: Streamingimport, Indizes, Spielersuche, Metadatenfilter, Material-/Positionssuche, Eröffnungssuche, Analysezugriff, Backup/Restore, Datei-/RAM-Größe und Abbruch/Rollback.

## Aktueller Stand

Reproduzierbare Referenzhardware und erste Einzelmessungen des PGN-Imports stehen in [PERFORMANCE.md](../PERFORMANCE.md). Der dort dokumentierte 10M-Lauf und Wiederholungsmessungen sind/bleiben releasekritisch, bis Ergebnisse mit belastbarer Speicherstichprobe vorliegen. Position-/Metadatensuche für 100M ist nicht gemessen.

## Datenbankvergleich

Benchmarke dieselben Query-/Importworkloads auf SQLite, DuckDB plus relationalen Tabellen, Parquet-Scans mit DuckDB und gegebenenfalls einem experimentellen gepackten Moveformat. Keine Herstellerbenchmarks als Produktmessung übernehmen. Alle Prototypen müssen dasselbe PGN-Fixture und semantisch gleiche Treffer verwenden.
