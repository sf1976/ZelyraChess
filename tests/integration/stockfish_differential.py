#!/usr/bin/env python3
"""Compare legal moves in deterministic games against a locally installed Stockfish."""
import random
import re
import subprocess
import sys

engine_path, probe_path = sys.argv[1:]
rng = random.Random(0xC4E55)
engine = subprocess.Popen([engine_path], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, text=True, bufsize=1)
probe = subprocess.Popen([probe_path], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, text=True, bufsize=1)

def send(process, command):
    process.stdin.write(command + "\n")
    process.stdin.flush()

def check(position):
    send(engine, "position " + position)
    send(engine, "d")
    send(engine, "go perft 1")
    fen = None
    moves = set()
    while True:
        line = engine.stdout.readline()
        if not line:
            raise RuntimeError("Stockfish exited unexpectedly")
        if line.startswith("Fen: "):
            fen = line[5:].strip()
        match = re.fullmatch(r"([a-h][1-8][a-h][1-8][qrbn]?): 1\s*", line)
        if match:
            moves.add(match.group(1))
        if line.startswith("Nodes searched:"):
            break
    if fen is None:
        raise RuntimeError("Stockfish did not return a FEN")
    send(probe, fen)
    line = probe.stdout.readline()
    if not line:
        raise RuntimeError("ZelyraChess probe exited unexpectedly")
    actual = set(line.split())
    if actual != moves:
        raise AssertionError(f"{fen}\nMissing: {sorted(moves - actual)}\nExtra: {sorted(actual - moves)}")
    return sorted(moves)

try:
    # Explicit positions ensure that random games are not the only special-case coverage.
    fixtures = [
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",
        "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1",
    ]
    count = 0
    for fen in fixtures:
        check("fen " + fen)
        count += 1
    for _ in range(24):
        history = []
        for _ in range(60):
            moves = check("startpos" + (" moves " + " ".join(history) if history else ""))
            count += 1
            if not moves:
                break
            history.append(rng.choice(moves))
    print(f"Stockfish differential: {count} positions passed (seed 0xC4E55)")
finally:
    for process in (engine, probe):
        if process.poll() is None:
            process.stdin.close()
            try:
                process.wait(timeout=3)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
