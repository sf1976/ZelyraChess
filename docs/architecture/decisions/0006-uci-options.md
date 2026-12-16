# ADR 0006: Dynamische UCI-Optionen

- Status: angenommen
- Datum: 2026-12-16
- Arbeitspaket: ZC-0.2.1

## Kontext

UCI-Engines veröffentlichen ihre Fähigkeiten und veränderbaren Einstellungen während des `uci`-Handshakes. Engine-Optionen unterscheiden sich zwischen Implementierungen und Versionen; hart codierte Stockfish-Namen wären deshalb nicht allgemein gültig. Engine-Deklarationen und Werte gelten als nicht vertrauenswürdige Prozesseingaben.

## Entscheidung

Der Prozessadapter speichert deklarierte UCI-Optionen typisiert (`check`, `spin`, `combo`, `button`, `string`). Namen, Typen, Wertebereiche, Auswahlmöglichkeiten, Zeilen und Gesamtanzahl werden begrenzt. Einstellungsänderungen sind nur für angekündigte Optionen zulässig und werden anhand des Typs geprüft, bevor `setoption` an den Engine-Prozess geschrieben wird.

Die GUI erstellt ein Optionsfenster anhand dieser Metadaten. Werte werden lokal unter einer Kennung gespeichert, die den vollständigen Engine-Pfad hasht und den Optionsnamen URL-kodiert. Beim nächsten Engine-Start werden gespeicherte Werte erneut gegen die aktuell gemeldeten Optionen geprüft und erst dann angewendet. Persönliche Engine-Einstellungen werden nicht in die Wiederherstellungsdatei oder ins Repository geschrieben.

Engine-Ausgaben werden nicht in eine Shell interpoliert. Die GUI prüft einen zurückgegebenen Zug nochmals gegen die analysierte Stellung und verwirft Ergebnisse, wenn sich die Stellung geändert hat.

## Folgen

- Andere UCI-Engines benötigen keine anwendungsspezifische Optionsliste.
- Werte aus veralteten Engine-Versionen können verworfen werden, wenn sie nicht mehr zum neuen Typ oder Wertebereich passen.
- Optionsprofile, Threads-/Speicherbudgets und MultiPV-Verwaltung bleiben separate Arbeitspakete.
- QSettings ist lokale Benutzereinstellung und wird nicht als portable Engine-Konfiguration exportiert.

## Verifikation

Fake-Engine-Tests decken alle fünf Optionstypen, Mehrwortnamen und Combo-Werte, ungültige Werte, persistente Speicherung und Wiederanwendung beim nächsten Start ab. Eine GUI-Option wird nicht als verfügbar angenommen, bevor der UCI-Handshake abgeschlossen ist.
