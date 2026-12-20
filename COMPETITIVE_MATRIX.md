# Wettbewerbsvergleich

Stand der Quellenprüfung: 20.12.2026. Die Matrix belegt Funktionsbereiche aus den jeweils verlinkten offiziellen Projektseiten, Handbüchern oder Releases. „Unbekannt“ bedeutet, dass die hier geprüften Quellen die Funktion nicht sicher belegen. Es ist keine Aussage, dass sie fehlt. Plattform und Release können den Funktionsumfang ändern. Vor einem 2.0-/3.0-Vergleich sind konkrete Binärversionen und Betriebssysteme erneut festzuhalten.

Statuswerte: **belegt** = Quelle dokumentiert Funktion; **teilweise** = nur Teilbereich belegt; **unbekannt** = nicht hinreichend belegt. ZelyraChess-Funktionsstand folgt `docs/development/STATUS.md`, nicht dieser Planung.

| Workflow/Funktion | Scid vs. PC 4.27 | Scid (Dokumentation) | ChessBase (offizielle Produkt-/Hilfeseiten) | Fritz (offizielle Produkt-/Hilfeseiten) | Lucas Chess R2 | En Croissant | BanksiaGUI |
|---|---|---|---|---|---|---|---|
| Datenbankverwaltung / mehrere Datenbanken | belegt: Datenbankumschalter, bis zu neun geöffnete Bases laut Menüreferenz | belegt | belegt | teilweise | teilweise | teilweise | unbekannt |
| PGN Import/Export | belegt, inkl. Zeichensatzverbesserungen | belegt | belegt | belegt | belegt | teilweise | teilweise |
| Partie bearbeiten, Kommentare/Varianten | belegt | belegt | belegt | belegt | belegt | teilweise | teilweise |
| Header-/Spieler-/Turniersuche | belegt | belegt | belegt | belegt | teilweise | teilweise | unbekannt |
| Positionssuche | belegt | belegt | belegt, Position/Spieler/Tournament in Live DB | teilweise | teilweise | belegt: absolute/partielle Positionssuche | unbekannt |
| Material-/Figurenmustersuche | belegt | belegt | belegt | teilweise | unbekannt | unbekannt | unbekannt |
| Zugfolgensuche | belegt | belegt | unbekannt | unbekannt | unbekannt | unbekannt | unbekannt |
| Filter kombinieren / gespeicherte Abfragen | belegt: Filter AND/OR/RESET und Suchdateioptionen | belegt | teilweise | teilweise | unbekannt | unbekannt | unbekannt |
| Statistik / Spieler- und Turnierberichte | belegt: Tree, Graphen, Ratings | belegt | belegt | teilweise | belegt: Performance rating in R2-Release-Notes | teilweise | unbekannt |
| Eröffnungsbaum / Buchvergleich | belegt | belegt | belegt | teilweise | teilweise | teilweise | unbekannt |
| Engineanalyse / Multi-Engine | belegt | belegt | belegt | belegt | belegt | belegt: Multi-engine analysis | unbekannt |
| Automatische Partiekommentierung | belegt: Annotation-Funktion | belegt | teilweise | belegt | belegt | teilweise | unbekannt |
| Dublettenerkennung / Bereinigung | teilweise: Wartungs-/Compact-Funktionen belegt, Dublettenworkflow hier nicht verifiziert | teilweise | unbekannt | unbekannt | unbekannt | unbekannt | unbekannt |
| Kompaktierung / Datenbankwartung | belegt | belegt | unbekannt | unbekannt | teilweise | unbekannt | unbekannt |
| Batchanalyse | teilweise | belegt | teilweise | belegt | belegt | teilweise | unbekannt |
| Integritätsprüfung / Reparatur | teilweise | teilweise | unbekannt | unbekannt | unbekannt | unbekannt | unbekannt |
| Geschwindigkeit / Skalierung | „huge databases“ als Projektbeschreibung, keine vergleichbaren Messwerte | keine vergleichbaren Messwerte | Produktbehauptungen ohne gemeinsame Messsuite | keine gemeinsamen Messwerte | keine gemeinsamen Messwerte | keine gemeinsamen Messwerte | keine gemeinsamen Messwerte |
| Offline-Nutzung | belegt für lokale DB-/Engineworkflows, Internetfeatures separat | belegt | teilweise, Live DB online | teilweise | belegt für lokale Bereiche | belegt für lokale Analyse/DB-Funktionen | unbekannt |
| Plattform | Linux in Projekt-/Buildangaben; aktuelle Binärverfügbarkeit vor Test prüfen | Linux/Unix dokumentiert | konkrete aktuelle Builds prüfen | konkrete aktuelle Builds prüfen | Plattformpakete releaseabhängig | cross-platform laut Projekt | unbekannt |

## Quellen

- Scid vs. PC Projektseite und Funktionsliste: [offizielle Projektseite](https://scidvspc.sourceforge.net/index.html)
- Scid-vs.-PC Suche: [Suchhandbuch](https://scidvspc.sourceforge.net/doc/Searches.htm)
- Scid-vs.-PC Datenbankliste und Mehrfachauswahl: [Game List](https://scidvspc.sourceforge.net/doc/GameList.htm)
- Scid-vs.-PC Sortierung, Kompaktierung und Performancehinweise: [Sorting Databases](https://scidvspc.sourceforge.net/doc/Sorting.htm)
- Scid-vs.-PC Menüreferenz: [Main Menus](https://scidvspc.sourceforge.net/doc/Menus.htm)
- ChessBase/Fritz Produktunterschiede: [ChessBase Support](https://en.chessbase.com/support-kb/content/details/278/Differences%20Fritz%20ChessBase)
- Aktuelle Fritz-Produktübersicht: [Fritz Produktseite](https://shop.chessbase.com/en/shopping_advisor_Fritz)
- Lucas Chess Quellprojekt und R2-Releases: [Repository](https://github.com/lukasmonk/lucaschessR2), [Releases](https://github.com/lukasmonk/lucaschessR2/releases)
- En Croissant Funktionen und Lizenz: [Repository](https://github.com/franciscoBSalgueiro/en-croissant)
- BanksiaGUI: vor dem Matrix-Release eine konkrete offizielle Funktions-/Versionsquelle erfassen; Felder bleiben bis dahin unbekannt.

## Vergleichsprotokoll für 2.0/3.0

Für jede geprüfte Funktion sind Version, Betriebssystem, Build, Datenbestand/Hash, Schritte, erwartetes Ergebnis, Ist-Ergebnis, Messlaufzahl und Artefakt zu erfassen. Scid-vs.-PC-Parität darf nur für die festgelegten zentralen Workflows behauptet werden, wenn alle Pflichtfälle in gleicher Daten-/Suchsemantik bestanden wurden. „Unbekannt“ wird nicht als „fehlt“ umgedeutet. Geschäfts-/Aboangebote von ChessBase und Fritz sind separat von lokal/offline vorhandenen Funktionen auszuweisen.
