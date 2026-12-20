# Architektur

Ziel sind unabhängige Module mit expliziten Schnittstellen. `zelyrachess_core` benötigt keine Qt-Widgets; die GUI soll Positionen darstellen und Aktionen an den Kern delegieren. Engine-Prozesse kommunizieren asynchron über UCI; Datenbank- und Importarbeit gehören in Hintergrundaufgaben. Geplante Module sind keine implementierten Funktionen. Das erste UCI-Modul `zelyrachess_engine` kapselt einen asynchronen `QProcess`-Adapter (`src/engine/uci/uci_process.*`); Protokollzustände, lokale Programmauswahl, ein einfaches Analyse-Dock sowie dynamisches Einlesen und Validieren von UCI-Optionen sind integriert. Optionswerte werden enginebezogen lokal gespeichert. Fake-Engine-Tests prüfen Erkennung, Werteprüfung, Speicherung und Wiederanwendung. Die Engine-Ausgabe wird vor der Zuganzeige erneut gegen die analysierte Stellung geprüft. Details siehe [ADR 0005](docs/architecture/decisions/0005-uci-process.md) und [ADR 0006](docs/architecture/decisions/0006-uci-options.md). Stellungs- und Partiehistorie müssen getrennt modelliert werden, damit Wiederholungen und Varianten korrekt bleiben. Chess960 darf nicht stillschweigend wie Standardschach interpretiert werden.

Der Qt-freie Kern verwaltet Schachstellungen und legale Züge. `Position` trägt den Variantentyp; Chess960-Startstellungen werden per Scharnagl-Index erzeugt, Shredder-FEN-Dateirechte erkannt und Rochadezüge als eigenständige Züge mit Zielfeldmarkierung ausgeführt. Der FEN-Syntaxparser prüft ein begrenztes syntaktisches Format; `fromValidatedFen` ergänzt strukturelle Plausibilität, beweist aber keine schachliche Erreichbarkeit. Architekturentscheidungen: [ADR](docs/architecture/decisions/0001-foundation.md) und [Chess960-Notation](docs/architecture/decisions/0013-chess960-encoding.md).

Die UCI-Zugnotation liegt in `core/notation` und prüft Ein- und Ausgabe gegen legale Züge der Stellung. Standardschach-Rochade bleibt König-zu-Zielfeld; Chess960-Rochade verwendet bei `UCI_Chess960` König-zu-Turm-Ausgangsfeld. Engine-Suchen aktivieren die Variante nur, wenn die Engine eine boolesche Option gleichen Namens meldet. Nullzüge werden nicht unterstützt.

SAN wird für legale Standard- und Chess960-Züge kanonisch erzeugt und strikt gelesen; Rochade bleibt `O-O`/`O-O-O`. `core/notation/pgn` verarbeitet eine einzelne begrenzte PGN-Partie und erzeugt einen eigenständigen RAV-Baum mit `chess::Move`-Werten, Kommentaren, NAGs, Tags und Ergebnis. Chess960-PGN verlangt `Variant`, `SetUp` und FEN; unbekannte Varianten werden abgewiesen. Parserformat und Grenzen siehe [PGN-Protokollnotiz](docs/protocols/pgn.md).

Remisansprüche sind temporäre Ereignisse der linearen `Game`-Sitzung. Ein angekündigter Zug wird geprüft, aber nicht ausgeführt. Vereinbarte Remis und Aufgaben werden als externe Partieergebnisse in Session V2 gesichert; vollständige Variantenpersistenz ist noch nicht implementiert.

Engine-gegen-Engine-Partien verwenden `engine::EngineMatch` mit zwei unabhängigen `UciProcess`-Instanzen. Der Controller serialisiert Suchen je Seite und bindet jede Antwort an Suchgeneration und Stellung; erst ein lokal legalisierter Zug wird an den UI/Game Core zurückgegeben. Recovery sichert die Partie, speichert aber keine Engine-Binärpfade als autostartfähige Kommandos. Nach Wiederherstellung bleibt sie pausiert und lokal, bis beide Engines bewusst neu ausgewählt werden. Siehe [ADR 0009](docs/architecture/decisions/0009-engine-match.md).

