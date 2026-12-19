#!/usr/bin/env python3
"""Writes presets.h for Dragonfly from the list below. Names only hint at the instruments and artists they nod to.
Run from the source folder: python3 tools/gen_presets.py > presets.h

Fields (see synth.h, struct Preset): every field not given takes DEFAULT's value.
  cut is the cutoff as a MIDI note number (60 middle C ~262 Hz, 84 ~1 kHz, 96 ~2.1 kHz, 108 ~4.2 kHz, 120 ~8.4 kHz).
  env is the filter envelope's reach in semitones. fdec/adec: 0..100 = 3 ms..6 s (40 ~65 ms, 50 ~0.13 s, 60 ~0.3 s,
  70 ~0.6 s, 80 ~1.3 s). wrate: 0 bar, 1 half, 2 quarter, 3 quarter triplet, 4 eighth, 5 eighth triplet, 6 sixteenth.
  fmr: 0 x0.5, 1 x1, 2 x2, 3 x3, 4 x3.5, 5 x4, 6 x5, 7 x7, 8 x14, 9 x1.41, 10 x9, 11 x11.
  mode ring: osc 1 plus osc 1 times osc 2 (mix2 is the ring's share). penv: the pitch at the note's start, semitones,
  falling with the filter envelope. sh: a random cutoff each note (sample and hold). fold: the wavefolder.
"""

FIELDS = ["group", "cat", "mode", "w1", "w2", "semi2", "det2", "mix2", "sub", "noise", "pw", "pwm", "cut", "res", "env",
          "fdec", "key", "poles", "drive", "adec", "asus", "wob", "wrate", "fmr", "fmi", "split", "sweep",
          "accent", "level", "penv", "sh", "fold", "lb", "lmix", "lpos", "lsemi", "drift",
          "fatk", "aatk", "fmode", "warm", "vamp", "vcut", "wide", "saws5", "l2rate", "l2vib", "l2cut", "l2fade",
          "w3", "semi3", "det3", "mix3", "mk", "oct", "fmr2", "fmi2", "ftk", "pump"]
DEFAULT = dict(group="classic", cat=None, mode="analog", w1="saw", w2="saw", semi2=0, det2=0, mix2=0, sub=0, noise=0, pw=50,
               pwm=0, cut=80, res=20, env=36, fdec=45, key=50, poles=4, drive=0, adec=60, asus=40, wob=0, wrate=4,
               fmr=1, fmi=0, colour="detune", split=40, sweep=20, accent=40, level=60, penv=0, sh=0, fold=0, lb="basic", lmix=0, lpos=40, lsemi=0, drift=None,
               fatk=0, aatk=0, fmode=0, warm=0, vamp=0, vcut=0, wide=0, saws5=0, l2rate=0, l2vib=0, l2cut=0, l2fade=0,
               w3="saw", semi3=0, det3=0, mix3=0, mk=32, oct=0, fmr2=1, fmi2=0, ftk=0, pump=0)
CATS = ["bass", "lead", "pluck", "arp", "pad", "keys", "bell", "fx"]
ENUMS = {
    "lb": {"basic": "BBasic", "vowel": "BVowel", "reso": "BReso", "organ": "BOrgan", "digital": "BDigital",
           "sync": "BSync", "fold": "BFold", "glass": "BGlass"},
    "cat": {n: "C" + n.capitalize() for n in CATS},
    "group": {"classic": "GClassic", "pioneers": "GPioneer", "modern": "GModern"},
    "mode": {"analog": "MAnalog", "super": "MSuper", "fm": "MFm", "sync": "MSync", "ring": "MRing", "wave": "MWave"},
    # wave mode: w1 names a bank of the wavetables (tools/gen_wavetables.py)
    "w1": {"saw": "WSaw", "sqr": "WSqr", "tri": "WTri", "sine": "WSine", "basic": "BBasic", "vowel": "BVowel",
           "reso": "BReso", "organ": "BOrgan", "digital": "BDigital", "sync": "BSync", "fold": "BFold", "glass": "BGlass"},
    "w2": {"saw": "WSaw", "sqr": "WSqr", "tri": "WTri", "sine": "WSine"},
    "w3": {"saw": "WSaw", "sqr": "WSqr", "tri": "WTri", "sine": "WSine"},
}

P = []


def p(name, **kw):
    assert len(name) <= 15 and name == name.lower(), name
    d = dict(DEFAULT)
    for k in kw:
        assert k in d, k
    d.update(kw)
    d["name"] = name
    P.append(d)


# ---- classic: the analogue polys and monos that made arpeggios a sound
p("jove pluck", w2="saw", det2=12, mix2=45, sub=20, cut=70, res=25, env=48, fdec=38, adec=45, asus=20, drive=10,
  split=40, accent=30, level=54)
p("june bass", w1="sqr", w2="saw", mix2=20, pwm=30, sub=70, cut=62, res=20, env=30, fdec=40, key=30, adec=70, asus=60,
  colour="width", split=60, level=14)
p("one o one", w1="saw", sub=50, cut=58, res=70, env=60, fdec=35, drive=25, adec=60, asus=40, colour="width",
  split=30, accent=70, level=22)
p("acid line", w1="saw", cut=52, res=86, env=56, fdec=32, key=30, drive=45, adec=65, asus=50, colour="drive",
  split=20, accent=90, level=15)
p("fat mini", w2="saw", semi2=-12, det2=8, mix2=50, cut=64, res=30, env=40, fdec=45, drive=40, adec=75, asus=70,
  split=50, level=19)
p("prophecy sync", mode="sync", semi2=12, det2=24, mix2=0, cut=104, res=15, env=20, fdec=45, adec=60, asus=50,
  colour="sync", drive=15, level=29)
p("obie brass", w2="saw", det2=15, mix2=50, cut=66, res=10, env=40, fdec=50, poles=2, adec=65, asus=55, drive=20,
  split=30, level=32)
p("poly glass", w1="sqr", w2="saw", mix2=40, pw=30, pwm=40, cut=88, res=20, env=24, fdec=55, adec=70, asus=30,
  colour="width", level=35)
p("chorus pluck", w1="sqr", pw=40, pwm=50, cut=76, res=30, env=36, fdec=36, adec=40, asus=10, colour="width",
  level=58)
p("cs dream", w2="saw", det2=20, mix2=50, cut=78, res=15, env=18, fdec=70, adec=85, asus=70, poles=2, sweep=30,
  level=25)
p("stringer", w1="sqr", w2="saw", semi2=12, mix2=40, pw=45, pwm=60, cut=84, res=5, env=10, fdec=70, poles=2,
  adec=90, asus=80, colour="width", split=20, sweep=30, level=27)
p("hollow fifth", w1="sqr", w2="sqr", semi2=7, mix2=40, pw=35, cut=74, res=35, env=34, fdec=42, adec=50, asus=20,
  colour="width", level=48)

# classic, the 2600's patch-cord zaps, rings and sample-and-hold, and the Jupiter's sweeps, brass and cross-mod
p("two six zap", w1="saw", penv=24, cut=64, res=60, env=44, fdec=46, adec=40, asus=10, drive=20, accent=60,
  colour="drive", level=41)
p("sample hold", w1="sqr", sh=70, cut=82, res=65, env=10, fdec=35, adec=35, asus=0, key=80, colour="width",
  split=30, level=46)
p("ring modular", mode="ring", w1="saw", w2="sqr", semi2=7, det2=12, mix2=70, cut=100, res=20, env=20, adec=55,
  asus=0, poles=2, colour="detune", level=63)
p("patch cord bass", w1="saw", w2="sqr", semi2=-12, mix2=40, sub=40, cut=58, res=45, env=46, fdec=38, drive=30,
  adec=60, asus=40, split=50, level=24)
p("jove sweep", w2="saw", det2=18, mix2=50, cut=62, res=40, env=40, fdec=70, adec=80, asus=60, sweep=60, poles=4,
  level=23)
p("jove brass", w2="saw", det2=10, mix2=50, cut=66, res=10, env=32, fdec=55, poles=2, adec=70, asus=60, drive=10,
  level=32)
p("jove cross mod", mode="fm", fmr=2, fmi=25, cut=84, res=30, env=30, fdec=45, adec=55, asus=20, colour="fm",
  level=27)
p("jove eight sync", mode="sync", semi2=7, det2=18, mix2=30, cut=96, res=25, env=24, fdec=40, adec=50, asus=30,
  colour="sync", sub=20, level=33)

p("ms twenty", w1="saw", cut=66, res=82, env=40, fdec=42, poles=2, drive=60, adec=60, asus=40, colour="drive",
  accent=70, level=20)
p("sem swell", w1="saw", w2="sqr", det2=8, mix2=40, cut=72, res=50, env=26, fdec=60, poles=2, adec=75, asus=60,
  sweep=40, level=29)
p("pro bass", w1="sqr", w2="saw", mix2=50, sub=50, pw=40, cut=56, res=30, env=50, fdec=30, adec=45, asus=30,
  key=30, colour="width", split=60, level=28)

# ---- pioneers: the electronic pioneers' arps, by hint only
p("autobahnish", group="pioneers", w1="sqr", pw=50, cut=84, res=10, env=24, fdec=30, key=100, adec=30, asus=0,
  colour="width", split=30, accent=20, level=54)
p("radio waves", group="pioneers", w1="tri", w2="sine", semi2=12, mix2=30, cut=112, res=0, env=0, adec=35, asus=0,
  key=100, poles=2, colour="detune", level=37)
p("pocket calc", group="pioneers", w1="sqr", pw=20, cut=100, res=0, env=10, adec=42, asus=10, key=100,
  colour="width", split=20, level=65)
p("oxygenic", group="pioneers", w1="saw", w2="sqr", det2=18, mix2=40, pwm=40, cut=74, res=35, env=30, fdec=60,
  adec=70, asus=50, sweep=50, level=30)
p("equinox arp", group="pioneers", w1="sqr", pw=25, pwm=50, cut=80, res=40, env=36, fdec=40, adec=45, asus=20,
  colour="width", sweep=40, level=47)
p("mandarin seq", group="pioneers", w1="saw", sub=30, cut=60, res=55, env=50, fdec=42, adec=55, asus=30, sweep=70,
  split=50, accent=40, level=21)
p("berlin school", group="pioneers", w2="saw", semi2=-12, det2=6, mix2=50, cut=58, res=60, env=48, fdec=45,
  adec=60, asus=30, sweep=80, split=50, level=31)
p("midnight disco", group="pioneers", w1="saw", sub=40, cut=66, res=35, env=40, fdec=30, adec=45, asus=30, split=70,
  accent=30, level=25)
p("lemon magic", group="pioneers", w1="sqr", w2="tri", semi2=12, mix2=30, cut=96, res=10, env=20, fdec=30, adec=30,
  asus=10, colour="width", level=66)
p("blade brass", group="pioneers", w2="saw", det2=20, mix2=50, cut=70, res=10, env=30, fdec=60, poles=2, adec=80,
  asus=70, sweep=30, level=29)
p("trans europe", group="pioneers", w1="sqr", w2="sqr", semi2=-12, mix2=35, pw=50, cut=78, res=25, env=28, fdec=34,
  adec=40, asus=15, key=80, colour="width", split=40, level=59)

p("kosmische", group="pioneers", mode="ring", w1="tri", w2="sine", semi2=5, mix2=50, sh=40, cut=88, res=45,
  env=16, fdec=50, adec=60, asus=20, sweep=70, colour="detune", level=43)
p("home computer", group="pioneers", w1="sqr", w2="sine", semi2=12, mix2=40, pw=50, penv=5, cut=104, res=5, env=8,
  adec=34, asus=0, key=100, poles=2, colour="width", level=50)
p("sweet dreamer", group="pioneers", w1="saw", w2="sqr", semi2=12, mix2=30, sub=30, cut=70, res=40, env=36,
  fdec=40, adec=50, asus=30, split=60, level=26)
# ---- modern: trance, house, techno, synthwave and the rest
p("supersaw", group="modern", mode="super", det2=40, sub=20, cut=86, res=15, env=30, fdec=42, adec=50, asus=40,
  colour="spread", split=30, sweep=40, level=41)
p("euphoria pluck", group="modern", mode="super", det2=30, cut=70, res=20, env=50, fdec=34, adec=38, asus=0,
  colour="spread", split=30, level=44)
p("future pluck", group="modern", w1="saw", w2="sqr", semi2=12, mix2=40, cut=68, res=10, env=56, fdec=30, adec=34,
  asus=0, drive=20, level=42)
p("synthwave", group="modern", w2="saw", det2=14, mix2=50, pwm=20, cut=72, res=30, env=36, fdec=50, adec=60, asus=50,
  drive=15, sweep=30, level=31)
p("night drive", group="modern", w1="saw", sub=50, cut=60, res=30, env=44, fdec=36, adec=50, asus=40, split=60,
  level=23)
p("deep stab", group="modern", w2="saw", semi2=7, det2=8, mix2=45, sub=20, cut=74, res=25, env=30, fdec=36, adec=35,
  asus=10, level=52)
p("techno rumble", group="modern", w1="saw", sub=60, noise=10, cut=52, res=50, env=36, fdec=50, drive=60, adec=70,
  asus=50, colour="drive", split=50, level=15)
p("fm bell", group="modern", mode="fm", fmr=4, fmi=45, cut=130, res=0, env=0, adec=70, asus=0, poles=2,
  colour="fm", split=20, level=25)
p("glass keys", group="modern", mode="fm", fmr=1, fmi=35, cut=120, res=0, env=10, fdec=60, adec=75, asus=10,
  poles=2, colour="fm", level=22)
p("wood mallet", group="modern", mode="fm", fmr=5, fmi=30, cut=110, res=0, env=10, fdec=40, adec=45, asus=0,
  poles=2, colour="fm", level=36)
p("chip square", group="modern", w1="sqr", pw=25, cut=140, res=0, env=0, adec=40, asus=60, poles=2, colour="width",
  split=0, accent=0, level=32)
p("chip twelve", group="modern", w1="sqr", pw=12, cut=140, res=0, env=0, adec=30, asus=40, poles=2, colour="width",
  split=0, accent=0, level=63)
p("tempo wobble", group="modern", w2="saw", semi2=-12, mix2=50, sub=50, cut=56, res=55, env=0, wob=70, wrate=4,
  drive=50, adec=100, asus=100, colour="wobble", split=20, level=13)
p("sync lead", group="modern", mode="sync", semi2=19, det2=12, cut=90, res=20, env=16, drive=30, adec=70, asus=60,
  colour="sync", level=21)
p("dark minimal", group="modern", w1="sqr", pw=40, sub=30, cut=50, res=70, env=30, fdec=30, adec=40, asus=10,
  colour="width", accent=60, level=27)
p("afterglow", group="modern", mode="super", det2=20, cut=66, res=10, env=20, fdec=80, adec=90, asus=80, sweep=60,
  colour="spread", level=27)


# modern, the wavetable and morphing soft synths: folds, growls, scans and shimmer
p("serene growl", group="modern", w2="saw", semi2=-12, mix2=50, fold=60, wob=50, wrate=5, drive=40, cut=70, res=40,
  env=20, adec=100, asus=100, colour="fold", split=20, level=11)
p("serene pluck", group="modern", mode="super", det2=25, fold=30, penv=12, cut=72, res=15, env=50, fdec=30,
  adec=36, asus=0, colour="fold", level=23)
p("table scan", group="modern", w2="sine", semi2=12, mix2=40, fold=40, wob=30, wrate=1, cut=96, res=10, env=10,
  adec=70, asus=50, colour="fold", level=16)
p("reese drift", group="modern", w2="saw", det2=35, mix2=50, sub=40, drive=50, cut=58, res=30, env=20, fdec=50,
  adec=80, asus=70, split=40, level=15)
p("future bell", group="modern", mode="fm", fmr=3, fmi=40, fold=20, cut=124, res=0, env=0, adec=65, asus=0,
  poles=2, colour="fm", level=17)
p("pigment bloom", group="modern", mode="super", det2=22, w2="sine", semi2=19, mix2=20, sweep=70, wob=20, wrate=0,
  cut=70, res=20, env=24, fdec=60, adec=80, asus=60, colour="spread", level=25)
p("harmonic drift", group="modern", mode="fm", fmr=6, fmi=30, sh=30, cut=110, res=10, env=10, adec=50, asus=10,
  poles=2, colour="fm", level=31)
p("morph keys", group="modern", mode="fm", fmr=1, fmi=50, fold=15, cut=104, res=5, env=16, fdec=50, adec=60,
  asus=20, poles=2, colour="fold", level=17)
p("crystal shimmer", group="modern", w1="tri", w2="sine", semi2=24, mix2=40, fold=50, cut=130, res=0, env=0,
  adec=55, asus=10, poles=2, colour="fold", level=21)
p("rising zip", group="modern", w1="saw", penv=-24, cut=76, res=35, env=30, fdec=44, adec=34, asus=0, drive=20,
  level=23)
p("pump saw", group="modern", mode="super", det2=30, sub=30, wob=60, wrate=2, cut=70, res=10, env=10, adec=100,
  asus=100, colour="wobble", level=18)
p("fold bass", group="modern", w1="tri", sub=40, fold=70, cut=64, res=20, env=30, fdec=40, adec=60, asus=50,
  colour="fold", split=50, level=26)
p("digital rain", group="modern", w1="sqr", pw=20, sh=60, fold=30, cut=90, res=40, env=20, fdec=30, adec=30,
  asus=0, colour="fold", accent=60, level=19)

p("nineties organ", group="modern", mode="fm", fmr=2, fmi=35, cut=100, res=0, env=6, fdec=40, adec=100, asus=100,
  poles=2, colour="fm", split=20, level=14)
p("trap bell", group="modern", mode="fm", fmr=7, fmi=25, cut=126, res=0, env=0, adec=58, asus=0, poles=2,
  colour="fm", level=29)
p("acid fold", group="modern", w1="saw", fold=35, cut=54, res=80, env=52, fdec=34, drive=30, adec=60, asus=40,
  colour="fold", accent=90, level=19)
p("vapor arp", group="modern", mode="super", det2=18, sh=25, cut=74, res=25, env=30, fdec=45, adec=55, asus=30,
  sweep=50, colour="spread", level=42)
p("hyper pluck", group="modern", mode="super", det2=35, penv=12, drive=50, cut=80, res=20, env=44, fdec=30,
  adec=32, asus=0, colour="drive", level=32)
p("metal stab", group="modern", mode="ring", w1="saw", w2="sine", semi2=13, mix2=60, cut=96, res=30, env=30,
  fdec=34, adec=38, asus=0, colour="detune", level=59)

# ---- wave mode: a wavetable oscillator (and a second on the same bank) scanned by the envelope, a slow wander or the
# wobble. pw is the place in the bank (0..100), fmi how far the filter envelope pushes it on, pwm its wander.
p("wave two", group="pioneers", mode="wave", w1="reso", pw=22, fmi=55, cut=100, res=20, env=16, fdec=42, adec=50,
  asus=30, level=53)
p("vowel arp", group="modern", mode="wave", w1="vowel", pw=20, pwm=45, det2=8, mix2=40, cut=104, res=10, env=10,
  fdec=45, adec=55, asus=30, poles=2, level=78)
p("glass scan", group="modern", mode="wave", w1="glass", pw=15, fmi=50, semi2=12, mix2=30, cut=122, res=0, env=0,
  adec=50, asus=10, poles=2, level=60)
p("sync table", group="modern", mode="wave", w1="sync", pw=15, fmi=70, cut=100, res=20, env=20, fdec=38, drive=20,
  adec=45, asus=20, level=53)
p("fold scan bass", group="modern", mode="wave", w1="fold", pw=12, fmi=45, sub=40, cut=66, res=30, env=30, fdec=40,
  adec=60, asus=50, split=50, level=26)
p("organ table", group="modern", mode="wave", w1="organ", pw=45, det2=6, mix2=35, semi2=12, cut=118, res=0, env=0,
  adec=100, asus=100, poles=2, split=20, level=34)
p("wobble table", group="modern", mode="wave", w1="digital", pw=25, wob=60, wrate=4, sub=40, drive=40, cut=82,
  res=30, env=10, adec=100, asus=100, level=18)
p("basic scan", group="modern", mode="wave", w1="basic", pw=45, fmi=35, det2=10, mix2=50, cut=80, res=25, env=36,
  fdec=40, adec=45, asus=20, level=73)

# ---- step 4: more of every kind (the category shows on the page with the era: "pluck - classic"); level=40 until the
# test's suggestion is folded in
# bass
p("moog sub", cat="bass", w1="tri", sub=60, cut=56, res=15, env=24, fdec=40, key=20, poles=4, adec=70, asus=70, split=50, level=18)
p("rubber bass", cat="bass", w1="sqr", pw=35, pwm=25, sub=30, cut=58, res=45, env=40, fdec=34, drive=20, adec=60, asus=40, colour="width", split=50, level=32)
p("sub pulse", cat="bass", group="modern", w1="sqr", pw=28, sub=70, cut=54, res=25, env=16, fdec=36, adec=65, asus=60, colour="width", level=22)
p("grind bass", cat="bass", group="modern", mode="super", det2=22, sub=40, drive=60, poles=2, cut=60, res=35, env=30, fdec=38, adec=70, asus=60, colour="drive", split=40, level=19)
p("fm bass", cat="bass", group="modern", mode="fm", fmr=0, fmi=45, sub=30, cut=76, res=10, env=14, fdec=40, adec=60, asus=40, poles=2, colour="fm", split=50, level=26)
# pluck
p("harp pluck", cat="pluck", w1="tri", w2="sine", semi2=12, mix2=35, cut=92, res=5, env=22, fdec=40, adec=48, asus=0, poles=2, level=45)
p("pizzicato", cat="pluck", w1="sqr", pw=24, cut=84, res=15, env=34, fdec=30, adec=36, asus=0, colour="width", level=78)
p("string pluck", cat="pluck", w2="saw", det2=14, mix2=50, cut=74, res=18, env=40, fdec=36, adec=44, asus=6, drive=10, level=74)
p("kalimba", cat="pluck", group="modern", mode="fm", fmr=4, fmi=22, cut=112, res=0, env=0, adec=44, asus=0, poles=2, colour="fm", level=36)
p("pop square", cat="pluck", group="modern", w1="sqr", pw=18, penv=7, cut=88, res=20, env=30, fdec=28, adec=32, asus=0, colour="width", level=77)
p("silk pluck", cat="pluck", group="modern", mode="super", det2=16, w2="sine", semi2=12, mix2=25, cut=78, res=10, env=34, fdec=32, adec=40, asus=0, colour="spread", level=44)
# arp
p("trance arp", cat="arp", group="modern", mode="super", det2=26, cut=72, res=25, env=40, fdec=34, adec=42, asus=10, sweep=60, colour="spread", accent=60, level=72)
p("italo arp", cat="arp", group="pioneers", w2="sqr", semi2=-12, mix2=40, pw=40, pwm=30, cut=76, res=22, env=34, fdec=36, adec=48, asus=14, colour="width", level=56)
p("pulse arp", cat="arp", group="pioneers", w1="sqr", pw=30, pwm=50, cut=82, res=30, env=30, fdec=34, adec=40, asus=8, colour="width", level=65)
p("bubble arp", cat="arp", group="modern", mode="fm", fmr=2, fmi=30, sh=45, cut=100, res=10, env=12, fdec=30, adec=36, asus=0, poles=2, colour="fm", level=37)
p("retro arp", cat="arp", group="classic", w2="saw", det2=10, mix2=40, sub=20, cut=68, res=35, env=44, fdec=32, adec=40, asus=10, drive=15, level=64)
p("gate arp", cat="arp", group="modern", w1="sqr", pw=50, sh=20, cut=90, res=20, env=20, fdec=24, adec=30, asus=0, accent=70, colour="drive", level=47)
p("wave seq", cat="arp", group="modern", mode="wave", w1="digital", pw=30, pwm=40, fmi=40, cut=96, res=15, env=14, fdec=30, adec=36, asus=0, sweep=50, level=58)
p("tick arp", cat="arp", group="classic", w1="tri", cut=96, res=10, env=26, fdec=24, adec=26, asus=0, poles=2, level=55)
# lead
p("mono lead", cat="lead", group="classic", w1="saw", w2="sqr", mix2=40, det2=6, pw=40, cut=80, res=25, env=22, fdec=50, adec=100, asus=100, drive=20, colour="detune", level=24)
p("screamer", cat="lead", group="modern", mode="sync", semi2=7, det2=30, cut=110, res=15, env=14, fdec=55, adec=100, asus=100, drive=30, colour="sync", level=17)
p("sine lead", cat="lead", group="classic", w1="sine", w2="tri", semi2=12, mix2=18, fold=20, drive=15, cut=120, res=0, env=0, adec=100, asus=100, poles=2, colour="detune", level=14)
p("wave lead", cat="lead", group="modern", mode="wave", w1="reso", pw=30, pwm=30, fmi=30, det2=8, mix2=40, cut=108, res=15, env=14, fdec=50, adec=100, asus=100, level=35)
p("hoover", cat="lead", group="modern", mode="super", det2=40, penv=-12, drive=40, cut=82, res=20, env=14, fdec=60, adec=100, asus=100, colour="spread", level=21)
# pad
p("warm pad", cat="pad", group="classic", mode="super", det2=14, cut=64, res=8, env=14, fdec=70, poles=2, adec=92, asus=90, sweep=40, colour="spread", level=31)
p("string machine", cat="pad", group="classic", w2="saw", det2=18, mix2=50, pwm=40, cut=72, res=5, env=0, poles=2, adec=100, asus=100, wob=15, wrate=0, colour="detune", level=26)
p("glass pad", cat="pad", group="modern", mode="wave", w1="glass", pw=35, pwm=60, fmi=15, det2=10, mix2=40, cut=112, res=0, env=0, poles=2, adec=100, asus=100, level=33)
p("vowel pad", cat="pad", group="modern", mode="wave", w1="vowel", pw=50, pwm=60, det2=10, mix2=45, cut=110, res=0, env=0, poles=2, adec=100, asus=100, level=51)
p("evolve pad", cat="pad", group="modern", mode="wave", w1="reso", pw=40, pwm=70, wob=40, wrate=0, det2=12, mix2=40, cut=98, res=10, env=0, poles=2, adec=100, asus=100, level=39)
p("dark drone", cat="pad", group="modern", mode="super", det2=10, sub=50, noise=6, cut=50, res=25, env=6, fdec=80, poles=4, adec=100, asus=100, wob=25, wrate=0, colour="spread", level=21)
p("sweep pad", cat="pad", group="pioneers", w2="saw", det2=12, mix2=50, cut=56, res=40, env=40, fdec=78, adec=95, asus=85, sweep=70, level=31)
# keys
p("tine piano", cat="keys", group="classic", mode="fm", fmr=3, fmi=24, cut=104, res=0, env=0, adec=66, asus=8, poles=2, colour="fm", level=31)
p("clav", cat="keys", group="classic", w1="sqr", pw=18, cut=86, res=25, env=36, fdec=30, adec=44, asus=12, colour="width", level=70)
p("wurly", cat="keys", group="classic", mode="fm", fmr=1, fmi=20, drive=30, cut=96, res=0, env=0, adec=70, asus=10, poles=2, colour="fm", level=24)
p("pipe organ", cat="keys", group="modern", mode="wave", w1="organ", pw=70, pwm=10, det2=4, mix2=30, semi2=12, cut=122, res=0, env=0, adec=100, asus=100, poles=2, split=20, level=31)
p("harpsichord", cat="keys", group="classic", w1="saw", w2="sqr", mix2=50, semi2=12, pw=30, cut=90, res=12, env=34, fdec=24, adec=38, asus=0, level=55)
p("farfisa", cat="keys", group="classic", w1="sqr", w2="sqr", semi2=12, mix2=40, pw=50, pwm=20, cut=96, res=8, env=0, poles=2, adec=100, asus=100, colour="width", level=28)
p("synth piano", cat="keys", group="modern", w1="saw", w2="tri", semi2=12, det2=6, mix2=30, cut=84, res=8, env=44, fdec=46, adec=68, asus=10, poles=2, level=43)
p("vibes", cat="keys", group="classic", mode="fm", fmr=4, fmi=14, cut=118, res=0, env=0, adec=72, asus=0, poles=2, wob=20, wrate=2, colour="fm", level=28)
# bell
p("tubular", cat="bell", group="classic", mode="ring", w1="sine", w2="sine", semi2=14, mix2=45, cut=112, res=0, env=0, adec=78, asus=0, poles=2, level=30)
p("music box", cat="bell", group="classic", w1="sine", w2="tri", semi2=24, mix2=35, cut=124, res=0, env=0, adec=58, asus=0, poles=2, level=35)
p("gamelan", cat="bell", group="modern", mode="fm", fmr=7, fmi=32, cut=116, res=0, env=0, adec=70, asus=0, poles=2, colour="fm", level=30)
p("chime table", cat="bell", group="modern", mode="wave", w1="glass", pw=45, fmi=25, semi2=12, mix2=30, cut=124, res=0, env=0, adec=62, asus=0, poles=2, level=57)
# fx
p("laser zap", cat="fx", group="classic", w1="saw", penv=-36, cut=100, res=40, env=30, fdec=30, adec=34, asus=0, drive=20, level=25)
p("riser", cat="fx", group="modern", mode="super", det2=30, noise=10, cut=50, res=50, env=60, fdec=90, adec=90, asus=80, sweep=95, colour="spread", level=25)
p("bubbles", cat="fx", group="classic", mode="fm", fmr=0, fmi=36, penv=12, sh=40, cut=100, res=10, env=0, adec=36, asus=0, poles=2, colour="fm", level=37)
p("alien", cat="fx", group="classic", mode="ring", w1="saw", w2="sine", semi2=17, mix2=70, sh=60, cut=100, res=30, env=20, fdec=40, adec=50, asus=0, level=66)
p("noise sweep", cat="fx", group="classic", w1="saw", noise=60, cut=46, res=70, env=60, fdec=70, adec=75, asus=20, drive=15, level=29)
p("robot voice", cat="fx", group="modern", mode="wave", w1="vowel", pw=70, pwm=70, wob=50, wrate=4, cut=116, res=0, env=0, adec=70, asus=40, poles=2, level=51)

