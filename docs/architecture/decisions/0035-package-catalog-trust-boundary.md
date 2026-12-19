# ADR 0035: Package catalogs are untrusted discovery metadata

- **Status:** accepted for 0.6.5.
- **Date:** 2026-12-19.
- **Scope:** optional user-configured package catalogs and package archive downloads.

## Decision

A catalog is a bounded JSON document fetched only from a user-entered HTTPS URL. Its entries can identify a package version, publisher key ID, archive URL, expected byte length, SHA-256, license label, and game count. The catalog is not a trust root and is not required to be signed. The archive itself must still verify against a locally approved Ed25519 key, and its signed source/license metadata must match the reviewed local source registry before import.

The downloader uses Qt's normal TLS peer verification, caps document size, entry count, package size, redirect count and text fields, permits HTTPS redirects only, writes through `QSaveFile`, checks exact size and SHA-256, supports cancellation, and reports progress. Downloads only begin after the user selects an entry and confirms the displayed publisher, license, game count, and size. No catalog URL or signing key is bundled as a first-party authority.

## Rationale

- Untrusted catalogs can advertise or redirect to malicious files, but cannot make an unsigned or unknown-key package installable.
- The user can choose a community or private catalog without making online services mandatory.
- Not embedding a first-party key avoids claiming a release-signing identity before key custody, rotation, backup, and recovery are established.
- Archive signatures and the local source-license registry remain the decisive validation layers.

## Consequences

- A catalog can misrepresent display metadata. The signed package manifest is checked again and is authoritative for package contents and data-source licensing.
- A first-party downloadable dataset requires a separately reviewed release-key process and a public key/fingerprint distribution channel.
- Catalog URLs are stored in user settings and queried only on explicit action; no automatic polling occurs.
- Network access is optional and is performed in worker threads.

## Verification

Parser tests cover valid catalogs, invalid schemes/credentials, duplicate versions, malformed hashes, size limits, unsupported schema versions, SemVer validation, and unknown-field rejection. Download preflight tests confirm HTTP and invalid metadata are rejected before creating a destination file. End-to-end TLS/download verification against a controlled HTTPS server remains outstanding.
