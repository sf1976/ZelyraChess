# ADR 0015: Typisierte Bewertungsdaten und Graphansicht

**Status:** accepted for 0.5.1. **Datum:** 2026-12-17.

## Kontext

ZelyraChess zeigt aktuelle UCI-Scores aus Weißperspektive, speichert sie aber nicht an Partieknoten und kennt keine WDL-Ausgabe. Ein Graph darf weder unterschiedliche Scorearten vermischen noch Daten für nicht analysierte Stellungen vortäuschen.

## Entscheidung

- Parserdaten trennen Centipawn, Matt und optionale WDL-Wahrscheinlichkeiten.
- UCI-WDL-Werte werden als Werte der Engine für die Seite am Zug interpretiert; vor Anzeige werden Gewinn und Verlust bei Schwarzperspektive vertauscht.
- Kurzlebige GUI-Samples sind an Engine-ID, Suchgeneration und Game-Node-ID gebunden. Persistenz und Cache-Schlüssel folgen in späteren Paketen.
- Der Graph zeigt nur vorhandene Samples entlang des aktuellen Variantenpfads. Er interpoliert keine Lücken.
- Matt bleibt ein eigener Marker mit exaktem Matewert, keine willkürliche Centipawn-Konstante.

## Folgen

- Unterschiedliche Engines können unterschiedliche oder keine WDL-Modelle liefern; die GUI kennzeichnet fehlende WDL als nicht verfügbar.
- Graphwerte sind nur so vergleichbar wie Engine-Version, Optionen, Tiefe und verwendete Stellung. Metadaten dafür bleiben sichtbar bzw. abrufbar.
- Für den aktuellen Release-Schritt werden keine Analyseergebnisse über einen Programmneustart hinweg gespeichert.

## Referenzen

- Stockfish UCI-WDL erläutert `wdl win draw loss` als per-mille-Werte bei aktivierter `UCI_ShowWDL`: https://github.com/official-stockfish/Stockfish/wiki/UCI-%26-Commands
- Leela Chess Zero beschreibt den verbreiteten UCI-`wdl`-Ausdruck und die 1000er-Skalierung: https://draft.lczero.org/blog/2020/04/wdl-head/
