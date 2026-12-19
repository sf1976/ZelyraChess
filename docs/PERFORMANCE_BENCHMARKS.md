# Datenbank-Benchmarks

## Messregeln

Jede veröffentlichte Messung nennt CPU/RAM, Datenträger, OS/Kernel, Compiler, Buildtyp, DB-/Engine-Version, Datensatzversion/Lizenz, Fixture-Hash und Kommando. Zeitmessungen mindestens fünfmal wiederholen und Median angeben; p95 erst bei ausreichender Stichprobe. Kalt- und Warmcache trennen. Import und Indexbau getrennt messen. RSS aus `/proc/<pid>/status` oder einer isolierten Peak-Messung erfassen; Differenz eines bereits gesetzten `ru_maxrss`-Werts ist kein gültiger Verbrauchsnachweis.

## Zielgrößen

100.000, 1 Million, 10 Millionen und später 100 Millionen valide, nicht künstlich duplizierte Partien. Messen: Streamingimport, Indizes, Spielersuche, Metadatenfilter, Material-/Positionssuche, Eröffnungssuche, Analysezugriff, Backup/Restore, Datei-/RAM-Größe und Abbruch/Rollback.

## Aktueller Stand

Referenzhardware und explorative Import-/Suchmessungen stehen in [PERFORMANCE.md](../PERFORMANCE.md): 100k und 1M-Import sind jeweils fünfmal gelaufen; 10M einmal. Der Benchmark-interne RSS-Zuwachs ist unbrauchbar, weil der vorherige `ru_maxrss`-Höchstwert die Differenz verdeckt. Für 10M liegt eine separate VmRSS-Stichprobe vor, aber keine kontinuierliche Speicherprofilerfassung. Positions-/Metadatensuche bei höheren Größen, 100M und Datenbanken mit realen PGNs sind nicht kontrolliert gemessen. Die umfassende Hardwareprüfung und Verbesserungsrunde steht am Ende der Master-Roadmap nach 3.0; bis dahin keine Leistungszusagen aus diesen Messungen ableiten.

## Datenbankvergleich

Benchmarke dieselben Query-/Importworkloads auf SQLite, DuckDB plus relationalen Tabellen, Parquet-Scans mit DuckDB und gegebenenfalls einem experimentellen gepackten Moveformat. Keine Herstellerbenchmarks als Produktmessung übernehmen. Alle Prototypen müssen dasselbe PGN-Fixture und semantisch gleiche Treffer verwenden.
