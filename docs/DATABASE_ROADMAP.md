# Datenbank- und Paketroadmap

Diese Roadmap ergänzt `ROADMAP.md`; sie ersetzt keine dortigen Release-Gates. ZelyraChess 0.6.5 ist veröffentlicht. Der Release enthält den Paketmanager-Grundstock, aber keinen offiziellen Katalog und keine Erstanbieter-Datensätze; Issue #5 bleibt dafür offen. Explorative Datenbankbenchmarks bleiben dokumentiert; formale Hardware- und Performancekontrollen sind auf den Post-3.0-Abschnitt in `ROADMAP.md` verschoben.

## Phase A – Database Studio, 0.6.x

- 0.6.0–0.6.3: SQLite-Schema, Backups, Streaming-PGN-Import, Filter, Positions- und Materialsuche.
- 0.6.4: Mehrdatenbankkatalog, gespeicherte Filter, PGN-Export und fortsetzbare UCI-Batchanalyse; veröffentlicht als [v0.6.4](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.4). Import- und Suchmessungen sind explorativ in `PERFORMANCE.md` erfasst; breite Suchfilter verfehlten in einem Lauf das vorläufige p95-Ziel. Eine Aussage zum Leistungsstand folgt erst aus den Post-3.0-Hardwarekontrollen.
- 0.6.5 (Issue #5): veröffentlicht als [v0.6.5](https://github.com/sf1976/ZelyraChess/releases/tag/v0.6.5). Enthalten sind Datenquellenregister, offenes signiertes Paketmanifest, GUI-Katalog, abbrechbarer/verifizierter Download, Offlineinstallation und sichere Datenbankanlage. Implementiert: Manifest-/Quelllizenzprüfung, lesende `.zcp`-ZIP-Prüfung, abbrechbare Extraktion, PGN-Validierung und Import in SQLite, lokale Paketregistrierung, Datei-Menüworkflow und Store-Recovery auf Installations-/Listenaufruf. `package_store` bewahrt Versionen getrennt; eine neue Version wird erst nach atomarem Registry-Commit aktiv. Aktivierung prüft die DB-Integrität; Entfernen verwendet ein umkehrbares Umbenennen. Noch offen: Release-Schlüsselverwaltung und öffentlicher Erstanbieter-Katalog, echter Katalog-/Download-Ende-zu-Ende-Test, automatische Recovery direkt beim Programmstart sowie verteilbare Datenpakete. Nutzerdefinierte HTTPS-Kataloge, SHA-256-geprüfter Download und lokale Versionsverwaltung sind implementiert.

## Phase B – Eröffnungen und Endspiele, 0.7.x

ECO- und Transpositionsbehandlung, Opening Core, lokale Books, Repertoires und Syzygy bleiben eigene fachliche Module. Paketmanager liefert versionierte Eingabedaten, aber ist nicht in diese APIs gekoppelt. In 0.7.0 ist der erste Baustein begonnen: ein Qt-freier ECO-Katalog aus dem auf Commit `48a8c0e733facfdc9a3723fe882e51ec28014074` fixierten CC0-Lichess-Datensatz. Öffentliche Eröffnungsnamen werden lokal eingebettet; zur Laufzeit ist kein Netzwerk nötig.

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
