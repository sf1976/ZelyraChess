# Eröffnungsbuch, Eröffnungsberater und Endspiele

Die drei Werkzeuge befinden sich im Menü **Engine** und folgen der Stellung des ausgewählten Partie-Tabs.

## 0.9.8 · Mitgelieferte Standarddaten

Das Polyglot-Standardbuch wird beim ersten Öffnen der Buchverwaltung automatisch aus der Anwendung in den beschreibbaren Benutzerbereich kopiert. Eigene Bücher und eine bereits ausgewählte Buchdatei bleiben erhalten. Die Startfassung basiert auf 3.865 benannten Referenzlinien aus `lichess-org/chess-openings` (CC0-1.0) und enthält 8.192 positionsbezogene Züge. Das Gewicht zählt, wie viele benannte Referenzlinien denselben Positionszug verwenden; es ist keine Häufigkeit aus gespielten Partien und keine Gewinnquote.

Die Anwendung bringt außerdem alle Standard-Syzygy-WDL- und DTZ-Dateien für Stellungen mit drei oder vier Figuren mit. Sie werden beim ersten Start automatisch als lokaler Standardpfad registriert. Dadurch sind Endspielresultat, DTZ und bester legaler Zug ohne Download und ohne manuelle Pfadauswahl verfügbar. Eine bereits gespeicherte Syzygy-Pfadauswahl hat Vorrang. Chess960 wird von Syzygy weiterhin nicht unterstützt.

Fünf- bis Sieben-Figuren-Tablebases werden wegen ihres Speicherbedarfs nicht in der normalen Anwendung gebündelt. Größere geprüfte Datenbestände sollen separat über GitHub Releases oder den Projektserver und einen Download-/Installationsdialog verfügbar gemacht werden. Die existierende Paketinstallation importiert derzeit PGN-Datenbanken; sie installiert noch keine Tablebase-Pakete.

## 0.7.10 · Polyglot-Bücher

**Eröffnungsbuch verwalten…** öffnet oder erstellt ein lokales Polyglot-Buch (`.bin`). Die Tabelle zeigt legale Züge zur Brettstellung. Wähle einen Zug, um sein Gewicht zu setzen oder ihn aus dem Buch zu entfernen. **Aktuelle Zugfolge übernehmen** übernimmt bis zu 40 Halbzüge bis zum ausgewählten Zug, einschließlich einer ausgewählten Nebenvariante. PGN-Import übernimmt die ersten 40 Halbzüge der jeweiligen Hauptvariante mit einem zusätzlichen Gewichtspunkt pro Vorkommen. Der Import akzeptiert lokale PGNs mit bis zu 64 MiB und 10.000 Partien und zählt nicht verwendete Partien separat.

**Buch zusammenführen…** fügt Gewichte gleicher Schlüssel und Züge zusammen. Die Addition sättigt beim Polyglot-Maximalwert 65.535. Die Bereinigung fasst doppelte Datensätze zusammen und entfernt Nullgewichte. Änderungen werden erst beim Speichern wirksam. **Speichern unter / exportieren…** schreibt eine kompatible Polyglot-Datei. Geänderte Quelldateien bleiben beim normalen Speichern erhalten, sodass sich die eigene Fassung unter einem anderen Namen ablegen lässt. Das Desktopwerkzeug unterstützt lokale Bücher bis 64 MiB. Bei der Rochade schreibt es den standardisierten Zug zum Turmfeld und liest auch die in älteren ZelyraChess-Ständen verwendete Schreibweise zum Königsziel.

## Eröffnungsberater

Der Berater öffnet die aktuelle Partiestellung auf einem eigenen Brett. Spiele dort einen Zug oder aktiviere eine Zeile in der Buch- oder Ergebnistabelle, um eine Variante anzusehen. Die laufende Partie bleibt dabei unverändert. **Zurück** und **Vor** wechseln zwischen untersuchten Stellungen. **Aktuelle Partiestellung** setzt das Brett auf die Stellung in der Hauptanwendung zurück. Das Fenstersymbol zum Maximieren und **Strg+Umschalt+M** vergrößern den Dialog.

