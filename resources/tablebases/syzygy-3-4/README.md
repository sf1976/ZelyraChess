# Bundled Syzygy 3–4 piece data

This directory contains the complete standard-chess Syzygy table files for positions with three or four pieces: 35 WDL files (`.rtbw`) and 35 DTZ files (`.rtbz`). It supports positions with no castling rights and is not a Chess960 tablebase.

The files were fetched on 2026-12-20 from the official Lichess mirror under `https://tablebase.lichess.ovh/tables/standard/3-4-5-wdl/` and `.../3-4-5-dtz/`. Exact sizes, per-file SHA-256 values, and source URLs are in `manifest.json`.

The Syzygy generator author, Ronald de Man, states that tablebase files generated with the Syzygy generator may be freely redistributed and are free of copyright at least under US and EU law: <https://github.com/syzygy1/tb/blob/master/README.md#terms-of-use>. These data files are not GPL source code. The upstream statement and this attribution are preserved separately from the ZelyraChess application license.

The larger five-piece set is not included in the standard installation. The complete three-to-five-piece set is about 939 MiB according to Lichess and is tracked for separate verified hosting and GUI installation.