Der Zeitkontrollkern in `core/game/time_control` hat keine Qt-Abhängigkeit. Er nimmt monotone Millisekundenwerte entgegen, damit Fischer-Zuschlag, Bronstein-Verzögerung, klassische Perioden, Flagfall und Snapshots deterministisch getestet werden. Das Fenster besitzt den Timer und ruft den Kern regelmäßig auf; UCI-Suchen erhalten `wtime`, `btime`, `winc`, `binc` und bei klassischen Perioden `movestogo`. Die Uhrenauswahl wird im Benutzerprofil gespeichert. Beim Wiederherstellen einer Partie werden vergangene Uhrzeiten nicht aus der Sitzungsdatei rekonstruiert; die gewählte Uhr startet neu, mit sichtbarem Hinweis. Siehe [ADR 0007](docs/architecture/decisions/0007-game-clocks.md).

Die UI lädt über `LanguageController` (`src/ui/i18n/language_controller.h`) wahlweise die Systemsprache, Englisch oder Deutsch (QM-Datei im Build- oder Installationspfad) und aktualisiert die Oberfläche zur Laufzeit über `retranslateUi()`. Die Auswahl wird unter `appearance/language_v1` in `QSettings` gespeichert. Für eine Distribution muss die Übersetzungsdatei mit dem Programm installiert werden.

Der eingebaute Figurensatz wird als Qt-Ressource mit Qt SVG gerendert; der Kern bleibt von Qt SVG unabhängig. Der Satz liegt unter resources/pieces und unter der Projektlizenz.

Der ThemeController verwaltet Anwendungspaletten und speichert die Auswahl in QSettings. System verwendet die beim Start erfasste Qt-Palette; dynamische Systemwechsel werden noch nicht verfolgt. Brettfarben sind unabhängig.

Der lineare Game-Verlauf speichert Position und zugehörigen letzten Zug gemeinsam als Zustand. Die UI leitet daraus die Brettmarkierung ab; der Zustand bleibt ein vorläufiger linearer Verlauf, kein Variantenbaum.

Das optionale „Partie teilen“ serialisiert den Game-Variantenbaum über `core/notation/game_pgn::formatGamePgn` und anschließend ausschließlich über den bestehenden `formatPgn`-Serializer. `services/pgn_share_protocol` baut den JSON-Umschlag, begrenzt die vollständige Anfrage auf 32 KiB und wertet die API-Antwort aus; `GameWindow` sendet sie nach öffentlicher Einwilligung asynchron mit Qt Network. Redirects werden nicht automatisch verfolgt, Viewer-Links werden auf HTTPS und `zelyra.eu` begrenzt. Das aktuelle Game-Modell enthält noch keine Partiekommentare oder benutzerdefinierten PGN-Tags.

Das Fenster prüft beim Schließen und bei neuer Partie, ob ungespeicherte Änderungen verworfen würden. `SessionStore` sichert jeden Partietab atomar im Qt-unabhängigen Sitzungsformat. V4 speichert Variantenbaum, gewählten Knoten, Ergebnisse und Schachvariante; V1–V3 bleiben lesbar. Geordnete Hintergrundaufgaben verarbeiten Laden, Rekonstruktion, Serialisierung und Datei-I/O. Beschädigte Sicherungen bleiben erhalten. Dies ersetzt keine PGN-Dateiverwaltung oder SQLite-Datenbank.

Das Brett kann mit einer vorgegebenen Position konstruiert werden; GUI-Sonderfalltests verwenden dies für kontrollierte Stellungen. Die Anwendung startet weiterhin mit der Standardstellung.

Der Game Core speichert Partien als Variantenbaum; Undo/Redo und Recovery erhalten Abzweigungen. Das Fenster zeigt den Baum in einer andockbaren Zugliste. Die Hauptfolge bleibt linksbündig ausgerichtet; Nebenvarianten sind als solche markiert und eingerückt.

Die Fenstergeometrie und das Qt-Docklayout werden beim bestätigten Schließen unter versionierten QSettings-Schlüsseln gespeichert. Fehlerhafte Werte fallen auf Standardwerte zurück; die Partiehistorie ist davon unabhängig und noch nicht persistent.

Ein optionaler externer python-chess-Prozess dient ausschließlich als unabhängige Testreferenz für SAN; er ist keine Laufzeitabhängigkeit und wird nicht in die Anwendung eingebunden.

Das lokale CMake-Installationsziel verwendet GNUInstallDirs; die Übersetzungssuche berücksichtigt sowohl den Build-Baum als auch einen relativ zum Programm berechneten Installationsdatenpfad. Installationsziele sind keine fertigen Distributionspakete.

