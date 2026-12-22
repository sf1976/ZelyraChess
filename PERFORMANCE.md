# Performance

## Referenzbenchmarks v3.0.0 (Phase 3.0.0 & 3.0.1 — real gemessen am 22.12.2026)

### Dokumentierte Referenzhardware

- **Gemessenes Referenzsystem (Einsteiger-/Standard-Linux-Profil):**
  - **CPU:** AMD EPYC-Milan (3 physische Kerne / 6 logische Threads, x86-64)
  - **Arbeitsspeicher:** 7,7 GiB RAM
  - **Massenspeicher:** 700 GiB virtuelles Block-Device (`/dev/vda`)
  - **Betriebssystem & Kernel:** Debian GNU/Linux 13 (trixie), Linux `6.12.122+deb13-amd64`
  - **Toolchain & Laufzeit:** GCC 14.2.0 (`-O3 -DNDEBUG`), Qt 6.8.2, CMake/Ninja, SQLite `3.46.1`
- **Profi-Referenzprofil (für 1M–100M-Läufe vorgesehen):** 8+ Kerne x86-64, >= 32 GiB RAM, NVMe-SSD, Debian 13 / Linux 6.12+; reproduzierbar über `./scripts/run-v3-benchmarks.sh build/v2.6.0-release 1000000 5` (skalierbar bis `--games 100000000`).

### Reale 100.000-Partien-Messung (5 Wiederholungen, 10-Halbzug-Multi-Eröffnungs-Korpus)

Gemessen mit `benchmark_suite_v3 --games 100000 --runs 5` (`23,63 MiB` PGN-Korpus über 8 Eröffnungen, 500 Spieler, 2.000 Turniere, 26 Jahrgänge, 10 Halbzüge je Partie; kontinuierliche RSS-Überwachung über `/proc/self/status` im 15-ms-Intervall). Hinweis: `importPgnFile()` indiziert Positionen bereits während des Imports inline (`443,89 MiB` Gesamt-DB inkl. >1 Mio. Positionszeilen); `rebuildPositionIndex` verarbeitet anschließend nur noch ausstehende Einträge (`0,20 ms`).

| Operation | Datensatz / Treffer | Kalt Median (ms) | Kalt p95 (ms) | Warm Median (ms) | Warm p95 (ms) | Beobachteter RSS-Peak |
|---|---:|---:|---:|---:|---:|---:|
| **PGN-Import (inkl. Inline-Positionsindex)** | 100.000 Partien (23,63 MiB) | **28.711,12** *(3.483 Partien/s)* | 30.457,57 | — | — | **46,73 MiB** |
| **Positions-Index-Delta (`rebuildPositionIndex`)** | 0 ausstehend | **0,20** | 0,21 | — | — | 46,73 MiB |
| **Metadatensuche: Ereignis selektiv** | 50 Treffer | **50,14** | 56,24 | **68,98** | 73,37 | — |
| **Metadatensuche: Spieler exakt** | 400 Treffer | **81,51** | 88,72 | **55,94** | 60,01 | — |
| **Metadatensuche: ECO + Zeitraum + Elo** | 4.640 Treffer | **39,70** | 39,89 | **41,76** | 44,09 | — |
| **Exakte Positionssuche (`1.e4 e5 2.Nf3 Nc6`)** | 25.000 Treffer | **61,37** | 62,10 | **58,80** | 62,92 | — |
| **Materialsuche (7w / 7s Bauern)** | 25.000 Treffer | **606,45** | 754,91 | **595,11** | 624,42 | — |
| **Datenbankstatistiken (`computeDatabaseStatistics`)** | 100.000 Partien | **168,61** | 170,35 | **180,61** | 189,25 | — |
| **Zugfolgensuche (PGN-Text-Scan, Limit 25)** | 25 Treffer | **8.893,79** | 8.955,87 | **8.715,08** | 8.816,83 | — |
| **PGN-Export (`ECO = C65`)** | 12.500 Partien | **73,23** *(~170.700 Partien/s)* | 81,63 | — | — | — |
| **Datenbank-Merge (1.000 neue in 100k-DB)** | 1.000 Partien | **777,91** | 798,37 | — | — | — |

Gesamtprozess-HWM-RSS über alle Phasen inklusive A/B/C-Benchmark: **323,39 MiB**.

