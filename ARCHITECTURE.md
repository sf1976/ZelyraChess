# Architektur

Ziel sind unabhängige Module mit expliziten Schnittstellen. `zelyrachess_core` benötigt keine Qt-Widgets; die GUI soll Positionen darstellen und Aktionen an den Kern delegieren. Engine-Prozesse kommunizieren künftig asynchron über UCI; Datenbank- und Importarbeit gehören in Hintergrundaufgaben. Geplante Module sind keine implementierten Funktionen. Stellungs- und Partiehistorie müssen getrennt modelliert werden, damit Wiederholungen und Varianten korrekt bleiben. Chess960 darf nicht stillschweigend wie Standardschach interpretiert werden.

Die Standardzugerzeugung lebt im Kern; die lineare Sitzungshistorie liegt im Game Core und muss für Variantenunterstützung erweitert werden. Der FEN-Syntaxparser prüft ein begrenztes syntaktisches Format; `fromValidatedFen` ergänzt eine strukturelle Plausibilitätsprüfung. Keine der beiden Schnittstellen beweist die schachliche Erreichbarkeit. Er darf nicht als Sicherheits- oder Legalitätsprüfung verwendet werden. Keine öffentliche stabile API zugesichert. Architekturentscheidungen: [ADR](docs/architecture/decisions/0001-foundation.md).

Die UCI-Zugnotation liegt in `core/notation`; sie prüft Ein- und Ausgabe gegen legale Standardzüge. Sie ist unabhängig von einem späteren UCI-Prozessadapter und unterstützt weder Nullzüge noch Chess960.

SAN wird für legale Standardschachzüge in `core/notation` kanonisch erzeugt und strikt gelesen. PGN-Import, tolerante Varianten und Darstellung im Spielverlauf sind noch nicht integriert.

Remisansprüche sind temporäre Ereignisse der linearen `Game`-Sitzung. Ein angekündigter Zug wird geprüft, aber nicht ausgeführt. Persistenz und ein vollständiger Variantenbaum sind noch nicht implementiert.

Die UI lädt bei deutscher Systemlocale eine mit Qt Linguist erzeugte QM-Datei neben dem Programm. Englisch ist die Ausgangssprache. Für eine Distribution muss die Übersetzungsdatei mit dem Programm installiert werden; eine Sprachumschaltung zur Laufzeit fehlt.

Der eingebaute Figurensatz wird als Qt-Ressource mit Qt SVG gerendert; der Kern bleibt von Qt SVG unabhängig. Der Satz liegt unter resources/pieces und unter der Projektlizenz.
