# Optionales Syzygy-Paket bis fünf Figuren

Dieses Verzeichnis enthält nur die gepinnten Paketmetadaten, keine großen Tablebase-Dateien. Das geplante ZIP liegt separat als GitHub-Release-Asset und wird nicht in Git oder die Standardinstallation aufgenommen.

- 110 WDL- und 110 DTZ-Dateien für Standardschach
- Entpackte Größe: 979.611.840 Byte
- Vorgesehene ZIP-Größe: 979.637.822 Byte
- Vorgesehene ZIP-SHA-256: `6b2df8c5f1c243f44151b0f79206436697e147f65dfa851623b86e98e79f36c7`
- [Datenpaket auf zelyra.eu](https://zelyra.eu/downloads/zelyrachess-library/packages/zelyrachess-syzygy-5piece-1.2.1.zip)

`source-manifest.json` pinnt für jede Quelldatei den konkreten HTTPS-Pfad, die Größe und SHA-256. `package-descriptor.json` pinnt Downloadgröße, Archivhash und Release-URL. Die Datenrechte werden in `docs/DATA_LICENSES.md` separat von der GPL-Software beschrieben.

Der Paketbuild wird mit `scripts/fetch-pinned-syzygy-files.py` und `scripts/build-syzygy-5piece-package.py` ausgeführt. Er prüft sämtliche gepinnten Dateien, sortiert die ZIP-Einträge und setzt feste ZIP-Zeitstempel sowie Dateimodi, damit das resultierende Archiv reproduzierbar bleibt.

**Status:** Paketdaten und GUI-Integration sind in die 1.2-Entwicklungslinie integriert. Das Asset ist noch nicht veröffentlicht und wird nicht automatisch bei Push oder Merge erstellt.
