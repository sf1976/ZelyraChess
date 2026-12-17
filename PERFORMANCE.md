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

Einzelne Release-Benchmark-Läufe auf derselben Referenzhardware, mit synthetischen Zweizug-Partien und Batchgröße 500:

| Partien | PGN-Größe (Byte) | Dauer (s) | Partien/s | Maximaler Partie-Puffer |
|---:|---:|---:|---:|---:|
| 100.000 | 11.688.890 | 23,2656 | 4.298,19 | 117 Byte |
| 1.000.000 | 117.888.890 | 309,921 | 3.226,63 | 118 Byte |

Dies sind je einzelne Messungen, keine Fünffach-Wiederholungen. `process_peak_rss_delta_kib` meldete bei beiden Läufen 0 KiB, weil `ru_maxrss` vor dem Import bereits durch den Prozess-Spitzenwert begrenzt war; daraus lässt sich kein Import-RAM-Bedarf ableiten. Die Läufe belegen, dass der Parser Partie für Partie streamt, aber weder typische PGN-Längen noch Positionssuche-/Filterlatenz und p95. Der 10-Millionen-Lauf und wiederholte Messungen fehlen; das Database-Release-Gate bleibt offen.

Keine der GUI-Kennzahlen (Kaltstart, FPS, GUI-Latenz) ist bislang mit mindestens fünf Wiederholungen, Median und p95 gemessen worden. Die Laufzeiten aus `ctest` sind Testlaufzeiten unter variabler Systemlast und keine Leistungszusagen. Vor jeder weiteren Performance-Aussage werden Build-Konfiguration, Datensatz, Messverfahren, Wiederholungen, Median und p95 dokumentiert.

## Metadaten-Suchpläne (0.6.2)

Mit SQLite 3.45.1 wurde `EXPLAIN QUERY PLAN` nach `ANALYZE` auf einem synthetischen Schema mit 100.000 Partien geprüft. Selektive Spielersuche verwendet `players_name_nocase_idx` und per `MULTI-INDEX OR` sowohl `games_white_player_date_idx` als auch `games_black_player_date_idx`. Ereignissuche verwendet `events_identity_idx` und `games_event_round_idx`; ECO nutzt `games_eco_idx`; ein Datumsbereich nutzt `games_played_on_idx`. Das bestätigt die geplanten Zugriffswege, misst aber keine End-to-End-Abfragezeit. Keine Laufzeit- oder p95-Zusage für große Datenbanken ist daraus abgeleitet.
