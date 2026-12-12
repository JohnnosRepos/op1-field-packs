#!/usr/bin/env python3
"""Writes presets.h for Dragonfly from the list below. Names only hint at the instruments and artists they nod to.
Run from the source folder: python3 tools/gen_presets.py > presets.h

Fields (see synth.h, struct Preset): every field not given takes DEFAULT's value.
  cut is the cutoff as a MIDI note number (60 middle C ~262 Hz, 84 ~1 kHz, 96 ~2.1 kHz, 108 ~4.2 kHz, 120 ~8.4 kHz).
  env is the filter envelope's reach in semitones. fdec/adec: 0..100 = 3 ms..6 s (40 ~65 ms, 50 ~0.13 s, 60 ~0.3 s,
  70 ~0.6 s, 80 ~1.3 s). wrate: 0 bar, 1 half, 2 quarter, 3 quarter triplet, 4 eighth, 5 eighth triplet, 6 sixteenth.
  fmr: 0 x0.5, 1 x1, 2 x2, 3 x3, 4 x3.5, 5 x4, 6 x5, 7 x7.
  mode ring: osc 1 plus osc 1 times osc 2 (mix2 is the ring's share). penv: the pitch at the note's start, semitones,
  falling with the filter envelope. sh: a random cutoff each note (sample and hold). fold: the wavefolder.
"""

FIELDS = ["group", "cat", "mode", "w1", "w2", "semi2", "det2", "mix2", "sub", "noise", "pw", "pwm", "cut", "res", "env",
          "fdec", "key", "poles", "drive", "adec", "asus", "wob", "wrate", "fmr", "fmi", "split", "sweep",
          "accent", "level", "penv", "sh", "fold", "lb", "lmix", "lpos", "lsemi"]
DEFAULT = dict(group="classic", cat=None, mode="analog", w1="saw", w2="saw", semi2=0, det2=0, mix2=0, sub=0, noise=0, pw=50,
               pwm=0, cut=80, res=20, env=36, fdec=45, key=50, poles=4, drive=0, adec=60, asus=40, wob=0, wrate=4,
               fmr=1, fmi=0, colour="detune", split=40, sweep=20, accent=40, level=60, penv=0, sh=0, fold=0, lb="basic", lmix=0, lpos=40, lsemi=0)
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


def morph_of(d):
    m = {k: 0 for k in MORPH_FIELDS}
    if d["name"] in HAND:
        m.update(HAND[d["name"]]); return m
    m.update(LEAD[d["colour"]])
    pluck = d["adec"] <= 45 and d["asus"] <= 20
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
            def fix(t, ratio):
                now = d["level"] + t
                want = now / ratio if ratio > 0.05 else now * 3
                return max(-120, min(127, int(round(want - d["level"]))))
            trims[n] = (fix(tl, l), fix(tr, r))
        with open(tp, "w") as f:
            for n, (l, r) in trims.items(): f.write("%s\t%d\t%d\n" % (n, l, r))
    out.append("const Morph kMorphs[kPresetCount] = {")
    for d in P:
        m = morph_of(d)
        tl, tr = trims.get(d["name"], (0, 0))
        vals = [m[k] for k in MORPH_FIELDS] + [tr, tl]
        out.append("    {" + ", ".join(str(v) for v in vals) + "},   // " + d["name"])
    out.append("};")
    names = ", ".join(f'"{d["name"]}"' for d in P)
    print("\n".join(out))


if __name__ == "__main__":
    main()
