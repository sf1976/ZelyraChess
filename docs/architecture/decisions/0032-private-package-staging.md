# ADR 0032: Private staging for package extraction

- **Status:** accepted for the initial 0.6.5 offline package workflow.
- **Date:** 2026-12-18.
- **Scope:** extract verified `.zcp` payloads before database import.

## Decision

Package extraction runs only after a complete archive verification against a local Ed25519 trust key and the checked-in source/license registry. The API creates a fresh `QTemporaryDir` below an existing caller-selected parent, restricts directory permissions to the current user, and writes only manifest-listed payload paths. Each file is written through `QSaveFile` with direct-write fallback disabled. Payload bytes are read in bounded chunks and hashed while written; libzip verifies CRC when the entry closes. The extracted manifest is preserved verbatim.

The archive is reopened after verification. Its manifest must have identical canonical signed bytes and signature, and each extracted payload must again match the signed path, declared size, SHA-256, CRC, supported compression method, and regular-file type. This prevents a replaced archive from supplying unchecked payload bytes between verification and staging. Unlisted entries are never extracted.

Progress and cancellation callbacks execute on the calling thread. Callers must dispatch the operation to a worker thread. Failure or cancellation leaves no returned staging path; RAII removes the entire temporary directory. Success transfers cleanup responsibility to the caller, which must remove the staging directory after import or abandonment.

## Rationale

- A private fresh directory prevents package paths from overwriting user files and blocks other local users from manipulating intermediate directories.
- Atomic per-file writes prevent partially written payloads from appearing complete.
- Rehashing while extracting avoids trusting an earlier read if the archive changes between verification and extraction.
- Streaming keeps memory use bounded independently of payload size.
- Keeping extraction separate from database import allows the database layer to validate PGN and install through its own transactions and rollback policy.

## Consequences

- The staging parent must already exist and have enough free space for the uncompressed payload.
- The returned staging directory is intentionally not an installed package or database.
- A caller that abandons a successful result is responsible for deleting its staging directory.
- API callbacks must not block for long and must not throw; thrown callback exceptions are converted to extraction errors.
- At the time this decision was added, durable package registry updates and catalog/download UI remained future work. The local versioned store is specified separately in [ADR 0033](0033-versioned-package-store.md); catalog/download UI and crash recovery for successful-but-unimported staging remain future work.

## Verification

Fixtures verify exact payload and manifest bytes, private permissions, progress totals, cancellation cleanup, and rejection of payload tampering. Debug and Release validation is part of the 0.6.5 package gate; sanitizer and remote CI remain to be run for this increment.
