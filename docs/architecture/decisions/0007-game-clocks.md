# ADR 0007: Deterministische Partieuhr

**Status:** angenommen und implementiert in ZC-0.3.1.

## Kontext

Zeitkontrollen müssen während der Suche eines separaten UCI-Prozesses weiterlaufen und dürfen keine Schachlogik in den GUI-Thread verlagern. Wanduhrzeit ist für verstrichene Spielzeit ungeeignet, weil Systemzeitkorrekturen sonst Restzeiten verändern. Schlafbasierte Tests sind langsam und anfällig für Scheduler-Schwankungen.

## Entscheidung

- `core/game/time_control` ist Qt-unabhängig und bekommt monotone Millisekundenwerte vom Aufrufer.
- Der Regelkern berechnet Fischer-Inkrement, Bronstein-Verzögerung und einen klassischen Periodenübergang (Züge pro Periode mit Zusatzzeit), Flagfall, Pause und wiederherstellbare Uhren-Snapshots.
- Die GUI verwendet einen Qt-Timer zur Anzeige und Flagfall-Erkennung. Partieindex-Snapshots ordnen Uhrenstände Undo und Redo zu.
- UCI-Zeitbudgets werden über `go wtime ... btime ... winc ... binc ... [movestogo ...]` übertragen. Bronstein-Verzögerung wird zum aktuellen UCI-Zeitbudget addiert und nach dem Zug im lokalen Modell gemäß Regel abgerechnet.
- Der ausgewählte Zeitkontroll-Preset wird in QSettings gespeichert. Der Release bietet kein benutzerdefiniertes Formular.
- Die aktuelle Wiederherstellungsdatei speichert keine Restzeiten. Nach Wiederherstellung startet die konfigurierte Uhr neu; die GUI weist ausdrücklich darauf hin.

## Konsequenzen

Zeitablauf lässt sich ohne Warten mit einer injizierten monotonen Quelle testen. Uhrstände navigieren gemeinsam mit dem linearen Partieindex. Das Wiederherstellen einer Partie ist noch keine Turnier-feste Fortsetzung mit historischen Restzeiten und muss vor einer späteren Turnierfunktion in das Sitzungsformat aufgenommen werden.