> **Transparenz zu 1M / 10M / 100M Partien:** Die reproduzierbare Suite `benchmark_suite_v3` unterstützt `--games` bis `100000000` (über `scripts/run-v3-benchmarks.sh`). Auf diesem 7,7-GiB-Referenzhost wurden `100.000` Partien real mit 5 Wiederholungen vermessen; `1M`–`100M` werden nicht extrapoliert, sondern für das Profi-Referenzprofil in Phase 4.0 separat auf echter NVMe-/32-GiB-Hardware vermessen.

### 3.0.1 Kontrollierter gepaarter A/B/C-Speicher- & Index-Architekturvergleich

Auf derselben 100.000-Partien-Datenbank wurden in `benchmark_suite_v3` 15 gepaarte, alternierende A/B-Durchläufe sowie ein direkter Prototyp-Vergleich mit kompakter 2-Byte-Binär-Zugkodierung (`Architektur C`) durchgeführt:

| Vergleich | Architektur A (Baseline: `DELETE`, 2 MiB Cache, Direct Join) | Architektur B (`WAL`, `NORMAL`, 64 MiB Cache, 256 MiB `mmap`, `AS MATERIALIZED`) | Gemessener Unterschied |
|---|---:|---:|---|
| **Paged ECO+Date Join (100 Zeilen ab Offset 2000)** | Median **29,23 ms** / p95 **40,80 ms** | Median **11,54 ms** / p95 **16,75 ms** | **2,53× schneller** (−60,5 % Median, −58,9 % p95) |
| **Position Count (12.500 Treffer)** | Median **2,16 ms** / p95 **3,36 ms** | Median **1,69 ms** / p95 **2,90 ms** | **−21,8 % Median-Latenz** |

- **Architektur C (Kompakter 2-Byte-Binär-Zugblock `CompactMoveBlock`):**
  - Speicherbedarf der reinen Zugdaten für 100.000 10-Halbzug-Partien: **`1,91 MiB`** (gegenüber `23,63 MiB` Text-PGN = **12,4× kleiner**, gegenüber `443,89 MiB` kompletter SQLite-DB inkl. Positionsindex = **232,7× kleiner**).
  - Vollständiger Korpus-Scan über alle 100.000 Partien nach einem 2-Zug-Muster: Median **`0,08 ms`**, p95 **`0,12 ms`** (gegenüber **`8.715,08 ms`** beim PGN-Text-Scan).
- **Abgeleitete Architekturentscheidungen für v3.0.0 & Phase 4.0:**
  1. In **v3.0.0** aktiviert `Database::open()` / `openReadOnly()` sicher `PRAGMA temp_store=MEMORY` und `PRAGMA cache_size=-32768` (32 MiB) bei Beibehaltung der einzeldatei-sicheren ACID-Einstellung `DELETE + FULL`.
  2. Für **Phase 4.0 (10M–100M Partien)** liefert die Messung den empirischen Beleg für eine ergänzende **kompakte Binär-Zugspalte / Spaltenblöcke** (Architektur C) sowie optionales WAL/`mmap`-Profil für große Archive.

### Aktualisierte messbasierte Leistungsbudgets (ab v3.0.0, 100k-Referenzkorpus)

| Kategorie | Ziel-Budget (p95 auf 100k) | Ist-Wert v3.0.0 (p95) | Status |
|---|---:|---:|---|
| Selektive Metadatensuche (Event / Spieler / ECO+Datum) | <= 150 ms | 44,09 – 88,72 ms | **Erfüllt** |
| Exakte Positionssuche (indiziert, 25k Treffer) | <= 150 ms | 62,10 – 62,92 ms | **Erfüllt** |
| Datenbankstatistiken (100k Partien) | <= 250 ms | 170,35 – 189,25 ms | **Erfüllt** |
| PGN-Export (12.500 Partien) | <= 200 ms | 81,63 ms | **Erfüllt** |
| Materialsuche (25k Treffer, Bereichsscan) | <= 500 ms | 624,42 – 754,91 ms | **Offen → Optimierung in Phase 4.0** |
| Zugfolgensuche (PGN-Text-Scan) | <= 500 ms | 8.816,83 ms | **Offen → Binär-Zugspalte in Phase 4.0** |

---

## Historische Referenzhardware (v0.1 – v1.2)

