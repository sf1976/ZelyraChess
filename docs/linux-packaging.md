# Linux-Distributionspakete

Die folgenden Befehle erstellen lokale Artefakte. Verwende einen sauberen Quellstand und dokumentiere die Version aus `VERSION`, den Commit, die Architektur, die Toolchain und die SHA-256 der fertigen Dateien.

## Debian 13

Installiere die Entwicklungsabhängigkeiten aus der [Build-Anleitung](../README.md#voraussetzungen). Qt Multimedia gehört mit `qt6-multimedia-dev` zu den Build-Abhängigkeiten. Die DEB-Laufzeitabhängigkeiten werden für Debian 13 deklariert.

```bash
cmake --preset release
cmake --build --preset release --parallel 2
ctest --preset release
export SOURCE_DATE_EPOCH=$(git log -1 --format=%ct)
cpack --config build/zelyra-release/CPackConfig.cmake -G DEB -B build/dist/deb
dpkg-deb --info build/dist/deb/zelyrachess_1.3.1_amd64.deb
```

`dpkg-deb -x` entpackt ein DEB zur Prüfung ohne Systeminstallation. Desktop-Datei, AppStream-Metadaten, SVG-Icon und Übersetzungen liegen unter `usr/share`. [CPack-DEB-Dokumentation](https://cmake.org/cmake/help/latest/cpack_gen/deb.html)

## AppImage

Baue das Release auf der ältesten unterstützten glibc-Basis. Für den geprüften lokalen Build ist das Debian 13 auf x86-64. Stelle `linuxdeploy` und sein Qt-Plugin bereit und setze `QMAKE` auf das zu diesem Build gehörende Qt-6-qmake. Das Qt-Plugin muss neben `linuxdeploy` oder im `PATH` liegen.

```bash
QMAKE=/usr/bin/qmake6 bash scripts/package-appimage.sh \
  build/zelyra-release /pfad/zu/linuxdeploy-x86_64.AppImage build/dist/appimage
APPIMAGE_EXTRACT_AND_RUN=1 build/dist/appimage/ZelyraChess-1.3.1-x86_64.AppImage --version
```

Die lokal verwendeten Werkzeugversionen sind `linuxdeploy 1-alpha-20251107-1` und `linuxdeploy-plugin-qt 1-alpha-20250213-1`. Die Qt-Copyright-Dateien aus den Qt-Präfixen und der LGPL-3-Lizenztext werden zusätzlich in das AppImage kopiert. Bei umverpackten oder auf mehrere Präfixe verteilten Qt-Modulen kann `QT_LICENSE_PREFIXES` eine durch Doppelpunkte getrennte Präfixliste setzen. `LGPL_LICENSE_FILE` kann auf den passenden Text der Builddistribution zeigen. Die individuellen Copyright-Dateien der gebündelten Debian-Bibliotheken liegen unter `usr/share/doc`. [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy/releases/tag/1-alpha-20251107-1) · [Qt-Plugin](https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/tag/1-alpha-20250213-1)

Der AppImage-Starter ergänzt den eingebetteten Datenordner in `XDG_DATA_DIRS`. So findet die App ihr mitgeliefertes Update-Skript. Das Skript baut bei Bestätigung eine separate Quellcodeinstallation unter `~/.local`. Für ein Update des AppImage selbst ersetzt du die heruntergeladene Datei durch das neuere AppImage.
