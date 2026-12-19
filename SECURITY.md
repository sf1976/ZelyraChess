# Sicherheit

Importdateien, Engines und künftige Plugins sind nicht vertrauenswürdig. Keine Shell-Ausführung aus Benutzereingaben. Parser müssen Eingaben und Ressourcen begrenzen; Prozessisolation und kontrolliertes Beenden sind für spätere Engines einzuplanen. Der aktuelle FEN-Parser ist kein vollständiger Validator. Ein privater Meldeweg für Sicherheitslücken ist noch nicht eingerichtet; keine Geheimnisse in öffentliche Issues schreiben.

FEN-Eingaben sind auf 4096 Bytes begrenzt. Ein Folgezug einer Eingabe exakt an der Maximalgröße kann eine längere, wegen dieser Grenze nicht reimportierbare Ausgabe erzeugen; siehe ADR 0002. Sitzungswiederherstellungsdateien (`ZELYRA_SESSION_V1`, ADR 0003) werden ebenfalls als nicht vertrauenswürdig behandelt: Dateigröße (256 KiB) und Zugzahl (20.000) sind begrenzt, Startstellung, Zuglegalität und Remisansprüche werden beim Laden vollständig neu validiert und fehlerhafte Dateien abgewiesen. Begrenzte coverage-gesteuerte Fuzzläufe sind kein umfassender Sicherheitsnachweis.

Nicht lesbare, beschädigte oder unbekannte Wiederherstellungsdateien werden nicht automatisch gelöscht oder in derselben Sitzung überschrieben. Bei Schreib- oder Löschfehlern wird gewarnt. Dateioperationen laufen geordnet im Hintergrund. Eine QLockFile-Sperre schützt gegen andere kooperierende Instanzen, nicht gegen externe Änderungen an der Datei; bei abruptem Abbruch kann ein ausstehender Schreibauftrag verloren gehen.

## Anwendungsupdates

Die Updateprüfung fragt ausschließlich `https://api.github.com/repos/sf1976/ZelyraChess/releases/latest` ab und akzeptiert stabile Tags im Format `vMAJOR.MINOR.PATCH` mit passender Release-URL des festgelegten Repositorys. Heruntergeladen wird der exakte Tag über Git und HTTPS. Vor Build und Installation bestätigt die Person am Rechner den konkreten Release. Das Update wird zunächst in einem privaten Verzeichnis unter `~/.local/share/zelyrachess/update-staging` gebaut; erst danach werden Dateien unter `~/.local` ersetzt, mit Sicherungen und Rollback bei Installationsfehlern. Es werden weder Root-Rechte noch Shell-Interpolation von Release-Daten verwendet.

Der Build führt CMake-Konfiguration aus dem Release-Quellcode mit den Rechten des angemeldeten Benutzers aus. Release-Tags werden derzeit nicht kryptografisch signiert; HTTPS und die feste Repository-/Tag-Prüfung sind kein Ersatz für eine Signatur. Der Build benötigt lokal `git`, `cmake`, `ninja` sowie alle Qt-/C++-Entwicklungsabhängigkeiten. Fehlende Systempakete werden nicht automatisch installiert.