# ---- MORPH: one knob moving several settings together, set for each preset (a Yamaha Super Knob). MORPH_FIELDS are the
# changes at the knob's far right (the far left is the mirror image: darker, softer, tighter): cutoff and envelope
# reach in semitones, the filter's and the level's fall (0..100 steps), detune/spread, pulse width, FM depth, sync
# reach (semitones), fold, drive, wobble, sub. Cutoff and Resonance own the filter; MORPH touches the cutoff only a little.
MORPH_FIELDS = ["cut", "env", "fdec", "adec", "det", "pw", "fmi", "sync", "fold", "drive", "wob", "sub"]
# what each preset's old colour knob did, the lead axis of its morph
LEAD = {"detune": dict(det=40), "width": dict(pw=16), "fm": dict(fmi=45), "sync": dict(sync=16), "spread": dict(det=45),
        "wobble": dict(wob=60), "drive": dict(drive=50), "fold": dict(fold=40)}
# Each setting's own rate along the knob (synth.h, MCurve): even, early (most of it in the first part of the turn), late
# (little at first, most near the end), hump (all of it three fifths of the way, back to two fifths at the end). By
# default the length and detune come early, so the first part of a turn is already heard, and the dirt (fold, drive, FM,
# wobble) comes late, so the far end is where a sound breaks up; CURVE_HAND sets a preset's own.
CURVES = {"even": 0, "early": 1, "late": 2, "hump": 3}
CURVE_DEFAULT = dict(cut="even", env="even", fdec="early", adec="early", det="early", pw="even", fmi="late",
                     sync="even", fold="late", drive="late", wob="late", sub="early")
CURVE_HAND = {
    "supersaw": dict(det="early", adec="late", fdec="late"),          # the spread opens first, the length last
    "acid line": dict(env="early", cut="even", drive="late"),           # squelch at once, the dirt at the end
    "fm bell": dict(fmi="even", adec="late"),
    "serene growl": dict(fold="even", wob="late", drive="late"),
    "pump saw": dict(wob="hump", det="early"),                          # the pump peaks part way, then the saw takes over
    "tempo wobble": dict(wob="early", drive="late"),
    "ring modular": dict(det="hump", fold="late"),                      # the ring beats most part way, then folds
    "radio waves": dict(det="hump", fold="late"),
    "hyper pluck": dict(det="hump", fold="late"),
    "wobble table": dict(wob="hump", pw="even"),
    "vowel arp": dict(det="hump", pw="even"),
    "metal stab": dict(det="early", fold="late"),
    "ms twenty": dict(env="early", drive="late"),
    "pro bass": dict(sub="early", drive="late", env="even"),
    "patch cord bass": dict(sub="early", drive="late", env="even"),
    "chorus pluck": dict(pw="early", fold="late"),
    "poly glass": dict(pw="early", det="even", drive="late"),
    "sweet dreamer": dict(det="early", fold="late"),
}
# morphs designed by hand (the rest follow their character, below)
HAND = {
    "supersaw": dict(det=40, adec=30, fdec=25, sub=20, cut=3),               # a tight pluck up to a big, long lead
    "acid line": dict(cut=5, env=14, drive=25, fdec=10),                     # cutoff, envelope and drive climbing together
    "fm bell": dict(fmi=45, adec=22, fdec=10),                               # a soft mallet to a glassy bell
    "serene growl": dict(fold=45, wob=40, drive=40, det=0),                  # fold, wobble and drive building
    "tempo wobble": dict(wob=60, drive=30, sub=20, cut=4),
    "pump saw": dict(wob=50, det=30, drive=20, sub=15),
    "ring modular": dict(det=40, fold=20, cut=4),
    "metal stab": dict(det=45, drive=30, adec=16, fold=40),
    "sweet dreamer": dict(det=40, cut=8, env=14, fdec=20, drive=30, fold=25),
    "patch cord bass": dict(cut=10, env=18, fdec=20, drive=45, sub=30, det=35),
    "ms twenty": dict(drive=60, env=16, cut=8, fdec=20, fold=25),
    "chorus pluck": dict(pw=28, fold=45, drive=30, env=8, fdec=9, adec=10, cut=3),
    "poly glass": dict(pw=35, det=35, cut=8, env=16, fdec=25, adec=20, drive=30),   # thin glass to a thick, pushed chord
    "ring modular": dict(det=40, fold=55, drive=40, cut=10, env=14, adec=25),      # a soft ring to a folded clang
    "pro bass": dict(cut=10, env=18, fdec=22, drive=50, sub=30, det=35, pw=30),    # a round thump to a growling bass
    "radio waves": dict(fold=70, drive=35, det=50, adec=25),                      # a pure tone to a buzzing fold
    "pocket calc": dict(pw=35, adec=30, fold=40, drive=25),
    "chip square": dict(pw=35, adec=15),
    "chip twelve": dict(pw=30, adec=15),
    # wave mode: morph's pw moves the place in the bank, its fmi the envelope's push along it
    "wave two": dict(pw=60, fmi=50, env=12, fdec=16, drive=20),
    "vowel arp": dict(pw=60, det=30, cut=4),
    "glass scan": dict(pw=60, fmi=30, adec=20),
    "sync table": dict(pw=50, fmi=25, drive=30, env=8),
    "fold scan bass": dict(pw=55, fmi=30, drive=30, sub=20),
    "organ table": dict(pw=50, det=30, drive=20),
    "wobble table": dict(pw=50, wob=40, drive=30),
    "sub pulse": dict(pw=30, drive=40, fold=30, cut=8, env=14, fdec=18),
    "italo arp": dict(pw=30, det=30, fold=25, drive=20, cut=4, adec=14),
    "synth piano": dict(fold=30, drive=25, det=35, env=10, fdec=16, adec=18, cut=4),
    "farfisa": dict(pw=35, det=30, drive=30, fold=20, cut=4),
    "hyper pluck": dict(det=45, fold=50, drive=30, adec=26, fdec=20, env=14, cut=6, sub=20),
    "future pluck": dict(det=30, fold=45, drive=35, adec=24, fdec=22, env=12, cut=6),
    "harpsichord": dict(fold=40, drive=25, adec=20, fdec=18, env=10, cut=5, pw=25),
    "sine lead": dict(fold=45, drive=25, det=30, cut=4),
    "pizzicato": dict(pw=15, adec=20, fdec=14, cut=3, fold=25, drive=20),
    "pop square": dict(pw=12, adec=18, fold=30, drive=20, fdec=12),
    "tick arp": dict(adec=14, fdec=12, fold=30, drive=15, cut=3),
    "pulse arp": dict(pw=12, adec=16, fdec=14, fold=30, drive=20),
    "clav": dict(pw=12, adec=20, fdec=14, fold=30, drive=20, env=8),
    "harp pluck": dict(fold=30, adec=20, env=10, cut=4, drive=15),
    "music box": dict(fold=35, adec=18, det=30, drive=15),
    "tubular": dict(det=40, fold=40, drive=20, adec=16, cut=4),
    "wave seq": dict(pw=50, fmi=30, adec=14),
    "wave lead": dict(pw=50, det=30, drive=20),
    "glass pad": dict(pw=40, det=30, fdec=10),
    "vowel pad": dict(pw=40, det=30),
    "evolve pad": dict(pw=45, wob=30, det=30),
    "pipe organ": dict(pw=35, det=40, drive=30, cut=4),
    "chime table": dict(pw=40, fmi=25, adec=16),
    "robot voice": dict(pw=25, wob=30, drive=25),
    "basic scan": dict(pw=50, fmi=30, adec=20, fdec=14, det=30),
}


# ---- a wavetable layer under the old sounds, to thicken them (not in wave mode): bank, share 0..100, place 0..100, and
# semitones above the note. They keep their character; the layer adds harmonics the plain waves lack.
LAYER = {
    "cs dream": ("vowel", 22, 40, 0), "stringer": ("vowel", 22, 55, 0), "sem swell": ("organ", 22, 30, 0),
    "oxygenic": ("glass", 22, 35, 12), "blade brass": ("reso", 26, 30, 0), "afterglow": ("glass", 22, 40, 12),
    "poly glass": ("glass", 28, 30, 12), "warm pad": ("organ", 20, 35, 0), "string machine": ("vowel", 24, 60, 0),
    "sweep pad": ("reso", 24, 25, 0), "jove brass": ("reso", 22, 35, 0),
    "pocket calc": ("digital", 24, 20, 0), "chorus pluck": ("basic", 26, 55, 0), "euphoria pluck": ("glass", 24, 25, 12),
    "harp pluck": ("glass", 20, 30, 12),
    "wurly": ("organ", 18, 20, 0), "farfisa": ("organ", 20, 55, 12), "glass keys": ("glass", 20, 30, 12),
    "nineties organ": ("organ", 22, 60, 12), "synth piano": ("reso", 20, 15, 0),
    "sweet dreamer": ("vowel", 24, 45, 0), "obie brass": ("reso", 22, 30, 0), "lemon magic": ("vowel", 22, 30, 0),
    "midnight disco": ("basic", 20, 40, 0),
}
for _n, (_b, _m, _pos, _st) in LAYER.items():
    _d = [x for x in P if x["name"] == _n]
    assert len(_d) == 1 and _d[0]["mode"] != "wave", _n
    _d[0].update(lb=_b, lmix=_m, lpos=_pos, lsemi=_st)

# ---- the short plucks, spread out (2026-12-12): about twenty presets fell 20 dB in under 25 ms, clicks with a pitch that
# sounded alike. Their lengths now climb from a tight tick (pop square, tick arp) to a 150 ms pluck, and the ones that
# shared a wave and a cutoff got a different character. adec 40 is ~21 ms to -20 dB, 50 ~45 ms, 55 ~65, 60 ~95, 65 ~140.
TUNE = {
    # the ticks: still the shortest, now different from each other
    "tick arp": dict(adec=36, fdec=22, cut=88, res=30),
    "pop square": dict(adec=40, fdec=28, pw=18),
    "gate arp": dict(adec=42, fdec=24, sub=40, cut=100, res=25, drive=15),
    "home computer": dict(adec=44, fdec=36),
    "pizzicato": dict(adec=47, fdec=34, pw=14, cut=80, res=18),
    "digital rain": dict(adec=46, fdec=38),
    # short plucks, a step longer, each its own
    "metal stab": dict(adec=50, fdec=38),
    "hyper pluck": dict(adec=60, fdec=38),
    "serene pluck": dict(adec=52, fdec=40, w2="sine", semi2=12, mix2=20),
    "autobahnish": dict(adec=50, fdec=38, pw=38, w2="tri", semi2=12, mix2=25),
    "sample hold": dict(adec=52, fdec=42, w2="saw", semi2=7, mix2=25),
    "bubbles": dict(adec=52, fdec=46),
    "bubble arp": dict(adec=54, fdec=44),
    "euphoria pluck": dict(adec=66, fdec=46),
    "kalimba": dict(adec=56, fdec=50),
    "wave seq": dict(adec=56, fdec=40),
    "harpsichord": dict(adec=56, fdec=36, res=25, key=80, pw=30),
    "laser zap": dict(adec=56, fdec=50),
    "rising zip": dict(adec=58, fdec=52),
    "radio waves": dict(adec=60, fdec=50),
    # the longer plucks
    "future pluck": dict(adec=58, fdec=44),
    "harp pluck": dict(adec=62, fdec=50),
    "silk pluck": dict(adec=66, fdec=52),
}
for _n, _kw in TUNE.items():
    _d = [x for x in P if x["name"] == _n]
    assert len(_d) == 1, _n
    for _k in _kw: assert _k in _d[0], _k
    _d[0].update(_kw)

CAT = {
    "bass": "june bass,one o one,acid line,fat mini,patch cord bass,pro bass,night drive,techno rumble,tempo wobble,dark minimal,reese drift,fold bass,acid fold,fold scan bass,jove sweep,wobble table,pump saw",
    "lead": "prophecy sync,obie brass,hollow fifth,jove eight sync,ms twenty,sweet dreamer,supersaw,synthwave,chip square,chip twelve,sync lead,wave two,lemon magic,home computer,pocket calc",
    "pluck": "jove pluck,chorus pluck,euphoria pluck,future pluck,deep stab,serene pluck,hyper pluck,metal stab,sync table,basic scan",
    "arp": "autobahnish,equinox arp,mandarin seq,berlin school,vapor arp,vowel arp,kosmische,trans europe,midnight disco",
    "pad": "cs dream,stringer,jove brass,sem swell,oxygenic,blade brass,afterglow,table scan,pigment bloom,poly glass",
    "keys": "nineties organ,morph keys,organ table,glass keys",
    "bell": "fm bell,wood mallet,future bell,trap bell,harmonic drift,glass scan,crystal shimmer",
    "fx": "two six zap,sample hold,radio waves,rising zip,digital rain,ring modular,jove cross mod,serene growl",
}
for _c, _names in CAT.items():
    for _n in _names.split(","):
        _d = [x for x in P if x["name"] == _n]
        assert len(_d) == 1, _n
        _d[0]["cat"] = _c
assert all(x["cat"] for x in P), [x["name"] for x in P if not x["cat"]]
_ERA = ["classic", "pioneers", "modern"]
P.sort(key=lambda x: (CATS.index(x["cat"]), _ERA.index(x["group"])))   # a stable sort: the written order within each

# ---- more presets (2026-12-13, John: "lush pads, 80s essentials", and nods to the Prophet-5, ARP 2600, Jupiter-8 and
# Juno). Added after the sort so every older preset keeps its number (saved sounds keep theirs); the genre knob orders
# each genre by kind, so they still sit with their kind there. Names hint only, as the older ones do.
_OLD = len(P)
# lush pads
p("velvet pad", cat="pad", group="modern", mode="super", det2=18, cut=70, res=10, env=12, fdec=75, poles=2, adec=95,
  asus=90, wob=20, wrate=0, sweep=30, colour="spread", lb="glass", lmix=20, lpos=40, lsemi=12, level=29)
p("silk strings", cat="pad", group="classic", w2="saw", det2=16, mix2=50, cut=76, res=5, env=8, fdec=70, poles=2,
  adec=96, asus=92, wob=15, wrate=0, lb="vowel", lmix=24, lpos=50, level=26)
p("aurora pad", cat="pad", group="modern", mode="wave", w1="glass", pw=40, pwm=60, det2=12, mix2=45, cut=104, res=0,
  env=0, poles=2, adec=100, asus=100, wob=30, wrate=0, level=37)
p("choir haze", cat="pad", group="modern", mode="wave", w1="vowel", pw=30, pwm=50, det2=14, mix2=50, cut=96, res=5,
  env=4, poles=2, adec=98, asus=95, wob=20, wrate=0, level=50)
p("deep ocean", cat="pad", group="modern", mode="super", det2=12, sub=40, cut=58, res=20, env=10, fdec=85, adec=100,
  asus=100, wob=30, wrate=0, sweep=40, colour="spread", level=22)
p("warm blanket", cat="pad", group="classic", w1="sqr", w2="saw", pw=40, pwm=50, det2=10, mix2=45, cut=66, res=8,
  env=14, fdec=80, poles=2, adec=95, asus=90, colour="width", lb="organ", lmix=20, lpos=35, level=30)
p("slow bloom", cat="pad", group="classic", w2="saw", det2=20, mix2=50, cut=60, res=25, env=40, fdec=90, poles=2,
  adec=100, asus=100, sweep=60, level=27)
p("halo pad", cat="pad", group="modern", mode="super", det2=24, w2="sine", semi2=12, mix2=20, cut=86, res=5, env=6,
  poles=2, adec=100, asus=100, colour="spread", lb="glass", lmix=22, lpos=30, lsemi=12, level=28)
p("dream strings", cat="pad", group="classic", w2="saw", det2=22, mix2=50, cut=80, res=5, env=0, poles=2, adec=100,
  asus=100, wob=25, wrate=0, level=25)
p("glacier", cat="pad", group="modern", mode="wave", w1="reso", pw=30, pwm=70, det2=10, mix2=40, cut=100, res=10,
  env=0, poles=2, adec=100, asus=100, wob=35, wrate=0, level=35)
# 80s essentials
p("power brass", cat="lead", group="pioneers", w2="saw", det2=12, mix2=50, cut=64, res=10, env=44, fdec=52, poles=2,
  adec=75, asus=70, drive=15, lb="reso", lmix=20, lpos=30, level=37)
p("gated stab", cat="pluck", group="pioneers", mode="super", det2=20, cut=80, res=15, env=30, fdec=35, adec=40,
  asus=0, colour="spread", level=92)
p("ep eighty", cat="keys", group="pioneers", mode="fm", fmr=1, fmi=30, cut=110, res=0, env=0, adec=70, asus=10,
  poles=2, colour="fm", level=26)
p("dx bass", cat="bass", group="pioneers", mode="fm", fmr=1, fmi=40, sub=30, cut=80, res=0, env=20, fdec=40,
  adec=55, asus=30, poles=2, colour="fm", level=27)
p("new wave lead", cat="lead", group="pioneers", w1="sqr", pw=35, w2="saw", det2=6, mix2=30, cut=92, res=15, env=20,
  fdec=45, adec=100, asus=100, wob=10, wrate=2, colour="width", level=27)
p("neon arp", cat="arp", group="pioneers", w2="sqr", semi2=12, mix2=30, cut=74, res=30, env=38, fdec=34, adec=42,
  asus=10, level=67)
p("fm marimba", cat="bell", group="pioneers", mode="fm", fmr=5, fmi=20, cut=120, res=0, env=0, adec=45, asus=0,
  poles=2, colour="fm", level=45)
p("neon strings", cat="pad", group="pioneers", w2="saw", det2=14, mix2=50, pwm=30, cut=74, res=5, env=10, fdec=70,
  poles=2, adec=92, asus=85, lb="vowel", lmix=22, lpos=45, level=25)
p("octave bass", cat="bass", group="pioneers", w1="sqr", w2="saw", semi2=-12, mix2=40, cut=62, res=25, env=36,
  fdec=34, adec=45, asus=30, accent=50, colour="width", level=57)
p("orch hit", cat="fx", group="pioneers", mode="super", det2=30, noise=8, cut=90, res=10, env=30, fdec=30, adec=38,
  asus=0, drive=15, colour="spread", level=89)
# five-voice poly with poly-mod (prophecy)
p("prophecy brass", cat="lead", w2="saw", det2=10, mix2=50, cut=68, res=15, env=38, fdec=55, adec=75, asus=65,
  level=28)
p("prophecy pad", cat="pad", w2="sqr", pw=40, det2=12, mix2=45, cut=70, res=15, env=20, fdec=75, adec=92, asus=85,
  wob=15, wrate=0, level=29)
p("prophecy bass", cat="bass", w2="sqr", pw=45, mix2=40, sub=30, cut=58, res=35, env=44, fdec=36, adec=50, asus=30,
  split=50, level=37)
p("prophecy keys", cat="keys", mode="fm", fmr=2, fmi=20, cut=88, res=10, env=26, fdec=45, adec=60, asus=20,
  colour="fm", level=29)
p("prophecy arp", cat="arp", w1="sqr", pw=30, cut=80, res=35, env=36, fdec=34, adec=40, asus=10, colour="width",
  level=57)
# the patchable duophonic (two six)
p("two six bass", cat="bass", w2="sqr", semi2=-12, mix2=40, cut=56, res=55, env=50, fdec=38, drive=30, adec=55,
  asus=35, colour="drive", level=38)
p("two six lead", cat="lead", w2="saw", det2=10, mix2=40, cut=86, res=40, env=26, fdec=50, adec=100, asus=100,
  drive=20, level=22)
p("two six ring", cat="bell", mode="ring", w1="sqr", w2="sine", semi2=5, mix2=60, cut=96, res=25, env=20, adec=50,
  asus=0, poles=2, level=70)
p("two six noise", cat="fx", w1="saw", noise=50, sh=30, cut=70, res=75, env=40, fdec=60, adec=60, asus=30,
  colour="drive", level=31)
p("two six drip", cat="pluck", w1="tri", penv=12, cut=90, res=70, env=30, fdec=28, adec=36, asus=0, level=59)
# the eight-voice flagship (jove)
p("jove strings", cat="pad", w2="saw", det2=16, mix2=50, cut=76, res=5, env=8, fdec=70, poles=2, adec=95, asus=90,
  lb="vowel", lmix=20, lpos=50, level=26)
p("jove bass", cat="bass", w2="sqr", semi2=-12, mix2=45, sub=30, cut=60, res=30, env=40, fdec=38, adec=50, asus=40,
  split=50, level=37)
p("jove arp", cat="arp", w2="sqr", mix2=40, det2=8, cut=72, res=35, env=40, fdec=32, adec=40, asus=10, level=65)
p("jove lead", cat="lead", w1="sqr", pw=40, w2="saw", det2=8, mix2=50, cut=90, res=20, env=24, fdec=50, adec=100,
  asus=100, wob=15, wrate=2, level=26)
p("jove bells", cat="bell", mode="fm", fmr=6, fmi=18, cut=118, res=0, env=0, adec=66, asus=0, poles=2, colour="fm",
  level=31)
# the chorus poly with one oscillator and a sub (june)
p("june pad", cat="pad", w1="sqr", pw=45, pwm=60, w2="saw", mix2=30, cut=70, res=10, env=12, fdec=70, poles=2,
  adec=95, asus=90, colour="width", level=25)
p("june strings", cat="pad", w2="sqr", semi2=12, mix2=35, pwm=50, cut=80, res=5, env=6, poles=2, adec=96, asus=92,
  level=26)
p("june pluck", cat="pluck", w1="sqr", pw=30, pwm=40, sub=30, cut=74, res=25, env=36, fdec=34, adec=42, asus=5,
  colour="width", level=45)
p("june organ", cat="keys", w1="sqr", pw=50, sub=40, cut=100, res=0, env=0, adec=100, asus=100, poles=2,
  colour="width", level=16)
p("june arp", cat="arp", w1="saw", sub=40, cut=70, res=40, env=40, fdec=32, adec=40, asus=10, level=39)
# 90s essentials
p("rave stab", cat="pluck", group="modern", mode="super", det2=30, cut=88, res=15, env=30, fdec=34, adec=42, asus=0,
  colour="spread", level=86)
p("garage bass", cat="bass", group="modern", mode="fm", fmr=1, fmi=25, sub=40, cut=70, res=0, env=24, fdec=40,
  adec=50, asus=30, poles=2, colour="fm", level=29)
p("jungle reese", cat="bass", group="modern", mode="super", det2=28, sub=30, cut=62, res=20, env=10, adec=100,
  asus=100, drive=20, colour="spread", level=24)
p("gate pad", cat="pad", group="modern", mode="super", det2=26, cut=80, res=10, env=0, adec=100, asus=100, wob=50,
  wrate=6, colour="spread", level=31)
p("dreamhouse", cat="pluck", group="modern", w1="tri", w2="sqr", semi2=12, mix2=30, cut=96, res=5, env=10,
  adec=55, asus=0, poles=2, level=52)
p("big beat acid", cat="bass", group="modern", w1="saw", cut=54, res=80, env=60, fdec=34, drive=55, adec=60,
  asus=40, colour="drive", accent=80, level=23)
p("eurodance lead", cat="lead", group="modern", mode="super", det2=24, w2="sqr", semi2=12, mix2=30, cut=96, res=15,
  env=16, fdec=45, adec=100, asus=100, colour="spread", level=26)
p("trip hop pad", cat="pad", group="modern", mode="wave", w1="reso", pw=40, pwm=30, cut=62, res=30, env=10, adec=100,
  asus=100, wob=25, wrate=1, drive=15, level=48)
p("rave strings", cat="pad", group="modern", w2="saw", det2=20, mix2=50, semi2=12, cut=84, res=5, env=6, poles=2,
  adec=95, asus=90, level=26)
p("goa arp", cat="arp", group="modern", w1="saw", cut=66, res=60, env=50, fdec=30, adec=40, asus=10, drive=20,
  wob=20, wrate=6, colour="drive", level=45)
# 2000s essentials
p("electro buzz", cat="bass", group="modern", mode="sync", semi2=7, det2=20, cut=70, res=30, env=30, fdec=40,
  drive=50, adec=60, asus=50, colour="sync", level=25)
p("fidget bass", cat="bass", group="modern", mode="wave", w1="digital", pw=40, pwm=30, fmi=40, cut=80, res=30,
  env=20, adec=60, asus=40, wob=40, wrate=5, drive=40, level=37)
p("dutch lead", cat="lead", group="modern", mode="sync", semi2=12, det2=30, cut=100, res=20, env=16, fdec=45,
  drive=20, adec=100, asus=100, colour="sync", level=20)
p("minimal blip", cat="pluck", group="modern", w1="sine", w2="sine", semi2=24, mix2=20, cut=120, res=0, env=0,
  adec=36, asus=0, poles=2, level=53)
p("big room stab", cat="pluck", group="modern", mode="super", det2=22, drive=40, cut=74, res=30, env=40, fdec=36,
  adec=46, asus=5, colour="spread", level=49)
p("uplift pad", cat="pad", group="modern", mode="super", det2=26, cut=90, res=10, env=10, fdec=80, adec=100,
  asus=100, sweep=50, colour="spread", level=27)
p("eskibeat", cat="lead", group="modern", w1="sqr", pw=45, cut=96, res=10, env=10, fdec=40, adec=55, asus=20,
  wob=15, wrate=4, colour="width", level=40)
p("early wob", cat="bass", group="modern", w1="saw", w2="sqr", mix2=40, cut=58, res=50, env=10, adec=100, asus=100,
  drive=30, wob=70, wrate=2, colour="wobble", level=19)
p("rnb pluck", cat="pluck", group="modern", mode="fm", fmr=3, fmi=18, cut=100, res=0, env=0, adec=48, asus=0,
  poles=2, colour="fm", level=37)
p("electroclash", cat="lead", group="modern", w1="saw", cut=84, res=25, env=20, fdec=45, drive=45, adec=70, asus=60,
  colour="drive", level=19)
# made for Anchor Arp (2026-12-13): a clear gap between the anchor layer (low, round, longer: split pushes them apart)
# and the movement layer (bright, short), high accent so ratchets and octave jumps squelch, sweep for its four-loop arc
p("anchor pulse", cat="arp", group="modern", w1="saw", sub=40, cut=62, res=45, env=44, fdec=34, adec=48, asus=20,
  split=85, accent=80, sweep=60, level=22)
p("ratchet acid", cat="bass", group="modern", w1="saw", cut=56, res=78, env=54, fdec=30, drive=40, adec=50, asus=30,
  split=60, accent=95, sweep=40, colour="drive", level=28)
p("jump glass", cat="pluck", group="modern", mode="wave", w1="glass", pw=40, fmi=20, cut=96, res=10, env=10, adec=44,
  asus=0, poles=2, split=80, accent=70, sweep=50, level=39)
p("deep anchor", cat="bass", group="modern", w1="sqr", w2="saw", semi2=-12, mix2=40, sub=50, cut=58, res=30, env=36,
  fdec=40, adec=60, asus=40, split=90, accent=60, sweep=40, colour="width", level=21)
p("twin layer", cat="arp", group="modern", mode="super", det2=18, cut=72, res=30, env=40, fdec=32, adec=42, asus=10,
  split=90, accent=75, sweep=70, colour="spread", level=42)
p("swamp seq", cat="arp", group="modern", w2="sqr", mix2=40, cut=64, res=55, env=48, fdec=34, adec=44, asus=15,
  split=70, accent=85, sweep=80, level=44)
p("octave hop", cat="arp", group="modern", w1="sqr", pw=30, pwm=30, sub=30, cut=78, res=35, env=34, fdec=30,
  adec=40, asus=8, split=75, accent=90, sweep=50, colour="width", level=36)
p("fm ratchet", cat="pluck", group="modern", mode="fm", fmr=2, fmi=30, cut=100, res=0, env=10, adec=40, asus=0,
  poles=2, split=80, accent=85, sweep=40, colour="fm", level=35)
p("sync stepper", cat="arp", group="modern", mode="sync", semi2=12, det2=20, cut=90, res=20, env=24, fdec=34,
  adec=42, asus=10, split=70, accent=80, sweep=60, colour="sync", level=39)
