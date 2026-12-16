# Performance

## Referenzhardware für 0.1

- **CPU:** Intel Core i7-7600U @ 2,80 GHz (4 logische Threads, x86_64)
- **Arbeitsspeicher:** 7,2 GiB RAM
- **Betriebssystem:** Linux Mint 22.3 (Ubuntu-24.04-Basis)
- **Toolchain & Laufzeit:** GCC 13.3.0, Clang 16.0.6, Qt 6.4.2, CMake 3.28.3, Ninja

## Vorläufige Leistungsbudgets (aus ROADMAP.md)

Ziele: Kaltstart <= 2 s ohne Engine-Start, GUI-Reaktionslatenz p95 <= 100 ms, 60 FPS bei Animationen und ressourcenschonender Streaming-Import. Für Datenbanken (ab 0.6) sind reproduzierbare Benchmarks mit 100.000, 1.000.000 und 10.000.000 Partien erforderlich.

## Aktueller Messstand

**Keine formellen Benchmarks durchgeführt.** Keine der oben genannten Kennzahlen (Kaltstart, FPS, GUI-Latenz) ist bislang mit >= 5 Wiederholungen, Median und p95 gemessen worden. Die bisherigen Laufzeiten aus `ctest` sind Testlaufzeiten unter variabler Systemlast und keine Leistungszusagen. Vor jeder Performance-Aussage werden Build-Konfiguration, Datensatz, Messverfahren, Wiederholungen, Median und p95 dokumentiert.
