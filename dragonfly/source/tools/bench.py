#!/usr/bin/env python3
"""The preset benchmark (14 Dec 2026, John: "measure them up against what are considered great and useful sounds").

tests/bench.cpp plays every preset (a held note dry and through its own dragonfly fx, and a soft and a hard note) and
measures it; this scores each one against
  1. what a good sound of its kind measures like (KIND below: a pluck falls and darkens, a pad swells, moves and is wide,
     keys answer the touch, a bass keeps its fundamental and stays narrow ...), and
  2. where its name says what it is, the famous sound it is named after (FAMOUS below: the DX7's E.PIANO 1, the
     Prophet-5's sync lead, the OB-Xa's Jump brass, the Juno's chorus pad ...), from public descriptions of those
     sounds (how they are played and heard, not anyone's patch data), and
  3. how far it is from its nearest neighbour (a spectrum at three moments plus its loudness contour): near twins lose
     points, as two presets that sound alike waste a place on the knob.
Score 100 is a preset that meets every range and has no twin. Retired presets are left out.

Run from the source folder:
  c++ -std=gnu++11 -O2 -o /tmp/bench tests/bench.cpp && /tmp/bench /tmp/bench_fp.txt > /tmp/bench.txt
  python3 tools/bench.py /tmp/bench.txt /tmp/bench_fp.txt [--md report.md]

Measures (tests/bench.cpp): atk seconds to within 6 dB of the peak (a beating unison swings about 3); d10/d20 seconds from the peak to 10/20 dB down
while held (about 1.4 = never); sus dB at 1.4 s against the peak; rel/wrel seconds to ring out 40 dB after key-up,
dry / with fx; cen0/1/2 brightness (amplitude centroid in harmonics) at the strike, 0.3 s and 1.2 s; inh0 share of the
strike's sound off the harmonics (bells, metal); fund1 share in the fundamental at 0.3 s; motion how much the spectrum
moves while held (dB a frame); width side/mid with fx; wet how much the fx add; vdb/vcen loudness (dB) and
brightness (ratio) between a soft and a hard key; peak.
"""
import math, re, sys

# (low, high) per measure; None = no bound. w = weight (1 default).
KIND = {
    "bass":  dict(atk=(None, .012), fund1=(.18, None), width=(None, .22), rel=(None, .35), cen1=(1.3, 9)),
    "lead":  dict(atk=(None, .08), sus=(-12, None), cen1=(1.8, 12), motion=(.25, None), width=(.08, None), wet=(.12, None)),
    "pluck": dict(atk=(None, .008), d20=(.1, 1.0), drop=(1.25, None), sus=(None, -18), wet=(.15, None), width=(.1, None)),
    "arp":   dict(atk=(None, .006), d20=(.05, .6), rel=(None, .3), drop=(1.15, None), wet=(.1, None)),
    "pad":   dict(atk=(.08, 2.5), sus=(-14, None), motion=(.5, None), width=(.3, None), wrel=(1.2, None), wet=(.3, None)),
    "keys":  dict(atk=(None, .015), d20=(.25, None), drop=(1.15, None), vdb=(4.5, None), vcen=(1.12, None), width=(.08, None)),
    "bell":  dict(atk=(None, .012), d20=(.6, None), bellish=(1, None), wrel=(1.0, None), width=(.15, None)),
    "fx":    dict(motion=(.8, None), width=(.25, None), wet=(.25, None)),
}

