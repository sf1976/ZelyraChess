#!/usr/bin/env python3
"""Stage the initial public ZelyraChess catalogue from verified upstream downloads."""

import argparse
import csv
import hashlib
import html
import json
from pathlib import Path
import shutil
import subprocess

import chess


CC0 = ("CC0-1.0", "https://creativecommons.org/publicdomain/zero/1.0/")
CC_BY_SA = ("CC-BY-SA-4.0", "https://creativecommons.org/licenses/by-sa/4.0/")
SYZYGY = ("LicenseRef-Syzygy-Generated-Tablebase-Public-Domain",
          "https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use")


def extract_positions(archive, output):
    with subprocess.Popen(["zstd", "-dc", archive], stdout=subprocess.PIPE,
                          text=True, encoding="utf-8") as process:
        with output.open("w", encoding="utf-8") as stream:
            count = 0
            for row in csv.DictReader(process.stdout):
                if not 1200 <= int(row["Rating"]) <= 2000 or int(row["NbPlays"]) < 500:
                    continue
                previous, solution, *_ = row["Moves"].split()
                board = chess.Board(row["FEN"])
                board.push_uci(previous)
                move = board.parse_uci(solution)
                stream.write(board.epd(bm=[move], id=f'Lichess {row["PuzzleId"]}') + "\n")
                count += 1
                if count == 500:
                    process.terminate()
                    break
            if count != 500:
                raise ValueError(f"Only {count} qualifying Lichess positions")


def fingerprint(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def generate_index(datasets, output):
    cards = []
    for item in datasets:
        files = item["files"]
        links = "".join(
            f'<li><a href="{item["id"]}/{asset["name"]}">{asset["name"]}</a></li>'
            for asset in files
        )
        file_list = f"<ul>{links}</ul>"
        if len(files) > 1:
            file_list = f"<details><summary>{len(files)} Dateien</summary>{file_list}</details>"
        cards.append(f"""<section>
<h2>{html.escape(item["title"])}</h2>
<p>{html.escape(item["description"])}</p>
<p>{sum(asset["size"] for asset in files) / 1e6:,.1f} MB ·
<a href="{item["source"]}">Originalquelle</a> ·
<a href="{item["licenseUrl"]}">{item["licenseLabel"]}</a></p>
{file_list}
</section>""")
    (output / "index.html").write_text("""<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ZelyraChess-Bibliothek</title>
<style>
:root { color-scheme: light dark; font-family: system-ui, sans-serif; }
body { margin: auto; max-width: 46rem; padding: 1.5rem; line-height: 1.55; }
section { border-top: 1px solid GrayText; margin-top: 1.25rem; }
h1, h2 { line-height: 1.2; }
summary { cursor: pointer; }
a { overflow-wrap: anywhere; }
</style>
</head>
<body>
<nav><a href="/software/zelyrachess">ZelyraChess</a></nav>
<h1>ZelyraChess-Bibliothek</h1>
<p>Öffne in der Linux-Anwendung die Bibliothek und wähle den Online-Katalog.
Die ausgewählten Dateien werden heruntergeladen und sind danach offline verfügbar.
Die Dateien lassen sich auch hier einzeln herunterladen.</p>
""" + "\n".join(cards) + """
<p><a href="catalog.json">Katalogdatei (JSON)</a></p>
</body>
</html>
""", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-cache", type=Path, required=True)
    parser.add_argument("--local-library", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=False, exist_ok=False)
    datasets = []

    def add(id_, title, description, kind, source, rights, sources):
        directory = args.output / id_
        directory.mkdir()
        files = []
        for original in sources:
            asset = directory / original.name
            shutil.copyfile(original, asset)
            files.append({"name": asset.name, "size": asset.stat().st_size, "sha256": fingerprint(asset)})
        license_id, license_url = rights
        datasets.append({"id": id_, "title": title, "description": description,
                         "kind": kind, "source": source, "license": license_id,
                         "licenseUrl": license_url, "files": files})

    library = args.local_library
    cache = args.source_cache
    add("zelyrachess-cc0", "ZelyraChess-Eröffnungsbuch",
        "Polyglot-Buch aus Lichess-Eröffnungsreferenzen. Die Zuggewichte sind keine Spielstatistik.",
        "book", "https://github.com/lichess-org/chess-openings", CC0,
        [library / "openings/ZelyraChess-CC0.bin"])

    tables = library / "tablebases/Syzygy-3-5"
    upstream_manifest = json.loads((tables / "manifest.json").read_text())
    sources = []
    for entry in upstream_manifest["files"]:
        path = tables / entry["path"]
        if path.stat().st_size != entry["bytes"] or fingerprint(path) != entry["sha256"]:
            raise ValueError(f"Unexpected Syzygy data in {path}")
        sources.append(path)
    if len(sources) != 290:
        raise ValueError("Incomplete 3–5 piece Syzygy set")
    add("syzygy-3-5", "Syzygy für drei bis fünf Figuren",
        "WDL für Gewinn, Remis und Verlust sowie DTZ für die Entfernung zum nächsten Zählzug-Reset. "
        "Erzeugte Tabellen nach Ronald de Mans Nutzungsbedingungen frei weitergebbar.",
        "tablebase", "https://tablebase.lichess.ovh/tables/standard/", SYZYGY, sources)

    for month, base in (("2013-01", cache), ("2016-01", library / "games")):
        add(f"lichess-standard-{month}", f"Lichess-Partien {month}",
            "Vollständiger Monatsbestand gewerteter Standardpartien als PGN.",
            "pgn", "https://database.lichess.org/#standard_variants", CC0,
            [base / f"lichess-standard-{month}.pgn"])

    add("lichess-broadcast-2026-11", "Lichess-Turnierübertragungen November 2026",
        "Lichess Official Broadcasts, November 2026. PGN aus dem Originalarchiv entpackt.",
        "pgn", "https://database.lichess.org/#broadcasts", CC_BY_SA,
        [cache / "lichess-broadcast-2026-11.pgn"])

    positions = args.output / "lichess-500-tactics.epd"
    extract_positions(cache / "lichess_db_puzzle.csv.zst", positions)
    add("lichess-500-tactics", "500 Lichess-Taktikstellungen",
        "Aus Lichess Puzzles ausgewählte EPD-Stellungen mit jeweils einem besten Zug. "
        "Lichess-Wertung 1200 bis 2000, mindestens 500 Versuche pro Aufgabe.",
        "epd", "https://database.lichess.org/#puzzles", CC0, [positions])
    positions.unlink()

    (args.output / "catalog.json").write_text(json.dumps(
        {"format": "zelyrachess-library", "schemaVersion": 1, "datasets": datasets},
        ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    for item in datasets:
        item["licenseLabel"] = "Nutzungsbedingungen" if item["license"] == SYZYGY[0] else item["license"]
    generate_index(datasets, args.output)


if __name__ == "__main__":
    main()
