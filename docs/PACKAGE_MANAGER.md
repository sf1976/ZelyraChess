# Datenpaketverwaltung

## Optionales Syzygy-Datenpaket

Der Dialog „Syzygy-Tabellenbasen verwalten“ bietet ab v1.2.1 einen ausdrücklich ausgelösten Download für den vollständigen Standard-Schach-Fünf-Steine-Satz. Das Paket wird getrennt von Programmcode und Standardinstallation als GitHub-Release-Asset gehostet. Der im Programm eingebettete Descriptor legt URL, Archivgröße und SHA-256 fest; ein eingebettetes Quellenmanifest legt jeden Dateinamen, Byteumfang und Datei-Hash fest.

Der Download schreibt in einen lokalen Cache und kann mit HTTP Range fortgesetzt werden. Abbruch bewahrt das Teilarchiv. Vor dem Installieren wird der komplette Archivhash geprüft. Das ZIP darf nur die exakt im Manifest aufgelisteten flachen `.rtbw`- und `.rtbz`-Dateien enthalten; die entpackte Größe wird begrenzt und jeder Dateiinhalt erneut gehasht. Extraktion läuft in einem temporären Verzeichnis im Ziel-Dateisystem; erst danach wird die Paketversion atomar aktiviert. Ein fehlgeschlagenes Update stellt das vorherige Paket wieder her. Entfernen löscht nur verwaltete `syzygy-5-v*`-Verzeichnisse im ZelyraChess-App-Datenordner.

Das optionale Paket ist nicht GPL-lizenziert. Herkunft und die separat dokumentierte Weiterverteilungsangabe des Syzygy-Generatorautors stehen in `docs/DATA_LICENSES.md` und `THIRD_PARTY_LICENSES.md`. Das Release-Asset wurde zum Zeitpunkt dieser Änderung noch nicht veröffentlicht.

**Status:** Der PGN-Datenpaketmanager bleibt ein eigener `.zcp`-Pfad. Manifest-v1-Validierung, Quelllizenzabgleich, lesende ZIP-Archivprüfung, abbrechbare Extraktion, strikter PGN-Import in eine neue SQLite-Datenbank, versionierter lokaler Paketstore, lokaler Ed25519-Vertrauensschlüsselspeicher, Recovery von Crash-Zuständen, Katalogschema/-parser, HTTPS-Download-Backend, Katalogbrowser und Verwaltung installierter Versionen sind implementiert. Der Katalog ist nutzerkonfiguriert; ein vom Projekt signierter Erstanbieter-Katalog und ein öffentlich signiertes Datenpaket sind mangels eingerichteter Release-Schlüsselhoheit noch nicht enthalten. Der Bestand wird nach abgeschlossenem Import, Spielzahlvergleich und SQLite-Integritätsprüfung registriert.

Die normale Installation bündelt ab 0.9.8 ein kleines Polyglot-Standardbuch und Syzygy-Daten für drei-/vierfigurige Endspiele direkt. Das optionale 5-Steine-Paket hat einen eigenen, aus der GUI nutzbaren Downloadpfad. Der `.zcp`-Installationsablauf bleibt für PGN-Datenbanken zuständig und installiert keine Tablebases. Die 1.2.1-Arbeit ergänzt Paket-Hosting, Größen-/Hashprüfung, sicheren atomaren Einbau, Fortsetzen und Entfernen. Debug, Release, Sanitizer, Fuzzing und Wayland-CI sind bestanden; das separate v1.2.1-Release-Asset ist noch nicht veröffentlicht.

## Oberfläche

Im Datei-Menü gibt es „Datenpaket installieren…“, „Datenpaketkatalog durchsuchen…“, „Installierte Datenpakete verwalten…“, „Schlüssel eines Datenpaket-Anbieters vertrauen…“ und „Vertrauen in Anbieterschlüssel widerrufen…“. Ein `.zcp`-Import läuft in einem abbrechbaren Hintergrundjob; nach Erfolg wird die aktive Datenbank im bestehenden Datenbankmenü ausgewählt. Vor dem Installieren muss ein öffentlicher Schlüssel separat geladen und sein angezeigter Fingerprint mit dem unabhängig veröffentlichten Anbieterwert abgeglichen werden. Der Katalogbrowser lädt einen HTTPS-Katalog nach Nutzeraktion; Paketversionen lassen sich nach Integritätsprüfung aktivieren oder nach Bestätigung entfernen. Ein offizieller ZelyraChess-Katalog ist noch nicht veröffentlicht.

## Zustandsmodell

