"""Check the pack's browser sounds against the unit's ranges for a synth sound (docs/level-9.md, "adsr").

(19 Dec 2026, John: the duo's browser sounds loaded a stock synth) the unit refuses a sound with any value out of
range and keeps the sound before, so every bundled sound is held to these before a build. Run from mine/dragonfly:
    python3 -I tools/sound_check.py
"""
import json, os, sys

ADSR = [(64, 16320), (64, 16320), (0, 32767), (64, 16320), (2048, 14336), (64, 16448), (2048, 18432), (3276, 32767)]
NAMES = ["attack", "decay", "sustain", "release", "play mode", "portamento", "bend range", "volume"]

here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
recipe = json.load(open(os.path.join(here, "recipe.json")))
bad = 0
for ask in recipe["card"]["asks"]:
    for s in ask.get("sounds", []):
        d = json.load(open(os.path.join(here, s["file"])))
        for i, (lo, hi) in enumerate(ADSR):
            v = d["adsr"][i]
            if not lo <= v <= hi:
                print(f"{s['file']}: adsr {NAMES[i]} {v} outside {lo}..{hi}"); bad += 1
        for i, v in enumerate(d["knobs"]):
            if not 0 <= v <= 32767:
                print(f"{s['file']}: knob {i + 1} {v} outside 0..32767"); bad += 1
        if d.get("op1f_engine") != ask["name"] or d.get("type") != "dsynth":
            print(f"{s['file']}: engine {d.get('op1f_engine')!r}, type {d.get('type')!r}"); bad += 1
print(f"sound_check: {'ok' if not bad else 'FAILED'} ({bad})")
sys.exit(1 if bad else 0)