p("dragonfly arp", cat="arp", group="modern", w2="saw", det2=10, mix2=45, sub=20, cut=70, res=40, env=42, fdec=32,
  adec=44, asus=12, split=80, accent=80, sweep=60, level=34)
# flagship (2026-12-13): original presets from published patch recipes (Sound On Sound's brass and strings synthesis,
# MusicRadar's essential patches and Prophet-style programming, the supersaw's make-up), with analog drift
p("brass section", cat="lead", group="classic", w2="saw", det2=9, mix2=50, cut=60, res=12, env=40, fdec=56, poles=4,
  adec=80, asus=70, drive=12, drift=45, lb="reso", lmix=18, lpos=30, level=36)
p("three osc bass", cat="bass", group="classic", w2="saw", semi2=-12, det2=7, mix2=45, sub=20, cut=58, res=22, env=34,
  fdec=42, poles=4, drive=30, adec=70, asus=60, drift=40, split=60, level=24)
p("chorus pwm pad", cat="pad", group="classic", w1="sqr", pw=45, pwm=60, sub=30, cut=72, res=10, env=12, fdec=70,
  poles=2, adec=95, asus=90, colour="width", drift=40, level=18)
p("tine piano ep", cat="keys", group="pioneers", mode="fm", fmr=1, fmi=32, cut=112, res=0, env=0, adec=74, asus=8,
  poles=2, wob=12, wrate=2, colour="fm", drift=15, level=23)
p("cinema brass", cat="pad", group="pioneers", w2="saw", det2=12, mix2=50, cut=62, res=25, env=30, fdec=82, poles=2,
  adec=96, asus=85, sweep=30, drift=45, lb="vowel", lmix=18, lpos=40, level=24)
p("anthem saw", cat="lead", group="modern", mode="super", det2=34, w2="saw", semi2=12, mix2=25, cut=104, res=10,
  env=12, fdec=50, adec=100, asus=100, colour="spread", drift=15, level=27)
p("analog strings", cat="pad", group="classic", w2="saw", det2=20, mix2=50, pwm=30, cut=78, res=5, env=6, fdec=70,
  poles=2, adec=98, asus=95, wob=12, wrate=0, drift=50, lb="vowel", lmix=22, lpos=55, level=27)
p("sync scream", cat="lead", group="pioneers", mode="sync", semi2=19, det2=26, cut=98, res=20, env=20, fdec=50,
  adec=100, asus=100, drive=25, colour="sync", drift=25, level=21)
p("warm sub", cat="bass", group="classic", w1="tri", sub=60, cut=50, res=10, env=10, fdec=40, poles=4, adec=80,
  asus=70, drift=35, split=70, level=25)
p("unison pad", cat="pad", group="modern", mode="super", det2=22, w2="saw", semi2=7, mix2=30, cut=74, res=10, env=8,
  fdec=80, poles=2, adec=100, asus=100, wob=15, wrate=0, colour="spread", drift=40, level=25)
p("breath pad", cat="pad", group="classic", w2="saw", det2=12, mix2=45, noise=12, cut=66, res=30, env=14, fdec=85,
  poles=2, adec=100, asus=100, drift=40, level=23)
p("hollow lead", cat="lead", group="classic", w1="sqr", pw=30, pwm=40, w2="sqr", semi2=12, mix2=25, cut=88, res=15,
  env=18, fdec=50, adec=100, asus=100, wob=10, wrate=2, colour="width", drift=35, level=29)
p("bell poly", cat="bell", group="pioneers", mode="fm", fmr=5, fmi=26, cut=118, res=0, env=0, adec=78, asus=0,
  poles=2, colour="fm", drift=20, level=24)
p("velvet keys", cat="keys", group="classic", w1="tri", w2="sqr", semi2=12, mix2=30, pw=40, cut=84, res=10, env=26,
  fdec=50, poles=2, adec=72, asus=15, drift=35, lb="organ", lmix=16, lpos=30, level=37)
p("silk pluck arp", cat="arp", group="modern", mode="super", det2=16, cut=74, res=35, env=46, fdec=32, adec=42,
  asus=8, split=60, accent=70, sweep=50, colour="spread", drift=20, level=63)
p("drift lead", cat="lead", group="classic", w2="saw", det2=6, mix2=45, cut=82, res=30, env=24, fdec=46, poles=4,
  drive=20, adec=100, asus=100, drift=70, level=24)
# flagship, the engine's upgrades (2026-12-13, later): presets made to show the attacks, the filter's band-pass and
# high-pass, warm, velocity, the second LFO, the third oscillator, the five-saw supersaw and the wide spread
p("hyper saw", cat="lead", group="modern", mode="super", saws5=1, wide=85, det2=36, w2="saw", semi2=12, mix2=20,
  cut=100, res=12, env=14, fdec=50, adec=100, asus=100, aatk=18, vamp=25, colour="spread", drift=15, level=27)
p("triad lead", cat="lead", group="classic", w1="saw", w2="saw", det2=8, mix2=35, w3="sqr", semi3=12, det3=4, mix3=25,
  cut=80, res=28, env=26, fdec=48, poles=4, adec=100, asus=100, warm=30, fatk=30, l2rate=82, l2vib=16, l2fade=62,
  vcut=30, drift=45, level=24)
p("band pluck", cat="pluck", group="classic", w1="saw", w2="sqr", det2=6, mix2=40, cut=74, res=40, env=38, fdec=38,
  poles=2, adec=44, asus=6, fmode=50, vcut=40, vamp=30, drift=35, level=50)
p("air pad", cat="pad", group="modern", mode="super", saws5=1, wide=90, det2=26, cut=58, key=20, res=20, env=10, fdec=80,
  poles=2, adec=100, asus=100, fmode=75, aatk=74, l2rate=30, l2cut=20, colour="spread", drift=30, level=25)
p("swell brass", cat="pad", group="classic", w1="saw", w2="saw", det2=10, mix2=40, w3="saw", det3=18, mix3=30,
  cut=60, res=14, env=36, fdec=60, poles=2, adec=90, asus=80, fatk=58, aatk=38, warm=35, vamp=25, drift=45, level=24)
p("velo keys", cat="keys", group="classic", w1="tri", w2="saw", semi2=12, mix2=22, cut=78, res=12, env=30, fdec=48,
  poles=2, adec=70, asus=12, vamp=65, vcut=55, warm=15, drift=30, level=40)
p("breathy flute", cat="lead", group="pioneers", w1="tri", w2="sine", semi2=12, mix2=20, noise=16, cut=84, res=25,
  env=10, fdec=50, poles=2, adec=100, asus=100, fmode=38, aatk=40, l2rate=80, l2vib=22, l2fade=58, vamp=30,
  drift=25, level=34)
# (15 Dec 2026, John: "stereo arp, is this really an arp?" -> "Rename") a wide supersaw pluck made for arpeggios; its number kept
p("stereo pluck", cat="arp", group="modern", mode="super", wide=55, det2=18, cut=72, res=38, env=44, fdec=32, adec=42,
  asus=8, vcut=35, vamp=25, split=70, accent=80, sweep=50, colour="spread", drift=15, level=55)
# prophecy (13 Dec 2026, John wanted a Prophet genre): six more in the Prophet-5's manner, two oscillators into a
# four-pole low-pass with drift, poly-mod sync sweeps, and the engine's attacks, warm and delayed vibrato
p("prophecy lead", cat="lead", group="classic", mode="sync", semi2=12, det2=20, cut=96, res=18, env=22, fdec=50,
  adec=100, asus=100, drive=10, l2rate=82, l2vib=14, l2fade=60, colour="sync", drift=40, level=24)
p("prophecy horns", cat="pad", group="classic", w2="saw", det2=8, mix2=50, cut=58, res=10, env=38, fdec=58, poles=4,
  adec=88, asus=78, fatk=50, aatk=30, warm=30, vamp=20, drift=45, level=26)
p("prophecy string", cat="pad", group="classic", w1="saw", w2="sqr", det2=10, mix2=40, pw=40, pwm=35, cut=76, res=5,
  env=8, fdec=70, poles=4, adec=98, asus=92, aatk=56, l2rate=80, l2vib=8, l2fade=66, drift=45, level=26)
p("prophecy mod", cat="bell", group="classic", mode="fm", fmr=3, fmi=34, cut=104, res=20, env=24, fdec=46, poles=4,
  adec=70, asus=0, vamp=30, colour="fm", drift=35, level=26)
p("prophecy sweep", cat="pad", group="classic", mode="sync", semi2=5, det2=30, mix2=30, cut=70, res=35, env=30,
  fdec=82, poles=4, adec=96, asus=85, aatk=50, colour="sync", sweep=50, drift=45, level=26)
p("prophecy low", cat="bass", group="classic", w1="saw", w2="sqr", semi2=-12, mix2=40, pw=45, sub=30, cut=56, res=28,
  env=40, fdec=40, poles=4, adec=60, asus=40, warm=25, vcut=25, drift=40, split=60, level=24)
# four more classics (13 Dec 2026, John), each a genre, from public descriptions of how they are programmed, not from
# anyone's preset banks: fm seven (a DX7's FM: tines, bells, basses, velocity on the FM depth), mini (a Minimoog's three
# oscillators into a warm four-pole), obie (an Oberheim's brassy two-pole SEM sound), vector (a Wavestation's moving waves)
p("seven ep", cat="keys", group="pioneers", mode="fm", fmr=1, fmi=30, cut=120, res=0, env=0, fdec=40, poles=2, adec=74,
  asus=10, vcut=60, vamp=40, lb="glass", lmix=14, lpos=60, lsemi=24, colour="fm", drift=10, level=24)
p("seven tine", cat="keys", group="pioneers", mode="fm", fmr=8, fmi=16, cut=124, res=0, env=0, fdec=34, poles=2, adec=62,
  asus=4, vcut=50, vamp=40, colour="fm", drift=10, level=26)
p("seven bell", cat="bell", group="pioneers", mode="fm", fmr=9, fmi=40, cut=126, res=0, env=0, fdec=60, poles=2, adec=82,
  asus=0, vcut=30, vamp=30, colour="fm", drift=10, level=24)
p("seven bass", cat="bass", group="pioneers", mode="fm", fmr=1, fmi=45, sub=30, cut=96, res=0, env=0, fdec=36, poles=2,
  adec=55, asus=30, vcut=50, colour="fm", drift=10, split=60, level=26)
p("seven marimba", cat="bell", group="pioneers", mode="fm", fmr=10, fmi=20, cut=120, res=0, env=0, fdec=30, poles=2,
  adec=46, asus=0, vcut=40, vamp=30, colour="fm", drift=10, level=30)
p("seven brass", cat="lead", group="pioneers", mode="fm", fmr=1, fmi=38, cut=110, res=0, env=0, fdec=50, poles=2,
  adec=90, asus=80, fatk=45, aatk=30, vcut=40, colour="fm", drift=10, level=24)
p("seven clav", cat="keys", group="pioneers", mode="fm", fmr=3, fmi=35, cut=118, res=0, env=0, fdec=34, poles=2,
  adec=48, asus=5, vcut=50, vamp=30, colour="fm", drift=10, level=28)
p("seven harp", cat="pluck", group="pioneers", mode="fm", fmr=2, fmi=16, cut=120, res=0, env=0, fdec=40, poles=2,
  adec=66, asus=0, vcut=30, vamp=30, colour="fm", drift=10, level=30)
p("seven organ", cat="keys", group="pioneers", mode="fm", fmr=2, fmi=12, cut=116, res=0, env=0, fdec=60, poles=2,
  adec=100, asus=100, colour="fm", drift=10, level=22)

p("mini bass", cat="bass", group="classic", w1="saw", w2="saw", det2=6, mix2=40, w3="sqr", semi3=-12, mix3=25, cut=54,
  res=25, env=38, fdec=42, adec=70, asus=60, warm=30, drift=40, split=60, level=22)
p("mini lead", cat="lead", group="classic", w1="saw", w2="saw", det2=7, mix2=40, w3="sqr", semi3=12, mix3=20, cut=80,
  res=30, env=26, fdec=48, adec=100, asus=100, warm=25, l2rate=82, l2vib=14, l2fade=62, drift=40, level=22)
p("mini funk", cat="bass", group="classic", w1="sqr", w2="saw", mix2=30, pw=50, cut=52, res=45, env=46, fdec=34,
  adec=50, asus=30, vcut=35, warm=20, colour="width", drift=40, split=60, level=24)
p("mini whistle", cat="lead", group="classic", w1="tri", w2="sine", semi2=12, mix2=30, cut=100, res=10, env=8, fdec=50,
  poles=4, adec=100, asus=100, aatk=20, l2rate=84, l2vib=18, l2fade=56, drift=40, level=28)
p("mini sub", cat="bass", group="classic", w1="tri", w2="sqr", semi2=-12, mix2=40, cut=48, res=15, env=20, fdec=40,
  adec=75, asus=70, warm=20, drift=40, split=70, level=22)
p("mini squelch", cat="bass", group="classic", w1="saw", cut=50, res=70, env=50, fdec=36, adec=60, asus=40, vcut=40,
  drive=20, colour="drive", accent=70, drift=40, level=20)
p("mini brass", cat="lead", group="classic", w1="saw", w2="saw", det2=9, mix2=45, w3="saw", det3=15, mix3=25, cut=62,
  res=15, env=36, fdec=55, adec=85, asus=75, fatk=40, aatk=20, warm=25, drift=40, level=22)
p("mini thump", cat="bass", group="classic", w1="saw", w2="sqr", semi2=-12, mix2=40, cut=50, res=30, env=44, fdec=30,
  adec=40, asus=0, vcut=30, warm=20, drift=40, split=60, level=26)
p("mini wah", cat="lead", group="classic", w1="saw", w2="saw", det2=8, mix2=40, cut=64, res=55, env=10, fdec=50,
  adec=100, asus=100, l2rate=55, l2cut=30, warm=20, drift=40, level=22)

p("obie jump", cat="lead", group="classic", w1="saw", w2="saw", det2=10, mix2=50, cut=66, res=10, env=36, fdec=50,
  poles=2, adec=70, asus=60, fatk=20, aatk=10, warm=30, vamp=20, drift=45, level=26)
p("obie pad", cat="pad", group="classic", mode="super", det2=14, cut=70, res=10, env=10, fdec=80, poles=2, adec=100,
  asus=100, aatk=55, wide=60, colour="spread", drift=45, level=24)
p("obie strings", cat="pad", group="classic", w1="saw", w2="saw", det2=14, mix2=50, pwm=30, cut=76, res=5, env=6,
  fdec=70, poles=2, adec=98, asus=95, aatk=56, l2rate=80, l2vib=9, l2fade=66, drift=45, level=24)
p("obie bass", cat="bass", group="classic", w1="saw", w2="sqr", semi2=-12, mix2=40, cut=54, res=30, env=40, fdec=40,
  poles=2, adec=60, asus=40, warm=20, drift=45, split=60, level=24)
p("obie sweep", cat="pad", group="classic", w1="saw", w2="saw", det2=12, mix2=50, cut=60, res=45, env=30, fdec=82,
  poles=2, adec=96, asus=85, fatk=60, aatk=45, drift=45, sweep=40, level=24)
p("obie stab", cat="pluck", group="classic", w1="saw", w2="saw", det2=10, mix2=50, cut=70, res=15, env=40, fdec=36,
  poles=2, adec=40, asus=5, warm=30, vcut=30, drift=45, level=30)
p("obie sync", cat="lead", group="classic", mode="sync", semi2=12, det2=20, mix2=20, cut=92, res=20, env=24, fdec=46,
  poles=2, adec=100, asus=100, colour="sync", drift=45, level=24)
p("obie lead", cat="lead", group="classic", w1="saw", w2="saw", det2=6, mix2=45, cut=78, res=30, env=24, fdec=48,
  poles=2, adec=100, asus=100, warm=20, l2rate=82, l2vib=12, l2fade=62, drift=45, level=24)
p("obie notch", cat="pad", group="classic", w1="saw", w2="sqr", det2=10, mix2=40, cut=72, res=30, env=16, fdec=70,
  poles=2, adec=96, asus=90, fmode=45, aatk=45, drift=45, level=26)

p("vector pad", cat="pad", group="modern", mode="wave", w1="vowel", pw=30, pwm=60, mix2=40, det2=10, cut=80, res=10,
  env=8, fdec=70, poles=2, adec=100, asus=100, aatk=58, l2rate=25, l2cut=12, drift=25, level=26)
p("vector choir", cat="pad", group="modern", mode="wave", w1="vowel", pw=60, pwm=40, mix2=40, det2=8, cut=84, res=5,
  env=6, fdec=70, poles=2, adec=100, asus=100, aatk=60, drift=25, level=26)
p("vector glass", cat="pad", group="modern", mode="wave", w1="glass", pw=40, pwm=70, mix2=30, det2=8, cut=96, res=10,
  env=10, fdec=60, poles=2, adec=96, asus=80, aatk=45, drift=25, level=26)
p("vector spin", cat="pad", group="modern", mode="wave", w1="digital", pw=20, wob=40, wrate=0, mix2=30, det2=12,
  cut=88, res=15, env=8, fdec=70, poles=2, adec=100, asus=100, aatk=40, drift=25, level=26)
p("vector bells", cat="bell", group="modern", mode="wave", w1="glass", pw=70, fmi=40, cut=110, res=5, env=10, fdec=50,
  poles=2, adec=75, asus=0, vamp=30, drift=20, level=28)
p("vector organ", cat="keys", group="modern", mode="wave", w1="organ", pw=50, pwm=30, mix2=30, det2=6, cut=100, res=5,
  env=0, poles=2, adec=100, asus=100, drift=20, level=24)
p("vector seq", cat="arp", group="modern", mode="wave", w1="reso", pw=30, wob=60, wrate=4, cut=90, res=15, env=10,
  fdec=50, poles=2, adec=100, asus=100, vcut=25, drift=20, level=26)
p("vector drift", cat="pad", group="modern", mode="wave", w1="basic", pw=50, pwm=90, mix2=35, det2=10, cut=76, res=10,
  env=8, fdec=70, poles=2, adec=100, asus=100, aatk=62, l2rate=20, l2cut=20, drift=40, level=26)
p("vector air", cat="pad", group="modern", mode="wave", w1="fold", pw=25, pwm=60, mix2=30, det2=8, cut=66, res=15,
  env=8, fdec=70, poles=2, adec=100, asus=100, fmode=70, aatk=60, drift=25, level=26)
# ---- ambient (13 Dec 2026, John: the ambient genre had no drones, dark pads, shimmers or atmospheres): slow swells
# and long tails, at most two heavy extras each. Their swell and tail are in PAD_SHAPE, their rooms in ROOM_NEW.
p("root drone", cat="pad", w1="saw", w2="saw", semi2=7, det2=6, mix2=45, sub=30, cut=58, res=22, env=6, fdec=80,
  poles=4, adec=100, asus=100, wob=18, wrate=0, l2rate=8, l2cut=18, drift=45, level=26)
p("black nebula", cat="pad", group="modern", mode="wave", w1="reso", pw=20, pwm=85, det2=10, mix2=40, sub=25, noise=8,
  cut=56, res=30, env=8, fdec=90, poles=4, adec=100, asus=100, wob=30, wrate=0, l2rate=6, l2cut=25, drift=40, level=26)
p("shimmer veil", cat="pad", group="modern", mode="super", det2=18, w2="sine", semi2=24, mix2=28, cut=118, res=0, env=0,
  poles=2, adec=100, asus=100, wide=70, l2rate=40, l2vib=4, l2fade=80, colour="spread", drift=30, level=26)
p("far choir", cat="pad", group="modern", mode="wave", w1="vowel", pw=60, pwm=45, det2=12, mix2=45, cut=104, res=5,
  env=0, poles=2, adec=100, asus=100, l2rate=30, l2vib=5, l2fade=70, drift=40, level=30)
p("tidal swell", cat="pad", group="modern", mode="super", det2=16, sub=20, cut=52, res=30, env=40, fatk=88, fdec=96,
  poles=4, adec=100, asus=100, colour="spread", drift=30, level=26)
p("deep space", cat="pad", group="modern", mode="ring", w1="sine", w2="sine", semi2=19, mix2=35, cut=96, res=15, env=0,
  poles=2, adec=100, asus=100, wob=20, wrate=0, l2rate=15, l2cut=20, drift=60, level=28)
p("tape haze", cat="pad", w1="tri", w2="saw", det2=10, mix2=35, noise=10, cut=70, res=10, env=6, fdec=80, poles=2,
  adec=100, asus=100, warm=40, l2rate=25, l2vib=6, drift=80, level=28)
p("earth hum", cat="pad", w1="sine", w2="tri", semi2=-12, mix2=40, sub=40, cut=70, res=0, env=0, poles=2, adec=100,
  asus=100, wob=10, wrate=0, drift=50, level=26)
p("ice crystals", cat="bell", group="modern", mode="wave", w1="glass", pw=80, pwm=50, fmi=30, semi2=19, mix2=25,
  cut=124, res=0, env=0, poles=2, adec=86, asus=15, sh=20, drift=25, level=30)
p("frozen bell", cat="bell", group="modern", mode="fm", fmr=9, fmi=28, cut=120, res=0, env=0, poles=2, adec=90, asus=25,
  l2rate=12, l2vib=3, drift=20, colour="fm", level=30)
p("rain glass", cat="fx", group="modern", mode="wave", w1="glass", pw=50, pwm=30, sh=60, cut=110, res=20, env=20,
  fdec=40, adec=55, asus=0, poles=2, drift=30, level=40)
p("night wind", cat="fx", w1="sine", noise=80, cut=78, res=60, env=0, poles=2, fmode=50, wob=40, wrate=0, l2rate=10,
  l2cut=40, adec=100, asus=100, level=30)
HAND.update({   # the new ones whose rules gave too little
    "root drone": dict(cut=6, env=8, det=30, wob=25, fold=20), "black nebula": dict(cut=6, pw=30, wob=30, fold=25),
    "tidal swell": dict(cut=5, env=12, fdec=10, det=40), "earth hum": dict(cut=8, fold=30, sub=20, wob=20),
    "deep space": dict(det=30, fold=25, cut=4, wob=20), "night wind": dict(cut=10, wob=30, drive=15),
    "ice crystals": dict(pw=30, fmi=35, adec=16, fold=25, cut=4), "rain glass": dict(pw=35, fmi=30, adec=20, cut=5, fold=25),
    "fidget bass": dict(fmi=40, wob=50, drive=40, cut=4),
    "dreamhouse": dict(adec=25, fdec=15, det=40, fold=30, cut=5),
    "two six ring": dict(det=40, adec=20, fold=35, cut=4),
    "june strings": dict(det=40, pw=14, wob=25, cut=5, env=8),
    "electroclash": dict(drive=50, fold=30, env=10, cut=4),
    "jove bass": dict(det=30, env=12, drive=25, sub=25, cut=3),
    "orch hit": dict(det=40, adec=16, fdec=10, cut=3),
    "velvet keys": dict(det=30, adec=20, fdec=15, cut=4, drive=20),
    "velo keys": dict(det=30, adec=20, fdec=15, cut=5, env=10, drive=25),
    "vector bells": dict(pw=35, fmi=30, adec=18, cut=4, fold=20),
    "vector seq": dict(pw=35, wob=30, cut=5, env=10, drive=20),
})
CURVE_HAND.update({
    "fidget bass": dict(wob="hump"), "gate pad": dict(wob="early"), "early wob": dict(wob="even"),
    "power brass": dict(env="early"), "glacier": dict(wob="late"),
})
_NEW = [d["name"] for d in P[_OLD:]]

# ---- GENRE: each preset's one style of music (2026-12-13), for shift + the blue knob: it jumps from genre to genre,
# and the blue knob alone then steps through that genre's presets only (by kind: bass, lead, pluck ... fx, then era).
# The preset numbers stay as they are, so saved sounds keep their presets.
GENRES = ["flagship", "anchor arp",
          "synthwave", "house", "techno", "trance", "sidechain", "bass music", "hip hop", "pop", "kosmische",
          "lush pads", "strings", "instruments", "voices", "ambient",
          "mini", "two six", "obie", "cs eighty", "ms twenty", "prophecy", "jove", "poly six", "june", "one o one",
          "fm seven", "cz phase", "vector"]
# Order (14 Dec 2026, John: "look whether genres are in the best order"): the two most used first, then styles of
# music, then kinds of sound (pads, strings, ambient), then the classic synths by the year they came out (Minimoog
# 1970 .. Wavestation 1990). Only browsing order: presets keep their numbers, so saved sounds are untouched.
# Consolidated (13 Dec 2026, John: lush pads were all over the genres; no era genres): 80s, 90s and 2000s are gone, their
# presets moved to the style they belong to, and every pad of the style genres is in lush pads only (the flagship and the
# classic-synth genres keep their own pads: they are a synth's whole palette). The genre only orders the list: no
# preset's sound changes (the reverb rooms still come from GENRE_V1 below).
GENRE = {
    "flagship": "brass section,three osc bass,chorus pwm pad,tine piano ep,cinema brass,anthem saw,analog strings,"
                "sync scream,warm sub,unison pad,breath pad,hollow lead,bell poly,velvet keys,silk pluck arp,drift lead,"
                "hyper saw,triad lead,band pluck,air pad,swell brass,velo keys,breathy flute,stereo pluck",
    "anchor arp": "acid line,acid fold,dark minimal,night drive,pro bass,mandarin seq,berlin school,midnight disco,"
                  "trance arp,gate arp,anchor pulse,ratchet acid,jump glass,deep anchor,twin layer,swamp seq,octave hop,"
                  "fm ratchet,sync stepper,dragonfly arp",
    "kosmische": "patch cord bass,hollow fifth,mono lead,pocket calc,home computer,autobahnish,equinox arp,"
                 "trans europe,kosmische,sample hold,ring modular,alien,radio waves,bubble arp,pipe organ,bubbles",
    "synthwave": "sweet dreamer,wave two,synthwave,retro arp,italo arp,pulse arp,vapor arp,blade brass,laser zap,"
                 "power brass,gated stab,ep eighty,dx bass,new wave lead,neon arp,fm marimba,octave bass,orch hit,electroclash",
    "house": "one o one,pump saw,string pluck,deep stab,morph keys,nineties organ,synth piano,wood mallet,"
             "garage bass,dreamhouse,fidget bass",
    "techno": "techno rumble,fold bass,ms twenty,hoover,metal stab,basic scan,tick arp,wave seq,organ table,glass scan,"
              "digital rain,big beat acid,electro buzz,minimal blip",
    "trance": "supersaw,sync lead,wave lead,euphoria pluck,silk pluck,vowel arp,crystal shimmer,noise sweep,riser,"
              "rave stab,eurodance lead,goa arp,dutch lead,big room stab,serene pluck",
    "hip hop": "moog sub,sub pulse,sine lead,tine piano,clav,wurly,vibes,music box,trap bell,rnb pluck,harp pluck,kalimba",
    "pop": "rubber bass,fm bass,lemon magic,chip square,chip twelve,chorus pluck,pizzicato,"
           "hyper pluck,pop square,harpsichord,farfisa,glass keys,fm bell,robot voice",
    "bass music": "tempo wobble,reese drift,fold scan bass,wobble table,grind bass,screamer,future pluck,sync table,"
                  "serene growl,rising zip,jungle reese,early wob,eskibeat",
    # rebuilt (13 Dec 2026, John: no drones, dark pads, shimmers or atmospheres): its plucks and arps went to hip hop,
    # trance and kosmische, future bell came from bass music
    "ambient": "dark drone,tubular,harmonic drift,gamelan,chime table,future bell,root drone,black nebula,shimmer veil,"
               "far choir,tidal swell,deep space,tape haze,earth hum,ice crystals,frozen bell,rain glass,night wind",
    "lush pads": "velvet pad,silk strings,aurora pad,choir haze,deep ocean,warm blanket,slow bloom,halo pad,"
                 "dream strings,glacier,warm pad,oxygenic,afterglow,pigment bloom,glass pad,evolve pad,sem swell,"
                 "string machine,poly glass,cs dream,stringer,table scan,sweep pad,vowel pad,neon strings,gate pad,"
                 "trip hop pad,rave strings,uplift pad",
    # the vintage classics, a genre each (13 Dec 2026, John: a Prophet genre): Prophet-, 2600-, Jupiter- and Juno-style
    "prophecy": "prophecy sync,prophecy brass,prophecy pad,prophecy bass,prophecy keys,prophecy arp,prophecy lead,"
                "prophecy horns,prophecy string,prophecy mod,prophecy sweep,prophecy low",
    "two six": "two six zap,two six bass,two six lead,two six ring,two six noise,two six drip",
    "jove": "jove sweep,jove eight sync,jove pluck,jove brass,jove cross mod,jove strings,jove bass,jove arp,jove lead,"
            "jove bells",
    "june": "june bass,june pad,june strings,june pluck,june organ,june arp",
    "fm seven": "seven ep,seven tine,seven bell,seven bass,seven marimba,seven brass,seven clav,seven harp,seven organ",
    "mini": "fat mini,mini bass,mini lead,mini funk,mini whistle,mini sub,mini squelch,mini brass,mini thump,mini wah",
    "obie": "obie brass,obie jump,obie pad,obie strings,obie bass,obie sweep,obie stab,obie sync,obie lead,obie notch",
    "vector": "vector pad,vector choir,vector glass,vector spin,vector bells,vector organ,vector seq,vector drift,"
              "vector air",
}
# The genres before the consolidation: only the reverb rooms (room_of) read them, so every preset keeps its sound.
FLAGSHIP_FIRST = ["chorus pwm pad", "analog strings", "breathy flute", "hollow lead", "cinema brass", "velo keys"]
GENRES_V1 = ["flagship", "anchor arp", "kosmische", "prophecy", "two six", "jove", "june", "fm seven", "mini", "obie", "vector", "80s", "90s", "2000s", "synthwave", "house", "techno", "trance", "hip hop", "pop",
          "bass music", "ambient", "lush pads"]
