#!/usr/bin/env python3
"""Fetch only the individually pinned inputs for a Syzygy data release."""

from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
import sys
import urllib.request
from pathlib import Path


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def fetch(record: dict[str, object], cache_dir: Path) -> None:
    name = str(record["path"])
    target = cache_dir / name
    partial = target.with_name(target.name + ".part")
    expected_size = int(record["bytes"])
    expected_hash = str(record["sha256"])
    source_url = str(record["source"])
    if not source_url.startswith("https://tablebase.lichess.ovh/tables/standard/3-4-5-"):
        raise ValueError(f"unapproved source URL: {source_url}")
    if target.is_file() and target.stat().st_size == expected_size and sha256(target) == expected_hash:
        return
    request = urllib.request.Request(source_url, headers={"User-Agent": "ZelyraChess-data-packager/1.2.1"})
    digest = hashlib.sha256()
    received = 0
    try:
        with urllib.request.urlopen(request, timeout=90) as response, partial.open("wb") as output:
            if response.status != 200 or not response.geturl().startswith("https://"):
                raise RuntimeError(f"unsafe or failed source response for {name}")
            while True:
                block = response.read(1024 * 1024)
                if not block:
                    break
                received += len(block)
                if received > expected_size:
                    raise RuntimeError(f"source exceeded pinned size: {name}")
                output.write(block)
                digest.update(block)
            output.flush()
            os.fsync(output.fileno())
    except Exception:
        partial.unlink(missing_ok=True)
        raise
    if received != expected_size or digest.hexdigest() != expected_hash:
        partial.unlink(missing_ok=True)
        raise RuntimeError(f"pinned size or SHA-256 mismatch: {name}")
    os.replace(partial, target)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True, type=Path)
    parser.add_argument("--cache-dir", required=True, type=Path)
    parser.add_argument("--workers", type=int, default=8)
    args = parser.parse_args()
    if not 1 <= args.workers <= 16:
        parser.error("--workers must be between 1 and 16")
    document = json.loads(args.source_manifest.read_text(encoding="utf-8"))
    records = document.get("files")
    if document.get("format") != "zelyrachess-syzygy-5piece-source-v1" or not isinstance(records, list) or len(records) != 220:
        raise ValueError("unsupported or incomplete pinned tablebase source manifest")
    args.cache_dir.mkdir(parents=True, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as executor:
        futures = [executor.submit(fetch, record, args.cache_dir) for record in records]
        for completed, future in enumerate(concurrent.futures.as_completed(futures), 1):
            future.result()
            if completed % 10 == 0 or completed == len(futures):
                print(f"Fetched and verified {completed}/{len(futures)} pinned Syzygy files", flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:  # noqa: BLE001 - command-line diagnostic
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