# The famous sounds: (pattern on the preset's name, what it is after, ranges). The first match wins.
FAMOUS = [
    # ---- real instruments (John, 14 Dec: a preset named after an instrument must sound like it). Ranges from how the
    # instrument behaves at middle C: its attack, how long it rings, how bright and how its brightness falls, how
    # strong its fundamental is, whether it answers the touch.
    (r"harpsichord", "harpsichord: a quill plucks the string near its end: an instant, very bright, nasal jangle with a "
     "weak fundamental, ringing a second or more and staying bright; no touch at all (every key the same), no swell",
     dict(atk=(None, .004), d20=(.8, None), cen0=(6.5, None), cen1=(4.5, None), fund1=(None, .4), vdb=(None, 3), skip=("vdb", "vcen", "drop"))),
    (r"clav", "clavinet (and DX7 CLAV): a hammered string, damped: a hard, very bright, nasal snap, a thin fundamental, "
     "brighter the harder it is hit", dict(atk=(None, .004), cen0=(6, None), d20=(.25, None), fund1=(None, .55), vcen=(1.25, None), skip=("drop",))),
    (r"marimba", "marimba (and DX7 MARIMBA): a soft mallet on a wooden bar over a tube: a woody knock, then nearly a "
     "pure tone (the bar's 4th and 10th partials die fast), gone in about half a second",
     dict(atk=(None, .004), d20=(.3, .9), cen0=(2.4, 7), cen1=(.9, 2.2), fund1=(.75, None), sus=(None, -30), skip=("bellish",))),
    (r"mallet|xylo", "xylophone: a hard mallet on a bare bar: bright, dry, short", dict(atk=(None, .004), d20=(.15, .6), cen0=(3, None), skip=("bellish", "d20"))),
    (r"vibes", "vibraphone: metal bars, soft mallets, a pure ringing tone for seconds, the motor's shimmer",
     dict(atk=(None, .006), d20=(1.3, None), fund1=(.8, None), wrel=(1.5, None))),
    (r"^seven ep$|tine piano|^velo keys|ep eighty|velvet keys|synth piano", "Rhodes / DX7 E.PIANO 1 (Twin Peaks, "
     "Whitney): a bright tine 'ding' over a round, strong fundamental ringing 1-3 s; soft keys dull, hard keys bark or "
     "bell; chorused", dict(atk=(None, .006), d20=(1.0, None), cen0=(2.6, 9), drop=(1.3, None), fund1=(.55, None), vdb=(7, None), vcen=(1.3, None), width=(.12, None))),
    (r"^seven tine", "DX7 tine/bell piano (E.PIANO 1 with the tine up)", dict(atk=(None, .006), d20=(.8, None), cen0=(4, 12), drop=(1.5, None), vcen=(1.3, None))),
    (r"wurly", "Wurlitzer: a struck reed: reedy and warm, barking when hit hard, ringing about a second",
     dict(atk=(None, .006), d20=(.7, None), cen0=(2.4, None), vdb=(7, None), vcen=(1.3, None))),
    (r"pipe organ", "pipe organ: the pipes speak in 30-150 ms, a steady full tone, a short room-like release",
     dict(atk=(.01, .15), sus=(-2, None), cen1=(2.2, None), motion=(None, .9), skip=("d20", "drop", "vdb", "vcen", "atk"))),
    (r"organ", "drawbar/combo organs and DX7 E.ORGAN: instant, flat, a steady bright stack of harmonics, a key click, "
     "a rotary or chorus shimmer, stops dead", dict(atk=(None, .012), sus=(-2, None), cen1=(2.5, 8), fund1=(None, .7),
     motion=(None, .9), rel=(None, .2), width=(.15, None), skip=("d20", "drop", "vdb", "vcen"))),
    (r"harp", "harp (and DX7 HARP): a finger-plucked string: soft and round, a strong fundamental, ringing a second or more",
     dict(atk=(None, .006), d20=(.8, None), cen0=(1.8, 6), fund1=(.6, None))),
    (r"pizzicato", "pizzicato strings: a short, soft, warm pluck of a bowed section", dict(atk=(None, .006), d20=(.12, .5), fund1=(.5, None))),
    (r"tubular|tub bell", "tubular bells (and DX7 TUB BELLS): a struck metal tube, strongly inharmonic, ringing for seconds",
     dict(atk=(None, .006), inh0=(.15, None), d20=(1.3, None), wrel=(2, None))),
    (r"music box|kalimba|glock|celest", "music box, kalimba, glockenspiel: a small tine or bar: bright, clear, ringing "
     "most of a second or more", dict(atk=(None, .006), d20=(.6, None), cen0=(2, None), wrel=(1.0, None), skip=("bellish",))),
    (r"bell|chime|gamelan", "bells and chimes (DX7 bells, gamelan): struck metal: inharmonic or glassy, a long ring",
     dict(atk=(None, .008), d20=(.8, None), bellish=(1, None), wrel=(1.5, None))),
    (r"brass|horns", "brass (Prophet-5, OB-Xa Jump, Jupiter-8, CS-80, DX7 BRASS 1): a lip buzz that speaks in 20-100 ms "
     "as it brightens, then a bright held tone; harder notes brighter", dict(atk=(.01, .12), sus=(-5, None), cen1=(2.5, None), vcen=(1.15, None), width=(.12, None))),
    (r"strings|string machine|stringer", "string sections (Solina, Jupiter, OB strings): a bow that takes 0.1-0.7 s, a "
     "held, wide ensemble with vibrato", dict(atk=(.08, .7), sus=(-4, None), width=(.35, None), motion=(.5, None), wrel=(1.2, None))),
    (r"flute", "flute (DX7 FLUTE 1, Mellotron flute): a breath that speaks in 30-150 ms, a nearly pure, round tone, a little air",
     dict(atk=(.02, .15), fund1=(.6, None), cen1=(1.0, 2.4))),
    (r"choir|vox", "choirs (PPG Choir, M1 Universe, Vox Humana): voices that swell in, vowel colours, moving and wide",
     dict(atk=(.08, .6), motion=(.6, None), width=(.3, None))),
    (r"orch hit", "orchestra hit (Fairlight ORCH5, DX7 SYN-ORCH): a huge, bright, short tutti", dict(atk=(None, .01), cen0=(3, None), d20=(.15, 1.2))),
    # ---- famous synth sounds
    (r"^seven bass|lately|dx bass|fm bass", "DX7 BASS 1 (Take On Me, What's Love) / TX81Z LatelyBass (Vogue): a slap of "
     "bright FM at the hit that closes quickly to a round, solid note", dict(atk=(None, .006), drop=(1.3, None), cen0=(3, None), fund1=(.2, None), vcen=(1.15, None))),
    (r"sync", "Prophet-5 SYNC (The Cars, Let's Go): a nasal, tearing lead, bright and moving", dict(cen1=(3.5, None), motion=(.4, None), sus=(-10, None))),
    (r"supersaw|hyper saw|anthem saw|uplift|eurodance", "JP-8000 Super Saw: seven detuned saws, very wide, bright and shimmering",
     dict(width=(.4, None), cen1=(2.3, None), motion=(.5, None))),
    (r"hoover", "Alpha Juno 'What The' (the Hoover): a huge, buzzing, pitch-swooping, chorused blast", dict(width=(.35, None), motion=(.8, None), cen1=(2.5, None))),
    (r"acid", "TB-303 acid line: a squelching resonant pluck, bright at the hit and closing fast", dict(atk=(None, .006), cen0=(3.0, None), drop=(1.2, None))),
    (r"reese", "the Reese bass (jungle): two saws beating against each other, a slowly moving growl", dict(motion=(.6, None), fund1=(.12, None))),
    (r"(^| )sub|moog sub|warm sub", "Minimoog / 808-style sub bass: nearly all fundamental, round and solid", dict(fund1=(.45, None), cen1=(None, 2.6), width=(None, .15))),
    (r"^mini lead|^mini whistle|lucky", "Minimoog lead (Lucky Man): three oscillators into a warm ladder, delayed vibrato, a glide",
     dict(motion=(.3, None), sus=(-6, None), cen1=(2, 8))),
    (r"^mini (bass|funk|thump)|^fat mini|three osc", "Minimoog bass (Flash Light, funk): fat, warm, a filter pluck at the front, solid low end",
     dict(atk=(None, .01), fund1=(.18, None), drop=(1.1, None))),
    (r"pwm pad|june pad|juno|^june", "Juno-60/106 chorus pad and strings (Juno chorus I/II): one pulse wave thickened by the "
     "famous chorus, wide and warm", dict(width=(.3, None), motion=(.4, None))),
    (r"^jove|jupiter", "Jupiter-8 (Rio arp, Jupiter brass and strings, sync): big, polished, detuned, wide", dict(width=(.15, None), motion=(.3, None))),
    (r"^obie|oberheim", "OB-X/OB-Xa/SEM (Jump, 1999 stabs): a brassy, open two-pole sound, thick with detune", dict(cen1=(2.2, None), motion=(.3, None), width=(.15, None))),
    (r"^prophecy", "Prophet-5 (Sync, Prophet brass and strings, poly-mod): warm, snappy envelopes, cross-mod bite", dict(motion=(.25, None))),
    (r"^vector", "Wavestation (Ski Jam, Pharaoh's Journey, Glass pads): wave sequences and vector mixes that keep moving",
     dict(motion=(.9, None), width=(.25, None))),
    (r"^two six", "ARP 2600 (R2-D2, the Who's Baba O'Riley chirps): a patchable mono, zaps, ring mod, noise", dict(motion=(.4, None))),
    # (14 Dec 2026) five more classic synths, their genres' character
    (r"^cs ", "Yamaha CS-80 (Blade Runner brass, ribbon leads): two lines of saw and pulse through 12 dB filters, slow "
     "swells, touch-opened brightness, moving and big", dict(motion=(.25, None))),
    (r"^ms ", "Korg MS-20: screaming resonant high- and low-pass filters, driven, raw and nearly mono", dict(width=(None, .2))),
    (r"^sh ", "Roland SH-101: one oscillator with sub and PWM into a 4-pole filter, mono, bouncy, dry", dict(width=(None, .15))),
    (r"^cz ", "Casio CZ (phase distortion): crisp, unfiltered digital tones swept by their DCW envelopes", dict(atk=(None, .2))),
    (r"^six (?!bass)", "Korg Polysix: one oscillator a voice and the rich Ensemble chorus on nearly everything", dict(width=(.25, None))),
    (r"^pump|ducked|future chord|trance gate|filter pump", "sidechain pumping (French house, EDM, future bass): the sound "
     "ducks on every beat as the kick would push it down, and swells back", dict(motion=(.3, None))),
    (r"vowel|robot", "PPG Choir / vocoder voices: a vowel-like, moving voice", dict(motion=(.6, None), width=(.25, None))),
    (r"wobble|wob", "the dubstep wobble: a filter swept in time, growling and wide", dict(motion=(1.0, None))),
]
INSTRUMENTS = 20   # the first twenty entries are real instruments