`database::Database` ist ein Qt-freier SQLite-Adapter, getrennt vom Schachkern und der GUI. `PRAGMA application_id` identifiziert ZelyraChess, `PRAGMA user_version` versioniert das Schema. Jede Migration läuft in einer Transaktion und die SQL-Dateien werden beim Build eingebettet. Backup und Restore verwenden `sqlite3_backup`, eine geprüfte temporäre Datei und atomare Dateiersetzung; Restore erwartet ein geschlossenes Zieldokument. Der 0.6.1-PGN-Import und die 0.6.2-Metadatensuche verwenden vorbereitete SQLite-Statements; Suchprädikate bestehen aus festen Fragmenten und alle Nutzereingaben werden gebunden. Import und Suche laufen synchron in der Datenbank-API, daher gehören größere Aufträge in Hintergrundthreads und nicht in den GUI-Thread.

Menü und Werkzeugleiste teilen QAction-Instanzen. Der Game Core liefert die Verfügbarkeit von Undo/Redo einschließlich Remisanspruch; das Fenster aktualisiert den Zustand nach jeder Partieveränderung.

FEN-Halbzug- und Vollzugzähler werden als normalisierte Dezimalstrings ohne Integerüberlauf geführt; die numerische Halbzugansicht sättigt für Regelvergleiche. Siehe ADR 0002 einschließlich Importlängengrenze.

Ein isoliertes Testskript startet Weston mit Headless-Backend und Qt-Wayland, ohne die bestehende Desktop-Sitzung zu verändern. Der Lauf nutzt Software-Rendering und synthetische Eingaben; reale Desktopintegrationen benötigen eigene Tests.

Die Erkennung toter Stellungen im Game Core unterscheidet `Outcome::InsufficientMaterial` (reine Materialklassen) von `Outcome::DeadPosition` (mathematisch nachweisbare blockierte König-und-Bauern-Barrieren sowie vollständig erschöpfte kleine Zustandsräume <= 64 Zustände). Allgemeine FIDE-5.2.2-Festungen mit beliebigen Figuren bleiben außerhalb dieser nachweisbaren Teilklassen bewusst konservativ `Ongoing`, um falsch-positive Remiswertungen auszuschließen.

Das Qt-freie `zelyrachess_database`-Target kapselt SQLite mit versioniertem Schema, transaktionalen Migrationen und validiertem atomarem Backup/Restore. Details: [ADR 0019](docs/architecture/decisions/0019-sqlite-schema-and-atomic-backups.md). Der 0.6.1-Importer nutzt den Qt-freien PGN-Kern, OpenSSL EVP SHA-256, vorbereitete SQLite-Statements und begrenzte Batch-Transaktionen. Die 0.6.2-Suche ergänzt kombinierbare Metadatenfilter und stabile begrenzte Pagination. Beide Dienste sind noch nicht mit einem GUI-Datenbankarbeitsbereich verbunden. Details siehe [ADR 0020](docs/architecture/decisions/0020-streaming-pgn-import.md).

Das 0.7.0-Target `zelyrachess_opening` bleibt ebenfalls Qt-frei und nutzt den bestehenden legalen PGN-/SAN-Parser. Es indexiert Lichess-CC0-Eröffnungspositionen per Zobrist-Bucket und prüft danach die kanonische Position exakt; `PgnImportOptions` nimmt einen optionalen ECO-Classifier entgegen und erhält gültige explizite PGN-Tags. Datensatzherkunft und Entscheidung stehen in [ADR 0036](docs/architecture/decisions/0036-eco-opening-catalog.md).

Das persönliche Repertoiremodell liegt ebenfalls im Qt-freien `zelyrachess_opening`-Target. Der Datenbankadapter für Gegnervorbereitung liegt getrennt in `zelyrachess_opening_analysis`: er streamt SQLite-PGNs und verbindet sie mit dem Repertoiremodell, ohne den Regelkern oder den Engine-Manager von Datenbank-/Repertoireabläufen abhängig zu machen. GUI-Aufrufe laufen in einem Worker und liefern ausschließlich beobachtete Häufigkeiten, keine Enginebewertungen.



Die Polyglot-Buchverwaltung und die Analyseberater verwenden den vorhandenen Eröffnungs-, SQLite- und Syzygy-Kern. Die Oberfläche bindet statische Buchgewichte und separat beschaffte Partiestatistik an die aktive Brettstellung. Die erweiterte Endspielansicht zeigt legal geprüfte Root-Alternativen. Details in [ADR 0042](docs/architecture/decisions/0042-opening-advisors.md).

