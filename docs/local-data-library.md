# Lokale Datenbibliothek

Öffne **Datenbank → Lokale Datenbibliothek…**. Die Auswahl zeigt den Bibliotheksordner an. Unter Linux liegt er standardmäßig in `~/.local/share/ZelyraChess/library`. Bei gesetztem `XDG_DATA_HOME` verwendet ZelyraChess diesen Datenpfad. Die lokale Liste erfasst die Dateien nach Typ und Größe.

Über **Online-Katalog…** kannst du einzelne Datensätze auswählen und direkt installieren. Größe, Lizenz und ursprüngliche Quelle stehen in der Auswahl. Der Download läuft mit Fortschrittsanzeige im Hintergrund und lässt sich abbrechen. ZelyraChess prüft Größe und SHA-256 und aktiviert den Ordner nach erfolgreicher Prüfung. Die Bibliothek steht danach offline zur Verfügung. [Öffentlicher Katalog](https://zelyra.eu/downloads/zelyrachess-library/index.html)

Über **Signierte Pakete…** lädst du aus dem Erstanbieter-Katalog die CC0-Stichprobe mit 1.000 Lichess-Standardpartien aus Januar 2013. Vor der Bestätigung zeigt ZelyraChess Quelle, Lizenz, Downloadgröße und den Platzbedarf der entpackten Dateien an. Die Partiedatenbank benötigt zusätzlichen Speicher. Nach einem Abbruch setzt eine erneute Auswahl desselben Pakets den Download fort, wenn der Server Bytebereiche liefert. ZelyraChess prüft das vollständige Archiv und installiert die Partien im Hintergrund. [Signierter Paketkatalog](https://zelyra.eu/downloads/zelyrachess-library/packages/catalog.json)

Für eine Offlineinstallation öffnest du die gespeicherte `.zcp`-Datei über **Datei → Datenpaket installieren…**. Die Anwendung prüft die Anbietersignatur, die Dateiprüfsummen und die Quellenlizenz auch bei einer lokalen Datei. Signierte Erstanbieter-Pakete lassen sich mit dem eingebauten öffentlichen Schlüssel prüfen. [CC0-Paket herunterladen](https://zelyra.eu/downloads/zelyrachess-library/packages/lichess-standard-2013-01-sample-1.0.0.zcp)

Das separate Syzygy-Archiv enthält 220 WDL-/DTZ-Dateien für fünf Figuren. Der Installer unter **Syzygy-Tabellenbasen verwalten…** lädt es von zelyra.eu und kann Teil-Downloads fortsetzen. In älteren Programmversionen lässt sich im **Online-Katalog…** der Datensatz für drei bis fünf Figuren auswählen. [Syzygy-Archiv](https://zelyra.eu/downloads/zelyrachess-library/packages/zelyrachess-syzygy-5piece-1.2.1.zip)

| Unterordner | Dateien | Aktion |
| --- | --- | --- |
| `openings` | Polyglot-Bücher (`.bin`) | Das gewählte Buch in der Eröffnungsanalyse öffnen |
| `tablebases` | Ein Ordner pro Syzygy-Satz mit `.rtbw` und bei Bedarf `.rtbz` | Den Satz für lokale Endspielabfragen aktivieren |
| `games` | ZelyraChess-Datenbanken (`.sqlite`, `.db`) | Die gewählte Datenbank in der Sammlung aktivieren |
| `games` | Entpackte Partiensammlungen (`.pgn`) | Eine SQLite-Datenbank aus einer Stichprobe oder der ganzen Datei erzeugen |
| `positions` | Stellungsdateien (`.epd`) | Stellungen mit legalen besten Zügen dem Trainingsstudio hinzufügen |

Beim PGN-Import liest ZelyraChess standardmäßig bis zu 25.000 Ausgangspartien. Die Angabe `0` verarbeitet die ganze Datei. Der Import läuft im Hintergrund. Nach einem Abbruch bleiben abgeschlossene Blöcke erhalten. Erneutes Importieren in die gleiche Stichprobendatenbank erkennt bereits gespeicherte Partien. Die erzeugte Datenbank enthält auch Stellungsindizes und benötigt zusätzlichen Speicher.

Mit **Datenbank → Stellungsindex aktualisieren…** werden fehlende Indexeinträge der gewählten Datenbank im Hintergrund nachgeführt. Das schreibende Öffnen älterer ZelyraChess-Datenbanken aktualisiert das Schema auf v5. Für v5-Datenbanken ist eine Anwendungsversion mit v5-Unterstützung erforderlich.

Unter **Eigene Partien** kannst du im selben Fenster private PGN-Dateien importieren, die aktuelle Partie speichern oder gespeicherte Partien öffnen. Die eigene Datenbank liegt als `own-games.sqlite` im Anwendungsdatenordner. Wenn du sie im Datenbankmenü auswählst, nutzt der Eröffnungsberater ihren Stellungsindex für lokale Statistiken.

Unter **Datenbank → Datenbankregister…** siehst du die bereits registrierten SQLite-Datenbanken mit Pfad, Schemaversion, Größe, Partienzahl, Änderungszeit und Schreibbarkeit. Rolle, Schlagwörter und Favoriten werden in den lokalen Anwendungseinstellungen gespeichert. Mit **Speichern und Auswahl verwenden** wählst du die Datenbank für die Datenbankfunktionen aus.

Unter **Datenbank → Datenbankdateien** kannst du eine leere Datenbank erstellen, die ausgewählte Datenbank kopieren oder sichern und eine Sicherung unter einem neuen Dateinamen wiederherstellen. Der Bestätigungsdialog zeigt die betroffenen Pfade. Erstellen, Kopieren und Wiederherstellen übernehmen die neue Datenbank in die Auswahl. Eine Sicherung bleibt als getrennte Datei im gewählten Zielordner.

Über **Ansicht → Einstellungen…** kannst du Figurensatz und beide Feldfarben für Hauptpartie, Doppelansicht, Trainingsstudio, Eröffnungsberater und Stellungseditor getrennt wählen. Der Dialog zeigt eine Vorschau für das gewählte Brett. **Speichern** übernimmt die Auswahl für die nächste Sitzung. Das Anwendungsthema gilt für alle Fenster.

Lichess veröffentlicht gewertete Standardpartien und den Katalog benannter Eröffnungen unter CC0. Der Autor des Syzygy-Generators erlaubt die Weitergabe der erzeugten Tablebases. Diese Quellen sind öffentlich abrufbar. Ein Zugriffstoken dient den separaten Lichess-Abfragen im Eröffnungsberater. [Partiedaten](https://database.lichess.org/) · [Eröffnungskatalog](https://github.com/lichess-org/chess-openings) · [Syzygy-Nutzungsbedingungen](https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use)

## Öffentlichen Katalog aktualisieren

`scripts/stage-official-library.py` baut den Anfangsbestand aus zuvor heruntergeladenen und geprüften Quelldateien. Das Skript benötigt Python 3.11 oder neuer, `python-chess` und `zstd`. Es kopiert die Originaldaten in einen neuen Zielordner und erzeugt die öffentliche Downloadseite und `catalog.json`. Die 500 Taktikpositionen entstehen aus der offiziellen Puzzle-CSV. Das Originalarchiv der Turnierübertragungen wird unverändert entpackt und mit Lichess als Quelle angeboten.

Der Server bindet `/opt/siedelmann-laravel/app/public/downloads/zelyrachess-library` in die Webseite ein. Erzeuge und prüfe eine neue Katalogfassung in einem separaten Ordner. Datensätze mit geändertem Inhalt brauchen eine neue ID, damit bereits installierte Fassungen verwendbar bleiben.

## Signiertes CC0-Paket erzeugen und prüfen

CMake bindet den Erstanbieter-Schlüssel `zelyrachess-packages-2026` beim Konfigurieren aus `config/zelyrachess-official-publisher.zkey` ein. Die 32 Byte des öffentlichen Ed25519-Schlüssels haben den Fingerabdruck `SHA256:8D1A2F94A8CEED364580AC82CCCD4488DA1023DC7530DB44D5690EA224CEBE03`. Der private Schlüssel bleibt in der zugriffsgeschützten Umgebung des Herausgebers. Die in der GUI bestätigten Drittanbieterschlüssel liegen in einer separaten lokalen Vertrauensdatei.

Prüfe zuerst die SHA-256 des Originalarchivs anhand der Lichess-Prüfsummenliste und entpacke anschließend das PGN. Verwende den offiziellen CC0-Lizenztext im Textformat. Das Skript benötigt `python-chess` 1.11.2 und OpenSSL 3. [Lichess-Prüfsummen](https://database.lichess.org/standard/sha256sums.txt) · [Creative Commons CC0](https://creativecommons.org/publicdomain/zero/1.0/legalcode.en)

```bash
python3 scripts/build-cc0-game-package.py \
  --pgn /pfad/zur/lichess_db_standard_rated_2013-01.pgn \
  --license /pfad/zu/CC0-1.0.txt \
  --retrieved-at 2026-12-20 \
  --key /privater/pfad/publisher.pem \
  --public-key config/zelyrachess-official-publisher.zkey \
  --output /pfad/zum/neuen/staging-ordner
```

Das Skript signiert das Paketmanifest und erzeugt `catalog.sig` als separate Base64-kodierte Ed25519-Signatur. Signiert werden die exakten Bytes von `catalog.json` einschließlich abschließendem Zeilenumbruch, mit dem Präfix `ZelyraChess package catalog v1\n`. Das Archiv und der Katalog lassen sich bei unveränderten Eingaben bytegleich erzeugen. Der Katalog führt den SHA-256-Wert des vollständigen Archivs. Der Installationspfad prüft zusätzlich die Manifest-Signatur und die darin aufgeführten Nutzdaten.

```bash
ZELYRACHESS_PACKAGE_STAGE=/pfad/zum/neuen/staging-ordner \
  build/zelyra-release/package_download_tests installsOfficialCatalogPackageOffline
ZELYRACHESS_TEST_LIVE_PACKAGE=1 \
  build/zelyra-release/package_download_tests installsOfficialCatalogPackageOffline
```

Führe den zweiten Prüflauf nach Freigabe und Bereitstellung aus. Er lädt den Katalog und das Paket per HTTPS und installiert das Archiv anschließend aus einer lokalen Datei. Der separate GitHub-Actions-Workflow **Verify the public package catalog** führt diese Prüfung auf Anforderung aus.
