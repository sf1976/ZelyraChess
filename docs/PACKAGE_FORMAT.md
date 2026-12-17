# Offenes ZelyraChess-Datenpaketformat (Entwurf)

**Formatstatus:** Entwurf, noch keine stabile öffentliche Schnittstelle. Implementierung erst nach ADR und Testvektoren.

## Archiv

Paketdatei: `.zcp` (ZIP-Container mit erlaubter Store/Deflate-Kompression; optional künftig Zstandard). Pfade sind relativ, normalisiert und dürfen keine absoluten Pfade, `..`, Symlinks oder mehrfach kollidierende Dateinamen enthalten. Eine signierte Manifestdatei liegt an festem Pfad `manifest.json`; Lizenztexte und Datenpayload liegen unter `licenses/` und `data/`.

## Manifest v1 (Entwurf)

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
- `compressedSize`, `uncompressedSize`, optionale `recordCount` und `gameCount`
- `signature`: Algorithmus, Key-ID und Signatur über kanonisches Manifest ohne Signaturfeld

Beispielstruktur (nicht veröffentlichungsfähig, Schlüssel und Hash nur illustrativ):

```json
{
  "format": "zelyrachess-package",
  "formatVersion": 1,
  "id": "example-games",
  "version": "1.0.0",
  "contentType": "pgn-games",
  "license": { "spdx": "CC0-1.0", "file": "licenses/CC0-1.0.txt" },
  "files": [{ "path": "data/games.pgn.zst", "size": 1234, "sha256": "..." }],
  "signature": { "algorithm": "Ed25519", "keyId": "release-2026", "value": "..." }
}
```

## Verifikation und Installation

Manifest-Signatur wird gegen lokal installierte Vertrauensschlüssel geprüft; Hashes aller Dateien werden vor Import geprüft. Ein externes Repository benötigt eine explizite Vertrauensbestätigung. Keine Manifest-URL darf Shell-Befehle oder ausführbare Plugins angeben. Installation entpackt in temporäres Staging, erzwingt Dateizahl-/Größenlimits, prüft Payload, dann importiert sie transaktional in eine neue Datenbank.

Änderungen an diesem Entwurf benötigen Versionsregeln, Migrationsbeispiele, vollständige Parser-Testvektoren und einen ADR. Ein Paketformat darf erst nach erfolgreichem Roundtrip als v1 stabilisiert werden.
