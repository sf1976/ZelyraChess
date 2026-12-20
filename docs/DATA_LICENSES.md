# Datenlizenzen

## Getrennte Lizenzebenen

- **Anwendung:** GPL-3.0-or-later, wie vom Projektverantwortlichen bestätigt.
- **Eigene veröffentlichte Datenpakete:** bevorzugt CC0 1.0 Universal. Paketdateien enthalten Lizenztext, Herkunft und Erstellungsmetadaten.
- **Drittanbieter-Daten:** behalten genau die vom Herausgeber dokumentierte Lizenz. CC0, CC BY-SA und weitere Freigaben werden nicht zu „GPL-Daten“ umetikettiert.
- **Code, Engines, Figuren, Fonts und Datensätze:** erhalten getrennte Einträge in `THIRD_PARTY_LICENSES.md` und im Paketmanifest, falls ausgeliefert.

## Freigabeprüfung

Vor Weitergabe wird für jede Datei-/Datensatzfamilie geprüft:

1. Welche offizielle Quelle setzt die Lizenz?
2. Umfasst sie die konkreten Spieldaten, Eröffnungsdaten oder Puzzles und deren Weiterverbreitung?
3. Sind Namensnennung, ShareAlike, Änderungskennzeichnung oder weitere Bedingungen nötig?
4. Sind abgeleitete/komprimierte/normalisierte Daten mit erfasst?
5. Können Lizenztext, Quelle, Abrufdatum und Prüfsumme mitgeliefert werden?

Eine Lizenz des Codes, der den Datensatz herunterlädt oder analysiert, beantwortet diese Fragen nicht. Bei unklarer Rechtekette wird das Paket nicht öffentlich ausgeliefert.

## Aktuell bestätigte Quellen

- Lichess Games, Variants, Puzzles und Evaluierungen: Die offizielle Datenbankseite bezeichnet ihre Exporte als CC0 und erlaubt ausdrücklich Änderung und Weiterverteilung ([offizielle Datenbankseite](https://database.lichess.org/)).
- Lichess Broadcasts: CC BY-SA 4.0, auf derselben offiziellen Seite getrennt angegeben.
- Lichess Opening Names: Fakten-Datensatz gemeinfrei; soweit Schutz besteht, CC0 1.0 ([offizielles Repository](https://github.com/lichess-org/chess-openings/blob/master/README.md)).

Das Opening Core enthält die fünf unveränderten Lichess-TSV-Dateien vom Commit `48a8c0e733facfdc9a3723fe882e51ec28014074`. Abrufdatum, Bytezahlen und SHA-256-Prüfsummen sind in [`resources/openings/lichess/manifest.json`](../resources/openings/lichess/manifest.json) dokumentiert; der offizielle CC0-Rechtstext liegt daneben. Der Build und das Programm benötigen keinen Netzwerkzugriff.

Das mitgelieferte Polyglot-Standardbuch wird reproduzierbar aus genau diesem CC0-Datensatz erzeugt. Eine Referenzzugfolge erhöht jeweils das Gewicht des gespielten Zugs um eins; überlappende benannte Eröffnungsfolgen werden zusammengezählt. Das ist eine Zählung von Katalogreferenzen, keine Statistik aus gespielten Partien. Größe, SHA-256, Quellmanifest und Algorithmus stehen in [`default-book-manifest.json`](../resources/openings/default-book-manifest.json).

Die mitgelieferten Syzygy-Dateien decken Standardschachstellungen mit drei oder vier Figuren ab. Der Upstream-Autor des Syzygy-Generators erklärt, dass Tablebase-Dateien, die mit diesem Generator erzeugt wurden, frei weitergegeben werden dürfen und unter anderem nach US- und EU-Recht gemeinfrei sind ([Terms of use](https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use)). Die konkrete Bezugsquelle war der Lichess-Mirror; [`resources/tablebases/syzygy-3-4/manifest.json`](../resources/tablebases/syzygy-3-4/manifest.json) protokolliert jede Datei, URL, Bytezahl und SHA-256. Die Daten bleiben separat ausgewiesen und werden nicht als GPL-Software bezeichnet.

Das optionale 1.2.1-Paket erweitert diesen Bestand um alle Standard-Schach-WDL- und DTZ-Dateien für Stellungen mit fünf Figuren. Das gepinnte [`source-manifest.json`](../resources/tablebases/syzygy-5/source-manifest.json) zeichnet 220 konkrete Dateien mit Abrufdatum, Quelle, Größe und Hash auf. Der separate [`package-descriptor.json`](../resources/tablebases/syzygy-5/package-descriptor.json) bindet das spätere Release-Asset an Archivgröße und SHA-256. Die Rechteangabe stammt aus der Upstream-Erklärung des Syzygy-Generatorautors und wird als Datenfreigabe, nicht als GPL-Lizenz, wiedergegeben. Der optionale Download ist auf der 1.2-Entwicklungslinie implementiert; das Release-Asset ist noch nicht veröffentlicht.

Diese Einträge bestätigen die Upstream-Angabe, ersetzen keine Prüfung eines konkreten Pakets oder einer spezifischen rechtlichen Fragestellung.

**Implementierungsstatus:** Der allgemeine `.zcp`-Paketkern prüft Manifestquelle und Datenlizenz gegen `config/data-sources.json`, weist nicht freigegebene bzw. bedingte Quellen ab und prüft tatsächliche Payload-SHA-256-Werte. Das optionale 5-Steine-Paket hat einen eigenen fest gepinnten Descriptor, resumierbaren HTTPS-Download, Archiv- und Datei-Hashprüfung und sichere Extraktion in ein Staging-Verzeichnis. Die Funktion ist in Arbeit; echte Release-Veröffentlichung und vollständige CI-/GUI-Verifikation stehen noch aus. SPDX-Syntaxprüfung ist keine vollständige SPDX-Registry-Prüfung.
