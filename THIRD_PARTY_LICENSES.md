# Lizenzinventar

ZelyraChess selbst: GPL-3.0-only, bestätigt durch den Projektverantwortlichen. Lizenztext: [LICENSE](LICENSE). Die endgültige Prüfung einer konkreten Binärdistribution, ihrer Quellen und Drittanbieterhinweise steht aus.

| Komponente | Verwendung | Lizenz und Prüfstand |
|---|---|---|
| Qt 6 Widgets und Qt SVG | Build-/Laufzeitabhängigkeit | Qt wird je Modul unter unterschiedlichen Bedingungen angeboten. Die tatsächlich vertriebenen Module und ihre jeweiligen LGPL-/GPL- oder kommerziellen Bedingungen und Hinweise müssen vor Distribution geprüft werden. [Qt licensing](https://doc.qt.io/qt-6/licensing.html) |
| SQLite | geplant, noch nicht eingebunden | SQLite-Kern ist Public Domain; konkrete Paketbestandteile vor Distribution prüfen. [SQLite copyright](https://www.sqlite.org/copyright.html) |
| Stockfish | optionale externe Testreferenz; nicht mitgeliefert | GPL-3.0; bei Distribution zugehörigen Quellcode, Lizenztext und Lizenzpflichten für das konkrete Paket prüfen. [Stockfish](https://github.com/official-stockfish/Stockfish) |
| Schachbibliothek | keine eingebunden | Vor Integration Lizenz und Herkunft prüfen. |
| Figuren | Für ZelyraChess erstellter SVG-Satz in `resources/pieces`, unter Projektlizenz GPL-3.0-only | Kein Drittanbieter-Figurensatz eingebunden; Rechte weiterer Assets vor Integration prüfen. |

Dies ist eine vorläufige technische Bestandsaufnahme und keine abschließende Prüfung einer fertigen Distribution.
