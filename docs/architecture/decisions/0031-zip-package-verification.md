# ADR 0031: Read-only ZIP package verification

- **Status:** accepted for the initial 0.6.5 package workflow; extraction is specified by ADR 0032, while database installation remains future work.
- **Date:** 2026-12-17.
- **Scope:** validate a local `.zcp` file before any future staging or import.

## Decision

Use the system libzip library (minimum 1.7) through its C API to inspect ZIP64-capable archives and stream uncompressed entry bytes into SHA-256 verification. Restrict format v1 to Store and Deflate. The verifier performs no extraction and accepts only `manifest.json`, manifest-listed files, and required parent directories. It rejects unsafe/non-ASCII paths, case-fold and parent/child collisions, duplicates, links/reparse points, encryption, unsupported compression, excess archive/expanded bytes, unlisted/missing files, bad signatures, source/license mismatches, hash mismatches, and ZIP read/CRC errors.

The system development package is `libzip-dev`; no library source or binary is vendored. Upstream declares the library BSD-3-Clause; see the linked license in `THIRD_PARTY_LICENSES.md`.

## Rationale

- ZIP is the selected portable `.zcp` container; Qt does not expose a supported public ZIP API.
- libzip provides indexed ZIP metadata and bounded streaming reads without requiring archive extraction.
- Relying on system packages avoids shipping a private archive implementation and gives distributions their normal security-update path.
- Keeping verification separate from extraction makes it possible to review the trust decision before filesystem mutation exists.

## Consequences

- GUI builds require pkg-config and libzip 1.7+; Debian/Ubuntu bootstrap installs `libzip-dev`.
- Only Store and Deflate are accepted initially, even if libzip can read other methods.
- Archive verification is synchronous API work; callers must dispatch it away from the GUI thread.
- This verifier does not extract files; private staging extraction is handled separately by ADR 0032. Database import and package registry updates remain unimplemented.

## Verification

Fixtures cover valid signed archives, source/license checks, payload and signature tampering, traversal, symlinks, unlisted files and byte limits. Debug/Release tests and package-fixture ASan/UBSan pass; full project and platform CI remain part of the 0.6.5 release gate.