- **CPU:** Intel Core i7-7600U @ 2,80 GHz (4 logische Threads, x86_64)
- **Arbeitsspeicher:** 7,2 GiB RAM
- **Betriebssystem:** Linux Mint 22.3 (Ubuntu-24.04-Basis)
- **Toolchain & Laufzeit:** GCC 13.3.0, Clang 16.0.6, Qt 6.4.2, CMake 3.28.3, Ninja

## Vorläufige Leistungsbudgets (aus ROADMAP.md)

Ziele: Kaltstart <= 2 s ohne Engine-Start, GUI-Reaktionslatenz p95 <= 100 ms, 60 FPS bei Animationen und ressourcenschonender Streaming-Import. Für Datenbanken (ab 0.6) sind reproduzierbare Benchmarks mit 100.000, 1.000.000 und 10.000.000 Partien erforderlich.

## Vergleich des PGN-Imports nach 1.2.0

`pgn_import_benchmark 25000` wurde nach einem Release-Build mit GCC 14.2 auf Debian 13.8 fünfmal gepaart und abwechselnd auf CPU 5 mit v1.2.0 und Schema v5 samt finaler Optimierung ausgeführt. Der v1.2.0-Benchmark wurde aus `git archive v1.2.0` separat gebaut. Jeder Lauf erzeugte eine frische temporäre SQLite-Datenbank und las 2.913.890 Byte synthetischer Zweizugpartien mit Batchgröße 500.

| Stand | Messungen in Sekunden | Median |
| --- | --- | --- |
| v1.2.0 | 1,77381 / 1,71437 / 1,76193 / 1,70676 / 1,84587 | 1,76193 s |
| Schema v5, final optimiert | 1,31168 / 1,36803 / 1,28587 / 1,23700 / 1,25557 | 1,28587 s |

Die Gesamtlaufzeit sank für diese Eingabe um 27,0 %. Der Median stieg von 14.189 auf 19.442 Partien/s. Der maximal gepufferte Partie-Text blieb in allen Läufen 117 Byte. Der Benchmark meldete einen Median des RSS-Zuwachses von 4.976 KiB für v1.2.0 und 5.084 KiB für den aktuellen Stand. Die RSS-Differenz ist nur eine grobe Schätzung und kein isolierter Speicherpeak. Der frühere Lauf vor der abschließenden Optimierung hatte eine Regression; diese Messung dokumentiert den späteren, finalen Stand. Import und Abfragelatenz mit langen Partien und umfangreichen realen Beständen bleiben separat zu messen. Die Rohwerte sind in `build/1.2-final-pinned-benchmark-comparison.log` abgelegt.

## Aktueller Messstand

Der Import-Benchmark erzeugt eine synthetische PGN-Datei und importiert 10.000 kurze Partien mit Release-Build und Batchgröße 500. Auf der oben genannten Referenzhardware ergaben fünf unmittelbar aufeinanderfolgende Läufe:

| Lauf | Dauer (s) | Partien/s | Peak-RSS-Zuwachs (KiB) |
|---:|---:|---:|---:|
| 1 | 1,56423 | 6.392,91 | 4.736 |
| 2 | 1,51936 | 6.581,70 | 4.736 |
| 3 | 1,44090 | 6.940,12 | 4.736 |
| 4 | 1,51217 | 6.613,00 | 4.736 |
| 5 | 1,55543 | 6.429,08 | 4.608 |

Median: **1,51936 s** bzw. **6.581,70 Partien/s**; Median des vom Benchmark ausgewiesenen Peak-RSS-Zuwachses: **4.736 KiB**. Die Eingabe war 1.158.890 Byte groß; der größte gleichzeitig gepufferte Partie-Text maß 116 Byte. Der Lauf ist mit `cmake --build --preset release --target pgn_import_benchmark` und `build/zelyra-release/pgn_import_benchmark 10000` reproduzierbar. `ru_maxrss` misst den maximalen residenten Prozessspeicher; die Differenz zum Wert unmittelbar vor dem Import ist nur eine grobe Zuwachsschätzung und keine isolierte Messung des Import-Arbeitsspeichers. Datensatz und Partienlänge sind synthetisch und klein. Dies ist eine erste Referenzmessung, kein Nachweis der Roadmap-Ziele für 100.000, 1.000.000 oder 10.000.000 Partien.

Der Import-Regressionstest verarbeitet zusätzlich 1.500 PGN-Partien und prüft, dass der Partie-Puffer auf die konfigurierte Höchstgröße begrenzt bleibt.

