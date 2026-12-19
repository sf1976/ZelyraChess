# ADR 0036: Offline ECO catalog with transposition-aware positions

- **Status:** accepted for 0.7.0.
- **Date:** 2026-12-19.
- **Issue:** [ZC-0.7.0, #8](https://github.com/sf1976/ZelyraChess/issues/8).

## Context

Opening names are source data, while parsing and matching them is application code. The opening catalog must work offline, remain independent of Qt, and identify transpositions by position rather than by a single move prefix. User PGNs may contain their own ECO tags; valid explicit values must remain authoritative.

## Decision

- Vendor the five upstream TSV source files from `lichess-org/chess-openings` commit `48a8c0e733facfdc9a3723fe882e51ec28014074`, together with the upstream CC0-1.0 legal text. The source manifest records the commit, retrieval date, byte counts and SHA-256 hashes.
- Validate every row within explicit byte, entry, name, line and ply limits. Reuse the legal PGN/SAN parser; reject invalid ECO identifiers, malformed lines, non-standard starts and illegal moves.
- Build an index from the ZelyraChess Zobrist key to a collision bucket. Compare the canonical position string inside each bucket before treating a position as equal.
- During classification, return the deepest named position reached. If a single position has multiple source names, choose the shortest reference line, then lexical ECO/name order for stable results.
- Keep `zelyrachess_opening` Qt-free and load the embedded source only on the package-import worker’s first ECO inference. No runtime network access is used.
- Offer ECO inference to PGN import through an optional callback. Preserve a valid explicit ECO tag; replace a malformed/non-standard value only when inference succeeds. Keep the existing SQLite schema unchanged.

## Consequences

Opening names are supplied in upstream English. Translating them is outside this increment. The catalog is rebuilt from the legal source lines at first use; this is intentionally lazy and runs on a worker, so it does not delay application startup or block the GUI. A later optimization may commit a generated position index if measured import wait time warrants its format and maintenance cost.

## Verification

The source dataset contains 3,865 records. Unit tests cover known ECOs, position-only lookup, a transposed Queen’s Gambit line, deepest-match selection, deterministic ties, invalid rows, illegal SAN and size limits. Import integration tests cover missing/invalid ECO inference and preservation of valid explicit ECO values. Full results are recorded in `docs/development/STATUS.md` after the release gate runs.
