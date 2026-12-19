# Polyglot-Eröffnungsbücher

ZelyraChess unterstützt in `zelyrachess_opening` das Standardformat für Polyglot-Bücher. Die Daten sind pro Eintrag 16 Byte lang und enthalten Schlüssel (`uint64`), Zug (`uint16`), Gewicht (`uint16`) und Lernfeld (`uint32`), jeweils Big Endian. Einträge sind aufsteigend nach Hashschlüssel sortiert.

## Hash

Der Positionsschlüssel ist das XOR aus Figurenfeldern, Rochaderechten, einem relevanten En-passant-Dateifeld und dem Zugrecht. Es werden nur angrenzende Bauern für die Polyglot-En-passant-Komponente berücksichtigt; ein FEN-En-passantfeld allein ändert den Hash daher nicht. Die 781 standardisierten Zahlenwerte liegen in `src/opening/polyglot_random.h`.

Implementierte externe Referenzvektoren:

| Stellung | Hash |
|---|---|
| Startposition | `463b96181691fc9c` |
| nach 1. e4 | `823c9b50fd114196` |
| nach 1. e4 d5 | `0756b94461c50fb0` |

Quelle für Layout, Hashdefinition, Zugcodierung, Testvektoren und Grenzen: [Polyglot book format](https://github.com/ulthiel/polyglot/blob/master/book_format.html). Die dort beschriebene Form erlaubt die unabhängige Implementierung des Algorithmus und bezeichnet ihr Beispielprogramm ausdrücklich als Public Domain. ZelyraChess übernimmt keinen Polyglot-Programmcode; die numerische Zobrist-Tabelle ist ausschließlich zur Formatkompatibilität eingebunden. Die Polyglot-Software selbst ist GPL und ist keine Abhängigkeit dieses Projekts.

## Zugcodierung

Die Zugbits enthalten Zielfeld, Startfeld und optionale Umwandlung. Rochaden werden im Buch als Königszug zum zugehörigen Turmfeld codiert. ZelyraChess bietet `PolyglotBook::encodeMove()` für legale Standardzüge und `legalMoves()` für das Dekodieren von Buchkandidaten. Nicht-legale oder nicht codierbare Züge werden nicht ausgegeben.

## Sicherheit und Grenzen

- Eingabedateien sind auf 512 MiB begrenzt und müssen aus vollständigen, nach Schlüssel sortierten Datensätzen bestehen.
- Schreiben nutzt eine privat erzeugte temporäre Datei mit atomarem Namensschutz und ersetzt das Ziel per atomarem Rename. Ein vorab platzierter Symlink mit vorhersehbarem `.tmp`-Namen wird nicht geöffnet.
- Standard-Polyglot ist für Standard-Schach implementiert. Chess960 wird zurückgewiesen, weil das ursprüngliche Rochaderechte-Hashing unterschiedliche Rochadetürme nicht eindeutig abbildet.
- Buchgewichte sind quellenabhängige Qualitäts-/Auswahlwerte und keine Partieanzahl oder Gewinnwahrscheinlichkeit.
- Die Schreib-API speichert die übergebenen Werte und sortiert nach Schlüssel. Sie führt keine PGN-Auswertung oder Gewichtsschätzung durch.
- Das Laden und Hashen sind Kernfunktionen; eine Spiel-Dialogauswahl und eine grafische Eröffnungsbaumansicht sind noch nicht integriert.
