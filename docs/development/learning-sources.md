# Lernsystem: Quellen-, Lizenz- und Planungsstand

Dieses Dokument dient der Roadmapplanung. Es genehmigt keine Übernahme fremder Inhalte. Programmcode, Trainingsaufgaben, Partien, Bücher, Übersetzungen, Bilder und Prüfungsfragen sind getrennt zu prüfen. Für jedes importierbare Werk müssen Lizenztext oder belastbarer Rechtevermerk, Urheber, Quell-URL, konkrete Version, Abrufdatum und betroffene Dateien protokolliert werden.

## Vorhandene Grundlage in ZelyraChess

Das lokale Trainingsstudio bietet Aufgaben zu Taktik, Matt, Eröffnung und Endspiel, eigene PGN-Repertoireübungen, Zugreviews mit lokalem UCI-Engineprofil, tägliche Lernpläne, Wiederholungsintervalle, Profile und Fortschritt. Der EPD-Parser und Stellungstests liefern eine vorhandene Eingabe für Stellungsaufgaben. Partiedatenbanken, lokaler Eröffnungsberater und Syzygy-Abfragen können später Lerninhalte speisen. Der öffentliche Datenkatalog, Lizenzregister und Downloadprüfungen sind im Entwicklungszweig vorgesehen. Das Lernzentrum soll diese Funktionen zusammenführen und ihnen Kurs-, Buch- und Prüfungsabläufe hinzufügen.

## Geprüfte Quellen und Grenzen

