# Erweiterte Funktions-Roadmap bis 3.0

Diese Roadmap ordnet den erweiterten Wunschkatalog des Projektverantwortlichen in überprüfbare Ausbaustufen ein. Sie ergänzt [`FEATURE_ROADMAP.md`](FEATURE_ROADMAP.md) und [`ROADMAP.md`](../ROADMAP.md). Die Liste beschreibt Ziele, keine bereits verfügbaren Funktionen. Jede Zusage bleibt an Arbeitspakete, Lizenzprüfung und Release-Gates gebunden.

## 1. Erweiterte Schachanalyse

- **0.5:** vorhandene Multi-Engine-, MultiPV-, WDL-, Graph-, Partieanalyse-, Fehlerklassifikations-, Cache- und fortsetzbare Queue-Grundlagen weiterführen.
- **1.4.4–1.5.6:** ausgewählte Abschnitte/Züge, Zug-Ausschlüsse, Shootout, kritische Stellungen, Matt-/Drohungssuche, Engine-Gegenprüfung und nachvollziehbare Konsensanzeige. Kein einzelner Konsenswert darf abweichende Engine-Urteile verdecken.
- **0.9–1.5:** taktische und strategische Fehlermotive, verpasste Gewinne/Mattkombinationen, menschliche gegen Engine-Züge, Prozent-WDL und verständliche Stellungsprofile; Bewertungsunsicherheit und Suchbudget sichtbar machen.
- **1.5:** Stellungsmerkmale und Visualisierung von Aktivität, Bauernstruktur, Königssicherheit, kontrollierten/gefährdeten Feldern und Angriff/Verteidigung; Heatmaps nur bei erklärbarer Datenherkunft.
- **1.6–1.7:** verteilte Analyse auf mehreren Rechnern mit Jobs, Ressourcenplan, Wiederaufnahme und authentifizierter verschlüsselter Verbindung.
- **1.2/2.1:** Datenbank-Batchanalyse, Ähnlichkeit und Wiederverwendung des persistenten Cache; „unbegrenzte“ Parallelität wird durch Nutzer-/Hardwarebudget begrenzt.

## 2. KI-Schachassistent

- **1.5.0–1.5.1:** offline verfügbare, überprüfbare Erklärungsschicht aus konkreten Stellungsmerkmalen und legalen Engine-Varianten; Zug- und Strategieerklärungen, Erläuterung von Bewertungen und Alternativen.
- **1.5.2–1.5.3:** optionale lokale oder externe Sprachmodelle, Partiekommentare, Zusammenfassungen, Lektionen, Trainingspläne und Dialog über Stellungen. Jede Variante wird von einer Schachengine beziehungsweise dem Regelkern geprüft; Unsicherheit wird ausgewiesen.
- **2.x–3.0:** Spielstärke-adaptive Erklärungen, Schwachstellenanalyse, Eröffnungsstudien, Sprachsteuerung und Sprachausgabe nur mit expliziter Einwilligung, lokaler Datenschutzoption und dokumentierter Barrierefreiheit.
- Cloud-KI ist niemals erforderlich. Externe Anfragen legen vor dem Senden Datenumfang und Ziel offen. Ohne valide Schachprüfung werden Textvorschläge nicht als korrekte Züge oder Fakten dargestellt.

## 3. Schachlernen, Bücher, Prüfungen und Ausbildung