GENRE_V1 = {
    "flagship": "brass section,three osc bass,chorus pwm pad,tine piano ep,cinema brass,anthem saw,analog strings,"
                "sync scream,warm sub,unison pad,breath pad,hollow lead,bell poly,velvet keys,silk pluck arp,drift lead,"
                "hyper saw,triad lead,band pluck,air pad,swell brass,velo keys,breathy flute,stereo pluck",
    "anchor arp": "acid line,acid fold,dark minimal,night drive,pro bass,mandarin seq,berlin school,midnight disco,"
                  "trance arp,gate arp,anchor pulse,ratchet acid,jump glass,deep anchor,twin layer,swamp seq,octave hop,"
                  "fm ratchet,sync stepper,dragonfly arp",
    "kosmische": "patch cord bass,hollow fifth,mono lead,pocket calc,home computer,autobahnish,equinox arp,"
                 "trans europe,kosmische,sem swell,string machine,sample hold,ring modular,alien,radio waves",
    "synthwave": "sweet dreamer,wave two,synthwave,"
                 "retro arp,italo arp,pulse arp,vapor arp,poly glass,cs dream,blade brass,"
                 "laser zap",
    "house": "one o one,pump saw,string pluck,deep stab,stringer,morph keys,nineties organ,"
             "synth piano,wood mallet",
    "techno": "techno rumble,fold bass,ms twenty,hoover,metal stab,basic scan,tick arp,"
              "wave seq,table scan,organ table,glass scan,digital rain",
    "trance": "supersaw,sync lead,wave lead,euphoria pluck,silk pluck,vowel arp,sweep pad,vowel pad,"
              "crystal shimmer,noise sweep,riser",
    "hip hop": "moog sub,sub pulse,sine lead,tine piano,clav,wurly,vibes,music box,trap bell",
    "pop": "rubber bass,fm bass,lemon magic,chip square,chip twelve,chorus pluck,pizzicato,"
           "hyper pluck,pop square,harpsichord,farfisa,glass keys,fm bell,robot voice",
    "bass music": "tempo wobble,reese drift,fold scan bass,wobble table,grind bass,screamer,future pluck,sync table,"
                  "future bell,serene growl,rising zip",
    "ambient": "harp pluck,serene pluck,kalimba,bubble arp,warm pad,oxygenic,afterglow,pigment bloom,glass pad,evolve pad,"
               "dark drone,pipe organ,tubular,harmonic drift,gamelan,chime table,bubbles",
    # the vintage classics, a genre each (13 Dec 2026, John: a Prophet genre): Prophet-, 2600-, Jupiter- and Juno-style
    "prophecy": "prophecy sync,prophecy brass,prophecy pad,prophecy bass,prophecy keys,prophecy arp,prophecy lead,"
                "prophecy horns,prophecy string,prophecy mod,prophecy sweep,prophecy low",
    "two six": "two six zap,two six bass,two six lead,two six ring,two six noise,two six drip",
    "jove": "jove sweep,jove eight sync,jove pluck,jove brass,jove cross mod,jove strings,jove bass,jove arp,jove lead,"
            "jove bells",
    "june": "june bass,june pad,june strings,june pluck,june organ,june arp",
    "fm seven": "seven ep,seven tine,seven bell,seven bass,seven marimba,seven brass,seven clav,seven harp,seven organ",
    "mini": "fat mini,mini bass,mini lead,mini funk,mini whistle,mini sub,mini squelch,mini brass,mini thump,mini wah",
    "obie": "obie brass,obie jump,obie pad,obie strings,obie bass,obie sweep,obie stab,obie sync,obie lead,obie notch",
    "vector": "vector pad,vector choir,vector glass,vector spin,vector bells,vector organ,vector seq,vector drift,"
              "vector air",
    "80s": "power brass,gated stab,ep eighty,dx bass,new wave lead,neon arp,fm marimba,neon strings,octave bass,orch hit",
    "90s": "rave stab,garage bass,jungle reese,gate pad,dreamhouse,big beat acid,eurodance lead,trip hop pad,"
           "rave strings,goa arp",
    "2000s": "electro buzz,fidget bass,dutch lead,minimal blip,big room stab,uplift pad,eskibeat,early wob,rnb pluck,"
             "electroclash",
    "lush pads": "velvet pad,silk strings,aurora pad,choir haze,deep ocean,warm blanket,slow bloom,halo pad,"
                 "dream strings,glacier",
}
def _genre_of(genres, table):
    of = {}
    for _g, _names in table.items():
        assert _g in genres, _g
        for _n in _names.split(","):
            assert _n not in of, _n
            of[_n] = genres.index(_g)
    return of
_GOF = _genre_of(GENRES, GENRE)
_GOF_V1 = _genre_of(GENRES_V1, GENRE_V1)
assert set(_GOF_V1) <= set(_GOF), set(_GOF_V1) - set(_GOF)   # presets after the consolidation have no old genre

# ---- dragonfly fx: each preset's four wagons (drive, chorus, delay, reverb: how much, 0..100), their characters (drive
# tone, chorus speed, delay repeats, reverb size, 0..100) and the echo's time (0 1/16, 1 1/8 t, 2 1/8, 3 1/4 t, 4 1/8 .,
# 5 1/4, 6 1/4 ., 7 1/2). Dragonfly's preset knob sets them on the sound's dragonfly fx, when it has one.
FX_FIELDS = ["drive", "chorus", "delay", "reverb", "tone", "speed", "repeats", "size", "time"]
FX_CAT = {
    "bass":  (12, 0, 0, 0, 45, 30, 20, 20, 2),
    "lead":  (10, 15, 25, 20, 55, 35, 35, 50, 4),
    "pluck": (0, 15, 30, 25, 55, 30, 40, 45, 4),
    "arp":   (5, 10, 25, 20, 55, 30, 40, 40, 4),
    "pad":   (0, 40, 10, 45, 50, 20, 45, 75, 5),
    "keys":  (5, 25, 0, 25, 50, 45, 30, 40, 4),
    "bell":  (0, 10, 20, 40, 55, 25, 40, 70, 6),
    "fx":    (10, 10, 35, 35, 60, 50, 60, 65, 2),
}
FX_HAND = [
    ("acid line,one o one,acid fold", dict(drive=30, tone=65, delay=20, time=4, repeats=35, reverb=5)),
    ("supersaw,trance arp,euphoria pluck", dict(reverb=35, size=70, delay=30, time=4)),
    ("synthwave,midnight disco,night drive", dict(chorus=35, speed=20, reverb=30, size=60)),
    ("chip square,chip twelve,home computer,pocket calc", dict(drive=0, chorus=0, reverb=10, delay=15, time=2)),
    ("wurly,tine piano,vibes", dict(chorus=30, speed=55, reverb=25)),
    ("berlin school,kosmische,equinox arp,trans europe", dict(delay=35, time=4, repeats=55, reverb=30, size=60)),
    ("hoover,screamer,grind bass,techno rumble", dict(drive=35, tone=60)),
    ("reese drift,serene growl,tempo wobble", dict(drive=20, chorus=0, delay=0, reverb=0)),
    ("dark drone,riser,noise sweep", dict(reverb=60, size=90)),
    ("music box,chime table,glass pad", dict(reverb=45, size=80)),
    ("pipe organ,nineties organ,farfisa,organ table", dict(chorus=30, speed=70)),
]


# Each preset's own train (2026-12-12), chosen by its name and style; the rules above are only for a preset not named
# here. [drive, chorus, delay, reverb, tone, speed, repeats, size, time]; time 0 1/16, 1 1/8 t, 2 1/8, 3 1/4 t, 4 1/8 .,
# 5 1/4, 6 1/4 ., 7 1/2. Basses stay dry where punch matters; arps get echoes that sit in the tempo; pads the room.
FX_TABLE = {
    # bass
    "june bass": [0, 20, 0, 0, 50, 15, 0, 20, 2],          # the Juno's own chorus, slow
    "one o one": [25, 0, 15, 0, 60, 20, 25, 20, 4],
    "acid line": [40, 0, 25, 8, 70, 20, 35, 30, 4],        # squelch through drive, a dotted echo
    "fat mini": [15, 0, 0, 5, 40, 20, 0, 15, 2],
    "patch cord bass": [20, 0, 0, 5, 45, 20, 0, 20, 2],
    "jove sweep": [0, 15, 10, 10, 50, 20, 20, 30, 2],
    "pro bass": [10, 0, 0, 0, 45, 20, 0, 20, 2],
    "moog sub": [10, 0, 0, 0, 35, 20, 0, 20, 2],
    "rubber bass": [10, 10, 0, 0, 50, 30, 0, 20, 2],
    "night drive": [5, 25, 10, 15, 50, 20, 20, 50, 2],     # synthwave: chorus and a little room
    "techno rumble": [35, 0, 15, 20, 40, 20, 40, 60, 0],   # dark drive into a rumbling room
    "tempo wobble": [25, 0, 0, 0, 55, 30, 0, 20, 2],
    "dark minimal": [10, 0, 20, 15, 45, 30, 30, 40, 1],
    "reese drift": [20, 20, 0, 0, 50, 10, 0, 20, 2],
    "pump saw": [10, 15, 0, 10, 55, 20, 0, 40, 2],
    "fold bass": [10, 0, 0, 0, 55, 30, 0, 20, 2],
    "acid fold": [35, 0, 20, 5, 70, 20, 35, 30, 4],
    "fold scan bass": [10, 0, 10, 5, 55, 30, 25, 30, 2],
    "wobble table": [25, 0, 0, 0, 60, 30, 0, 20, 2],
    "sub pulse": [5, 0, 0, 0, 40, 30, 0, 20, 2],
    "grind bass": [40, 0, 0, 0, 60, 30, 0, 20, 2],
    "fm bass": [10, 0, 0, 0, 55, 30, 0, 20, 2],
    # lead
    "prophecy sync": [10, 15, 30, 20, 60, 25, 40, 55, 4],
    "obie brass": [10, 25, 15, 20, 50, 20, 30, 50, 4],
    "hollow fifth": [0, 20, 30, 25, 50, 25, 40, 55, 6],
    "jove eight sync": [10, 20, 25, 20, 60, 25, 35, 50, 4],
    "ms twenty": [30, 0, 25, 15, 65, 25, 35, 40, 4],
    "mono lead": [15, 15, 30, 20, 55, 25, 35, 50, 4],
    "sine lead": [5, 25, 35, 30, 50, 30, 45, 60, 6],
    "pocket calc": [0, 0, 20, 10, 55, 35, 30, 30, 2],
    "lemon magic": [10, 20, 25, 20, 55, 30, 35, 45, 4],
    "home computer": [0, 0, 20, 10, 55, 35, 30, 30, 2],
    "sweet dreamer": [5, 30, 30, 25, 50, 20, 40, 55, 4],
    "wave two": [5, 15, 30, 30, 55, 25, 40, 60, 4],
    "supersaw": [0, 15, 30, 40, 55, 35, 40, 75, 4],
    "synthwave": [5, 40, 30, 35, 55, 15, 40, 65, 4],
    "chip square": [0, 0, 20, 10, 60, 35, 25, 25, 2],
    "chip twelve": [0, 0, 20, 10, 60, 35, 25, 25, 2],
    "sync lead": [20, 10, 30, 25, 65, 30, 40, 50, 4],
    "screamer": [30, 10, 30, 25, 70, 30, 40, 50, 4],
    "wave lead": [5, 20, 35, 35, 55, 25, 45, 65, 6],
    "hoover": [35, 20, 20, 30, 60, 40, 35, 60, 4],
    # pluck
    "jove pluck": [0, 30, 30, 20, 55, 20, 40, 45, 4],
    "chorus pluck": [0, 50, 25, 20, 55, 25, 35, 45, 4],
    "harp pluck": [0, 15, 25, 35, 55, 20, 35, 65, 5],
    "pizzicato": [0, 10, 15, 30, 50, 20, 25, 50, 2],
    "string pluck": [5, 25, 30, 25, 55, 25, 40, 50, 4],
    "euphoria pluck": [0, 20, 35, 40, 60, 30, 45, 75, 4],
    "future pluck": [5, 15, 35, 35, 60, 30, 45, 60, 4],
    "deep stab": [10, 10, 30, 40, 45, 25, 45, 70, 6],      # deep house: a dotted-quarter echo into a room
    "serene pluck": [0, 20, 30, 45, 55, 25, 40, 75, 4],
    "hyper pluck": [15, 10, 30, 25, 70, 40, 35, 45, 0],
    "metal stab": [10, 0, 30, 30, 65, 30, 40, 55, 1],
    "sync table": [15, 10, 30, 25, 65, 30, 40, 50, 4],
    "basic scan": [0, 20, 30, 25, 55, 25, 40, 50, 4],
    "kalimba": [0, 10, 25, 35, 55, 25, 35, 60, 5],
    "pop square": [5, 10, 25, 20, 60, 30, 30, 40, 2],
    "silk pluck": [0, 30, 30, 40, 55, 20, 40, 70, 4],
    # arp
    "retro arp": [10, 25, 25, 15, 55, 20, 40, 40, 4],
    "tick arp": [0, 10, 30, 20, 60, 30, 45, 45, 1],
    "autobahnish": [0, 10, 25, 20, 55, 30, 35, 45, 2],
    "equinox arp": [0, 20, 40, 30, 55, 20, 55, 60, 4],
    "mandarin seq": [5, 15, 35, 25, 55, 25, 50, 55, 4],
    "berlin school": [5, 10, 40, 30, 50, 25, 60, 65, 4],   # long dotted trails
    "midnight disco": [5, 35, 20, 25, 55, 20, 30, 50, 2],
    "trans europe": [0, 10, 35, 25, 55, 25, 50, 55, 4],
    "kosmische": [0, 15, 45, 45, 55, 15, 65, 80, 6],
    "italo arp": [5, 30, 25, 25, 55, 25, 35, 50, 2],
    "pulse arp": [0, 25, 30, 20, 55, 30, 40, 45, 4],
    "vapor arp": [0, 30, 35, 40, 45, 15, 50, 75, 6],
    "vowel arp": [0, 15, 30, 35, 55, 25, 40, 60, 4],
    "trance arp": [0, 15, 35, 40, 60, 30, 50, 75, 4],
    "bubble arp": [0, 10, 30, 30, 55, 30, 45, 55, 1],
    "gate arp": [15, 0, 20, 25, 65, 30, 30, 45, 2],
    "wave seq": [0, 15, 35, 30, 55, 25, 45, 55, 4],
    # pad
    "poly glass": [0, 45, 20, 45, 50, 15, 40, 70, 5],
    "cs dream": [0, 40, 15, 55, 50, 15, 45, 85, 6],         # the big hall of the CS-80's film scores
    "stringer": [0, 60, 0, 40, 50, 20, 30, 70, 5],
    "jove brass": [5, 40, 10, 35, 50, 15, 35, 65, 5],
    "sem swell": [0, 35, 15, 40, 50, 15, 40, 70, 5],
    "warm pad": [0, 50, 10, 45, 45, 10, 40, 75, 5],
    "string machine": [0, 70, 0, 40, 50, 25, 30, 70, 5],    # string machines live on ensemble chorus
    "oxygenic": [0, 40, 25, 50, 50, 15, 50, 80, 6],
    "blade brass": [10, 35, 10, 40, 50, 15, 40, 90, 5],
    "sweep pad": [0, 40, 15, 45, 50, 15, 40, 75, 5],
    "afterglow": [0, 35, 20, 55, 50, 20, 45, 85, 6],
    "table scan": [0, 30, 20, 50, 55, 25, 45, 80, 5],
    "pigment bloom": [0, 35, 20, 45, 55, 20, 45, 85, 6],
    "glass pad": [0, 30, 20, 50, 55, 20, 45, 85, 6],
    "vowel pad": [0, 35, 15, 50, 50, 20, 40, 80, 5],
    "evolve pad": [0, 30, 20, 55, 50, 20, 50, 90, 6],
    "dark drone": [10, 30, 10, 40, 35, 10, 50, 90, 7],
    # keys
    "tine piano": [5, 25, 0, 25, 50, 55, 30, 45, 4],
    "clav": [15, 20, 10, 15, 65, 45, 20, 35, 2],
    "wurly": [15, 30, 0, 20, 55, 60, 30, 40, 4],
    "harpsichord": [0, 10, 0, 30, 55, 30, 30, 50, 4],
    "farfisa": [10, 35, 0, 20, 60, 75, 30, 40, 4],         # a fast chorus for the organ's wobble
    "vibes": [0, 25, 0, 30, 50, 60, 30, 50, 4],
    "glass keys": [0, 25, 20, 35, 55, 35, 35, 60, 4],
    "morph keys": [5, 25, 20, 30, 55, 35, 35, 55, 4],
    "nineties organ": [10, 35, 0, 30, 60, 70, 30, 50, 4],
    "organ table": [5, 35, 0, 30, 55, 70, 30, 50, 4],
    "pipe organ": [0, 15, 0, 55, 50, 20, 30, 95, 4],        # a church: the biggest room, no wobble
    "synth piano": [0, 25, 15, 30, 55, 30, 35, 50, 4],
    # bell
    "tubular": [0, 0, 10, 50, 55, 20, 35, 90, 6],
    "music box": [0, 15, 15, 45, 55, 20, 40, 75, 6],
    "fm bell": [0, 15, 25, 45, 55, 20, 45, 75, 6],
    "wood mallet": [0, 10, 20, 35, 55, 25, 40, 55, 4],
    "future bell": [0, 15, 30, 45, 60, 25, 45, 75, 4],
    "harmonic drift": [0, 25, 30, 45, 55, 15, 50, 80, 6],
    "crystal shimmer": [0, 30, 30, 50, 55, 20, 50, 85, 6],
    "trap bell": [0, 0, 20, 35, 55, 25, 30, 60, 4],
    "glass scan": [0, 20, 30, 45, 55, 20, 45, 75, 4],
    "gamelan": [0, 10, 20, 45, 55, 20, 40, 75, 6],
    "chime table": [0, 20, 25, 50, 55, 20, 45, 85, 6],
    # fx
    "two six zap": [10, 0, 35, 25, 60, 30, 55, 55, 2],
    "sample hold": [5, 10, 40, 30, 55, 30, 55, 60, 2],
    "ring modular": [10, 10, 35, 35, 60, 40, 55, 65, 1],
    "jove cross mod": [10, 20, 30, 35, 60, 30, 50, 65, 4],
    "laser zap": [15, 0, 40, 30, 65, 30, 60, 60, 0],
    "bubbles": [0, 15, 35, 35, 55, 30, 55, 65, 1],
    "alien": [10, 25, 35, 40, 60, 60, 55, 70, 3],
    "noise sweep": [10, 15, 20, 45, 55, 20, 45, 95, 5],
    "radio waves": [20, 15, 35, 35, 75, 50, 55, 65, 2],     # crunchy and thin, like a far-off station
    "serene growl": [30, 0, 0, 10, 60, 30, 0, 40, 2],
    "rising zip": [10, 0, 40, 35, 65, 30, 60, 60, 0],
    "digital rain": [5, 10, 15, 20, 60, 30, 35, 60, 1],
    "riser": [10, 20, 30, 50, 55, 20, 55, 100, 5],
    "robot voice": [25, 0, 25, 25, 70, 40, 40, 50, 2],
}


# ---- retired (13 Dec 2026, John: "audit df presets again and delete sub par or similar ones"): near-twins by sound
# (rendered and compared: spectrum and loudness contour; and settings). Each keeps its number and plays its twin, so a
# saved sound still opens; the genre knob no longer lands on it. Its settings stay above, unused.
RETIRED = {
    "silk strings": "jove strings",      # the same two detuned saws and filter
    "rave stab": "orch hit",             # the same detuned stab
    "prophecy brass": "jove brass",
    "pulse arp": "chorus pluck",         # both a pulse-width pluck
    "ep eighty": "tine piano ep",        # the flagship tine piano does it better
    "neon arp": "deep stab",
    "retro arp": "jove arp",
    "prophecy bass": "pro bass",
    "twin layer": "dragonfly arp",
    "fm marimba": "wood mallet",
}

# ---- the reverb's size (13 Dec 2026): dragonfly fx's top half of size now reaches much longer (up to ~15 s heard). Every
# preset's size is first moved to the size that keeps its old length (tools/reverb_rt.txt, measured), then the genres
# that want a big room get at least their length (John: "some need to be large depending on genre and era, like 80s and
# 90s"): the rest keep the room they had.
import os as _os
_RT_OLD, _RT_NEW = [], []
for _l in open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "reverb_rt.txt")):
    if _l.startswith("#"): continue
    _i, _a, _b = _l.split(); _RT_OLD.append(float(_a)); _RT_NEW.append(float(_b))
def _size_for(rt):
    return next((i for i, t in enumerate(_RT_NEW) if t >= rt - 1e-9), 100)
ROOM = {"80s": 4.5, "90s": 6.0, "lush pads": 11.0, "ambient": 9.0, "trance": 6.0, "synthwave": 4.0, "flagship": 5.0,
        "kosmische": 4.0}
ROOM_CAT = {"pad": 1.0, "lead": 0.6, "bell": 0.8, "keys": 0.5, "pluck": 0.5, "arp": 0.45, "fx": 0.8, "bass": 0.0}
ROOM_WET = {"pad": 45, "lead": 25, "bell": 35, "keys": 25, "pluck": 25, "arp": 22, "fx": 35, "bass": 0}
# ---- the release (13 Dec 2026, John: the unit's T2 envelope is the sound's, not the preset's; set it once to instant
# attack, full sustain and a long release, and each preset ends by its own). By kind, 60 dB down in: arp and bass ~90 ms,
# pluck ~200 ms, lead ~330 ms, keys ~420 ms, fx ~0.9 s, bell ~1.1 s, pad ~1.8 s; lush pads and ambient's pads and bells
# longer.
RELEASE_CAT = {"arp": 45, "bass": 45, "pluck": 55, "lead": 62, "keys": 65, "fx": 75, "bell": 78, "pad": 84}
RELEASE_HAND = {}
# The pads' own swell and tail (John 13 Dec 2026: the lush pads all had the same ~3 s release and attacks bunched at
# 80-300 ms, so they sounded alike). Each now has its own: (level attack, release), attack on the attack scale (50 ~80 ms,
# 70 ~0.5 s, 80 ~1.2 s, 90 ~3 s), release on the decay scale (80 ~1.3 s, 90 ~2.8 s, 100 ~6 s, 60 dB down).
PAD_SHAPE = {
    "velvet pad": (66, 92), "aurora pad": (78, 97), "choir haze": (72, 94), "deep ocean": (85, 100),
    "warm blanket": (62, 88), "slow bloom": (90, 100), "halo pad": (75, 96), "dream strings": (68, 90),
    "glacier": (88, 100), "warm pad": (58, 85), "oxygenic": (50, 82), "afterglow": (70, 98), "pigment bloom": (64, 86),
    "glass pad": (45, 84), "evolve pad": (80, 99), "sem swell": (76, 88), "string machine": (54, 84),
    "poly glass": (0, 80), "cs dream": (66, 92), "stringer": (50, 80), "table scan": (30, 78), "sweep pad": (70, 93),
    "vowel pad": (60, 90), "neon strings": (56, 86), "gate pad": (0, 70), "trip hop pad": (40, 82),
    "rave strings": (45, 84), "uplift pad": (52, 95),
    # ambient's
    "root drone": (82, 100), "black nebula": (86, 100), "shimmer veil": (76, 98), "far choir": (78, 97),
    "tidal swell": (84, 100), "deep space": (80, 99), "tape haze": (72, 94), "earth hum": (82, 100),
    "night wind": (80, 100), "dark drone": (78, 100),
}
RELEASE_HAND.update({"ice crystals": 96, "frozen bell": 98, "rain glass": 90})
# ambient's new presets: their own reverb, seconds (the old presets' rooms come from GENRE_V1)
ROOM_NEW = {"root drone": 12.0, "black nebula": 13.0, "shimmer veil": 14.0, "far choir": 12.0, "tidal swell": 12.0,
            "deep space": 13.0, "tape haze": 9.0, "earth hum": 10.0, "ice crystals": 12.0, "frozen bell": 13.0,
            "rain glass": 10.0, "night wind": 12.0}
def release_of(d):
    if d["name"] in RELEASE_HAND: return RELEASE_HAND[d["name"]]
    r = RELEASE_CAT[d["cat"]]
    g = GENRES[_GOF[d["name"]]]
    if g == "lush pads": r = 90
    elif g == "ambient" and d["cat"] in ("pad", "bell"): r = 86
    return r


def room_of(d, f):
    f = list(f)
    f[7] = _size_for(_RT_OLD[f[7]])
    g = GENRES_V1[_GOF_V1[d["name"]]] if d["name"] in _GOF_V1 else None   # the old genres: rooms unchanged
    want = ROOM_NEW.get(d["name"], ROOM.get(g, 0) * ROOM_CAT[d["cat"]])
    if f[3] == 0 and g not in ("80s", "90s", "lush pads"): want = 0   # a preset made dry stays dry, but in those eras
    if want > _RT_NEW[f[7]]:
        f[7] = _size_for(want)
        f[3] = max(f[3], ROOM_WET[d["cat"]])
    if _RT_NEW[f[7]] > 7.0: f[3] = min(f[3], 34)   # a long tail builds up: less of it keeps the level
    return f


def fx_of(d):
    f = dict(zip(FX_FIELDS, FX_CAT[d["cat"]]))
    if d["group"] == "classic": f["chorus"] = min(100, f["chorus"] + 10 if f["chorus"] else 0); f["speed"] = max(0, f["speed"] - 10); f["reverb"] = max(0, f["reverb"] - 5)
    elif d["group"] == "pioneers": f["drive"] = min(100, f["drive"] + 5)
    else: f["reverb"] = min(100, f["reverb"] + 10 if f["reverb"] else 0); f["delay"] = min(100, f["delay"] + 5 if f["delay"] else 0)
    for names, kw in FX_HAND:
        if d["name"] in names.split(","): f.update(kw)
    if d["name"] in FX_TABLE: return list(FX_TABLE[d["name"]])
    return [f[k] for k in FX_FIELDS]


FX_TABLE.update({   # flagship: each its room
    "brass section": [5, 25, 10, 35, 50, 20, 30, 65, 4], "chorus pwm pad": [0, 60, 0, 35, 50, 20, 30, 70, 5],
    "tine piano ep": [0, 35, 10, 25, 50, 45, 30, 45, 4], "cinema brass": [0, 20, 15, 70, 45, 15, 45, 95, 6],
    "anthem saw": [0, 20, 35, 45, 55, 30, 45, 80, 4], "analog strings": [0, 55, 0, 50, 50, 15, 30, 80, 5],
    "unison pad": [0, 30, 20, 60, 50, 15, 45, 90, 6], "breath pad": [0, 25, 15, 60, 45, 15, 45, 90, 6],
    "drift lead": [15, 20, 30, 30, 55, 20, 40, 60, 4], "three osc bass": [15, 0, 0, 0, 40, 20, 0, 20, 2],
})
FX_TABLE.update({   # the new ones (2026-12-13) given by hand; the rest by the rules above
    "june pad": [0, 55, 0, 30, 50, 20, 30, 60, 5], "june strings": [0, 60, 0, 30, 50, 25, 30, 65, 5],
    "june pluck": [0, 45, 25, 20, 55, 25, 35, 45, 4], "june organ": [0, 40, 0, 20, 50, 60, 30, 40, 4],
    "june arp": [10, 40, 25, 15, 55, 25, 35, 40, 4], "velvet pad": [0, 35, 15, 60, 50, 15, 45, 85, 6],
    "glacier": [0, 20, 20, 65, 55, 15, 50, 90, 7], "deep ocean": [0, 20, 10, 60, 40, 15, 45, 90, 6],
    "gate pad": [0, 10, 25, 40, 55, 20, 40, 70, 4], "jungle reese": [20, 15, 0, 0, 50, 10, 0, 20, 2],
    "big beat acid": [40, 0, 20, 5, 70, 20, 35, 30, 4], "dutch lead": [25, 0, 20, 30, 65, 30, 35, 60, 4],
    "orch hit": [10, 0, 10, 45, 55, 20, 30, 75, 5], "ep eighty": [0, 40, 15, 25, 50, 40, 30, 45, 4],
    "power brass": [10, 25, 15, 30, 55, 20, 30, 60, 4], "gated stab": [5, 15, 20, 45, 55, 25, 35, 55, 1],
})
for _n in _NEW:
    if _n not in FX_TABLE:
        _d = next(x for x in P if x["name"] == _n)
        _f = dict(zip(FX_FIELDS, FX_CAT[_d["cat"]]))
        FX_TABLE[_n] = [_f[k] for k in FX_FIELDS]
