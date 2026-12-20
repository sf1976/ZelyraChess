#!/usr/bin/env python3
"""Build the signed first-party package from the checked January 2013 Lichess PGN."""

import argparse
import base64
from datetime import date
import hashlib
import io
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

import chess.pgn


SOURCE = "https://database.lichess.org/standard/lichess_db_standard_rated_2013-01.pgn.zst"
BASE = "https://zelyra.eu/downloads/zelyrachess-library/packages/"
GAME_COUNT = 1000


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def json_bytes(data):
    return json.dumps(data, sort_keys=True, ensure_ascii=False, separators=(",", ":")).encode()


def select_games(path):
    selected = io.StringIO()
    with path.open(encoding="utf-8-sig") as source:
        for index in range(GAME_COUNT):
            game = chess.pgn.read_game(source)
            if game is None or game.errors or game.headers.get("Result") not in {"1-0", "0-1", "1/2-1/2"}:
                raise ValueError(f"Missing or invalid completed standard game at input index {index}")
            if type(game.board()) is not chess.Board or not list(game.mainline_moves()):
                raise ValueError(f"Expected a standard game at input index {index}")
            selected.write(game.accept(chess.pgn.StringExporter(headers=True, variations=True, comments=True)))
            selected.write("\n\n")
    return selected.getvalue().encode()


def sign_bytes(key, payload, expected_key):
    der = subprocess.check_output(["openssl", "pkey", "-in", key, "-pubout", "-outform", "DER"])
    ed25519_spki_prefix = bytes.fromhex("302a300506032b6570032100")
    if der != ed25519_spki_prefix + base64.b64decode(expected_key, validate=True):
        raise ValueError("The signing key does not match the pinned public Ed25519 key")
    with tempfile.TemporaryDirectory() as temporary:
        path = Path(temporary) / "manifest"
        path.write_bytes(payload)
        signature = subprocess.check_output(["openssl", "pkeyutl", "-sign", "-rawin", "-inkey", key, "-in", path])
    return base64.b64encode(signature).decode("ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pgn", type=Path, required=True)
    parser.add_argument("--license", type=Path, required=True)
    parser.add_argument("--key", type=Path, required=True)
    parser.add_argument("--public-key", type=Path, required=True)
    parser.add_argument("--retrieved-at", type=date.fromisoformat, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    publisher_key = json.loads(args.public_key.read_text())
    payload = {"data/games.pgn": select_games(args.pgn), "licenses/CC0-1.0.txt": args.license.read_bytes()}
    files = [{"path": name, "mediaType": "application/x-chess-pgn" if name.endswith(".pgn") else "text/plain",
              "size": len(data), "sha256": sha256(data)} for name, data in payload.items()]
    size = sum(file["size"] for file in files)
    manifest = {
        "format": "zelyrachess-package", "formatVersion": 1, "id": "lichess-standard-2013-01-sample",
        "version": "1.0.0", "title": "Lichess Standard · 1000 Partien",
        "description": "Die ersten 1000 abgeschlossenen Standardpartien aus Januar 2013.",
        "publisher": "ZelyraChess", "contentType": "pgn-games",
        "source": {"id": "lichess-games", "url": SOURCE, "version": "2013-01", "retrievedAt": args.retrieved_at.isoformat(),
                   "filter": "First 1000 rated standard games, parsed and written as PGN."},
        "license": {"spdx": "CC0-1.0", "file": "licenses/CC0-1.0.txt"},
        "files": files, "compressedSize": size, "uncompressedSize": size, "gameCount": GAME_COUNT,
    }
    signature = sign_bytes(args.key, json_bytes(manifest), publisher_key["publicKey"])
    manifest["signature"] = {"algorithm": "Ed25519", "keyId": publisher_key["keyId"], "value": signature}
    args.output.mkdir(exist_ok=False)
    archive_path = args.output / f'{manifest["id"]}-{manifest["version"]}.zcp'
    with zipfile.ZipFile(archive_path, "x") as archive:
        for path, data in {"manifest.json": json_bytes(manifest), **payload}.items():
            entry = zipfile.ZipInfo(path)
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, data, compress_type=zipfile.ZIP_STORED)
    item = {key: manifest[key] for key in ("id", "version", "title", "description", "publisher", "gameCount",
                                          "contentType", "uncompressedSize")}
    item.update(keyId=publisher_key["keyId"], sourceUrl=SOURCE, licenseSpdx="CC0-1.0",
                archiveUrl=BASE + archive_path.name, archiveSize=archive_path.stat().st_size,
                archiveSha256=sha256(archive_path.read_bytes()), manifestSignature=signature,
                minimumApplicationVersion="1.2.0")
    catalog = {"format": "zelyrachess-package-catalog", "schemaVersion": 1, "catalogId": "zelyrachess-official",
               "name": "ZelyraChess · Signierte Datenpakete", "packages": [item]}
    catalog_bytes = json_bytes(catalog) + b"\n"
    catalog_signature = sign_bytes(args.key, b"ZelyraChess package catalog v1\n" + catalog_bytes,
                                   publisher_key["publicKey"])
    (args.output / "catalog.json").write_bytes(catalog_bytes)
    (args.output / "catalog.sig").write_text(catalog_signature + "\n", encoding="ascii")
    (args.output / "publisher.zkey").write_bytes(args.public_key.read_bytes())


if __name__ == "__main__":
    main()