- **0.9 – vorhanden:** lokales Trainingsprofil, Taktik/Matt/Eröffnung/Endspiel, PGN-Repertoireübungen, Zugreviews, Wiederholungsplan, Fortschritt, adaptive Enginepraxis. Details in [trainings-studio.md](training-studio.md).
- **1.5 – Lernzentrum:** vorhandenes Studio zusammenführen mit Kurskatalog, Lernpfaden, Einstufung, Themenzielen, wiederholbaren Lektionen und verständlichen nächsten Schritten. Absolute Anfänger beginnen mit Bedienung und Regeln. Fortschritt und Aufgaben bleiben lokal und funktionieren offline.
- **1.5 – Trainingsformen:** Taktikmotive, Mattbilder, Kandidatenzüge, Variantenberechnung, Verteidigung, Angriff, Bauernstrukturen, Strategie, Eröffnungen, Endspiele, Visualisierung, Blindschach, Koordinaten und Zeitmanagement. Jede Aufgabe hat legale Antworten und eine belegte Herkunft.
- **1.5 – interaktive Schachbücher:** Kapitel, Text, PGN-Zugbaum, Kommentare, Diagramme, Übungen, Suche, Lesezeichen und private Notizen. Varianten werden auf dem bestehenden Brett nachgespielt und nach Bestätigung zur Analyse oder zum Training übernommen. EPUB wird mit konkreten, lizenzierten Schachbüchern evaluiert.
- **1.5 – Prüfungen und Diplome:** reproduzierbare und versionierte Fragenpools, Zeitlimits, Gewichtung, Teilpunkte, Einstufung und Fehlerberichte. Konfigurierbare Stufen vom Bauerndiplom bis Meisterdiplom sind eigene ZelyraChess-Nachweise und geben keine Verbands- oder FIDE-Anerkennung vor.
- **1.6 – persönlicher Trainer:** eigene Partien können mit Zustimmung des Nutzers in nachvollziehbare Schwächen und Aufgaben umgewandelt werden. Ein Plan zeigt, welche Partie- und Enginebelege eine Empfehlung begründen. Enginewerte werden als Schätzung mit Suchbedingungen und Unsicherheit angezeigt.
- **2.4 – Trainer und Vereine:** lokale Schüler-/Gruppenprofile, Hausaufgaben, gemeinsame Lernpläne, Kursbibliotheken und Trainerbewertung. Rollen, Sicherung, Datenexport und vollständige Löschung werden im lokalen Mehrbenutzerbetrieb geklärt.
- **2.6–3.0 – optionaler Austausch:** versionierte Lernpakete und optionale Verteilung/Synchronisierung mit Rechten, Quellen und Konflikten. Kein Pflichtkonto und keine Cloudvoraussetzung.
- Kurse zum Regelwissen, zur Eröffnung und zum Endspiel ergänzen Lehrziele, Übung, Wiederholung und Prüfungsvorbereitung. Lösungen, Themen und Lehrbehauptungen werden gegen den Schachkern, referenzierte Enginebedingungen und Quellen geprüft.
- Elo-Prognosen, Abzeichen und Spielstile sind optionale, klar definierte Auswertungen. Ratingprognosen sind keine offizielle Wertungszahl. Spieler- oder historische Profile behaupten keine authentische Nachbildung.

**Quellen und Rechte:** Neue Kurse folgen den Lernschritten in [learning-sources.md](development/learning-sources.md). Vor Import sind konkretes Werk, Version, einzelne Bestandteile, Lizenz, Attribution, Sprache und territoriale Geltung einzeln zu prüfen. Kostenloses Herunterladen belegt keine freie Weitergabe.

## 4. Professionelle Schachdatenbank

Die verbindliche Datenbankreihenfolge und die Source-basierte Scid-vs.-PC-Matrix stehen in [`DATABASE_ROADMAP.md`](DATABASE_ROADMAP.md) und [`COMPETITIVE_MATRIX.md`](../COMPETITIVE_MATRIX.md). Dieser erweiterte Zielkatalog ergänzt diese Releasezuordnung und führt keine parallele Datenbankimplementierung ein.

- **0.6:** SQLite, mehrere Datenbanken, PGN-Import/-Export, Metadatenfilter, Stellungssuche, Batchanalyse, Dubletten, Backups und versionierte Schema-Upgrades.
- **1.0.6/1.x:** EPD, Volltext, Spieler-/Turnierstatistik, automatische ECO-Zuordnung, Namen-Normalisierung mit Korrekturvorschau, Datenbankzusammenführung, Hintergrundindex und Fehlerprotokoll.
- **1.2:** Komprimierung, schnellere Indizes und datenbankübergreifende Suche auf realen Profilen.
- **2.1–2.2:** Millionen- bis Großdatenbank-Workflows, Ähnlichkeits-, Bauernstruktur-, Manöver- und Taktikmotifsuche, Datenbereinigung und historische Elo-Verläufe.
- PostgreSQL/MariaDB werden erst nach reproduzierbarem Benchmark und konkretem Mehrbenutzerbedarf ergänzt; SQLite bleibt Standard für lokale Offline-Nutzung. Verschlüsselung, Porträts und automatische Aktualisierung benötigen klare Schlüssel-/Datenquellenregeln und explizite Einstellungen.
- Für Importkorrekturen zeigt die Anwendung Änderungen nachvollziehbar und reversibel an; sie überschreibt Originaldateien nicht stillschweigend.

## 5. Professionelles Eröffnungsmanagement

