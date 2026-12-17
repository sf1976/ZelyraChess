# ADR 0019: Versioniertes SQLite-Schema und atomare Backups

**Status:** accepted for 0.6.0. **Datum:** 2026-12-17.

## Kontext

Das Datenbankfundament muss ohne Qt Widgets nutzbar und prüfbar sein. Schemaänderungen dürfen bestehende Partiearchive nicht teilweise verändern. Ein Backup soll auch bei aktivem Quell-Handle einen konsistenten SQLite-Snapshot liefern; Wiederherstellung darf ein gültiges Ziel erst nach erfolgreicher Prüfung ersetzen.

## Entscheidung

- `zelyrachess_database` ist ein separates Qt-freies C++-Target, das direkt `SQLite::SQLite3` verwendet. RAII verwaltet Handles; Kopieren ist verboten.
- `PRAGMA application_id` kennzeichnet ZelyraChess, `PRAGMA user_version` speichert die Schema-Version. Neue DBs migrieren von 0 nach 1 innerhalb `BEGIN IMMEDIATE`/`COMMIT`; SQLite-DDL wird bei Fehlern zurückgerollt.
- SQL-Migrationen liegen als nummerierte Dateien vor und werden zur Laufzeit in das Programm eingebettet. `database/schema.sql` ist die lesbare aktuelle Referenz und wird testweise in seinem DDL-Teil bytegleich gegen die initiale Migration geprüft.
- Fremde, beschädigte und unbekannt neuere Dateien werden explizit abgewiesen. SQL-Upgrade wird nicht automatisch aus einer neueren Version rückwärts versucht.
- Backups verwenden die SQLite Online-Backup-API in eine temporäre Datei im Zielverzeichnis. Nach `quick_check` ersetzt `rename` das Ziel atomar. Restore prüft zuerst die Backupquelle und staged anschließend das Zieldokument vor der atomaren Ersetzung.
- Die Datenbank hält `journal_mode=DELETE`, `synchronous=FULL` und Fremdschlüssel aktiv. WAL bleibt einer späteren, gemessenen Entscheidung vorbehalten, um Recovery-/Backup-Neben-Dateien in diesem Fundament zu vermeiden.

## Folgen

- Engine-/GUI-freie CTest- und ASan/UBSan-Läufe decken SQLite ab.
- SQLite-Dateien bleiben zwischen Versionen durch explizite Upgrades erweiterbar. Migrationen werden nicht aus untrusted SQL-/PGN-Eingaben zusammengesetzt.
- Atomare Dateiersetzung setzt lokales Dateisystem und geschlossenes Zielhandle bei Restore voraus. Die GUI muss laufende Schreibaufträge vor Restore serialisieren; Datenbankfenster folgt später.
- `executeSql` ist ausschließlich für vertrauenswürdige Anwendungs-SQL bestimmt; importierte Werte benötigen vorbereitete Statements in den späteren Repository-/Importpaketen.
