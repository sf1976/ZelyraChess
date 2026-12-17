# ADR 0018: Provenienzgebundener Cache für endliche UCI-Analysen

**Status:** accepted for 0.5.4. **Datum:** 2026-12-17.

## Kontext

Eine erneute Tiefensuche kann bereits berechnete Engine-Arbeit wiederholen. Ergebnisse dürfen aber nicht ausgetauscht werden, wenn Engine, Neural Network, Optionen, Stellung oder Suchbudget abweichen. Eine Cache-Wiedergabe muss sich für die Oberfläche wie ein regulärer UCI-Info-Datenstrom verhalten.

## Entscheidung

- Ein Engine-Fingerabdruck wird asynchron berechnet und umfasst SHA-256 der ausführbaren Datei, Startargumente, Engine-Identität, dynamisch gemeldetes UCI-Optionsschema sowie SHA-256 erkannter externer Dateien (insbesondere als NNUE/Eval/Network deklarierte Dateien).
- Ein Analyse-Schlüssel wird als SHA-256 über kanonisch serialisierte Provenienz erzeugt: Engine-Fingerabdruck, tatsächlich effektive automatische UCI-Optionen, Start-FEN, vollständiger legaler UCI-Verlauf, Chess960, Tiefe und effektives MultiPV.
- Nur endliche Suchen sind cachefähig. Scores je angefordertem PV-Rang müssen mindestens die Zieltiefe erreicht haben. Unendliche, abgebrochene und unvollständige Suchen werden nicht gespeichert.
- Pro Rang wird nur eine exakte Score-Infozeile mit ausreichender Tiefe gespeichert; begrenzte Scorezeilen werden ausgeschlossen. Der SHA-256-Dateischlüssel wird aus der kanonischen JSON-Provenienz gebildet und bei Lesezugriff erneut geprüft. Ein Treffer wird asynchron über dieselben `analysisInfo`-/`analysisFinished`-Signale zurückgegeben. Anfrage-ID und laufender Request verhindern veraltete Treffer.
- Jeder Eintrag ist ein separates versioniertes JSON mit Provenienz und maximal acht UCI-Infozeilen. Ein zusätzlicher SHA-256-Digest bindet den vollständigen Inhalt, sodass Scoreänderungen oder Beschädigung als Miss erkannt werden. `QSaveFile` ersetzt atomar; Eintragsgröße ist begrenzt und höchstens 512 Einträge bleiben im Cacheverzeichnis.
- Cachedateien und Engineausgaben werden weiterhin als untrusted behandelt. Der Engine-Manager validiert Treffer mit dem UCI-Info-Parser, verlangt eindeutige PV-Ränge und exakte Scores und leitet sie erst dann über die gleichen Signale wie Live-Zeilen weiter. Cachefehler führen zu einem normalen Engine-Miss.

## Folgen

- Binärdatei- und Netzdatei-Hashing blockiert den GUI-Thread nicht. Der Engine-Auftrag wartet im Hintergrund auf den Fingerabdruck.
- Cache-I/O ist auf 160 KiB pro Eintrag begrenzt; es gibt keine Datenbankmigration und keinen Cacheaustausch zwischen Rechnern.
- Veraltete oder ungültige Einträge liefern einen Miss; sie werden nicht als Engine-Fakten angezeigt.
- Scores bleiben in der UCI-Seite-am-Zug-Perspektive gespeichert und gehen für Darstellung erneut durch die vorhandene perspektivische Normalisierung.
