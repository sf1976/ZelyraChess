# ADR 0044 · Arbeitsbereiche und gespeicherte Sitzungsprofile

## Entscheidung

Benannte Sitzungsprofile speichern die Qt-Fenstergeometrie und den Dockzustand, die Kennung des Analyseregisters, Anzeigeeinstellungen und Tastenkürzel. Die Profilbibliothek verwendet eigene versionierte QSettings-Schlüssel. Die vorhandenen Fenster- und Dock-Schlüssel bleiben für den zuletzt verwendeten Zustand zuständig. Die Partie-Wiederherstellung verwendet weiterhin ihre eigenen Dateien.

Tastenkürzel werden als portabler Qt-Text unter stabilen Aktionskennungen gespeichert. Ein Profil kann einzelne Befehle ungebunden lassen. Vor dem Anwenden prüft die Oberfläche Kollisionen einschließlich gemeinsamer Präfixe mehrteiliger Sequenzen. Beschädigte Dockzustände werden beim Laden durch den vorherigen Fensterzustand ersetzt.

Profile speichern Bildschirmnamen zusätzlich zur Qt-Geometrie. Unter X11 werden unerreichbare Fenster auf die verfügbare Fläche eines vorhandenen Bildschirms zurückgeführt. Unter Wayland behandelt ZelyraChess die Bildschirmauswahl als Anfrage an den Compositor. [Qt-Fensterdokumentation](https://doc.qt.io/qt-6/qwindow.html#setScreen)

Die Fachregister verwenden den bestehenden ECO-Katalog, die asynchrone Syzygy-Anzeige und den Trainingsdialog. Diese Fachfunktionen behalten ihre bestehenden Menüzugänge.
