#!/usr/bin/env python3
"""Verify hashes and declared scope of bundled opening and Syzygy data."""

import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]


def fail(message: str) -> None:
    raise SystemExit(message)


def digest(path: Path) -> str:
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(block)
    return value.hexdigest()


def load_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read {path.relative_to(ROOT)}: {error}")


def main() -> int:
    opening_manifest_path = ROOT / "resources/openings/default-book-manifest.json"
    opening_manifest = load_json(opening_manifest_path)
    opening_path = opening_manifest_path.parent / opening_manifest["path"]
    source_manifest_path = ROOT / "resources/openings/lichess/manifest.json"
    if digest(source_manifest_path) != opening_manifest["sourceManifestSha256"]:
        fail("opening source manifest SHA-256 does not match the derived book manifest")
    if opening_path.stat().st_size != opening_manifest["bytes"] or digest(opening_path) != opening_manifest["sha256"]:
        fail("bundled Polyglot book size or SHA-256 does not match its manifest")
    if opening_path.stat().st_size % 16 or opening_path.stat().st_size // 16 != opening_manifest["bookMoveCount"]:
        fail("bundled Polyglot book record count does not match its manifest")

    tablebase_dir = ROOT / "resources/tablebases/syzygy-3-4"
    tablebase_manifest = load_json(tablebase_dir / "manifest.json")
    listed: set[str] = set()
    stems: dict[str, set[str]] = {".rtbw": set(), ".rtbz": set()}
    total = 0
    extensions = {".rtbw": 0, ".rtbz": 0}
    for record in tablebase_manifest.get("files", []):
        name = record.get("path", "")
        path = Path(name)
        if path.name != name or path.suffix not in extensions or name in listed:
            fail(f"unsafe, duplicate, or unexpected tablebase manifest path: {name!r}")
        material = path.stem
        pieces = sum(material.count(piece) for piece in "KQRBNP")
        if pieces not in (3, 4):
            fail(f"tablebase outside declared three/four-piece scope: {name}")
        local = tablebase_dir / path
        if not local.is_file() or local.stat().st_size != record.get("bytes"):
            fail(f"tablebase file missing or size mismatch: {name}")
        if digest(local) != record.get("sha256"):
            fail(f"tablebase SHA-256 mismatch: {name}")
        listed.add(name)
        extensions[path.suffix] += 1
        stems[path.suffix].add(path.stem)
        total += local.stat().st_size

    actual = {path.name for path in tablebase_dir.iterdir() if path.suffix in extensions}
    if actual != listed or len(listed) != 70:
        fail("bundled Syzygy file list differs from the manifest or does not contain 70 files")
    if extensions != {".rtbw": 35, ".rtbz": 35} or stems[".rtbw"] != stems[".rtbz"]:
        fail("bundled Syzygy WDL/DTZ files are incomplete or mismatched")
    if total != tablebase_manifest.get("totalBytes"):
        fail("bundled Syzygy total size does not match the manifest")

    print("Bundled opening book: 8,192 records, SHA-256 verified")
    print(f"Bundled Syzygy: {len(listed)} files, {total} bytes, all SHA-256 values verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
