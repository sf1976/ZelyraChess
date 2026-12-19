# ADR 0023: Laufzeit-Themes und Standard-Studio-Layout

**Status:** accepted for 0.6.4. **Datum:** 2026-12-17.

## Kontext

Themewechsel änderten nur die globale QApplication-Palette; bereits vorhandene Widgets behielten ihre beim Erzeugen übernommene Plattformpalette. Außerdem lagen die FEN-Menüeinträge im Übersetzungskatalog im Kontext `QWidget`, während der Code `QObject::tr` abfragte. Das vorherige Layout legte die Zugliste rechts und das gesamte Engine-Panel unten ab und entsprach nicht der gewünschten Brett-/Informationsaufteilung.

## Entscheidung

- Ein Themewechsel setzt die Anwendungspalette, die QWidget-Standardpalette und die Palette aller existierenden Widgets. Damit aktualisieren sich auch bereits sichtbare Fenster und Docks.
- Disabled-Text im hellen Theme nutzt `#505a53`, im dunklen `#a8b2aa`.
- FEN-Menütexte und das Engine-Protokoll nutzen `QWidget::tr`, passend zu den Einträgen im deutschen Übersetzungskatalog.
- Das Standardlayout platziert das Brett zentral links, Engine-Informationen und Zugliste als vertikale rechte Docks und das Engine-Protokoll unten über die Breite. Ein scrollbarer Engine-Bereich hält die vertikale Teilung auch bei den zahlreichen Analyse-Steuerelementen nahe 1:1. Die derzeit lokal verwendete Dockanordnung ist als eingebetteter Fallback gespeichert; ein gültiges persönliches Layout in `QSettings` hat weiterhin Vorrang.
- Die persistente Docklayout-Version wird von 1 auf 2 erhöht. Alte Docklayouts werden verworfen, Geometrieeinstellungen bleiben erhalten.

## Folgen

- Die neue Vorgabe gilt für neue Sitzungen und einmalig für Benutzer mit `docks_v1`; danach bleiben individuelle Änderungen über `docks_v2` erhalten.
- Qt-Regressionen prüfen Palettepropagation, Disabled-Farbwerte, Sprachwechsel, Dockpositionen, Verwendung des eingebetteten lokalen Layouts und ungefähre Flächenanteile. Reale HiDPI-/Mehrmonitor- und Wayland/X11-Usability-Prüfung bleibt offen.
