# ADR 0012: Separate game tabs and recovery files

**Status:** accepted for 0.4.2. **Date:** 2026-12-17.

## Context

Game tabs must retain independent trees, clocks and crash-recovery data. Reusing the single existing recovery file would overwrite another tab's session and could silently lose games.

## Decision

Each tab owns its `Board` and `Game` tree. A stable tab ID maps to an independent recovery path: tab 1 keeps the established path for compatibility, while other tabs use `.tabN` suffixes. Writes and clears continue through the ordered asynchronous recovery queue and existing atomic `QSaveFile` mechanism. At startup, existing numbered tab sessions are restored independently after explicit user confirmation. Corrupt or unreadable tab recovery data is preserved and does not get overwritten by autosave. Clocks are paused while their tab is inactive and resume with the remaining time when it becomes active again.

The interface caps the number of open tabs at 32 to bound widget and SVG-renderer resources. IDs are reused only after a tab is removed; queued file operations are ordered so an earlier clear precedes the replacement save.

## Consequences

- Existing single-session users keep the same recovery path and format.
- Multiple tabs can recover independently after a process crash.
- Recovery sidecar files can remain if the process is killed before a tab close is committed; startup offers them for recovery.
- Per-tab clock snapshots survive tab switches. Clock state is not persisted across application restarts; a recovered game's clock follows the existing fresh-clock policy.
- The editor accepts a complete FEN rather than a drag-and-drop piece palette.

## Validation

Integration tests cover tab independence, clock pause/resume, FEN clipboard/editor validation, and restoring a non-active tab's session after destruction of the original window.
