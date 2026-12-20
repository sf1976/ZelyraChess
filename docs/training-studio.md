# Trainingsstudio

Ab 1.3.6 sind 500 lokale Taktikstellungen aus dem CC0-Datensatz [Lichess Puzzles](https://database.lichess.org/#puzzles) enthalten. Der Projektkatalog wählt Aufgaben mit einer Lichess-Wertung von 1200 bis 2000 und mindestens 500 Lösungsversuchen aus. Die mitgelieferten EPD-Daten enthalten die Stellung nach dem gegnerischen Zug, den ersten Lösungszug und die originale Aufgaben-ID. Für den Tagesplan haben neue und fällige Aufgaben Vorrang. Bei Bedarf werden weitere Aufgaben aus früheren Tagen vorgezogen.


Das Trainingsstudio öffnet sich in ZelyraChess über **Engine → Trainingsstudio…**. Es verwendet dasselbe Brett und denselben Figurensatz wie die Hauptpartie und führt eine eigene Trainingsstellung.

## Aufgaben und Tagesplan

- **Taktik, Matt, Eröffnung und Endspiel.** Wähle eine Aufgabe aus dem Tagesplan und spiele auf dem Brett. Mattaufgaben akzeptieren jeden Zug, der im geforderten Zugrahmen gegen alle legalen Antworten gewinnt. Bei Matt in zwei spielt das Brett eine Verteidigung. Lehrstellungen für Eröffnungen und Umwandlungen können mehrere ausdrücklich erlaubte Antworten haben. Die Hinweisschaltfläche zeigt die akzeptierten Züge.
- **Eigenes Eröffnungsrepertoire.** Wähle Weiß oder Schwarz und importiere eine lokale PGN mit einer Standardschachpartie. Das Studio erstellt Aufgaben aus den ersten 36 Halbzügen der Hauptvariante. Zugvarianten an diesen Abzweigungen liefern zusätzliche erlaubte Antworten.
- **Eigene Partien auswerten.** Wähle eine lokale UCI-Engine. Markiere einen Zug der Hauptpartie und öffne das Studio oder rufe den Menüpunkt erneut auf. **Ausgewählten Zug der Hauptpartie prüfen** nutzt diesen Zug. Bei **Zug aus PGN prüfen…** gib die Halbzugnummer an, etwa 1 für den ersten weißen Zug oder 2 für die schwarze Antwort. Die Engine untersucht die Position vor und nach dem Zug auf Tiefe 11. Eine neue Aufgabe entsteht nur bei legalen Zügen, vergleichbaren exakten Bewertungen und einem Gewinn an modelliertem erwartetem Ergebnis von mindestens 10 Prozentpunkten. Fast gleichwertige geprüfte Alternativen werden mit aufgenommen. Der Vergleich ist ein Trainingsmaß auf dieser Suchtiefe.
- **Wiederholen und Fortschritt ansehen.** Fehler werden nach zehn Minuten erneut fällig. Eine mit Hinweis gelöste Aufgabe wird nach einem Tag fällig. Die Abstände für eigenständig richtige Wiederholungen betragen 1, 3, 7, 14, 30 und anschließend 60 Tage. Der Tagesplan zieht fällige Wiederholungen vor und berücksichtigt die zuletzt erreichte Schwierigkeit je Thema. Im Profil lassen sich Tagesziel und Zielzeit einstellen. Die Statistik zeigt Treffer und Zeitüberschreitungen je Partiephase sowie die letzten Versuche.

## Übungspartien

Wähle die eigene Farbe und eine Startstellung. Zur Auswahl stehen Grundstellung, Weiß ohne Dame, Weiß ohne Damenturm, ein Turmendspiel und eine eigene Standardschach-FEN. In einer Übungspartie kannst du Fehlerwarnungen, stärkere Alternativen und Hinweise nutzen. Bewertungen der eigenen Züge laufen ohne künstliche Stärkebegrenzung. Der Gegner spielt anschließend mit der gewählten Zielstärke. Ein Hinweis beeinflusst die Bewertung der Trainingshistorie und wird bei der automatischen Stärkenanpassung herausgerechnet.

Die Zielstufen 1200, 1600 und 2000 sowie ein eigener Elo-Zielwert verwenden die UCI-Optionen `UCI_LimitStrength` und `UCI_Elo`. Das Studio zeigt den tatsächlich angewandten Wert an, einschließlich einer Begrenzung auf den von der Engine gemeldeten Bereich. Die optionale Anpassung berücksichtigt bis zu acht zuletzt bewertete eigene Züge ohne Hinweis und verschiebt die Zielstärke nach mindestens vier solchen Zügen um höchstens 100 Punkte. Eine Engine ohne beide dokumentierten Optionen kann im Modus **Engine ohne Stärkebegrenzung** spielen. Die Profile simulieren Spielstufen anhand der konkreten Engine. Ihre Werte entsprechen keiner zugesicherten menschlichen Spielstärke oder FIDE-Wertung.

## Lokale Daten

ZelyraChess speichert Profilname, Ziele, Aufgabenstellungen und akzeptierte Züge, Herkunftstyp beziehungsweise Engine-Angabe, Zeitpunkte, Dauer und Ergebnis der Versuche in `training/profile.json` unter dem Anwendungsdatenordner von Qt. Die Datei enthält bis zu 512 importierte Aufgaben und die jüngsten 8.192 Versuche. Ein PGN-Import übernimmt die benötigte Stellung und Züge. Spielernamen, Kommentare, Quelldateipfade und komplette PGNs gehören nicht zum Trainingsprofil. Für eine Sicherung genügt eine Kopie dieser Datei bei geschlossenem Trainingsstudio. Das Trainingsstudio arbeitet offline mit lokalen Engine-Prozessen und unterstützt Standardschach.
