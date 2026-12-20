#!/usr/bin/env python3
"""Discover and pin the five-piece Syzygy files from the Lichess HTTPS mirror."""

from __future__ import annotations

import argparse
import concurrent.futures
import datetime as dt
import hashlib
import json
import os
import re
import sys
import urllib.request
from pathlib import Path


BASE = "https://tablebase.lichess.ovh/tables/standard/3-4-5-{}"
USER_AGENT = "ZelyraChess-data-packager/1.2.0"
INDEX_PATTERN = re.compile(
    r'<a href="([A-Za-z0-9]+\.rtb[zw])">[^<]+</a>\s+[^\n]*?([0-9]+)\s*(?:\r?\n|$)'
)


def request(url: str) -> urllib.request.Request:
    return urllib.request.Request(url, headers={"User-Agent": USER_AGENT})


def parse_index(extension: str) -> list[tuple[str, int, str]]:
    url = BASE.format("wdl" if extension == "rtbw" else "dtz") + "/"
    with urllib.request.urlopen(request(url), timeout=30) as response:
        if response.status != 200 or response.geturl().split(":", 1)[0] != "https":
            raise RuntimeError(f"unsafe or failed directory listing: {url}")
        body = response.read(2 * 1024 * 1024).decode("utf-8", "strict")
    files = []
    for name, raw_size in INDEX_PATTERN.findall(body):
        stem = name.rsplit(".", 1)[0]
        if sum(character in "KQRBNP" for character in stem) != 5:
            continue
        # A five-piece ending may contain only one king on either side of v,
        # e.g. KBBBvK or KQvKQ. The total material count above is authoritative.
        if not re.fullmatch(r"K[QRBNP]*vK[QRBNP]*\.rtb[zw]", name):
            raise RuntimeError(f"unexpected tablebase filename: {name}")
        if name.rsplit(".", 1)[1] != extension:
            raise RuntimeError(f"unexpected extension for {name}")
        files.append((name, int(raw_size), url + name))
    files.sort()
    if len(files) != 110 or len({name for name, _, _ in files}) != 110:
        raise RuntimeError(f"expected 110 unique five-piece {extension} files, found {len(files)}")
    return files


def download_one(entry: tuple[str, int, str], cache_dir: Path) -> dict[str, object]:
    name, expected_size, url = entry
    target = cache_dir / name
    partial = target.with_suffix(target.suffix + ".part")
    if target.is_file() and target.stat().st_size == expected_size:
        digest = hashlib.sha256()
        with target.open("rb") as source:
            for block in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(block)
        return {"path": name, "bytes": expected_size, "sha256": digest.hexdigest(), "source": url}

    digest = hashlib.sha256()
    received = 0
    try:
        with urllib.request.urlopen(request(url), timeout=60) as response, partial.open("wb") as output:
            if response.status != 200 or response.geturl().split(":", 1)[0] != "https":
                raise RuntimeError(f"unsafe or failed download for {name}: HTTP {response.status}")
            declared = response.headers.get("Content-Length")
            if declared is not None and int(declared) != expected_size:
                raise RuntimeError(f"mirror size changed for {name}: expected {expected_size}, received {declared}")
            while True:
                block = response.read(1024 * 1024)
                if not block:
                    break
                received += len(block)
                if received > expected_size:
                    raise RuntimeError(f"download exceeded the listed size for {name}")
                output.write(block)
                digest.update(block)
            output.flush()
            os.fsync(output.fileno())
    except Exception:
        partial.unlink(missing_ok=True)
        raise
    if received != expected_size:
        partial.unlink(missing_ok=True)
        raise RuntimeError(f"incomplete download for {name}: expected {expected_size}, received {received}")
    os.replace(partial, target)
    return {"path": name, "bytes": expected_size, "sha256": digest.hexdigest(), "source": url}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--cache-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--workers", type=int, default=8)
    args = parser.parse_args()
    if not 1 <= args.workers <= 16:
        parser.error("--workers must be between 1 and 16")
    args.cache_dir.mkdir(parents=True, exist_ok=True)
    entries = parse_index("rtbw") + parse_index("rtbz")
    records: list[dict[str, object]] = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as executor:
        future_to_entry = {executor.submit(download_one, entry, args.cache_dir): entry for entry in entries}
        completed = 0
        for future in concurrent.futures.as_completed(future_to_entry):
            record = future.result()
            records.append(record)
            completed += 1
            if completed % 10 == 0 or completed == len(entries):
                print(f"Verified {completed}/{len(entries)} five-piece Syzygy files", flush=True)
    records.sort(key=lambda item: str(item["path"]))
    if len({record["path"] for record in records}) != 220:
        raise RuntimeError("source manifest does not contain 220 unique tablebase files")
    document = {
        "format": "zelyrachess-syzygy-5piece-source-v1",
        "retrievedAt": dt.date.today().isoformat(),
        "scope": "all standard-chess five-piece Syzygy WDL (.rtbw) and DTZ (.rtbz) files",
        "source": "https://tablebase.lichess.ovh/tables/standard/3-4-5-{wdl,dtz}/",
        "upstreamGenerator": "https://github.com/syzygy1/tb",
        "dataRights": "Generated tablebase files may be freely redistributed; see upstream generator README Terms of use. Not GPL code.",
        "files": records,
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(document, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    total = sum(int(record["bytes"]) for record in records)
    print(f"Pinned 220 files ({total} bytes) to {args.output}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:  # noqa: BLE001 - command-line diagnostic
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
