# Datenbank- und Paketroadmap

Diese Roadmap ergänzt `ROADMAP.md`; sie ersetzt keine dortigen Release-Gates. Aktuell veröffentlichter Stand ist 0.6.3. ZC-0.6.4 bleibt bis zu seinen Datenbankbenchmarks und weiteren Gate-Kriterien unveröffentlicht.

## Phase A – Database Studio, 0.6.x

- 0.6.0–0.6.3: SQLite-Schema, Backups, Streaming-PGN-Import, Filter, Positions- und Materialsuche.
- 0.6.4: Mehrdatenbankkatalog, gespeicherte Filter, PGN-Export und fortsetzbare UCI-Batchanalyse; 100k/1M-Import je fünfmal und 10M einmal gemessen. Suchbenchmark bei 100k/1M mit je 30 Abfragen ergänzt; breite Trefferfilter verfehlen das vorläufige p95-Ziel von 500 ms. Stockfish-Neustarttest lokal und in GitHub Actions Run `50143485751` bestanden. Gate bleibt wegen breiter Suchlatenzen, kontrollierter Wiederholungen, 10M-Messungen und vollständiger Speicherprofilierung offen. Messwerte: `PERFORMANCE.md`.
- 0.6.5 (Issue #5): Datenquellenregister, offenes signiertes Paketmanifest, GUI-Katalog, abbrechbarer/verifizierter Download, Offlineinstallation und sichere Datenbankanlage.

## Phase B – Eröffnungen und Endspiele, 0.7.x

ECO- und Transpositionsbehandlung, Opening Core, lokale Books, Repertoires und Syzygy bleiben eigene fachliche Module. Paketmanager liefert versionierte Eingabedaten, aber ist nicht in diese APIs gekoppelt.

## Phase C – Datenpipeline und Katalog

- Zuerst kleine CC0-Pakete und offiziell dokumentierte Upstream-Daten.
- Paketfamilien als Größen-/Qualitätsziele: `chess-starter` 100k, `chess-standard` 1M, `chess-elite`, `chess-mega` >=10M, `chess-master`, `chess-history`, `chess-openings`, `chess-tactics`, `chess-annotated`, `chess-endgames`, `chess-correspondence`.
- Kein Paket wird veröffentlicht, bevor Rechte, Provenienz, Qualitätsfilter und nichtduplizierte Zählung überprüft sind.
- `chess-annotated` benötigt explizite Engineprovenienz; es darf nicht suggerieren, dass die Annotation Teil der Originaldaten war.

## Phase D – Skalierung und Technikvergleich

Vergleiche SQLite, DuckDB, Parquet-Pakete und ein mögliches kompaktes Schachformat bei denselben Partien und Query-Suites. Teste 100k/1M/10M/100M und dokumentiere Import, Index, Filter, Position, Eröffnung, Datenbankgröße und RSS. SQLite bleibt bestehen, bis ein reproduzierbarer Vergleich eine konkrete Alternative rechtfertigt.

## Release-Gates für Datenpakete

- Datenlizenz unabhängig von Anwendung und Downloader belegt.
- Rohquellenhash, Filter, Parser-/Pipelineversion und Abrufdatum vorhanden.
- Manifest signiert, Payload-Hashes geprüft, Parserlimits und Archiveingaben getestet.
- Reimport idempotent oder in neuer Version isoliert; kein stiller Datenverlust.
- Offlineinstallation, Abbruch, Wiederaufnahme und Rollback getestet.
- Paketgröße und Partienzahl entsprechen dem Manifest; Duplikate zählen nicht mehrfach.
