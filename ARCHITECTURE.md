# Architektur

Ziel sind unabhängige Module mit expliziten Schnittstellen. `zelyrachess_core` benötigt keine Qt-Widgets; die GUI soll Positionen darstellen und Aktionen an den Kern delegieren. Engine-Prozesse kommunizieren asynchron über UCI; Datenbank- und Importarbeit gehören in Hintergrundaufgaben. Geplante Module sind keine implementierten Funktionen. Das erste UCI-Modul `zelyrachess_engine` kapselt einen asynchronen `QProcess`-Adapter (`src/engine/uci/uci_process.*`); Protokollzustände, lokale Programmauswahl, ein einfaches Analyse-Dock sowie dynamisches Einlesen und Validieren von UCI-Optionen sind integriert. Optionswerte werden enginebezogen lokal gespeichert. Fake-Engine-Tests prüfen Erkennung, Werteprüfung, Speicherung und Wiederanwendung. Die Engine-Ausgabe wird vor der Zuganzeige erneut gegen die analysierte Stellung geprüft. Details siehe [ADR 0005](docs/architecture/decisions/0005-uci-process.md) und [ADR 0006](docs/architecture/decisions/0006-uci-options.md). Stellungs- und Partiehistorie müssen getrennt modelliert werden, damit Wiederholungen und Varianten korrekt bleiben. Chess960 darf nicht stillschweigend wie Standardschach interpretiert werden.

Die Standardzugerzeugung lebt im Kern; die lineare Sitzungshistorie liegt im Game Core und muss für Variantenunterstützung erweitert werden. Der FEN-Syntaxparser prüft ein begrenztes syntaktisches Format; `fromValidatedFen` ergänzt eine strukturelle Plausibilitätsprüfung. Keine der beiden Schnittstellen beweist die schachliche Erreichbarkeit. Er darf nicht als Sicherheits- oder Legalitätsprüfung verwendet werden. Keine öffentliche stabile API zugesichert. Architekturentscheidungen: [ADR](docs/architecture/decisions/0001-foundation.md).

Die UCI-Zugnotation liegt in `core/notation`; sie prüft Ein- und Ausgabe gegen legale Standardzüge. Sie ist unabhängig von einem späteren UCI-Prozessadapter und unterstützt weder Nullzüge noch Chess960.

SAN wird für legale Standardschachzüge in `core/notation` kanonisch erzeugt und strikt gelesen. `core/notation/pgn` verarbeitet eine einzelne begrenzte PGN-Partie und erzeugt einen eigenständigen RAV-Baum mit `chess::Move`-Werten, Kommentaren, NAGs, Tags und Ergebnis. Der Parser verwendet kanonisch/legales SAN statt heuristischer Zugannahmen; die GUI-Verknüpfung und interaktive Variantenverwaltung bleiben getrennte Arbeitspakete. Parserformat und Grenzen siehe [PGN-Protokollnotiz](docs/protocols/pgn.md).

Remisansprüche sind temporäre Ereignisse der linearen `Game`-Sitzung. Ein angekündigter Zug wird geprüft, aber nicht ausgeführt. Vereinbarte Remis und Aufgaben werden als externe Partieergebnisse in Session V2 gesichert; vollständige Variantenpersistenz ist noch nicht implementiert.

Engine-gegen-Engine-Partien verwenden `engine::EngineMatch` mit zwei unabhängigen `UciProcess`-Instanzen. Der Controller serialisiert Suchen je Seite und bindet jede Antwort an Suchgeneration und Stellung; erst ein lokal legalisierter Zug wird an den UI/Game Core zurückgegeben. Recovery sichert die Partie, speichert aber keine Engine-Binärpfade als autostartfähige Kommandos. Nach Wiederherstellung bleibt sie pausiert und lokal, bis beide Engines bewusst neu ausgewählt werden. Siehe [ADR 0009](docs/architecture/decisions/0009-engine-match.md).

Der Zeitkontrollkern in `core/game/time_control` hat keine Qt-Abhängigkeit. Er nimmt monotone Millisekundenwerte entgegen, damit Fischer-Zuschlag, Bronstein-Verzögerung, klassische Perioden, Flagfall und Snapshots deterministisch getestet werden. Das Fenster besitzt den Timer und ruft den Kern regelmäßig auf; UCI-Suchen erhalten `wtime`, `btime`, `winc`, `binc` und bei klassischen Perioden `movestogo`. Die Uhrenauswahl wird im Benutzerprofil gespeichert. Beim Wiederherstellen einer Partie werden vergangene Uhrzeiten nicht aus der Sitzungsdatei rekonstruiert; die gewählte Uhr startet neu, mit sichtbarem Hinweis. Siehe [ADR 0007](docs/architecture/decisions/0007-game-clocks.md).

