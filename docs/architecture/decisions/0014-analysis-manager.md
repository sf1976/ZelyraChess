# ADR 0014: Isolierter Multi-Engine-Analysemanager

**Status:** accepted for 0.5.0. **Date:** 2026-12-17.

## Context

`GameWindow` currently owns one `UciProcess` used both for play against an engine and ad-hoc analysis. Its UCI parser already understands the `multipv` field, but each info line overwrites one label. Reusing the playing process for parallel analysis would couple game state, search generations and analysis lifecycle.

## Decision

- Add an `AnalysisManager` in the engine layer. It owns bounded, independent UCI processes and receives immutable position requests (FEN, UCI move list, variant, depth, MultiPV count).
- Every analysis request receives a monotonically increasing ID. Each process search generation is checked before an info line is forwarded; UI consumers also verify the request ID and current position.
- On a new request, active searches are stopped first. Latest request wins; a process starts the pending request only after the previous `bestmove` returns and its process is ready.
- MultiPV and Chess960 are configured only from options discovered in that process's UCI handshake. Values are clamped to each engine's advertised spin limits.
- The GUI displays a tree per engine and PV rank. Activating a PV replays its legal moves into the existing game tree as a sibling variation, preserving the original line.
- The manager limits additional analysis engines to eight, exposes process failures, and shuts down all child processes when the window closes.

## Consequences

Analysis becomes independent from the engine used for a game. Results have explicit request provenance and can be safely discarded after a position change. The manager remains UCI-specific for 0.5.0; CECP and persistent jobs are deferred. The maximum process count bounds resource use but does not estimate RAM/CPU capacity yet.

## Validation

Fake-engine integration tests cover independent processes, MultiPV configuration, cancellation, stale results and process failures. GUI tests cover PV presentation and legal insertion as a branch. Full release gates remain required.