### Datenbank-Suchbenchmark (ZC-0.6.4)

`database_search_benchmark` erzeugt synthetische PGNs, importiert sie in eine frische SQLite-Datei und misst je 30 Aufrufe einschließlich exakter Gesamttrefferzahl und der standardmäßig begrenzten Ergebnisseite. Erfasst werden exakte Spielersuche, ein selektives Ereignis, ECO und die Stellung nach 1.e4. Reproduktion: `cmake --preset release && cmake --build --preset release --target database_search_benchmark --parallel 2`, danach `build/zelyra-release/database_search_benchmark 100000` oder `1000000`. Eine optionale Wiederholungszahl (5–100) kann als zweites Argument angegeben werden.

Einzelne Release-Läufe auf der oben dokumentierten Referenzhardware, SQLite 3.45.1, Linux Mint 22.3 und GCC 13.3.0. Abfragen wurden direkt nacheinander ausgeführt; Cachezustand nicht separat kontrolliert. Die Eingaben sind synthetisch und enthalten kurze Zweizug-Partien, einen gemeinsamen Spieler und ECO-Code sowie je Partie ein eigenes Ereignis. Die angegebenen p95-Werte sind empirische Werte aus 30 Wiederholungen und keine Stabilitätsgarantie.

| Partien | DB-Größe | Import (s) | Abfrage | Median (ms) | p95 (ms) | Treffer |
|---:|---:|---:|---|---:|---:|---:|
| 100.000 | 158.732.288 Byte | 22,956 | Spieler exakt | 147,4 | 194,9 | 100.000 |
| 100.000 | 158.732.288 Byte | 22,956 | Ereignis exakt | 0,112 | 0,319 | 1 |
| 100.000 | 158.732.288 Byte | 22,956 | ECO exakt | 138,9 | 262,2 | 100.000 |
| 100.000 | 158.732.288 Byte | 22,956 | Stellung nach 1.e4 | 433,9 | 654,6 | 100.000 |
| 1.000.000 | 1.597.530.112 Byte | 403,558 | Spieler exakt | 2.341,4 | 10.097,1 | 1.000.000 |
| 1.000.000 | 1.597.530.112 Byte | 403,558 | Ereignis exakt | 0,093 | 0,143 | 1 |
| 1.000.000 | 1.597.530.112 Byte | 403,558 | ECO exakt | 1.482,6 | 1.662,2 | 1.000.000 |
| 1.000.000 | 1.597.530.112 Byte | 403,558 | Stellung nach 1.e4 | 4.372,7 | 11.189,6 | 1.000.000 |

Für den 1M-Lauf maß der Prozess während des Imports ungefähr 11 MiB RSS in einer punktuellen Beobachtung und während der Suchphase ungefähr 58 MiB. Das ist keine kontinuierliche Peak-Messung. Die Suchlatenzen für breite Filter verfehlen das vorläufige Ziel von p95 <= 500 ms deutlich; der selektive Ereignisfilter erfüllt es in diesem Test. Der Positionssuchpfad wurde im selben Lauf gegen den vorherigen Benchmarklauf verbessert (Median 4,37 s statt 6,43 s), bleibt aber weit außerhalb des Ziels und weist ein hohes p95 auf. Dieser Einzelvergleich ist wegen nicht kontrollierter Cachezustände kein reproduzierbarer Leistungsnachweis.

**Einordnung:** Diese explorative Messreihe ist kein formaler Hardware- oder Leistungsnachweis und blockiert 0.6.4 nicht. Die Werte werden nicht als erfüllte Leistungsziele ausgegeben. Kontrollierte Prüfungen und darauf beruhende Verbesserungen sind in [ROADMAP.md, Post-3.0](ROADMAP.md) eingeplant.

#### Seitenergebnis-Experiment mit materialisiertem CTE

Metadaten- und exakte Positionssuche materialisieren jetzt zunächst die sortierte Seite aus Partie-IDs und laden erst danach Spielernamen und Ereignisdetails. Das begrenzt die Detail-Joins auf die angeforderte Seite; SQL-Ergebnis, Sortierung, Trefferzahl und Pagination bleiben unverändert. Dafür ist SQLite 3.35+ erforderlich (`AS MATERIALIZED`).

