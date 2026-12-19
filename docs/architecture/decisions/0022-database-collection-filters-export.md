# ADR 0022: Datenbanksammlung, gespeicherte Filter und atomarer PGN-Export

**Status:** accepted for 0.6.4 implementation. **Datum:** 2026-12-17.

## Kontext

ZC-0.6.3 stellte Metadaten- und Stellungssuche bereit, aber es fehlten APIs für mehrere gleichzeitig geöffnete Archive, gespeicherte Suchen und einen sicheren Export. Der Datenbankkern muss Qt-unabhängig bleiben.

## Entscheidung

- `DatabaseCollection` besitzt unabhängige RAII-Datenbankverbindungen und wählt eine aktive Verbindung. Die Sammlung ist in diesem Paket sitzungsgebunden; persistente GUI-Kataloge gehören in eine spätere Anbindung über Anwendungseinstellungen.
- Gespeicherte Partiefilter liegen in `saved_game_filters` je Archiv. Migration 0004 ist transaktional und Validierungsregeln stimmen mit der Such-API überein.
- PGN-Export führt die gefilterte SQL-Abfrage direkt aus und schreibt zeilenweise in eine mit `O_EXCL`, `O_NOFOLLOW` und Modus 0600 angelegte temporäre Datei im Zielverzeichnis. Größenlimit, Abbruch, `fsync` und atomare Umbenennung schützen die bestehende Zieldatei vor Teil- und Abbruchresultaten. Ein RAII-Wächter entfernt temporäre Daten auch bei Exceptions; Exceptions im Abbruch-Callback werden in einen strukturierten Fehler umgewandelt.
- Export umfasst den vollständigen Filtertreffersatz und ignoriert Seitenlimit/-offset, damit Pagination nicht stillschweigend Partien aus einer Sicherung entfernt.
- `visitGamePgns` stellt gefilterte PGNs als SQLite-Stream bereit. Der Callback erhält nur während seines Aufrufs eine `string_view`, kann an Partiegrenzen abbrechen und wird bei Exceptions kontrolliert beendet. Damit kann eine künftige Batch-Analyse einzelne Partien verarbeiten, ohne das Archiv als Ganzes in den Speicher zu laden.

## Folgen und offene Punkte

- Filter und Katalog werden nicht zwischen Anwendungsstarts wiederhergestellt.
- Batch-Analyse aus Datenbankpartien verbindet die bestehende AnalysisQueue mit Datenbankzugriff; persistente Ergebnisse enthalten Engine-Provenienz. Implementierung und Verifikation sind in ZC-0.6.4 dokumentiert. Release-Gate und Status stehen in [ZC-0.6.4](../../development/issues/0.6.4.md).
- Implementierung, Tests und Status: [ZC-0.6.4](../../development/issues/0.6.4.md).
