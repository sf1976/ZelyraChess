# Changelog

## Unveröffentlicht – Ziel 0.1.0

- Lokales Projektgerüst, CMake-Kernbibliothek und erste Architektur- und Entwicklungsdokumentation angelegt.
- Begrenzt syntaktischer FEN-Import/-Export und erster Unit-Test; keine Prüfung der Stellungslegalität.
- Qt-Startpunkt ist ein nicht spielbarer Platzhalter; vollständiger Debug-Build mit Qt 6 und Ninja erfolgreich.
- Erste Standardzugerzeugung mit Sonderzügen und drei Perft-Referenzstellungen ergänzt; vollständige Regelkonformität noch nicht nachgewiesen.
- Skalierbares klickbares Brett mit Auswahl legaler Ziele, Umwandlungsdialog, Drehen und Sitzungsverlauf ergänzt; GUI-Interaktion noch nicht automatisiert geprüft.
- Linearer Game Core mit Undo/Redo und Anzeige ausgewählter Spielend- und Remiszustände; Remisansprüche sind noch nicht ausführbar.
- Optionale strukturelle FEN-Prüfung ergänzt; sie beweist keine Erreichbarkeit.
- Verbindliche Master-Roadmap und GPL-3.0-only nach Bestätigung dokumentiert; Debug-/Release-Presets, Bootstrap-Prüfung, CI-Matrix und Lizenzinventar ergänzt. CI noch nicht ausgeführt.
- Perft-Referenzen um Startstellung Tiefe 1–5 und Kiwipete Tiefe 3 erweitert; zusätzliche Regressionstests für illegale Züge und Rochaderechte.
- Deterministischen Differentialtest für legale Züge gegen ein lokal verfügbares Stockfish ergänzt; Test und CI-Installation sind optional für die Anwendung.
- Deterministischen FEN-Mutationstest und optionalen Core-only-ASan/UBSan-Build ergänzt; Coverage-gesteuertes Fuzzing bleibt offen.
- FEN-Syntaxprüfung lehnt benachbarte Ziffern ab; separater Einstieg zur strukturellen Validierung und zusätzliche Fehlertests ergänzt.
- UCI-Zugnotation für legale Standardschachzüge mit Validierung und Sonderzugtests hinzugefügt; keine Engine-Protokollintegration.
- Strikten kanonischen SAN-Parser und -Formatierer für legale Standardzüge mit Sonderzug- und Mehrdeutigkeitstests ergänzt; keine PGN-Integration.
- Remisansprüche nach dreifacher Wiederholung und 50-Züge-Regel einschließlich angekündigtem Zug, Undo/Redo und Menüaktion ergänzt; Persistenz und GUI-Interaktionstests fehlen.
- Brettbedienung um Drag-and-drop und Tastatur erweitert; erster Qt-Interaktionstest läuft offscreen und lokal unter X11.
- Deutsche Übersetzungen vorhandener UI-Texte, automatisches Laden bei deutscher Systemlocale und Qt-Test ergänzt.
- Eigenen skalierbaren SVG-Figurensatz als Qt-Ressource und Renderprüfung für alle zwölf Figuren ergänzt.
- Projekt und lokale Arbeitskopie auf ZelyraChess umbenannt; GitHub-Repository und lokale Remote-Adresse ebenfalls umbenannt.
