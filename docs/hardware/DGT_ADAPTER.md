# Elektronische Schachbretter – DGT, Millennium ChessLink, Certabo & Chessnut (Roadmap 2.9.0–2.9.1)

Stand: 22. Dezember 2026 · Release: **v2.9.0**

## Implementierter Funktionsumfang (`src/hardware/electronic_board_adapter.h` & `src/ui/hardware/electronic_board_dialog.h`)
- **GUI-Zugang:** **Partie → Elektronisches Schachbrett (DGT / ChessLink / Certabo / Chessnut)…** (`ElectronicBoardDialog`).
- **DGT e-Board & DGT-Uhr (`2.9.0`):**
  - Echter Linux-POSIX-Seriell-/USB-/Bluetooth-RFCOMM-Transport (`DgtSerialBoardAdapter`, 9600 8N1 Raw-Modus via `QSocketNotifier`, automatische Port-Erkennung unter `/dev/ttyUSB*`, `/dev/ttyACM*`, `/dev/rfcomm*`).
  - Binärer Stream-Parser (`DgtStreamParser`) für `DGT_MSG_BOARD_DUMP` (`0x86`), `DGT_MSG_FIELD_UPDATE` (`0x8e`) und `DGT_MSG_BWTIME` (`0x8d` – DGT XL / DGT 3000 Uhrzeit links/rechts + Laufstatus).
  - Automatische legale Zugableitung gegen den Schachkern (`inferLegalMoveFromBoardPlacement()`) und direkte Übergabe auf das Hauptbrett sowie eingebauter **DGT-Protokoll-Selbsttest** ohne Hardware.
- **Weitere Protokolladapter (`2.9.1`):**
  - **Millennium ChessLink** (`millennium::parseStatusFrameToFenPlacement`, 7-Bit-Odd-Parity-Dekodierung/Kodierung).
  - **Certabo RFID** (`certabo::CertaboRfidDecoder`, Kalibrierung ab Grundstellung & 64-Feld-RFID-Dekodierung).
  - **Chessnut Air / Pro / Evo** (`chessnut::parseBoardPacketToFenPlacement`, 32-Byte-Nibble-Dekodierung `0x01 0x24`).
- Alle Protokollparser und die legale Zugableitung sind automatisiert getestet in `tests/integration/phase_2_9_tests.cpp`.

## Offene Community-Hardwareabnahme (transparent gemäß `AGENTS.md`)
- **Status:** `hardwareVerified = false` für alle 4 Bretttypen — das Entwicklerteam besitzt derzeit kein physisches DGT-/Millennium-/Certabo-/Chessnut-Brett.
- **Aufruf an Community-Tester:** Nutzerinnen und Nutzer mit einem echten e-Board (Linux: Benutzer in Gruppe `dialout`, z. B. `/dev/ttyUSB0` oder `/dev/rfcomm0`) sind herzlich eingeladen, den DGT-Adapter real zu testen und Rückmeldungen (inkl. Protokoll-Log aus dem Dialog) über GitHub oder das Feedback-Formular auf `zelyra.eu/software/zelyrachess` einzureichen!
