# PGN-Unterstützung

## Umfang

`src/core/notation/pgn.h` stellt einen Qt-freien Parser und Serializer für eine einzelne Standard-PGN-Partie bereit. Die Oberfläche kann diesen Kern nutzen, aber v0.4.0 fügt noch keinen Dateiöffnen-/Speichern-Dialog und keine interaktive Variantenansicht hinzu.

Der Import erhält geordnete Tag-Paare, legal validierte Züge, die Hauptlinie, rekursive RAVs, `{...}`- und `;`-Kommentare, NAGs und das Partieergebnis. RAVs werden nach PGN-Regel als Alternative zum unmittelbar vorangehenden Zug behandelt und beginnen daher in der Stellung vor diesem Zug. `PgnPly::variations` enthält diese alternativen Linien. Kommentare vor dem ersten Zug stehen in `PgnLine::leadingComments`.

Das optionale `SetUp "1"`/`FEN`-Paar bestimmt die Anfangsstellung. `FEN` ohne `SetUp "1"`, `SetUp "1"` ohne FEN, strukturell widersprüchliche Stellungen sowie nicht übereinstimmende Result-Tags führen zu einem Fehler. Andere und unbekannte Tags bleiben in Reihenfolge und Inhalt erhalten.

## API und Fehler

- `parsePgn(std::string_view)` gibt entweder die vollständige `PgnGame` oder `PgnError` mit Byteoffset und Meldung zurück. Es wird keine teilweise geparste Partie als Erfolg geliefert.
- Zugnotation wird an jeder Stellung mit dem legalen Standardschach-Regelwerk und dem strikten SAN-Parser geprüft. Move Numbers, Zugseite, angegebene Resultate und FEN werden validiert.
- `formatPgn(const PgnGame&, PgnError*)` prüft die legalen Züge erneut, schreibt kanonisches SAN mit erzeugten Zugnummern und serialisiert Tags, Kommentare, NAGs, Varianten und Ergebnis.
- Fehlende Result-Tags werden aus dem Partieergebnis ergänzt. Bei einer Nicht-Startstellung ohne FEN-Tags ergänzt der Export `SetUp "1"` und die aktuelle FEN.
- `$0` bis `$255` bleiben numerische NAGs erhalten. Suffixe `!`, `?`, `!!`, `??`, `!?`, `?!` werden auf NAG 1 bis 6 abgebildet und kanonisch als `$N` ausgegeben.

Begrenzungen: Eingabe 8 MiB, 1.000.000 Tokens, Tag-Sektion 256 KiB, einzelner Kommentar oder Tagwert 64 KiB, 250.000 Halbzüge insgesamt und 32 RAV-Ebenen. Darüber hinausgehende oder syntaktisch ungültige Daten werden abgewiesen. Der Parser wird über deterministische Mutationstests und den CI-Job `scripts/fuzz-pgn.sh` mit Clang/libFuzzer geprüft. Das Format unterstützt einzelne PGN-Partien; Streaming und Sammlungen gehören zu 0.6.

## Interoperabilität

Der Export normalisiert Whitespace, SAN und NAG-Schreibweise. Daher ist das Roundtrip-Kriterium semantische Gleichheit (Tags, Stellung, Zugbaum, Kommentare, NAGs, Ergebnis), keine byteweise Gleichheit des Eingabetextes. Nicht-standardisierte Variantenbezeichner und Chess960 werden in 0.4.0 nicht interpretiert; Chess960 ist 0.4.3 zugeordnet.
