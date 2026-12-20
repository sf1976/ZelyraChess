# Lokale Datenbibliothek

Öffne **Datenbank → Lokale Datenbibliothek…**. Die Auswahl zeigt den Bibliotheksordner an. Unter Linux liegt er standardmäßig in `~/.local/share/ZelyraChess/library`. Bei gesetztem `XDG_DATA_HOME` verwendet ZelyraChess diesen Datenpfad. Die Dateien werden beim Öffnen der Liste nur nach Typ und Größe erfasst.

| Unterordner | Dateien | Aktion |
| --- | --- | --- |
| `openings` | Polyglot-Bücher (`.bin`) | Das gewählte Buch in der Eröffnungsanalyse öffnen |
| `tablebases` | Ein Ordner pro Syzygy-Satz mit `.rtbw` und bei Bedarf `.rtbz` | Den Satz für lokale Endspielabfragen aktivieren |
| `games` | ZelyraChess-Datenbanken (`.sqlite`, `.db`) | Die gewählte Datenbank in der Sammlung aktivieren |
| `games` | Entpackte Partiensammlungen (`.pgn`) | Eine SQLite-Datenbank aus einer Stichprobe oder der ganzen Datei erzeugen |

Beim PGN-Import liest ZelyraChess standardmäßig bis zu 25.000 Ausgangspartien. Die Angabe `0` verarbeitet die ganze Datei. Der Import läuft im Hintergrund. Nach einem Abbruch bleiben abgeschlossene Blöcke erhalten. Erneutes Importieren in die gleiche Stichprobendatenbank erkennt bereits gespeicherte Partien. Die erzeugte Datenbank enthält auch Stellungsindizes und benötigt zusätzlichen Speicher.

Mit **Datenbank → Stellungsindex aktualisieren…** werden fehlende Indexeinträge der gewählten Datenbank im Hintergrund nachgeführt. Das schreibende Öffnen älterer ZelyraChess-Datenbanken aktualisiert das Schema auf v5. Für v5-Datenbanken ist eine Anwendungsversion mit v5-Unterstützung erforderlich.

Lichess veröffentlicht gewertete Standardpartien und den Katalog benannter Eröffnungen unter CC0. Der Autor des Syzygy-Generators erlaubt die Weitergabe der erzeugten Tablebases. Diese Quellen sind öffentlich abrufbar. Ein Zugriffstoken dient den separaten Lichess-Abfragen im Eröffnungsberater. [Partiedaten](https://database.lichess.org/) · [Eröffnungskatalog](https://github.com/lichess-org/chess-openings) · [Syzygy-Nutzungsbedingungen](https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use)
