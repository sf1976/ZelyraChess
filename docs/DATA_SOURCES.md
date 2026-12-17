# Datenquellenregister

Prüfdatum dieses Registers: **2026-12-17**. Eintrag im Register ist keine automatische Freigabe beliebiger daraus abgeleiteter Sammlungen. Für jedes Paket werden URL, Abrufdatum, Version/Zeitraum, Filter, Datei-Hash, Datenlizenz und Lizenztext gespeichert.

| Quelle | Inhalt | Offiziell dokumentierte Lizenz | Verwendungsstatus |
|---|---|---|---|
| [Lichess Open Database](https://database.lichess.org/) | Rated Games, Varianten, Puzzles, Evaluierungen | Offizielle Seite erklärt ihre Datenbankexporte als CC0 und erlaubt Download, Änderung und Weiterverteilung | Quelle grundsätzlich für Prüfung geeignet; noch kein konkreter Export mit gepinnter Version/Hash als Paket freigegeben |
| [Lichess Broadcasts](https://database.lichess.org/) | übertragene Turnierpartien | CC BY-SA 4.0, ausdrücklich für Broadcast-Daten genannt | Nur in getrennten Paketen mit Attribution, Lizenzhinweis und ShareAlike-Bedingungen |
| [lichess-org/chess-openings](https://github.com/lichess-org/chess-openings) | ECO-Eröffnungsnamen und Zugfolgen | Repository erklärt Faktensammlung gemeinfrei; soweit Schutz besteht, CC0 | Quelle grundsätzlich für Prüfung geeignet; Commit-SHA und Datei-Hash müssen vor Paketbau gepinnt werden |
| Eigenes ZelyraChess-Paket | neu erzeugte/kuratierte eigene Daten | Ziel: CC0 1.0 | Noch zu erstellen; Herkunft jeder enthaltenen Komponente dokumentieren |

Quellcode-Repository und darin enthaltene Daten können verschiedene Lizenzen haben. Die Lizenz eines Exportprogramms wird nie als Lizenz seiner Ausgabedatei übernommen. Nicht verifizierte Meister-, Buch-, Turnier- oder Fernschachdaten bleiben ausgeschlossen.

## Aktualisierungsprozess

1. Offizielle Lizenz- und Downloadseite erneut prüfen.
2. Abrufdatum, Lizenztext bzw. Lizenz-URL und Upstream-Version erfassen.
3. Rohdatei unverändert mit SHA-256 archivieren und in Staging verarbeiten.
4. Vor öffentlicher Veröffentlichung die konkreten Daten, Filter und abgeleiteten Dateien prüfen.
5. Manifest signieren und den Prüfbericht versionieren.

Quellen: [Lichess Open Database](https://database.lichess.org/), [Lichess Openings README](https://github.com/lichess-org/chess-openings/blob/master/README.md).

Die Quellenangaben wurden am 2026-12-17 auf den offiziellen Seiten geprüft. Die Lichess-Datenbankseite weist für ihre Datenbankexporte allgemein CC0 aus, benennt Broadcasts jedoch gesondert mit CC BY-SA 4.0; dieser Unterschied muss im Paketmanifest erhalten bleiben. Das Quellenregister ist derzeit eine gepflegte Dokumentation, noch kein implementierter Lizenzvalidator. Vor jedem Paket-Release sind konkreter Download, Upstream-Version/Commit und SHA-256 erneut zu erfassen.
