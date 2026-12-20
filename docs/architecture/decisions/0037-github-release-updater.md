# ADR 0037: Lokale Updates aus GitHub-Releases

**Status:** accepted for 0.7.0. **Datum:** 2026-12-19.

## Kontext

Die gewünschte Anwendung soll neue Versionen direkt aus dem offiziellen GitHub-Repository laden, lokal bauen und ohne Root-Rechte installieren können. Das laufende Programm darf dabei erst ersetzt werden, nachdem Konfiguration und Build erfolgreich waren.

## Entscheidung

- Für Quellcodeinstallationen fragt das Hilfe-Menü die GitHub-API für `sf1976/ZelyraChess` nach dem neuesten veröffentlichten stabilen Release ab. Tags haben die Form `vMAJOR.MINOR.PATCH` mit einem optionalen vierten numerischen Bestandteil für Bugfixes. Die GitHub-Release-URL muss exakt zum Tag passen.
- Für Flatpak-Installationen verweist das Hilfe-Menü auf das Softwarecenter und `flatpak update eu.zelyra.ZelyraChess`. Das verfügbare Update richtet sich nach der Paketquelle der Installation.
- Der Download und Build startet erst nach ausdrücklicher Auswahl von „Bauen und installieren“. Der Quellcode wird vom genauen Release-Tag geklont und im Nutzerkontext gebaut.
- Das Update unterstützt zunächst die Installation unter `~/.local`; erforderliche Werkzeuge und Entwicklungsabhängigkeiten müssen bereits lokal verfügbar sein. Es werden keine Systempakete und keine Root-Rechte verwendet.
- Build und Zwischeninstallation erfolgen unter `~/.local/share/zelyrachess/update-staging`. Installationsdateien werden nach erfolgreichem Build einzeln atomar verschoben; vorhandene Dateien werden gesichert und bei Fehlern bestmöglich wiederhergestellt.
- Während der Dateiaustausch läuft, lässt sich die Anwendung nicht schließen. Nach Erfolg wird ein Neustart der Anwendung empfohlen.
- Benutzerlayouts in `QSettings` haben Vorrang. Die lokale Dockanordnung wird als eingebetteter Fallback für neue oder beschädigte Layoutdaten verwendet.

## Folgen und Grenzen

- Netzwerkprüfung und Build-/Installationsprotokoll bleiben im UI-Thread-freien Prozess bzw. asynchronen Qt-Netzwerkpfad; die UI bleibt während der Buildausgabe bedienbar.
- Die GitHub-Release-Tags sind derzeit nicht kryptografisch signiert. HTTPS und feste Repository-Prüfung bestätigen Transport und Herkunftsadresse, nicht die Signatur der Quellrevision.
- Der automatische Updatepfad ist Linux-first und benötigt `git`, `cmake`, `ninja`, einen C++23-Compiler sowie die dokumentierten Qt-/SQLite-/OpenSSL-/libzip-Entwicklungsdateien.
- Plattformübergreifende Updates, Paketmanager-Installationen in `/usr` und automatische Installation fehlender Systemabhängigkeiten sind nicht Teil dieses ersten Updatepfads.
- Die Projektversion stammt verbindlich aus der Repository-Datei `VERSION`; CMake generiert daraus sowohl `--version` als auch die Versionsprüfung des Updaters. Ein Regressionstest vergleicht die gebaute Programmversion mit dem Projektwert. Damit wird vermieden, dass ein korrekt gebautes Update nach einem Neustart weiterhin eine veraltete Versionsnummer meldet.
