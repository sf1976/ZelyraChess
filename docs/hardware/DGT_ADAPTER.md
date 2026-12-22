# Elektronische Schachbretter – DGT-Adapter (Roadmap 1.9.0)

Stand: 22. Dezember 2026

## Implementierter Softwarestand (`src/hardware/electronic_board_adapter.h`)
- Abstrakte Adapterschnittstelle `IElectronicBoardAdapter` mit Zustandsmodell (`Disconnected`, `Connecting`, `Connected`, `Error`) und expliziter Kennzeichnung `hardwareVerified`.
- Inkrementeller DGT-Seriell-Protokollparser (`dgt::DgtStreamParser`):
  - Verarbeitet fragmentierte und zusammengefasste Datenpakete sowie Resynchronisation auf Nachrichten-Header (`MSB = 1`).
  - Dekodiert `DGT_MSG_BOARD_DUMP` (`0x86`, 67 Bytes) und `DGT_MSG_FIELD_UPDATE` (`0x8e`, 5 Bytes) inklusive aller 13 Figurencodes (`0x00`–`0x0C`).
  - Rekonstruiert FEN-Brettstellungen (`DgtBoardState::toFenPlacement()`) und leitet eindeutige legale Züge gegen den ZelyraChess-Kern ab (`dgt::inferLegalMoveFromBoardPlacement()`).
- Automatisierte Protokoll- und Zugableitungstests in `tests/integration/extensions_and_ops_tests.cpp`.

## Offene Hardware-Abnahme (verbindlich gemäß `AGENTS.md`)
- **Status:** Protokollschicht und Zugerkennung sind automatisiert getestet; **ein Test auf realer DGT-Hardware (z. B. DGT USB e-Board / DGT Smart Board) steht mangels angeschlossenem Prüfgerät noch aus.**
- Punkt `1.9.0` bleibt daher in `ROADMAP.md` transparent als **offene Hardwareprüfung** markiert, bis eine reale Geräteabnahme protokolliert wurde.