Ein Folgebenchmark mit 100k Partien und fünf Wiederholungen ergab Import 127,673 s; Spielersuche 228,7 ms Median / 539,8 ms p95; Ereignis 0,319 / 0,464 ms; ECO 274,4 / 405,1 ms; Stellung nach 1.e4 544,0 / 675,8 ms. Währenddessen lag die Host-Load-Average bei etwa 7–8; der Import war mehr als fünfmal langsamer als im vorherigen 100k-Lauf. Daher ist der Lauf kein A/B-Nachweis für die CTE-Änderung und wird nicht mit der Baseline-Tabelle vermischt. Eine 1M-Messung mit der neuen Abfrageform steht aus; bis dahin wird kein Suchgewinn behauptet.

### Skalierungsläufe für ZC-0.6.4

Release-Benchmark mit synthetischen Zweizug-Partien, Batchgröße 500 und frischem Prozess/SQLite-Datei pro Lauf. Die fünf Wiederholungen je Größe liefen nacheinander; die OS-Cache-Zustände wurden nicht getrennt und nicht kontrolliert.

Reproduktion eines Einzelwerts: `cmake --build --preset release --target pgn_import_benchmark` und anschließend `build/zelyra-release/pgn_import_benchmark 100000`, `... 1000000` oder `... 10000000`. Der 10M-Lauf dauerte hier mehr als 73 Minuten. Für die dokumentierten Wiederholungen wurde jeder Befehl fünfmal nacheinander gestartet.

| Partien | PGN-Größe (Byte) | Laufzeiten (s) | Median (s) | Median (Partien/s) | Max. Partie-Puffer |
|---:|---:|---|---:|---:|---:|
| 100.000 | 11.688.890 | 35,501 · 28,515 · 34,763 · 41,550 · 33,416 | **34,763** | **2.876,67** | 117 Byte |
| 1.000.000 | 117.888.890 | 302,990 · 277,261 · 353,198 · 433,214 · 335,606 | **335,606** | **2.979,68** | 118 Byte |

Einzelne 10M-Messung: Eingabe 1.188.888.890 Byte, Import 4.385,14 s, 2.280,43 Partien/s, größter Partie-Puffer 119 Byte. Eine externe `/proc`-Stichprobe über 1.427 Abfragen sah maximal 11.756 KiB VmRSS; dies ist der größte beobachtete Wert, kein garantierter Prozesspeak. Der im Benchmark ausgegebene `process_peak_rss_delta_kib` war 0, da `ru_maxrss` vor dem Import bereits gesetzt war. Die fünf 100k-/1M-Wiederholungen meldeten dasselbe unbrauchbare Delta überwiegend ebenfalls als 0; daraus lässt sich kein RAM-Bedarf ableiten.

Die Eingaben sind synthetisch und enthalten nur sehr kurze Partien; Messungen umfassen keine Positionssuche, Metadatenfilter, Indexneuaufbau, reale PGN-Längen oder p95. Die erheblich schwankenden Laufzeiten verlangen Messungen unter kontrollierter Referenzlast, bevor daraus Leistungszusagen abgeleitet werden. Für 10M fehlen Wiederholungen; Datenbankabfrage-Latenzen und echte Datenpakete sind noch nicht gemessen.

Keine der GUI-Kennzahlen (Kaltstart, FPS, GUI-Latenz) ist bislang mit mindestens fünf Wiederholungen, Median und p95 gemessen worden. Die Laufzeiten aus `ctest` sind Testlaufzeiten unter variabler Systemlast und keine Leistungszusagen. Vor jeder weiteren Performance-Aussage werden Build-Konfiguration, Datensatz, Messverfahren, Wiederholungen, Median und p95 dokumentiert.

## Metadaten-Suchpläne (0.6.2)

Mit SQLite 3.45.1 wurde `EXPLAIN QUERY PLAN` nach `ANALYZE` auf einem synthetischen Schema mit 100.000 Partien geprüft. Selektive Spielersuche verwendet `players_name_nocase_idx` und per `MULTI-INDEX OR` sowohl `games_white_player_date_idx` als auch `games_black_player_date_idx`. Ereignissuche verwendet `events_identity_idx` und `games_event_round_idx`; ECO nutzt `games_eco_idx`; ein Datumsbereich nutzt `games_played_on_idx`. Das bestätigt die geplanten Zugriffswege, misst aber keine End-to-End-Abfragezeit. Keine Laufzeit- oder p95-Zusage für große Datenbanken ist daraus abgeleitet.
