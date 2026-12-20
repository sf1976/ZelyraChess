# ADR 0045: Optionales Syzygy-Paket bis fünf Figuren

- **Status:** Angenommen, Implementierung für v1.2.1; Veröffentlichung ausstehend
- **Datum:** 2026-12-20
- **Bezieht sich auf:** `src/tablebase/optional_package.*`, Tablebase-Dialog und GitHub Actions

## Kontext

Der in der Standardinstallation enthaltene Drei-/Vier-Figuren-Bestand ist klein. Ein vollständiger Fünf-Figuren-Bestand benötigt knapp 934 MiB und soll deshalb nicht in Programmquellcode oder Standardpaket eingecheckt werden. Der bestehende `.zcp`-Manager ist für PGN-Datenbanken ausgelegt und eignet sich nicht für Tablebase-Dateien. Die GUI darf bei einem großen Download oder Entpacken nicht blockieren. Ein Download muss vor Aktivierung vollständig auf Herkunft und Inhalt geprüft werden.

## Entscheidung

- Das Syzygy-Paket wird getrennt vom `.zcp`-Datenbankpaket verwaltet.
- Ein im Programm eingebetteter Descriptor pinnt Release-Asset-URL, Archivgröße und SHA-256. Ein versioniertes Quellenmanifest pinnt 220 flache WDL-/DTZ-Dateien einzeln mit URL, Größe und SHA-256.
- Download erfolgt ausschließlich auf ausdrückliche Nutzeraktion über Qt Network. Nur HTTPS und geprüfte HTTPS-Weiterleitungen sind zulässig; der Teil-Download kann per HTTP Range fortgesetzt werden.
- Vor der Installation werden Archivhash, erlaubte Namen, Dateizahl, Größenlimit und Hash jedes Dateiinhalts geprüft. Extraktion erfolgt in ein neues Staging-Verzeichnis auf dem Zieldateisystem. Die Aktivierung bewahrt und stellt eine bisherige Installation wieder her, falls der Wechsel fehlschlägt.
- Die Daten werden separat von GPL-3.0-or-later-Programmcode gekennzeichnet. Die dokumentierte Weiterverteilungsangabe stammt aus der Upstream-Erklärung des Syzygy-Generatorautors.
- Das reproduzierbare ZIP wird aus exakt den gepinnten Dateien durch den Release-Workflow erzeugt. Ein Push oder Merge allein veröffentlicht kein Release; die `workflow_dispatch`-Eingabe muss ausdrücklich aktiviert sein.

## Folgen

- Eine Installation erfordert Netzwerkzugriff erst nach bewusster Aktion und benötigt ausreichend freien Speicherplatz. Die Standardinstallation bleibt klein.
- Vor der Veröffentlichung des v1.2.1-Release-Assets kann die GUI das optionale Paket nicht herunterladen. v1.2.0 wurde bereits ohne dieses Asset veröffentlicht; bestehender Release-Tag und Release-Assets bleiben unverändert.
- Die Anwendung überprüft Hashes und Transport, aber eine Signatur des Paketmanifests ist derzeit nicht die Vertrauenswurzel. Der fest eingebettete Descriptor ist die veröffentlichte Vertrauenswurzel.
- Der echte Download und die Installation des rund 934 MiB großen Archivs bleiben ein gesonderter Netzwerk-/Hardwaretest, sofern die automatisierte CI ihn nicht sicher und reproduzierbar ausführt.

## Alternativen

- **In `.zcp` integrieren:** abgelehnt, weil das Format auf PGN-Datenbanken und ihre Registrierung ausgelegt ist.
- **Tablebases standardmäßig bündeln:** abgelehnt, weil es das Programm- und Distributionspaket um rund 934 MiB vergrößern würde.
- **Dynamisches Verzeichnislisting herunterladen:** abgelehnt, weil sich Quelle und Inhalt dann nicht über einen stabilen, gepinnten Descriptor verifizieren ließen.
