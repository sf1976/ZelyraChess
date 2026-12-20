# Auto232: Machbarkeitsprüfung

**Entscheidung für 0.8:** Die lokale Engine-Ausführung verwendet UCI und CECP. Auto232 erhält vorerst keinen Adapter. Ein optionales serielles Modul wäre bei belegtem Bedarf und reproduzierbarer Hardware-Interoperabilität denkbar.

Die [Shredder-Anleitung](https://download.shredderchess.com/pc/sc3/manual/ShredderManual.pdf#page=52) dokumentiert einen Autoplayer-Modus über Nullmodemkabel mit Master und Slave. Sie setzt einen kompatiblen Gegenspieler voraus. Der [historische REBEL-Hinweis](https://www.rebel.nl/auto232.htm) beschreibt ebenfalls ein serielles Zwei-Rechner-Setup. Der [Protokollüberblick](https://chessprogramming.org/Auto232) ordnet die Schnittstelle als Vorgänger moderner Engine-Protokolle ein. Diese Quellen belegen den Einsatz, ersetzen aber keine vollständige Spezifikation und keine Lizenzfreigabe für fremden Implementierungscode.

Ein Linux-Prototyp würde einen explizit gewählten seriellen Port, dokumentierte Parameter und eine klare Zustandsmaschine für Seitenwahl, Zug, Bestätigung und Partieende benötigen. Ein Test über Pseudoterminals kann Fragmentierung, fehlerhafte Nachrichten und Abbrüche abdecken. Er ersetzt keinen Versuch mit zwei benannten, kompatiblen Gegenstellen und bekanntem Kabel beziehungsweise USB-Seriell-Adapter. Vor Freigabe müssen Zugfolge, Farbwechsel, Spielstand nach Abbruch, keine doppelte Zugübernahme und Dateispeicherung an diesen Gegenstellen geprüft werden.

Ein späterer Adapter soll nur legal validierte Züge an den Schachkern weitergeben. Er gehört in ein isoliertes Modul, ist optional und darf weder Netzwerkzugang noch fremden Binärcode voraussetzen. Für diese Prüfung wurde keine Auto232-Hardware getestet.
