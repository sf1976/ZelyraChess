# Analyse und Bewertungsgraph

ZelyraChess 0.5.2 ergänzt zur Einzelstellungsanalyse eine Analyse des vollständigen Partievariantenbaums. Bis zu acht zusätzliche UCI-Engines können gemeinsam an jeder Stellung rechnen. Diese Analyseprozesse sind von der Engine einer laufenden Partie getrennt. Die Oberfläche lässt sich vollständig auf Deutsch oder Englisch stellen.

## Analyse starten

1. Öffne im Menü **Engine** das Analysefenster oder blende das Dock **Engine-Analyse** ein.
2. Wähle **Analyse-Engine hinzufügen…** (*Add analysis engine…*). Wähle eine erkannte Engine oder gib den Pfad zu einem UCI-Programm an. Optionale Startargumente werden als einzelne Argumente übergeben, nicht durch eine Shell ausgeführt.
3. Füge bei Bedarf weitere Engines hinzu. Doppelte Profile und mehr als acht gleichzeitig hinzugefügte Analyse-Engines werden abgewiesen.
4. Wähle bei **Varianten** (*Lines*) die gewünschte Zahl der Hauptvarianten. ZelyraChess prüft die dynamisch angekündigte `MultiPV`-Option jeder Engine und begrenzt den Wert auf deren unterstützten Bereich.
5. Wähle **Fortlaufend** (*Continuous*), wenn die Engines weiterrechnen sollen. Ist die Option aus, wird die Suche auf die eingestellte Tiefe begrenzt.
6. Wähle **Mit Engines analysieren** (*Analyze with engines*). Analysiert wird die aktuell im Partienbaum ausgewählte Stellung samt legaler Zugfolge.

## Ergebnisse verwenden

Das Analysefenster zeigt pro Engine die Hauptvarianten, ihren Rang, die Suchtiefe und eine Bewertung aus Weißperspektive. Die Züge einer Variante werden legal geprüft und in SAN dargestellt. Ein Doppelklick auf eine Variantenzeile übernimmt deren legale Zugfolge in den bestehenden Partienbaum; vorhandene Züge bleiben als andere Varianten erhalten.

**Analysen stoppen** (*Stop analyses*) beendet die laufenden Suchen. Ein neuer Analyseauftrag stoppt ältere Suchen und verwirft verspätete Ergebnisse. Mit **Engine entfernen** (*Remove engine*) wird das ausgewählte Profil entfernt und der zugehörige Prozess kontrolliert beendet.

## Bewertungsgraph und WDL

Der Bewertungsgraph zeigt Werte, die eine Engine tatsächlich für Stellungen im aktuellen Variantenpfad geliefert hat. Fehlende Messpunkte werden nicht interpoliert. Ein Klick auf einen Punkt wählt die zugehörige Stellung in der Partie aus. Werte außerhalb von ±5 Bauern werden am Rand dargestellt; Mattbewertungen bleiben Mattwerte.

Wenn eine Engine die UCI-Option `UCI_ShowWDL` anbietet, aktiviert ZelyraChess sie standardmäßig. Eine gespeicherte eigene Einstellung bleibt maßgeblich. WDL-Werte (Gewinn/Remis/Verlust) stammen direkt aus der Engine und werden aus Sicht von Weiß angezeigt; Engines ohne WDL-Ausgabe zeigen keine erfundenen Wahrscheinlichkeiten.

## Vollständige Partie analysieren

1. Füge eine oder mehrere Analyse-Engines hinzu und warte, bis alle bereit sind.
2. Wähle **Gesamte Partie analysieren** (*Analyze full game*). ZelyraChess analysiert die Startstellung und anschließend jeden Knoten des gespeicherten Variantenbaums bis zur eingestellten Tiefe. Pro Stellung laufen die ausgewählten Engines parallel; die GUI bleibt bedienbar.
3. Die Statusleiste zeigt die aktuelle Stellung und den Fortschritt. **Analysen stoppen** bricht die laufende Suche ab und plant keine weiteren Stellungen ein.
4. Nach Abschluss zeigt der Bericht Halbzug, SAN-Zug, Engine, Bewertung und geschätzten Verlust erwarteter Punkte. Wenn die Partie während des Laufs geändert wird, wird die Analyse abgebrochen, damit Resultate nicht dem falschen Baumknoten zugeordnet werden.

