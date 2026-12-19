# ADR 0038: Qt-freier Polyglot-Book-Kern

- Status: accepted
- Datum: 2026-12-19
- Arbeitspaket: ZC-0.7.1

## Kontext

ZelyraChess benötigt Polyglot-Kompatibilität für verbreitete Eröffnungsbücher und einen testbaren Kern für Häufigkeits-/Ergebnisstatistiken. Das bestehende Opening-Modul ist Qt-frei. Polyglot-Dateien enthalten binäre Eingaben externer Herkunft und dürfen deshalb nicht ohne Größen-, Struktur- und Zugprüfung verarbeitet werden.

## Entscheidung

- Hashing, Binärformat, Zugcodierung, Legalitätsfilter und Eröffnungsstatistiken liegen in `zelyrachess_opening` ohne Qt-Abhängigkeit.
- Die Standard-Polyglot-Darstellung wird unterstützt: 16-Byte-Datensätze, Big Endian, Schlüssel-sortiert. Laden begrenzt die Datei auf 512 MiB und prüft Datensatzlänge, Schlüsselordnung sowie Zugbitfelder. Zugkandidaten werden gegen die legalen Züge der Position geprüft.
- Schreiben sortiert Datensätze stabil und ersetzt das Ziel über eine privat angelegte, zufällig benannte temporäre Datei atomar. Die API schreibt unverändert angegebene Gewichte und Lernfelder; sie erfindet keine Erfolgsbewertung.
- Das standardisierte 781-Werte-Zobrist-Set wird als Zahlentabelle eingebunden. Algorithmus und Testvektoren folgen der veröffentlichten Polyglot-Formatbeschreibung. Es wurde kein Polyglot-Programmcode übernommen. Herkunft und Prüfbasis sind in `docs/opening/POLYGLOT.md` festgehalten.
- Standard-Polyglot kann Chess960-Rochaderechte nicht eindeutig darstellen. Die API weist Chess960 zurück, statt Hashkollisionen als Kompatibilität auszugeben.
- Der OpeningTree aggregiert nur legale Übergänge. Ergebniswerte werden an jedem Knoten aus Sicht der Seite am Zug dargestellt; unbekannte Resultate bleiben zählbar, werden aber aus der Score-Prozentbasis ausgeschlossen.

## Folgen

Der Kern kann als Grundlage für eine Buchauswahl, Eröffnungsbaum-Ansicht und PGN-Datenbankstatistiken dienen, ohne GUI oder Netzwerk in Tests zu benötigen. Noch nicht enthalten sind GUI-Integration, Massenimport-Indexierung, Chess960-Book-Erweiterung und echte Datenpakete. Polyglot-Hashes sind nicht mit ZelyraChess-internen Positionsschlüsseln austauschbar.

## Quellen

- [Polyglot book format specification](https://github.com/ulthiel/polyglot/blob/master/book_format.html) – Datenlayout, Hashregeln, Zugcodierung, Referenzvektoren und Erklärung der Chess960-Grenze.
