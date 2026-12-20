# ZelyraChess – Benutzerhandbuch

[English](#zelyrachess--user-guide)

## Spielen

Starte **Datei → Neue Partie** und wähle eine lokale Partie, Mensch gegen Engine oder Engine gegen Engine. Für eine Engine-Partie wählst du ein installiertes UCI-Profil aus. Varianten wie Chess960 und Partien ohne Uhr stellst du im selben Dialog ein. [Schachuhr](game-clock.md) · [Partievorgaben](game-presets.md)

Wähle eine Figur und ihr Zielfeld mit der Maus oder ziehe sie. Wenn das Brett den Tastaturfokus hat, bewegst du die Auswahl mit den Pfeiltasten, wählst und ziehst mit der Leertaste und brichst mit Escape ab. Die Zugliste ermöglicht den Wechsel zwischen bereits gespielten Zügen und Varianten. Die Markierung des letzten Zugs und die Hervorhebung des Königs im Schach bleiben auch bei stummem Ton sichtbar.

## Ansicht und Bedienung

Unter **Ansicht → Einstellungen…** speicherst du Anwendungsthema, Figurensätze und Brettfarben. Wähle das Profil für Hauptpartie, Doppelansicht, Trainingsstudio, Eröffnungsberater oder Stellungseditor und prüfe es in der Vorschau. **Ansicht → Sprache** wechselt zwischen Deutsch, Englisch und Systemsprache.

Mit Qt Multimedia findest du im selben Dialog die **Spielsignale** für Zug, Schlagen, Schach und Schachmatt. Neue Profile starten stumm. Wähle die Lautstärke und höre dir die Töne einzeln an. **Speichern** übernimmt die Auswahl für laufende und zukünftige Partien.

Mit Tab und Umschalt+Tab wechselst du den Fokus zwischen Bedienelementen. Strg+Umschalt+M maximiert den aktiven Dialog oder stellt seine normale Größe wieder her. Für größere Darstellung nutze die Anzeige-Skalierung der Linux-Sitzung. Ein Start mit `QT_SCALE_FACTOR=2 zelyrachess` verdoppelt die Qt-Skalierung für diesen Prozess. [Arbeitsbereiche und Tastenkürzel](workspaces.md)

## Analyse, Training und Sammlungen

In der Engine-Verwaltung wählst du ein UCI-Profil aus. Starte die Analyse für die aktuelle Stellung oder die ganze Partie. Bewertungsangaben und angezeigte Varianten beziehen sich auf die ausgewählte Stellung. Der Eröffnungsberater hat ein eigenes Variantenbrett. Das Trainingsstudio verwaltet Übungen, Lernfortschritt und Wiederholungen lokal. [Analyse](analysis.md) · [Eröffnung und Endspiel](../opening-and-endgame.md) · [Training](../training-studio.md)

Öffne **Datenbank → Lokale Datenbibliothek…** für öffentliche Datensätze, signierte Pakete und eigene PGNs. Wähle im **Datenbankregister…** die aktive Sammlung. Für ein bereits gespeichertes signiertes Archiv steht **Datei → Datenpaket installieren…** zur Verfügung. Die installierten Bestände sind offline nutzbar. [Lokale Datenbibliothek](../local-data-library.md)

Unter **Datenbank → Partien suchen …** wählst du Sammlungen für eine gemeinsame Suche aus. Datumsgrenzen verwenden `JJJJ-MM-TT` und die Länge der Hauptvariante wird in Halbzügen angegeben. Ein Klick auf eine Überschrift sortiert alle Treffer, die Seitentasten zeigen weitere Ergebnisse. Über **Spalten** wählst du die sichtbaren Angaben. Mit Strg und Umschalt kannst du mehrere Treffer auswählen und in getrennten Tabs öffnen.

**Filterregel hinzufügen** ergänzt die Grundfilter. Regeln werden von links nach rechts mit **UND**, **ODER** oder **UND NICHT** ausgewertet. Für Kommentar- und Variantenregeln steht `1` für vorhanden und `0` für nicht vorhanden. Ein genau geschriebener PGN-Tag-Name prüft die Anwesenheit, `Name=Wert` prüft den Wert. Gespeicherte Suchen und der Verlauf stellen Quellen, Filter und Sortierung wieder her. Fehlt eine Quelle im Register, überprüfe die Auswahl vor dem Neustart der Suche.

Partie-Tabs schließt du über ihr Schließsymbol oder den Menüpunkt **Partie-Tab schließen**. Ungespeicherte Änderungen lösen eine Rückfrage aus. Nach der letzten Partie erscheint ein leeres Brett.

## Hilfe und Rückmeldungen

Die aktuelle Versionsnummer steht unter **Hilfe → Über ZelyraChess** oder in der Ausgabe von `zelyrachess --version`. Gib bei einer Fehlermeldung Version, Linux-Distribution, X11/Wayland und die Schritte zur Reproduktion an. [Fehler melden](https://github.com/sf1976/ZelyraChess/issues)

# ZelyraChess – User guide

[Deutsch](#zelyrachess--benutzerhandbuch)

## Playing

Open **File → New game** and choose a local game, human versus engine, or engine versus engine. Select an installed UCI profile for an engine game. The same dialog offers Chess960 and untimed play. [Game clock](game-clock.md) · [Game presets](game-presets.md)

Click a piece and its destination or drag it to the destination. With focus on the board, use the arrow keys to navigate, Space to select and move, and Escape to cancel the selection. Use the move history to revisit a move or switch variations. The last move and the king in check are highlighted visually.

## Appearance and navigation

Use **View → Settings…** for the application theme and board appearance. Choose the main game, dual view, training studio, opening advisor, or position editor profile and check it in the preview. Use **View → Language** to switch between English, German and the system language.

With Qt Multimedia, **Game sounds** in the same dialog offers move, capture, check and checkmate sounds. New profiles start muted. Set the volume and preview each sound individually. **Save** applies the selection to current and future games.

Use Tab and Shift+Tab to move between controls. Ctrl+Shift+M maximizes or restores the active dialog. Use the Linux desktop display scale for larger controls. Start with `QT_SCALE_FACTOR=2 zelyrachess` to double Qt scaling for one process. [Workspaces and keyboard shortcuts](workspaces.md)

## Analysis, training and data

Choose a UCI profile in engine management, then analyze the current position or a full game. Engine evaluations and move lines refer to the displayed position. The opening advisor has its own board for exploring variations. The training studio stores exercises, progress and review schedules locally. [Analysis](analysis.md)

Open **Database → Local data library…** for downloadable datasets, signed packages, and your own PGN files. Use the **Database registry…** to select an active collection and save labels or favorites. Use **File → Install data package…** to verify and install an existing signed archive offline. **Database → Database files** provides new collections, copies, backups and restoration into a new file.

Open **Database → Search games…** and select the collections to search together. Dates use `YYYY-MM-DD` and main line lengths use half-moves. Click a heading to sort all matches, or use the page buttons to move through them. Choose which fields appear under **Columns**. Select several results with Ctrl or Shift to open each in a game tab.

**Add filter rule** combines additional rules from left to right with **AND**, **OR**, and **AND NOT**. Comment and variation rules use `1` for present and `0` for absent. A PGN tag name matches its presence, and `Name=value` matches its value. Saved searches and search history restore the sources, filters and sort order. Review the selection when a saved source is missing from the registry.

Close a game tab with its close button or **Close game tab**. The app asks before discarding unsaved changes. Closing the final game returns to a fresh board.

## Help and feedback

Find the application version under **Help → About ZelyraChess** or run `zelyrachess --version`. Include the version, Linux distribution, display server, and steps to reproduce the problem when reporting an issue. [Report an issue](https://github.com/sf1976/ZelyraChess/issues)
