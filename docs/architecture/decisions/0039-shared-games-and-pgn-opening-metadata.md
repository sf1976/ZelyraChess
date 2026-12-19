# ADR-0039: Lokale Historie geteilter Partien und PGN-Eröffnungsdaten

**Status:** angenommen

## Kontext

Der vorhandene „Partie teilen“-Ablauf lädt PGN nach ausdrücklicher Einwilligung zum öffentlichen Viewer, zeigt den Link aber nur einmal an. Nutzer brauchen eine private, persistente Historie, die unabhängig von geöffneten Importdatenbanken verfügbar ist. Zugleich soll der gebündelte Eröffnungskatalog in der Partieanzeige und in PGN-Metadaten verwendet werden. Chess960-PGN muss von Parsern akzeptiert werden, die Shredder-FEN-Dateirechte ablehnen.

## Entscheidung

- Ein eigener, versionierter SQLite-Speicher `shared-games.sqlite` liegt unter `QStandardPaths::AppDataLocation`. Er speichert die exakt exportierte PGN, die validierte Viewer-URL und den Erstellungszeitpunkt. Er ist unabhängig von Nutzerimporten und Datenpaketdatenbanken.
- Speicherung und Listenabfrage laufen außerhalb des GUI-Threads. Der Link bleibt auch bei lokalem Schreibfehler verfügbar; die UI weist dann ausdrücklich darauf hin, dass er nicht lokal gesichert wurde.
- Die GUI bietet Historie, PGN-Vorschau, Link kopieren/öffnen, PGN-Export und Löschen.
- ECO/Opening/Variation stammen aus demselben gebündelten `OpeningCatalog`, der bereits für PGN-Datenbankimporte verwendet wird. Die Klassifikation folgt der Hauptvariante für PGN und der ausgewählten Linie für die Statusanzeige.
- Für Chess960 erzeugt der PGN-Serializer X-FEN-Rechte `KQkq`; der Positionsparser mappt sie bei `Variant "Chess960"` verlustfrei auf interne Dateirechte. Standard-FEN-Ausgaben bleiben unverändert.
- Spielernamen sind Game-Metadaten. Sessionformat V5 speichert UTF-8-Namen hexadezimal; ältere Sessionformate V1–V4 bleiben lesbar.

## Folgen

- Öffentliche Viewer-Links bleiben öffentlich; die lokale Datenbank ändert deren Zugriff oder Lebensdauer nicht.
- Die Datenbank enthält sensible Partieinhalte lokal und wird mit den regulären Anwendungsdaten gesichert. Sie wird nicht automatisch synchronisiert oder hochgeladen.
- Die Eröffnungsnamen entsprechen der Sprache des geprüften Quelldatensatzes; die Beschriftungen der Anwendung bleiben übersetzbar.
- Das Speicherformat ist eigenständig und per `PRAGMA user_version` versioniert, damit es nicht mit den verteilten Partiepaket-Schemata verwechselt wird.