- **0.7:** ECO, Transpositionen, Polyglot-Grundlagen und Statistiken; GUI-Buchverwaltung und interaktiver Baum folgen nach dem Datenpaketkatalog in 0.7.10.
- **0.7.2/1.1–1.4:** getrennte und mehrere persönliche Weiß-/Schwarzrepertoires, Lücken-/schwache Varianten-Erkennung, Zugumstellungen, Buchvergleich, Import/Export, Versionierung, Buchtiefe, Statistiken nach Elo/Zeitraum/Bedenkzeit und Eröffnungslernen.
- **1.4/2.3:** Gegnerpräferenzen, gegnerbezogene Vorbereitung, Eröffnungsfallen/-neuerungen/-seltene Varianten und Empfehlungen aus lokaler Datenbank plus Engine.
- **2.x:** visuelle Eröffnungskarten und automatischer Buchgenerator; statistische Stichprobengröße/Quelle ist in jeder Ansicht sichtbar.
- CTG wird nur nach rechtlicher und technischer Prüfung unterstützt; Polyglot/offene Formate haben Vorrang. Online-Eröffnungsdaten sind optionale Adapter.

## 6. Erweiterte Endspielfunktionen

- **0.7.4/0.7.12:** Syzygy lokal, WDL/DTZ, 50-Züge-Kontext, optimale Züge, automatische Abfrage und Dateiverwaltung.
- **1.x–2.x:** Erkennung theoretischer Ergebnisse, Endspielklassifizierung, Zugzwang-/kritische-Felder-Visualisierung, Generator und Simulation/Training gegen perfekte Tablebase-Züge.
- Sieben-Steine-Unterstützung hängt von installierten Dateien und Ressourcen ab und wird nicht allein durch GUI-Unterstützung garantiert.
- Nalimov, Gaviota und Shredderbases sowie DTM werden anhand offizieller Lizenz-/Formatquellen einzeln bewertet. Onlineabfragen und automatische Downloads benötigen Einwilligung, Quelle, Bandbreiten- und Rechtehinweise. Keine Tablebase-Dateien ohne explizite Weiterverbreitungsrechte bündeln.

## 7. Engine-Verwaltung der nächsten Generation

- **0.2:** UCI-Prozessisolation, dynamische Optionen, Profile, Threads/Hash/MultiPV, Chess960, Fehlererkennung und kontrollierter Neustart sind die Basis.
- **0.6.5–1.x:** nachvollziehbarer Engine-Katalog und Downloadmanager, Signatur-/Hashprüfung und optionale Nutzerinstallation; Stockfish, LC0 und Maia bleiben externe Engines mit jeweils eigener Lizenz, Quelle und Funktionsunterstützung.
- **0.8.4/1.x:** CECP/XBoard als separater Adapter mit Fake-Engine-Tests.
- **1.6–1.8:** Remote-Engines und isolierte Worker, Authentifizierung, TLS, Auftrags- und Ressourcengrenzen.
- CPU-/GPU-/Engine-Benchmarks, Affinität, NUMA, Multi-GPU, Temperatur, Energie und Hardwareoptimierung werden erst nach Referenzhardware und Messinstrumenten geplant; keine Hardwaresteuerung ohne Nutzereinwilligung.
- Sandbox und Engine-Optionen müssen pro Plattform klar dokumentierte Grenzen haben. SSH-Anbindung ist ein optionaler Adapter, nicht Teil des Offline-Kerns.

## 8. Professionelle Engine-Turniere

- **0.8:** Round Robin, Doppelrundenturnier, Schweizer System, K.-o., Gauntlet, Paarungen, Farbwechsel, Eröffnungsrotation, parallele Partien, Wiederaufnahme, Live-Status und PGN/CSV-Berichte.
- **0.8.3–0.8.5:** Elo, LOS, Konfidenzintervalle, SPRT und dokumentierte statistische Methoden; alternative Glicko-2/BayesElo-/Pentanomialauswertungen werden als eigene, referenzgeprüfte Verfahren geführt.
- **1.6–2.x:** verteilte Turniere, hardwarebereinigte Tests und automatische Ranglisten; Hardware, Engine-Build, Optionen und Eröffnungen müssen im Bericht festgehalten werden.
- **2.x:** Liga-/Saison-/Auf- und Abstiegssystem, Liveübertragung sowie PDF/HTML/JSON/CSV-Berichte.
- Keine Statistik wird ohne Stichprobe und Annahmen als sichere Spielstärkeaussage ausgegeben.

## 9. Online-Schach und Netzwerke

- **1.3:** optionale Lichess-/Chess.com-Importe abgeschlossener eigener Partien, Studien oder Aufgaben nur im Rahmen der jeweiligen APIs und Nutzungsbedingungen.
- **1.6–1.7/2.6:** LAN-/private Worker- und Synchronisationsdienste nach Authentifizierungs-, Verschlüsselungs- und Konfliktkonzept.
- **2.x–3.0, Machbarkeitsprüfung vor Umsetzung:** Online-Freundschaftspartien, Fern-/Korrespondenzschach, Zuschauer, Turniere, Livepartien und plattformübergreifende Statistiken erfordern offizielle Schnittstellen, Serverbetrieb oder Partner und explizite Datenschutz-/Moderationsregeln.
- Engineanalyse bleibt in Online-Partien technisch und in der Bedienung regelkonform getrennt; keine unerlaubte Unterstützung während einer laufenden Partie gegen Dritte.
- Cloud-Synchronisierung, Live-Großmeisterdaten und Online-Spiel sind niemals Voraussetzung für lokale Nutzung.

