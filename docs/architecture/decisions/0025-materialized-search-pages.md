# ADR 0025: Materialisierte Ergebnisseiten für Datenbanksuche

**Status:** vorgeschlagen, Leistungsnachweis offen. **Datum:** 2026-12-17.

## Kontext

Die Suchabfragen sortieren bei breiten Treffermengen viele Zeilen und liefern nur eine begrenzte Ergebnisseite. Spielersuche, Ereignisse und weitere Metadaten verursachen zusätzliche Joins; die Positionssuche ergänzt Spielerdaten und Ereignisse ebenfalls vor der Pagination. Die 1M-Referenzmessungen zeigen hohe Latenzen, aber der aktuelle Lauf enthält noch keine isolierte Messung der einzelnen Abfragephasen.

## Vorschlag

- Materialisiere zuerst die nach der bestehenden stabilen Reihenfolge sortierten Partie-IDs und wende `LIMIT`/`OFFSET` an.
- Lade danach Details, Spieler- und Ereignisnamen nur für diese Seite.
- Nutze `AS MATERIALIZED` aus SQLite 3.35+. Die Mindestversion wird bei der CMake-Konfiguration geprüft.
- Behalte die bestehende separate exakte Trefferzählung und unveränderte Sortier-/Pagination-Semantik.
- Behalte die Änderung nur, wenn kontrollierte A/B-Messungen auf 100k und 1M keinen Rückschritt zeigen; andernfalls zurücknehmen oder Query-Plan neu entwerfen.

## Folgen und Verifikation

- Keine Schemaänderung und keine Datenmigration.
- Build-Abhängigkeit steigt auf SQLite 3.35+.
- `game_search_tests` und `position_search_tests` bestehen in Release nach der Änderung.
- Ein 100k-Lauf mit fünf Wiederholungen fand unter hoher Hostlast statt und ist wegen stark abweichender Importzeit kein A/B-Nachweis. 1M-Vergleich, kontrollierte Hostlast und 10M-Messung sind offen.

## Alternativen

- Gesamte Detailabfrage wie zuvor sortieren und paginieren: einfach, aber p95 bei großen Treffermengen ist hoch.
- Schemaindex für Datumssortierung ergänzen: könnte Suche beschleunigen, würde jedoch die Datenbankdatei vergrößern und eine Migration erfordern; erst nach Query-Plan- und Speicherbenchmark prüfen.
- Gesamttrefferzahlen approximieren oder weglassen: derzeit nicht gewählt, weil `totalMatches` Teil der API-Semantik ist.
