# ADR 0008: Engine-Spielstärke, Pondering und Spielergebnisse

**Status:** angenommen; implementiert im lokalen Release-Kandidaten ZC-0.3.2.

## Kontext

UCI-Engines unterscheiden sich bei Spielstärke-Optionen. Zugriffe auf nicht angekündigte Optionen sind unsicher und würden Stockfish-spezifische Annahmen fälschlich verallgemeinern. Pondering benötigt eine getrennte spekulative Stellung, die beim richtigen menschlichen Zug mit `ponderhit` übernommen und bei einem anderen Zug sicher verworfen wird. Vereinbartes Remis und Aufgabe sind Partieergebnisse außerhalb des Brett-Regelwerks und müssen eine Wiederherstellung überstehen.

## Entscheidung

- Spielstärkeprofile werden nur aus dynamisch angekündigten `Skill Level`, `UCI_Elo` und `UCI_LimitStrength`-Optionen angeboten; nicht unterstützende Engines behalten ihre eigene Spielstärke. Profilstufen sind relativ zum Wertebereich der jeweiligen Engine und keine standardisierte Elo-Zusage.
- Pondering steht nur zur Verfügung, wenn die Engine eine boolesche UCI-Option `Ponder` angekündigt hat. Für eine legale Vorhersage sendet ZelyraChess `position` einschließlich vorhergesagtem Gegnerzug und `go ponder`; bei Übereinstimmung folgt `ponderhit`, andernfalls `stop` und eine neue Suche auf der tatsächlichen Stellung.
- UCI bietet keine verlässliche standardisierte Zustimmung zu Remisangeboten. Das interaktive Remisangebot ist daher auf lokale Partien beschränkt. Gegen eine Engine kann der Mensch aufgeben; eine Engine-Remisannahme wird nicht vorgetäuscht.
- Der Game Core speichert externe Abschlüsse als `DrawAgreed`, `WhiteResigned` oder `BlackResigned`. Session V2 serialisiert dieses Ergebnis; der Parser akzeptiert weiter V1.

## Folgen

Profile hängen von Engine-Fähigkeiten ab und sind zwischen Engines nicht direkt vergleichbar. Falsche Ponder-Vorhersagen verursachen keine Züge in der echten Partie. Remis- und Aufgabeergebnisse überstehen Absturz-Wiederherstellung. Uhrwerte selbst bleiben weiterhin außerhalb der Session-Datei.
