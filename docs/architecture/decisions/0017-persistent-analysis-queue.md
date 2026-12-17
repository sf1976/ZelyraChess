# ADR 0017: Persistente Vollpartie-Analysewarteschlange

**Status:** accepted for 0.5.3. **Datum:** 2026-12-17.

## Kontext

Eine Analyse über einen Variantenbaum kann lange dauern. Der bisherige Ablauf hielt Aufträge und Fortschritt ausschließlich im Speicher; ein Stopp oder Prozessende verlor die Möglichkeit, am nächsten unanalysierten Knoten fortzufahren.

## Entscheidung

- Die Warteschlange wird als versionsgebundenes JSON im benutzerspezifischen Anwendungsdatenverzeichnis abgelegt.
- `QSaveFile` ersetzt die Datei atomar. Eingaben sind durch Dateigröße, Jobzahl, Zugpfadlänge und vollständige legale UCI-Replay-Prüfung begrenzt.
- Ein Job enthält Knoten-ID, Halbzug, Start-FEN, Ziel-FEN, UCI-Pfad und Chess960-Kennzeichnung. Der Cursor bezeichnet den ersten noch offenen Job.
- Beim Programmstart wird ein gespeicherter Zustand `running` zu `paused`; Engines starten niemals ohne ausdrückliche Fortsetzung.
- Eine Fortsetzung wird nur angeboten, wenn wiederhergestellte Knoten, FENs, Elternbeziehungen und Zugpfade mit dem gespeicherten Spielbaum übereinstimmen.
- Pause persistiert den aktuellen Cursor. Der gerade laufende Knoten wird bei Fortsetzung wiederholt, weil Teilergebnisse dieses Releases noch flüchtig sind.
- Abbruch und Abschluss sind eigene persistierte Zustände. Beschädigte/inkompatible Dateien bleiben unangetastet.

## Folgen

- Der Warteschlangenstand ist crash-resistent, Analysewerte und Bericht bleiben bis 0.5.4 beziehungsweise späteren Persistenzpaketen flüchtig.
- Derselbe Zugpfad wird pro Knoten wiederholt gespeichert; harte Grenzen verhindern unbegrenzte Eingaben. Eine kompaktere Baumkodierung kann bei Messbedarf folgen.
- Queue-Formatversion 1 ist intern und wird bei späteren Änderungen explizit migriert oder sicher abgewiesen.