Ab Version 0.9.8 wird das Standard-Polyglot-Buch aus gepinnten CC0-Lichess-Referenzlinien reproduzierbar gebaut, im Programm eingebettet und für beschreibbare Nutzung beim ersten Öffnen atomar in den Benutzerbereich kopiert. Die Standardinstallation enthält Syzygy-WDL/DTZ-Dateien für drei- und vierfigurige Stellungen; nur bei nicht vorhandener Benutzerkonfiguration wird der gebündelte Pfad automatisch ergänzt. Quellen, Datei-Hashes und getrennte Datenrechte sind versioniert. Größere optionale Tablebase-Pakete brauchen vor Bewerbung einen eigenen Hash-geprüften GUI-Installationsweg; der PGN-Paketinstaller kann sie noch nicht installieren. Details in [ADR 0043](docs/architecture/decisions/0043-bundled-opening-and-endgame-data.md).
Die Turnierplanung liegt als separates Qt-unabhängiges Target `zelyrachess_tournament` unter `src/tournament`. Feste Spielpläne und ergebnisabhängige Runden verwenden dieselben Teilnehmer- und Partie-IDs; das Modul startet keine Engine-Prozesse. Paarungsregeln, Ressourcenbegrenzung und Grenzen stehen in [ADR 0040](docs/architecture/decisions/0040-tournament-planning.md).

Das Engine-Labor ergänzt den Planer um einen getrennten Qt-Core-Dienst für atomare Turnierdateien, CPU-/Adressraumlimits und legal validierte UCI-/CECP-Partien. Ergebnisübernahme und Autosave laufen in einem Hintergrundauftrag; die GUI zeigt Vorschau, bestätigte Daten und Status. Die Qt-freie Statistik kennt keine Engine-Prozesse oder Dateien. Siehe [Engine-Labor](docs/tournament-lab.md).

Das Trainingsstudio trennt regelbasierte Lösungen und Wiederholungsplanung im Qt-freien Modul von Profil-I/O, UCI-Worker und Qt-Widgets. Profil und Lernhistorie haben ein atomar gespeichertes, versioniertes lokales Format. Das Trainingsbrett hat eine eigene Partiestellung. Siehe [ADR 0041](docs/architecture/decisions/0041-local-training-studio.md).

## Database Studio 1.3–3.0 – Architekturleitplanken

Die geplante professionelle Datenbankplattform erweitert das bestehende `database`-Modul. Sie führt keine ORM-Schicht und keine alternative Primärdatenbank ein. SQLite und versionierte SQL-Dateien bleiben maßgeblich. Konkretisierte Reihenfolge, Messplan und offene Formatprüfungen stehen in [`docs/DATABASE_ROADMAP.md`](docs/DATABASE_ROADMAP.md).

- Ein gemeinsamer fachlicher Partie-/Variantenkern wird von Editor, Suche, Analyse, Eröffnung und Training verwendet. UI-Widgets greifen nicht direkt auf Tabellen zu.
- Query-Eingaben werden in typisierte Bedingungen übersetzt und als gebundene Parameter ausgeführt. Hash-/Signaturindizes reduzieren Suchkandidaten, sie ersetzen keine exakte Stellungsprüfung.
- Lesezugriffe und Schreibtransaktionen bleiben getrennt. Lange Importe, Indexläufe und Batchanalysen sind Jobs mit Fortschritt, Abbruch, Resume-Identität und begrenztem Speicher. GUI wartet nicht synchron auf DB oder Engine.
- Ursprungs-PGN, Nutzernotizen, automatisch erzeugte Kommentare und Enginebefunde sind getrennte Daten. Analyseprovenienz umfasst mindestens Enginekennung/-version, relevante Dateien/Netze soweit verfügbar, Optionen, Budget, Position und Zeit.
- DB-Vereinigung, Namensnormalisierung und Reparatur werden zunächst als Vorschlag mit Konflikten/Backup ausgewiesen. Massenänderungen sind transaktional und protokolliert oder schreiben in ein neues Ziel.
- Große Datenbanken werden erst nach Benchmark auf festgelegter Hardware zugesagt. SQLite FTS5, R-Tree, DuckDB, Parquet und proprietäre/weitere DB-Formate bleiben Evaluationspunkte mit explizitem Fallback und Lizenzprüfung.
