# Performance

## Referenzhardware für 0.1

- **CPU:** Intel Core i7-7600U @ 2,80 GHz (4 logische Threads, x86_64)
- **Arbeitsspeicher:** 7,2 GiB RAM
- **Betriebssystem:** Linux Mint 22.3 (Ubuntu-24.04-Basis)
- **Toolchain & Laufzeit:** GCC 13.3.0, Clang 16.0.6, Qt 6.4.2, CMake 3.28.3, Ninja

## Vorläufige Leistungsbudgets (aus ROADMAP.md)

Ziele: Kaltstart <= 2 s ohne Engine-Start, GUI-Reaktionslatenz p95 <= 100 ms, 60 FPS bei Animationen und ressourcenschonender Streaming-Import. Für Datenbanken (ab 0.6) sind reproduzierbare Benchmarks mit 100.000, 1.000.000 und 10.000.000 Partien erforderlich.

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
