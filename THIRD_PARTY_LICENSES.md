# Lizenzinventar

ZelyraChess selbst: GPL-3.0-or-later, bestätigt durch den Projektverantwortlichen. Lizenztext: [LICENSE](LICENSE). Die endgültige Prüfung einer konkreten Binärdistribution, ihrer Quellen und Drittanbieterhinweise steht aus.

| Komponente | Verwendung | Lizenz und Prüfstand |
|---|---|---|
| Qt 6 Widgets, Qt SVG und Qt Concurrent | Build-/Laufzeitabhängigkeit | Qt wird je Modul unter unterschiedlichen Bedingungen angeboten. Die tatsächlich vertriebenen Module und ihre jeweiligen LGPL-/GPL- oder kommerziellen Bedingungen und Hinweise müssen vor Distribution geprüft werden. [Qt licensing](https://doc.qt.io/qt-6/licensing.html) |
| Clang/libFuzzer | optionales lokales Build- und Testwerkzeug, kein Bestandteil des Programms | LLVM-Projekt: Apache-2.0 mit LLVM-Ausnahmen; konkrete Distribution separat prüfen. [LLVM Developer Policy](https://llvm.org/docs/DeveloperPolicy.html) |
| Weston | optionales externes Werkzeug für isolierte Wayland-Tests, nicht mitgeliefert | Weston-Projekt verwendet MIT Expat; konkretes Systempaket samt Abhängigkeiten vor Distribution separat prüfen. [Weston-Lizenzhinweise](https://chromium.googlesource.com/external/anongit.freedesktop.org/git/wayland/weston/+/refs/heads/main/CONTRIBUTING.md) |
| OpenSSL 3 (`libcrypto`) | Build-Abhängigkeit des Qt-freien Datenbankimporters für SHA-256-Fingerprints; Systembibliothek, nicht eingebettet oder mitgeliefert | Ab OpenSSL 3.0 Apache License 2.0; nach GNU-Angaben mit GPLv3 kompatibel. Konkrete Systemversion und Hinweise vor Distribution prüfen. [OpenSSL-Lizenz](https://www.openssl-library.org/source/license/) · [GPLv3-Kompatibilität](https://www.gnu.org/licenses/quick-guide-gplv3.pdf) |
| libzip 1.7+ (`libzip`) | Build-/Laufzeitabhängigkeit des optionalen `.zcp`-ZIP-Prüfers; Systembibliothek, nicht eingebettet oder mitgeliefert | BSD-3-Clause (Upstream-Lizenzdatei); bei Distribution Copyright-, Bedingungen- und Haftungshinweis beilegen. [Upstream LICENSE](https://github.com/nih-at/libzip/blob/main/LICENSE) · [API-Dokumentation](https://libzip.org/documentation/) |
| SQLite 3 (`libsqlite3`) | Laufzeit-/Build-Abhängigkeit des Qt-freien Datenbankkerns ab 0.6.0; nicht eingebettet oder mitgeliefert | SQLite-Kern ist Public Domain; konkretes Systempaket und dessen Hinweise vor Distribution prüfen. [SQLite copyright](https://www.sqlite.org/copyright.html) |
| Stockfish | optionale externe Testreferenz; nicht mitgeliefert | GPL-3.0; bei Distribution zugehörigen Quellcode, Lizenztext und Lizenzpflichten für das konkrete Paket prüfen. [Stockfish](https://github.com/official-stockfish/Stockfish) |
| Fairy-Stockfish 11.1 (`fairy-stockfish`) | optionale, separat installierte externe UCI-Engine; nicht mitgeliefert | GPL-3.0; Systempaket `fairy-stockfish` 11.1-1 unter Linux Mint 22.3 lokal installiert und UCI-Handshake geprüft. Lizenztext des installierten Pakets: `/usr/share/doc/fairy-stockfish/copyright`; vor Weitergabe weiterhin Lizenz- und Quellcodepflichten des konkreten Pakets beachten. [Upstream](https://github.com/ianfab/Fairy-Stockfish) |
| python-chess (`chess` 1.11.2) | optionale, separat installierte Testreferenz; nicht mitgeliefert | GPL-3.0-or-later; bei einer Distribution separat prüfen. [Projekt und Lizenz](https://github.com/niklasf/python-chess) |
| Schachbibliothek | keine eingebunden | Vor Integration Lizenz und Herkunft prüfen. |
| Figuren und Icon | Für ZelyraChess erstellte SVGs in `resources/pieces` und `resources/icons`, unter Projektlizenz GPL-3.0-or-later | Kein Drittanbieter-Figurensatz eingebunden; Rechte weiterer Assets vor Integration prüfen. |

Dies ist eine vorläufige technische Bestandsaufnahme und keine abschließende Prüfung einer fertigen Distribution.
