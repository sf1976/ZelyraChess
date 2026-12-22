# ZelyraChess 3.0 – Stabilitäts-, Upgrade- & Langzeit-Wartungsplan (LTS)

**Gültig ab:** ZelyraChess `v3.0.0` (22. Dezember 2026)
**Lizenz:** GPL-3.0-or-later

## 1. Versionierung & Supportzeiträume

ZelyraChess folgt **Semantic Versioning (`MAJOR.MINOR.PATCH`)**:

| Zweig / Release-Typ | Zweck | Unterstützungszeitraum | Kompatibilitätsgarantie |
|---|---|---|---|
| **3.0.x (Stabilitätsmeilenstein)** | Sicherheits-, Crash- und Datenintegritäts-Korrekturen | Mind. **18 Monate** ab Veröffentlichung von `v3.0.0` (bis mind. Juni 2028) | Keine Breaking Changes an Schema v8 oder `v1`-Protokollen |
| **3.x Feature-Releases (3.1–3.9)** | Neue Phasen der Master-Roadmap (Akademie, Sync, Win/macOS) | Bis zum Erscheinen des jeweils nächsten Minor-Release + 6 Monate Überlappung | 100 % abwärtskompatible Schema-Migrationen und Datenpakete |
| **4.x / 5.x Major-Releases** | Optionale neue Storage-Backends (10M–100M), neue Protokoll-Generationen | Eigenständiger Lebenszyklus | Mind. 12 Monate Vorlauf vor Abkündigung einer `v1`-Schnittstelle |

## 2. Garantierte SQLite-Schema-Migrationen (v1 → v8)

- Jede ZelyraChess-Datenbank ab **Schema v1** (Release v0.6+) wird beim Öffnen (`Database::open()`) atomar und transaktionssicher Schritt für Schritt bis zum aktuellen **Schema v8** (`Database::kSchemaVersion == 8`) migriert.
- Jede Migrationsstufe läuft innerhalb einer `BEGIN IMMEDIATE ... COMMIT`-Transaktion; bei Fehlern greift ein vollständiges `ROLLBACK`, die Ausgangsdatei bleibt unbeschädigt.
- Fremde oder defekte SQLite-Dateien werden anhand `PRAGMA application_id` (`0x5A434846` = `"ZCHF"`), `PRAGMA user_version` und `PRAGMA quick_check` **vor** jeglicher Änderung abgelehnt.
- **Automatisierte Abnahme:** `phase_3_0_tests::schemaUpgradesFromV1V4V7ToV8PreserveAllData()` testet reale Schema-v1-, v4- und v7-Datenbanken mit Bestandsdaten auf verlustfreie Migration nach Schema v8, anschließende Integritätsprüfung und Positionsindexierung.

## 3. Stabile öffentliche Schnittstellen (`v1`-Verträge)

Die folgenden Schnittstellen gelten ab `v3.0.0` als **stabil**. Innerhalb der `3.x`-Serie sind ausschließlich additive, rückwärtskompatible Felder erlaubt; entfernte oder inkompatible Änderungen erfordern eine neue Schema-/Protokollversion (`v2`):

| Schnittstelle | Version / Kennung | Referenzdokumentation |
|---|---|---|
| Prozessisoliertes Pluginprotokoll | `zelyra-plugin/v1` | [ADAPTER_CONTRACTS.md](../plugins/ADAPTER_CONTRACTS.md) · [ADR-0046](../architecture/decisions/0046-plugin-protocol-and-adapters.md) |
| mTLS-Netzwerk-Worker-Protokoll | `zelyra-worker/v1` | `src/engine/uci/tls_worker_transport.h` |
| Zentrale Berichts-Engine | `zelyra-report/v1` | [INTEROPERABILITY.md](../formats/INTEROPERABILITY.md) |
| Strukturierter Partiebericht | `zelyrachess-game-report/v1` | [INTEROPERABILITY.md](../formats/INTEROPERABILITY.md) |
| Signierte Datenpakete & Kataloge | `zelyra-pack/v1` / `package-manifest-v1` | [PACKAGE_FORMAT.md](../PACKAGE_FORMAT.md) |
| Offene Schach-Austauschformate | PGN (RFC/Standard), EPD, Polyglot `.bin`, RFC-4180 CSV | [INTEROPERABILITY.md](../formats/INTEROPERABILITY.md) |

## 4. Linux-Paketabnahme & Release-Checkliste

Jedes stabile Release ab `v3.0.0` durchläuft vor Veröffentlichung die folgenden Prüfschritte:

1. **Release-Build & CTest-Regression** in sauberer Debian-13-Referenzumgebung (`GCC 14.2`, `Qt 6.8.2`, `SQLite 3.46`):
   - `application_version`, `extensions_and_ops_tests`, `phase_2_8_tests`, `phase_2_9_tests`, `phase_3_0_tests`, `board_tests` (Offscreen-GUI).
2. **Distributionspakete:**
   - **Debian `.deb`** (`cpack -G DEB`), geprüft mit `dpkg-deb --info` & Inhaltsprüfung (`usr/share/applications/zelyrachess.desktop`, `usr/share/metainfo/eu.zelyra.ZelyraChess.metainfo.xml`, Icons, Übersetzungen, Syzygy-3-4-Basisdaten).
   - **Linux `.AppImage`** (`scripts/package-appimage.sh` mit `QMAKE=/usr/bin/qmake6`), Smoke-Test via `APPIMAGE_EXTRACT_AND_RUN=1 ./ZelyraChess-<ver>-x86_64.AppImage --version`.
   - **Prüfsummen:** `SHA256SUMS` für alle veröffentlichten Assets.
   - **Signiertes APT-Repository (`zelyra.eu/apt`):** automatisierte Paketaufnahme und GPG-Signierung der `InRelease`/`Release.gpg`-Metadaten.
   - **Flatpak-Basis:** AppStream-Metadaten (`packaging/linux/eu.zelyra.ZelyraChess.metainfo.xml`) werden pro Release gepflegt; die offizielle Flathub-Veröffentlichung folgt in Phase 3.9.
3. **Ehrliche Hardware- & Benchmark-Offenlegung:** Keine Hardware-Freigabe ohne realen Gerätetest (`hardwareVerified = false`), keine synthetischen oder erfundenen Leistungszahlen.
