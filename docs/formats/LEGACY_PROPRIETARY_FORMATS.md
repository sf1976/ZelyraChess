# Rechtliche & technische Einzelbewertung proprietärer Altformate (Roadmap 2.9.3)

Stand: 22. Dezember 2026 · Release: **v2.9.0**

## Zielsetzung & Grundsatz
ZelyraChess verfolgt ein **Open-Standards-First**-Prinzip (PGN, EPD, Polyglot `.bin`, Syzygy `.rtbw`/`.rtbz`, SQLite, JSON/CSV). Proprietäre oder undokumentierte Altformate werden **nur** nach ausdrücklicher rechtlicher und technischer Einzelprüfung unterstützt; DRM- oder Verschlüsselungsschutz wird grundsätzlich nicht umgangen (`AGENTS.md`).

## Einzelbewertung

| Format | Herkunft / Status | Rechtliche & technische Bewertung | ZelyraChess-Entscheidung | Empfohlener Migrationsweg |
|---|---|---|---|---|
| **CBF** (`.cbf` / `.cbi`) | ChessBase Legacy (1980er–1990er) | Undokumentiertes proprietäres Binärformat; keine offizielle öffentliche Spezifikation, teils mehrdeutige Alt-Zeichensätze und unklare Verbreitungsrechte für Beispielbestände. | **Kein nativer Binär-Decoder.** Sichere Erkennung über `probeLegacyChessFormat()` mit Migrationshinweis. | In ChessBase/Fritz nach Standard-**PGN** exportieren und in ZelyraChess importieren. |
| **CBH / CBG / CBP** | ChessBase (modernes Mehrdatei-Format) | Komplexes proprietäres Mehrdatei-Datenbankformat ohne öffentliche Spezifikation und mit versionsabhängigen internen Strukturen. | **Kein nativer Binär-Decoder.** Sichere Erkennung & klarer Migrationshinweis über `probeLegacyChessFormat()`. | Export als **PGN** (inkl. Kommentare, Varianten & `[%cal]`/`[%csl]`-Pfeilen, die ZelyraChess vollständig übernimmt). |
| **CTG** (`.ctg` / `.ctb` / `.cto`) | ChessBase Eröffnungsbuch | Proprietäres Eröffnungsbuchformat; keine offene Spezifikation. | **Kein nativer CTG-Decoder.** ZelyraChess unterstützt nativ offene **Polyglot-Bücher (`.bin`)** inkl. Editor & Generator. | Repertoire als PGN exportieren und im ZelyraChess-Eröffnungsberater direkt als Polyglot-Buch (`.bin`) erzeugen. |
| **SI4 / SI5** (`.si4`, `.sg4`, `.sn4`, `.si5`) | Scid / Scid vs. PC (Open Source, GPL) | Open-Source-Binärformat; technisch dokumentiert im Scid-Quellcode, aber enge Kopplung an Scid-Interne Kodierungen. | **Vorerst Erkennung & PGN-Migration** (kein separater Binär-Reader nötig, da Scid verlustfreien PGN-Export bietet). | Export als **PGN** in Scid vs. PC → Import in ZelyraChess (geprüft in `phase_2_8_tests`). |

## Technische Absicherung (`src/database/legacy_format_probe.h`)
- `probeLegacyChessFormat(path)` liest schreibgeschützt maximal 64 Header-Bytes, stürzt bei beschädigten Binärdateien niemals ab und gibt eine klare Einordnung (`isProprietary`, `supportedDirectly`, `legalAndTechnicalSummary`, `recommendedMigration`) zurück.
- Verifiziert durch automatisierte Tests in `tests/integration/phase_2_9_tests.cpp`.
