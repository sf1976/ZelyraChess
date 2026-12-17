# ADR 0021: Kanonischer Stellungsindex und Materialsuche

**Status:** accepted for 0.6.3. **Datum:** 2026-12-17.

## Kontext

PGN-Metadatenfilter finden keine Partie anhand einer enthaltenen Schachstellung. Ein Index muss unabhängig von Qt funktionieren, während des Imports transaktional mit den Partien gespeichert und für bereits vorhandene Datenbanken nachrüstbar sein. Ein Hash darf wegen möglicher Kollisionen nie allein als Positionsidentität gelten.

## Entscheidung

- `core/chess` erzeugt einen deterministischen 64-Bit-Zobrist-Kandidatenhash und daneben einen kanonischen Stellungsschlüssel. Der Schlüssel basiert auf der bestehenden Repetitionsidentität: Brett, Zugrecht, Rochaderechte und regelrelevantes en passant; Halbzug- und Zugnummern zählen nicht. Die Reihenfolge der Rochadezeichen wird normalisiert. Chess960 ist Teil der Identität.
- SQLite-Schema v3 speichert je Partie und unterschiedlichem Schlüssel Hash, kanonischen Schlüssel, Materialsignatur und ersten beobachteten Halbzug. Der Index enthält Startstellung, Hauptlinie und verschachtelte PGN-Varianten.
- Die Suche verwendet Hash und vollständigen kanonischen Schlüssel zusammen. Hashgleichheit ohne Schlüsselgleichheit wird verworfen. FEN wird vor dem Zugriff geparst und geprüft.
- Materialsignaturen enthalten je sechs schwarze und weiße Figurenanzahlen in fester, dokumentierter Reihenfolge. Exakte Suche und begrenzte Mindest-/Höchstzahlen verwenden gebundene Parameter; Ergebnisse werden pro Partie dedupliziert.
- Import und Indexeinträge gehören zu derselben Batch-Transaktion. Für bestehende Daten gibt es einen begrenzten, abbrechbaren Backfill in Batch-Transaktionen. Ein Abbruch rollt nur den aktiven Batch zurück; bereits bestätigte Batches bleiben erhalten und nicht indizierte Partien können erneut gefunden werden.
- Fehlerhaft geparste Altdaten werden gezählt und übersprungen; sie erhalten keinen Indexeintrag. Der Rebuild speichert keinen separaten dauerhaften Ablehnungsmarker.

## Folgen

- Datenbanken werden beim Öffnen transaktional von v2 auf v3 aktualisiert. Die Migration fügt eine neue Tabelle und zwei Indizes hinzu, ohne vorhandene Spiele zu verändern.
- Indexgröße wächst mit der Zahl unterschiedlicher Stellungen in Partien und Varianten. Die hier getesteten kleinen Fixtures belegen Korrektheit, nicht Datenbank-Latenz oder Speicherverbrauch im Millionenbereich.
- Material-Min/Max-Bedingungen vergleichen feste zweistellige Hex-Zählwerte aus der Materialsignatur. Die Signatur-Spalte hat einen Index; `substr`-Ranges können dennoch mehr Zeilen prüfen als ein spaltenweiser Figurenindex. Vor Nutzung für große Archive ist ein reproduzierbarer Benchmark erforderlich.
- Die Such-API ist Qt-frei; eine Datenbank-Browser-Oberfläche, positionelle Mustersyntax und Treffer-Highlighting sind nicht Teil dieses Pakets.
- Siehe [Schema v3](../../../database/schema.sql), [Migration 0003](../../../database/upgrades/0003_position_index.sql) und [Arbeitspaket ZC-0.6.3](../../development/issues/0.6.3.md).
