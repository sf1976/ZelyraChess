# ADR 0033: Versioned local package store

- **Status:** accepted for the 0.6.5 offline package workflow.
- **Date:** 2026-12-19.
- **Scope:** promote verified package databases and maintain local installed-package state.

## Decision

Keep each installed package version in its own immutable directory under `packages/<id>/<version>/`. Keep install metadata in a bounded versioned JSON registry. Serialize writers with `QLockFile` and replace registry files using `QSaveFile`.

Installation builds and verifies the complete package in a private staging directory below the same data root. It promotes that directory with a same-filesystem rename, then atomically commits the registry. If the registry commit fails, it removes the promoted new version; previously registered versions and the prior active version remain intact. A process crash between promotion and registry commit may leave an unregistered directory, which recovery removes after a 24-hour grace period.

Updates retain prior versions. The newly committed version becomes active; activating an older version checks that its SQLite database passes integrity verification before changing the registry. Removal first renames a version to `.trash/<id>/<version>/<transaction-id>`, commits its registry removal, then deletes the renamed directory. A failed registry commit renames it back.

Recovery runs under the same store lock before package installation and when listing installed packages. If the registry still names a package whose final path is missing, a complete matching trash backup is restored immediately. Trash for a package absent from the committed registry is deleted after a 24-hour grace period. Private staging folders and complete promoted version folders absent from the registry are also removed only after that grace period. Malformed registries abort recovery without deleting or moving package data. Symlinks are skipped/rejected rather than followed.

## Rationale

- Filesystem directory renames are atomic within the managed data filesystem and avoid copying a fully verified database during promotion.
- A versioned layout avoids overwriting the currently active database while an update is being prepared.
- A single atomically replaced registry provides a clear commit point for active-version changes.
- Keeping older versions permits explicit rollback without reconstructing the package.
- Package IDs and semantic versions are validated before they are used as path components; managed package-directory symlinks are rejected.

## Consequences

- The staging directory and package store must reside on the same filesystem for atomic promotion.
- Retained older versions consume disk space until the user removes them.
- Recovery is lazy: it runs on the next package-store listing or installation. A user who never opens those workflows may retain orphan files until then.
- The registry describes package metadata and active versions. It is not a trusted source of package authenticity; authenticity is checked against the signed archive before installation.
- The synchronous API must run in a worker thread when called from the GUI.

## Verification

Package fixtures cover first install, duplicate-version rejection, update while preserving the previous version, reactivation/rollback, removal, recovery from interrupted removal, aged staging/promotion/trash cleanup, grace-period preservation, and refusing cleanup for malformed registries. Package tests pass in Debug and Release. Sanitizer, full-suite, Wayland, and remote CI remain outstanding.
