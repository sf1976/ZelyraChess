# Repertoire und Gegnervorbereitung (0.7.2)

## Bedienung

Unter **Datenbank → Gegner vorbereiten…** wählst du einen Spielernamen, deine Repertoirefarbe und eine PGN-Datei. Die PGN-Datei enthält in dieser ersten Ausbaustufe genau eine Standardschachpartie; Nebenvarianten werden als eigene Repertoirezüge erfasst. Ungültige PGN-Dateien werden vor der Analyse vollständig abgewiesen. Die Datei darf höchstens 8 MiB groß sein.

Anschließend durchsucht ZelyraChess die ausgewählte lokale Datenbank im Hintergrund. Partien werden gestreamt, auf legal gültige PGN geprüft und nur berücksichtigt, wenn der Spielername exakt übereinstimmt und der Gegner die Farbe gegenüber dem ausgewählten Repertoire spielt. Der Bericht fasst tatsächliche Antworten zusammen, die an der jeweiligen Stellung noch nicht im Repertoire enthalten sind. Häufig beobachtete Antworten erscheinen zuerst.

Für jede Lücke werden FEN, UCI-Zug, Anzahl der Partien sowie Siege, Remis, Niederlagen und unbekannte Resultate aus Sicht der Repertoirefarbe angezeigt. Es werden höchstens 40 Lücken im Bericht gezeigt. Die Häufigkeit ist eine Stichprobenbeobachtung und keine Qualitätsbewertung des Zuges. Eine Engineanalyse ist dafür nicht Teil dieser Funktion.

## Technische Grenzen dieser Ausbaustufe

- Das Repertoiremodell ist Qt-unabhängig und verwendet die kanonische vollständige Stellungskennung. Transpositionen werden damit demselben Knoten zugeordnet; der Hash allein wird nicht als Identität verwendet.
- PGN-Haupt- und Nebenvarianten werden legal validiert und atomar aufgenommen. Ein Importfehler ändert das zuvor geladene Repertoire nicht.
- Die Datenbank wird über den vorhandenen Streamingbesuch gelesen. SQLite-Zugriff und PGN-Auswertung laufen im Hintergrund und lassen sich abbrechen.
- Spielername und Partieergebnisse stammen aus den gespeicherten PGN-Metadaten. Unterschiedliche Schreibweisen oder Aliasnamen werden noch nicht vereinheitlicht.
- Eine PGN-Datei mit mehreren separaten Partien, persistent gespeicherte Repertoires, ECO-/Elo-/Zeitkontrollfilter, Enginebewertungen, Polyglot-Export und Repertoireversionen sind spätere Arbeit.
- Chess960 wird für Repertoireimport und Gegnervorbereitung abgewiesen.

## Verifikation

`repertoire_tests` prüft PGN-Import samt Varianten, Transpositionen, atomare Zurückweisung fehlerhafter Eingaben, beide Repertoirefarben, Spieler-/Farbabgleich und Ergebnisaggregation. `opponent_preparation_tests` prüft den Datenbankstream, Filter, Abbruch und Fehler beim Öffnen einer fehlenden Datenbank. Die GUI prüft das Datenbankmenü und die Auswahlfeldgrößen des Partieassistenten.
