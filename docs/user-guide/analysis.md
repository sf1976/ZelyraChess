# Analyse und Bewertungsgraph

ZelyraChess 0.5.1 kann eine Stellung gleichzeitig mit bis zu acht zusätzlichen UCI-Engines untersuchen. Diese Analyseprozesse sind von der Engine einer laufenden Partie getrennt. Die Oberfläche lässt sich vollständig auf Deutsch oder Englisch stellen.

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

## Chess960 und Engine-Fehler

Bei einer Chess960-Stellung wird die Analyse nur gestartet, wenn die Engine im UCI-Handshake eine boolesche Option `UCI_Chess960` anbietet. Nicht unterstützte Engines zeigen eine Fehlermeldung. Prozessabstürze und fehlerhafte Antworten erscheinen im Engine-Protokoll; die Oberfläche bleibt dabei bedienbar. Unter **Hilfe → Über ZelyraChess** stehen die installierte Version und Lizenz.

## Ressourcen und Grenzen

Bis zu acht Engines können gleichzeitig hohe CPU- und Speicherlast erzeugen. Version 0.5.1 begrenzt die Anzahl, verteilt aber noch kein gemeinsames CPU- oder RAM-Budget. Vollpartieanalyse, Fehlerklassifikation, persistenter Analyse-Cache und Analysewarteschlange folgen in späteren Roadmap-Schritten.
