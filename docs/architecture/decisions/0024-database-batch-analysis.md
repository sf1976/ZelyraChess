# ADR 0024: Wiederaufnehmbare Datenbank-Stapelanalyse

- **Status:** Angenommen
- **Datum:** 2026-12-17
- **Release:** 0.6.4

## Kontext

Partieanalysen sollen aus großen SQLite-Datenbanken entstehen, ohne den GUI-Thread zu blockieren oder Analyseergebnisse von ihrer Engine-Herkunft zu trennen. Ein Prozessabbruch darf bestätigte Ergebnisse nicht verlieren. Engine-Ausgaben und Datenbankzugriffe müssen als getrennte, begrenzte Arbeit behandelt werden.

## Entscheidung

- Der PGN-Visitor liest gefilterte Partien streamend und ignoriert UI-Pagination. Der Planer begrenzt einen Auftrag auf höchstens 100.000 Stellungen und zwei Millionen kumulierte Zugtokens. Ein Grenzübertritt verwirft den unvollständigen Plan mit einer sichtbaren Fehlermeldung.
- Die Warteschlange bleibt eine atomar geschriebene JSON-Datei. Format v3 speichert Quellpartie-IDs und bei Datenbankaufträgen den kanonischen Datenbankpfad; Formate v1 und v2 bleiben lesbar. Ein beim Laden als „running“ gespeicherter Auftrag wird als pausiert behandelt. Eine Queue mit abweichendem oder fehlendem Datenbankpfad lässt sich nicht als Datenbankauftrag fortsetzen.
- Jede Engine analysiert eine Stellung mit endlicher Suchtiefe. UCI-Zeilen werden geparst und begrenzt; nur legale Positionsdaten, bewertete Hauptvarianten und strukturierte Metadaten werden gespeichert.
- Centipawn- und Mattbewertungen werden getrennt markiert und vor dem Schreiben auf Weißperspektive normalisiert. Engine-Fingerprint, effektive Suchparameter und Request-Provenienz werden gemeinsam mit dem Ergebnis gespeichert.
- Pro Stellung schreibt ein Worker mit eigener SQLite-Verbindung alle Engine-Ergebnisse in einer Transaktion. Erst nach Commit rückt der Queue-Cursor atomar vor. Ein Absturz zwischen Datenbank-Commit und Cursor-Update kann eine Stellung erneut rechnen lassen; der eindeutige Schlüssel macht das erneute Schreiben idempotent.
- Queue-Planung, Queue-Wiederherstellung und Ergebniswrites laufen über QtConcurrent außerhalb des UI-Threads. Der Controller sendet Ereignisse zurück an die GUI und begrenzt Abbruch und Pause auf sichere Transaktionsgrenzen.
- 0.6.4 bietet im Engine-Menü Spielerfilter, Suchtiefe, MultiPV, Fortschritt, Pause, Abbruch und Wiederaufnahme. Der lokale DB-Pfad wird in Anwendungseinstellungen gemerkt. Datenbankdateien können über einen dauerhaften lokalen Katalog ausgewählt und entfernt werden.

## Folgen und Grenzen

- Eine Stapelwarteschlange enthält derzeit höchstens 100.000 Stellungen und analysiert Hauptvarianten, keine PGN-Nebenvarianten. Größere Aufträge benötigen spätere Paging-/Checkpoint-Arbeit.
- `DatabaseCollection` hält Verbindungen sitzungsgebunden; der persistente GUI-Katalog speichert Dateipfade und öffnet die jeweils ausgewählte Datenbank bei Bedarf.
- SQLite-Analyseergebnisse sind an Game-ID, Stellungshalbzug, Fingerprint, Tiefe und MultiPV gebunden. Engine-Binary- und Netzwerkänderungen erhalten unterschiedliche Provenienz.
- Lange Engine-Rechnungen und Prozessabbrüche müssen weiter mit realen Engines und Performance-Datensätzen geprüft werden, bevor das 0.6.4-Release-Gate geschlossen wird.
