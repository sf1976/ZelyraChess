# ADR 0013: Chess960 position and castling encoding

**Status:** accepted for 0.4.3. **Date:** 2026-12-17.

## Context

Chess960 castling may leave the king on its original square, move it onto the rook's square, or leave the rook on its original square. Treating every castle as an ordinary two-square king move loses identity and cannot represent these cases. FEN, PGN, UCI, and session recovery must agree about the variant.

## Decision

- `Position` owns an explicit Chess960 flag. Shredder-FEN file-letter castling rights infer it; callers can explicitly retain it when rights no longer occur.
- Internal `Move` records the final king square and a `castle` bit. Applying the move removes both participants before placing the king on c/g and rook on d/f, which also handles overlapping squares.
- Standard UCI keeps king-to-final-square notation. For Chess960, UCI_Chess960 uses king-to-rook-origin notation. Conversion is done against the current position and legal move list.
- SAN remains `O-O` / `O-O-O`, with the side determined by the castling rook relative to the king's origin.
- PGN uses `Variant "Chess960"` and requires `SetUp "1"` plus FEN for that variant. File-letter FEN rights are retained. Unsupported variants are rejected.
- Plain FEN has no variant marker after all castling rights disappear. Import within an active Chess960 game retains that context; PGN and session formats carry the variant explicitly. A FEN copied into a fresh standard-chess context is inherently ambiguous.
- Session V4 carries `variant standard|chess960`; readers continue to accept V1–V3. Variant state is not guessed from a position after rights have disappeared.
- The GUI requests `UCI_Chess960=true` only when the engine advertises an option of check type. A Chess960 search is rejected if the option is absent or malformed.

## Consequences

The move type has an additional field and serialized sessions have a new version. Existing standard move construction remains source-compatible through the default `castle=false`, and standard FEN/UCI behavior stays unchanged. Consumers that store `Move` manually must preserve the castling bit. Chess960 support is explicit rather than inferred from piece placement alone.

## Validation

Perft reference positions are compared with Stockfish using `UCI_Chess960=true`. Tests cover Scharnagl index 518, overlap castling, SAN/UCI notation, PGN roundtrip and session recovery. Full release and platform checks are required before publication.
