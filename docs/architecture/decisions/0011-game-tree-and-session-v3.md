# ADR 0011: Game tree and session format V3

**Status:** accepted for 0.4.1. **Date:** 2026-12-16.

## Context

The linear move vector discarded a branch after an alternate move and could not represent a browsable PGN-style game. The existing recovery format stored one line and therefore could not recover a retained redo branch.

## Decision

Represent each position as a node in `game::Game`, with a parent, ordered children, move/SAN and node-local result. Child order defines the main continuation. The selected node defines the active path used by engines and current position status. Repetition checks follow only that path.

Keep `currentIndex()` as the selected path's ply count for clock and legacy APIs. Session V3 stores all nodes in insertion order, their parent and UCI move, node results, and selected node. The loader replays and validates every move through the rules core. Existing V1/V2 line sessions remain supported.

The GUI uses a tree widget; an internal drag may reorder only siblings. The model rejects a malformed order or a cross-parent move. Clock snapshots are keyed by node ID.

## Consequences

- Undo/redo no longer removes sibling variations; making an alternative preserves the old continuation.
- The selected line remains the only line sent to UCI and used for SAN history.
- Session files grow with the number of retained branches and stay bounded by existing session byte and node limits.
- Comments, NAGs, annotations and analysis provenance remain outside the game model until later roadmap work.
- Session V3 is backward-readable by current code but older application versions will reject it; V1/V2 input remains readable.
