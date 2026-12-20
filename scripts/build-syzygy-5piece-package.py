#!/usr/bin/env python3
"""Build a reproducible optional five-piece Syzygy ZIP from pinned inputs."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import zipfile
from pathlib import Path


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True, type=Path)
    parser.add_argument("--cache-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--descriptor", type=Path)
    parser.add_argument("--version", default="1.2.1")
    args = parser.parse_args()
    manifest = json.loads(args.source_manifest.read_text(encoding="utf-8"))
    if manifest.get("format") != "zelyrachess-syzygy-5piece-source-v1":
        raise ValueError("unsupported source manifest format")
    records = manifest.get("files")
    if not isinstance(records, list) or len(records) != 220:
        raise ValueError("source manifest must pin exactly 220 five-piece files")
    records = sorted(records, key=lambda item: item["path"])
    paths = [record["path"] for record in records]
    if len(set(paths)) != 220:
        raise ValueError("source manifest contains duplicate file paths")
    if any(Path(name).name != name or not name.endswith((".rtbw", ".rtbz")) for name in paths):
        raise ValueError("source manifest contains an unsafe path")

    expected_total = 0
    for record in records:
        source = args.cache_dir / record["path"]
        if not source.is_file() or source.stat().st_size != int(record["bytes"]):
            raise ValueError(f"source size mismatch: {source}")
        actual = sha256(source)
        if actual != record["sha256"]:
            raise ValueError(f"source SHA-256 mismatch: {source}")
        expected_total += int(record["bytes"])

    args.output.parent.mkdir(parents=True, exist_ok=True)
    temporary = args.output.with_name(args.output.name + ".tmp")
    temporary.unlink(missing_ok=True)
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_STORED, allowZip64=True) as archive:
            for record in records:
                path = args.cache_dir / record["path"]
                info = zipfile.ZipInfo(record["path"], date_time=(1980, 1, 1, 0, 0, 0))
                info.compress_type = zipfile.ZIP_STORED
                info.create_system = 3
                info.external_attr = (0o100644 & 0xFFFF) << 16
                with path.open("rb") as source, archive.open(info, "w", force_zip64=True) as target:
                    while True:
                        block = source.read(1024 * 1024)
                        if not block:
                            break
                        target.write(block)
        os.replace(temporary, args.output)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise

    archive_size = args.output.stat().st_size
    archive_hash = sha256(args.output)
    print(f"archive: {args.output}")
    print(f"entries: {len(records)} ({expected_total} uncompressed bytes)")
    print(f"archive bytes: {archive_size}")
    print(f"archive sha256: {archive_hash}")
    if args.descriptor:
        descriptor = {
            "format": "zelyrachess-tablebase-package-v1",
            "id": "syzygy-standard-five-piece",
            "version": args.version,
            "title": "Syzygy tablebases (up to five pieces)",
            "license": "Public domain statement by Syzygy generator author; see DATA_LICENSES.md",
            "archiveUrl": (
                "https://zelyra.eu/downloads/zelyrachess-library/packages/"
                f"zelyrachess-syzygy-5piece-{args.version}.zip"
            ),
            "archiveBytes": archive_size,
            "archiveSha256": archive_hash,
            "fileCount": len(records),
            "uncompressedBytes": expected_total,
            "sourceManifest": args.source_manifest.name,
            "sourceManifestSha256": sha256(args.source_manifest),
        }
        args.descriptor.write_text(json.dumps(descriptor, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:  # noqa: BLE001 - command-line diagnostic
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
