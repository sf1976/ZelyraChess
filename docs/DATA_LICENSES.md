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

Diese Einträge bestätigen die Upstream-Angabe, ersetzen keine Prüfung eines konkreten Pakets oder einer spezifischen rechtlichen Fragestellung.

**Implementierungsstatus:** Der Paketkern prüft Manifestquelle und Datenlizenz gegen `config/data-sources.json`, weist nicht freigegebene bzw. bedingte Quellen ab und prüft tatsächliche Payload-SHA-256-Werte beim Lesen eines lokalen ZIP-Pakets. SPDX-Syntaxprüfung ist keine vollständige SPDX-Registry-Prüfung. Es existiert noch kein freigegebenes Datenpaket mit gepinnter Upstream-Version; Archivextraktion und Installation fehlen.