# 4. The Analog Lab targets (14 Dec 2026, John: "build presets based on analog lab"): what 11,110 factory sounds of
# Arturia's Analog Lab measure like by category (/mnt/project-files/analog-lab/analog-lab-sound-analysis.md; their
# measured character only, nothing of their patches or audio). The medians, as ranges a good sound sits in:
#   a warm, rolled-off top (1-4 kHz some 10-14 dB under the whole, little above 4 kHz); width that grows with pitch
#   over a mono low end; slow, gentle movement (about a third of an octave of brightness); tails of 1.2-1.5 s on keys,
#   plucks, leads and arps, 2-3 s on pads, dry basses; pads swelling 0.2-1.3 s, strings about 0.4 s, leads softened
#   40-50 ms, keys, plucks and basses instant.
# (Their numbers come from played phrases in a mid register, ours from one C4 note (basses C1-C3), so the 1-4 kHz
# share has room below the median: a held C4 is darker than a phrase across the keyboard.)
AL = {
    "pad":     dict(atk=(.15, 1.5), al14=(-24, -8), al4k=(None, -30), wdb=(-8, None), tail=(1.6, 4.0), bmove=(.12, .8), spread=(0, None)),
    "strings": dict(atk=(.12, .8), al14=(-22, -6), al4k=(None, -28), wdb=(-9, None), tail=(1.0, 2.6), bmove=(.1, .8), spread=(0, None)),
    "keys":    dict(atk=(None, .012), al14=(-21, -9), al4k=(None, -28), wdb=(-11.5, None), tail=(.9, 2.2), bmove=(None, .8), spread=(0, None)),
    "pluck":   dict(atk=(None, .012), al14=(-21, -9), al4k=(None, -28), wdb=(-11.5, None), tail=(.9, 2.2), bmove=(None, .8), spread=(0, None)),
    "bell":    dict(atk=(None, .012), al14=(-21, -6), al4k=(None, -26), wdb=(-11.5, None), tail=(1.2, 4.0), bmove=(None, 1.0), spread=(0, None)),
    "arp":     dict(atk=(None, .012), al14=(-20, -5), al4k=(None, -26), wdb=(-12.5, None), tail=(.9, 2.2), bmove=(None, 1.0), spread=(0, None)),
    "lead":    dict(atk=(.012, .1), al14=(-19, -6), al4k=(None, -27), wdb=(-13.5, None), tail=(.8, 2.0), bmove=(.1, .9), spread=(0, None)),
    "bass":    dict(atk=(None, .012), al14=(None, -14), wdb=(None, -12), wlo=(None, -16), tail=(None, .6), bmove=(None, .9)),
}
AL_LONG = set()   # presets whose tails may run past the cap (the ambient genre: main() and shine.py fill it)
AL_KIND = {"pad": "pad", "keys": "keys", "pluck": "pluck", "bell": "bell", "arp": "arp", "lead": "lead", "bass": "bass"}

