# ADR 0002: Dezimale FEN-Zähler

**Status:** angenommen, 2026-12-16; Eingabegrenze erweitert 2026-12-16. **Kontext:** Ein gültiger FEN-Vollzugzähler am 32-Bit-Limit lief nach einem schwarzen Zug auf null über; außerdem konnte die feste 256-Byte-Grenze (inzwischen auf 4096 Byte erweitert) eine Partie-FEN nach dem Zählerinkrement unlesbar machen.

**Entscheidung:** Halb- und Vollzugzähler werden intern als normalisierte Dezimalzeichenfolgen gehalten und ohne Integerüberlauf inkrementiert. `halfmoveClock()` liefert für Regelgrenzen einen bei `unsigned`-Maximum gesättigten numerischen Wert; der FEN-Export behält den vollständigen Dezimalwert. `Position::fromFen` akzeptiert maximal `kMaxFenBytes` (4096) als Schutz vor übergroßen Eingaben. Folge-FEN nahe dieser Grenze sind bis zur Grenze weiterhin importierbar. Der FEN-Parser selbst benötigt keine GUI- oder Qt-Abhängigkeit.

**Grenze:** Ein zulässiger FEN-Text exakt an der Maximalgröße kann nach einem Zug weiter anwachsen und dann nicht erneut importiert werden. Ein wachsendes unbegrenztes Zählerformat und ein harter Größenrahmen schließen sich grundsätzlich aus. 4096 Byte sind eine technische Eingabegrenze, keine FIDE-Grenze; praktische Partien liegen weit darunter. Größere Formate benötigen eine explizite spätere API-/Formatentscheidung.
