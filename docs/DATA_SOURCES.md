# Datenquellenregister

Prüfdatum dieses Registers: **2026-12-20**. Eintrag im Register ist keine automatische Freigabe beliebiger daraus abgeleiteter Sammlungen. Für jedes Paket werden URL, Abrufdatum, Version/Zeitraum, Filter, Datei-Hash, Datenlizenz und Lizenztext gespeichert.

| Quelle | Inhalt | Offiziell dokumentierte Lizenz | Verwendungsstatus |
|---|---|---|---|
| [Lichess Open Database](https://database.lichess.org/) | Rated Games, Varianten, Puzzles, Evaluierungen | Offizielle Seite erklärt ihre Datenbankexporte als CC0 und erlaubt Download, Änderung und Weiterverteilung | CC0-Weiterverteilung auf offizieller Lichess-Datenbankseite erneut geprüft (2026-12-19); noch kein konkreter Export mit gepinnter Version/Hash als Paket freigegeben |
| [Lichess Broadcasts](https://database.lichess.org/) | übertragene Turnierpartien | CC BY-SA 4.0, ausdrücklich für Broadcast-Daten genannt | Nur in getrennten Paketen mit Attribution, Lizenzhinweis und ShareAlike-Bedingungen |
| [lichess-org/chess-openings](https://github.com/lichess-org/chess-openings) | ECO-Eröffnungsnamen und Zugfolgen | Repository erklärt Faktensammlung gemeinfrei; soweit Schutz besteht, CC0 | CC0-1.0 geprüft und Upstream auf Commit `48a8c0e733facfdc9a3723fe882e51ec28014074` gepinnt (Abruf 2026-12-19); die fünf TSV-Dateien und der CC0-Text liegen mit SHA-256-Werten in `resources/openings/lichess/manifest.json` |
| [Syzygy tablebase generator](https://github.com/syzygy1/tb) und [Lichess tablebase mirror](https://tablebase.lichess.ovh/tables/standard/) | WDL/DTZ-Dateien für Endspielstellungen | Generatorautor erklärt die von seinem Generator erzeugten Tablebase-Dateien für frei weiterverteilbar und unter anderem nach US-/EU-Recht gemeinfrei | 3–4-Figuren-Dateien aus den WDL-/DTZ-Verzeichnissen geladen (2026-12-20); 35 WDL und 35 DTZ Dateien, 4,346,080 Bytes insgesamt; URL, Dateigröße und SHA-256 pro Datei in `resources/tablebases/syzygy-3-4/manifest.json`. Die konkrete Datenfreigabe wird getrennt von GPL-Code geführt. |
| [Syzygy tablebase generator](https://github.com/syzygy1/tb) und [Lichess tablebase mirror](https://tablebase.lichess.ovh/tables/standard/) | optionale Standard-Schach-WDL/DTZ-Dateien bis fünf Figuren | Generatorautor erklärt die von seinem Generator erzeugten Tablebase-Dateien für frei weiterverteilbar und unter anderem nach US-/EU-Recht gemeinfrei | Für das optionale 1.2.1-Paket sind 110 WDL- und 110 DTZ-Dateien einzeln gepinnt; insgesamt 979,611,840 unkomprimierte Byte. URL, Bytezahl, Abrufdatum und SHA-256 pro Datei stehen in [`resources/tablebases/syzygy-5/source-manifest.json`](../resources/tablebases/syzygy-5/source-manifest.json). Das ZIP ist mit 979,637,822 Byte separat für den geplanten GitHub-Release-Assetpfad v1.2.1 gebaut; SHA-256 `6b2df8c5f1c243f44151b0f79206436697e147f65dfa851623b86e98e79f36c7`. Die Veröffentlichung ist noch offen. |
| Eigenes ZelyraChess-Paket | neu erzeugte/kuratierte eigene Daten | Ziel: CC0 1.0 | Noch zu erstellen; Herkunft jeder enthaltenen Komponente dokumentieren |

Quellcode-Repository und darin enthaltene Daten können verschiedene Lizenzen haben. Die Lizenz eines Exportprogramms wird nie als Lizenz seiner Ausgabedatei übernommen. Nicht verifizierte Meister-, Buch-, Turnier- oder Fernschachdaten bleiben ausgeschlossen.

## Maschinenlesbares Register

Die versionierten Einträge stehen in [`config/data-sources.json`](../config/data-sources.json). Der 0.6.5-Paketkern validiert das Register strukturell und prüft bei einem Manifest Quellen-ID, offizielles HTTPS-URL-Präfix und die exakte Daten-SPDX-Kennung. `approved` erlaubt die Weiterverarbeitungsprüfung; `conditional` und `blocked` werden bis zur Umsetzung der Bedingungen abgewiesen. Broadcasts sind deshalb zwar als CC BY-SA 4.0 dokumentiert, aber im Manifest-v1-Paketvalidator noch nicht freigegeben, weil Attribution- und ShareAlike-Pflichten noch nicht vollständig maschinenlesbar im Paketformat enthalten sind.

Das Register ersetzt keine erneute offizielle Lizenzprüfung eines konkreten Downloads. Geprüfte Datenquelle, konkrete Version, Filter und Payload-Hashes müssen weiterhin pro Datensatz erfasst werden.

## Aktualisierungsprozess

1. Offizielle Lizenz- und Downloadseite erneut prüfen.
2. Abrufdatum, Lizenztext bzw. Lizenz-URL und Upstream-Version erfassen.
3. Rohdatei unverändert mit SHA-256 archivieren und in Staging verarbeiten.
4. Vor öffentlicher Veröffentlichung die konkreten Daten, Filter und abgeleiteten Dateien prüfen.
5. Manifest signieren und den Prüfbericht versionieren.

Quellen: [Lichess Open Database](https://database.lichess.org/), [Lichess Openings README](https://github.com/lichess-org/chess-openings/blob/master/README.md), [Syzygy generator terms](https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use), [Lichess tablebase mirror](https://tablebase.lichess.ovh/tables/standard/).

Die Lichess-Datenbank- und Öffnungsquellen wurden am 2026-12-19 auf den offiziellen Seiten geprüft; die Syzygy-Weiterverteilungserklärung am 2026-12-20. Die Lichess-Datenbankseite weist für ihre Datenbankexporte allgemein CC0 aus, benennt Broadcasts jedoch gesondert mit CC BY-SA 4.0; dieser Unterschied muss im Paketmanifest erhalten bleiben. Die vendorten Öffnungsdaten sind unverändert und auf Commit `48a8c0e733facfdc9a3723fe882e51ec28014074` festgelegt. Vor jedem Datenpaket-Release sind konkreter Download, Upstream-Version/Commit und SHA-256 erneut zu erfassen.
