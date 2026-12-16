#!/usr/bin/env python3
"""Compare canonical SAN against the separately installed python-chess oracle."""
import random
import subprocess
import sys
import chess

rng = random.Random(0x5A4F00D)
probe = subprocess.Popen([sys.argv[1], "--san"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, text=True, bufsize=1)

def check(board):
    fen = board.fen(en_passant="fen")
    expected = {move.uci(): board.san(move) for move in board.legal_moves}
    probe.stdin.write(fen + "\n")
    probe.stdin.flush()
    line = probe.stdout.readline()
    if not line:
        raise RuntimeError("ZelyraChess SAN probe exited unexpectedly")
    actual = dict(item.split("=", 1) for item in line.split())
    if actual != expected:
        different = sorted((move, expected.get(move), actual.get(move))
                           for move in set(expected) | set(actual) if expected.get(move) != actual.get(move))
        raise AssertionError(f"{fen}\n(UCI, expected, actual): {different}")
    return sorted(expected)

try:
    fixtures = [
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
        "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
        "4k3/8/8/8/8/1N6/8/1N2KN2 w - - 0 1",
        "7k/8/5KQ1/8/8/8/8/8 w - - 0 1",
    ]
    count = 0
    moves_compared = 0
    for fen in fixtures:
        moves_compared += len(check(chess.Board(fen)))
        count += 1
    for _ in range(12):
        board = chess.Board()
        for _ in range(40):
            moves = check(board)
            count += 1
            moves_compared += len(moves)
            if not moves:
                break
            board.push_uci(rng.choice(moves))
    print(f"SAN differential: {count} positions, {moves_compared} moves; python-chess {chess.__version__}; seed 0x5A4F00D")
finally:
    if probe.poll() is None:
        probe.stdin.close()
        try:
            probe.wait(timeout=3)
        except subprocess.TimeoutExpired:
            probe.kill()
            probe.wait()
