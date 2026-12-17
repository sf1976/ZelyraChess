# ADR 0020: Streaming-PGN-Import und kanonische Dublettenerkennung

**Status:** accepted for 0.6.1. **Datum:** 2026-12-17.

## Kontext

PGN-Archive können größer als der verfügbare Arbeitsspeicher sein. Der bestehende Schachnotation-Parser verarbeitet jeweils eine begrenzte Partie mit legalen Zügen, Kommentaren, NAGs und verschachtelten Varianten. Importierte Metadaten müssen ohne SQL-Interpolation gespeichert werden. Abbruch darf den aktuellen Batch verwerfen, aber bereits bestätigte Batches erhalten.

## Entscheidung

- Der Reader verarbeitet eine Eingabe zeilenweise und puffert höchstens die konfigurierte Partiegröße (maximal 8 MiB). Eine neue Tag-Zeile nach begonnenem Movetext schließt die vorherige Partie ab; Kommentare werden im Grenzdetektor berücksichtigt. Eine Partie muss explizit mit einem gültigen PGN-Ergebnis enden.
- Jede Partie wird einzeln durch `notation::parsePgn` validiert, dann mit sortierten Tags und kanonischem SAN über `formatPgn` serialisiert. Gespeichert wird diese kanonische Partie.
- OpenSSL EVP berechnet SHA-256 über den kanonischen PGN-Text. Der Hash dient nur als Indexkandidat: vor dem Duplikatverwerfen wird der komplette Inhalt verglichen. Bei verschiedenem Inhalt trotz gleichem Hash wird die Partie mit `source_sha256=NULL` erhalten und ein Kollisionsbericht erstellt. Ein späterer Import prüft solche Kollisionen zusätzlich gegen den exakten Inhalt.
- Spieler und Ereignisse werden in prepared statements nachgeschlagen und bei Bedarf angelegt. Schema v2 ergänzt nicht-eindeutige Indizes für Namens- und Ereignis-Lookups, damit bestehende v1-Daten ohne destruktive Bereinigung erhalten bleiben.
- Es wird höchstens `batchSize` Partien pro Transaktion verarbeitet. SQL-Fehler und Abbruch rollen ausschließlich den offenen Batch zurück; zuvor commitete Batches bleiben erhalten. Fehlerberichte sind begrenzt und zählen ausgelassene Einträge.
- Der Importer hängt direkt an `Database`; eine UI, Netzabhängigkeit oder Dateidialog ist nicht Teil dieses Pakets.

## Folgen

- OpenSSL 3 (`libcrypto`) wird als Build-Abhängigkeit ergänzt; Version 3 ist Apache-2.0 und GNU führt Apache-2.0 als GPLv3-kompatibel. Die konkrete Systembibliothek wird nicht mitgeliefert.
- Das Datenbankschema wird transaktional von Version 1 auf 2 aktualisiert. Backups der unterstützten Version 1 bleiben wiederherstellbar und werden beim Öffnen migriert.
- Pro importierter Partie ist der Speicherbedarf auf die Partiebegrenzung beschränkt; diese Grenze ist kein Versprechen für Prozess-RSS oder Importdurchsatz.
- PGN-Dateien ohne explizite Spielabschlussmarke werden abgewiesen. Fehlerbericht und gespeicherte PGN sind kanonisch; der ursprüngliche Byte-Text wird nicht unverändert abgelegt.
- Siehe [OpenSSL-Lizenzinventar](../../../THIRD_PARTY_LICENSES.md) und [Performance-Messstand](../../../PERFORMANCE.md).
