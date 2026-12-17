# Datenpipeline

## Reproduzierbare Verarbeitung

1. Quelle aus versioniertem Quellenregister wählen; Lizenzfreigabe liegt vor.
2. Originalmanifest und Abrufzeit erfassen, Quelldatei streamend laden und SHA-256 prüfen.
3. Kompression sicher und begrenzt streamend entpacken; Größenverhältnis, Dateizahl und Gesamtgröße begrenzen.
4. PGN zeilen-/partieweise parsen; ungültige Partien, Parserfehler und Bytepositionen protokollieren.
5. Alle Züge mit dem unabhängigen Chess Core legal validieren; Varianten/Chess960 nur bei expliziter Unterstützung übernehmen.
6. Exakte Dubletten anhand kanonischer Tags/Inhalte erkennen; Hashkollisionen durch Inhaltsvergleich ausschließen.
7. Spieler-, Turnier-, Datums- und Zeitkontrollfelder normalisieren; Originaltags erhalten und Herkunft markiert speichern.
8. ECO nur mit versioniertem Klassifikationsdatensatz zuweisen; unklare Einstufungen nicht erfinden.
9. Optionale Qualitätsfilter und Engine-Analyse als reproduzierbare Pipelineparameter protokollieren.
10. Datenbank, Positions-/Materialindizes und Statistiken in Batches mit Checkpoints erzeugen.
11. Integrität, Partien-/Fehlerzahlen und Stichproben vergleichen; Rohdatenhash und Buildumgebung dokumentieren.
12. Paket mit Manifest und Lizenztext erzeugen, signieren und Prüfsummen erneut aus dem finalen Archiv prüfen.

## Speicher- und Ressourcenlimits

Kein Schritt lädt die gesamte PGN-Datei oder alle Stellungen in den Arbeitsspeicher. Temporäre Daten werden auf explizit gewähltem Volume gespeichert. Batchgröße, Queuegröße, Dekompressionsrate und Engine-Ressourcen sind begrenzt. Abbruch speichert Checkpoints oder verwirft Staging, aber präsentiert nie einen Teilimport als fertiges offizielles Paket.

## Qualität

Automatische Prüfungen erfassen legale Züge, Resultat-/Tagkonsistenz, FEN, Dubletten, ungewöhnliche Zugzahlen und fehlende Metadaten. Online-Elo bleibt getrennt von offiziellen FIDE-Wertungen. Engine-Qualitätsbewertung ist optional, versieht Ergebnisse mit Engine-/Netz-/Optionsprovenienz und darf keine Lizenzprüfung ersetzen.
