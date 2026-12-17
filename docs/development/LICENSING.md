# Abhängigkeiten und Lizenzprüfung

Projektlizenz: GPL-3.0-or-later, vom Projektverantwortlichen bestätigt. Das zentrale Inventar steht in ../../THIRD_PARTY_LICENSES.md. Noch keine Drittanbieter-Schachbibliothek integriert; deren Lizenz muss vor Aufnahme geprüft werden.

- Qt 6: je nach Modul und Distribution unterschiedliche Lizenzoptionen, einschließlich LGPL/GPL oder kommerziell; konkrete Module und Vertriebsform vor Veröffentlichung prüfen. LGPL-Pflichten einschließlich Austauschbarkeit und Bereitstellung erforderlicher Informationen beachten. [Qt licensing](https://doc.qt.io/qt-6/licensing.html), [Qt LGPL obligations](https://www.qt.io/development/open-source-lgpl-obligations).
- Stockfish: GPL v3; derzeit weder integriert noch mitgeliefert. Bei einer späteren Distribution Lizenztext und Anforderungen an Quellcodebereitstellung für die verteilte Engine beachten; die Folgen der konkreten Integration gesondert prüfen. [Stockfish](https://github.com/official-stockfish/Stockfish).
- SQLite: Kern ist Public Domain; noch nicht integriert. [SQLite copyright](https://www.sqlite.org/copyright.html).

Dies ist keine abschließende rechtliche Bewertung der späteren Distribution.