Die Buchwahrscheinlichkeit ist der Anteil am Gesamtgewicht der legalen Buchzüge. Partiestatistiken stehen in einer eigenen Tabelle. Die Ergebnisbalken zeigen in der Reihenfolge der Tabellenspalten den Anteil an Siegen, Remis, Niederlagen und unbekannten Ergebnissen. Die Prozentwerte erscheinen auch im Tooltip. Die Ergebnisse beziehen sich auf die ziehende Seite.

Die lokale Auswertung liest die ausgewählte ZelyraChess-Datenbank oder eine bewusst ausgewählte Datei im Nur-Lese-Modus. Sie durchsucht bis zu 20.000 gespeicherte Partien nach der Stellung, einschließlich Zugumstellungen. Jede Partie zählt höchstens einmal. Angezeigt werden gespielte Züge sowie Siege, Remis, Niederlagen und unbekannte Ergebnisse aus Sicht der ziehenden Seite. Quellenname und Stichprobengröße stehen bei der Tabelle.

Unter **Lichess-Token…** kannst du ein persönliches Token ohne Zusatzrechte eingeben. **Im Schlüsselbund speichern** hinterlegt es über `secret-tool` im Linux-Desktop-Schlüsselbund. Unter Debian und Ubuntu liefert das Paket `libsecret-tools` den Befehl. **Token entfernen** löscht den Eintrag und den Token im laufenden Dialog. **Für diese Sitzung verwenden** funktioniert auch ohne Schlüsselbund. [Persönliches Lichess-Token erstellen](https://lichess.org/account/oauth/token) · [secret-tool](https://manpages.ubuntu.com/manpages/noble/man1/secret-tool.1.html)

**Lichess abfragen** lädt gewertete Partien zur Stellung auf dem Beraterbrett. Die Anwendung liest bei Bedarf den gespeicherten Token und sendet ihn erst bei der Abfrage als HTTPS-Autorisierungsheader an den offiziellen Explorer-Host. Für Status 429 gilt eine Minute Wartezeit. [API-Spezifikation](https://github.com/lichess-org/api/blob/master/doc/specs/tags/openingexplorer/lichess.yaml) · [Lichess-API-Hinweise](https://lichess.org/page/api-tips)

## 0.7.12 · Endspielberater

Konfiguriere lokale Syzygy-Verzeichnisse über **Syzygy-Tablebases verwalten…**. Der **Endspielberater** zeigt die legal geprüften Fortsetzungen, ihre Ergebnisse aus Sicht von Weiß, DTZ und Züge, die den Halbzugzähler zurücksetzen. Der von Syzygy empfohlene Zug steht zuerst. Sind für die Stellung nur WDL-Dateien verfügbar, bleibt DTZ leer. Die Anzeige trennt theoretisches Ergebnis, aktuelle Halbzugzahl, beanspruchbares Remis und automatische Partieenden. Die ermittelte Figurenobergrenze bezeichnet verfügbare Dateien und kann von der konkreten Materialabdeckung abweichen.

### Prüfung weiterer Formate

- **Nalimov.** Das Format liefert Distanzen bis zum Matt (DTM). Der historische Probe-Code hat eigene Rechtebedingungen. Arasan führt diesen Code und seinen Decoder getrennt von seiner Lizenz auf und verteilt beide Quellen nicht mit dem Projekt. Eine unabhängig veröffentlichte Rust-Implementierung gibt MIT an. Für eine Aufnahme fehlen hier ein geprüfter Satz verteilter Testdaten, die Verifikation der Formatvarianten und die Entscheidung zur zusätzlichen Laufzeit- oder Build-Schnittstelle. [Arasan-Lizenzhinweise](https://arasanchess.org/license.shtml) · [Unabhängige Implementierung](https://docs.rs/crate/nalimov/latest)
- **Shredderbases.** Das Herstellerhandbuch beschreibt ihre Verwendung im Produkt. Es enthält keine verifizierbare öffentliche Schreib-/Lesespezifikation oder Freigabe zur Übernahme des Readers oder der Dateien. [Shredder-Handbuch](https://download.shredderchess.com/pc/sc2/manual/ShredderManual.pdf#page=37)
- **Syzygy.** Dieser Stand verwendet den bereits eingebundenen [Fathom-Reader](https://github.com/jdart1/Fathom) und die dokumentierten lokalen Syzygy-Formate.
