# Funktions-Roadmap 0.1–3.0

Diese Matrix macht die vom Projektverantwortlichen festgelegten Mindestfunktionen zu verbindlichen Produktzielen. Sie ergänzt die technische Phasen-Roadmap in [`ROADMAP.md`](../ROADMAP.md); sie ersetzt weder Release-Gates noch den verifizierten Stand in [`STATUS.md`](development/STATUS.md).

Der erweiterte Zielkatalog – einschließlich KI-Assistent, Varianten, Wissenschaft, Online-Diensten, Hardware und Automatisierung – ist nach Releasephasen in [`ADVANCED_FEATURE_ROADMAP.md`](ADVANCED_FEATURE_ROADMAP.md) aufgeteilt.

## Statusregeln

- **Vorhanden** bedeutet, dass die Funktion im aktuellen Quellstand integriert ist. Veröffentlichungsstatus und Umfang stehen in `STATUS.md`.
- **Teilweise** bedeutet: Grundlage existiert, aber mindestens ein geforderter Benutzerablauf oder Randfall fehlt.
- **Geplant** bedeutet: noch kein abgeschlossenes, verifiziertes Arbeitspaket.
- Nur tatsächlich getestete und integrierte Funktionen werden in der Statusdatei als fertig bezeichnet. Feature-Ziele sind keine Behauptungen über aktuelle Konkurrenzprodukte.
- Ältere Formate, Engines, Online-Dienste und Hardware benötigen eine Lizenz-, Sicherheits- und Interoperabilitätsprüfung, bevor Unterstützung zugesagt wird.

## Verbindlicher Umfang nach Entwicklungsphase

| Bereich | Aktuelle Grundlage | Roadmap-Ziel |
|---|---|---|
| Schachregeln, Varianten, FEN/PGN, Zugliste, Undo/Redo | Vorhanden; genaue Abdeckung und bekannte Grenzen in `STATUS.md` | 0.1–0.4 robust halten; 1.0 Regel-, Wiederherstellungs- und Kompatibilitätsaudit |
| Mensch–Mensch, Mensch–Engine, Engine–Engine, Spielseite, Neustart, Uhrmodelle | Basis in 0.3 vorhanden | 0.3–0.4 vervollständigen; 1.0 alle Spielabläufe und Wiederherstellung Ende-zu-Ende abnehmen |
| Engine-Einstellungen, Stärke, Pondering und Analyse | UCI-Grundlage und Analysefunktionen vorhanden | 0.2/0.5; Spielhinweise und menschliche Profile bis 0.9/1.5; Ressourcenvergleich bis 2.x |
| PGN-Datenbanken, Filter, Suche, Batch-Analyse, Paketinstallation | Basisteile in 0.6 vorhanden | 0.6–0.7 weiterentwickeln; skalierbare professionelle Datenbankarbeit 1.x–2.x |
| Eröffnungsbücher, Repertoire, Endspieltabellen | ECO/Polyglot-Grundlagen in 0.7 vorhanden | 0.7–1.4; Onlinequellen bleiben optional |
| Trainings-, Lern- und Spielerstatistik | Engine-Analyse ist Grundlage | 0.9–1.5, anschließend Trainer- und Schülerworkflows in 2.x |
| Verteilte Analyse, Plugins, elektronische Bretter, Plattformen | geplant | 1.6–1.9 als isolierte Plattformdienste, produktionsreif bis 3.0 |

## 0.1–0.4: zuverlässiges Spielen und Partiearbeit

- Schachregeln: legale Züge, Schach/ Matt/ Patt, Wiederholung, Remisregeln, Umwandlung, Rochade und en passant einschließlich Standardschach und Chess960. Anspruchsremis und automatisch eintretende Remisfälle bleiben unterscheidbar.
- Spielarten: Mensch gegen Mensch, Mensch gegen Engine und Engine gegen Engine; Farb-/Seitenwahl, Neustart, Aufgabe und Remisangebot. Grundlegende Modi sind in 0.3 verankert.
- Zeit: zeitloses Spiel, klassische Gesamtbedenkzeit, Fischer-Inkrement und Bronstein-Verzögerung mit benannten Blitz-, Schnell- und Turniervorgaben in [1.0.4](development/issues/1.0.4.md). Feste Zugzeit bleibt Teil des Zielkatalogs. Mehrstufige Kontrollen und Anzeige des Zeitverbrauchs folgen in 1.4.1.
- Partiefluss: Züge aufzeichnen, Partie speichern/laden, Unterbrechung und Fortsetzung, Wiederherstellung nach Absturz; Zugrücknahme und -wiederholung müssen mit Variantenbaum, Partieergebnis und Uhrzustand konsistent bleiben.
- Brett und Notation: Brett drehen, Zugnavigation, ausgewählte Stellung anzeigen, Haupt- und Nebenvarianten, Kommentare, NAGs, Zwischenablage für Notation und FEN. Bedienung per Maus und Tastatur.
- Stellungseingabe: Figuren setzen/entfernen, Brett leeren/Grundstellung herstellen, Zugrecht, Rochaderechte und en-passant-Feld prüfen; FEN importieren/exportieren und aus einer legalisierten Stellung eine Partie starten.
- Zugvorschläge, Spielfehlerwarnungen und Premove im lokalen Spiel gegen Engine sind getrennte, abschaltbare Hilfen. Premove prüft den vorgemerkten Zug erst nach dem Enginezug gegen die neue Stellung und wird in [ZC-0.7.7](development/issues/0.7.7.md) umgesetzt.
- Vorgabepartien: eigene Startstellungen, Materialvorgaben, legale Vorgabezüge und lokale Bibliothek in [1.0.5](development/issues/1.0.5.md). Spielmodus, Engine-Farbe und Spielstärke können unabhängig gewählt werden.

