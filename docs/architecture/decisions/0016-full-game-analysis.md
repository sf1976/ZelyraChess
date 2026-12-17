# ADR 0016: Vollpartieanalyse und Zugqualitätsheuristik

**Status:** proposed for 0.5.2. **Datum:** 2026-12-17.

## Kontext

Der Variantenbaum kann mehrere Abzweigungen enthalten. Eine Vollpartieanalyse muss jede gespeicherte Stellung reproduzierbar an dieselben konfigurierten UCI-Engines senden, ohne die Oberfläche zu blockieren oder Bewertungen zwischen Knoten zu vermischen. Centipawn-Verlust allein ist bei bereits gewonnenen oder verlorenen Stellungen wenig aussagekräftig.

## Entscheidung

- Der UI-Auftragsplan erstellt einen Snapshot aller Spielbaumknoten, ihrer FENs, Eltern, SAN-Züge und einzelnen legalen UCI-Züge. Die Analyse arbeitet die Knoten sequenziell ab; alle gewählten Analyse-Engines rechnen an einer Stellung parallel.
- Der Snapshot speichert pro Knoten nur den einzelnen Zug und seine Eltern-ID; die vollständige UCI-Folge wird erst beim Start der zugehörigen Suche aufgebaut. Der zusätzliche Snapshot-Speicher wächst linear mit der Knotenzahl.
- Jeder Auftrag ist eine endliche UCI-Suche mit der aktuellen Analysetiefe. Analyseergebnisse werden im flüchtigen GUI-Zustand über `(engineId, nodeId)` zugeordnet. Persistenz und Cache kommen später.
- Zugqualität vergleicht den erwarteten Weiß-Punktwert vor und nach dem Zug, dann richtet sie den Verlust auf die Perspektive des ziehenden Spielers aus.
- Wenn beide Stellungen WDL ausgeben, gilt `W + D/2` als erwarteter Punktwert. Sonst wird Centipawn mit `1 / (1 + 10^(-cp/400))` abgebildet. Matt wird als 1/0/0,5 behandelt; Matt bleibt bei der Anzeige ein eigener Scoretyp.
- Heuristische Verlustschwellen: unter 1% Best, ab 1% Good, ab 3% Inaccuracy, ab 10% Mistake, ab 20% Blunder. Nicht exakte Bounds oder fehlende Ausgangsbewertungen werden Unknown.
- Die Ergebnistabelle hält Engine- und Variantenbaumidentität sichtbar und kennzeichnet die Schwellen ausdrücklich als Heuristik.

## Folgen

- Die Punktwertkurve ersetzt keine engine- und stellungsabhängige Kalibrierung. Sie dient einer transparenten, stabilen ersten Klassifikation.
- Unterschiedliche Engines, Tiefe und Netze können zu unterschiedlichen Einordnungen führen.
- Diese Analyse verändert keine Partiekommentare und speichert keine Ergebnisse über einen Neustart hinweg.
- UCI verlangt bei `position ... moves` die Zugfolge ab Partieanfang; das erneut gesendete Protokollvolumen wächst daher mit der Partielänge, obwohl der Snapshot selbst linear bleibt.
- Abbruch verwirft den laufenden Auftrag und beendet die Planung; bereits empfangene Scores bleiben als Graphproben im aktuellen Sitzungszustand.

## Validierung

Unit-Tests prüfen Spielerperspektive, WDL-Vorrang, Mattwerte und Score-Bounds. GUI-Tests decken mehrere Varianten, Engine-Abschluss und Berichtsausgabe ab.