Die UI lädt über `LanguageController` (`src/ui/i18n/language_controller.h`) wahlweise die Systemsprache, Englisch oder Deutsch (QM-Datei im Build- oder Installationspfad) und aktualisiert die Oberfläche zur Laufzeit über `retranslateUi()`. Die Auswahl wird unter `appearance/language_v1` in `QSettings` gespeichert. Für eine Distribution muss die Übersetzungsdatei mit dem Programm installiert werden.

Der eingebaute Figurensatz wird als Qt-Ressource mit Qt SVG gerendert; der Kern bleibt von Qt SVG unabhängig. Der Satz liegt unter resources/pieces und unter der Projektlizenz.

Der ThemeController verwaltet Anwendungspaletten und speichert die Auswahl in QSettings. System verwendet die beim Start erfasste Qt-Palette; dynamische Systemwechsel werden noch nicht verfolgt. Brettfarben sind unabhängig.

Der lineare Game-Verlauf speichert Position und zugehörigen letzten Zug gemeinsam als Zustand. Die UI leitet daraus die Brettmarkierung ab; der Zustand bleibt ein vorläufiger linearer Verlauf, kein Variantenbaum.

Das Fenster prüft beim Schließen und bei neuer Partie, ob die lineare Sitzung verwerfbare Änderungen enthält. Zusätzlich sichert `SessionStore` (`src/ui/board/session_store.h`) laufende Partien atomar über `QSaveFile` im Qt-unabhängigen versionierten Kernformat `ZELYRA_SESSION_V2` (`src/core/game/session.h/.cpp`, siehe [ADR 0003](docs/architecture/decisions/0003-session-recovery.md)). V2 speichert externe Endresultate; V1-Sitzungen bleiben lesbar. Beim nächsten Start nach einem unerwarteten Abbruch wird die Wiederherstellung angeboten; beschädigte oder unlesbare Sicherungen bleiben erhalten. Eine geordnete Hintergrundwarteschlange verarbeitet Laden, Rekonstruktion, Serialisierung und Datei-I/O; Einzelheiten und Grenzen stehen in [ADR 0004](docs/architecture/decisions/0004-async-recovery.md). Dies ersetzt keine spätere PGN-Speicherung (0.4) oder SQLite-Datenbank (0.6).

Das Brett kann mit einer vorgegebenen Position konstruiert werden; GUI-Sonderfalltests verwenden dies für kontrollierte Stellungen. Die Anwendung startet weiterhin mit der Standardstellung.

Der Game Core speichert die SAN-Darstellung pro linearem Verlaufszustand; das Fenster zeigt die aktuelle Historie in einem andockbaren, nicht interaktiven Bereich. Varianten, persistente Notation und Navigation bleiben spätere Arbeit.

Die Fenstergeometrie und das Qt-Docklayout werden beim bestätigten Schließen unter versionierten QSettings-Schlüsseln gespeichert. Fehlerhafte Werte fallen auf Standardwerte zurück; die Partiehistorie ist davon unabhängig und noch nicht persistent.

Ein optionaler externer python-chess-Prozess dient ausschließlich als unabhängige Testreferenz für SAN; er ist keine Laufzeitabhängigkeit und wird nicht in die Anwendung eingebunden.

Das lokale CMake-Installationsziel verwendet GNUInstallDirs; die Übersetzungssuche berücksichtigt sowohl den Build-Baum als auch einen relativ zum Programm berechneten Installationsdatenpfad. Installationsziele sind keine fertigen Distributionspakete.

Menü und Werkzeugleiste teilen QAction-Instanzen. Der Game Core liefert die Verfügbarkeit von Undo/Redo einschließlich Remisanspruch; das Fenster aktualisiert den Zustand nach jeder Partieveränderung.

FEN-Halbzug- und Vollzugzähler werden als normalisierte Dezimalstrings ohne Integerüberlauf geführt; die numerische Halbzugansicht sättigt für Regelvergleiche. Siehe ADR 0002 einschließlich Importlängengrenze.

Ein isoliertes Testskript startet Weston mit Headless-Backend und Qt-Wayland, ohne die bestehende Desktop-Sitzung zu verändern. Der Lauf nutzt Software-Rendering und synthetische Eingaben; reale Desktopintegrationen benötigen eigene Tests.

Die Erkennung toter Stellungen im Game Core unterscheidet `Outcome::InsufficientMaterial` (reine Materialklassen) von `Outcome::DeadPosition` (mathematisch nachweisbare blockierte König-und-Bauern-Barrieren sowie vollständig erschöpfte kleine Zustandsräume <= 64 Zustände). Allgemeine FIDE-5.2.2-Festungen mit beliebigen Figuren bleiben außerhalb dieser nachweisbaren Teilklassen bewusst konservativ `Ongoing`, um falsch-positive Remiswertungen auszuschließen.
