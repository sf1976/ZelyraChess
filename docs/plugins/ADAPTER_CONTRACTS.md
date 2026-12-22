# ZelyraChess Adapter- & Plugin-Verträge (`zelyra-plugin/v1`)

Stand: 22. Dezember 2026 · Ziel: Roadmap 1.8.0–1.8.2

## 1. Architektur & Prozessisolation
Externe Adapter laufen **ausschließlich als isolierte Kindprozesse** über `QProcess` ohne Shell-Interpolation (`src/plugins/plugin_host.h`). Ein Absturz, eine Zeitüberschreitung oder fehlerhafte Ausgabe eines Plugins beeinträchtigt weder den Schachkern noch die GUI.

- **Transport:** Zeilenbasiertes UTF-8-JSON über `stdin` / `stdout` (`stderr` nur Diagnose).
- **Größenlimit:** Maximal `256 KiB` pro Anfrage und pro Antwort (`kMaxPluginMessageBytes`).
- **Protokollversion:** Pflichtfeld `"protocol": "zelyra-plugin/v1"` in jeder Nachricht.

## 2. Handshake & Lizenzpflicht
Direkt nach dem Start sendet der Host `{"protocol":"zelyra-plugin/v1","method":"handshake"}`.
Das Plugin antwortet mit einem Manifest:

```json
{
  "protocol": "zelyra-plugin/v1",
  "ok": true,
  "payload": {
    "protocol": "zelyra-plugin/v1",
    "id": "eu.zelyra.sdk.echo-epd-adapter",
    "name": "ZelyraChess SDK Reference EPD Adapter",
    "version": "1.0.0",
    "license": "GPL-3.0-or-later",
    "capabilities": ["data_source", "epd_export"]
  }
}
```

Pflichtprüfungen durch den Host:
1. Gültige Protokollversion (`zelyra-plugin/v1`).
2. Nicht-leere `id`, `name`, `version`.
3. Gültiger SPDX-Lizenzausdruck in `license`.
4. Mindestens eine bekannte Capability in `capabilities`.

## 3. Capability-Modell
Der Host erteilt nur explizit zugelassene Capabilities (Schnittmenge aus Manifest und Host-Richtlinie):

| Capability | Zweck | Dateiformat-/API-Vertrag |
|---|---|---|
| `data_source` | Schreibgeschützte Metadaten-/Quellenabfrage | JSON-Objekt mit Provenienz (`source`, `license`, `formatVersion`) |
| `pgn_import` | Import/Vorverarbeitung von PGN-Strömen | UTF-8 PGN, Nachprüfung immer durch ZelyraChess-Kern |
| `pgn_export` | Formatierung/Export aus ZelyraChess-Partiedaten | UTF-8 PGN + Herkunfts-/Lizenztags |
| `epd_import` | Einlesen von EPD-Stellungstests | UTF-8 EPD, Legalitätsprüfung im ZelyraChess-Kern |
| `epd_export` | Export von Stellungen als EPD (`epd/1.0`) | `export_epd(fen, id)` → `{epd, formatVersion}` |
| `position_annotation` | Optionale textuelle Stellungsanmerkungen | Begrenzte UTF-8-Texte, keine Engine-Umgehung im Online-Spiel |

Anfragen für nicht gewährte Capabilities werden bereits im Host mit `errorCode: "capability_denied"` abgewiesen.

## 4. Fehler-Modell
Standardisierte Fehlercodes (`ok: false`):
- `not_running`, `capability_denied`, `payload_too_large`, `response_too_large`, `timeout`, `plugin_crashed`, `invalid_json`, `protocol_mismatch`, `unknown_method`, `invalid_fen`.

## 5. Upgrade- & Deprecation-Regeln
- **Additive Änderungen** (optionale Felder) bleiben innerhalb von `zelyra-plugin/v1` abwärtskompatibel.
- **Inkompatible Änderungen** erhöhen die Hauptversion (`zelyra-plugin/v2`); der Host lehnt unbekannte Hauptversionen deterministisch ab (`protocol_mismatch`).
- **Deprecation:** Abgekündigte Methoden bleiben mindestens über eine vollständige Minor-Release-Serie mit dokumentierter Migrationsanleitung erhalten.

## 6. Referenz-SDK-Beispiel & Kompatibilitätstests
- Referenzadapter: [`docs/plugins/examples/echo_epd_adapter.py`](examples/echo_epd_adapter.py)
- Automatisierte Kompatibilitäts-, Capability- und Crash-Isolationstests: `tests/integration/extensions_and_ops_tests.cpp` (CTest `extensions_and_ops_tests`).
