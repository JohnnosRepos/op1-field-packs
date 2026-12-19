#!/usr/bin/env python3
"""Writes wavetables.h for Dragonfly's wave mode: 8 banks of 8 frames, each frame 256 points (and one more, the first
again, so the reader never wraps), at three widths of band so that high notes do not alias at 88,200 a second.
Run from the source folder: python3 tools/gen_wavetables.py > wavetables.h

A bank is a row of single cycles the position scans through; neighbouring frames share their harmonics' phases, so a
blend of two never cancels. Every frame is set to the same loudness (RMS), held under full scale."""
import numpy as np

RATE = 88200.0
LEN = 256
FRAMES = 8
NAIVE = 8192
# the levels: most harmonics kept, and the highest note (Hz) each is for: harmonic h of f folds back above 22 kHz
# while h * f < 66 kHz
LEVELS = [96, 32, 8]
TOP = [66000.0 / h for h in LEVELS[:-1]]
BANKS = ["basic", "vowel", "reso", "organ", "digital", "sync", "fold", "glass"]
H = 128  # harmonics worked out for each frame

n = np.arange(1, H + 1)
SCHROEDER = np.pi * n * n / H   # phases that keep a sum of many harmonics from peaking


def naive(f):
    """Harmonic amplitudes and phases (complex) of a waveform drawn at NAIVE points over one cycle."""
    x = np.arange(NAIVE) / NAIVE
    spec = np.fft.rfft(f(x)) / (NAIVE / 2)
    return spec[1:H + 1]


def additive(amps, phases=None):
    amps = np.asarray(amps, dtype=float)
    ph = SCHROEDER if phases is None else phases
    return amps * np.exp(1j * (ph - np.pi / 2))   # as rfft gives sin(n x + ph)


def pulse(w):
    return lambda x: np.where(x < w, 1.0, -1.0) - (2 * w - 1)


saw = lambda x: 1 - 2 * x
tri = lambda x: 1 - 4 * np.abs(x - 0.5) - 0.0
sq = pulse(0.5)
sine = lambda x: np.sin(2 * np.pi * x)


def bank_basic():
    fs = [sine, tri, lambda x: 0.5 * tri(x) + 0.5 * saw(x), saw, lambda x: 0.5 * saw(x) + 0.5 * sq(x), sq,
          pulse(0.3), pulse(0.12)]
    return [naive(f) for f in fs]


def bank_vowel():
    vowels = [(300, 870, 2240), (450, 800, 2830), (730, 1090, 2440), (490, 1350, 1690), (660, 1720, 2410),
              (530, 1840, 2480), (390, 1990, 2550), (270, 2290, 3010)]
    f0 = 130.0
    out = []
    for F in vowels:
        fr = n * f0
        a = 0.12 / n ** 0.8
        for g, c, bw in zip((1.0, 0.7, 0.35), F, (90.0, 120.0, 180.0)):
            a = a + g * np.exp(-((fr - c) / bw) ** 2)
        out.append(additive(a))
    return out


def bank_reso():
    out = []
    for k in range(FRAMES):
        c = 1.5 * (40 / 1.5) ** (k / (FRAMES - 1))
        w = 0.8 + 0.15 * c
        a = (1.0 / n) * (1 + 7 * np.exp(-((n - c) / w) ** 2))
        out.append(additive(a, np.zeros(H)))
    return out


def bank_organ():
    regs = [{1: 1}, {1: 1, 2: .6}, {1: 1, 2: .7, 3: .5}, {1: 1, 2: .8, 3: .6, 4: .5},
            {1: 1, 2: .8, 3: .7, 4: .6, 6: .4}, {1: 1, 2: .8, 3: .7, 4: .6, 5: .3, 6: .45, 8: .4},
            {1: .9, 2: .8, 3: .8, 4: .7, 5: .4, 6: .6, 8: .6, 10: .3, 12: .3},
            {1: .8, 2: .8, 3: .8, 4: .8, 5: .5, 6: .7, 8: .7, 10: .45, 12: .45, 16: .35}]
    out = []
    for r in regs:
        a = np.zeros(H)
        for h, v in r.items(): a[h - 1] = v
        out.append(additive(a, np.zeros(H)))
    return out


