# ADR-0040: Turnierplanung getrennt von Engine-Ausführung

**Status:** angenommen für die Planungsgrundlage von ZC-0.8.0

## Kontext

Turnierpläne sollen reproduzierbar sein und sich unabhängig von UCI-Prozessen, Uhren und Desktop-Oberfläche prüfen lassen. Die späteren Arbeitspakete für Ausführung, Ressourcenbudgets und Wiederaufnahme benötigen eine Schnittstelle mit eindeutigen Teilnehmer- und Partie-IDs.

## Entscheidung

- Das eigenständige CMake-Target `zelyrachess_tournament` kapselt Turnierformat, Reihenfolge der Teilnehmer, Runden, Begegnungen, Freilose und bestätigte Ergebnisse. Es hat keine Qt-, Engine- oder Datenbankabhängigkeit.
- Rundenturnier und Gauntlet können den gesamten Plan vorab erzeugen. Das Rundenturnier verwendet die Kreismethode. Der Gauntlet wechselt die Farbe des Referenzteilnehmers. Optional folgt ein zweiter Durchgang mit umgekehrten Farben. Freilose im Rundenturnier ergeben keine Punkte.
- Der K.-o.-Baum setzt die Teilnehmer anhand der Eingabereihenfolge. Fehlende Plätze in der ersten Runde ergeben Freilose. Bei Remis entsteht eine neue Partie mit Farbwechsel, die auf die unmittelbar vorherige Partie verweist. Eine Partie kann nur einmal bestätigt werden. Die nächste Runde wird erst erzeugt, wenn alle Paarungen entschieden sind.
- Die Schweizer Paarung beginnt mit der Reihenfolge nach halben Punkten und Setzliste. Die Partnersuche priorisiert geringe Punktedifferenzen und günstige Farben. Bei einer Sackgasse probiert sie andere zulässige Kombinationen. Wiederholte Gegner und ein zweites Freilos bleiben ausgeschlossen. Ein Freilos zählt einen Punkt und geht an den niedrigsten zulässigen Teilnehmer in der aktuellen Reihenfolge.
- Die Schweizer Suche ist auf 64 Teilnehmer und 100.000 Suchknoten pro Runde begrenzt. Sie liefert getrennte Fehler für eine nicht paarbare Runde und für das erreichte Suchbudget. Ein Fehler erzeugt keine Teilrunde. Diese Regeln sind für lokale Engine-Vergleiche gedacht und bilden kein offizielles FIDE-Paarungsverfahren ab.
- Die öffentliche Planungs-API verwendet halbe Punkte als Ganzzahlen. Bei Punktgleichheit gibt die Setzreihenfolge eine stabile Anzeige. Die API enthält noch keine Feinwertung, kein Dateiformat und keine automatische Entscheidung für K.-o.-Remisserien.

## Folgen

Das Modul kann in Debug, Release und unter Sanitizern ohne Engines und GUI geprüft werden. Der spätere Desktop-Dialog kann dieselben Paarungen darstellen und bestätigte Ergebnisse weiterreichen. Größere Schweizer Suchen gehören in einen Hintergrundauftrag. Engine-Starts, Wiederaufnahme und dauerhafte Speicherung erhalten eigene Schnittstellen.
