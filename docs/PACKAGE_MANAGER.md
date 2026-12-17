# Datenpaketverwaltung

**Status:** für 0.6.5 geplant; ZelyraChess 0.6.4 enthält noch keinen Paketkatalog und keine Paketdownloads.

## Oberfläche

Ein Datenpaketbereich zeigt den lokalen Katalog und optionale Onlinequellen. Vor Installation sind Inhalt, Quelle, Version, tatsächliche Datenlizenz, Speicherbedarf und Dateiprüfsummen sichtbar. Pakete benötigen einen ausdrücklichen Installationsklick. Downloads und lokale `.zcp`-Dateien laufen über denselben Validator.

## Zustandsmodell

`Available → Downloading → Verifying → Staging → Importing → Installed` mit Abbruch-/Fehlerzuständen, die bei Restart als unvollständig erkannt und sicher fortgesetzt oder bereinigt werden. Ein Paket gilt erst nach vollständigem Import, Integritätsprüfung und atomarer Katalogaktualisierung als installiert.

## Sicherheit und Datenschutz

- Download erfolgt nur nach Nutzeraktion; Katalogabfrage ist optional.
- HTTPS-Transport schützt den Kanal, aber die kryptografische Manifest-Signatur ist die Vertrauenswurzel.
- Dateien werden gestreamt, auf Größenlimits geprüft und niemals über Shell aufgerufen.
- Untrusted archive paths, Symlinks, Dateiüberschreibungen und Dekompressionsbomben werden abgewiesen.
- Jedes installierte Paket erhält eine eigene Datenbank oder ein klar isoliertes Paket-Volume. Benutzerdateien werden nicht gelöscht oder überschrieben.
- Downloadcache, Paketquellen und öffentliche Schlüssel sind getrennt konfiguriert; keine Zugangsdaten sind für öffentliche Pakete nötig.

## Aktualisierung und Deinstallation

Updates bauen neue Datenbankstände im Staging und tauschen sie erst nach Integritätsprüfung atomar ein. Rollback erhält den letzten bestätigten Stand. Deinstallation entfernt nur Dateien, die dem Paketmanager gehören; importierte oder vom Nutzer veränderte Inhalte benötigen eine klare Vorschau und Bestätigung.

## Offline

Manueller Import eines lokalen Pakets funktioniert ohne Katalogzugriff. Signaturprüfung bleibt aktiv; bei eigengebauten Paketen ohne vertrauenswürdigen Signierer werden Herkunft und Prüfsummen angezeigt und die Entscheidung explizit gemacht.
