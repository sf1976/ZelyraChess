# ADR 0007: Deterministische Partieuhr

**Status** · Angenommen in ZC-0.3.1, erweitert in ZC-1.0.4.

## Kontext

Zeitkontrollen müssen während der Suche eines separaten UCI-Prozesses weiterlaufen und dürfen keine Schachlogik in den GUI-Thread verlagern. Wanduhrzeit ist für verstrichene Spielzeit ungeeignet, weil Systemzeitkorrekturen sonst Restzeiten verändern. Schlafbasierte Tests sind langsam und anfällig für Scheduler-Schwankungen.

## Entscheidung

- `core/game/time_control` ist Qt-unabhängig und bekommt monotone Millisekundenwerte vom Aufrufer.
- Der Regelkern berechnet Fischer-Inkrement, Bronstein-Verzögerung und einen klassischen Periodenübergang (Züge pro Periode mit Zusatzzeit), Flagfall, Pause und wiederherstellbare Uhren-Snapshots.
- Die GUI verwendet einen Qt-Timer zur Anzeige und Flagfall-Erkennung. Vor jedem ausgeführten Zug prüft sie die Uhr am selben monotonen Zeitpunkt, zu dem sie den Zug abrechnet. Uhren-Snapshots werden einem Knoten im Variantenbaum zugeordnet. Ein auf dem Brett erneut gespielter Zug ersetzt den Snapshot am erreichten Knoten und invalidiert die davon abhängigen Uhrenstände.
- UCI-Zeitbudgets werden über `go wtime ... btime ... winc ... binc ... [movestogo ...]` übertragen. Bronstein-Verzögerung wird zum aktuellen UCI-Zeitbudget addiert und nach dem Zug im lokalen Modell gemäß Regel abgerechnet.
- QSettings speichert die Vorgabe für die nächste Partie. Laufende Partien verwenden die Zeitkontrolle ihrer eigenen Uhr.
- Eine manuelle Pause hält Uhr und Spielzüge im gewählten Tab an. Nach dem Fortsetzen fordert die GUI für einen unterbrochenen Engine-Zug eine neue Suche an. Die Sitzungssicherung enthält den Variantenbaum. Restzeiten und manuelle Pausen werden im Speicher der geöffneten Tabs gehalten.

## Konsequenzen

Zeitablauf lässt sich ohne Warten mit einer injizierten monotonen Quelle testen. Bei Navigation durch importierte oder wiederhergestellte Züge ohne Uhrendaten dient der nächste bekannte Vorfahr als Ausgangspunkt. Ist kein Uhrenstand in der Linie verfügbar, startet die Uhr mit der Zeitkontrolle dieser Partie. Die Fortsetzung mit historischen Restzeiten nach einem Neustart ist in 1.4.1 vorgesehen.
