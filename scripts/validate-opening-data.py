#!/usr/bin/env python3
"""Validate the vendored, commit-pinned CC0 Lichess opening source files."""

import hashlib
import json
import pathlib
import sys


def fail(message: str) -> int:
    print(f"opening data validation failed: {message}", file=sys.stderr)
    return 1


def main() -> int:
    source_root = pathlib.Path(__file__).resolve().parents[1] / "resources/openings/lichess"
    try:
        manifest = json.loads((source_root / "manifest.json").read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        return fail(f"cannot read manifest: {error}")
    if manifest.get("format") != "zelyrachess-opening-source-v1":
        return fail("unsupported source manifest format")
    if manifest.get("license") != "CC0-1.0" or manifest.get("upstreamCommit") != "48a8c0e733facfdc9a3723fe882e51ec28014074":
        return fail("unexpected license or unpinned upstream commit")
    if not isinstance(manifest.get("files"), list) or not manifest["files"]:
        return fail("manifest has no source files")
    total_entries = 0
    seen = set()
    for record in manifest["files"]:
        name = record.get("path")
        if not isinstance(name, str) or pathlib.PurePosixPath(name).name != name or name in seen:
            return fail("source paths must be unique filenames")
        seen.add(name)
        try:
            data = (source_root / name).read_bytes()
        except OSError as error:
            return fail(f"cannot read {name}: {error}")
        digest = hashlib.sha256(data).hexdigest()
        rows = data.splitlines()
        if digest != record.get("sha256") or len(data) != record.get("bytes"):
            return fail(f"hash or byte count mismatch for {name}")
        if not rows or rows[0] != b"eco\tname\tpgn":
            return fail(f"invalid TSV header in {name}")
        entries = len([row for row in rows[1:] if row])
        if entries != record.get("entries"):
            return fail(f"entry count mismatch for {name}")
        total_entries += entries
    try:
        license_data = (source_root / manifest["licenseFile"]).read_bytes()
    except (OSError, KeyError) as error:
        return fail(f"cannot read CC0 text: {error}")
    if hashlib.sha256(license_data).hexdigest() != manifest.get("licenseSha256"):
        return fail("CC0 license text hash mismatch")
    if total_entries != manifest.get("entries"):
        return fail("total entry count mismatch")
    print(f"validated {total_entries} CC0 opening records from {manifest['upstreamCommit']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
