# ADR 0042 – Lokale Buchverwaltung und Analyseberater

**Status:** umgesetzt im Entwicklungszweig 0.7.10–0.7.12.

Der Polyglot-Kern verarbeitet normgerechte Schlüssel und Zugkodierungen unabhängig von Qt. Das Desktopwerkzeug behandelt das aktive Buch als unveränderlichen Snapshot. Datei-, PGN- und Datenbankoperationen verwenden einen Qt-Hintergrundauftrag. Die Buchdatei wird wie im bisherigen Kern über eine private temporäre Datei atomar ersetzt. Das Fenster prüft Größe und Änderungszeit unter einem Dateilock gegen den geladenen Stand. Import und Verwaltung nutzen das vorhandene Polyglot-Format und die vorhandene PGN-/SQLite-Infrastruktur.

Der Eröffnungsberater führt Buchgewichte und beobachtete Ergebnisse als separate Ansichten. Der lokale SQLite-Zugriff öffnet nur eine bestehende Datenbank und schreibt keine Migration. Der optionale Online-Adapter verwendet einen kurzlebigen Token im Dialog, einen festen HTTPS-Host, begrenzte Antworten und keine Weiterleitungen. Stellungsgenerationen verwerfen veraltete Antworten; ein Stellungswechsel startet keine Onlineanfrage.

Die erweiterte Endspielansicht nutzt die Root-Alternativen des vorhandenen Fathom-Adapters. Alle ausgegebenen Züge werden erneut im Regelkern geprüft. Der Qt-Aufrufer führt pro Fenster maximal eine Syzygy-Anfrage gleichzeitig aus und fasst nachfolgende Stellungswechsel zusammen. WDL ohne DTZ bleibt als eigener Zustand sichtbar. Partieenden und Ansprüche stammen aus dem Partiekern.
