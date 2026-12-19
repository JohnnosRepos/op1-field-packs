#!/usr/bin/env python3
"""Writes fx_tables.h for dragonfly fx: every knob and character value (0..100) turned into the numbers the effect's
loops use, so that the audio thread divides nothing and takes no power or logarithm.
Run from the source folder: python3 tools/gen_fx_tables.py > fx_tables.h"""
import math

RATE = 44100.0          # an effect's frames: 64 a block at 44,100 a second
REV_LEN = [2161, 2693, 3271, 3779]
N = 101


def row(name, typ, vals, per=12):
    out = [f"const {typ} {name}[{len(vals)}] = {{"]
    for i in range(0, len(vals), per):
        out.append("    " + ", ".join(str(int(v)) for v in vals[i:i + per]) + ",")
    out.append("};")
    return out


def main():
    k = [i / 100.0 for i in range(N)]
    # drive: the gain into the soft clip, 1x to 12x (Q8), and the gain after it that keeps the loudness about level (Q15)
    gain = [1.0 * 12.0 ** x for x in k]
    drive_gain = [round(g * 256) for g in gain]
    drive_comp = [min(32767, round(32768 * g ** -0.85)) for g in gain]
    # the tone after the clip: lows (a one-pole at 1 kHz) + highs x t, t from 0 (dark) to 1.6 (bright, crunchy) (Q12)
    tilt = [round(1.6 * x * 4096) for x in k]
    # chorus: the sweep's rate, 0.12 Hz (slow, lush) to 7.2 Hz (fast warble), as a step of a 32-bit phase a frame; its
    # depth, 4 ms slow to 0.8 ms fast (frames x 256)
    ch_step = [round((0.12 * 60.0 ** x) / RATE * 2 ** 32) for x in k]
    ch_depth = [round(4.0 * 0.2 ** x / 1000 * RATE * 256) for x in k]
    # delay repeats: the feedback, 0 (one echo) to 0.85 (a long trail) (Q15)
    fb = [round(32768 * 0.85 * x ** 0.7) for x in k]
    # reverb size: 0.4 s (a small room) to 2.5 s at the middle and on to 150 s nominal (heard: about 0.4 s, 2 s, then up to 20 s) to fall 60 dB; the loop gain from the lines' mean length;
    # the damping in the loop (a one-pole, 10 kHz small to 6 kHz big) (Q15)
    mean = sum(REV_LEN) / len(REV_LEN)
    rt = [0.4 * 40.0 ** x if x <= 0.5 else 0.4 * 40.0 ** 0.5 * 60.0 ** ((x - 0.5) * 2) for x in k]   # 13 Dec: the top half reaches far longer (lush halls)
    rev_g = [round(32768 * 10 ** (-3 * mean / (t * RATE))) for t in rt]
    fc = [10000.0 * (0.6 ** x) if x <= 0.5 else 10000.0 * 0.6 ** 0.5 * (0.95 ** ((x - 0.5) * 2)) for x in k]   # the top half keeps its air
    rev_damp = [round(32768 * (1 - math.exp(-2 * math.pi * f / RATE))) for f in fc]
    lp1k = round(32768 * (1 - math.exp(-2 * math.pi * 1000 / RATE)))
    lp_echo = round(32768 * (1 - math.exp(-2 * math.pi * 4500 / RATE)))
    out = ["// Written by tools/gen_fx_tables.py; do not edit by hand.", "#pragma once", "namespace dfx {",
           f"enum {{ LP_1K = {lp1k}, LP_ECHO = {lp_echo} }};   // one-pole coefficients (Q15): the drive's tone, the echoes' darkening",
           f"const unsigned kRevLen[4] = {{{', '.join(str(x) for x in REV_LEN)}}};   // the reverb's four lines, 49..86 ms",
           "// the echo's times, in 96ths of a beat (a beat is a quarter note; shortest first), and their names",
           "const unsigned char kDiv96[8] = {24, 32, 48, 64, 72, 96, 144, 192};",
           'const char* const kDivName[8] = {"1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2"};']
    out += row("kDriveGain", "unsigned short", drive_gain)
    out += row("kDriveComp", "unsigned short", drive_comp)
    out += row("kTilt", "unsigned short", tilt)
    out += row("kChStep", "unsigned", ch_step, 8)
    out += row("kChDepth", "unsigned short", ch_depth)
    out += row("kFeedback", "unsigned short", fb)
    out += row("kRevGain", "unsigned short", rev_g)
    out += row("kRevDamp", "unsigned short", rev_damp)
    out.append("}  // namespace dfx")
    print("\n".join(out))


main()
