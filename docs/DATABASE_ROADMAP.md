# Datenbank- und Paketroadmap

## Ausbau 1.3–3.0: Database Studio

Dieser Abschnitt konkretisiert die Datenbankziele aus `ROADMAP.md` und ersetzt weder den verifizierten Implementierungsstatus noch bestehende Release-Gates. Die verifizierte Vergleichsbasis ist `../COMPETITIVE_MATRIX.md`.

### Architekturgrenzen

- SQLite bleibt Standard für lokale Offline-Datenbanken. SQL-Schemata, Indizes und jede Änderung daran sind versionierte, nachvollziehbare SQL-Dateien. Keine ORM-Migrationen.
- Fachliche Abfragen gehen über typisierte Repository-/Query-Schnittstellen. Suchbedingungen werden als AST/Parameter modelliert und mit gebundenen SQL-Parametern ausgeführt.
- Gemeinsame C++-Schachkernfunktionen erzeugen kanonische Positionen/Materialsignaturen. Hashes dienen der Kandidatenreduktion. Treffer werden bei Kollisionsrisiko gegen die kanonische Stellung geprüft.
- Ein Schreibpfad pro Datenbank, begrenzte parallele Leser, explizite Transaktionen. Import, Indexierung und Analyse sind abbrechbare Jobs außerhalb des GUI-Threads.
- Analyse und automatisch erzeugte Kommentare bleiben Provenienzdatensätze neben der Partie. Fremd-PGN und Nutzerkommentare werden nicht unbemerkt überschrieben.
- Datenbankaktionen, die Daten verwerfen oder neu ordnen, zeigen Vorschau, Ziel und Sicherungsstatus. Zusammenführung/Korrektur verwendet Protokoll oder erzeugt eine getrennte Ausgabe.

### Geplante Teilversionen und Abhängigkeiten

| Stufe | Ergebnis | Abhängigkeit / Abnahme |
|---|---|---|
| 1.3.0–1.3.2 | Mehrdatenbankbrowser, sichere Lifecycle-Aktionen, Streaming-PGN | bestehende Repository-/Schema-Grundlage; Upgrade, Backup/Restore, Importfehler und Abbruch prüfen |
| 1.3.3–1.3.6 | Header-/Positions-/Material-/Zugfolgensuche, gespeicherte Filter, Ergebnisexport | Indexsemantik dokumentieren; Treffer gegen PGN-Referenzfixtures vergleichen |
| 1.3.7–1.3.9 | Vergleichsvorschau, Herkunft/Lizenz, optionale Onlineimports | zunächst keine stille Merge-Aktion; aktuelle API-/Rechteprüfung separat |
| 1.4.x | Partie-/Variantenvergleich, Analyseprovenienz, Eröffnungsstatistik | Editor-/Variantenmodell und Analyse-Cache; Nutzertext getrennt von Enginebefund |
| 1.6.x | persistente Batchanalyse und Analysejobs | Ressourcenmanager, Engineprovenienz, idempotenter Wiederanlauf |
| 2.0.x | verbindliche Scid-vs.-PC-Kernworkflows und Vergleichsgates | konkrete Builds, identische Fixtures, dokumentierte Bediensequenzen |
| 2.1.x | große Positions-/Struktur-/Mustersuche | signierte Indizes als Kandidatenfilter, exakte Verifikation, dokumentierte Heuristik |
| 2.2.x | Identitäten, Dubletten, Reparatur und Datenpflege | Korrekturvorschau, Quellenbewahrung, reversible Transaktion/Backup |
| 2.3–2.5 | Spieler-/Gegneranalyse und Berichte | explizite Datenbasis, Stichprobe, Aktualität und Unsicherheit |
| 2.9–3.0 | Austausch, Audit und Plattformintegration | stabile Schemas, Fremdprogramm-Fixtures, vollständige Release-Gates |

### Index- und Formatentscheidungen, die offen bleiben

- FTS5 nur als optionale/erkannte SQLite-Fähigkeit einsetzen, falls Buildmatrix und Benchmark den Nutzen belegen. Ohne FTS5 muss eine dokumentierte, getestete Fallbacksuche funktionieren.
- R-Tree nur einsetzen, wenn ein konkreter räumlicher Datenfall existiert. Für Schachpositionen ist dies derzeit keine begründete Standardwahl.
- Position-/Material-/Bauernstrukturindizes müssen mit Versions-ID, Hashdefinition, Seitenrecht/Zugrecht und Regelvariantengrenzen dokumentiert werden. Indexe sind jederzeit reproduzierbar neu aufbaubar.
- DuckDB und Parquet bleiben optionale Analyse-/Austauschkandidaten. Sie ersetzen SQLite nicht ohne Messung derselben Query-Suite, Importpipeline, Speichergrenzen, Integritäts- und Upgradefälle.
- Scid/Scid-vs.-PC, Scid5 und Polyglot erhalten keine Kompatibilitätszusage, bevor Formatversion, Implementierungsrechte, Fixture-Sammlung und Roundtrip-Verhalten geprüft sind. Proprietäre ChessBase-Formate bleiben offen bis technische und rechtliche Machbarkeit belegt sind.

### Benchmark- und Release-Gates

Benchmarkdatensätze mit 100k, 1M und 10M Partien müssen vor 2.0 reproduzierbar sein. 50M/100M sind Skalierungsziele für spätere Prüfpunkte, kein derzeitiger Leistungsnachweis. Jeder Lauf hält CPU, RAM, Datenträger, Betriebssystem, Buildtyp, Cachezustand, Datenhash, Queryparameter, Wiederholungen und Median/p95 fest. Gemessen werden Import, Export, DB-Open, Header-/Position-/Material-/Patternsuche, Tree, Merge, Indexpflege, Batchanalyse, RSS und Dateigröße. Kalt- und Warmcache werden getrennt ausgewiesen.

Kein allgemeines Zeitlimit wird vor Messungen auf Referenzhardware versprochen. Ein Release-Gate erhält ein Ziel erst nach Baseline, Messstreuung und festgelegtem Workload. Für destruktive Operationen zählen außerdem Abbruchkonsistenz, Backup-Integrität, Upgradepfad und Wiederherstellung.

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