## 10. Zusätzliche Schachvarianten

- **0.4.3:** Chess960 ist bereits Grundlage.
- **2.9–3.0:** zuerst Architektur-/Interoperabilitätsprüfung für weitere etablierte Varianten über separate Variantenregeln und passende externe Engineadapter (zum Beispiel Fairy-Stockfish nach Lizenzprüfung).
- Crazyhouse, Atomic, Antichess, Horde, Racing Kings, Three-Check, King of the Hill, Capablanca, Seirawan, Bughouse, Groß-/Minischach und Double Fischer Random benötigen jeweils eigene Regel-, PGN-, Engine- und Testpakete.
- Benutzerdefinierte Brettgrößen, Figurenbewegungen und Siegbedingungen sind ein SDK-/Plugin-Ziel jenseits der ersten Varianten; ohne stabile regelbasierte Erweiterungsschnittstelle kein Versprechen vor 3.0.
- Varianten werden nur dann als unterstützt geführt, wenn Core, Notation, Speichern/Laden, Partieende und Enginekompatibilität abgedeckt sind.

## 11. Moderne Benutzeroberfläche

- **0.1–1.0:** native Qt-Oberfläche, Linux, Wayland/X11, HiDPI, 2D-Brett, Themes, SVG-Figuren, Fensterlayouts, Tabs, Dockpanels, Zuganimation und Tastatur/Maus.
- **1.1–1.4:** mehrere Bretter/Partien, Multi-Monitor, Einzelfenster-/Fokus-/Präsentationsmodus, individuelle Tastaturbelegung, Farbenblindheits- und Screenreader-Verbesserungen.
- **1.5–2.x:** Visualisierungshilfen und interaktive Varianten; globale Suche/Befehlspalette nach UX- und Accessibility-Review.
- **2.7/2.8:** Windows/macOS-Ports nach bestandenem Linux-Qualitätsgate.
- 3D-Brett, Touchoptimierung und automatische Themewechsel werden nach plattformspezifischen Prototypen entschieden; der native 2D-Workflow bleibt erste Priorität.

## 12. Wissenschaftliche Schachanalyse

- **1.5:** nachvollziehbare Maße für Mobilität, Material, Raum/Zentrum, Bauernstruktur, Königssicherheit und Figurenkoordination, verbunden mit legalen Varianten und Engine-Provenienz.
- **1.5–2.3:** Stellungsähnlichkeit, Spielstil, taktische/strategische Genauigkeit, Zeitmanagement, Centipawn-Loss und Komplexität. Menschliche Zugwahrscheinlichkeiten und Spielstile sind statistische Modelle mit dokumentierter Datenbasis, keine objektiven Wahrheiten.
- **2.9–3.0:** exportierbare Rohdaten und stabile Python-/Jupyter-Schnittstelle, wenn Kern-APIs versioniert sind.
- Bewertungsmodelle und neuronale Scores werden getrennt dargestellt; Vergleichbarkeit erfordert identische Positionen, Suchbedingungen und dokumentierte Engineversionen.

## 13. Spieler- und Gegnervorbereitung

- **1.4:** lokale Gegnerprofile und Eröffnungsberichte aus ausgewählten Datenbanken.
- **2.2–2.4:** normalisierte Spieleridentitäten, Eröffnungspräferenzen, Fehler-/Zeitnot-/Endspielstatistiken, gegnerbezogene Übungen und Vorbereitungsberichte.
- **2.x–3.0:** Spielstil-Simulation und Vergleiche mit historischen Meistern nur bei ausreichend großen, rechtlich nutzbaren und qualitätsgeprüften Partiedaten.
- Jede Statistik nennt Zeitraum, Partienzahl, Quelle, Filter und Unsicherheit. Persönliche Daten werden lokal verwaltet, sofern der Nutzer keine Synchronisierung einschaltet.

## 14. Hardwareintegration

