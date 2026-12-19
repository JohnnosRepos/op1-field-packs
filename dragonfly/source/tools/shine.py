#!/usr/bin/env python3
"""The auto-tuner (14 Dec 2026): bench every preset (tests/bench.cpp + tools/bench.py), and for each measure a preset
misses against its kind or its famous namesake, nudge the setting that moves that measure (NUDGE below), a small step
at a time, write the nudges to tools/shine.txt (gen_presets applies them last), and bench again. A preset's settings
never move more than LIMIT from where they were made, and the unit's budget (two heavy extras) is kept.
Run from the source folder: python3 tools/shine.py [rounds] (default 6). Then even the levels again
(tools/normalise_levels.py) and check render_test.
"""
import os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SP = "tools/shine.txt"
FX = ["drive", "chorus", "delay", "reverb", "tone", "speed", "repeats", "size", "time"]
LIMIT = {"adec": 24, "fdec": 12, "asus": 30, "cut": 10, "env": 18, "aatk": 40, "fatk": 30, "vamp": 70, "vcut": 70,
         "sub": 30, "fmi": 14, "fmi2": 20, "l2rate": 60, "l2vib": 12, "l2cut": 24, "l2fade": 60, "drift": 25, "pwm": 30,
         "wide": 40, "fx.chorus": 40, "fx.reverb": 30, "fx.delay": 24, "fx.size": 30, "fx.speed": 30, "release": 16, "fx.repeats": 30}

NO_TUNE = {"string machine", "wurly", "seven tine", "seven brass", "prophecy horns"}   # set by hand (tools/shine.txt) after fx_fit had taken all its reverb   # its sample-and-hold cutoff already moves it; more movement made it clip

def gen():
    src = open("tools/gen_presets.py").read().replace('if __name__ == "__main__":\n    main()', "")
    g = {"__file__": os.path.abspath("tools/gen_presets.py")}; exec(src, g); return g

def load_shine():
    s = {}
    if os.path.exists(SP):
        for l in open(SP):
            if l.strip() and not l.startswith("#"):
                n, k, v = l.rstrip("\n").split("\t"); s.setdefault(n, {})[k] = int(v)
    return s

def save_shine(s):
    with open(SP, "w") as f:
        f.write("# the auto-tuner's nudges (tools/shine.py): preset, field (fx.<name> for dragonfly fx), value\n")
        for n in sorted(s):
            for k in sorted(s[n]): f.write("%s\t%s\t%d\n" % (n, k, s[n][k]))

def run_bench():
    open("presets.h", "w").write(subprocess.run(["python3", "tools/gen_presets.py"], capture_output=True, text=True, check=True).stdout)
    subprocess.run("c++ -std=gnu++11 -O2 -o /tmp/bench tests/bench.cpp", shell=True, check=True)
    out = subprocess.run(["/tmp/bench", "/tmp/bench_fp.txt"], capture_output=True, text=True, check=True).stdout
    open("/tmp/bench.txt", "w").write(out)
    return bench.load("/tmp/bench.txt"), bench.fingerprints("/tmp/bench_fp.txt")

def long_tails(g):
    """The ambient genre's drones, shimmers and atmospheres are made to hang on: no cap on their tails."""
    return {d["name"] for d in g["P"] if g["GENRES"][g["_GOF"][d["name"]]] == "ambient"}

def heavy(d):
    return sum(1 for on in [d["saws5"] and d["mode"] == "super", d["wide"] and d["mode"] == "super",
                            d["lmix"] and d["mode"] != "wave", d["mix3"] and d["mode"] in ("analog", "fm"),
                            d["warm"], d["fmode"] and d["poles"] >= 4] if on)