## 0.5–0.7: Analyse, Datenbank, Eröffnungen und Endspiele

- Analyse: Live-, Einzelstellungs-, Zug-, Partieabschnitts- und Vollpartieanalyse; Hintergrundaufträge mit Pause/Fortsetzen/Abbruch; MultiPV, Einzelvariante und parallele Engines. Ergebnisse zeigen Stellungsperspektive, Bewertungstyp, Hauptvariante, Tiefe, Zeit, Knoten und Knoten/s, sofern die Engine diese Daten liefert.
- Analyse-Steuerung: Analyse für Weiß/Schwarz oder ausgewählte Abschnitte, Zug-Ausschlüsse, begrenzte Zeit/Tiefe, Fehlergrenze und Shootout-Modus. Engine-Ausgaben und abgeleitete Statistiken sind als solche zu kennzeichnen.
- Engine-Vergleich/Triple Brain: Mehrere unabhängig konfigurierte Engines vergleichen; eine spätere Triple-Brain-Ansicht kombiniert Hauptengine, Gegenprüfung und unabhängige Kontrollanalyse mit sichtbarer Provenienz, niemals als einheitliches Engine-Ergebnis.
- Analysebefunde: bessere Alternativen, Fehler-/Chancenklassifikation, Matt- und Drohungsanalyse, Zugbewertungen, Grafiken/Partieprofil und exportierbare Kommentare/Varianten. Rückwärtsanalyse und Batchanalyse von Stellungsdateien erhalten eigene Aufträge.
- PGN/EPD: PGN-Import/-Export und Partiebearbeitung sind Kernfunktionen. EPD-Import/-Export ist für 1.0.6 mit Operations-Whitelist und Parserlimits geplant. CBF bleibt bis zur Lizenz- und Formatprüfung **offen**; kein proprietäres Format wird ohne Rechteprüfung zugesagt.
- Datenbanken: erstellen/öffnen/schließen, mehrere Sammlungen, Import/Export, bearbeiten/löschen, Sortierung, kombinierte Filter, Spieler-/Turnier-/Ort-/Datum-/Runden-/Ergebnis-Metadaten, automatische Partienspeicherung und Wiederherstellung. Unbegrenzte Dateigröße wird nicht versprochen: Grenzen und Skalierung werden durch Benchmarks und Speicherformatversionen bestimmt.
- Eröffnungen: Polyglot lesen/schreiben, lokale Bücher erstellen/laden/bearbeiten/importieren/exportieren, Einträge bereinigen/optimieren und Partien übernehmen; Baum, ECO, Zugwahrscheinlichkeiten und W/D/L-Statistiken. Buchauswahl und Bearbeitungsoberfläche werden in 0.7.x/1.x integriert.
- Online-Eröffnungsdaten sind optionale Adapter mit API-Limits und Datenschutzkontrolle; Offlinebücher bleiben vollständig nutzbar. Lernfunktion, Tiefe, Neuerungen und Repertoirelücken folgen in 0.7.2/1.1–1.4.
- Endspiele: Syzygy lokal mit WDL/DTZ, Zugempfehlung und 50-Züge-Kontext in 0.7.4. Shredderbases und Nalimov werden erst nach Prüfung von Lizenz, Verfügbarkeit, Format und Weiterverbreitung eingeordnet. Online-Tablebases sind optional; Ergebnisse und Quellen werden sichtbar gekennzeichnet.

## 0.8–1.0: Turnier, Training und vollständiger erster Produktumfang

- Engine-Turniere: Round Robin, Gauntlet, K.-o., Schweizer System; mehrere Engines, einstellbare Partienzahl/Zeitkontrolle, automatischer Farbwechsel, Eröffnungspositionen/-paare, Ergebniserfassung, Tabellen, Autosave/Wiederanlauf und PGN/CSV-Berichte.
- Ressourcenplanung: parallele Partien nur innerhalb eines angezeigten CPU-/RAM-Budgets; Abweichungen erfordern explizite Nutzerauswahl. SPRT, LOS, Konfidenzintervalle und Elo-Schätzung enthalten dokumentierte statistische Annahmen.
- Training: Trainer-Modus mit optionaler Warnung vor Fehlern, Zugvorschlägen, Ziel-Elo/Spielstärke, automatischer Anpassung und simulierten menschlichen Profilen. Interne Schätzungen werden nie als FIDE-Elo ausgegeben.
- Übungen: Taktik, Matt, Eröffnung, Endspiel, Variantenberechnung und eigene Fehler; alternative korrekte Lösungen, persistenter Fortschritt, Wiederholungsplan und adaptive Schwierigkeit. Engine-generierte Aufgaben benötigen Qualitätsprüfung.
- 1.0-Abnahme: die elementaren lokalen Spielmodi, Zeitkontrollen, Pausieren/Fortsetzen, Speichern/Laden, Partieprotokoll, Stellungseditor, Engine-Konfiguration, Live-/Partieanalyse und PGN-Datenverwaltung funktionieren zusammenhängend und sind Ende-zu-Ende getestet. Nicht fertige Profi- oder Online-Funktionen werden im 1.0-Handbuch klar benannt.