assert all(x["name"] in FX_TABLE for x in P), [x["name"] for x in P if x["name"] not in FX_TABLE]
assert all(n in [x["name"] for x in P] and len(v) == 9 for n, v in FX_TABLE.items())
for _names, _kw in FX_HAND:
    for _n in _names.split(","): assert any(x["name"] == _n for x in P), _n


# Echo times spread out by kind: 0 1/16, 1 1/8 t, 2 1/8, 3 1/4 t, 4 1/8 ., 5 1/4, 6 1/4 ., 7 1/2. Neighbours in the list differ.
TIME_POOLS = {"bass": [2, 4, 5, 1], "lead": [4, 6, 5, 1, 2, 7], "pluck": [0, 1, 2, 4, 3, 6, 5], "arp": [0, 1, 4, 2, 6, 3, 5],
              "pad": [5, 6, 7, 4, 3, 6], "keys": [4, 5, 1, 6, 2, 3], "bell": [6, 3, 5, 7, 1, 4], "fx": [7, 6, 0, 5, 3, 1, 2]}
# Reverb kept for pads, drones and fx: other kinds get a small room. cat: (scale %, most reverb, most size)
REV_RULE = {"bass": (30, 6, 30), "lead": (40, 15, 45), "pluck": (35, 12, 40), "arp": (35, 12, 40), "keys": (50, 20, 50),
            "bell": (60, 30, 70), "pad": (80, 45, 85), "fx": (70, 40, 85)}