def nudges(d, f, key, way):
    """What to move for a measure that is too low (way -1) or too high (+1): [(field, step)]."""
    fm = d["mode"] == "fm"
    up = way < 0
    if key == "atk": return [("aatk", 6 if d["cat"] == "lead" else 8)] if up else [("aatk", -12), ("fatk", -12)]
    if key in ("d10", "d20"): return [("adec", 4)] + ([("fdec", 3)] if d["env"] > 12 and not fm else []) if up else [("adec", -4)]
    if key == "sus": return [("asus", 8)] + ([("fdec", 4)] if d["env"] > 0 and not fm else []) if up else [("asus", -8)]
    if key == "wrel": return [("fx.size", 8), ("fx.reverb", 5)] if up else [("fx.size", -8)]
    if key == "wet": return [("fx.reverb", 5)] + ([("fx.delay", 4)] if d["cat"] != "bass" else []) if up else [("fx.reverb", -5), ("fx.delay", -4)]
    if key == "width":
        if up:
            if d["mode"] == "super" and (d["wide"] or heavy(d) < 2): return [("wide", 15)]
            return [("fx.chorus", 10), ("fx.reverb", 3)]
        return [("fx.chorus", -8)] + ([("wide", -15)] if d["wide"] else [])
    if key == "motion":
        if not up: return [("drift", -8), ("l2cut", -6), ("pwm", -10), ("fx.speed", -8)]
        if d["cat"] in ("lead", "bass"):
            r = [("drift", 8)]
            if d["cat"] == "lead": r += [("l2rate", 55 - d["l2rate"]) if d["l2rate"] < 40 else ("l2vib", 3), ("l2fade", 50 - d["l2fade"]) if d["l2fade"] < 30 else ("l2vib", 0)]
            if d["w1"] == "sqr" and not fm: r.append(("pwm", 10))
            return r
        return [("l2rate", 25 - d["l2rate"]) if d["l2rate"] < 15 else ("l2cut", 6), ("l2cut", 6), ("drift", 8), ("fx.speed", -6)]
    # the Analog Lab targets (bench.AL)
    if key == "tail":
        if up: return [("fx.size", 8), ("fx.reverb", 4), ("release", 4)] + ([("adec", 4)] if d["cat"] in ("pluck", "keys", "bell", "arp") else [])
        return [("fx.size", -8), ("fx.reverb", -4), ("release", -4)] + ([("fx.repeats", -8)] if d["fx.delay"] else [])
    if key == "wdb":
        if up:
            if d["mode"] == "super" and (d["wide"] or heavy(d) < 2): return [("wide", 15), ("fx.chorus", 6)]
            return [("fx.chorus", 10)]
        return [("fx.chorus", -8)] + ([("wide", -15)] if d["wide"] else [])
    if key == "wlo": return [("fx.chorus", -8)] + ([("wide", -15)] if d["wide"] else [])
    if key == "al14": return ([("fmi", 4)] if fm else [("cut", 4)]) if up else ([("fmi", -4)] if fm else [("cut", -4)])
    if key == "al4k": return [] if up else ([("fmi", -3)] if fm else [("cut", -3)])
    if key == "bmove":
        if up: return [("l2rate", 20 - d["l2rate"]) if d["l2rate"] < 10 else ("l2cut", 6), ("l2cut", 6)]
        return [("l2cut", -6), ("drift", -6)]
    if key == "vdb": return [("vamp", 12)] if up else [("vamp", -10)]
    if key == "vcen": return [("vcut", 12)] if up else [("vcut", -10)]
    if key in ("drop", "cen0"):
        if not up: return [("env", -6)] if not fm else []
        if fm: return [("fmi2", 6)] if d["mix3"] else [("fmi", 4)]
        return [("env", 6)]
    if key == "cen1": return ([("fmi", 4)] if fm else [("cut", 4)]) if up else ([("fmi", -4)] if fm else [("cut", -4)])
    if key == "fund1": return ([("fmi", -4)] if fm else [("sub", 10)]) if up else ([("fmi", 4)] if fm else [("cut", 4), ("env", 6)])
    if key in ("bellish", "inh0"): return [("fmi", 5)] if fm and up else []
    return []

