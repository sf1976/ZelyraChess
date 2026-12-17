# Mehrere Engines analysieren

ZelyraChess 0.5.0 kann eine Stellung gleichzeitig mit bis zu acht zusätzlichen UCI-Engines untersuchen. Diese Analyseprozesse sind von der Engine einer laufenden Partie getrennt.

## Analyse starten

1. Öffne im Menü **Engine** das Analysefenster oder blende das Dock **Engine analysis** ein.
2. Wähle **Add analysis engine…**. Wähle eine erkannte Engine oder gib den Pfad zu einem UCI-Programm an. Optionale Startargumente werden als einzelne Argumente übergeben, nicht durch eine Shell ausgeführt.
3. Füge bei Bedarf weitere Engines hinzu. Doppelte Profile und mehr als acht gleichzeitig hinzugefügte Analyse-Engines werden abgewiesen.
4. Wähle bei **Lines** die gewünschte Zahl der Hauptvarianten. ZelyraChess prüft die dynamisch angekündigte `MultiPV`-Option jeder Engine und begrenzt den Wert auf deren unterstützten Bereich.
5. Wähle **Continuous**, wenn die Engines fortlaufend rechnen sollen. Ist die Option aus, wird die Suche auf die eingestellte Tiefe begrenzt.
6. Wähle **Analyze with engines**. Analysiert wird die aktuell im Partienbaum ausgewählte Stellung samt legaler Zugfolge.

## Ergebnisse verwenden

Das Analysefenster zeigt pro Engine die Hauptvarianten, ihren Rang, die Suchtiefe und eine Bewertung aus Weißperspektive. Die Züge einer Variante werden legal geprüft und in SAN dargestellt. Ein Doppelklick auf eine Variantenzeile übernimmt deren legale Zugfolge in den bestehenden Partienbaum; vorhandene Züge bleiben als andere Varianten erhalten.

**Stop analyses** beendet die laufenden Suchen. Ein neuer Analyseauftrag stoppt ältere Suchen und verwirft verspätete Ergebnisse. Mit **Remove engine** wird das ausgewählte Profil entfernt und der zugehörige Prozess kontrolliert beendet.

## Chess960 und Engine-Fehler

Bei einer Chess960-Stellung wird die Analyse nur gestartet, wenn die Engine im UCI-Handshake eine boolesche Option `UCI_Chess960` anbietet. Nicht unterstützte Engines zeigen eine Fehlermeldung. Prozessabstürze und fehlerhafte Antworten erscheinen im Engine-Protokoll; die Oberfläche bleibt dabei bedienbar.

## Ressourcen und Grenzen

Bis zu acht Engines können gleichzeitig hohe CPU- und Speicherlast erzeugen. Version 0.5.0 begrenzt die Anzahl, verteilt aber noch kein gemeinsames CPU- oder RAM-Budget. Analysewarteschlange, persistenter Analyse-Cache, WDL-Anzeige und Vollpartieanalyse sind für spätere Roadmap-Schritte vorgesehen.
