# ADR 0034: Fingerprint-confirmed package signing keys

- **Status:** accepted for the 0.6.5 offline package workflow.
- **Date:** 2026-12-18.
- **Scope:** persist publisher Ed25519 public keys trusted for package manifests.

## Decision

Store only raw 32-byte Ed25519 public keys. A user or provisioning caller must supply the publisher key ID, key bytes, and an independently obtained exact `SHA256:<64 uppercase hexadecimal characters>` fingerprint. The trust operation computes SHA-256 itself and rejects mismatches before modifying persistent state.

Use a bounded versioned JSON file, at most 512 keys and 1 MiB. Serialize mutations with `QLockFile` and commit with `QSaveFile` without direct-write fallback. Set the key file's permissions to owner read/write. Revoke removes a key atomically. Malformed files are reported and never silently replaced with an empty trust store.

## Rationale

- A public key shipped only inside the package cannot establish its own trust.
- Independent fingerprint confirmation gives the user a concrete value to compare against the publisher's trusted channel.
- Keeping private signing keys entirely outside the application avoids storing secrets in user configuration or the repository.
- Atomic bounded storage limits corruption and resource-exhaustion risks.

## Consequences

- Package installs fail for unknown key IDs until the user separately obtains and trusts the publisher key.
- The application has no built-in publisher key yet; this avoids inventing first-party signing credentials or shipping an unreviewed trust anchor.
- The file-menu UI displays the fingerprint and requests the independently sourced value before calling this API.
- Key rotation requires trusting a new key ID/fingerprint before packages signed by it are accepted; revocation blocks future verification but does not rewrite already installed data.

## Verification

Tests cover wrong-fingerprint rejection, owner-only file permissions, atomic write/read, and revocation. Package-archive signature tests continue to reject unknown keys. Package tests pass in Debug and Release; sanitizer verification is part of the 0.6.5 gate.