for _x in P:
    _sc, _mx, _sz = REV_RULE[_x["cat"]]
    _f = FX_TABLE[_x["name"]]
    _f[3] = min(_mx, _f[3] * _sc // 100)
    _f[7] = min(_f[7], _sz)

_seen = {}
for _x in P:
    _i = _seen.get(_x["cat"], 0); _seen[_x["cat"]] = _i + 1
    _pool = TIME_POOLS[_x["cat"]]
    FX_TABLE[_x["name"]][8] = _pool[_i % len(_pool)]


# Each preset gets one or two defining effects, or none, by kind (profiles are [drive, chorus, delay, reverb, tone, speed, repeats, size]).
# Presets whose hand-made table had real drive (30 or more: acid, screamer and the like) keep that drive.
PROF = {
    "dry": [0, 0, 0, 0, 50, 20, 30, 30],
    "dly": [0, 0, 32, 0, 50, 20, 38, 30],
    "dlylo": [0, 0, 16, 6, 45, 20, 28, 30],
    "dlylong": [0, 0, 30, 8, 40, 20, 55, 40],
    "cho": [0, 45, 0, 0, 50, 22, 30, 30],
    "chosoft": [0, 25, 0, 6, 50, 15, 30, 35],
    "chodly": [0, 30, 24, 0, 50, 25, 32, 30],
    "rvb": [0, 0, 0, 22, 50, 20, 30, 45],
    "rvbbig": [0, 10, 0, 42, 50, 15, 30, 85],
    "drv": [26, 0, 0, 0, 58, 20, 30, 30],
    "drvdly": [20, 0, 22, 0, 62, 20, 34, 30],
    "wide": [0, 38, 0, 22, 50, 14, 30, 60],
    "dlyrvb": [0, 0, 24, 24, 45, 20, 40, 60],
}
PROF_POOLS = {
    "bass": ["dry", "drv", "dry", "drvdly", "chosoft", "dry", "drv"],
    "lead": ["dly", "drv", "chodly", "dry", "dlylo", "drvdly", "cho", "dlylong"],
    "pluck": ["dly", "dry", "chosoft", "dlylo", "dry", "rvb", "chodly", "dlylong", "cho"],
    "arp": ["dly", "dlylo", "dry", "chodly", "dlylong", "drvdly", "dry", "dly"],
    "keys": ["cho", "rvb", "dry", "chodly", "chosoft", "dlylo", "dry"],
    "pad": ["wide", "cho", "rvbbig", "chosoft", "wide", "dlyrvb", "dry", "rvb"],
    "bell": ["rvb", "dly", "chosoft", "dlylo", "rvbbig", "dlyrvb"],
    "fx": ["rvbbig", "dlylong", "drv", "cho", "dry", "dlyrvb", "wide", "dly"],
}
_seen2 = {}
for _x in P:
    _i = _seen2.get(_x["cat"], 0); _seen2[_x["cat"]] = _i + 3 if False else _i + 1
    _pool = PROF_POOLS[_x["cat"]]
    _f = FX_TABLE[_x["name"]]
    _drive = _f[0] if _f[0] >= 30 else None
    _prof = PROF[_pool[(_i * 3 + len(_x["name"])) % len(_pool)]]
    _f[0:8] = _prof
    if _drive is not None: _f[0] = _drive
    if _f[2] == 0: _f[8] = 4

def morph_of(d):
    m = {k: 0 for k in MORPH_FIELDS}
    if d["name"] in HAND:
        m.update(HAND[d["name"]]); return m
    m.update(LEAD[d["colour"]])
    pluck = d.get("morph_pluck", d["adec"] <= 45 and d["asus"] <= 20)
    pad = d["adec"] >= 70 and d["asus"] >= 50
    fm = d["mode"] == "fm"
    one_osc = d["mode"] == "analog" and d["mix2"] == 0
    if one_osc and m["det"]: m["fold"], m["det"] = max(m["fold"], 40), 0   # one oscillator: detune does nothing; fold
    extra = {}
    if pluck:
        # a pluck: left short, tight and dark; right longer, open and harmonically richer (fold and drive start at 0,
        # so they only add to the right and the left stays clean)
        extra = dict(adec=24, fdec=20, env=10, cut=4, fold=35, drive=30)
        if m["pw"]: m["pw"] = 35
        if m["det"]: m["det"] = 60
        if m["fold"]: m["fold"] = 60
        if m["drive"]: m["drive"] = 60
    elif pad: extra = dict(env=10, fdec=12, cut=6)                           # still to opening up
    elif fm: extra = dict(adec=14)
    else: extra = dict(env=8, cut=3, drive=10)                               # softer to pushed
    if d["cut"] <= 64 and not fm: extra["sub"] = 25; extra["drive"] = max(extra.get("drive", 0), 20)   # a bass: more weight
    if d["res"] >= 60: extra["drive"] = max(extra.get("drive", 0), 20); extra["env"] = max(extra.get("env", 0), 10)   # acid
    if pad and d["wob"] == 0 and d["colour"] != "wobble": extra["wob"] = 15  # a slow movement in a pad
    if fm and d["colour"] != "fold": extra["fold"] = max(extra.get("fold", 0), 10)
    for k, v in extra.items():
        if m[k] == 0: m[k] = v
    return m


def c(v):
    return '"' + v + '"' if isinstance(v, str) and not v.isidentifier() else str(v)


# ---- the engine's upgrades put to use (2026-12-13, later): presets that gain an attack, a band-pass or high-pass
# filter, warmth, velocity, the second LFO (delayed vibrato), a third oscillator, five saws or the wide spread.
# Levels are matched again after (tests/render_test.cpp suggests them; the new level is the one given here).
UPGRADE = {
    # pads: a slow attack; supersaw pads five saws spread wide; string pads a delayed ensemble vibrato
    "warm pad": dict(aatk=58, saws5=1, wide=70, lmix=0), "afterglow": dict(aatk=60, saws5=1, wide=75, lmix=0),
    "pigment bloom": dict(aatk=56, wide=60), "velvet pad": dict(aatk=61, saws5=1, wide=80, lmix=0),
    "deep ocean": dict(aatk=62, saws5=1, wide=85), "halo pad": dict(aatk=61, saws5=1, wide=80, lmix=0),
    "uplift pad": dict(aatk=52, saws5=1, wide=70), "unison pad": dict(aatk=58, saws5=1, wide=90),
    "dark drone": dict(aatk=60, wide=60, warm=25),
    "cs dream": dict(aatk=55, fatk=55), "sem swell": dict(aatk=52, fatk=60), "oxygenic": dict(aatk=50),
    "sweep pad": dict(aatk=56), "warm blanket": dict(aatk=60, warm=20), "slow bloom": dict(aatk=64, fatk=72),
    "chorus pwm pad": dict(aatk=55), "breath pad": dict(aatk=59, fatk=60, fmode=30),
    "prophecy pad": dict(aatk=54, fatk=50), "june pad": dict(aatk=55),
    "string machine": dict(aatk=53, l2rate=80, l2vib=10, l2fade=66), "stringer": dict(aatk=50, l2rate=80, l2vib=8, l2fade=66),
    "jove strings": dict(aatk=55, l2rate=78, l2vib=10, l2fade=66), "june strings": dict(aatk=55, l2rate=80, l2vib=9, l2fade=66),
    "analog strings": dict(aatk=56, l2rate=79, l2vib=10, l2fade=68), "dream strings": dict(aatk=60, l2rate=78, l2vib=10, l2fade=70),
    "neon strings": dict(aatk=53, l2rate=80, l2vib=9, l2fade=64), "rave strings": dict(aatk=45),
    # brass: the filter swells in a little after the level, and the mixer runs warm
    "obie brass": dict(fatk=45, aatk=28, warm=30), "jove brass": dict(fatk=50, aatk=32, warm=25),
    "blade brass": dict(fatk=55, aatk=40, warm=25), "power brass": dict(fatk=42, aatk=26, warm=35, w3="saw", det3=14, mix3=30, lmix=0),
    "brass section": dict(fatk=48, aatk=30, warm=35, w3="saw", det3=16, mix3=30, lmix=0), "cinema brass": dict(fatk=60, aatk=50, warm=30),
    # leads: a delayed vibrato on the classic monos; supersaw leads five saws, spread
    "mono lead": dict(l2rate=82, l2vib=14, l2fade=60, warm=20), "two six lead": dict(l2rate=82, l2vib=14, l2fade=60),
    "jove lead": dict(l2rate=80, l2vib=14, l2fade=62), "new wave lead": dict(l2rate=82, l2vib=12, l2fade=64, w3="sqr", semi3=12, mix3=20),
    "hollow lead": dict(l2rate=80, l2vib=16, l2fade=58, fmode=25), "drift lead": dict(l2rate=82, l2vib=12, l2fade=66, warm=25),
    "sine lead": dict(l2rate=84, l2vib=16, l2fade=56), "synthwave": dict(warm=25, vcut=25),
    "supersaw": dict(saws5=1, wide=55), "anthem saw": dict(saws5=1, wide=70), "eurodance lead": dict(saws5=1, wide=45),
    "hoover": dict(saws5=1),
    # plucks: band-pass and high-pass colours, the cutoff following the key's strength
    "chorus pluck": dict(fmode=20, vcut=30), "harp pluck": dict(fmode=30, vcut=25, vamp=25), "pizzicato": dict(fmode=20, vamp=30),
    "string pluck": dict(vcut=30), "minimal blip": dict(vcut=35), "pop square": dict(vcut=30),
    "june pluck": dict(vcut=35, vamp=20), "jove pluck": dict(vcut=35, vamp=20), "two six drip": dict(fmode=25),
    "euphoria pluck": dict(saws5=1, wide=55, vcut=25, lmix=0), "silk pluck": dict(wide=45, vcut=25),
    "big room stab": dict(saws5=1, wide=50), "dreamhouse": dict(fmode=30, vcut=30), "deep stab": dict(warm=25, vcut=30),
    # arps: velocity on the cutoff and the level, so Anchor Arp's accents speak
    **{n: dict(vcut=30, vamp=20) for n in ["tick arp", "autobahnish", "equinox arp", "mandarin seq", "berlin school",
        "midnight disco", "trans europe", "italo arp", "prophecy arp", "jove arp", "june arp", "goa arp", "anchor pulse",
        "swamp seq", "octave hop", "dragonfly arp", "gate arp"]},
    "vapor arp": dict(vcut=30, vamp=20, wide=40), "trance arp": dict(vcut=30, vamp=20),
    "silk pluck arp": dict(vcut=30, vamp=20, wide=50),
    # bass: warmth, a real third oscillator
    "fat mini": dict(warm=35, w3="saw", det3=8, mix3=25), "three osc bass": dict(w3="saw", semi3=-12, det3=5, mix3=30, warm=25),
    "moog sub": dict(warm=25), "warm sub": dict(warm=30), "techno rumble": dict(warm=30), "pro bass": dict(warm=20, vcut=25),
    "acid line": dict(vcut=20), "one o one": dict(vcut=20), "jove bass": dict(warm=25), "octave bass": dict(warm=20),
    # keys and bells: velocity
    "tine piano": dict(vamp=40), "wurly": dict(vamp=40), "synth piano": dict(vamp=40, vcut=35), "velvet keys": dict(vamp=40, vcut=35),
    "clav": dict(vamp=30, vcut=40, fmode=20), "harpsichord": dict(vamp=20, fmode=20), "tine piano ep": dict(vamp=45),
    "music box": dict(vamp=30), "vibes": dict(vamp=35), "bell poly": dict(vamp=30),
    # effects: the high-pass for rises and zaps
    "noise sweep": dict(fmode=90), "riser": dict(fmode=70, wide=80), "rising zip": dict(vcut=30), "laser zap": dict(vcut=30),
}
for _n, _u in UPGRADE.items():
    _d = next(x for x in P if x["name"] == _n)
    for _k in _u: assert _k in DEFAULT, _k
    _d.update(_u)
# the unit's budget: a voice may carry at most two of the costly extras (five saws, the spread, the wavetable layer,
# a third oscillator, warm, a band/high-pass on four poles), so no preset costs much more than the heaviest before them
for _d in P:
    _heavy = [k for k, on in [("saws5", _d["saws5"] and _d["mode"] == "super"), ("wide", _d["wide"] and _d["mode"] == "super"),
              ("layer", _d["lmix"] and _d["mode"] != "wave"), ("three", _d["mix3"] and _d["mode"] == "analog"),
              ("warm", _d["warm"]), ("mode4", _d["fmode"] and _d["poles"] >= 4)] if on]
    assert len(_heavy) <= 2, (_d["name"], _heavy)
# their levels, matched again (tests/render_test.cpp's suggestion, for these and the presets made for the upgrades)
import os as _os
_lp = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "upgrade_levels.txt")
if _os.path.exists(_lp):
    for _line in open(_lp):
        _n, _l = _line.rstrip("\n").split("\t")
        _d = next(x for x in P if x["name"] == _n)
        _L = int(_l)
        if _L > 120 and _d["fmode"]:   # more than the level reaches: the filter's make-up carries the rest
            _x = _L / 120.0 if _d["poles"] < 4 else (_L / 120.0) ** 0.5   # (four poles: made up at both stages)
            _d["mk"] = min(124, int(-(-32 * _x // 1))); _g = _d["mk"] / 32.0
            _L = int(round(_L / (_g if _d["poles"] < 4 else _g * _g)))
        _d["level"] = max(4, min(127, _L))

# one loudness for all (13 Dec 2026, John: some presets very quiet): tools/level_norm.txt holds a factor for each
# preset's level (and its morph trims), measured as a player hears it (tools: see HANDOFF.md, "Levels evened").
_np = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "level_norm.txt")
NORM = {}
if _os.path.exists(_np):
    for _line in open(_np):
        _n, _f = _line.rstrip("\n").split("\t"); NORM[_n] = float(_f)
def _norm(_d):
    _f = NORM.get(_d["name"], 1.0)
    if _f != 1.0:
        _L = _d["level"] * _f
        if _d["mk"] != 32 or (_L > 120 and _d["fmode"]):   # a band/high-pass: the make-up carries what the level can't
            _g = (_d["mk"] / 32.0) * (1 if _d["poles"] < 4 else _d["mk"] / 32.0)
            _E = _L * _g
            _x = _E / 120.0 if _d["poles"] < 4 else (_E / 120.0) ** 0.5
            _d["mk"] = max(32, min(124, int(-(-32 * _x // 1)))); _g = _d["mk"] / 32.0
            _L = _E / (_g if _d["poles"] < 4 else _g * _g)
        _d["level"] = max(2, min(127, int(round(_L))))
for _d in P: _norm(_d)

# ---- analog drift (2026-12-13): each note a little off in pitch and cutoff, the oscillators wandering slowly against
# each other (synth.h). A preset that does not set it takes its era's: classic 35, pioneers 25, modern 10.
DRIFT_ERA = {"classic": 35, "pioneers": 25, "modern": 10}
for _d in P:
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]


def main():
    out = ["// Written by tools/gen_presets.py; do not edit by hand.", "#pragma once",
           f"enum {{ kPresetCount = {len(P)} }};", "const Preset kPresets[kPresetCount] = {"]
    for d in P:
        vals = [f'"{d["name"]}"']
        for f in FIELDS:
            v = d[f]
            vals.append(ENUMS[f][v] if f in ENUMS else str(v))
        out.append("    {" + ", ".join(vals) + "},")
    out.append("};")
    # level trims from the last measurement (tests/render_test.cpp writes tools/morph_levels.txt: each preset's peak at
    # the left and right ends against the middle); folded into the trims already there, so running again converges
    import os
    trims = {}
    tp = os.path.join(os.path.dirname(os.path.abspath(__file__)), "morph_trims.txt")
    if os.path.exists(tp):
        for line in open(tp):
            n, l, r = line.rstrip("\n").split("\t"); trims[n] = (int(l), int(r))
    lp = os.path.join(os.path.dirname(os.path.abspath(__file__)), "morph_levels.txt")
    if os.path.exists(lp) and os.environ.get("DF_TRIM"):
        for line in open(lp):
            n, l, r = line.rstrip("\n").split("\t"); l, r = float(l), float(r)
            d = next(x for x in P if x["name"] == n)
            tl, tr = trims.get(n, (0, 0))
            _fn = NORM.get(n, 1.0)
            def fix(t, ratio):   # (in the trims' own scale, before the level's factor)
                now = d["level"] + t * _fn
                want = now / ratio if ratio > 0.05 else now * 3
                return max(-120, min(127, int(round((want - d["level"]) / _fn))))
            trims[n] = (fix(tl, l), fix(tr, r))
        with open(tp, "w") as f:
            for n, (l, r) in trims.items(): f.write("%s\t%d\t%d\n" % (n, l, r))
    out.append("const Morph kMorphs[kPresetCount] = {")
    for d in P:
        m = morph_of(d)
        m.update(MORPH_SHINE.get(d["name"], {}))
        tl, tr = trims.get(d["name"], (0, 0))
        _f = NORM.get(d["name"], 1.0)   # the trims scale with the level
        tl, tr = max(-120, min(127, int(round(tl * _f)))), max(-120, min(127, int(round(tr * _f))))
        cv = dict(CURVE_DEFAULT); cv.update(CURVE_HAND.get(d["name"], {}))
        word = sum(CURVES[cv[k]] << (2 * i) for i, k in enumerate(MORPH_FIELDS))
        vals = [m[k] for k in MORPH_FIELDS] + [tr, tl, "0x%06xu" % word]
        out.append("    {" + ", ".join(str(v) for v in vals) + "},   // " + d["name"])
    out.append("};")
    names = ", ".join(f'"{d["name"]}"' for d in P)
    out.append("const FxSet kFx[kPresetCount] = {   // " + ", ".join(FX_FIELDS))
    for d in P:
        out.append("    {" + ", ".join(str(v) for v in FX_FINAL[d["name"]]) + "},   // " + d["name"])
    out.append("};")
    out.append("// each preset's own release after the key goes up, 0..100 on the decay scale (60 dB in 3 ms .. 6 s): the engine")
    out.append("// fades by it itself, so with the sound's T2 at instant attack, full sustain and a long release every preset ends as made")
    out.append("const unsigned char kRelease[kPresetCount] = {" + ", ".join(str(release_of(d)) for d in P) + "};")
    missing = [d["name"] for d in P if d["name"] not in _GOF]
    assert not missing and len(_GOF) == len(P), (missing, set(_GOF) - set(d["name"] for d in P))
    out.append("enum { kGenreCount = %d };" % len(GENRES))
    out.append("enum { kArpGenre = %d };   // the anchor arp genre: its presets keep the arp controls (synth.h arp_controls)" % GENRES.index("anchor arp"))
    out.append("enum { kJuneGenre = %d };   // the june genre: its presets' chorus spreads the lows too (fx.h, synth.h chorus_full)" % GENRES.index("june"))
    out.append("const char* const kGenreNames[kGenreCount] = {" + ", ".join('"%s"' % g for g in GENRES) + "};")
    out.append("const u8 kGenreOf[kPresetCount] = {" + ", ".join(str(_GOF[d["name"]]) for d in P) + "};")
    idx = {d["name"]: i for i, d in enumerate(P)}
    for n, t in RETIRED.items(): assert n in idx and t in idx and t not in RETIRED, (n, t)
    out.append("// a retired preset's number plays its twin (saved sounds keep working); the knob never lands on it")
    out.append("const unsigned short kAlias[kPresetCount] = {" + ", ".join(str(idx[RETIRED.get(d["name"], d["name"])]) for d in P) + "};")
    live = [i for i, d in enumerate(P) if d["name"] not in RETIRED]
    # (14 Dec 2026, John: "reorder flagship presets ... the first 6 should be the best like chorus pwm pad, analog strings,
    # breathy flute, hollow lead, cinema brass") those first, then the rest as before. Only the knob's order: numbers stay.
    lead = {n: k for k, n in enumerate(FLAGSHIP_FIRST)}
    order = sorted(live, key=lambda i: (_GOF[P[i]["name"]], lead.get(P[i]["name"], len(lead)), CATS.index(P[i]["cat"]),
                                        _ERA.index(P[i]["group"]), i))
    out.append("// the presets of each genre in preset order, and where each genre starts in that list")
    out.append("const unsigned short kGenreList[kPresetCount] = {" + ", ".join(str(i) for i in order) + "};")
    out.append("enum { kDefaultPreset = %d };   // a Dragonfly just picked starts on the flagship genre's first (%s)" % (order[0], P[order[0]]["name"]))
    starts, at = [], 0
    for g in range(len(GENRES)):
        starts.append(at); at += sum(1 for i in live if _GOF[P[i]["name"]] == g)
    starts.append(at)
    out.append("const unsigned short kGenreStart[kGenreCount + 1] = {" + ", ".join(map(str, starts)) + "};")
    print("\n".join(out))


# the basses an octave down (13 Dec 2026, John): the oscillators sound an octave below the key, the filter as tuned
for _d in P:
    if _d["cat"] == "bass": _d["oct"] = -1


# the pads' own swell and tail (PAD_SHAPE above), last, over every rule and upgrade before
for _d in P:
    if _d["name"] in PAD_SHAPE:
        _d["aatk"], RELEASE_HAND[_d["name"]] = PAD_SHAPE[_d["name"]]


# ---- SHINE (14 Dec 2026, John: "make the presets shine and unique to each other, using the fx train and envelopes").
# tools/bench.py scores every preset against what a good sound of its kind and the famous sound it is named after
# measure like (tests/bench.cpp); this part is the rework it led to, applied last, over everything above:
#  1. REWORK: the famous sounds rebuilt by hand from public descriptions (no one's patch data). The DX7-style ones use
#     FM's second operator pair (synth.h: semi3/det3/mix3 its carrier, fmr2/fmi2 its modulator, ftk its fall).
#  2. FX_FINAL: every preset's dragonfly fx chosen from its genre's flavour and its role (bass, lead, short notes, keys,
#     wide, ringing, fx), the presets of a genre taking turns at three variations so neighbours differ; this replaces the
#     rotating profiles above, which left 67 presets with no effect at all (and most pads mono).
#  3. tools/shine.txt: the auto-tuner's nudges (tools/shine.py: bench, nudge what misses, again), one per line
#     "name<TAB>field<TAB>value" (a preset field, or fx.<drive|chorus|delay|reverb|tone|speed|repeats|size|time>).
REWORK = {
    # DX7 E.PIANO 1, the ballad piano: a round 1:1 body and a ratio-14 tine that rings briefly over it, one pair a few
    # cents off the other; soft keys dull, hard keys bell-like (velocity on the modulators); chorus and a plate
    # the tine pushed forward: the "bell piano" side of E.PIANO 1
    "seven tine": dict(mode="fm", fmr=1, fmi=8, mix3=58, semi3=0, det3=3, fmr2=8, fmi2=36, ftk=55, cut=127, res=0, env=0,
                       fdec=60, poles=2, adec=84, asus=4, vcut=65, vamp=40, drift=8),
    # a marimba: a sine with its bar's fourth partial (two octaves up) that dies in a tenth of a second, a woody FM
    # knock at the strike, about a second of ring
    "seven marimba": dict(mode="fm", fmr=5, fmi=10, mix3=38, semi3=24, det3=0, fmr2=1, fmi2=4, ftk=100, cut=127, res=0,
                          env=0, fdec=50, poles=2, adec=78, asus=0, vcut=45, vamp=35, drift=6),
    # DX7 TUB BELLS / bells: an inharmonic 1:1.41 pair and a 1:3.5 pair a few cents apart, beating, ringing for seconds
    "seven bell": dict(mode="fm", fmr=9, fmi=26, mix3=45, semi3=0, det3=7, fmr2=4, fmi2=26, ftk=30, cut=127, res=0, env=0,
                       fdec=72, poles=2, adec=94, asus=0, vcut=35, vamp=30),
    # DX7 BASS 1 / the TX81Z's Lately Bass: a bright FM slap at the hit (a ratio-14 click and the 1:1 pair's depth
    # falling) closing to a round, solid note
    "seven bass": dict(mode="fm", fmr=1, fmi=30, mix3=30, semi3=0, det3=0, fmr2=8, fmi2=16, ftk=85, sub=18, cut=127,
                       res=0, env=0, fdec=42, poles=2, adec=66, asus=22, vcut=55, vamp=25),
    # DX7 BRASS 1: the modulator's depth swelling in (the filter envelope's attack moves it), two pairs detuned for
    # the section, a held tone, a vibrato that arrives late
    "seven brass": dict(mode="fm", fmr=1, fmi=44, mix3=45, semi3=0, det3=8, fmr2=1, fmi2=24, ftk=0, fatk=42, aatk=26,
                        cut=127, res=0, env=0, fdec=62, poles=2, adec=92, asus=85, vcut=45, vamp=20, l2rate=58, l2vib=7, l2fade=62),
    # DX7 CLAV: a nasal 1:3 pair and a 1:2 snap that dies fast; funky on the touch
    # DX7 HARP: a soft pluck, an octave pair that fades as it rings, a long, gently darkening tail
    "seven harp": dict(mode="fm", fmr=2, fmi=9, mix3=25, semi3=12, det3=0, fmr2=1, fmi2=10, ftk=80, cut=127, res=0, env=0,
                       fdec=56, poles=2, adec=86, asus=0, vcut=35, vamp=30),
    # DX7 E.ORGAN: steady sines in footages (8' with a little third, 4' above it, a 16' square under), a ratio-9 key
    # click that is gone in 30 ms, flat, stops dead; a fast chorus for the rotary speaker (FX_HAND below)
    "seven organ": dict(mode="fm", fmr=2, fmi=14, mix3=38, semi3=12, det3=2, fmr2=10, fmi2=26, ftk=0, sub=22, cut=127,
                        res=0, env=0, fdec=28, poles=2, adec=100, asus=100, vcut=0, vamp=0),
    # the other tines: a warm, dark Rhodes for hip hop, a suitcase Rhodes with its tremolo, a Wurlitzer's reedy bark
    "tine piano": dict(mode="fm", fmr=1, fmi=14, mix3=36, semi3=0, det3=2, fmr2=8, fmi2=12, ftk=80, cut=104, res=0, env=0,
                       fdec=50, poles=2, adec=86, asus=6, warm=18, vcut=55, vamp=40),
    "tine piano ep": dict(mode="fm", fmr=1, fmi=18, mix3=40, semi3=0, det3=0, fmr2=8, fmi2=18, ftk=75, cut=120, res=0,
                          env=0, fdec=52, poles=2, adec=88, asus=8, wob=0, l2rate=50, l2cut=0, vcut=60, vamp=45),
    "wurly": dict(fmr=1, fmi=20, mix3=34, semi3=0, det3=0, fmr2=2, fmi2=22, ftk=40, fdec=48, adec=82, asus=8, vcut=60, vamp=40),
    # struck things that should ring
    "vibes": dict(mode="fm", fmr=1, fmi=4, mix3=26, semi3=24, det3=0, fmr2=1, fmi2=0, ftk=60, fdec=60, adec=92, asus=0, vcut=30),
    "kalimba": dict(mode="fm", fmr=4, fmi=18, mix3=24, semi3=31, det3=0, fmr2=1, fmi2=0, ftk=100, fdec=46, adec=78, asus=0, vcut=35, vamp=30),
    "wood mallet": dict(mode="fm", fmr=5, fmi=16, mix3=36, semi3=19, det3=0, fmr2=1, fmi2=6, ftk=100, fdec=44, env=0,
                        adec=68, asus=0, vcut=45, vamp=30),
    "music box": dict(adec=84),
    "fm bell": dict(fmr=4, fmi=40, mix3=40, semi3=0, det3=8, fmr2=9, fmi2=30, ftk=20, fdec=70, adec=90, vcut=35),
    "trap bell": dict(fmr=7, fmi=22, mix3=30, semi3=12, det3=0, fmr2=4, fmi2=16, ftk=50, fdec=58, adec=80, vcut=30),
    "tubular": dict(adec=92),
    "bell poly": dict(fmr=5, fmi=24, mix3=35, semi3=0, det3=5, fmr2=10, fmi2=14, ftk=60, fdec=66, adec=90),
    # brass that swells and holds (the filter used to shut it 26 dB down while held)
    "brass section": dict(cut=70, env=30, fdec=66, fatk=30, aatk=22, adec=88, asus=82, l2rate=55, l2vib=6, l2fade=60),
    # organs hold still: no wander of the wave's place (it swung the level 4 dB); the rotary chorus does the moving
    "vector organ": dict(pwm=0, drift=6), "organ table": dict(pwm=0, drift=6), "pipe organ": dict(pwm=0),
    # near twins pulled apart, each toward what its name and genre say (bench: under 1.5 dB apart)
    "big beat acid": dict(warm=45, fold=22, res=70, fdec=38),          # the dirty, distorted big beat 303
    "ratchet acid": dict(res=88, fdec=26, env=60, cut=60, adec=40, asus=10),   # tight, short, screaming for ratchets
    "acid fold": dict(fold=55, res=72, fdec=40),                       # folded harder, a rubbery growl
    "trans europe": dict(pw=28, sub=0, cut=84, res=15, env=34, fdec=30, key=90),   # thin, clean, a train's metronome
    "jove bass": dict(w2="saw", semi2=0, det2=12, mix2=50, sub=10, cut=66, res=22),   # a Jupiter's two saws, polished
    "two six bass": dict(res=62, env=56, penv=2, drive=36),            # an ARP 2600 squelch with a pitch blip
    "prophecy low": dict(pw=24, pwm=30, cut=58),                       # a Prophet's thin, moving pulse
    "mini sub": dict(w3="sqr", semi3=-12, mix3=20, warm=28),           # a Minimoog's third oscillator under it
    "anchor pulse": dict(w1="sqr", pw=50, res=30, env=50),             # a hollow square pulse
    "mandarin seq": dict(res=62, fdec=46, cut=58),                     # Tangerine Dream's sequencer: more squelch
    "june bass": dict(cut=70, pwm=40, sub=55),                         # the Juno bass: brighter, the pulse swimming
    "sub pulse": dict(pwm=0, pw=40, cut=56),                           # pure low pulse
    "obie strings": dict(cut=82, poles=2, res=14, drive=14),           # an OB's brassier two-pole strings
    "deep anchor": dict(cut=58, adec=70, asus=50, sub=65),             # longer and deeper than pro bass
    "pro bass": dict(fdec=26, env=56, adec=40),                        # snappier than deep anchor
    "mini thump": dict(adec=50, sub=45),                               # a short Moog thump with body
    # the harpsichord (John: "nothing like a harpsichord"): a quill plucking near the string's end: a narrow pulse (a
    # weak fundamental, a nasal, buzzy top) with a 4' choir an octave up a few cents off, the filter wide open and
    # darkening only slowly, a second and more of ring, no touch, no swell
    "harpsichord": dict(mode="analog", w1="sqr", pw=12, pwm=0, w2="saw", semi2=12, det2=4, mix2=38, sub=0, noise=0,
                        cut=124, res=0, env=8, fdec=70, key=60, poles=2, drive=0, adec=90, asus=0, aatk=0, fatk=0,
                        vamp=0, vcut=0, fmode=24, lmix=0, drift=6, penv=0),
    # the clavinet: a thin fundamental under a bright, nasal 2x (the second pair's carrier an octave up)
    "seven clav": dict(mode="fm", fmr=3, fmi=34, mix3=52, semi3=12, det3=0, fmr2=2, fmi2=40, ftk=55, cut=127, res=0, env=0,
                       fdec=50, poles=2, adec=70, asus=4, vcut=70, vamp=40),
    "clav": dict(adec=58, vcut=45, cut=104, env=30, res=30),
    # the tines ring longer (a Rhodes or DX piano holds 1-3 s)
    "seven ep": dict(mode="fm", fmr=1, fmi=12, mix3=46, semi3=0, det3=5, fmr2=8, fmi2=24, ftk=70, cut=127, res=0, env=0,
                     fdec=55, poles=2, adec=92, asus=6, vcut=75, vamp=60, sub=0, lmix=0, drift=8),
    # instruments the benchmark still found wrong
    "pizzicato": dict(w1="saw", w2="saw", det2=10, mix2=40, pw=50, sub=0, cut=76, res=5, env=30, fdec=40, adec=66, asus=0, poles=2, lmix=0),
    "harp pluck": dict(lmix=0, cut=84, sub=0, fold=0, mix2=20),
    "synth piano": dict(w1="tri", cut=90),           # the house (M1-style) piano: a round body under the bright octave
    "string machine": dict(wob=0),                   # its swell was swinging the held level 12 dB (14 Dec: none, a held string)
    "mini brass": dict(cut=72, env=30, fdec=62, asus=85),
    "jove bells": dict(fmr=9),                       # a 1:1.41 pair: inharmonic, a bell, not a sine
    "velo keys": dict(env=44, cut=82),
    "sync table": dict(cat="bass", adec=55, asus=30),   # bass music's sync bass (John: an octave down), not a blip
    # (13 Dec: sat right at render_test's quiet line) a little quicker to swell
    "air pad": dict(aatk=66),
}
for _n in ["jove bells", "chime table", "future bell", "vector bells", "gamelan", "trap bell", "harp pluck"]:
    REWORK.setdefault(_n, {})["adec"] = min(98, next(x for x in P if x["name"] == _n)["adec"] + 10)
for _n in ["tine piano", "tine piano ep", "ep eighty", "velo keys", "velvet keys", "synth piano", "wurly", "vibes", "tubular", "fm bell", "seven bell", "music box", "kalimba"]:
    REWORK.setdefault(_n, {})["adec"] = min(98, REWORK.get(_n, {}).get("adec", next(x for x in P if x["name"] == _n)["adec"]) + 4)
# organs stop dead when the key goes up (a pipe organ's room a little longer)
RELEASE_HAND.update({n: 40 for n in ["seven organ", "organ table", "vector organ", "june organ", "nineties organ", "farfisa"]})
RELEASE_HAND["pipe organ"] = 58
for _n, _kw in REWORK.items():
    _d = next(x for x in P if x["name"] == _n)
    for _k in _kw: assert _k in DEFAULT, (_n, _k)
    _d.update(_kw)
for _d in P:   # the second pair only in FM mode, and no older preset uses it
    assert not (_d["mode"] == "fm" and _d["mix3"]) or _d["name"] in REWORK, _d["name"]

# ---- two octaves down (14 Dec 2026, John: "I had to set eskibeat down to -2 octave to make it sound like a bass"):
# played at C4, a bass should have a good share of its sound under 100 Hz. Measured at oct -1 (tests/bench.cpp's
# helper, the share under 100 Hz at C4), these had under a quarter there (the ones with a strong sub or a second
# oscillator an octave down already did) and go to -2; eskibeat (the grime square bass) becomes a bass. shift_step
# takes -2 at every key (the lowest keys only go subsonic).
OCT2 = ["one o one", "acid line", "rubber bass", "dark minimal", "reese drift", "fold bass", "acid fold", "dx bass",
        "two six bass", "jove bass", "garage bass", "big beat acid", "electro buzz", "fidget bass", "eskibeat", "early wob",
        "ratchet acid", "seven bass", "mini funk", "mini squelch", "obie bass"]
# The register audit (John, 14 Dec: "check what you want to sound like a bass or a high lead and set the oscillator
# pitch accordingly"): every preset at C4, its lowest strong partial and the loudest one. These basses had their sub
# at 65 Hz but their body, the loudest part, at 130 Hz: they go down too, so the body sits at C2 and reads as a bass.
OCT2 += ["moog sub", "night drive", "pump saw", "fold scan bass", "grind bass", "fm bass", "jungle reese", "warm sub",
         "mini bass", "techno rumble", "jove sweep"]
# bass music's growl and sync table are its basses, not leads (John): an octave down. The leads all have their lowest
# strong partial at 130 Hz or above at C4 (an octave-down layer at most), none sits too low for a lead.
OCT_HAND = {"sync table": -1, "serene growl": -1, "warm sub": -1}   # warm sub: John 14 Dec "pitch warm sub up 1 octave"
OCT_HAND_LEAD = {"sync scream": -1}   # John 15 Dec: "sync scream down 1 octave"
for _d in P:
    if _d["name"] == "eskibeat": _d["cat"] = "bass"
    if _d["name"] in OCT2: _d["oct"] = -2
    if _d["name"] in OCT_HAND: _d["oct"] = OCT_HAND[_d["name"]]
    if _d["name"] in OCT_HAND_LEAD: _d["oct"] = OCT_HAND_LEAD[_d["name"]]

# ---- the fx, by genre and role. Fields: drive, chorus, delay, reverb, tone, speed, repeats, size, time (0 1/16, 1 1/8t,
# 2 1/8, 3 1/4t, 4 1/8., 5 1/4, 6 1/4., 7 1/2).
FX_ROLE = {   # what each role wants before the genre's flavour
    "bass":  [8, 0, 0, 0, 45, 20, 20, 25, 2],
    "lead":  [4, 14, 26, 20, 55, 25, 38, 55, 4],
    "short": [0, 12, 28, 16, 55, 25, 35, 45, 4],
    "keys":  [0, 34, 10, 26, 50, 30, 30, 55, 4],
    "wide":  [0, 44, 10, 44, 50, 15, 40, 85, 5],
    "ring":  [0, 16, 24, 42, 55, 20, 40, 80, 6],
    "fx":    [4, 20, 34, 42, 50, 20, 50, 85, 7],
}
ROLE_OF = {"bass": "bass", "lead": "lead", "pluck": "short", "arp": "short", "keys": "keys", "pad": "wide", "bell": "ring", "fx": "fx"}
FX_GENRE = {   # (amount changes: drive, chorus, delay, reverb, tone, speed, repeats, size), echo times to take turns at
    "flagship":   ([0, 6, 0, 6, 0, 0, 0, 6], [4, 6, 5]),
    "anchor arp": ([4, 0, 6, -6, 4, 0, 4, -10], [4, 2, 1, 6]),
    "kosmische":  ([0, -4, 18, 4, -4, 0, 20, 0], [2, 4, 0, 6]),
    "prophecy":   ([4, 10, 0, 6, 0, 0, 0, 4], [4, 5, 6]),
    "two six":    ([10, -6, 12, 10, 4, 0, 10, -12], [1, 4, 2]),
    "jove":       ([0, 20, 0, 10, 4, -4, 0, 6], [4, 6, 5]),
    "june":       ([0, 34, -6, -4, 0, 12, 0, 0], [2, 4, 5]),
    "fm seven":   ([0, 20, 0, 10, 6, 6, 0, 0], [4, 5, 6]),
    "mini":       ([16, -14, -6, -10, -4, 0, 0, -10], [4, 2, 5]),
    "obie":       ([8, 6, 0, 0, 4, 0, 0, 0], [4, 5, 2]),
    "vector":     ([0, 10, 10, 20, 4, -4, 10, 10], [6, 4, 7]),
    "synthwave":  ([0, 20, 4, 12, 4, 0, 0, 10], [4, 6, 5]),
    "house":      ([8, 6, 6, -10, 4, 6, -4, -16], [4, 2, 6]),
    "techno":     ([18, -10, 10, -14, -10, 0, 16, -10], [0, 4, 2, 1]),
    "trance":     ([0, 4, 16, 16, 6, 0, 12, 12], [4, 6, 1]),
    "hip hop":    ([12, 6, -10, -8, -12, -6, -6, -20], [5, 2, 4]),
    "pop":        ([0, 10, 2, 0, 8, 4, 0, 0], [2, 4, 5]),
    "bass music": ([22, 6, -10, -20, 0, 4, 0, -10], [0, 2, 4]),
    "ambient":    ([0, 10, 12, 30, -6, -10, 22, 18], [6, 7, 5]),
    "lush pads":  ([0, 16, 4, 22, 0, -6, 6, 16], [6, 7, 5]),
}
FX_KEEP_DRIVE = 30   # a preset whose fx drove hard (acid, screamer ...) keeps that drive
FX_HAND2 = {   # sounds whose famous fx is part of them
    "seven organ": dict(chorus=62, speed=80, drive=14, reverb=18, size=40),   # the rotary speaker, fast
    "june organ": dict(chorus=55, speed=70), "nineties organ": dict(chorus=30, speed=60, reverb=26),
    "seven ep": dict(chorus=48, speed=35, reverb=26, delay=8),
    "hoover": dict(chorus=70, speed=40, drive=20),
    "supersaw": dict(chorus=20, delay=30, reverb=40),
    "jungle reese": dict(chorus=30, drive=28, reverb=0, delay=0),
    "alien": dict(drive=0, chorus=10, delay=12, reverb=16),
    "string machine": dict(chorus=60, speed=30, reverb=20, delay=0), "kalimba": dict(reverb=30, size=60, delay=10),   # its own peaks are high: a lighter train
}
FX_FINAL = {}
_turn = {}
_gl = {}
for _i, _x in enumerate(P):   # the genre's list order: how presets meet on the knob
    _gl.setdefault(_GOF[_x["name"]], []).append(_i)
for _g, _lst in _gl.items():
    _lst.sort(key=lambda i: (CATS.index(P[i]["cat"]), _ERA.index(P[i]["group"]), i))
    _gname = GENRES[_g]
    _dl, _times = FX_GENRE[_gname]
    for _k, _i in enumerate(_lst):
        _x = P[_i]
        _old = list(room_of(_x, fx_of(_x)))
        _f = [a + (b if j < 8 else 0) for j, (a, b) in enumerate(zip(FX_ROLE[ROLE_OF[_x["cat"]]], _dl + [0]))]
        _v = _k % 3
        _f[8] = _times[(_k // 3 + _v) % len(_times)]
        if _v == 1: _f[5] += 15; _f[7] -= 8; _f[6] += 6                         # a quicker chorus, a smaller room, more echoes
        elif _v == 2: _f[2] -= 12; _f[3] += 8; _f[0] += 5                       # less echo, more room, a little push
        if _x["cat"] == "bass": _f[1] = min(_f[1], 12); _f[3] = min(_f[3], 6)   # a bass keeps its low end in the middle
        if _old[0] >= FX_KEEP_DRIVE: _f[0] = max(_f[0], _old[0])
        _f = [max(0, min(100, int(round(v)))) for v in _f[:8]] + [max(0, min(7, _f[8]))]
        if _f[2] == 0: _f[8] = 4
        FX_FINAL[_x["name"]] = _f
for _n, _kw in FX_HAND2.items():
    for _k, _v in _kw.items(): FX_FINAL[_n][FX_FIELDS.index(_k)] = _v

# ---- fewer, better (14 Dec 2026, John: "reduce the number of presets to focus on getting those right"): near twins by
# the benchmark (same kind, under 3.2 dB apart on average over three spectra and the loudness contour), best score
# kept, the well-regarded sounds always kept (tools/twins.py writes this table). Each retired number plays its twin.
RETIRED_TWINS = {
    "anchor pulse": "berlin school",   # 2.9 dB apart; scores 70 / 73
    "deep anchor": "three osc bass",   # 1.8 dB apart; scores 82 / 86
    "mandarin seq": "berlin school",   # 2.2 dB apart; scores 72 / 73
    "pro bass": "three osc bass",   # 2.1 dB apart; scores 84 / 86
    "fold scan bass": "big beat acid",   # 2.9 dB apart; scores 86 / 89
    "grind bass": "electro buzz",   # 2.9 dB apart; scores 93 / 93
    "anthem saw": "hyper saw",   # 2.3 dB apart; scores 89 / 89
    "drift lead": "mini lead",   # 2.8 dB apart; scores 92 / 90
    "silk pluck arp": "trance arp",   # 3.2 dB apart; scores 93 / 94
    "tine piano ep": "seven ep",   # 2.4 dB apart; scores 90 / 90
    "triad lead": "mini lead",   # 2.5 dB apart; scores 90 / 90
    "unison pad": "jove brass",   # 2.9 dB apart; scores 93 / 84
    "velvet keys": "velo keys",   # 1.6 dB apart; scores 73 / 73
    "rnb pluck": "future pluck",   # 1.8 dB apart; scores 85 / 85
    "sub pulse": "moog sub",   # 2.4 dB apart; scores 86 / 90
    "garage bass": "dx bass",   # 2.9 dB apart; scores 93 / 79
    "synth piano": "velo keys",   # 3.1 dB apart; scores 65 / 73
    "jove arp": "stereo pluck",   # 3.1 dB apart; scores 91 / 93
    "jove lead": "hoover",   # 3.2 dB apart; scores 95 / 91
    "june arp": "italo arp",   # 2.5 dB apart; scores 52 / 75
    "june bass": "jungle reese",   # 2.2 dB apart; scores 72 / 89
    "mono lead": "mini lead",   # 2.6 dB apart; scores 92 / 90
    "patch cord bass": "mini bass",   # 2.6 dB apart; scores 86 / 87
    "pocket calc": "hyper saw",   # 3.1 dB apart; scores 95 / 89
    "radio waves": "orch hit",   # 2.2 dB apart; scores 68 / 70
    "ring modular": "laser zap",   # 1.9 dB apart; scores 63 / 87
    "trans europe": "italo arp",   # 3.1 dB apart; scores 72 / 75
    "cs dream": "analog strings",   # 2.5 dB apart; scores 90 / 90
    "deep ocean": "black nebula",   # 2.8 dB apart; scores 93 / 93
    "neon strings": "obie pad",   # 2.9 dB apart; scores 63 / 93
    "rave strings": "june strings",   # 2.2 dB apart; scores 89 / 89
    "mini brass": "brass section",   # 2.0 dB apart; scores 74 / 88
    "mini funk": "mini bass",   # 2.2 dB apart; scores 85 / 87
    "mini squelch": "night drive",   # 2.2 dB apart; scores 85 / 86
    "mini sub": "warm sub",   # 1.5 dB apart; scores 81 / 84
    "obie bass": "jove bass",   # 2.8 dB apart; scores 83 / 89
    "obie lead": "obie jump",   # 3.2 dB apart; scores 93 / 89
    "obie strings": "june strings",   # 3.0 dB apart; scores 78 / 89
    "obie sweep": "cinema brass",   # 1.7 dB apart; scores 85 / 85
    "obie sync": "hollow lead",   # 2.9 dB apart; scores 93 / 93
    "chip twelve": "chip square",   # 2.2 dB apart; scores 81 / 83
    "fm bass": "dx bass",   # 1.7 dB apart; scores 78 / 79
    "lemon magic": "eurodance lead",   # 2.2 dB apart; scores 85 / 89
    "pop square": "hyper pluck",   # 2.5 dB apart; scores 90 / 90
    "rubber bass": "night drive",   # 1.8 dB apart; scores 86 / 86
    "prophecy arp": "equinox arp",   # 2.7 dB apart; scores 64 / 82
    "prophecy lead": "dutch lead",   # 2.8 dB apart; scores 92 / 92
    "prophecy low": "three osc bass",   # 2.1 dB apart; scores 76 / 86
    "blade brass": "analog strings",   # 2.6 dB apart; scores 81 / 90
    "electroclash": "obie jump",   # 2.3 dB apart; scores 82 / 89
    "gated stab": "future pluck",   # 1.8 dB apart; scores 85 / 85
    "new wave lead": "eurodance lead",   # 2.9 dB apart; scores 93 / 89
    "octave bass": "three osc bass",   # 2.6 dB apart; scores 84 / 86
    "power brass": "obie brass",   # 2.3 dB apart; scores 75 / 72
    "vapor arp": "kosmische",   # 3.2 dB apart; scores 78 / 78
    "wave two": "obie jump",   # 2.6 dB apart; scores 84 / 89
    "metal stab": "jump glass",   # 2.6 dB apart; scores 90 / 91
    "ms twenty": "synthwave",   # 2.5 dB apart; scores 89 / 91
    "techno rumble": "acid line",   # 2.6 dB apart; scores 89 / 82
    "tick arp": "bubble arp",   # 1.8 dB apart; scores 87 / 87
    "wave seq": "gate arp",   # 1.9 dB apart; scores 87 / 87
    "euphoria pluck": "silk pluck",   # 2.6 dB apart; scores 69 / 76
    "serene pluck": "future pluck",   # 1.8 dB apart; scores 85 / 85
    "wave lead": "hyper saw",   # 3.1 dB apart; scores 94 / 89
    "two six bass": "jove bass",   # 2.7 dB apart; scores 85 / 89
    "two six lead": "obie jump",   # 2.3 dB apart; scores 90 / 89
    "vector drift": "jove brass",   # 3.0 dB apart; scores 94 / 84
}
RETIRED.update(RETIRED_TWINS)
# NO ZAPS (14 Dec 2026, John: "Get rid of zap presets, I don't like them"): retired like twins, their numbers kept, so a
# saved sound on one opens on a near sound of its genre (ring modular, a twin of laser zap, follows it to rising zip)
RETIRED_ZAPS = {"two six zap": "two six noise", "laser zap": "rising zip", "ms noise zap": "ms hp pluck", "sh zap": "sh seq"}
RETIRED.update(RETIRED_ZAPS)
# (15 Dec 2026, John: "band pluck is weak, delete") retired the same way; a saved sound on it opens on silk pluck (its nearest)
RETIRED["band pluck"] = "silk pluck"
for _n in list(RETIRED):   # an older retired number whose twin has now retired too follows it on
    while RETIRED[_n] in RETIRED: RETIRED[_n] = RETIRED[RETIRED[_n]]

# MORPH after the rework: arps whose left end fell too quiet to trim back (they now ring longer, so the pluck rule's
# shortening went too far), and minimal blip, whose left end changed nothing once its decay was longer
MORPH_SHINE = {n: dict(adec=10, fdec=8, env=5, cut=2) for n in ["dark minimal", "trans europe", "italo arp", "june arp"]}
MORPH_SHINE.update({n: dict(adec=5, fdec=5, env=3, cut=2) for n in ["trans europe", "italo arp", "june arp"]})   # (14 Dec: the Analog Lab pass left their left ends quiet)
MORPH_SHINE["minimal blip"] = dict(adec=20, det=40, cut=6)
# levels left where they are by tools/normalise_levels.py (its sample-and-hold peaks past what the measure sees)
LEVEL_PIN = {"stereo pluck": 0.95}   # its echoes peak past the fx check otherwise; (alien, pinned at 1.15, gave its number to reed lead on 14 Dec)

# ---- ANALOG LAB (14 Dec 2026, John: "build new presets based on analog lab and replace any that are better", and
# "analyse which types or styles of analog lab sounds dragonfly doesn't have and try to mimic those").
# The 13,676 factory sounds of the Arturia instruments on John's Mac were sorted by their own type and character tags
# and the preview audio of each family measured (attack, tail, top end, width); the families with many sounds there and
# none in Dragonfly are filled here with ORIGINAL presets aimed at that family's measured character (nothing of anyone's
# patch data or audio). A weak or doubled preset gives up its number to one (its saved sounds then play the new one);
# two more take the free numbers 277 and 278. Each: (number or None, old name, new name, genre, settings, fx, release).
# fx: drive, chorus, delay, reverb, tone, speed, repeats, size, time (time 2 1/8, 4 1/8 dotted, 5 1/4).
AL_NEW = [
    # chord stabs and chord pads (931 sounds there; Dragonfly had none): three oscillators a chord
    (112, "glass scan", "dub chord", "techno",
     dict(group="modern", cat="pluck", w1="saw", w2="saw", semi2=10, det2=4, mix2=42, w3="saw", semi3=3, det3=6, mix3=40,
          cut=76, res=22, env=30, fdec=46, key=40, poles=4, adec=72, asus=0, drift=14, vcut=30, vamp=20, split=50, level=40),
     [6, 34, 58, 30, 40, 22, 70, 58, 4], 58),
    (126, "digital rain", "house chord", "house",
     dict(group="modern", cat="keys", w1="sqr", w2="sqr", semi2=7, mix2=40, w3="sqr", semi3=15, mix3=38, pw=42,
          cut=90, res=12, env=26, fdec=30, key=50, poles=2, adec=56, asus=22, drift=8, vamp=50, vcut=34, level=40),
     [8, 22, 22, 22, 50, 30, 30, 45, 2], 40),
    (88, "glass pad", "chord pad", "lush pads",
     dict(group="modern", cat="pad", w1="saw", w2="saw", semi2=7, det2=8, mix2=40, w3="saw", semi3=14, det3=12, mix3=34,
          cut=72, res=8, env=8, fdec=70, fatk=50, poles=2, adec=100, asus=100, aatk=66, drift=30,
          l2rate=22, l2cut=10, level=30),
     [0, 82, 6, 32, 50, 22, 16, 58, 5], None),
    # chime pads (102 there): a bell's strike over a held pad
    (172, "gate pad", "starlit pad", "lush pads",
     dict(group="modern", cat="pad", mode="fm", fmr=7, fmi=34, cut=127, res=0, env=0, fdec=56, poles=2, adec=100, asus=100,
          aatk=56, drift=30, semi3=12, det3=6, mix3=50, fmr2=1, fmi2=26, ftk=0, vamp=30, l2rate=30, l2vib=4, l2cut=20, level=30),
     [0, 76, 10, 32, 50, 22, 30, 58, 5], None),
    # woodwinds and reeds (431 there; Dragonfly had one flute): a hollow, clarinet-like reed and a nasal, oboe-like one
    (121, "alien", "reed lead", "pop",
     dict(group="pioneers", cat="lead", w1="sqr", w2="sqr", det2=4, mix2=16, pw=50, noise=6, cut=80, res=6, env=8,
          fdec=50, fatk=40, key=70, poles=2, adec=100, asus=100, aatk=42, drift=14, vamp=40, vcut=40,
          l2rate=70, l2vib=7, l2fade=58, level=30),
     [0, 12, 10, 26, 50, 30, 30, 46, 5], 60),
    (89, "vowel pad", "nasal reed", "ambient",
     dict(group="pioneers", cat="lead", w1="sqr", w2="saw", mix2=20, pw=18, noise=5, cut=74, res=30, env=10, fdec=50,
          fatk=36, key=70, poles=2, fmode=46, adec=100, asus=100, aatk=40, drift=14, vamp=36, vcut=36,
          l2rate=74, l2vib=8, l2fade=52, level=30),
     [0, 14, 12, 28, 50, 30, 30, 50, 5], 60),
    # the East's plucked and bowed strings (421 there: zithers, lutes, fiddles)
    (114, "chime table", "zither pluck", "ambient",
     dict(group="pioneers", cat="pluck", w1="saw", w2="sqr", semi2=12, mix2=24, pw=30, cut=70, res=30, env=44, fdec=42,
          key=60, poles=2, fmode=18, adec=82, asus=0, penv=1, drift=10, vamp=30, vcut=40, level=30),
     [0, 20, 14, 30, 50, 30, 30, 55, 5], 66),
    (75, "poly glass", "silk fiddle", "ambient",
     dict(group="pioneers", cat="lead", w1="saw", w2="saw", det2=6, mix2=30, cut=72, res=22, env=6, fdec=50, fatk=30,
          key=60, poles=2, fmode=16, adec=100, asus=100, aatk=46, penv=-2, drift=30, vcut=30, vamp=30,
          l2rate=66, l2vib=22, l2fade=24, level=30),
     [0, 16, 10, 30, 50, 30, 30, 55, 5], 62),
    # solo brass (341 there): a mellow horn that brightens as it speaks
    (110, "crystal shimmer", "soft horn", "pop",
     dict(group="classic", cat="lead", w1="saw", w2="tri", det2=5, mix2=40, cut=72, res=6, env=20, fdec=60, fatk=50,
          key=60, poles=2, adec=100, asus=100, aatk=40, warm=20, drift=20, vamp=30, vcut=40,
          l2rate=62, l2vib=4, l2fade=60, level=30),
     [0, 34, 6, 26, 50, 25, 20, 46, 5], 58),
    # pianos: an electric grand (442 acoustic and electric grands there), and lo-fi tape keys (367 there)
    (106, "fm bell", "electric grand", "pop",
     dict(group="pioneers", cat="keys", mode="fm", fmr=1, fmi=56, cut=127, res=0, env=0, fdec=60, poles=2, adec=94,
          asus=0, semi3=12, det3=4, mix3=30, fmr2=2, fmi2=40, ftk=80, vamp=70, vcut=60, drift=8, level=30),
     [0, 36, 0, 24, 50, 28, 20, 50, 5], 66),
    (277, None, "dusty keys", "hip hop",
     dict(group="modern", cat="keys", mode="fm", fmr=1, fmi=26, cut=86, res=0, env=0, fdec=50, poles=2, adec=90, asus=6,
          noise=4, warm=30, drift=60, vamp=60, vcut=50, l2rate=22, l2vib=5, level=30),
     [16, 40, 0, 22, 34, 14, 20, 48, 5], 62),
    # electric bass, fingered and picked (101 there): round, dry, a soft thump
    (120, "bubbles", "finger bass", "pop",
     dict(group="classic", cat="bass", w1="saw", w2="sine", mix2=30, sub=40, cut=52, res=8, env=14, fdec=38, key=40,
          poles=2, adec=80, asus=50, drift=10, vamp=40, vcut=40, oct=-2, level=30),
     [0, 0, 0, 0, 50, 30, 20, 20, 4], 36),
    # soft leads (177 there; Dragonfly's leads were all hard): a filtered saw that eases in
    (278, None, "soft lead", "synthwave",
     dict(group="classic", cat="lead", w1="saw", w2="saw", det2=7, mix2=40, cut=82, res=15, env=10, fdec=60, fatk=40,
          key=60, poles=4, adec=100, asus=100, aatk=40, warm=15, drift=25, vcut=30, l2rate=74, l2vib=8, l2fade=50, level=30),
     [0, 30, 30, 24, 50, 30, 36, 50, 4], 56),
]
AL_REPLACED = {}
for _num, _old, _new, _genre, _kw, _fx, _rel in AL_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw), _new
    if _old is None:
        assert len(P) == _num, (_new, len(P)); P.append(_d)
    else:
        assert P[_num]["name"] == _old and _old not in RETIRED.values(), (_num, _old)
        P[_num] = _d; AL_REPLACED[_old] = _new
        del _GOF[_old]; FX_FINAL.pop(_old, None)
    _GOF[_new] = GENRES.index(_genre)
    FX_FINAL[_new] = list(_fx)
    if _rel is not None: RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    _norm(_d)   # its level, evened as every other's

# ---- CLASSICS (14 Dec 2026, John: "yes, and Casio and Polysix"): five more vintage synths, a genre each, from public
# descriptions of how each one works and sounds, and for the three Analog Lab has (CS-80 V, MS-20 V, CZ V) aimed at what
# their factory sounds measure like by type (/mnt/project-files/analog-lab/classic-synth-profiles.md; their measured
# character only, nothing of their patches or audio). ORIGINAL presets, new numbers 279 and on.
#   cs eighty (Yamaha CS-80): two lines of saw and pulse through 12 dB filters, slow brassy swells, touch that opens the
#     filter, ring-mod bells, the ribbon's pitch bends; wide pads with a mid-bright, rolled-off top.
#   ms twenty (Korg MS-20): one or two raw oscillators into a screaming 2-pole high-pass and low-pass pair, driven;
#     nearly mono and dry (its sounds measure 20 dB of side under the mid), tails short.
#   one o one (Roland SH-101): one oscillator (saw, pulse with PWM, a sub an octave or two down, noise) into a 4-pole
#     filter: mono basses, sequences and leads, dry, bouncy.
#   cz phase (Casio CZ): phase distortion, approximated with FM (a modulator at the note's own ratio reads as the CZ's
#     saw, its depth falling with the envelope as the CZ's DCW does) and sync sweeps for its "resonance" waves; two
#     detuned lines on pads; crisp, unfiltered, the pads wide (side -4 dB), the bass dry and mono.
#   poly six (Korg Polysix): one oscillator a voice (saw, pulse with PWM, sub), a warm 4-pole filter, and the
#     Ensemble, a rich chorus on nearly everything; chord memory (a chord on one key).
# The MS-20 and SH-101 presets already in the set (ms twenty, one o one) move into these genres; their sounds don't change.
# Each: (name, genre, settings, fx, release). fx: drive, chorus, delay, reverb, tone, speed, repeats, size, time.
CLASSIC_NEW = [
    # cs eighty
    ("cs brass", "cs eighty", dict(group="pioneers", cat="lead", w1="saw", w2="saw", det2=12, mix2=50, w3="sqr", semi3=-12,
     mix3=18, cut=66, res=12, env=30, fatk=46, fdec=62, key=50, poles=2, adec=100, asus=85, aatk=36, drift=30, vcut=50,
     vamp=30, l2rate=64, l2vib=8, l2fade=60), [0, 40, 10, 30, 50, 25, 24, 56, 5], 60),
    ("cs strings", "cs eighty", dict(group="pioneers", cat="pad", w1="saw", w2="saw", det2=16, mix2=50, w3="sqr", semi3=12,
     det3=9, mix3=22, cut=74, res=6, env=10, fatk=50, fdec=70, key=60, poles=2, fmode=12, adec=100, asus=100, aatk=58,
     drift=40, vamp=30, l2rate=60, l2vib=10, l2fade=50), [0, 60, 8, 34, 50, 24, 20, 60, 5], 72),
    ("cs ribbon", "cs eighty", dict(group="pioneers", cat="lead", w1="saw", w2="sqr", det2=6, mix2=35, pw=40, cut=78, res=30,
     env=22, fatk=30, fdec=58, key=70, poles=2, adec=100, asus=100, aatk=30, penv=-4, drift=30, vcut=40, vamp=30,
     l2rate=70, l2vib=18, l2fade=40), [6, 20, 30, 30, 50, 30, 40, 52, 4], 58),
    ("cs ring bell", "cs eighty", dict(group="pioneers", cat="bell", mode="ring", w1="sine", w2="sine", semi2=18, det2=37,
     mix2=85, cut=112, res=10, env=16, fdec=60, poles=2, adec=92, asus=0, drift=20, vamp=40, vcut=30),
     [0, 40, 22, 34, 50, 24, 30, 58, 5], 78),
    ("cs bass", "cs eighty", dict(group="pioneers", cat="bass", w1="saw", w2="sqr", semi2=-12, mix2=40, cut=62, res=10, env=20,
     fdec=60, key=40, poles=2, adec=80, asus=80, drift=20, vcut=40, vamp=40, oct=-2), [10, 0, 0, 0, 50, 30, 20, 20, 4], 36),
    ("cs keys", "cs eighty", dict(group="pioneers", cat="keys", w1="saw", w2="sine", semi2=12, mix2=40, cut=70, res=8, env=34,
     fdec=46, key=70, poles=2, adec=80, asus=0, drift=15, vcut=70, vamp=60), [0, 30, 8, 26, 50, 25, 20, 48, 5], 62),
    ("cs sweep pad", "cs eighty", dict(group="pioneers", cat="pad", w1="saw", w2="saw", semi2=12, det2=10, mix2=40, cut=60,
     res=40, env=30, fatk=74, fdec=80, key=40, poles=2, adec=100, asus=100, aatk=64, drift=40, l2rate=18, l2cut=14),
     [0, 54, 14, 36, 50, 18, 26, 62, 5], 76),
    # ms twenty (and the ms twenty lead already in the set)
    ("ms bass", "ms twenty", dict(group="pioneers", cat="bass", w1="saw", w2="sqr", semi2=-12, mix2=30, pw=30, cut=50, res=70,
     env=54, fdec=30, key=40, poles=2, fmode=30, drive=55, adec=66, asus=45, vcut=40, vamp=30, oct=-2), [20, 0, 0, 0, 50, 30, 20, 20, 4], 36),
    ("ms scream", "ms twenty", dict(group="pioneers", cat="lead", w1="saw", w2="saw", det2=8, mix2=40, cut=76, res=74, env=26,
     fdec=50, key=60, poles=2, fmode=40, drive=55, adec=100, asus=100, aatk=16, vcut=40, vamp=30, l2rate=74, l2vib=6,
     l2fade=50), [24, 0, 18, 12, 50, 30, 30, 36, 4], 50),
    ("ms hp pluck", "ms twenty", dict(group="pioneers", cat="pluck", w1="sqr", pw=30, cut=76, res=60, env=34, fdec=40, key=70,
     poles=2, fmode=70, drive=20, adec=70, asus=0, vcut=40, vamp=40), [10, 0, 22, 14, 50, 30, 30, 36, 2], 50),
    ("ms noise zap", "ms twenty", dict(group="pioneers", cat="fx", w1="saw", noise=80, cut=96, res=86, env=40, fdec=30, key=0,
     poles=2, drive=20, adec=40, asus=0), [10, 0, 20, 14, 50, 30, 30, 36, 2], 50),
    ("ms buzz arp", "ms twenty", dict(group="pioneers", cat="arp", w1="saw", w2="sqr", semi2=12, mix2=30, cut=64, res=66,
     env=44, fdec=30, key=50, poles=2, drive=30, adec=48, asus=10, vcut=40), [16, 0, 30, 10, 50, 30, 36, 30, 2], 45),
    ("ms pad", "ms twenty", dict(group="pioneers", cat="pad", w1="saw", w2="sqr", det2=10, mix2=45, cut=64, res=52, env=20,
     fatk=60, fdec=70, key=50, poles=2, adec=100, asus=100, aatk=56, drift=30, l2rate=24, l2cut=18),
     [6, 24, 10, 26, 50, 22, 20, 46, 5], 70),
    # one o one (and the one o one bass already in the set)
    ("sh pwm bass", "one o one", dict(group="classic", cat="bass", w1="sqr", pw=40, pwm=50, sub=50, cut=56, res=34, env=40,
     fdec=30, key=40, poles=4, adec=66, asus=45, vcut=40, vamp=30, oct=-2), [0, 0, 0, 0, 50, 30, 20, 20, 4], 36),
    ("sh seq", "one o one", dict(group="classic", cat="arp", w1="sqr", pw=30, pwm=40, sub=30, cut=62, res=40, env=50, fdec=28, key=50, poles=4,
     drive=10, adec=46, asus=0, vcut=40), [8, 0, 34, 10, 50, 30, 40, 30, 2], 45),
    ("sh pwm lead", "one o one", dict(group="classic", cat="lead", w1="sqr", pw=40, pwm=80, sub=20, cut=86, res=22, env=16,
     fdec=50, key=70, poles=4, adec=100, asus=100, aatk=14, vcut=30, l2rate=72, l2vib=10, l2fade=46),
     [0, 10, 30, 20, 50, 30, 36, 44, 4], 54),
    ("sh saw lead", "one o one", dict(group="classic", cat="lead", w1="saw", sub=40, cut=64, res=60, env=40, fdec=40, key=60,
     poles=4, drive=30, adec=100, asus=70, aatk=10, vcut=50, l2rate=60, l2cut=30), [6, 0, 26, 16, 50, 30, 30, 40, 4], 52),
    ("sh zap", "one o one", dict(group="classic", cat="fx", w1="sqr", pw=20, cut=90, res=60, env=40, fdec=26, penv=24, key=50,
     poles=4, adec=40, asus=0), [6, 0, 30, 14, 50, 30, 36, 36, 2], 50),
    # cz phase
    ("cz bass", "cz phase", dict(group="classic", cat="bass", mode="fm", fmr=2, fmi=40, cut=127, res=0, env=0, fdec=30, poles=2,
     adec=64, asus=40, semi3=-12, mix3=35, fmr2=1, fmi2=24, ftk=40, vcut=30, vamp=30, oct=-2), [0, 0, 0, 0, 50, 30, 20, 20, 4], 34),
    ("cz reso lead", "cz phase", dict(group="classic", cat="lead", mode="sync", semi2=7, det2=30, cut=100, res=0, env=0, fdec=40,
     poles=2, adec=100, asus=100, vcut=30, l2rate=70, l2vib=8, l2fade=50), [0, 20, 30, 20, 50, 30, 36, 44, 4], 54),
    ("cz bells", "cz phase", dict(group="classic", cat="bell", mode="fm", fmr=4, fmi=40, cut=127, res=0, env=0, fdec=60, poles=2,
     adec=88, asus=0, semi3=12, det3=6, mix3=30, fmr2=10, fmi2=20, ftk=60, vamp=40), [0, 40, 20, 34, 50, 24, 30, 58, 5], 78),
    ("cz brass", "cz phase", dict(group="classic", cat="lead", w1="saw", w2="saw", det2=10, mix2=50, cut=84, res=0, env=30,
     fatk=40, fdec=60, key=70, poles=2, adec=100, asus=90, aatk=24, vamp=30, vcut=40, l2rate=64, l2vib=6, l2fade=60),
     [0, 45, 10, 24, 50, 25, 24, 50, 5], 56),
    ("cz pad", "cz phase", dict(group="classic", cat="pad", mode="fm", fmr=2, fmi=30, cut=110, res=0, env=0, fatk=60, fdec=80,
     poles=2, adec=100, asus=100, aatk=56, semi3=12, det3=8, mix3=40, fmr2=1, fmi2=20, drift=30, l2rate=20, l2vib=3),
     [0, 66, 12, 34, 50, 22, 24, 60, 5], 76),
    ("cz organ", "cz phase", dict(group="classic", cat="keys", mode="fm", fmr=2, fmi=22, cut=116, res=0, env=0, fdec=90, poles=2,
     adec=100, asus=100, semi3=12, mix3=30, fmr2=3, fmi2=10, ftk=0, drift=10), [0, 40, 0, 20, 50, 40, 20, 40, 5], 40),
    ("cz piano", "cz phase", dict(group="classic", cat="keys", mode="fm", fmr=1, fmi=44, cut=104, res=0, env=0, fdec=40, poles=2,
     adec=84, asus=0, semi3=12, mix3=20, fmr2=8, fmi2=10, ftk=80, vamp=70, vcut=50, drift=8), [0, 30, 6, 24, 50, 28, 20, 48, 5], 62),
    # poly six
    ("six strings", "poly six", dict(group="classic", cat="pad", w1="saw", cut=80, res=8, env=8, fdec=70, key=60, poles=4,
     adec=100, asus=100, aatk=44, drift=40, vamp=20, l2rate=30, l2cut=20), [0, 85, 0, 30, 50, 40, 20, 56, 5], 80),
    ("six pwm pad", "poly six", dict(group="classic", cat="pad", w1="sqr", pw=46, pwm=70, sub=20, cut=72, res=14, env=16, fatk=40,
     fdec=70, key=50, poles=4, adec=100, asus=100, aatk=46, drift=20), [0, 60, 10, 32, 50, 20, 20, 58, 5], 76),
    ("six brass", "poly six", dict(group="classic", cat="lead", w1="saw", sub=30, cut=84, res=12, env=30, fatk=20, fdec=52, key=50,
     poles=4, adec=96, asus=90, aatk=20, vcut=40, vamp=30), [0, 40, 8, 24, 50, 30, 20, 48, 5], 56),
    ("six chord", "poly six", dict(group="classic", cat="pluck", w1="saw", w2="saw", semi2=5, mix2=45, w3="saw", semi3=10, mix3=42,
     cut=76, res=18, env=32, fdec=40, key=50, poles=4, adec=60, asus=10, vcut=40, vamp=30), [0, 50, 26, 26, 50, 30, 30, 50, 4], 56),
    ("six bass", "poly six", dict(group="classic", cat="bass", w1="saw", sub=40, cut=56, res=40, env=44, fdec=26, key=40,
     poles=4, adec=60, asus=30, vcut=40, vamp=30, oct=-2), [0, 45, 0, 0, 50, 30, 20, 20, 4], 36),
    ("six arp", "poly six", dict(group="classic", cat="arp", w1="saw", sub=30, cut=68, res=40, env=40, fdec=24, key=70, poles=4,
     adec=44, asus=0, vcut=40), [0, 70, 34, 20, 50, 30, 40, 40, 2], 45),
    ("six keys", "poly six", dict(group="classic", cat="keys", w1="sqr", pw=50, cut=74, res=10, env=26, fdec=44, key=60, poles=4,
     adec=74, asus=20, vamp=40, vcut=40), [0, 60, 10, 26, 50, 30, 20, 48, 5], 62),
]
CLASSIC_FIRST = len(P)
for _new, _genre, _kw, _fx, _rel in CLASSIC_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index(_genre)
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)
_GOF["ms twenty"] = GENRES.index("ms twenty"); _GOF["one o one"] = GENRES.index("one o one")

# ---- SIDECHAIN (14 Dec 2026, John: "are there any sidechain presets? may be another good genre to add, linked to tempo"):
# sounds that pump with the tempo as if a kick drum's sidechain ducked them (Preset.pump on the tempo LFO, wrate its
# length: 2 a beat, 4 an eighth, 6 a sixteenth). MOVEMENT turns the pump from none (left) to harder (right).
SIDECHAIN_NEW = [
    ("pump supersaw", dict(group="modern", cat="pad", mode="super", saws5=1, wide=70, det2=22, cut=86, res=10, env=10,
     fdec=70, key=40, poles=2, adec=100, asus=100, aatk=20, drift=20, pump=85, wrate=2), [0, 30, 10, 30, 50, 25, 24, 56, 4], 60),
    ("pump house", dict(group="modern", cat="keys", w1="saw", w2="saw", semi2=3, det2=6, mix2=44, w3="saw", semi3=10, det3=8,
     mix3=40, cut=80, res=16, env=16, fdec=50, key=50, poles=4, adec=100, asus=100, aatk=4, drift=15, vcut=30, pump=80, wrate=2),
     [0, 40, 20, 24, 50, 30, 30, 48, 4], 50),
    ("future chord", dict(group="modern", cat="pad", w1="saw", w2="saw", semi2=4, det2=12, mix2=44, w3="saw", semi3=11, det3=14,
     mix3=40, cut=92, res=12, env=12, fdec=60, key=50, poles=2, adec=100, asus=100, aatk=10, drift=20, l2rate=60, l2vib=4,
     pump=90, wrate=2), [0, 50, 22, 34, 50, 25, 30, 60, 4], 60),
    ("ducked sub", dict(group="modern", cat="bass", w1="sine", sub=40, cut=60, res=0, env=10, fdec=40, key=40, poles=4, adec=100,
     asus=100, drift=5, pump=70, wrate=2, oct=-2), [6, 0, 0, 0, 50, 30, 20, 20, 4], 36),
    ("trance gate", dict(group="modern", cat="pad", mode="super", det2=18, wide=50, cut=96, res=14, env=8, fdec=70, key=50,
     poles=2, adec=100, asus=100, aatk=10, drift=15, pump=100, wrate=6), [0, 20, 30, 30, 50, 25, 36, 56, 2], 56),
    ("filter pump", dict(group="modern", cat="lead", w1="saw", w2="sqr", det2=8, mix2=40, pw=40, cut=70, res=34, env=10, fdec=60,
     key=50, poles=4, adec=100, asus=100, drift=20, wob=30, pump=70, wrate=2), [10, 20, 24, 20, 50, 30, 30, 44, 4], 50),
    ("pump strings", dict(group="classic", cat="pad", w1="saw", w2="saw", det2=14, mix2=50, cut=78, res=6, env=8, fdec=70, key=60,
     poles=2, adec=100, asus=100, aatk=30, drift=30, l2rate=62, l2vib=8, l2fade=40, pump=60, wrate=2),
     [0, 60, 8, 32, 50, 24, 20, 58, 5], 62),
    ("pump organ", dict(group="modern", cat="keys", w1="sqr", w2="sqr", pw=30, semi2=12, mix2=40, cut=88, res=8, env=12, fdec=40,
     key=60, poles=2, adec=100, asus=100, drift=10, pump=75, wrate=4), [0, 30, 20, 20, 50, 40, 30, 40, 4], 40),
]
for _new, _kw, _fx, _rel in SIDECHAIN_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index("sidechain")
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)

# ---- STRINGS (14 Dec 2026, John: "should there also be a genre of strings ... I think analog lab has this"): the string
# presets that had no synth's genre gathered (their sounds unchanged but string machine's and dream strings' held level
# and tail), and four bowings they lacked: staccato bows, tremolo strings (bowed on the tempo, the pump at 1/16), a
# cello lead (an octave down) and marcato strings (an accented start, then held).
STRINGS_MOVE = ["stringer", "string machine", "dream strings", "pizzicato", "string pluck", "silk fiddle"]
STRINGS_NEW = [
    ("staccato bows", dict(group="classic", cat="pluck", w1="saw", w2="saw", det2=14, mix2=50, cut=80, res=6, env=20, fdec=30,
     key=60, poles=2, adec=50, asus=0, aatk=8, drift=25, vcut=40, vamp=40), [0, 50, 10, 26, 50, 25, 20, 50, 5], 50),
    ("tremolo strings", dict(group="classic", cat="pad", w1="saw", w2="saw", det2=16, mix2=50, cut=78, res=6, env=8, fatk=30,
     fdec=70, key=60, poles=2, adec=100, asus=100, aatk=40, drift=30, l2rate=62, l2vib=6, l2fade=40, pump=55, wrate=6),
     [0, 72, 6, 32, 50, 24, 20, 58, 5], 64),
    ("cello lead", dict(group="classic", cat="lead", w1="saw", w2="saw", det2=5, mix2=30, cut=64, res=18, env=8, fatk=40, fdec=60,
     key=50, poles=2, fmode=14, adec=100, asus=100, aatk=44, penv=-1, drift=25, vcut=40, vamp=30, l2rate=66, l2vib=20,
     l2fade=40, oct=-1), [0, 20, 6, 30, 50, 25, 20, 54, 5], 60),
    ("marcato strings", dict(group="classic", cat="pad", w1="saw", w2="saw", det2=16, mix2=50, cut=74, res=8, env=30, fdec=30,
     key=60, poles=2, adec=50, asus=75, aatk=46, drift=30, vcut=40, vamp=40, l2rate=62, l2vib=6, l2fade=50),
     [0, 72, 8, 32, 50, 24, 20, 58, 5], 62),
]
for _new, _kw, _fx, _rel in STRINGS_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index("strings")
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)
for _n in STRINGS_MOVE: _GOF[_n] = GENRES.index("strings")
# ---- INSTRUMENTS (14 Dec 2026, John: "do we have a good range of electric pianos, real piano, guitars, horns etc.?" ...
# "Build new sounds"): the families the audit found thin or missing, as far as two oscillators, FM, the filters, noise
# and drive can honestly take them (no sampled piano or strummed acoustic guitar): real basses, a drawbar organ, folk
# reeds, woodwinds, a muted horn, guitars, eastern plucks and tuned percussion. A genre of their own, after strings.
INSTRUMENTS_NEW = [
    ("upright bass", dict(group="classic", cat="bass", w1="tri", w2="sine", semi2=12, mix2=20, sub=20, noise=4, cut=52, res=10,
     env=30, fdec=26, key=50, poles=2, adec=50, asus=15, vcut=40, vamp=40, drift=10, oct=-2), [0, 0, 0, 10, 45, 20, 20, 30, 4], 30),
    ("slap bass", dict(group="modern", cat="bass", mode="fm", fmr=1, fmi=40, sub=20, cut=110, res=0, env=50, fdec=18, key=50,
     poles=2, adec=46, asus=30, vcut=60, vamp=40, colour="fm", drift=10, oct=-2), [10, 0, 0, 5, 55, 20, 20, 25, 4], 30),
    ("drawbar organ", dict(group="classic", cat="keys", w1="sine", w2="sine", semi2=12, mix2=45, w3="sine", semi3=19, mix3=40,
     cut=110, res=0, env=20, fdec=20, key=60, poles=2, drive=15, adec=100, asus=100, aatk=6, l2rate=70, l2vib=6, drift=10),
     [15, 45, 0, 25, 55, 75, 20, 40, 4], 30),
    ("accordion", dict(group="classic", cat="keys", w1="sqr", w2="sqr", pw=35, det2=10, mix2=50, cut=84, res=10, env=6, fdec=50,
     key=60, poles=2, adec=90, asus=85, aatk=26, vamp=55, vcut=30, drift=15), [5, 40, 0, 32, 55, 30, 20, 42, 4], 30),
    ("harmonica", dict(group="classic", cat="lead", w1="sqr", pw=20, noise=10, cut=76, res=24, fmode=38, env=14, fatk=30, fdec=50,
     key=60, poles=2, adec=100, asus=100, aatk=34, l2rate=76, l2vib=18, l2fade=50, vamp=40, vcut=40, drift=20),
     [10, 30, 10, 28, 50, 30, 20, 40, 4], 34),
    ("clarinet", dict(group="classic", cat="lead", w1="sqr", w2="sine", mix2=20, noise=6, cut=80, res=10, env=12, fatk=30, fdec=60,
     key=60, poles=4, adec=100, asus=100, aatk=36, l2rate=76, l2vib=12, l2fade=60, vamp=35, vcut=45, drift=15),
     [0, 30, 8, 26, 50, 25, 20, 42, 4], 34),
    # (14 Dec 2026, John: "sax and muted trumpet are very similar ... maybe sax should be a lower sax") a tenor: an octave
    # down, darker and breathier, a round reedy growl (drive into a two-pole low-pass, less band-pass than the trumpet)
    ("tenor sax", dict(group="classic", cat="lead", w1="saw", w2="sqr", pw=45, mix2=35, noise=20, cut=52, res=16, fmode=6, env=24,
     fatk=24, fdec=50, key=50, poles=2, drive=35, adec=100, asus=100, aatk=38, l2rate=72, l2vib=12, l2fade=50, vcut=55, vamp=40,
     drift=20, oct=-1), [20, 45, 12, 28, 45, 25, 20, 44, 4], 36),
    ("muted trumpet", dict(group="classic", cat="lead", w1="saw", cut=62, res=22, fmode=30, env=34, fatk=30, fdec=40, key=60,
     poles=2, adec=90, asus=75, aatk=36, l2rate=78, l2vib=10, l2fade=55, vcut=50, vamp=35, drift=15), [5, 35, 10, 26, 48, 25, 20, 42, 4], 34),
    ("funk guitar", dict(group="classic", cat="pluck", w1="saw", w2="sqr", pw=30, mix2=30, cut=74, res=30, fmode=20, env=40, fdec=30,
     key=60, poles=2, drive=10, adec=62, asus=0, vcut=50, vamp=40, drift=15), [10, 30, 0, 30, 55, 60, 20, 40, 4], 20),
    ("drive guitar", dict(group="classic", cat="lead", w1="saw", w2="saw", semi2=7, det2=6, mix2=40, cut=74, res=16, env=20, fdec=50,
     key=50, poles=4, drive=70, warm=20, adec=100, asus=85, aatk=28, l2rate=80, l2vib=10, l2fade=70, vcut=40, drift=20),
     [40, 25, 25, 25, 50, 25, 30, 40, 4], 40),
    ("koto", dict(group="modern", cat="pluck", mode="fm", fmr=3, fmi=24, cut=112, res=0, env=40, fdec=26, key=50, poles=2, penv=1,
     adec=66, asus=0, vcut=40, vamp=35, colour="fm", drift=10), [0, 25, 18, 36, 55, 25, 30, 55, 4], 30),
    ("steel drum", dict(group="modern", cat="bell", mode="fm", fmr=9, fmi=34, cut=126, res=0, env=40, fdec=30, key=50, poles=2,
     adec=88, asus=0, vcut=45, vamp=35, colour="fm", drift=10), [0, 35, 20, 45, 55, 25, 35, 70, 4], 62),
    ("xylophone", dict(group="modern", cat="bell", mode="fm", fmr=5, fmi=38, cut=126, res=0, env=40, fdec=14, key=50, poles=2,
     adec=78, asus=0, vcut=45, vamp=35, colour="fm", drift=5), [0, 35, 15, 38, 55, 25, 30, 60, 4], 56),
    ("glockenspiel", dict(group="modern", cat="bell", mode="fm", fmr=6, fmi=14, cut=126, res=0, env=30, fdec=30, key=50, poles=2,
     adec=96, asus=0, vcut=40, vamp=30, colour="fm", drift=5), [0, 35, 20, 48, 55, 25, 35, 72, 4], 66),
    ("pan flute", dict(group="classic", cat="lead", w1="sine", w2="tri", semi2=12, mix2=10, noise=22, cut=88, res=20, fmode=38,
     env=20, fatk=10, fdec=30, key=60, poles=2, adec=100, asus=90, aatk=44, l2rate=76, l2vib=10, l2fade=60, vamp=30, drift=15),
     [0, 15, 15, 35, 50, 25, 25, 55, 4], 40),
]
for _new, _kw, _fx, _rel in INSTRUMENTS_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index("instruments")
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)
# ---- VOICES (14 Dec 2026, John: "a genre that seems to be missing - choirs, or human voices"; Analog Lab has ~500): synth
# choirs as the classic machines made them, from the vowel tables (formants of u o a .. e i, made at C3, so they sit right
# around the middle of the keys), a vowel layer under saws for the string-machine choirs, and the vowel moving with the
# filter's envelope for the talking leads. No sampled voices. A genre of their own, after instruments.
VOICES_NEW = [
    ("aah choir", dict(group="modern", cat="pad", mode="wave", w1="vowel", pw=30, pwm=22, det2=12, mix2=50, cut=90, res=0, env=4,
     poles=2, adec=100, asus=100, aatk=60, l2rate=70, l2vib=8, l2fade=60, vamp=30, drift=15), [0, 65, 8, 30, 50, 20, 20, 62, 5], 50),
    ("ooh choir", dict(group="modern", cat="pad", mode="wave", w1="vowel", pw=4, pwm=14, det2=9, mix2=50, cut=80, res=0, env=0,
     poles=2, adec=100, asus=100, aatk=66, l2rate=68, l2vib=7, l2fade=60, vamp=25, drift=15), [0, 55, 0, 32, 45, 15, 20, 70, 5], 56),
    ("male choir", dict(group="classic", cat="pad", mode="wave", w1="vowel", pw=15, pwm=18, det2=7, mix2=55, cut=78, res=0, env=0,
     poles=2, drive=10, adec=100, asus=100, aatk=56, l2rate=66, l2vib=9, l2fade=60, vamp=25, drift=20, oct=-1),
     [5, 50, 0, 28, 45, 15, 20, 58, 5], 50),
    ("solina choir", dict(group="classic", cat="pad", w1="saw", w2="saw", det2=16, mix2=50, lb="vowel", lmix=50, lpos=30,
     cut=84, res=0, env=0, poles=2, adec=100, asus=100, aatk=54, vamp=20, drift=20), [0, 85, 0, 26, 50, 35, 20, 52, 5], 46),
    ("vox humana", dict(group="classic", cat="keys", w1="sqr", w2="saw", pw=40, pwm=40, det2=8, mix2=35, lb="vowel", lmix=50, lpos=12,
     cut=78, res=6, env=6, poles=2, adec=100, asus=100, aatk=42, l2rate=74, l2vib=14, l2fade=40, vamp=30, drift=15),
     [5, 72, 0, 24, 50, 30, 20, 44, 4], 34),
    ("universe voice", dict(group="modern", cat="pad", mode="wave", w1="vowel", pw=62, pwm=30, det2=14, mix2=45, noise=8, cut=98,
     res=0, env=6, poles=2, adec=100, asus=100, aatk=70, l2rate=70, l2vib=6, l2fade=70, vamp=25, drift=10),
     [0, 70, 14, 31, 55, 20, 30, 76, 6], 60),
    ("breath choir", dict(group="modern", cat="pad", mode="wave", w1="vowel", pw=36, pwm=40, det2=10, mix2=50, noise=34, cut=84,
     res=12, fmode=20, env=0, poles=2, adec=100, asus=100, aatk=76, l2rate=64, l2vib=5, l2fade=70, vamp=20, drift=10),
     [0, 60, 0, 30, 55, 15, 20, 80, 5], 62),
    ("angel voices", dict(group="modern", cat="pad", mode="wave", w1="vowel", pw=88, pwm=20, semi2=12, mix2=35, det2=6, cut=100,
     res=0, env=4, poles=2, adec=100, asus=100, aatk=78, l2rate=72, l2vib=6, l2fade=70, vamp=20, drift=10),
     [0, 60, 18, 30, 55, 20, 35, 86, 7], 66),
    ("aah stab", dict(group="modern", cat="pluck", mode="wave", w1="vowel", pw=30, det2=14, mix2=50, cut=104, res=0, env=20,
     fdec=40, poles=2, adec=56, asus=0, vamp=40, vcut=30, drift=10), [5, 40, 20, 30, 55, 25, 30, 60, 5], 40),
    ("vocoder lead", dict(group="modern", cat="lead", w1="saw", w2="saw", semi2=-12, det2=10, mix2=45, lb="vowel", lmix=85, lpos=45, cut=104,
     res=20, env=30, fatk=20, fdec=40, key=50, poles=2, adec=100, asus=90, aatk=20, l2rate=76, l2vib=8, l2fade=60, vamp=40,
     drift=10), [10, 62, 18, 16, 55, 30, 30, 44, 4], 26),
    ("talk box", dict(group="classic", cat="lead", w1="saw", lb="vowel", lmix=80, lpos=4, cut=92, res=24, fmode=30, env=70,
     fatk=16, fdec=44, key=50, poles=2, drive=25, adec=100, asus=85, aatk=6, l2rate=76, l2vib=10, l2fade=60, vamp=50, vcut=40,
     drift=15), [20, 25, 22, 12, 55, 30, 30, 40, 4], 24),
]
for _new, _kw, _fx, _rel in VOICES_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index("voices")
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if _d["cat"] != "bass" and "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)
for _n in ["choir haze", "robot voice"]: _GOF[_n] = GENRES.index("voices")
assert len(P) <= 390   # (more value 511 is kept for "just picked": synth.h kMoreDefault) "more preset" (121 + the number, up to 511) reaches number 390 at most

# ---- DUO_NEW (19 Dec 2026, John: "build some more unique and interesting linked sounds for dd"): ten sounds made to play
# both parts of dragonfly duo at once (Anchor Arp's bass notes and its melody), each in the lean voice's reach (analog,
# super, sync or one FM pair; no fold, warmth, band-pass or pump). New numbers at the end; the anchor arp genre.
# name, fields, fx (drive, chorus, delay, reverb, tone, speed, repeats, size, time), release
DUO_NEW = [
    ("glass marimba", dict(group="modern", cat="bell", mode="fm", w1="sine", fmr=5, fmi=26, cut=116, res=0, env=6, fdec=36,
     adec=44, asus=0, poles=2, vamp=30, vcut=30), [0, 10, 25, 30, 55, 25, 35, 55, 4], 40),
    ("acid pluck", dict(group="modern", cat="pluck", w1="saw", w2="sqr", semi2=-12, mix2=25, cut=62, res=58, env=50, fdec=30,
     key=40, drive=15, adec=36, asus=0), [25, 0, 25, 10, 60, 30, 35, 30, 4], 36),
    ("choir mist", dict(group="modern", cat="arp", w1="tri", w2="tri", det2=14, mix2=50, noise=8, cut=70, res=22, env=26,
     fdec=55, adec=75, asus=50, aatk=30, l2rate=60, l2vib=6, poles=2), [0, 45, 20, 45, 50, 20, 40, 70, 5], 60),
    ("brass sync", dict(group="modern", cat="lead", mode="sync", semi2=12, det2=6, sub=25, cut=84, res=15, env=26, fdec=44,
     drive=20, adec=55, asus=35, fatk=20), [15, 15, 20, 20, 55, 35, 35, 45, 4], 50),
    ("hollow pipe", dict(group="classic", cat="keys", w1="sqr", w2="sine", semi2=12, mix2=50, pw=18, noise=15, cut=84, res=8,
     env=10, fdec=50, adec=75, asus=55, aatk=25, poles=2), [0, 20, 15, 35, 50, 25, 30, 60, 5], 50),
    ("tape keys", dict(group="classic", cat="keys", w1="tri", w2="sqr", det2=9, mix2=40, pw=40, cut=86, res=12, env=18,
     fdec=48, adec=52, asus=25, wob=12, wrate=1, poles=2), [10, 40, 10, 25, 45, 15, 30, 45, 4], 46),
    ("sub sparkle", dict(group="modern", cat="arp", w1="sine", w2="sqr", semi2=24, mix2=50, pw=20, noise=5, cut=112, res=30,
     env=40, fdec=28, adec=40, asus=12), [0, 10, 30, 25, 60, 30, 40, 50, 4], 40),
    ("chip grit", dict(group="pioneers", cat="arp", w1="sqr", w2="sqr", semi2=12, det2=4, mix2=30, pw=8, sh=60, cut=118,
     res=25, env=20, fdec=30, drive=50, adec=34, asus=25, poles=2), [20, 0, 25, 10, 60, 30, 30, 30, 2], 36),
    ("detune stab", dict(group="modern", cat="pluck", mode="super", det2=70, cut=92, res=35, env=50, fdec=24,
     adec=40, asus=15), [5, 10, 25, 30, 55, 30, 35, 55, 4], 40),
    ("bell bass", dict(group="modern", cat="bass", mode="fm", w1="sine", fmr=7, fmi=42, sub=25, cut=110, res=5, env=10, fdec=38,
     adec=62, asus=0, poles=2), [10, 0, 10, 15, 50, 30, 25, 30, 2], 50),
]
for _new, _kw, _fx, _rel in DUO_NEW:
    _d = dict(DEFAULT); _d.update(_kw); _d["name"] = _new
    assert len(_new) <= 15 and all(k in DEFAULT for k in _kw) and _new not in _GOF, _new
    P.append(_d)
    _GOF[_new] = GENRES.index("anchor arp")
    FX_FINAL[_new] = list(_fx)
    RELEASE_HAND[_new] = _rel
    if "oct" not in _kw: _d["oct"] = 0
    if _d["drift"] is None: _d["drift"] = DRIFT_ERA[_d["group"]]
    _norm(_d)
# what MORPH moves on them: no wavefolder or drive (their steps jump), the FM ones by their index
HAND.update({"glass marimba": dict(fmi=30, cut=4, env=8, fdec=12), "acid pluck": dict(cut=8, env=14, fdec=15),
             "bell bass": dict(fmi=30, cut=4, sub=10, fdec=12)})   # (and no level fall: its integer steps jump on a pluck)
assert len(P) <= 390

# ---- the auto-tuner's nudges (tools/shine.py), last of all
_sp = _os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "shine.txt")
SHINE = {}
if _os.path.exists(_sp):
    for _line in open(_sp):
        if not _line.strip() or _line.startswith("#"): continue
        _n, _k, _v = _line.rstrip("\n").split("\t"); SHINE.setdefault(_n, {})[_k] = int(_v)
for _n, _kw in SHINE.items():
    _d = next(x for x in P if x["name"] == _n)
    for _k, _v in _kw.items():
        if _k.startswith("fx."): FX_FINAL[_n][FX_FIELDS.index(_k[3:])] = _v
        elif _k == "release": RELEASE_HAND[_n] = _v   # its own fade after key-up (kRelease)
        else: assert _k in DEFAULT, (_n, _k); _d[_k] = _v
# FM SOFT (14 Dec 2026, John: "in the fm seven genre, turn default brightness down, they all sound better without the
# harsh metallic sound"): baked in as BRIGHTNESS about a third of the way down would set them: the filter from fully
# open to MIDI 115 (about 6 kHz, following the key by half), and both FM pairs' depth down by 10 (at most 40% of it).
FM_SOFT = "seven ep,seven tine,seven bell,seven bass,seven marimba,seven brass,seven clav,seven harp,seven organ".split(",")
for _d in P:
    if _d["name"] in FM_SOFT:
        _d["cut"] = min(_d["cut"], 115)
        for _k in ("fmi", "fmi2"): _d[_k] = _d[_k] - min(10, (_d[_k] * 2) // 5)
# FM ATTACK (14 Dec 2026, John: "seven ep sounds better defaulted to this level, and seven tine to the other image ...
# many still have a harsh immediate attack"): seven ep and seven tine take BRIGHTNESS where John set it on the unit
# (scope marker ~20 and ~19 semitones over the axis's start: BRIGHTNESS -25 and -26 of 50), baked in as the synth does
# it (the cutoff down 36 x 25/50 semitones, both FM pairs' depth down 3/5 of it). Then every fm seven preset's strike
# softened: the second FM pair (the bright burst that falls with the envelope) lower, and a few ms of level attack so
# the first cycle isn't a click; measured by tests/attack_test.cpp (energy over 2.5 kHz in the first 30 ms).
FM_BAKE = {"seven ep": -25, "seven tine": -26}
FM_ATTACK = {   # name: (second pair's depth x, first pair's depth -, level attack at least)
    "seven ep": (1.0, 0, 0), "seven tine": (1.0, 0, 0), "seven bell": (0.75, 0, 4), "seven bass": (0.7, 0, 4),
    "seven marimba": (0.8, 0, 4), "seven brass": (0.8, 0, 0), "seven clav": (0.4, 10, 4), "seven harp": (0.8, 0, 4),
    "seven organ": (0.8, 0, 6)}
for _d in P:
    _k = FM_BAKE.get(_d["name"])
    if _k is not None:
        _tr = max(0, min(36, _d["cut"] - 28))
        _d["cut"] = _d["cut"] + (_k * _tr * 41 >> 11 if _k * _tr >= 0 else -((-_k * _tr * 41) >> 11))
        for _f in ("fmi", "fmi2"): _d[_f] = max(0, _d[_f] + int(_k * 3 / 5))
    _a = FM_ATTACK.get(_d["name"])
    if _a:
        _d["fmi2"] = int(round(_d["fmi2"] * _a[0])); _d["fmi"] = max(0, _d["fmi"] - _a[1])
        if _a[2] and _d["aatk"] < _a[2]: _d["aatk"] = _a[2]
# CHARACTER (14 Dec 2026, John "1 and 2": the classic genres against their synths' measured character,
# /mnt/project-files/analog-lab/classic-synth-profiles.md, ranked against each other): prophecy narrow, dry and steady
# (a Prophet's core is near mono); jove brighter, its core narrower (a Jupiter's width is in its pads); june wide
# everywhere, basses too (a Juno's chorus on all); vector's tails shorter and its attacks quicker (a VS is instant).
def _fx(n, k, v): FX_FINAL[n][FX_FIELDS.index(k)] = max(0, min(100, int(round(v))))
def _fxv(n, k): return FX_FINAL[n][FX_FIELDS.index(k)]
for _n in GENRE["prophecy"].split(","):
    _d = next(x for x in P if x["name"] == _n); pad = _d["cat"] == "pad"
    _fx(_n, "chorus", _fxv(_n, "chorus") * (0.45 if pad else 0.3)); _fx(_n, "reverb", _fxv(_n, "reverb") * 0.7)
    _fx(_n, "size", _fxv(_n, "size") - 10); _fx(_n, "repeats", _fxv(_n, "repeats") * 0.7)
    _d["drift"] = (_d["drift"] * 3) // 5; _d["l2cut"] = (_d["l2cut"] * 3) // 5; _d["l2vib"] = (_d["l2vib"] * 3) // 5
    if _d["cat"] == "pad": RELEASE_HAND[_n] = min(release_of(_d), 62)
for _n in GENRE["jove"].split(","):
    _d = next(x for x in P if x["name"] == _n)
    if _d["cat"] != "bass": _d["cut"] = min(127, _d["cut"] + 6)
    if _d["cat"] not in ("pad", "fx"): _fx(_n, "chorus", _fxv(_n, "chorus") * 0.3)
for _n in GENRE["june"].split(","):
    _d = next(x for x in P if x["name"] == _n)
    _fx(_n, "chorus", max(_fxv(_n, "chorus"), 60 if _d["cat"] == "bass" else 75))
for _n in GENRE["vector"].split(","):
    _d = next(x for x in P if x["name"] == _n)
    _fx(_n, "size", _fxv(_n, "size") - 15); _fx(_n, "reverb", _fxv(_n, "reverb") * 0.8); _fx(_n, "repeats", _fxv(_n, "repeats") * 0.7)
    _d["aatk"] = _d["aatk"] // 2; _d["fatk"] = _d["fatk"] // 2
    if _d["cat"] == "pad": RELEASE_HAND[_n] = min(release_of(_d), 62)
# BRIGHT FIX (14 Dec 2026, John: "check that the default brightness levels are correct and best for all presets"): the
# bench's brightness measures (energy 1-4 kHz and above 4 kHz against Analog Lab's medians by kind, brightness after the
# strike against the kind and the instrument named) found these too harsh or too dull at the middle of BRIGHTNESS; each
# filter moves by the semitones given. Left as they are on purpose: the ambient drones (dark by design), fm seven (made
# softer at John's ask), the vowel and choir wavetables (their formants are the mids), chip square (chiptune), air pad
# and ms hp pluck (high-pass sounds: their top is the point; a lower cutoff left them as bright).
BRIGHT_FIX = {"harpsichord": -4, "ice crystals": -4, "pipe organ": -4,
              "shimmer veil": -4, "far choir": -4, "clav": -3,
              "obie brass": 6, "cs brass": 6, "prophecy horns": 6, "sweet dreamer": 6, "berlin school": 6,
              "midnight disco": 4, "swamp seq": 4, "sh seq": 6, "velo keys": 4, "sweep pad": 4}
for _n, _v in BRIGHT_FIX.items():
    _d = next(x for x in P if x["name"] == _n)
    _d["cut"] = max(0, min(127, _d["cut"] + _v))
# SOFT ATTACK (14 Dec 2026, John: "six keys ... and a lot of other hard attack presets sound better with a slightly
# lesser attack", after setting the unit's own attack a little above none): the keys that started at full level within
# 1-3 ms (tests/onset_test.cpp) get a short level attack instead: synth keys ~19 ms (34), lo-fi keys ~13 ms (30),
# organs ~11 ms (28), electric pianos and the house chord stab ~8 ms (25), clavs ~3 ms (12: only the click goes). Left
# hard on purpose: harpsichord and vibes (their strike is the instrument), plucks, bells, basses, zaps, arps and the
# sidechain genre. TIME's left half still shortens these (s.aatk = aatk + time/2), back to ~1 ms at its far left.
SOFT_ATTACK = {"six keys": 34, "cs keys": 34, "prophecy keys": 34, "velo keys": 34, "glass keys": 34, "morph keys": 34,
               "dusty keys": 30, "farfisa": 28, "nineties organ": 28, "organ table": 28, "june organ": 28,
               "cz organ": 28, "seven organ": 28, "tine piano": 25, "wurly": 25, "electric grand": 25, "cz piano": 25,
               "house chord": 25, "clav": 12, "seven clav": 12}
for _n, _v in SOFT_ATTACK.items():
    _d = next(x for x in P if x["name"] == _n)
    _d["aatk"] = max(_d["aatk"], _v)
# DRIER (14 Dec 2026, John: most presets had "massive reverb" when auditioned; chose "drier, pads keep theirs", "but some
# leads can keep their massive reverb and delays"): the reverb and room the auto-tuner added to match Analog Lab's (wet,
# demo) preview clips, halved on leads, keys, plucks, arps and bells, the room 15 smaller; what falls under 8 goes to 0
# (dry: the reverb then costs nothing). Echoes unchanged. Pads, fx and the ambient genre keep theirs; so do the leads
# whose space is their style (trance, synthwave and kosmische leads, the ribbon, the flutes).
KEEP_SPACE = {"supersaw", "sync lead", "eurodance lead", "dutch lead", "hollow fifth", "home computer", "sweet dreamer",
              "synthwave", "soft lead", "cs ribbon", "jove eight sync", "breathy flute", "pan flute"}
_RV, _SZ = FX_FIELDS.index("reverb"), FX_FIELDS.index("size")
for _d in P:
    if _d["cat"] not in ("lead", "keys", "pluck", "arp", "bell") or _d["name"] in KEEP_SPACE: continue
    if GENRES[_GOF[_d["name"]]] == "ambient": continue
    _f = FX_FINAL[_d["name"]]
    _r = int(round(_f[_RV] * 0.5)); _f[_RV] = _r if _r >= 8 else 0
    _f[_SZ] = max(20, _f[_SZ] - 15)
# ROOMS (14 Dec 2026, John: "do all pads have the same size big reverb? ... could be varied to widen the differences
# between them. Same with the leads that kept the big reverb"): most lush pads sat on one of two rooms (size 63 or 70,
# reverb 36 or 44). Each pad now gets a room for how it moves: a quick one a plate, a slower swell a hall, the slowest
# blooms a large hall or a cathedral; string ensembles a scoring stage, brass pads a smaller chamber; and a small turn of
# its own from its name, so no two neighbours share one. The ambient genre keeps its own (already varied, the largest).
# The spacious leads get a room each by hand.
def _jit(n, k): return (sum(ord(ch) * (i + 1) for i, ch in enumerate(n)) % (2 * k + 1)) - k
_STRINGS = {"stringer", "string machine", "dream strings", "cs strings", "six strings", "jove strings", "june strings",
            "analog strings", "tremolo strings", "marcato strings", "pump strings", "prophecy string"}
_BRASS = {"jove brass", "cinema brass", "swell brass", "prophecy horns"}
LEAD_ROOM = {"supersaw": (34, 70), "dutch lead": (32, 64), "eurodance lead": (28, 58), "sync lead": (26, 52),
             "sweet dreamer": (34, 60), "synthwave": (26, 50), "soft lead": (30, 56), "hollow fifth": (22, 40),
             "home computer": (24, 44), "jove eight sync": (32, 62), "cs ribbon": (36, 68), "breathy flute": (28, 58),
             "pan flute": (38, 74)}   # (reverb, size)
# Four of the spacious leads shared a dotted-eighth echo: three move off it (John: "check there is lots of variation in
# delays too"), so the set now covers 1/16, 1/8T, 1/4T, 1/8D, 1/4, 1/4D and 1/2.
_DL, _RP, _TM = FX_FIELDS.index("delay"), FX_FIELDS.index("repeats"), FX_FIELDS.index("time")
ROOM_TRIM = {"starlit pad": -4}   # its heavy chorus feeds the room: 1.38x dry at 29 (fx_presets_test)
LEAD_ECHO = {"soft lead": (28, 38, 3), "cs ribbon": (26, 52, 7), "breathy flute": (24, 30, 6)}   # (delay, repeats, time)
for _d in P:
    _n = _d["name"]; _f = FX_FINAL[_n]
    if _n in LEAD_ROOM:
        _f[_RV], _f[_SZ] = LEAD_ROOM[_n]
        if _n in LEAD_ECHO: _f[_DL], _f[_RP], _f[_TM] = LEAD_ECHO[_n]
        continue
    if _d["cat"] != "pad" or GENRES[_GOF[_n]] == "ambient" or _d["pump"]: continue
    _a = _d["aatk"]
    if _n in _BRASS: _rv, _sz = 22, 44
    elif _n in _STRINGS: _rv, _sz = 28, 56
    elif _a < 60: _rv, _sz = 26, 48      # a plate
    elif _a < 70: _rv, _sz = 32, 60      # a hall
    elif _a < 80: _rv, _sz = 31, 72      # a large hall
    else: _rv, _sz = 33, 84              # a cathedral
    # (the slowest swells: their reverb kept under 1.35x their dry level, fx_presets_test)
    _f[_RV] = max(0, min(32 if _a >= 70 else 100, _rv + _jit(_n, 4) + ROOM_TRIM.get(_n, 0)))
    _f[_SZ] = max(20, min(100, _sz + 2 * _jit(_n[::-1], 4)))
# (14 Dec 2026, John on the voices: "reverbs would sound good on these, but vary them") every voice its own room, by hand,
# after DRIER and ROOMS: a chamber for the stab and the talking leads, halls for the choirs, a cathedral for the angels.
VOICE_ROOM = {"aah choir": (34, 64), "ooh choir": (30, 74), "male choir": (28, 58), "solina choir": (24, 48),
              "vox humana": (22, 40), "universe voice": (33, 82), "breath choir": (31, 88), "angel voices": (32, 94),
              "aah stab": (30, 52), "vocoder lead": (20, 44), "talk box": (16, 36), "choir haze": (32, 70),
              "robot voice": (22, 56)}   # (reverb, size)
for _n, (_rv, _sz) in VOICE_ROOM.items(): FX_FINAL[_n][_RV], FX_FINAL[_n][_SZ] = _rv, _sz
for _d in P:   # the unit's budget still holds (FM's second pair counts as a heavy extra)
    _heavy = [k for k, on in [("saws5", _d["saws5"] and _d["mode"] == "super"), ("wide", _d["wide"] and _d["mode"] == "super"),
              ("layer", _d["lmix"] and _d["mode"] != "wave"), ("three", _d["mix3"] and _d["mode"] in ("analog", "fm")),
              ("warm", _d["warm"]), ("mode4", _d["fmode"] and _d["poles"] >= 4)] if on]
    assert len(_heavy) <= 2, (_d["name"], _heavy)


# (last, over every pass above) the anchor arp genre rings with Anchor Arp (18 Dec 2026, John: "very short notes, too short to be musical"): Anchor Arp
# plays a sixteenth (125 ms at 120 bpm) to an eighth, and these levels fell to a quarter in 2 to 20 ms, so every note
# was a click and a quiet tail (the genre's SWEEP and ACCENT are the arp's, so no knob lengthens them). Now each keeps
# its level within 6 dB of the start for 45 ms or more (a bass 60 ms) and holds at a quarter (-12 dB) or more; the
# filter's fall, the snap, is as it was. Acid line, acid fold, deep anchor and jump glass already rang and stay.
for _n, (_a, _s) in {"dark minimal": (64, 25), "night drive": (58, 40), "pro bass": (63, 30), "ratchet acid": (64, 25),
                     "mandarin seq": (59, 30), "berlin school": (59, 30), "midnight disco": (59, 30),
                     "trance arp": (60, 25), "gate arp": (68, 12), "anchor pulse": (60, 25), "twin layer": (60, 25),
                     "swamp seq": (60, 25), "octave hop": (60, 25), "sync stepper": (60, 25), "dragonfly arp": (60, 25),
                     "fm ratchet": (67, 0)}.items():
    _d = next(x for x in P if x["name"] == _n)
    _d["morph_pluck"] = _d["adec"] <= 45 and _d["asus"] <= 20   # its MORPH stays as it was (a pluck's: left shorter)
    _d["adec"], _d["asus"] = _a, _s

# (18 Dec 2026, John: "are all dd presets built to take full advantage of all aa new features?") the duo's sounds that sat on
# the neutral arp settings (split 40, sweep 20, accent 40, no velocity reach) now each have their own, by character: the
# SPLIT's reach (how far the bass darkens and the melody brightens), the tempo sweep, the ACCENT a ratchet or jump gets,
# and how far velocity reaches (level, cutoff). Basses bite harder on ratchets and jumps (the plucked ones less, they have their
# own attack); arps and plucks sweep and accent more; chords and bells are gentler and answer velocity. By name, over every pass.
# name: (split, sweep, accent, vamp, vcut)
DUO_ARP = {
    "tempo wobble": (20, 40, 45, 0, 20), "reese drift": (45, 30, 55, 0, 20), "pump saw": (40, 20, 60, 0, 20),
    "finger bass": (40, 20, 30, 40, 40), "dx bass": (40, 20, 45, 20, 24), "jungle reese": (45, 30, 55, 0, 20),
    "electro buzz": (40, 20, 65, 0, 25), "eskibeat": (45, 20, 60, 0, 20), "early wob": (40, 40, 50, 0, 20),
    "cs bass": (40, 20, 50, 40, 40), "sh pwm bass": (40, 20, 50, 30, 40), "six bass": (40, 20, 45, 30, 40),
    "upright bass": (40, 20, 25, 40, 40), "slap bass": (40, 20, 55, 40, 60), "night drive": (60, 20, 40, 0, 20),
    "bubble arp": (50, 40, 55, 15, 25), "goa arp": (50, 40, 60, 20, 30), "italo arp": (40, 40, 55, 20, 30),
    "equinox arp": (40, 40, 50, 20, 30), "ms buzz arp": (50, 40, 55, 15, 40), "sh seq": (50, 40, 60, 15, 40),
    "six arp": (40, 40, 55, 15, 40), "jove pluck": (40, 20, 50, 20, 35), "string pluck": (40, 20, 45, 20, 30),
    "future pluck": (50, 20, 60, 20, 30), "hyper pluck": (50, 20, 65, 20, 30), "silk pluck": (40, 20, 40, 20, 25),
    "june pluck": (40, 20, 50, 20, 35), "dub chord": (50, 20, 35, 20, 30), "minimal blip": (50, 30, 55, 15, 35),
    "big room stab": (40, 20, 30, 25, 35), "six chord": (40, 20, 30, 30, 40), "staccato bows": (40, 20, 30, 40, 40),
    "koto": (35, 20, 35, 35, 40), "music box": (30, 20, 25, 30, 25), "harmonic drift": (30, 20, 20, 30, 30),
    "gamelan": (30, 20, 25, 30, 30), "jove bells": (30, 20, 25, 30, 30), "prophecy mod": (35, 20, 30, 30, 30),
    "frozen bell": (30, 20, 20, 30, 30), "steel drum": (35, 20, 35, 35, 45), "xylophone": (35, 20, 40, 35, 45),
    "glockenspiel": (30, 20, 25, 30, 40),
    # the "both" sounds (one sound for the bass and the movement): a firm split, so the two roles sound apart
    "chip square": (70, 30, 55, 20, 30), "sh saw lead": (55, 30, 50, 20, 35), "sh pwm lead": (60, 30, 50, 20, 35),
    "supersaw": (60, 30, 50, 20, 30), "home computer": (65, 30, 55, 15, 30), "hollow fifth": (60, 30, 45, 15, 30),
    "jove eight sync": (60, 40, 55, 15, 30), "cs keys": (55, 20, 40, 30, 40), "six keys": (55, 20, 40, 30, 40),
    "house chord": (65, 20, 50, 25, 35),
    # (19 Dec 2026) the new linked sounds (DUO_NEW)
    "glass marimba": (55, 20, 45, 30, 30), "acid pluck": (50, 40, 70, 15, 30), "choir mist": (45, 30, 30, 25, 25),
    "brass sync": (55, 30, 55, 25, 35), "hollow pipe": (45, 20, 35, 30, 30), "tape keys": (50, 20, 40, 30, 35),
    "sub sparkle": (65, 30, 50, 20, 30), "chip grit": (40, 40, 60, 15, 30), "detune stab": (55, 30, 55, 25, 30),
    "bell bass": (70, 20, 45, 25, 30)}
for _n, (_sp, _sw, _ac, _va, _vc) in DUO_ARP.items():
    _d = next(x for x in P if x["name"] == _n)
    _d["split"], _d["sweep"], _d["accent"], _d["vamp"], _d["vcut"] = _sp, _sw, _ac, _va, _vc

if __name__ == "__main__":
    main()
