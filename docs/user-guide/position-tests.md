# Stellungstests mit EPD und CSV

[English](#position-tests-with-epd-and-csv)

Öffne **Datei → Stellungstests…**. Über **EPD öffnen…** lädst du einen Stellungssatz. Mit **Brettstellung hinzufügen** übernimmst du die aktuelle Standardschachstellung als neue Zeile. Falls der Cursor in einer gültigen EPD-Zeile steht, öffnet **Ausgewählte Stellung öffnen** diese Stellung in einem neuen Partietab.

Pro Zeile stehen die ersten vier FEN-Felder für Brett, Zugrecht, Rochade und en passant. Optional folgen die Operationen `bm` für beste Züge, `am` für zu vermeidende Züge, `id` für die Kennung, `c0` für einen Kommentar, `hmvc` für den Halbzugzähler und `fmvn` für die Zugnummer. Züge unter `bm` und `am` stehen in SAN. Jede Operation endet mit einem Semikolon. Zeichenketten stehen in Anführungszeichen und können bis zu 255 druckbare ASCII-Zeichen enthalten. [EPD-Spezifikation](https://www.saremba.de/chessgml/standards/pgn/pgn-complete.htm#c16.2)

```text
rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - bm e4 d4; am a3; id "Starttest";
```

**EPD exportieren…** speichert den geprüften Stellungssatz. **Stellungstests als CSV exportieren…** schreibt die Spalten `id`, `fen`, `best_moves`, `avoid_moves` und `comment`. Zeichenketten, die Tabellenkalkulationen als Formel auswerten könnten, erhalten im CSV-Export ein führendes Apostroph. Ein Satz kann bis zu 1.000 Stellungen und insgesamt 1 MiB enthalten. Pro Zeile sind 4.096 Bytes und je Zugliste 64 Züge möglich. Die Dateiprüfung meldet unbekannte Operationen und fehlerhafte Zeilen.

# Position tests with EPD and CSV

Open **File → Position tests…**. Use **Open EPD…** to load a position suite. **Add board position** appends the current standard-chess position. Place the cursor on a valid EPD line and choose **Show selected position** to open that position in a new game tab.

Each line starts with the four FEN fields for the board, side to move, castling rights, and en passant. Optional operations are `bm` for best moves, `am` for moves to avoid, `id` for an identifier, `c0` for a comment, `hmvc` for the half-move clock, and `fmvn` for the full-move number. The `bm` and `am` lists use SAN. End each operation with a semicolon. String operands go in double quotes and can contain up to 255 printable ASCII characters. [EPD specification](https://www.saremba.de/chessgml/standards/pgn/pgn-complete.htm#c16.2)

**Export EPD…** saves the validated suite. **Export tests as CSV…** writes `id`, `fen`, `best_moves`, `avoid_moves`, and `comment`. Strings that spreadsheet software could interpret as formulas are prefixed with an apostrophe in CSV. A suite can contain up to 1,000 positions and 1 MiB in total, with up to 4,096 bytes per line and 64 moves per move list. Validation reports unsupported operations and invalid lines.