- **1.9:** erstes DGT-Modell als dokumentierter Treiber mit Zugabgleich, Wiederverbindung und ausgewiesenem Hardwaretestumfang.
- **2.9–3.0:** weitere DGT-/Chessnut-/Millennium-/USB-/Bluetooth-/Netzwerkbretter und elektronische Uhren nach Protokoll- und Geräteprüfung; keine pauschale Kompatibilitätszusage.
- **2.x–3.x:** ARM64/Raspberry Pi, externe Displays und ressourcenschonender Modus nach CI-/Paketnachweis.
- Kamera, Foto-/Screenshot-/Buchstellungserkennung und OCR sind nachgelagerte Forschungsarbeit jenseits des 3.0-Gates, mit manueller Korrektur und Konfidenzanzeige.

## 15. Export und Veröffentlichung

- **0.4/0.6:** PGN und FEN; **1.0.6/1.x:** EPD und CSV.
- **1.x–2.x:** JSON, HTML, SVG/PNG, druckbare Partie-/Trainingsberichte und Diagramme; Austauschdaten erhalten versionierte, dokumentierte Schemata.
- **2.x–3.0:** PDF/LaTeX/Markdown, interaktive HTML-Bretter, Repertoire-/Buch-/Turnierberichte und QR-Codes für Stellungen.
- GIF/MP4-Partieanimation und Buchgenerator erst nach stabilen Exportvorlagen und reproduzierbarer visueller Ausgabe; keine Assets ohne Lizenznachweis.

## 16. Erweiterbarkeit und Automatisierung

- **1.6–1.8:** modulare Pluginarchitektur, versioniertes Prozessprotokoll/SDK, isolierte Erweiterungen und dokumentierte Beispiele.
- **2.9:** stabile öffentliche Plugin- und Import-/Export-Schnittstellen, Kompatibilitätstests und Sicherheitsmodell.
- **3.0:** Kommandozeilen-/Headless- und Python-Schnittstelle für Analyse-/Turnier-/Datenbankjobs, falls Schnittstellen stabil sind.
- Lua, REST/WebSocket, Marktplatz, Makros, Webhooks, Docker und Remote-Servermodus sind optionale spätere Erweiterungen und benötigen Berechtigungs-, Authentifizierungs- und Versionskonzepte.
- Keine ungeprüfte Plugin-Ausführung im Hauptprozess; keine Shell-Interpolation von Nutzereingaben.

## 17. Datenschutz und Datensicherheit

- **Grundprinzip ab 0.1:** vollständige Offline-Nutzung, keine Registrierung, kein Abonnement, keine verpflichtende Telemetrie, lokale Dateien, Backups und Sitzungswiederherstellung.
- **0.6/1.0:** Integritätsprüfung, wiederherstellbare Datenbank-Upgrades, automatische und manuelle Sicherung sowie absturzsichere Partienspeicherung.
- **2.6:** optionale Synchronisierung, Konfliktauflösung und verschlüsselte Übertragung. Ende-zu-Ende-Verschlüsselung, Nextcloud/WebDAV benötigen getrennte Bedrohungsmodelle und Tests.
- Verschlüsselung lokaler Datenbanken und inkrementelle Backups werden als Opt-in mit dokumentiertem Schlüsselverlust-/Wiederherstellungsverhalten umgesetzt.

## 18. Open-Source-Infrastruktur

- **Bereits verbindlich:** GPL-3.0-or-later für eigene Programmteile, öffentlicher Quellcode, Offlinekern, offene Schnittstellen und Dateiformate mit dokumentiertem Versionsstand.
- **0.1–1.0:** automatisierte Tests, Regression, Dokumentation, reproduzierbare Buildanleitung, Debian-/Flatpak-/AppImage-Pakete und Lizenzinventar.
- **1.x–2.x:** RPM/Arch-Pakete, stabiler SDK- und Übersetzungsprozess, Community-Beiträge und signierte Releases nach eingerichteter Schlüsselverwaltung.
- **2.x–3.0:** Nightly Builds/LTS nur mit Wartungskapazität und Supportpolitik; vollständige SBOM, Drittanbieterhinweise und reproduzierbare Paketnachweise.
- Keine Lizenz- oder Drittanbieterkomponente wird durch die Projektlizenz pauschal umetikettiert.

## Priorisierte Alleinstellungsmerkmale

Die folgenden Arbeitsspuren erhalten bei konkurrierenden Features Vorrang, weil sie das Produktziel besonders direkt stärken:

1. enginegeprüfte, nachvollziehbare Stellungserklärungen und persönliches Training aus eigenen Fehlern (1.5–2.4)
2. schnelle, verlässliche Offline-Datenbank mit offen lizenzierten Paketen (0.6–2.2)
3. Repertoire- und Gegnervorbereitung mit belegbaren Statistiken (0.7–2.3)
4. reproduzierbare Engine-Turniere und verteilte Analyse (0.8–1.7)
5. sichere, prozessisolierte Erweiterungen und offene Automatisierung (1.8–3.0)
6. professionelle Stellungsvisualisierung, ohne Erklärungen oder Bewertungen als sichere Fakten auszugeben (1.5–2.0)
7. uneingeschränkter Offlinekern mit optionalen Online- und Sync-Adaptern

