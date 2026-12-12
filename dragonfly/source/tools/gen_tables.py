#!/usr/bin/env python3
"""Writes tables.h for Dragonfly: every number the voice needs that would otherwise take a division, a power or a
sine at run time. Run from the source folder: python3 tools/gen_tables.py > tables.h"""
import math

RATE = 88200.0
SUB = 16  # frames between envelope and filter updates


def arr(name, ctype, vals, per=12):
    out = [f"const {ctype} {name}[{len(vals)}] = {{"]
    for i in range(0, len(vals), per):
        out.append("    " + ", ".join(str(v) for v in vals[i:i + per]) + ",")
    out.append("};")
    return "\n".join(out)


def main():
    parts = ["// Written by tools/gen_tables.py; do not edit by hand.", "#pragma once", "namespace df {"]
    # the phase step of MIDI notes 0..128 at 88,200 frames a second, 2^32 a cycle
    steps = [int(round(440.0 * 2 ** ((n - 69) / 12.0) / RATE * 2 ** 32)) for n in range(129)]
    parts.append(arr("kNoteStep", "unsigned", steps, 8))
    # the state-variable filter's frequency word, Q14, for each semitone 0..143 of cutoff (MIDI numbering)
    cut = []
    for s in range(144):
        fc = 440.0 * 2 ** ((s - 69) / 12.0)
        f = 2 * math.sin(math.pi * min(fc, 15000.0) / RATE)
        cut.append(min(16384, int(round(f * 16384))))
    parts.append(arr("kCutF", "unsigned short", cut))
    # sine, Q15, 256 points and one more
    parts.append(arr("kSine", "short", [int(round(32767 * math.sin(2 * math.pi * i / 256))) for i in range(257)]))
    # decay: the factor, Q15, a level falls by every SUB frames to fall 60 dB in t, t from 3 ms to 6 s over 0..127
    dec = []
    for i in range(128):
        t = 0.003 * (2000.0 ** (i / 127.0))
        dec.append(min(32767, int(round(32768 * math.exp(-6.9078 * SUB / (RATE * t))))))
    parts.append(arr("kDecay", "unsigned short", dec))
    # the drive's soft clip: tanh over -4..4 in 256 steps and one more, Q15
    parts.append(arr("kTanh", "short", [int(round(32767 * math.tanh(-4 + 8 * i / 256))) for i in range(257)]))
    # 2^(i/12) - 1 for semitones 0..11, Q16
    parts.append(arr("kSemiFrac", "unsigned", [int(round((2 ** (i / 12.0) - 1) * 65536)) for i in range(12)]))
    # 2^16 / (1 + i/256) - 32768 for i 0..256, for the fast reciprocal (recip31)
    parts.append(arr("kRecip", "unsigned short", [int(round(65536 / (1 + i / 256.0))) - 32768 for i in range(257)]))
    parts.append("}  // namespace df")
    print("\n\n".join(parts))


main()