def bank_digital():
    out = []
    for k in range(FRAMES):
        a = np.zeros(H)
        for h in range(1, H + 1):
            if h == 1 or (h * (2 * k + 3)) % (k + 5) < 2:
                a[h - 1] = (1.0 / h ** (0.75 - 0.05 * k)) * (-1 if (h * (k + 1)) % 3 == 0 else 1)
        out.append(additive(a))
    return out


def bank_sync():
    out = []
    for k in range(FRAMES):
        r = 1.0 * (6.5 / 1.0) ** (k / (FRAMES - 1))
        out.append(naive(lambda x, r=r: 1 - 2 * ((r * x) % 1.0)))
    return out


def fold(u):
    w = (u + 1) % 4
    return np.where(w < 2, w - 1, 3 - w)


def bank_fold():
    out = []
    for k in range(FRAMES):
        g = 1.0 * 8.0 ** (k / (FRAMES - 1))
        b = 0.15 * k / (FRAMES - 1)
        out.append(naive(lambda x, g=g, b=b: fold(g * sine(x) + b)))
    return out


def bank_glass():
    out = []
    for k in range(FRAMES):
        a = 0.25 / n ** 1.2
        a[0] = 1.0
        base = k + 2
        for j, c in enumerate((base, 2 * base + 1, 3 * base + 3, 5 * base + 2)):
            if c <= H: a[c - 1] += 0.7 / (j + 1)
        out.append(additive(a))
    return out


def render(spec, keep):
    """One cycle of LEN points from the harmonics up to keep, the top quarter faded out (a softer edge between levels)."""
    w = np.ones(H)
    lo = int(keep * 0.75)
    for h in range(1, H + 1):
        if h > keep: w[h - 1] = 0
        elif h > lo: w[h - 1] = 0.5 + 0.5 * np.cos(np.pi * (h - lo) / (keep - lo + 1))
    full = np.zeros(LEN // 2 + 1, dtype=complex)
    m = min(H, LEN // 2 - 1)
    full[1:m + 1] = (spec * w)[:m]
    return np.fft.irfft(full * (LEN / 2), LEN)


def main():
    makers = [bank_basic, bank_vowel, bank_reso, bank_organ, bank_digital, bank_sync, bank_fold, bank_glass]
    banks = [mk() for mk in makers]
    assert all(len(b) == FRAMES for b in banks)
    # every frame to the same RMS (its full band), held under full scale at every level
    target = 0.42
    data = []   # [bank][level][frame][LEN+1]
    for b in banks:
        gains = []
        for spec in b:
            full = render(spec, LEVELS[0])
            g = target / np.sqrt(np.mean(full ** 2))
            peak = max(np.max(np.abs(render(spec, L))) for L in LEVELS)
            gains.append(min(g, 0.97 / peak))
        lv = []
        for L in LEVELS:
            fr = []
            for spec, g in zip(b, gains):
                y = render(spec, L) * g
                v = [int(round(s)) for s in np.clip(y * 32767, -32767, 32767)]
                fr.append(v + [v[0]])
            lv.append(fr)
        data.append(lv)
    steps = [int(round(f / RATE * 2 ** 32)) for f in TOP]
    out = ["// Written by tools/gen_wavetables.py; do not edit by hand.", "#pragma once", "namespace df {",
           f"enum {{ WT_BANKS = {len(BANKS)}, WT_FRAMES = {FRAMES}, WT_LEVELS = {len(LEVELS)}, WT_LEN = {LEN}, "
           f"WT_ROW = {LEN + 1} }};",
           "// the banks: " + ", ".join(BANKS),
           f"// a step at or above kWtTop[i] reads level i + 1 (fewer harmonics): {', '.join('%d Hz' % f for f in TOP)}",
           f"const unsigned kWtTop[{len(steps)}] = {{{', '.join(str(s) for s in steps)}}};",
           "const short kWt[WT_BANKS][WT_LEVELS][WT_FRAMES][WT_ROW] = {"]
    for bi, lv in enumerate(data):
        out.append(f"  {{ // {BANKS[bi]}")
        for fr in lv:
            out.append("    {")
            for v in fr:
                out.append("      {" + ",".join(str(s) for s in v) + "},")
            out.append("    },")
        out.append("  },")
    out.append("};")
    out.append("}  // namespace df")
    print("\n".join(out))


main()