„Shredder/Fritz/ChessBase übertreffen“ bleibt ein überprüfbares Produktziel. Feature-Listen allein reichen dafür nicht; Versionen, Plattformen, Hardware, Daten und Aufgaben müssen für den Vergleich dokumentiert sein.

## Ergänzende Funktionsbereiche 19–34

### 19. Professioneller Partieeditor — 0.4, 1.0–1.2

0.4 liefert PGN-Baum, Varianten, Drag-and-drop sowie Undo/Redo. Bis 1.0 folgen robuste Bearbeitungs-/Wiederherstellungstests, NAGs und Kommentare; 1.1–1.2 ergänzen Partieversionen, Notizen/Lesezeichen, Vorlagen, Variantenvergleich und Kopieren/Zusammenführen zwischen Partien. Automatische Zusammenführung erkennt semantisch identische Linien, zeigt Konflikte vor Änderungen und erhält eine rückgängig machbare Historie. „Unbegrenzt“ bedeutet keine willkürliche UI-Grenze; verfügbarer Speicher und Sicherungsrichtlinie bleiben maßgeblich. Formatierte/mehrsprachige Kommentare und Diagramme nutzen dokumentierte PGN-Erweiterungen oder versionierte Zusatzdaten, damit Exportdaten nicht still verloren gehen.

### 20. Intelligente Analyseverfahren — 0.5, 1.5–1.7

1.4.4–1.5.6 ergänzen Abschnittsprofile, Fehlersuche und Gegenprüfung. 1.5 ordnet Wendepunkte, einzige Gewinn-/Remiszüge, erzwungene Linien, Opfer, Dauerschach und Phasenwechsel anhand legaler Varianten und Stellungsmerkmale ein. Festungen, prophylaktische/stille Züge, praktische Spielbarkeit, Fehlertoleranz und Horizont-Effekte erhalten Konfidenz/Unsicherheit statt pauschaler Gewissheit. Automatische Vertiefung bei instabiler oder widersprüchlicher Bewertung, Prioritäten und reproduzierbare Profile werden in 1.5–1.7 umgesetzt; Engine-Version, Netz, Optionen, Buch-/Tablebase-Nutzung, Limits und Hardwarekontext werden als Provenienz gespeichert.

### 21. Persönliche Schachbibliothek — 1.4, 2.4–3.0

1.4 erlaubt lokale Studien, Favoriten, Tags und thematische Partiensammlungen. 2.4 verknüpft freigegebene digitale Buchmetadaten, Partien, Eröffnungen, Stellungen und eigene Studien; 3.0 kann daraus ein durchsuchbares persönliches Lexikon und Wissenssammlungen machen. PDF/EPUB werden zunächst als lokale Referenzdateien verwaltet; Extraktion/OCR ist ein separater Schritt. Volltexte, Illustrationen und veröffentlichte Eigenbücher sind nur mit passenden Rechten importier- oder exportierbar. Automatische Sammlungen und Konzept-Wissensgraph werden erst nach prüfbarer Ähnlichkeits-/Konzeptdefinition ausgebaut.

### 22. Professionelle Turnierverwaltung für Menschen — 2.1–3.0

2.x plant Teilnehmer, Vereine/Mannschaften, Kalender, Paarungen, Rundenturniere, Schweizer System, Mannschaftsaufstellungen, Bretter, Ergebnisse, Tabellen und Drucklisten. Feinwertungen (Buchholz, Sonneborn-Berger, Fortschritt) erhalten referenzgeprüfte Tests; TRF-Import/-Export und Liveübertragung folgen nach Standards-/Rechteprüfung. 3.0 bewertet Integration von DWZ/FIDE-Elo, Leistung, Urkunden, Partieformularen und historischen Archiven. Offizielle Wertungsberechnung oder Verbandskonformität wird erst zugesagt, wenn aktuelle Regeln, Datenzugang und Zertifizierungsbedarf geklärt sind.

### 23. Realistische Computerspieler — 0.9, 1.5–2.4