def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    g = gen()
    base = {}   # every preset's settings and fx before any nudge
    s0 = load_shine()
    save_shine({}); g0 = gen()
    for d in g0["P"]: base[d["name"]] = dict(d, release=g0["release_of"](d), **{"fx." + k: v for k, v in zip(FX, g0["FX_FINAL"][d["name"]])})
    save_shine(s0)
    retired = set(g0["RETIRED"])
    bench.AL_LONG = long_tails(g0)
    for r in range(rounds):
        m, fp = run_bench()
        res = bench.score(m, fp, retired)
        sc = [res[n]["score"] for n in res]
        print("round %d: mean %.1f, under 60 %d, under 80 %d" % (r, sum(sc) / len(sc), sum(x < 60 for x in sc), sum(x < 80 for x in sc)), flush=True)
        s = load_shine(); g = gen()
        P = {d["name"]: d for d in g["P"]}
        moved = 0
        only = set(os.environ["SHINE_ONLY"].split(",")) if os.environ.get("SHINE_ONLY") else None
        for n, x in res.items():
            if n in NO_TUNE or (only is not None and n not in only): continue
            d = dict(P[n], release=g["release_of"](P[n]), **{"fx." + k: v for k, v in zip(FX, g["FX_FINAL"][n])})
            seen = set()
            for _, _, key, way in x["misses"]:
                if (key, way) in seen: continue
                seen.add((key, way))
                for fld, step in nudges(d, None, key, way):
                    if step == 0: continue
                    b = base[n][fld]; lim = LIMIT.get(fld, 12)
                    v = max(0, min(100, d[fld] + step, b + lim)); v = max(v, b - lim)
                    if fld == "asus" and d["cat"] in ("pluck", "arp", "bell") and v > b: continue
                    if fld == "adec" and d["asus"] < 100 and v > 97: v = 97   # 100 holds the note: no fall at all
                    if fld == "wide" and not d["wide"] and heavy(d) >= 2: continue
                    if v != d[fld]:
                        d[fld] = v; s.setdefault(n, {})[fld] = v; moved += 1
        save_shine(s)
        if not moved: break
    m, fp = run_bench()
    res = bench.score(m, fp, retired)
    sc = [res[n]["score"] for n in res]
    print("final: mean %.1f, under 60 %d, under 80 %d" % (sum(sc) / len(sc), sum(x < 60 for x in sc), sum(x < 80 for x in sc)))

def fx_fit(rounds=8):
    """The fx may not make a preset much louder or clip (tests/fx_presets_test.cpp: x0.7..1.35, peak under 0.97): the
    flagged ones give up a sixth of their echo, room and chorus a round, and a hot drive a sixth of itself."""
    subprocess.run("c++ -std=gnu++11 -O2 -o /tmp/fxp tests/fx_presets_test.cpp", shell=True, check=True)
    for r in range(rounds):
        open("presets.h", "w").write(subprocess.run(["python3", "tools/gen_presets.py"], capture_output=True, text=True, check=True).stdout)
        subprocess.run("c++ -std=gnu++11 -O2 -o /tmp/fxp tests/fx_presets_test.cpp", shell=True, check=True)
        out = subprocess.run(["/tmp/fxp"], capture_output=True, text=True).stdout.splitlines()
        flagged = [l[4:22].strip() for l in out if re.match(r"^\s*\d+ .{18} x", l)]
        if os.environ.get("SHINE_ONLY"): flagged = [n for n in flagged if n in os.environ["SHINE_ONLY"].split(",")]
        print("fx fit round %d: %d flagged" % (r, len(flagged)), flush=True)
        if not flagged: return
        s = load_shine(); g = gen()
        for n in flagged:
            f = g["FX_FINAL"][n]
            for k in ("chorus", "delay", "reverb", "drive"):
                i = FX.index(k)
                if k == "drive" and f[i] < 30: continue
                if k != "drive" and f[i] <= 12 and k != "chorus": continue   # (14 Dec) a little room or echo stays
                v = int(f[i] * 5 / 6)
                if v != f[i]: s.setdefault(n, {})["fx." + k] = v
        save_shine(s)

if __name__ == "__main__":
    main()
    fx_fit()