## 1.1–1.9: professionelle Arbeitsabläufe und Erweiterungen

- 1.1–1.4: Arbeitsbereich-Presets und eigene Fensterlayouts; Eröffnungsberater, Bibliothekslernen, Repertoire- und Gegnerberichte; EPD; zusätzliche Analyse-Steuerung, Shootout, Engine-Wechsel ohne Verlust der Analysekonfiguration; lokale Trainingspläne.
- Engine-Profile: beliebig viele UCI-Engines installieren/hinzufügen, entfernen, auswählen und pro Engine Optionen, Hash, Threads, Elo-/Stärkegrenzen, Tiefe und persistente Profile verwalten. UCI-Optionen bleiben dynamisch. „Lernfunktionen“ werden nur unterstützt, soweit Engine und Lizenz sie ausdrücklich anbieten.
- Spielsimulation: Engine-Stärke, Elo-Begrenzung und Fehlerprofile sind Engine-Funktionen, keine garantierte Spielstärke. Menschliche Simulation darf nur auf dokumentierten Profilen und reproduzierbaren Einstellungen beruhen.
- Mehrfenster/Ansichten: Brett, Notation, Analyse, Uhr, Zugstatistik und Partieprofil als ein-/ausblendbare, anpassbare Panels; skalierbare Figuren, Brettfarben, Hintergrund, Animation, Sound und optionale Zugansage. Stumme/animierte Bedienung bleibt barrierearm konfigurierbar.
- Updates: automatische Updateprüfung bleibt optional und lädt nur nachvollziehbare signierte Releases; Installation erfordert klare Vorschau und erlaubt Rollback. Der lokale GitHub-Updater aus 0.7.5 wird nicht stillschweigend als unbeaufsichtigte Selbstinstallation verwendet.
- 1.6–1.9: lokale/verteilte Worker, priorisierte Analyseaufträge, TLS/Auth, isolierte Plugin-Prozesse und versioniertes SDK; DGT zunächst über ein dokumentiertes Gerät mit Zugabgleich und Wiederverbindung. Auto232 ist als historische Schnittstelle zu bewerten; Umsetzung nur, wenn unterstützte Hardware/Protokolle und ein testbarer Bedarf feststehen.

## 2.0–3.0: skalierbare Plattform und Vergleich

- 2.0: standardisierte Vergleichstests für Spielen, Analyse, Datenbank, Turnier, Training und Repertoire; dokumentierte Benchmark-Hardware, Versionen, Wiederholungen und Nutzeraufgaben.
- 2.1–2.6: Großdatenbanken, Muster-/Positionssuche, Identitätsbereinigung, Gegnerdossiers, Trainerbibliotheken, druckbare Analyseberichte und optional verschlüsselte Synchronisierung.
- 2.7–2.9: Windows-/macOS-Port nur nach Erhalt der Linux-Qualität; stabile SDK- und Import-/Export-Schnittstellen. Portable Eröffnung-/Analysepakete und CSV-Export von Stellungstests werden hier durch dokumentierte Formate erweitert.
- 3.0: integrierte Plattform für Spieler, Trainer, Datenbankanwender und Engine-Entwickler mit stabilen Upgradepfaden, vollständiger Dokumentation, geprüften Lizenzhinweisen und veröffentlichter Funktions-/Wettbewerbsmatrix. Ziel ist eine belastbare Alternative; Überlegenheit wird nur für tatsächlich gemessene Workflows behauptet.

## Lizenz- und Machbarkeitsvorbehalte

- Stockfish, Leela Chess Zero, GNU Chess, Figuren-/Brettgrafiken und Datenbestände erhalten getrennte Herkunfts- und Lizenznachweise. Installation externer Engines erfolgt aus nutzerkontrollierten Quellen.
- PGN ist das bevorzugte offene Partieformat. CBF, Shredderbases, Nalimov und Auto232 werden nicht automatisch als frei, verfügbar oder redistributierbar angenommen.
- Online-Eröffnungs- und Tablebaseabfragen, Lichess-/Chess.com-Importe und Synchronisation sind optionale Netzwerkfunktionen. Es gibt keine Engine-Hilfe für laufende fremde Online-Partien.
- Funktionsumfang und Veröffentlichungsrechte sind getrennte Prüfpunkte: ein lokal unterstütztes Austauschformat bedeutet keine Berechtigung, dessen Daten oder Parsercode mitzuliefern.
