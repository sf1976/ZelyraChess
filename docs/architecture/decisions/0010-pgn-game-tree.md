# ADR 0010: PGN verwendet einen eigenen Variantenbaum

- **Status:** Angenommen
- **Datum:** 2026-12-16
- **Kontext:** Der bestehende `Game`-Kern speichert eine lineare Sitzung. PGN RAV-Varianten müssen schon beim Import verlustfrei zugeordnet werden, während die UI-Variantenverwaltung erst im Arbeitspaket 0.4.1 entsteht.
- **Entscheidung:** `core/notation/pgn` definiert ein eigenständiges, Qt-freies Format aus `PgnGame`, `PgnLine` und `PgnPly`. Jeder Halbzug enthält alternative Linien, die vor diesem Halbzug beginnen. Bewegungen bleiben typsichere `chess::Move`-Werte; Kommentare, NAGs und Tags sind explizite Daten. Der Parser validiert SAN in der jeweiligen Stellung und besitzt harte Eingabe-, Token-, Halbzug- und Rekursionsgrenzen.
- **Folgen:** Der PGN-Baum kann unabhängig getestet und semantisch rundgetestet werden. Es gibt keine implizite oder verlustbehaftete Konvertierung in den linearen `Game`-Verlauf. 0.4.1 muss Navigation, Editing und Speicherung als Baum explizit integrieren. 0.6 kann denselben Parser in einem speicherschonenden Streaming-Import verwenden, ohne den Einzelpartieparser mit einer Datenbank zu koppeln.
- **Verworfene Alternative:** PGN beim Import in `Game::play` einzulesen und RAVs zu verwerfen. Das würde Nebenvarianten, Kommentare und NAGs stillschweigend verlieren und spätere Reparatur erschweren.
