# Offenes ZelyraChess-Datenpaketformat

**Formatstatus:** Manifest-v1-Parser, Ed25519-Prüfung, Quellen-/Lizenzabgleich, lesende `.zcp`-Archivverifikation, begrenzte abbrechbare Extraktion, PGN-Import, versionsgebundene lokale Registrierung, Fingerprint-bestätigter Vertrauensschlüsselspeicher, Paketstore-Recovery sowie Parser für Katalogschema v1 sind implementiert. HTTPS-Katalogabruf, begrenzter SHA-256-geprüfter Paketdownload und GUI-Verwaltung installierter Versionen sind integriert. Ein offizieller Erstanbieter-Katalog und die Stabilisierung des öffentlichen Formats fehlen; Format v1 ist daher keine stabile öffentliche Schnittstelle.

Das maschinenlesbare Struktur-Schema liegt in [`config/package-manifest-v1.schema.json`](../config/package-manifest-v1.schema.json). Das optionale separate Publisher-Schlüsselformat ist in [`config/package-publisher-key-v1.schema.json`](../config/package-publisher-key-v1.schema.json) beschrieben. Der C++-Validator erzwingt zusätzlich semantische Bedingungen wie Lizenzdatei-Mitgliedschaft, Dateigrößensumme und kollisionsfreie Eltern-/Kindpfade.

## Archiv

Paketdatei: `.zcp` (ZIP-Container mit erlaubter Store/Deflate-Kompression; optional künftig Zstandard). Pfade sind relativ, normalisiert und dürfen keine absoluten Pfade, `..`, Symlinks oder mehrfach kollidierende Dateinamen enthalten. Eine signierte Manifestdatei liegt an festem Pfad `manifest.json`; Lizenztexte und Datenpayload liegen unter `licenses/` und `data/`.

## Manifest v1

Pflichtfelder:

- `format`: `zelyrachess-package`
- `formatVersion`: Integer
- `id`: stabile Kleinbuchstaben-ID
- `version`: semantische Paketversion
- `title`, `description`, `publisher`
- `contentType`: `pgn-games`, `puzzles`, `opening-data`, `tablebase` oder später erweiterbar
- `source`: offizielle Upstream-URL, konkrete Version/Zeitraum, Abrufdatum und Filterbeschreibung
- `license`: SPDX-Kennung der Daten und Pfad zum mitgelieferten Lizenztext
- `files`: normalisierte relative Pfade, Medienart, Bytezahl und SHA-256 jedes Payloads
- `compressedSize` (Summe der im ZIP komprimierten Nutzdateien ohne `manifest.json`), `uncompressedSize` (Summe der dekomprimierten Nutzdateien), optionale `recordCount` und `gameCount`
- `signature`: Algorithmus, Key-ID und Base64-Signatur über das kanonische Manifest ohne Signaturfeld

Die Signatur verwendet Ed25519. Das kanonische UTF-8-JSON sortiert Objektfelder lexikografisch (Manifest-v1-Feldnamen sind ASCII), erhält Arrayreihenfolgen, schreibt Strings mit Anführungszeichen/Backslash- und `\\u00xx`-Escaping für Steuerzeichen und erlaubt nur ganzzahlige JSON-Zahlen im exakt darstellbaren Bereich bis 2^53−1. Leerraum wird ausgelassen. Die Implementierung gibt die signierten Bytes als `PackageManifest::signingPayload` aus. Vertrauensschlüssel müssen lokal freigegeben sein; eine Signatur eines unbekannten Schlüssels gilt nicht als vertrauenswürdig.

Der Validator begrenzt Manifestgröße und Dateianzahl, akzeptiert nur bekannte Pflicht-/optionale Felder, überprüft Paket-ID, SemVer, HTTPS-Quellen, ISO-Datum, SPDX-Kennungssyntax, sichere relative `data/`- und `licenses/`-Pfade, SHA-256-Form, eindeutige/kollisionsfreie Pfade und Summengrößen. Der ZIP-Prüfer erlaubt Store/Deflate, liest Daten begrenzt, weist Symlinks, verschlüsselte/unerwartete Dateien und unsichere Pfade ab und vergleicht tatsächliche SHA-256-Hashes sowie CRC/Entpackungsfehler. Vollständige SPDX-Registry-Gültigkeit, Kompressionstypen außerhalb Store/Deflate und Installation bleiben offen.