def al_group(name, kind):
    if kind in ("pad", "lead", "keys") and re.search(r"string|brass|horn|choir|vox|stringer", name): return "strings"
    return AL_KIND.get(kind)

def dist(x, lo, hi, key):
    """How far x is outside (lo, hi), in the measure's own steps."""
    if x is None: return 0
    if key in ("sus", "vdb"): step = 6.0; f = lambda a, b: (b - a) / step
    elif key in ("width", "wet", "fund1", "inh0", "inh1"): step = .15; f = lambda a, b: (b - a) / step
    elif key == "motion": step = .4; f = lambda a, b: (b - a) / step
    elif key in ("al14", "al4k", "wdb", "wlo", "spread"): step = 4.0; f = lambda a, b: (b - a) / step
    elif key == "bmove": step = .25; f = lambda a, b: (b - a) / step
    elif key == "bellish": f = lambda a, b: (b - a)
    else: f = lambda a, b: math.log2(max(b, 1e-4) / max(a, 1e-4))   # times and ratios: octaves
    if lo is not None and x < lo: return f(x, lo)
    if hi is not None and x > hi: return f(hi, x)
    return 0.0

def load(path):
    rows = [l.rstrip("\n").split("\t") for l in open(path)]
    head = rows[0]; out = {}
    for r in rows[1:]:
        d = {k: (r[i] if k == "name" else float(r[i])) for i, k in enumerate(head)}
        d["drop"] = d["cen0"] / d["cen1"] if d["cen1"] > 0 else 3.0     # how much darker it gets after the strike
        if "whi" in d: d["spread"] = d["whi"] - d["wlo"]   # wider up high than down low
        d["bellish"] = (1 if d["inh0"] >= .1 or d["cen0"] >= 4 else d["inh0"] / .1)   # metal or glassy brightness at the hit
        out[d["name"]] = d
    return out

