# ADR-0021: Local Syzygy probing through Fathom

- **Status:** Accepted for 0.7.4
- **Date:** 2026-12-19

## Decision

Vendor the standalone Fathom probing implementation at commit `c9c6fef0dddc05d2e242c183acf5833149ab676d` under its MIT license. Keep it behind a Qt-free typed adapter in `src/tablebase`. Use Fathom's root probe for WDL, DTZ, and a suggested move; fall back to a root WDL probe when DTZ files are missing. Every returned move must parse and replay legally through ZelyraChess before display.

Users select local tablebase directories. No tablebase data is installed or downloaded by the application. Probe calls run on a worker; Fathom's process-global configuration and non-thread-safe root probe are protected by one mutex. The adapter exposes WDL categories separately from centipawn scores and reports the 50-/75-move context explicitly.

Standard chess only. Any Chess960 position is rejected, even when it currently has no castling rights, until the variant support is independently verified. Positions with castling rights cannot be probed. FEN contains no repetition history, so tablebase WDL does not model a draw claim based on prior repetition.

## Rationale

The upstream Fathom repository documents a standalone C API, MIT licensing, WDL and root DTZ probes, and a WDL-only fallback when DTZ files are unavailable. Vendoring a pinned copy keeps builds offline and reproducible, while the adapter avoids making the Fathom API or its integer result encoding part of the application interface.

## Consequences

- The source bundle must retain Fathom's `LICENSE` and attribution in `THIRD_PARTY_LICENSES.md`.
- The build enables C99 and links the platform thread library.
- A small, provenance- and hash-documented public-domain KQvK fixture is used for deterministic integration tests; full tablebase sets remain user-managed.
- Fathom's API is process-global. Reconfiguration and every probe are serialized; simultaneous probe throughput is intentionally limited to one root probe at a time.
