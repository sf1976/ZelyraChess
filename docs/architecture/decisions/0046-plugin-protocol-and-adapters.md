# ADR 0046: Process-Isolated Plugin Protocol (`zelyra-plugin/v1`) and Adapter Contracts

- **Status:** Accepted
- **Date:** 2026-12-22
- **Related Roadmap:** 1.8.0, 1.8.1, 1.8.2

## Context
ZelyraChess needs an extensible adapter mechanism for external data sources and PGN/EPD import/export without compromising application stability, GPL licensing boundaries, or security.

## Decision
1. External plugins are never loaded as in-process shared libraries (`dlopen`) into the GUI or chess core. They run in isolated child processes started via `QProcess` without shell invocation (`src/plugins/plugin_host.h`).
2. Communication uses bounded (max 256 KiB), versioned JSON-line RPC (`zelyra-plugin/v1`, `src/plugins/plugin_protocol.h`).
3. Every plugin must declare an SPDX license identifier and an explicit set of capabilities (`data_source`, `pgn_import`, `pgn_export`, `epd_import`, `epd_export`, `position_annotation`). The host intersects declared capabilities with an explicit host allowlist and blocks disallowed calls before sending them to the child process.
4. All chess moves/positions returned by plugins remain untrusted and must be validated by `core/chess`.

## Consequences
- Plugin crashes, hangs, or malformed responses are contained in the child process and cannot crash ZelyraChess.
- Clear license boundary for external adapters while keeping the offline core completely independent.
- Reversible: future protocol revisions can be introduced cleanly as `zelyra-plugin/v2` alongside v1.
