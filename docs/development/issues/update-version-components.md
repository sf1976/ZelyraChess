# Updateprüfung für Versionen mit drei oder vier Bestandteilen

**ID** · ZC-UPDATE-VERSION. **Status** · Für ein späteres Release vorgesehen.

Die Updateprüfung im veröffentlichten v1.3.2.1 und älteren Builds verlangt drei Versionsbestandteile. Das zugehörige Shell-Skript verlangt dasselbe Format. Daher können diese Builds `v1.3.2.1` nicht über diesen Weg installieren.

## Ziel und Abhängigkeiten

Die GUI und das Installationsskript unterstützen dieselben stabilen Tags wie `VERSION` und CMake. In Flatpak verwendet die Installation die durch Flatpak konfigurierte Quelle. Die GUI verweist auf diese Quelle.

## Abnahme

- Die GUI ordnet `1.3.2 < 1.3.2.1 < 1.3.2.10 < 1.3.3` numerisch ein. Ein vierter Bestandteil mit Wert null ändert die Rangfolge nicht.
- Das Installationsskript akzeptiert `v1.3.2` und `v1.3.2.1`. Beide Prüfungen lehnen kürzere, längere oder mit Text ergänzte Versionen ab.
- „Nach Aktualisierungen suchen …“ zeigt im Flatpak die zuständigen Aktualisierungswege an.

## Lokale Prüfung

Im KDE-SDK 6.10 bestanden `board_tests`, `github_updater_script_syntax` und `github_updater_rejects_untrusted_tag` im Debug-Build. Eine isolierte Shell-Prüfung hat zusätzlich die Tag-Annahme mit einem Git-Ersatz ohne Netzwerk geprüft. Die vollständige Installation einer GitHub-Quellcodeversion über die GUI war nicht Teil dieser Prüfung.

Der Flatpak-Release-Build ließ sich über `flatpak update --user eu.zelyra.ZelyraChess` aus `zelyra-local` installieren. Die installierte App meldet `ZelyraChess 1.3.2.1` und enthält das korrigierte Skript. Der Flatpak-Commit beginnt mit `675c113bd0aa`.

Ein GitHub-Quellcode-Update benötigt die Bestätigung in der GUI. Die Verteilung eines Flatpak über eine öffentliche Quelle gehört zur Paketveröffentlichung.
