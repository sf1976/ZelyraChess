# Erweiterte Funktions-Roadmap bis 3.0

Diese Roadmap ordnet den erweiterten Wunschkatalog des Projektverantwortlichen in überprüfbare Ausbaustufen ein. Sie ergänzt [`FEATURE_ROADMAP.md`](FEATURE_ROADMAP.md) und [`ROADMAP.md`](../ROADMAP.md). Die Liste beschreibt Ziele, keine bereits verfügbaren Funktionen. Jede Zusage bleibt an Arbeitspakete, Lizenzprüfung und Release-Gates gebunden.

## 1. Erweiterte Schachanalyse

- **0.5:** vorhandene Multi-Engine-, MultiPV-, WDL-, Graph-, Partieanalyse-, Fehlerklassifikations-, Cache- und fortsetzbare Queue-Grundlagen weiterführen.
- **0.5.5–0.5.7:** ausgewählte Abschnitte/Züge, Zug-Ausschlüsse, Shootout, kritische Stellungen, Matt-/Drohungssuche, Engine-Gegenprüfung und nachvollziehbare Konsensanzeige. Kein einzelner Konsenswert darf abweichende Engine-Urteile verdecken.
- **0.9–1.5:** taktische und strategische Fehlermotive, verpasste Gewinne/Mattkombinationen, menschliche gegen Engine-Züge, Prozent-WDL und verständliche Stellungsprofile; Bewertungsunsicherheit und Suchbudget sichtbar machen.
- **1.5:** Stellungsmerkmale und Visualisierung von Aktivität, Bauernstruktur, Königssicherheit, kontrollierten/gefährdeten Feldern und Angriff/Verteidigung; Heatmaps nur bei erklärbarer Datenherkunft.
- **1.6–1.7:** verteilte Analyse auf mehreren Rechnern mit Jobs, Ressourcenplan, Wiederaufnahme und authentifizierter verschlüsselter Verbindung.
- **1.2/2.1:** Datenbank-Batchanalyse, Ähnlichkeit und Wiederverwendung des persistenten Cache; „unbegrenzte“ Parallelität wird durch Nutzer-/Hardwarebudget begrenzt.

## 2. KI-Schachassistent

- **1.5.0–1.5.1:** offline verfügbare, überprüfbare Erklärungsschicht aus konkreten Stellungsmerkmalen und legalen Engine-Varianten; Zug- und Strategieerklärungen, Erläuterung von Bewertungen und Alternativen.
- **1.5.2–1.5.3:** optionale lokale oder externe Sprachmodelle, Partiekommentare, Zusammenfassungen, Lektionen, Trainingspläne und Dialog über Stellungen. Jede Variante wird von einer Schachengine beziehungsweise dem Regelkern geprüft; Unsicherheit wird ausgewiesen.
- **2.x–3.0:** Spielstärke-adaptive Erklärungen, Schwachstellenanalyse, Eröffnungsstudien, Sprachsteuerung und Sprachausgabe nur mit expliziter Einwilligung, lokaler Datenschutzoption und dokumentierter Barrierefreiheit.
- Cloud-KI ist niemals erforderlich. Externe Anfragen legen vor dem Senden Datenumfang und Ziel offen. Ohne valide Schachprüfung werden Textvorschläge nicht als korrekte Züge oder Fakten dargestellt.

## 3. Intelligentes Schachtraining

- **0.9:** lokales Profil, Taktik/Matt/Eröffnung/Endspiel, Aufgaben aus eigenen Partien, Wiederholung, Fortschritt, adaptive Schwierigkeit und Trainingspläne.
- **1.5:** Strategie, Blindschach, Visualisierung, Koordinaten, Zeitmanagement, Variantenberechnung, Verteidigung, Angriff, Bauernstruktur, Positionsspiel und Opfer als getrennte Trainingsmodule.
- **2.4:** Trainer-/Schülerbibliotheken, individuelle Profile, Aufgabenpakete und lokale Verwaltung.
- **2.x–3.0:** tägliche Aufgaben, Spaced Repetition, Ziele/Abzeichen, Fortschrittsdiagramme und Elo-Prognosen mit expliziter Kennzeichnung als Schätzung. Aufgaben aus Meisterpartien benötigen nachgewiesene Nutzungsrechte.
- Spielstil- oder historische Profile werden nur angeboten, wenn Datengrundlage, Methode und Unsicherheit dokumentiert sind; keine Behauptung, eine Engine spiele authentisch wie ein Mensch oder eine historische Person.

## 4. Professionelle Schachdatenbank

- **0.6:** SQLite, mehrere Datenbanken, PGN-Import/-Export, Metadatenfilter, Stellungssuche, Batchanalyse, Dubletten, Backups und versionierte Schema-Upgrades.
- **0.6.6/1.x:** EPD, Volltext, Spieler-/Turnierstatistik, automatische ECO-Zuordnung, Namen-Normalisierung mit Korrekturvorschau, Datenbankzusammenführung, Hintergrundindex und Fehlerprotokoll.
- **1.2:** Komprimierung, schnellere Indizes und datenbankübergreifende Suche auf realen Profilen.
- **2.1–2.2:** Millionen- bis Großdatenbank-Workflows, Ähnlichkeits-, Bauernstruktur-, Manöver- und Taktikmotifsuche, Datenbereinigung und historische Elo-Verläufe.
- PostgreSQL/MariaDB werden erst nach reproduzierbarem Benchmark und konkretem Mehrbenutzerbedarf ergänzt; SQLite bleibt Standard für lokale Offline-Nutzung. Verschlüsselung, Porträts und automatische Aktualisierung benötigen klare Schlüssel-/Datenquellenregeln und explizite Einstellungen.
- Für Importkorrekturen zeigt die Anwendung Änderungen nachvollziehbar und reversibel an; sie überschreibt Originaldateien nicht stillschweigend.

## 5. Professionelles Eröffnungsmanagement

- **0.7:** ECO, Transpositionen, Polyglot-Grundlagen und Statistiken; GUI-Buchverwaltung und interaktiver Baum folgen in 0.7.6–0.7.7.
- **0.7.2/1.1–1.4:** getrennte und mehrere persönliche Weiß-/Schwarzrepertoires, Lücken-/schwache Varianten-Erkennung, Zugumstellungen, Buchvergleich, Import/Export, Versionierung, Buchtiefe, Statistiken nach Elo/Zeitraum/Bedenkzeit und Eröffnungslernen.
- **1.4/2.3:** Gegnerpräferenzen, gegnerbezogene Vorbereitung, Eröffnungsfallen/-neuerungen/-seltene Varianten und Empfehlungen aus lokaler Datenbank plus Engine.
- **2.x:** visuelle Eröffnungskarten und automatischer Buchgenerator; statistische Stichprobengröße/Quelle ist in jeder Ansicht sichtbar.
- CTG wird nur nach rechtlicher und technischer Prüfung unterstützt; Polyglot/offene Formate haben Vorrang. Online-Eröffnungsdaten sind optionale Adapter.

## 6. Erweiterte Endspielfunktionen

- **0.7.3/0.7.8:** Syzygy lokal, WDL/DTZ, 50-Züge-Kontext, optimale Züge, automatische Abfrage und Dateiverwaltung.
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

- **0.4/0.6:** PGN und FEN; **0.6.6/1.x:** EPD und CSV.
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
