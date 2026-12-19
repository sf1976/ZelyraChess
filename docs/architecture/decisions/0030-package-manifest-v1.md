# ADR 0030: Package manifest v1 and signature verification

- **Status:** accepted for the initial 0.6.5 implementation; not yet a stable external package ABI.
- **Date:** 2026-12-17.
- **Scope:** parse and authenticate a package manifest before archive handling or database installation exists.

## Decision

Add a small `zelyrachess_packages` library that depends on Qt Core JSON and OpenSSL Crypto, but not Qt Widgets. It parses a strict v1 field set, applies configurable manifest/file/payload limits, rejects unsafe relative paths and inconsistent payload metadata, and creates a deterministic canonical UTF-8 JSON payload with the top-level `signature` member removed. The signature algorithm is Ed25519; verification succeeds only for a locally supplied trusted raw public key of the matching key ID. The library also validates a versioned source register and checks that a manifest's source URL and data-license ID match an approved entry. Conditional and blocked source records fail closed.

This step does not make a package trusted based only on HTTPS or a syntactically valid SPDX string. Actual archive contents, payload SHA-256 verification, safe extraction, and installation remain separate required checks.

## Rationale

- Reuse already-required Qt Core and OpenSSL dependencies; do not add a JSON or cryptography dependency.
- Keep the package value types and parser independent of the GUI widgets.
- Fail closed on unknown manifest fields and unsafe paths so an unrecognized extension cannot silently change meaning.
- Bind signatures to canonical parsed values instead of source whitespace or property order.
- Keep the archive format provisional until extraction limits, archive compatibility, and third-party test vectors are implemented.

## Consequences

- The canonicalization rules become part of the future package compatibility contract and require permanent test vectors before format v1 is declared stable.
- Only non-negative exact JSON integers up to 2^53−1 are accepted for numeric metadata.
- Manifest parsing does not inspect ZIP central-directory entries or read payloads; a successful parse is not permission to install.
- Public signing keys are provided by the caller and must come from a separately maintained local trust store.

## Verification

`package_manifest_tests` generates a temporary Ed25519 key pair and checks parsing, trusted/untrusted key behavior, signature tampering, malformed metadata, traversal paths, hashes, byte limits, and size consistency. No production private key or network data is used.
