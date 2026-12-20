# Arbeitsbereiche und Sitzungsprofile

[English](#workspaces-and-session-profiles)

Unter **Ansicht → Arbeitsbereiche** stehen drei Anordnungen zur Verfügung:

- **Studio-Layout** lädt die Standardanordnung mit Brett, Zugliste und Analyseleiste.
- **Brettfokus** blendet die Docks aus und lässt Brett, Werkzeugleiste und Uhr verfügbar.
- **Partieanalyse-Layout** öffnet die Zugliste und das Register **Partie** mit Bewertungsgraph und Analyseaktionen.

Mit **Sitzungsprofil speichern…** legst du eine eigene Anordnung unter einem Namen ab. Das Profil speichert Fenstergeometrie, Dockpositionen, das gewählte Analyseregister, Brettfarbe, Statusleiste und Tastenkürzel. Über **Sitzungsprofile** lädst du den gespeicherten Stand. Beim normalen Schließen speichert ZelyraChess zusätzlich die zuletzt genutzte Anordnung. Geöffnete Partien folgen der bestehenden Sitzungswiederherstellung.

Unter **Ansicht → Tastaturbelegung…** wählst du einen Befehl und drückst sein neues Kürzel. Funktionstasten sowie Kombinationen mit Strg, Alt oder Meta stehen zur Verfügung. Bei einem Konflikt zeigt der Dialog die betroffenen Befehle. Mit **Tastenkürzel löschen** entfernst du die Belegung, mit **Standard wiederherstellen** kehrst du für diesen Befehl zur Werksbelegung zurück.

Unter **Arbeitsbereiche** kannst du das Hauptfenster verschieben oder die Analyse auf einem Bildschirm als eigenes Fenster öffnen. Unter Wayland bestimmt der Compositor die tatsächliche Platzierung. [Qt-Fensterdokumentation](https://doc.qt.io/qt-6/qwindow.html#setScreen)

Die Analyseleiste zeigt unter **Eröffnung** den erkannten ECO-Eintrag, unter **Endspiel** den lokalen Syzygy-Status und unter **Training** den markierten Partiezug. Jedes Register öffnet die zugehörigen Werkzeuge.

# Workspaces and session profiles

Open **View → Workspaces** to choose a layout:

- **Studio layout** restores the standard arrangement of the board, move history, and analysis panel.
- **Board focus** hides the docks while keeping the board, toolbar, and clocks available.
- **Game analysis layout** opens the move history and the **Game** tab with its evaluation graph and analysis controls.

Use **Save session profile…** to give your layout a name. The profile stores window geometry, dock positions, the analysis tab, board colors, status bar visibility, and keyboard shortcuts. Choose a saved arrangement under **Session profiles**. Closing ZelyraChess also saves the most recent arrangement. Open games follow the existing session recovery workflow.

Under **View → Keyboard shortcuts…**, select a command and press its new shortcut. Use function keys or combinations with Ctrl, Alt, or Meta. The editor identifies conflicting commands before applying changes. **Clear shortcut** removes an assignment, and **Restore default** restores the default for that command.

Under **Workspaces**, you can request a display for the main window or open analysis as a separate window on a display. On Wayland, the compositor controls the final placement. [Qt window documentation](https://doc.qt.io/qt-6/qwindow.html#setScreen)

The **Opening** tab shows the recognized ECO entry, **Endgame** shows the local Syzygy status, and **Training** shows the selected move. Each tab links to the corresponding tools.
