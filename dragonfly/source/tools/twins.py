#!/usr/bin/env python3
"""Fewer, better presets (14 Dec 2026, John: "sub pulse and moog sub, virtually no difference ... reduce the number of
presets to focus on getting those right"). From the benchmark's measures (tests/bench.cpp, tools/bench.py): take the
presets best score first; a preset within T dB of one already kept, of the same kind, is retired to it (its number
stays and plays that one; the knob skips it). A genre keeps at least MIN_GENRE presets. Prints the RETIRED_TWINS
table for tools/gen_presets.py.
Run from the source folder: python3 tools/twins.py /tmp/bench.txt /tmp/bench_fp.txt [T]
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench

MIN_GENRE = 4
# the well-regarded sounds the genres are built around: never retired, and the first kept, so a twin retires to them
KEEP = ["seven ep", "seven bass", "seven brass", "seven organ", "seven marimba", "seven bell", "seven clav", "tine piano",
        "acid line", "one o one", "hoover", "supersaw", "sweet dreamer", "sync lead", "prophecy sync", "brass section",
        "analog strings", "jove strings", "mini lead", "mini bass", "moog sub", "reese drift", "jungle reese", "dx bass",
        "eurodance lead", "string machine", "harpsichord", "clav", "wurly", "vibes", "tubular", "music box", "kalimba",
        "pizzicato", "farfisa", "pipe organ", "nineties organ", "orch hit", "fat mini", "june pad", "june strings",
        "obie brass", "obie jump", "jove brass", "prophecy brass", "two six zap", "vector pad", "vector seq", "hyper saw",
        "berlin school", "trance arp", "italo arp", "goa arp", "chorus pwm pad", "cinema brass", "breathy flute"]

def main():
    m = bench.load(sys.argv[1]); fp = bench.fingerprints(sys.argv[2]); T = float(sys.argv[3]) if len(sys.argv) > 3 else 4.0
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen_presets.py")).read().replace('if __name__ == "__main__":\n    main()', "")
    g = {"__file__": os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen_presets.py")}; exec(src, g)
    old = set(g["RETIRED"]) - set(g.get("RETIRED_TWINS", {}))   # (the table is made again from scratch)
    genre = {d["name"]: g["GENRES"][g["_GOF"][d["name"]]] for d in g["P"]}
    r = bench.score(m, fp, old)
    kept, out = [], {}
    count = {}
    for n in r: count[genre[n]] = count.get(genre[n], 0) + 1
    for n in sorted(r, key=lambda n: (n not in KEEP, -r[n]["score"], n)):
        near = sorted((bench.fp_dist(fp[n], fp[k]), k) for k in kept if m[k]["cat"] == m[n]["cat"])
        if n not in KEEP and near and near[0][0] < T and count[genre[n]] > MIN_GENRE:
            out[n] = near[0][1]; count[genre[n]] -= 1
        else: kept.append(n)
    print("# %d kept, %d retired (T %.1f dB)" % (len(kept), len(out), T), file=sys.stderr)
    for gname in g["GENRES"]: print("#  %-11s %d" % (gname, count.get(gname, 0)), file=sys.stderr)
    print("RETIRED_TWINS = {")
    for n in sorted(out, key=lambda n: (genre[n], n)):
        print('    "%s": "%s",   # %.1f dB apart; scores %d / %d' % (n, out[n], bench.fp_dist(fp[n], fp[out[n]]), r[n]["score"], r[out[n]]["score"]))
    print("}")

if __name__ == "__main__":
    main()