def fingerprints(path):
    fp = {}
    for l in open(path):
        r = l.rstrip("\n").split("\t"); fp[r[0]] = [float(x) for x in r[1:]]
    return fp

def fp_dist(a, b):   # rms dB difference: the three spectra (72 bands), the contour (40 steps) counted double
    s = sum((x - y) ** 2 for x, y in zip(a[:72], b[:72])) / 72 + 2 * sum((x - y) ** 2 for x, y in zip(a[72:], b[72:])) / 40
    return math.sqrt(s / 3)

AL_WEIGHT = .7   # an Analog Lab miss counts a little under a kind's miss
CATS = ["bass", "lead", "pluck", "arp", "pad", "keys", "bell", "fx"]

def score(m, fp, skip=()):
    names = [n for n in m if n not in skip]
    res = {}
    for n in names:
        d = m[n]; kind = CATS[int(d["cat"])]
        misses = []
        gone = d["cen1"] == 0   # rung out by 0.3 s: nothing to say about its colour then
        for k, (lo, hi) in KIND[kind].items():
            if gone and k in ("cen1", "fund1"): continue
            x = dist(d[k], lo, hi, k)
            if x > 0: misses.append((min(x, 3), "%s %s" % (kind, k), k, -1 if d[k] < (lo if lo is not None else -1e9) else 1))
        fam = None
        inst = False
        for fi, (pat, what, rng) in enumerate(FAMOUS):
            if re.search(pat, n):
                fam = what; inst = fi < INSTRUMENTS
                skip_ = rng.get("skip", ())
                misses = [x for x in misses if x[1].split()[1] not in skip_]
                for k, lh in rng.items():
                    if k == "skip" or (gone and k in ("cen1", "fund1")): continue
                    lo, hi = lh
                    x = dist(d[k], lo, hi, k)
                    if x > 0: misses.append((min(x, 3) * (3 if inst else 1.5), ("instrument " if inst else "famous ") + k, k, -1 if d[k] < (lo if lo is not None else -1e9) else 1))
                break
        alg = al_group(n, kind) if "tail" in d else None
        al = []
        if alg:
            for k, (lo, hi) in AL[alg].items():
                if (k, alg) in (("atk", "pad"), ("atk", "strings")) and inst: continue
                if k == "tail" and n in AL_LONG: hi = None
                # (14 Dec) the MS-20 and SH-101 are near mono and dry (MS-20 V's sounds measure 15-23 dB of side under
                # the mid): Analog Lab's overall width medians don't hold for their genres
                if k in ("wdb", "wlo", "spread") and re.match(r"(ms|sh) ", n): continue
                x = dist(d[k], lo, hi, k)
                if x > 0: al.append((min(x, 2) * AL_WEIGHT, "analog lab %s" % k, k, -1 if d[k] < (lo if lo is not None else -1e9) else 1))
        misses += al
        near, nd = None, 1e9
        for o in names:
            if o == n: continue
            x = fp_dist(fp[n], fp[o])
            if x < nd: nd, near = x, o
        twin = max(0.0, (4.0 - nd) / 4.0) * 25    # under 4 dB apart on average: up to 25 points off
        s = 100 - 12 * sum(m_[0] for m_ in misses) - twin
        als = 100 - 12 * sum(m_[0] for m_ in al) / AL_WEIGHT
        res[n] = dict(score=max(0, round(s)), al=max(0, round(als)), alg=alg, misses=misses, near=near, nd=nd, fam=fam, kind=kind, inst=inst)
    return res