| Quelle | Geeignete Nutzung | Stand der Prüfung und offene Grenzen |
| --- | --- | --- |
| [Lichess Open Database](https://database.lichess.org/) | Große PGN- und Puzzle-Datenbestände für optionale lokale Lernbibliotheken. | Die Datenbankseite weist CC0 für Datenbankexporte aus. Vor jedem Import sind konkrete Exportdatei, Metadatenfelder, Formatversion und Aktualisierung zu protokollieren. CC0-Datenrecht auf dem Datensatz erteilt keine pauschale Lizenz an Quellcode, Marken oder andere Lila-Dateien. |
| [Lichess chess-openings](https://github.com/lichess-org/chess-openings) | Eröffnungsnamen und Referenzzüge. | Eigenständiges Repository und Lizenztext vor jeder neuen Version erneut prüfen. Bereits vendorte Daten sind in THIRD_PARTY_LICENSES dokumentiert. |
| [Lichess lila](https://github.com/lichess-org/lila) | Architektur- und Bedienungsstudie für Eröffnung, Puzzle-Themen und Lernabläufe. | Der Servercode steht unter AGPL-3.0-or-later. Einzelne Assets sind Ausnahmen mit eigenen Lizenzen laut COPYING.md. Funktionsorientierung ist keine Erlaubnis, Implementierung, Texte oder Bilder zu kopieren. |
| [Lucas Chess R2](https://github.com/lukasmonk/lucaschessR2) | Funktionsstudie zu Trainingsarten, Einstufung, Enginegegnern und Prüfungen. | Das Repository ist archiviert. Vor einer Übernahme sind Root-Lizenz, eingebundene Assets, Engines und einzelne Datenbestände separat zu prüfen. Hier wird zunächst nur die Funktionalität betrachtet. |
| [Lucas Chess R6](https://github.com/lukasmonk/lucaschessR6) | Mögliche aktuelle Vergleichsquelle für Bedienungsmuster. | Separates Repository, Lizenz- und Aktivitätsstand vor Nutzung von Dateien neu feststellen. |
| [Chess Forge](https://github.com/czbar/ChessForge) | Funktionsstudie zu Workbook, Variantenbaum, aktivem Nachspielen und selbst erstellten Unterrichtsbüchern. | Das Repository führt MIT als Code-Lizenz. Verwendete Workbooks, Figuren, Dokumentation und weitere Assets haben jeweils eigene Rechte. Kein Code oder Buchinhalt ist Teil dieser Roadmapgrundlage. |
| [En Croissant](https://github.com/franciscoBSalgueiro/en-croissant) | Bedienungsstudie für Datenbank, Analyse und Trainingsintegration. | Hauptprojektlizenz sowie Lizenzen von Assets und gebündelten Komponenten vor jeder Codeverwendung am aktuellen Commit prüfen. In der Planung nur funktionale Orientierung. |
| [Rookie](https://github.com/rookie-chess/rookie) | Kandidat für Funktionsstudie. | Der Projektverweis ist mehrdeutig. Vor Aufnahme ist die gemeinte offizielle Projekt-URL festzustellen; bis dahin keine Lizenz- oder Funktionsaussage. |
| [deutsches Wikibooks Schach](https://de.wikibooks.org/wiki/Schach) und [englisches Wikibooks Chess](https://en.wikibooks.org/wiki/Chess) | Mögliche Kurslektüre oder importierbare Texte. | Wikibooks nennt überwiegend CC BY-SA 4.0 und GFDL. Einzelne Werke können Ausnahmen enthalten. Bearbeitung und Weitergabe müssen die konkrete Werkzuordnung, Attribution und ShareAlike-Bedingungen bewahren. |
| [Project Gutenberg](https://www.gutenberg.org/) | Suche nach digitalisierten historischen Schachbüchern. | Project Gutenberg prüft überwiegend den Public-Domain-Status in den USA. Außerhalb der USA gelten eigene nationale Schutzfristen. Jedes Werk, jede Ausgabe, Übersetzung, Illustration und eingesetzte PG-Lizenzmeldung ist einzeln zu prüfen. |
| Öffentliche historische Bibliotheken, Internet Archive und nationale Digitalisate | Recherche nach historischen Ausgaben und Scans. | Der Scanzugang begründet keine freie Weitergabeberechtigung. Katalogmetadaten, Scanlizenz, zugrundeliegendes Werk, Herausgabe und Bildrechte getrennt bewerten. Eine Aufnahme in die lokale Bibliothek benötigt ein dokumentiertes Rechteergebnis. |
| Frei verfügbare kommentierte Meisterpartien | Lehrbeispiele nur bei klarer freier Lizenz, urheberrechtlich geklärter Kommentarübernahme oder selbst geschriebenen Kommentaren. | Die Abwesenheit eines Zugrechts an reinen Schachzügen klärt nicht automatisch Kommentare, kuratierte Datenbank, Fotos und begleitenden Text. Anbieterangaben und Exportbedingungen einzeln dokumentieren. |
| Syzygy-Tablebases | Aufgaben mit theoretisch prüfbaren Ergebnissen, sofern passende Dateien installiert sind. | Erzeugte Daten gemäß den Nutzungsbedingungen des Tablebase-Autors behandeln. Inhalt, konkrete Satzgröße, Quelle und Datei müssen klar bezeichnet werden. |

**Faktenstand der Webrecherche:** 20. Dezember 2026. Rechtliche Freigabe und Bewertung jeder konkreten Datei bleiben eine Aufgabe des jeweiligen Arbeitspakets. Diese Übersicht ist ein technischer Quellenregisterentwurf und keine Rechtsprüfung.

## Lizenz- und Paketregeln für Lerninhalte

- Projektcode behält GPL-3.0-or-later. Lernpakete sind separate Werke mit eigener Lizenzmetadatenkette.
- Eigene Lehrtexte können nach ausdrücklicher Autorentscheidung unter CC BY-SA 4.0 stehen. Einzelne Aufgaben, Fragen und FEN/EPD-Datensätze können nach ausdrücklicher Autorentscheidung unter CC0 veröffentlicht werden. Defaults in der GUI dürfen keine Lizenz automatisch vergeben.
- Fremde Lizenzbedingungen, Namensnennung und ShareAlike für Derivate müssen bis zum exportierten Einzelwerk erhalten bleiben. Inhalt kann nicht als Ganzes pauschal CC0 werden, wenn einzelne Bestandteile andere Rechte besitzen.
- AGPL-Code wird nicht in den GPL-Desktopprozess übernommen, bevor Kompatibilität, abgeleitete-Werk-Einschätzung und Vertriebsform geprüft wurden. Architekturähnlichkeit oder Netzwerkprotokolle schaffen selbst keine Erlaubnis zur Codeübernahme.
- Ein Schul- oder Community-Katalog zeigt Lizenz, Quelle, Autor, Version, Sprache und Datenherkunft vor Import. Aktualisierungen werden erst nach Prüfung und mit sichtbarem Versionswechsel übernommen.
- Aufgaben aus eigenen Partien werden nur im lokalen Profil gespeichert. Öffentlicher Export erfolgt ausschließlich auf ausdrückliche Nutzeraktion mit neuer Attribution und Rechteprüfung an Kommentaren und Metadaten.

## Entwicklungsetappen und ihre Abhängigkeiten

1. **1.5 Inhaltsmodell und lokale Kursgrundlage** bauen auf Trainingstore, EPD, PGN, Spielkern und Lizenzregister auf.
2. **1.5 Aufgabenbibliothek und Einstiegskurse** bauen auf dem Inhaltsmodell, validiertem FEN/EPD und einer effizienten Indexierung auf. Große Puzzle-Downloads bleiben optionale lokale Daten.
3. **1.5 interaktive Bücher** bauen auf Kursansicht und Zugbaum auf. EPUB bleibt eine Formatbewertung, kein bereits zugesagtes Austauschformat.
4. **1.5 Prüfungen und eigene Diplomstufen** bauen auf versionierten Kursen, deterministischen Aufgabenpools und Ergebnisspeicher auf.
5. **1.6 Adaptiver Trainer** verknüpft eigene Partieanalyse und nachvollziehbare Schwächen mit Kursen und Aufgaben. Automatische Empfehlungen nennen ihre Datengrundlage.
6. **2.4 Trainer- und Schulbetrieb** setzt getrennte Profile, Rollen, Datenschutz, Sicherung und Löschung voraus. Zunächst lokal, keine Pflichtkonten oder Cloud.
7. **2.6 bis 3.0 Austausch und optionale Synchronisation** setzt stabilisierte Lernpaketformate, Rechteprüfungen und Konfliktverwaltung voraus.

Die detaillierten Ziele und Abnahmekriterien stehen in [ROADMAP.md](../../ROADMAP.md) und [ADVANCED_FEATURE_ROADMAP.md](../ADVANCED_FEATURE_ROADMAP.md). Der aktuelle Stand bestehender Lernfunktionen steht in [training-studio.md](../training-studio.md).
