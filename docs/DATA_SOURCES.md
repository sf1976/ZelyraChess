# Datenquellenregister

Prüfdatum dieses Registers: **2026-12-19**. Eintrag im Register ist keine automatische Freigabe beliebiger daraus abgeleiteter Sammlungen. Für jedes Paket werden URL, Abrufdatum, Version/Zeitraum, Filter, Datei-Hash, Datenlizenz und Lizenztext gespeichert.

| Quelle | Inhalt | Offiziell dokumentierte Lizenz | Verwendungsstatus |
|---|---|---|---|
| [Lichess Open Database](https://database.lichess.org/) | Rated Games, Varianten, Puzzles, Evaluierungen | Offizielle Seite erklärt ihre Datenbankexporte als CC0 und erlaubt Download, Änderung und Weiterverteilung | CC0-Weiterverteilung auf offizieller Lichess-Datenbankseite erneut geprüft (2026-12-19); noch kein konkreter Export mit gepinnter Version/Hash als Paket freigegeben |
| [Lichess Broadcasts](https://database.lichess.org/) | übertragene Turnierpartien | CC BY-SA 4.0, ausdrücklich für Broadcast-Daten genannt | Nur in getrennten Paketen mit Attribution, Lizenzhinweis und ShareAlike-Bedingungen |
| [lichess-org/chess-openings](https://github.com/lichess-org/chess-openings) | ECO-Eröffnungsnamen und Zugfolgen | Repository erklärt Faktensammlung gemeinfrei; soweit Schutz besteht, CC0 | CC0-1.0 geprüft und Upstream auf Commit `48a8c0e733facfdc9a3723fe882e51ec28014074` gepinnt (Abruf 2026-12-19); die fünf TSV-Dateien und der CC0-Text liegen mit SHA-256-Werten in `resources/openings/lichess/manifest.json` |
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

Quellen: [Lichess Open Database](https://database.lichess.org/), [Lichess Openings README](https://github.com/lichess-org/chess-openings/blob/master/README.md).

Die Quellenangaben wurden am 2026-12-19 auf den offiziellen Seiten geprüft. Die Lichess-Datenbankseite weist für ihre Datenbankexporte allgemein CC0 aus, benennt Broadcasts jedoch gesondert mit CC BY-SA 4.0; dieser Unterschied muss im Paketmanifest erhalten bleiben. Die vendorte Öffnungsdaten sind unverändert und auf Commit `48a8c0e733facfdc9a3723fe882e51ec28014074` festgelegt. Vor jedem Datenpaket-Release sind konkreter Download, Upstream-Version/Commit und SHA-256 erneut zu erfassen.