Der bisher implementierte Offlinepfad ist `Verifying → Extracting → Importing → Finalizing → Promoted → Registered`. Fehler oder Abbruch vor Promotion räumen privates Staging auf. Erst nach SQLite-Integritätsprüfung wird die Datenbank per Verzeichnisumbenennung in ihren versionsgebundenen Zielpfad verschoben und danach die Registry atomar ersetzt. Beim nächsten Store-Zugriff stellt Recovery vor Registry-Commit verschobene Pakete wieder her und bereinigt nach 24 Stunden verwaiste Staging-, Promotions- und bestätigte Trash-Ordner. Eine automatische Recovery beim Programmstart selbst ist noch nicht eingerichtet.

## Sicherheit und Datenschutz

- Download erfolgt nur nach Nutzeraktion; Katalogabfrage ist optional.
- HTTPS-Transport schützt den Kanal, aber die kryptografische Manifest-Signatur ist die Vertrauenswurzel.
- Dateien werden gestreamt, auf Größenlimits geprüft und niemals über Shell aufgerufen. Extraktion nutzt ein neu angelegtes privates Staging, atomare Einzelfiles und prüft beim Schreiben Hash und CRC erneut; Abbruch entfernt das gesamte Staging.
- Untrusted archive paths, Symlinks, Dateiüberschreibungen und Dekompressionsbomben werden abgewiesen.
- Jedes installierte Paket erhält eine eigene Datenbank oder ein klar isoliertes Paket-Volume. Benutzerdateien werden nicht gelöscht oder überschrieben.
- Downloadcache, Paketquellen und öffentliche Schlüssel sind getrennt konfiguriert; keine Zugangsdaten sind für öffentliche Pakete nötig.
- Die API verlangt unabhängig bezogene und lokal freigegebene Ed25519-Vertrauensschlüssel. Der Backend-Speicher prüft vor Aufnahme den SHA-256-Fingerprint, schreibt atomar und setzt Dateirechte auf den Eigentümer. Das Datei-Menü bietet Schlüsselaufnahme mit Fingerprintbestätigung und Widerruf. Ein Schlüssel aus dem Paket selbst begründet kein Vertrauen.

## Aktualisierung und Deinstallation

Updates legen eine neue Version in einem getrennten Verzeichnis ab und schalten sie erst nach atomarem Registry-Commit aktiv. Vorversionen bleiben installiert und können nach Integritätsprüfung wieder aktiviert werden. Deinstallation verschiebt das Paket zuerst in einen privaten Trash-Pfad, committet die Registryänderung und löscht anschließend die Dateien. Recovery läuft beim nächsten Store-Listing oder bei einer Installation: vor Commit verschobene aktive Versionen werden zurückgestellt; bestätigter Trash sowie verwaistes Staging und vollständige unregistrierte Promotions werden nach 24 Stunden entfernt. Die GUI erlaubt die Aktivierung inaktiver Vorversionen und die bestätigte Entfernung inaktiver Versionen; aktuell ausgewählte oder analysierte Datenbanken werden geschützt.

## Offline

Der Import lokaler `.zcp`-Dateien funktioniert ohne Katalogzugriff. Signaturprüfung bleibt aktiv; unbekannte Signierer werden abgewiesen. Öffentliche Schlüssel können über die Oberfläche eingespielt werden, sofern ihr SHA-256-Fingerprint unabhängig bezogen und bestätigt wird. Ein optionaler Katalog kann über eine vom Nutzer eingegebene HTTPS-Adresse geladen werden; ein offizieller ZelyraChess-Katalog ist noch nicht eingerichtet.

## Katalogschema v1

Das Katalogschema ist in `config/package-catalog-v1.schema.json` definiert. Kataloge werden als untrusted Discovery-Metadaten behandelt; ausschließlich HTTPS-URLs ohne Zugangsdaten/Fragmente werden akzeptiert. Dokumentgröße, Eintragszahl, Textfelder, SemVer, Archivgröße, HTTPS-URL, SHA-256 und Spielzahl sind begrenzt und validiert. Der Download schreibt in eine temporäre Datei und committet sie erst nach exakter Größen- und SHA-256-Prüfung. Qt-TLS-Peerprüfung bleibt aktiviert; Weiterleitungen sind auf fünf HTTPS-Ziele begrenzt. Das Laden des Katalogs oder Pakets geschieht nur nach Nutzeraktion. Vor Installation bleiben lokal bestätigter Ed25519-Schlüssel, Manifest-Quellen-/Lizenzprüfung, Archivprüfung und PGN-Validierung zwingend.
