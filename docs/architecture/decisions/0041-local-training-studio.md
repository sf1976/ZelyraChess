# ADR 0041 – Lokales Trainingsstudio

**Status:** umgesetzt im Entwicklungszweig 0.9.

`zelyrachess_training` prüft Aufgaben, Mattbeweise, legale Alternativen und Wiederholungsregeln auf dem Qt-freien Schachkern. Eine Mattaufgabe beweist Matt in höchstens zwei eigenen Zügen gegen alle legalen Antworten. Die Prüfung berücksichtigt eine mögliche Verteidigung durch einen 50-Züge-Anspruch. Die importierte Aufgabenbibliothek verwendet eigenständige FEN-Stellungen und akzeptierte UCI-Züge. Zeitmessung und UTC-Fälligkeit sind getrennt. Nur der UI-Adapter bestimmt die angezeigte lokale Tagesgrenze.

`zelyrachess_training_services` speichert ein versioniertes JSON-Profil per `QLockFile` und atomarem `QSaveFile`. Revisionen verhindern das Überschreiben des Fortschritts durch getrennte Anwendungsfenster. Eine beschädigte Datei bleibt erhalten und wird als Fehler sichtbar. Qt übernimmt geschützte Schreibrechte; Größen- und Eintragsgrenzen sichern ab, dass Ladevorgänge begrenzt bleiben. Trainingsdaten und Partiedatenbank haben unabhängige Lebenszyklen.

Das Studio startet gewählte UCI-Engineprogramme als lokale Prozesse über den bestehenden `UciProcess`. Es führt die Suchen mit Frist und Abbruchsignal in einem Qt-Worker aus. Es liest exakte, kohärente MultiPV-Wurzelausgaben, prüft die Wurzelzüge gegen legale Züge und normalisiert Bewertungen auf die weiße Perspektive. Aufgabengenerierung setzt die Bewertung vor und nach dem gespielten Zug voraus. Übungspartien verwenden optional die dokumentierten Stärkeoptionen der Engine. Die Begrenzung wird getrennt von der Trainingsbewertung angewandt.

Das Studio nutzt ein separates Brett. PGN-Einlesen, Engine-Aufträge sowie Profil-I/O laufen außerhalb des GUI-Threads. Der Dialog übernimmt Antworten zu einem Zeitpunkt, zu dem der zugehörige Brettzustand noch aktuell ist. Trainingshistoriendaten verlassen die Anwendung nicht. Das Profilformat kann später versioniert migriert werden, etwa wenn mehrere lokale Lernprofile oder gemeinsamer Zugriff über die vorhandene Datenbank hinzukommen.
