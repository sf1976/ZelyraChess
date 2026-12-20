#!/usr/bin/env python3
"""Generate the original ZelyraChess move signals with Python's standard library."""

import math
from pathlib import Path
import struct
import wave


RATE = 44100
OUT = Path(__file__).resolve().parents[1] / "resources" / "sounds"


def note(frequency, duration, attack, decay):
    for frame in range(round(RATE * duration)):
        time = frame / RATE
        envelope = min(time / attack, 1.0, (duration - time) / attack) * math.exp(-decay * time)
        phase = time * frequency * math.tau
        tone = math.sin(phase) + 0.18 * math.sin(2.5 * phase)
        yield round(12000 * envelope * tone)


def write_signal(name, notes):
    samples = [sample for parameters in notes for sample in note(*parameters)]
    with wave.open(str(OUT / f"{name}.wav"), "wb") as stream:
        stream.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        stream.writeframes(struct.pack(f"<{len(samples)}h", *samples))


def main():
    OUT.mkdir(exist_ok=True)
    write_signal("move", [(240, 0.065, 0.004, 65)])
    write_signal("capture", [(350, 0.035, 0.003, 48), (175, 0.085, 0.004, 43)])
    write_signal("check", [(490, 0.080, 0.006, 22), (710, 0.090, 0.006, 18)])
    write_signal("checkmate", [(620, 0.085, 0.007, 17), (470, 0.100, 0.007, 16), (320, 0.160, 0.012, 16)])


if __name__ == "__main__":
    main()