def main():
    a = sys.argv[1:]
    md = None
    if "--md" in a: i = a.index("--md"); md = a[i + 1]; del a[i:i + 2]
    m = load(a[0]); fp = fingerprints(a[1])
    skip = set()
    try:
        import importlib.util, os
        src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen_presets.py")).read().replace('if __name__ == "__main__":\n    main()', "")
        g = {"__file__": os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen_presets.py")}; exec(src, g); skip = set(g["RETIRED"])
        global AL_LONG; AL_LONG = {d["name"] for d in g["P"] if g["GENRES"][g["_GOF"][d["name"]]] == "ambient"}
    except Exception as e: print("(retired list not read: %s)" % e, file=sys.stderr)
    r = score(m, fp, skip)
    order = sorted(r, key=lambda n: r[n]["score"])
    lines = ["| score | analog lab | preset | kind | misses | nearest (dB apart) |", "|---|---|---|---|---|---|"]
    for n in order:
        x = r[n]
        mi = ", ".join(sorted(set(m_[1] for m_ in x["misses"]))) or "-"
        lines.append("| %d | %d | %s | %s | %s | %s (%.1f) |" % (x["score"], x["al"], n, x["kind"], mi, x["near"], x["nd"]))
    sc = [r[n]["score"] for n in r]
    al_ = [r[n]["al"] for n in r]
    summary = "analog lab mean %.1f, under 70: %d; " % (sum(al_) / len(al_), sum(a_ < 70 for a_ in al_)) + "presets %d, mean score %.1f, under 60: %d, under 80: %d, twins under 3 dB: %d" % (
        len(sc), sum(sc) / len(sc), sum(s < 60 for s in sc), sum(s < 80 for s in sc), sum(r[n]["nd"] < 3 for n in r))
    print(summary)
    if md: open(md, "w").write(summary + "\n\n" + "\n".join(lines) + "\n")
    else: print("\n".join(lines))

if __name__ == "__main__":
    main()