Beispielstruktur (nicht veröffentlichungsfähig, Schlüssel und Hash nur illustrativ):

```json
{
  "format": "zelyrachess-package",
  "formatVersion": 1,
  "id": "example-games",
  "version": "1.0.0",
  "title": "Example games",
  "description": "Illustrative package manifest",
  "publisher": "ZelyraChess",
  "contentType": "pgn-games",
  "source": {
    "id": "lichess-games",
    "url": "https://database.lichess.org/standard/lichess_db_standard_rated_2026-12.pgn.zst",
    "version": "2026-12",
    "retrievedAt": "2026-12-17",
    "filter": "rated standard games"
  },
  "license": { "spdx": "CC0-1.0", "file": "licenses/CC0-1.0.txt" },
  "files": [
    { "path": "data/games.pgn.zst", "mediaType": "application/zstd", "size": 1234, "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" },
    { "path": "licenses/CC0-1.0.txt", "mediaType": "text/plain", "size": 1200, "sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb" }
  ],
  "compressedSize": 2300,
  "uncompressedSize": 2434,
  "gameCount": 100,
  "signature": { "algorithm": "Ed25519", "keyId": "release-2026", "value": "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==" }
}
```

Alle Größen, Hashes und die Beispielsignatur sind fiktiv; das Beispiel ist nicht installierbar und darf nicht als veröffentlichter Datensatz ausgegeben werden.

## Verifikation und Installation

`verifyPackageArchive()` prüft ein lokales `.zcp` lesend, ohne zu extrahieren: strukturkonsistente ZIP-Datei, Manifest-Signatur gegen lokal freigegebene Schlüssel, Quelle/Lizenz gegen `config/data-sources.json`, Archiveinträge und deren Typen, Größen, Payload-SHA-256 und CRC. `extractVerifiedPackageArchive()` verifiziert vorab, legt unter einem bestehenden Zielordner einen privaten temporären Stagingordner an und extrahiert ausschließlich signierte Payloadpfade. Nutzdaten laufen in begrenzten Chunks in atomare Dateien; Hash und CRC werden während des Schreibens erneut geprüft. Bei Abbruch oder Fehler entfernt RAII alle Stagingdateien. Ein zweiter Archiveinlesevorgang vergleicht das Manifest und prüft die Nutzdaten erneut. `installPgnPackageToStaging()` importiert Standard-PGN in eine neue SQLite-Datenbank, vergleicht die signierte Spielzahl und prüft `PRAGMA integrity_check`. `installPgnPackage()` fördert das geprüfte Verzeichnis atomar in `packages/<id>/<version>/` und registriert es über ein begrenztes Registry-JSON samt atomarem `QSaveFile`-Commit. Updates behalten ältere Versionen; Aktivierung prüft die DB-Integrität; Deinstallation nutzt ein Umbenennen mit Registry-Rollback. Recovery läuft unter Store-Lock beim Installieren und Auflisten: vor Registry-Commit verschobene Paketversionen werden wiederhergestellt, verwaistes Staging und vollständige unregistrierte Promotions nach 24 Stunden entfernt. Eine beschädigte Registry verhindert Bereinigung. Der Katalogparser für [`package-catalog-v1.schema.json`](../config/package-catalog-v1.schema.json) validiert Umfang, Paket-IDs, SemVer, HTTPS-URLs ohne Zugangsdaten, Hashes und Größen. Katalogmetadaten sind nicht vertrauenswürdig; jeder Download muss vor dem Import zusätzlich die Paket-Ed25519-Signatur und Lizenzquelle bestehen.

Ein externes Repository benötigt einen unabhängig bezogenen, lokal freigegebenen Vertrauensschlüssel. Eine `.zkey`-Datei ist JSON mit `keyId` und `publicKey` (Base64 aus 32 rohen Ed25519-Bytes). Der Datei-Menüdialog zeigt den SHA-256-Fingerprint und verlangt dessen exakte Eingabe nach unabhängiger Prüfung. Keine Manifest-URL darf Shell-Befehle oder ausführbare Plugins angeben. Onlinekataloge sind noch nicht implementiert.

Änderungen an Manifest v1 benötigen Versionsregeln, Migrationsbeispiele, Signaturtestvektoren und einen ADR. Das Format darf erst nach einem vollständigen Archiv-Roundtrip und interoperablen Drittanbieter-Testvektoren stabilisiert werden.