0.9 stellt verfügbare Engine-Stärke-/Zeitoptionen in transparenten Profilen ein. 1.5–2.4 ergänzt aggressive, defensive, taktische, positionelle und risikobezogene Profile nur soweit die Engine dies kontrollierbar unterstützt. Spielphasenstärke, Fehlerverteilung, Zeitnot und Eröffnungspräferenzen müssen reproduzierbar sein. Historische Spielstile, lernende Gegner und automatische Anpassung bleiben Forschung bis ausreichend Partiedaten, Rechte und Evaluation vorliegen. Profile sind Spielmodi, keine Garantie menschlicher Authentizität.

### 24. Erweiterte Eröffnungsforschung — 0.7, 1.4, 2.3

0.7 liefert ECO/Transpositionen/Polyglot-Grundlagen. 1.4 ergänzt vollständige Hierarchie, historische Datenfilter, Repertoireabdeckung und widersprüchliche Linien. 2.3 untersucht Trends, Neuerungen, unerforschte Varianten, typische Mittel-/Endspiele, Aufwand- und Stilprofile sowie Benachrichtigungen aus lokal gepflegten Daten. Statistiken nennen Quellen, Zeitfenster, Bedenkzeit, Elo-Schnitt, Partienzahl und Konfidenzintervalle. Automatische Studienaktualisierung ist opt-in und erstellt erst einen prüfbaren Änderungsvorschlag.

### 25. Schachkomposition und Problemschach — nach 3.0, Forschungsmodul

Problem- und Kompositionsregeln sind von Partie-Schach getrennt zu behandeln. Matt-in-N, Hilfs-/Selbstmatt, Märchenschach, Retroanalyse, Beweispartien, Dual-/Nebenlösungs- und Eindeutigkeitsprüfung benötigen spezialisierte Generatoren/Engines und eigene Testkorpora. Erst nach einem sicheren Varianten-/Plugin-SDK ist ein isoliertes Modul für Komposition, Schwierigkeitsbewertung, Sammlungen und Heft-Export vorgesehen. Keine Gültigkeitsgarantie ohne geprüfte Referenzengine.

### 26. Erweiterte Datenbankanalyse — 1.2, 2.1–2.2

1.2 ergänzt gespeicherte Abfragen und schnelle Metadaten-/Zugfolgensuche. 2.1–2.2 erweitert diese um transpositionsunabhängige Linien, Opfer, Mattbilder, Rochade, Umwandlung, Manöver, Bauernhebel/-strukturen, Freibauern, offene Linien, Läuferfarben, Bewertung, Partiephase und Zeitnot. Grafischer Query-Editor und Datenbanküberwachung bauen auf versionierten, abbrechbaren Suchaufträgen auf. Komprimierte PGNs streamen in begrenztem Speicher. Jede importierte Quelle behält Herkunft, Lizenz und Abrufdatum. Datenbankserver-übergreifende Suche bleibt optional und folgt erst nach Backend-Benchmarks.

### 27. Schach-Engine-Entwicklungswerkzeuge — 2.0–3.0

2.x ergänzt UCI-/CECP-Protokollmonitor, interaktive Konsole mit Argumenttrennung, Kompatibilitäts- und Perft-/Divide-Tests, Zuggenauigkeit, Test-Suiten, Build-/Versionsverwaltung und reproduzierbare Benchmarks. 3.0 stellt versionierte Testprofile und Datenexport bereit. Texel/SPSA-Tuning, Selbstspiel, NNUE-Training und Parameteroptimierung sind separate ressourcenintensive Forschungsjobs mit Engine-Lizenz-/Buildprüfung, Ergebnisprovenienz und Schutz vor unkontrollierter Codeausführung; sie sind nicht Teil eines grundlegenden GUI-Releases.

### 28. Verteiltes Hochleistungsrechnen — 1.6–2.0

1.6 führt lokale Worker und Prioritäten ein; 1.7 fügt authentifizierte Netzwerk-Worker, TLS, Leases, Wiederholungen und gemeinsame Cacheprovenienz hinzu. 2.0 entwickelt zentrale/dezentrale Topologien, plattformübergreifende Worker, Leistungsprofile, Liveüberwachung und Energieprofile. Autoerkennung, Überhitzungsschutz und Leerlaufplanung erfordern ausdrückliche Plattform-/Sensorunterstützung und Nutzereinstellung. Worker erhalten ausschließlich begrenzte Jobs; Engineversionen und Netzwerke bleiben pro Ergebnis nachvollziehbar.

### 29. Zusammenarbeit und Mehrbenutzerbetrieb — 2.6–3.0, optional