Die Zugqualität vergleicht die Bewertung vor und nach dem Zug aus Sicht des ziehenden Spielers. Wenn beide Stellungen WDL ausgeben, wird `Gewinn + Remis/2` als erwarteter Punktwert verwendet. Sonst wird Centipawn mit einer logistischen Kurve in eine grobe Punkterwartung umgerechnet. Matt bleibt eine eigene Scoreart; nicht exakte Score-Bounds und fehlende Werte werden als unbekannt angezeigt.

Die Einteilung (optimal, gut, Ungenauigkeit, Fehler, grober Fehler) nutzt Verlustgrenzen von 1%, 3%, 10% und 20%. Diese Schwellen sind ausdrücklich Heuristiken, keine offiziellen Schachnormen. Ergebnisse werden noch nicht über einen Neustart hinweg gespeichert.

## Datenbank analysieren (0.6.4)

1. Öffne **Datenbank → Datenbank zur Sammlung hinzufügen…** und wähle eine lokale ZelyraChess-SQLite-Datenbank. Im selben Menü kannst du zwischen gespeicherten Dateien wechseln oder eine Datei aus der Sammlung entfernen.
2. Füge mindestens eine Analyse-Engine hinzu und warte, bis Engine und Fingerprint bereit sind. Eine bereits laufende Analyse muss zuerst beendet werden.
3. Öffne **Engine → Datenbank analysieren…**, lege optional einen Spielernamen fest und wähle Suchtiefe und Zahl der Varianten. Ein leerer Spielerfilter umfasst alle Partien der gewählten Datenbank.
4. Die Stapelanalyse bewertet die Startstellung und danach jeden Hauptvariantenzug der passenden Partien. Nebenvarianten werden derzeit nicht analysiert. Fortschritt und Fehler erscheinen in der Statuszeile; **Datenbankanalyse pausieren** speichert den Fortschritt, **Datenbankanalyse abbrechen** beendet den Auftrag.
5. Eine pausierte oder nach Programmabsturz wiederhergestellte Warteschlange kannst du über **Engine → Datenbankanalyse fortsetzen** fortsetzen. Wähle dieselbe Quelldatenbank und stelle sicher, dass eine bereite Analyse-Engine verfügbar ist.

Pro Stellung werden Bewertungstyp, Weißperspektive, Hauptvarianten, Suchtiefe, Engine-Fingerprint und Suchprovenienz gespeichert. Ein erneuter Lauf mit gleichem Schlüssel aktualisiert denselben Datensatz. Ein einzelner Analyseauftrag ist auf 100.000 Stellungen und zwei Millionen kumulierte Zugtokens begrenzt; bei Überschreitung wird kein Teilauftrag gestartet.

## Chess960 und Engine-Fehler

Bei einer Chess960-Stellung wird die Analyse nur gestartet, wenn die Engine im UCI-Handshake eine boolesche Option `UCI_Chess960` anbietet. Nicht unterstützte Engines zeigen eine Fehlermeldung. Prozessabstürze und fehlerhafte Antworten erscheinen im Engine-Protokoll; die Oberfläche bleibt dabei bedienbar. Unter **Hilfe → Über ZelyraChess** stehen die installierte Version und Lizenz.

## Ressourcen und Grenzen

Bis zu acht Engines können gleichzeitig hohe CPU- und Speicherlast erzeugen. Version 0.5.2 begrenzt die Anzahl, verteilt aber noch kein gemeinsames CPU- oder RAM-Budget. Persistente Analysewarteschlange, Wiederaufnahme und dauerhafter Analyse-Cache folgen in späteren Roadmap-Schritten.