2.6 ist zunächst verschlüsselte Synchronisierung eigener Bibliotheken mit Konfliktauflösung. Gemeinsame Studien, Partiebearbeitung, Repertoires, Kommentare, Änderungshistorie, Rollen und Vereins-/Trainerarbeitsräume folgen nur mit einem klaren Berechtigungsmodell. Echtzeit- und Offlinezusammenarbeit, selbst gehosteter Server und gemeinsame Datenbanken sind optionale 3.0-Plattformdienste; sie verändern nicht die Einzelplatz-/Offline-Architektur. Aufgaben- und Rechtekonflikte müssen protokolliert und rückgängig gemacht werden können.

### 30. Schachunterricht und Vereinsarbeit — 2.4–3.0

2.4 ergänzt Trainer-/Schülerbibliotheken und Aufgabenpakete lokal. 3.0 plant Kurse, Trainingsgruppen, Unterrichts-/Hausaufgabenplanung, automatische Auswertung, Quiz, interaktives Demonstrationsbrett, Prüfungen, Simultanmodi und Fortschrittsberichte. Vereinsranglisten, Meisterschaften, Mannschaftsaufstellungen und Simultan gegen mehrere Engines erhalten getrennte Turnier-/Trainerabläufe. Schülerdaten bleiben lokal und benötigen getrennte Profile/Berechtigungen, sobald Mehrbenutzerfunktionen verfügbar sind.

### 31. Erweiterte Spielstatistiken — 0.9, 1.5, 2.3

0.9 erstellt das persönliche Grundprofil; 1.5 ergänzt Fehler-/Motiv-/Phasen- und Zeitmanagementanalysen; 2.3 erweitert Eröffnung, Stellungstyp, Gegnerstärke, Partiedauer und Zeitdruck. Elo nach Bedenkzeit/Phase/Motiv, Glicko-2 mit Ratingabweichung, Prognosen und Erfolgs-/Rettungsquoten erscheinen nur mit Stichprobengröße, Konfidenz/Unsicherheit und klarer Kennzeichnung als interne Schätzung. Tageszeitstatistiken sind opt-in.

### 32. Zusätzliche Benutzerfreundlichkeit — 1.0–2.0

1.0 vervollständigt Einrichtungsassistent, Anfänger-/Expertenprofile, kontextsensitive Hilfe, Handbuchsuche, Layoutvorlagen, Sitzung, Downloads und Dateiverknüpfungen. 1.1–1.4 ergänzen Symbolleisten, Kontextmenüs, Suchfunktion, Benachrichtigungen, Mehrfachinstanzen und Import fremder Einstellungen nur über dokumentierte, sichere Adapter. PGN/EPD-Vorschau, systemweite Dateizuordnung und portable Installation sind distributionsabhängige Pakettasks. Fehlerberichte werden nie ungefragt übertragen; Übersetzungsverwaltung bleibt offline nutzbar.

### 33. Qualitätssicherung und technische Zuverlässigkeit — alle Phasen

Regelkorrektheit, Ansprüche und automatische Remisfälle, Flagfall, Chess960, Unicode, Importvalidierung, Transaktionen, Crash-/Stromausfallwiederherstellung, asynchrone abbrechbare Jobs, Ressourcenlimits und Datenformat-Abwärtskompatibilität sind fortlaufende Release-Gates. Datenbankreparatur arbeitet zunächst auf einer Sicherungskopie und zeigt Befunde. Sicherheitsprüfungen, SBOM, Engine-Signaturprüfung und Pluginberechtigungen werden phasenweise ergänzt; heruntergeladene Engines erhalten Herkunfts-/Hashprüfung, Signaturen nur wenn vom Herausgeber verlässlich verfügbar.

### 34. Innovative Alleinstellungsmerkmale — 1.5 bis nach 3.0

- **1.5–2.0:** erklärbare KI, intelligenter Analysescheduler, persönlicher Trainingsgenerator und Analyse-Zeitmaschine (Cache-/Provenienzvergleich).
- **2.1–3.0:** struktureller Stellungsfingerabdruck, Repertoireoptimierung, kontrafaktische Analyse und automatische Forschung als klar begrenzte, reproduzierbare Analysejobs.
- **Nach 3.0/Forschung:** digitaler Schachzwilling, belastbare menschliche Zugwahrscheinlichkeit, Wissensgraph, lernende Persönlichkeiten, automatischer Schachbuchautor und vollautomatischer Forschungsmodus. Diese Ideen erfordern Methodenforschung, große lizenzierte Korpora und unabhängige Qualitätsbewertung.

Die gemeinsame Produktvision verbindet diese Bereiche schrittweise: bestätigte Partiebeobachtungen können später mit Einwilligung in persönliche Statistiken, geprüfte Trainingsaufgaben, Repertoirehinweise und Studien einfließen. Keine automatische Änderung persönlicher Daten oder synchronisierter Inhalte erfolgt ohne nachvollziehbaren Nutzerauftrag.
