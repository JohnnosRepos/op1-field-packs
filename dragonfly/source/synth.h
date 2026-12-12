// Dragonfly for the OP-1 Field: one voice of the synth, in whole numbers only, so the same code runs on the unit's
// Blackfin, on a computer for the tests, and in a browser for the preview.
//
// A voice: two oscillators (saw, pulse, triangle or sine; or three detuned saws; or a two-operator FM pair; or a
// hard-synced pair), a sub square an octave down, noise, a resonant low-pass state-variable filter (2 or 4 poles) with
// its own envelope, a soft-clip drive, and an internal level contour. The unit's own ADSR shapes the volume after it.
//
// The knobs: 1 picks one of the presets below; 2 to 8 tweak it from the middle (50 plays the preset as it is):
//   cutoff, resonance, morph (several settings at once, the preset's own), split, sweep, accent, pan.
// Split, sweep and accent use what Anchor Arp tells (role of a note, place in the loop): see role_* and render().
//
// Rules of the unit's audio thread: no division by a variable but udiv (no runtime), no 64-bit products, no floats,
// no calls of the unit, fewer than 1 KiB of stack.
#pragma once
#include "tables.h"
#include "wavetables.h"

namespace df {

typedef unsigned u32;
typedef int i32;
typedef unsigned char u8;
typedef signed char i8;
typedef unsigned short u16;

enum { FRAMES = 128, SUB = 16, SUBS = FRAMES / SUB };
enum { PPreset = 0, PCutoff, PRes, PMorph, PSplit, PSweep, PAccent, PPan, PCount };
enum Mode { MAnalog = 0, MSuper, MFm, MSync, MRing, MWave };
// wave mode: w1 names the bank of kWt (see tools/gen_wavetables.py), pw the place in it, fmi the filter envelope's push
// along it, pwm its slow wander; the tempo wobble scans it too. Osc 2 reads the same bank at semi2 and det2.
enum Bank { BBasic = 0, BVowel, BReso, BOrgan, BDigital, BSync, BFold, BGlass };
enum Wave { WSaw = 0, WSqr, WTri, WSine };
enum Group { GClassic = 0, GPioneer, GModern, GGroups };
// what kind of sound a preset is, shown on the page with its era; the blue knob walks through them in this order
enum Category { CBass = 0, CLead, CPluck, CArp, CPad, CKeys, CBell, CFx, CCats };
// A note's role, as Anchor Arp tells it (bits of its link), or 0 for a note it did not play.
enum { RLinked = 1, RMove = 2, RRepeat = 4, RRatchet = 8, RJump = 16 };

struct Preset {
    char name[16];
    u8 group, cat, mode, w1, w2;
    i8 semi2;        // osc 2 in semitones (sync: the slave's start above the master)
    u8 det2;         // osc 2 detune in cents (super: the spread; sync: how far the envelope sweeps the slave, semitones)
    u8 mix2;         // osc 2's share, 0..100
    u8 sub, noise;   // 0..100
    u8 pw, pwm;      // pulse width 3..97, its slow wander 0..100
    u8 cut, res;     // cutoff in semitones (MIDI numbers: 60 middle C, 96 about 2 kHz), resonance 0..100
    i8 env;          // the filter envelope's reach, semitones
    u8 fdec;         // the filter envelope's fall, 0..100 (3 ms to 6 s)
    u8 key;          // keyboard follow 0..100
    u8 poles;        // 2 or 4
    u8 drive;        // 0..100
    u8 adec, asus;   // the level contour: fall 0..100, the level it falls to 0..100 (100: held)
    u8 wob, wrate;   // the tempo wobble on the cutoff, 0..100, and its length (kWobLen)
    u8 fmr, fmi;     // FM: the modulator's ratio (kFmRatio), its depth 0..100
    u8 split, sweep, accent, level;
    i8 penv;         // the pitch envelope: semitones at the note's start, falling with the filter envelope
    u8 sh;           // sample and hold: a random cutoff for each note, 0..100 (+-36 semitones at 100)
    u8 fold;         // the wavefolder before the filter, 0..100
    u8 lb, lmix, lpos; i8 lsemi;   // a wavetable layer under the sound (not in wave mode): bank, share 0..100 (0: none), place 0..100, semitones above
};

// What the MORPH knob does to a preset, at its far right (the far left is the mirror image): see tools/gen_presets.py.
struct Morph { i8 cut, env, fdec, adec, det, pw, fmi, sync, fold, drive, wob, sub, lvr, lvl; };   // lvr, lvl: level trims at the right and left ends

// The wobble's lengths in beats, Q10: 1 bar, 1/2, 1/4, 1/4 triplet, 1/8, 1/8 triplet, 1/16.
const u32 kWobLen[7] = {4096, 2048, 1024, 683, 512, 341, 256};
// The FM modulator's ratio as semitones above the carrier, Q8: 0.5, 1, 2, 3, 3.5, 4, 5, 7.
const i32 kFmRatio[8] = {-3072, 0, 3072, 4869, 5554, 6144, 7132, 8625};

#include "presets.h"

// ---------------------------------------------------------------- whole-number helpers

inline u32 udivmod(u32 n, u32 d, u32* rem) {
    if (d == 0) { if (rem) *rem = 0; return 0xffffffffu; }
    u32 q = 0, r = 0;
    for (i32 bit = 31; bit >= 0; --bit) {
        r = (r << 1) | ((n >> bit) & 1u);
        if (r >= d) { r -= d; q |= 1u << bit; }
    }
    if (rem) *rem = r;
    return q;
}
inline u32 udiv(u32 n, u32 d) { return udivmod(n, d, 0); }
inline i32 clampi(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }
// n mod 12 for -1200..3000, by a multiply (a loop of subtractions can compile to a division).
inline u32 mod12(i32 n) { const i32 w = n + 1200; return (u32)(w - ((w * 43691) >> 19) * 12); }
// a * f / 65536 for f below 65536, without a 64-bit product.
inline u32 umulq(u32 a, u32 f) { return (a >> 16) * f + (((a & 0xffffu) * f) >> 16); }

// Leading zero bits of x (x not 0): one instruction on the Blackfin, five steps elsewhere (no runtime either way).
inline u32 lead_zeros(u32 x) {
#ifdef __bfin__
    return (i32)x < 0 ? 0u : (u32)__builtin_bfin_norm_fr1x32((i32)x) + 1u;
#else
    u32 n = 0;
    if (!(x >> 16)) { x <<= 16; n += 16; }
    if (!(x >> 24)) { x <<= 8; n += 8; }
    if (!(x >> 28)) { x <<= 4; n += 4; }
    if (!(x >> 30)) { x <<= 2; n += 2; }
    if (!(x >> 31)) n += 1;
    return n;
#endif
}
// v * 4, held to the 32-bit range: one instruction on the Blackfin (a saturating shift).
inline i32 sat_x4(i32 v) {
#ifdef __bfin__
    return __builtin_bfin_shl_fr1x32(v, 2);
#else
    return v > 0x1fffffff ? 0x7fffffff : v < -0x20000000 ? (i32)0x80000000u : v * 4;
#endif
}
// 2^31 / d, to about 1 part in 60,000, without a division: a table of 1 / (1 + i/256), read between its steps.
// A division loop costs about 900 cycles on the unit; this about 30.
inline u32 recip31(u32 d) {
    if (d < 2u) return 0x7fffffffu;
    const u32 n = lead_zeros(d), m = d << n;
    const u32 i = (m >> 23) & 255u, fr = (m >> 15) & 255u;
    const u32 a = kRecip[i] + 32768u, b = kRecip[i + 1] + 32768u;
    const u32 t = a - (((a - b) * fr) >> 8);
    return n >= 16u ? t << (n - 16u) : t >> (16u - n);
}

// A step moved by semis (Q8, either sign): octaves by shifts, the rest by the table, a fraction of a semitone linearly.
inline u32 shift_step(u32 step, i32 semis8) {
    semis8 = clampi(semis8, -120 * 256, 120 * 256);
    const u32 part = (u32)semis8 & 255u;
    const i32 w = (semis8 >> 8) + 120;       // floor, made positive: 0..240
    i32 oct = (w * 43691) >> 19;             // w / 12, exact for 0..4095 (a loop of subtractions can compile to a division)
    const i32 whole = w - oct * 12;
    oct -= 10;
    u32 s = step;
    for (; oct > 0; --oct) s = s >= 0x40000000u ? 0x7fffffffu : s << 1;
    for (; oct < 0; ++oct) s >>= 1;
    const u32 a = kSemiFrac[whole], b = whole == 11 ? 65535u : kSemiFrac[whole + 1];
    const u32 f = a + (((b - a) * part) >> 8);
    const u32 r = s + umulq(s, f > 65535u ? 65535u : f);
    return r < s || r > 0x7fffffffu ? 0x7fffffffu : r;
}

// The note a step plays, semitones Q8 (MIDI numbering), for keyboard follow and for matching Anchor Arp's notes.
inline i32 note_of(u32 step) {
    if (step <= kNoteStep[0]) return 0;
    if (step >= kNoteStep[127]) return 127 << 8;
    u32 lo = 0, hi = 127;                    // kNoteStep[lo] <= step < kNoteStep[hi]
    while (hi - lo > 1) { const u32 m = (lo + hi) >> 1; if (kNoteStep[m] <= step) lo = m; else hi = m; }
    // the fraction 256 * x / span, by the reciprocal: both brought down to 12 bits so the product stays in 32
    u32 span = kNoteStep[hi] - kNoteStep[lo], x = step - kNoteStep[lo];
    const u32 bits = 32u - lead_zeros(span);
    if (bits > 12u) { span >>= bits - 12u; x >>= bits - 12u; }
    const u32 frac = (x * recip31(span)) >> 23;
    return (i32)(lo << 8) + (i32)(frac > 255u ? 255u : frac);
}

inline i32 sine(u32 ph) {
    const u32 i = ph >> 24, fr = (ph >> 8) & 0xffffu;
    const i32 a = kSine[i], b = kSine[i + 1];
    return a + (((b - a) * (i32)fr) >> 16);
}

// A saw, -32768..32767, its jump smoothed by a two-sample polynomial (poly-BLEP). inv: 0x7fffffff / (step >> 8).
inline i32 saw(u32 ph, u32 st, u32 inv) {
    i32 y = (i32)(ph >> 16) - 32768;
    if (__builtin_expect(ph + st >= st + st, 1)) return y;   // within one step of the jump on either side: rare, one test
    if (ph < st) {
        const i32 t = (i32)(((ph >> 8) * inv) >> 16);
        y -= t + t - ((t * t) >> 15) - 32768;
    } else {
        const i32 t = (i32)(((~ph >> 8) * inv) >> 16);
        y -= ((t * t) >> 15) - t - t + 32768;
    }
    return y;
}
inline u32 inv_of(u32 st) { return recip31(st >> 8); }
inline i32 tri(u32 ph) { const i32 t = (i32)(ph >> 15); return t < 65536 ? t - 32768 : 98303 - t; }

#if defined(__bfin__)
#define DF_LOOP inline __attribute__((noinline))   // a loop of its own: inlined into render it runs about a quarter slower
#else
#define DF_LOOP inline
#endif

// ---------------------------------------------------------------- a voice

struct Voice {
    u32 p1, p2, p3, p4;        // phases
    u32 flip;                  // the sub's square
    u32 rng;
    u32 lfo, pwm;              // the tempo wobble's phase, the pulse width's wander
    i32 lo1, bd1, lo2, bd2;    // the filter's two stages
    i32 fenv, aenv, amp;       // the filter envelope, the level contour, the level now (Q15)
    i32 vel;                   // Q15
    u32 role;                  // as Anchor Arp told, at the note's start
    u32 sounding;
    i32 atk;                   // the declick ramp at a note's start from silence, Q15
    u32 released;              // the key went up since the note began: the unit's release has it
    i32 shoff;                 // this note's sample-and-hold cutoff, semitones Q8
    i32 side;                  // this note's place in the field, -32767 left .. 32767 right (0 centre)
    u32 pl;                    // the wavetable layer's phase
    u32 spare[3];
};
enum { VOICE_BYTES = 128 };
static_assert(sizeof(Voice) <= VOICE_BYTES, "a voice fits its memory");

inline void voice_clear(Voice& v, u32 seed) {
    u32* w = reinterpret_cast<u32*>(&v);
    for (u32 i = 0; i < sizeof(Voice) / 4u; ++i) w[i] = 0;
    v.rng = 0x9e3779b9u ^ (seed * 0x85ebca6bu);
    v.atk = 32767;
    v.p2 = seed * 0x3c6ef372u; v.p3 = seed * 0x7f4a7c15u; v.p4 = seed * 0x1b873593u;
}

// What the eight knobs make of a preset, for the page and for render.
struct Shape {
    const Preset* p;
    i32 cut8, env8, fdec, adec, res, sub;
    i32 det2, pw, fmi, sync8, wob, drive, fold;
    i32 pos;                                 // wave mode: the place in the bank, 0..100
    i32 split, sweep, accent, level, pan;   // pan: -50 random .. 0 mono .. 50 ping-pong (the caller places notes)
};

inline u32 preset_index(i32 v) { return (u32)clampi(v, 0, (i32)kPresetCount - 1); }

// A morph's change at the knob's place mm (-50..50): its far-right amount times mm / 50 (41 / 2048 is 1 / 49.95); to the
// left it goes half as far, mirrored (a pluck turned all the way left is still a pluck, not a click).
inline i32 morphed(i32 amount, i32 mm) { return mm >= 0 ? (amount * mm * 41) >> 11 : (amount * mm * 41) >> 12; }

inline void shape_of(const i32* values, Shape& s) {
    const u32 pi = preset_index(values[PPreset]);
    const Preset& p = kPresets[pi];
    const Morph& m = kMorphs[pi];
    s.p = &p;
    const i32 cutoff = clampi(values[PCutoff], 0, 100) - 50, res = clampi(values[PRes], 0, 100) - 50;
    const i32 mm = clampi(values[PMorph], 0, 100) - 50;
    s.cut8 = (i32)p.cut * 256 + cutoff * 184 + morphed(m.cut * 256, mm);           // the knob +-36 semitones
    s.env8 = (i32)p.env * 256 + morphed(m.env * 256, mm);
    s.fdec = clampi((i32)p.fdec + morphed(m.fdec, mm), 0, 100);
    s.adec = clampi((i32)p.adec + morphed(m.adec, mm), 0, 100);
    s.res = clampi((i32)p.res + 2 * res, 0, 100);                                    // less to more: 0 .. 100 at the ends
    s.sub = clampi((i32)p.sub + morphed(m.sub, mm), 0, 100);
    s.det2 = clampi((i32)p.det2 + morphed(m.det, mm), 0, 100);
    s.pw = clampi((i32)p.pw + morphed(m.pw, mm), 3, 97);
    s.pos = clampi((i32)p.pw + morphed(m.pw, mm), 0, 100);
    s.fmi = clampi((i32)p.fmi + morphed(m.fmi, mm), 0, 100);
    s.sync8 = clampi((i32)p.semi2 * 256 + morphed(m.sync * 256, mm), 0, 48 * 256);
    s.wob = clampi((i32)p.wob + morphed(m.wob, mm), 0, 100);
    s.drive = clampi((i32)p.drive + morphed(m.drive, mm), 0, 100);
    s.fold = clampi((i32)p.fold + morphed(m.fold, mm), 0, 100);
    s.split = clampi((i32)p.split + 2 * (clampi(values[PSplit], 0, 100) - 50), 0, 100);
    s.sweep = clampi((i32)p.sweep + 2 * (clampi(values[PSweep], 0, 100) - 50), 0, 100);
    s.accent = clampi((i32)p.accent + 2 * (clampi(values[PAccent], 0, 100) - 50), 0, 100);
    // the level trims keep a morph's ends near the middle's loudness (measured: see tests/render_test.cpp)
    s.level = clampi((i32)p.level + (mm >= 0 ? (m.lvr * mm * 41) >> 11 : (m.lvl * -mm * 41) >> 11), 2, 127);
    s.pan = clampi(values[PPan], 0, 100) - 50;
}

inline u32 decay_of(i32 v100) { return kDecay[clampi((v100 * 325) >> 8, 0, 127)]; }   // 0..100 onto 0..127

// The oscillators' state for one block: phases (written back to the voice after), steps, 1/steps for the saws' smoothing,
// pulse width, gains (Q15, the filter's input scale in them), the sub square.
struct Osc { u32 p1, p2, p3, p4, s1, s2, s3, s4, i1, i2, i3, i4, pw; i32 g1, g2, g3, sub; u32 flip; };
enum { WNone = 4 };

template <u32 W> inline i32 wave_of(u32 p, u32 st, u32 inv, u32 pw) {
    if (W == WSaw) return saw(p, st, inv);
    if (W == WSqr) return saw(p, st, inv) - saw(p + pw, st, inv);   // twice the size: the caller halves its gain
    if (W == WTri) return tri(p);
    return sine(p);
}

// One oscillator (wave W, gain g, Q15) into buf, sixteen samples (ADD: on top of what is there). SUBOSC: the sub
// square on this oscillator's wraps, at +-sub (sg carries it with its sign). One pass for each oscillator: on the
// Blackfin's eight data registers a pass with two or three oscillators spills to the stack and runs slower.
template <u32 W, bool ADD, bool SUBOSC>
DF_LOOP void wave_loop(i32* buf, u32& ph, u32 st, u32 inv, u32 pw, i32 g, i32& sg_) {
    u32 p = ph;
    i32 sg = sg_;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        i32 y = (wave_of<W>(p, st, inv, pw) * g) >> (W == WSqr ? 16 : 15);
        const u32 np = p + st;
        if (SUBOSC) { const i32 ng = -sg; sg = np < p ? ng : sg; y += sg; }
        p = np;
        buf[k] = ADD ? buf[k] + y : y;
    }
    ph = p; sg_ = sg;
}
template <bool ADD, bool SUBOSC>
inline void wave_pick(u32 w, i32* buf, u32& ph, u32 st, u32 inv, u32 pw, i32 g, i32& sg) {
    switch (w) {
        case WSaw: wave_loop<WSaw, ADD, SUBOSC>(buf, ph, st, inv, pw, g, sg); break;
        case WSqr: wave_loop<WSqr, ADD, SUBOSC>(buf, ph, st, inv, pw, g, sg); break;
        case WTri: wave_loop<WTri, ADD, SUBOSC>(buf, ph, st, inv, pw, g, sg); break;
        default: wave_loop<WSine, ADD, SUBOSC>(buf, ph, st, inv, pw, g, sg); break;
    }
}
// Osc 1 (with the sub on its wraps) and osc 2 (WNone: none). o.flip: the sub's square, 0 or 1.
inline void osc_pick(u32 w1, u32 w2, i32* buf, Osc& o) {
    i32 sg = o.flip ? o.sub : -o.sub;
    if (o.sub) { wave_pick<false, true>(w1, buf, o.p1, o.s1, o.i1, o.pw, o.g1, sg); o.flip = sg > 0; }
    else wave_pick<false, false>(w1, buf, o.p1, o.s1, o.i1, o.pw, o.g1, sg);
    if (w2 != (u32)WNone) wave_pick<true, false>(w2, buf, o.p2, o.s2, o.i2, o.pw, o.g2, sg);
}
// The supersaw: three detuned saws (the middle one g1 with the sub, the outer two g3) and osc 2 (w2, g2).
inline void super_pick(u32 w2, i32* buf, Osc& o) {
    i32 sg = o.flip ? o.sub : -o.sub;
    if (o.sub) { wave_loop<WSaw, false, true>(buf, o.p1, o.s1, o.i1, 0, o.g1, sg); o.flip = sg > 0; }
    else wave_loop<WSaw, false, false>(buf, o.p1, o.s1, o.i1, 0, o.g1, sg);
    wave_loop<WSaw, true, false>(buf, o.p3, o.s3, o.i3, 0, o.g3, sg);
    wave_loop<WSaw, true, false>(buf, o.p4, o.s4, o.i4, 0, o.g3, sg);
    if (w2 != (u32)WNone) wave_pick<true, false>(w2, buf, o.p2, o.s2, o.i2, o.pw, o.g2, sg);
}

// FM: a sine carrier (osc 1) moved by a sine modulator (osc 2; idx: the depth), the sub square on the carrier's wraps.
DF_LOOP void fm_loop(i32* buf, Osc& o, i32 idx) {
    u32 c = o.p1, m = o.p2, fl = o.flip;
    const u32 s1 = o.s1, s2 = o.s2;
    const i32 gc = o.g1, gsub = o.sub;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 mod = sine(m);
        i32 y = (sine(c + (u32)mod * (u32)idx) * gc) >> 15;
        const u32 nc = c + s1;
        if (gsub) { if (nc < c) fl ^= 1u; y += fl ? gsub : -gsub; }
        buf[k] = y;
        c = nc; m += s2;
    }
    o.p1 = c; o.p2 = m; o.flip = fl;
}
// Hard sync: the slave saw (osc 3's step and 1/step) starts again at each wrap of the master (osc 1); g2 mixes the
// master in. The slave's phase is osc 2's.
DF_LOOP void sync_loop(i32* buf, Osc& o) {
    u32 a = o.p1, b = o.p2, fl = o.flip;
    const u32 s1 = o.s1, i1 = o.i1, ss = o.s3, is = o.i3;
    const i32 g1 = o.g1, g2 = o.g2, gsub = o.sub;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        i32 y = saw(b, ss, is) * g1;
        if (g2) y += saw(a, s1, i1) * g2;
        y >>= 15;
        const u32 na = a + s1;
        if (na < a) { b = 0; fl ^= 1u; } else b += ss;
        if (gsub) y += fl ? gsub : -gsub;
        buf[k] = y;
        a = na;
    }
    o.p1 = a; o.p2 = b; o.flip = fl;
}
// Ring: osc 1 plus osc 1 times osc 2, then the sub square on osc 1's wraps (q: osc 1's phase at the block's start).
DF_LOOP void ring_mix(i32* buf, const i32* ring, i32 g1, i32 g2, u32 q, u32 s1, u32& flip, i32 gsub) {
    u32 fl = flip;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        i32 y = ((buf[k] * g1) >> 15) + ((((buf[k] * ring[k]) >> 15) * g2) >> 15);
        if (gsub) { const u32 nq = q + s1; if (nq < q) fl ^= 1u; q = nq; y += fl ? gsub : -gsub; }
        buf[k] = y;
    }
    flip = fl;
}

// Wave mode: one oscillator reading a bank's frame a (the next frame is a + WT_ROW), blended by m (Q15) and read
// between its points, at gain g (Q15); SUBOSC: the sub square on its wraps, as wave_loop.
template <bool ADD, bool SUBOSC>
DF_LOOP void wt_loop(i32* buf, u32& ph, u32 st, const short* a, i32 m, i32 g, i32& sg_) {
    const short* b = a + (u32)WT_ROW;
    u32 p = ph;
    i32 sg = sg_;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const u32 i = p >> 24;
        const i32 fr = (i32)((p >> 9) & 32767u);
        const i32 a0 = a[i], a1 = a[i + 1u];
        const i32 c0 = a0 + (((b[i] - a0) * m) >> 15), c1 = a1 + (((b[i + 1u] - a1) * m) >> 15);
        i32 y = ((c0 + (((c1 - c0) * fr) >> 15)) * g) >> 15;
        const u32 np = p + st;
        if (SUBOSC) { const i32 ng = -sg; sg = np < p ? ng : sg; y += sg; }
        p = np;
        buf[k] = ADD ? buf[k] + y : y;
    }
    ph = p; sg_ = sg;
}
// The frame of bank bk at position fq (Q15 over the bank: 0 the first frame, 32767 the last) for a step st: the level
// with as many harmonics as the note allows; m: the blend into the next frame.
inline const short* wt_frame(u32 bk, i32 fq, u32 st, i32& m) {
    const u32 lv = st >= kWtTop[1] ? 2u : st >= kWtTop[0] ? 1u : 0u;
    const i32 x = clampi(fq, 0, 32767) * (WT_FRAMES - 1);
    u32 f = (u32)x >> 15;
    m = x & 32767;
    if (f >= (u32)(WT_FRAMES - 1)) { f = WT_FRAMES - 2; m = 32767; }
    return &kWt[bk & (u32)(WT_BANKS - 1)][lv][f][0];
}

// Before the filter, for the presets that have them: the wavefolder, then noise.
template <bool FOLD, bool NOISE>
DF_LOOP void pre_loop(i32* buf, i32 fgain, i32 gnoise, u32& rng_) {
    u32 rng = rng_;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        i32 x = buf[k];
        if (FOLD) {   // a triangle fold: past full scale the wave turns back on itself
            const i32 u = clampi((x * fgain) >> 8, -1000000, 1000000) + 32768;
            const i32 w = u & 131071;
            x = w < 65536 ? w - 32768 : 98303 - w;
        }
        if (NOISE) { rng = rng * 1664525u + 1013904223u; x += (((i32)(rng >> 17) - 16384) * gnoise) >> 15; }
        buf[k] = x;
    }
    rng_ = rng;
}

// The filter (one or two state-variable stages), the drive and the level, sixteen samples into out (two words a
// frame). Everything it uses is in locals, so the compiler keeps it in registers; one loop for each combination of the
// switches. gl/dl: the gain (Q14) on the left at the first sample and its step, likewise gr/dr on the right; MONO: the
// right is the left (one multiply fewer).
struct Tail { i32 lo1, bd1, lo2, bd2, f, damp, dgain, gl, dl, gr, dr; };
template <bool FOUR, bool DRIVE, bool MONO>
DF_LOOP void tail_loop(const i32* buf, i32* o, Tail& t) {
    i32 lo1 = t.lo1, bd1 = t.bd1, lo2 = t.lo2, bd2 = t.bd2, gl = t.gl, gr = t.gr;
    const i32 f = t.f, damp = t.damp, dgain = t.dgain, dl = t.dl, dr = t.dr;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 x = buf[k];
        lo1 += (f * bd1) >> 14;
        i32 hi = clampi(x - lo1 - ((damp * bd1) >> 14), -131071, 131071);
        bd1 = clampi(bd1 + ((f * hi) >> 14), -65535, 65535);
        lo1 = clampi(lo1, -65535, 65535);
        i32 y = lo1;
        if (FOUR) {
            lo2 += (f * bd2) >> 14;
            hi = clampi(y - lo2 - ((23000 * bd2) >> 14), -131071, 131071);
            bd2 = clampi(bd2 + ((f * hi) >> 14), -65535, 65535);
            lo2 = clampi(lo2, -65535, 65535);
            y = lo2;
        }
        if (DRIVE) {
            const i32 u = clampi((y * dgain) >> 8, -131071, 131071) + 131072;
            const u32 ti = (u32)u >> 10, tf = (u32)u & 1023u;
            y = kTanh[ti] + ((((i32)kTanh[ti + 1] - (i32)kTanh[ti]) * (i32)tf) >> 10);
        }
        // Q14 gain on a 16-bit sample is Q30; four times that is the unit's Q1.31, held at full scale
        const i32 l = sat_x4(y * gl);
        o[2u * k] = l;
        if (MONO) o[2u * k + 1u] = l;
        else { o[2u * k + 1u] = sat_x4(y * gr); gr += dr; }
        gl += dl;
    }
    t.lo1 = lo1; t.bd1 = bd1; t.lo2 = lo2; t.bd2 = bd2;
}
template <bool FOUR> inline void tail_pick2(bool drive, bool mono, const i32* buf, i32* o, Tail& t) {
    if (drive) { if (mono) tail_loop<FOUR, true, true>(buf, o, t); else tail_loop<FOUR, true, false>(buf, o, t); }
    else { if (mono) tail_loop<FOUR, false, true>(buf, o, t); else tail_loop<FOUR, false, false>(buf, o, t); }
}
inline void tail_pick(bool four, bool drive, bool mono, const i32* buf, i32* o, Tail& t) {
    if (four) tail_pick2<true>(drive, mono, buf, o, t); else tail_pick2<false>(drive, mono, buf, o, t);
}

// Renders one block of one voice: out, 128 frames of two samples (left, right) Q1.31. values: the eight knobs as the
// unit hands them (with LFOs). side: where the caller puts a note that begins: -32767 left .. 32767 right.
// step, velocity, events, period: as the unit hands them. role: Anchor Arp's word for this note, read by the caller
// when the note began (0 when the note was not Anchor Arp's). sweep15: where the sweep stands, 0..32767.
enum { EvBegins = 1, EvEnds = 2, EvFresh = 4 };
inline void render(Voice& v, const i32* values, u32 step, u32 velocity, u32 events, u32 period, u32 role,
                   i32 sweep15, u32 voice_no, i32 side, i32* out) {
    if (events & (u32)EvFresh) voice_clear(v, voice_no + 1u);
    if ((events & (u32)EvEnds) && !(events & (u32)EvBegins)) v.released = 1;
    if (events & (u32)EvBegins) {
        v.sounding = 1;
        v.fenv = 32767; v.aenv = 32767;
        v.vel = (i32)(velocity >> 16); if (v.vel < 2048) v.vel = 2048;
        v.role = role;
        if (v.released || v.amp < 3000) { v.p1 = 0; v.pl = 0; v.flip = 0; v.atk = 0; }   // a new note, not a legato one: the same
        v.released = 0;                                                         // start every time, ramped in
        v.lfo = 0;
        v.rng = v.rng * 1664525u + 1013904223u;
        v.shoff = (i32)(v.rng >> 16) - 32768;                                  // scaled by sh below
        v.side = clampi(side, -32767, 32767);
    }
    if (!v.sounding) { for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0; return; }

    Shape s;
    shape_of(values, s);
    const Preset& p = *s.p;
    const i32 note8 = note_of(step);

    // ---- what the note's role makes of it
    i32 cut8 = s.cut8 + (((note8 - 60 * 256) * (i32)p.key * 655) >> 16);
    i32 env8 = s.env8, res = s.res, adec = s.adec, sub = s.sub, fdec = s.fdec;
    env8 = ((env8 >> 1) * (19661 + ((v.vel * 13107) >> 15))) >> 14;                 // softer notes: 0.6x .. 1x the reach
    if (v.role & (u32)RLinked) {
        const i32 sp = s.split;
        if (v.role & (u32)RMove) { cut8 += sp * 31; adec -= sp >> 2; sub -= sp >> 1; fdec -= (sp * 13) >> 6; }
        else { cut8 -= sp * 46; adec += sp >> 2; sub += sp >> 1; }
        if (v.role & (u32)(RRepeat | RRatchet | RJump)) {
            const i32 a = s.accent;
            res += (a * 13) >> 5; env8 += a * 10; cut8 += a * 15;
        }
    } else if (v.vel > 29000) {                                              // a hard key, not Anchor Arp's: a little accent
        const i32 a = s.accent >> 1;
        res += (a * 13) >> 5; env8 += a * 10;
    }
    cut8 += (s.sweep * 102 * sweep15) >> 15;                                 // up to +40 semitones
    if (p.sh) cut8 += (v.shoff * (i32)p.sh * 92) >> 15;                     // sample and hold: +-36 semitones at 100
    res = clampi(res, 0, 100); adec = clampi(adec, 0, 100); sub = clampi(sub, 0, 100); fdec = clampi(fdec, 0, 100);

    // ---- the block's numbers
    const u32 fk = decay_of(fdec), ak = p.adec >= 100 ? 32768u : decay_of(adec);
    const i32 asus = (i32)p.asus * 327;
    const i32 q1 = 23000 - (res * 221);                                      // 1.4 .. 0.07, Q14
    const u32 four = p.poles >= 4;
    // tempo: frames of 88,200 a beat; 120 bpm without a clock
    u32 fpb = period ? ((period >> 10) * 192u) >> 8 : 44100u;
    if (fpb < 2000u) fpb = 2000u;
    if (s.wob) {
        const u32 cyc = (fpb * kWobLen[p.wrate > 6 ? 6 : p.wrate]) >> 10;
        v.lfo += recip31(cyc) << 8;                                          // 2^39 / cyc
    }
    v.pwm += 5600000u;                                                       // about 0.9 Hz
    const i32 wob8 = s.wob ? (tri(v.lfo + 0x40000000u) * s.wob * 92) >> 15 : 0;   // from the top of the wave: +-36 semitones at 100
    u32 pwv = (u32)s.pw;
    if (p.pwm) pwv = (u32)clampi(s.pw + ((tri(v.pwm) * (i32)p.pwm * 45) >> 22), 3, 97);   // +-~40 at 100
    const u32 pw = pwv * 42949673u;
    // wave mode's place for the block, Q15 (the envelope's push is added sixteenth by sixteenth): the preset's, its slow
    // wander (+-30% at 100) and the wobble (+-50% at 100)
    i32 wq = 0;
    if (p.mode == MWave) {
        wq = s.pos * 327;
        if (p.pwm) wq += (tri(v.pwm) * (i32)p.pwm * 3) >> 10;
        if (s.wob) wq += (tri(v.lfo + 0x40000000u) * s.wob * 5) >> 10;
    }

    // oscillators' steps
    Osc o;
    o.s1 = p.penv ? shift_step(step, ((i32)p.penv * 256 * (v.fenv >> 1)) >> 14) : step; o.i1 = inv_of(o.s1);
    o.s2 = o.s3 = o.s4 = o.s1; o.i2 = o.i3 = o.i4 = o.i1;
    const i32 det8 = (s.det2 * 655) >> 8;                                    // cents to semitones Q8
    if (p.mode == MAnalog || p.mode == MRing || p.mode == MWave) { o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 + det8); o.i2 = inv_of(o.s2); }
    else if (p.mode == MSuper) {
        o.s3 = shift_step(o.s1, det8); o.s4 = shift_step(o.s1, -det8);
        o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 - (det8 >> 1)); o.i2 = inv_of(o.s2); o.i3 = inv_of(o.s3); o.i4 = inv_of(o.s4);
    } else if (p.mode == MFm) { o.s2 = shift_step(o.s1, kFmRatio[p.fmr & 7u]); }
    o.p1 = v.p1; o.p2 = v.p2; o.p3 = v.p3; o.p4 = v.p4; o.flip = v.flip;
    const i32 fmk = s.fmi * 1669;                                            // depth: 0..8 radians at 100
    // every gain into the filter carries its input scale (22000 / 32768): no multiply for it sample by sample
    enum { IN = 22000 };
    // the wavetable layer (the normal modes only): its step an octave or so above the note, its gain, its place
    const bool layer = p.lmix && p.mode != MWave;
    u32 pl = v.pl, sl = 0;
    i32 gl_ = 0;
    if (layer) { sl = shift_step(o.s1, (i32)p.lsemi * 256); gl_ = (((i32)p.lmix * 327) * IN) >> 15; }
    const i32 g2r = (i32)p.mix2 * 327, g1r = 32767 - g2r;
    const i32 g1 = (g1r * IN) >> 15, g2 = (g2r * IN) >> 15;
    const i32 gsub = (((sub * 327 * 3) >> 2) * IN) >> 15, gnoise = ((i32)p.noise * 200 * IN) >> 15;
    o.pw = pw; o.sub = gsub;
    switch (p.mode) {
        case MSuper: o.g1 = (12000 * IN) >> 15; o.g3 = (11000 * IN) >> 15; o.g2 = (g2 * 3) >> 2; break;
        case MFm: o.g1 = sub ? (26000 * IN) >> 15 : IN; o.g2 = 0; o.g3 = 0; break;
        default: o.g1 = g1; o.g2 = g2; o.g3 = 0; break;
    }
    const u32 w2 = (p.mode == MAnalog || p.mode == MSuper) && o.g2 ? (u32)p.w2 : (u32)WNone;
    const i32 dgain = 256 + s.drive * 8;                                    // 1x .. 4x into the clip
    const i32 fgain = 256 + s.fold * 20;                                    // 1x .. 8.8x into the fold
    i32 lev = s.level * 480;                                                 // Q15: 68 is unity (up to 1.46)
    // the place in the stereo field the caller gave the note (none while pan is in the middle); a balance law, so a
    // note in the middle is as loud as in mono and one at the side no louder
    const i32 px = s.pan ? v.side : 0;
    const i32 gl = px > 0 ? 32767 - px : 32767, gr = px < 0 ? 32767 + px : 32767;
    const bool mono = px == 0;
    if (s.drive) lev = (lev * 3) >> 2;

    i32 buf[SUB], ring[SUB];
    Tail t;
    t.lo1 = v.lo1; t.bd1 = v.bd1; t.lo2 = v.lo2; t.bd2 = v.bd2; t.dgain = dgain;
    u32 rng = v.rng;
    i32 amp = v.amp, atk = v.atk;
    for (u32 sb = 0; sb < (u32)SUBS; ++sb) {
        // the envelopes, and the filter's word for this sixteenth
        v.fenv = (v.fenv * (i32)fk) >> 15;
        v.aenv = (v.aenv * (i32)ak) >> 15;
        const i32 target = asus + (((32767 - asus) * v.aenv) >> 15);
        const i32 c8 = clampi(cut8 + ((env8 * (v.fenv >> 1)) >> 14) + wob8, 0, 142 * 256);
        const u32 ci = (u32)c8 >> 8, cf = (u32)c8 & 255u;
        const i32 f = (i32)kCutF[ci] + ((((i32)kCutF[ci + 1] - (i32)kCutF[ci]) * (i32)cf) >> 8);
        t.f = f;
        t.damp = (q1 * (16384 - (f >> 2))) >> 14;                            // less damping high up keeps it stable

        // the oscillators
        switch (p.mode) {
            case MSuper: super_pick(w2, buf, o); break;
            case MFm: fm_loop(buf, o, ((fmk >> 4) * (8192 + ((v.fenv * 24575) >> 15))) >> 11); break;
            case MSync: {
                const i32 slave8 = s.sync8 + (((i32)p.det2 * 256 * v.fenv) >> 15);
                o.s3 = shift_step(o.s1, slave8); o.i3 = inv_of(o.s3);
                sync_loop(buf, o);
                break;
            }
            case MRing: {   // osc 1 plus osc 1 times osc 2: bells, clangs and metal
                const u32 q = o.p1;
                i32 none = 0;
                wave_pick<false, false>(p.w1, buf, o.p1, o.s1, o.i1, o.pw, 32767, none);
                wave_pick<false, false>(p.w2, ring, o.p2, o.s2, o.i2, o.pw, 32767, none);
                ring_mix(buf, ring, g1, g2, q, o.s1, o.flip, gsub);
                break;
            }
            case MWave: {
                // the place: the preset's, pushed by the filter envelope, wandering slowly and scanned by the wobble
                const i32 fq = wq + ((s.fmi * (v.fenv >> 1) * 5) >> 8);   // up to the whole bank at 100
                i32 m1;
                const short* f1 = wt_frame(p.w1, fq, o.s1, m1);
                i32 sg = o.flip ? o.sub : -o.sub;
                if (o.sub) { wt_loop<false, true>(buf, o.p1, o.s1, f1, m1, o.g1, sg); o.flip = sg > 0; }
                else wt_loop<false, false>(buf, o.p1, o.s1, f1, m1, o.g1, sg);
                if (o.g2) {
                    i32 m2;
                    const short* f2 = wt_frame(p.w1, fq, o.s2, m2);
                    wt_loop<true, false>(buf, o.p2, o.s2, f2, m2, o.g2, sg);
                }
                break;
            }
            default: osc_pick(p.w1, w2, buf, o); break;
        }
        if (layer) {   // a quiet wavetable under the sound: its place wanders a little and the filter envelope pushes it on
            const i32 lq = p.lpos * 327 + (tri(v.pwm) >> 3) + (((v.fenv >> 1) * 8192) >> 14);
            i32 ml, sgl = 0;
            const short* fl = wt_frame(p.lb, lq, sl, ml);
            wt_loop<true, false>(buf, pl, sl, fl, ml, gl_, sgl);
        }
        if (s.fold) { if (gnoise) pre_loop<true, true>(buf, fgain, gnoise, rng); else pre_loop<true, false>(buf, fgain, gnoise, rng); }
        else if (gnoise) pre_loop<false, true>(buf, fgain, gnoise, rng);

        // the gain for these sixteen samples: the level contour ramped from where it was to its target, the declick
        // ramp (1.5 ms from a note's start in silence), the level and the place in the field, together, Q14
        const i32 atk1 = atk + 4096 > 32767 ? 32767 : atk + 4096;
        const i32 a0 = (((((amp * lev) >> 15) * atk) >> 15)) >> 1, a1 = (((((target * lev) >> 15) * atk1) >> 15)) >> 1;
        const i32 l0 = (a0 * gl) >> 15, l1 = (a1 * gl) >> 15, r0 = (a0 * gr) >> 15, r1 = (a1 * gr) >> 15;
        t.gl = l0; t.dl = (l1 - l0) >> 4; t.gr = r0; t.dr = (r1 - r0) >> 4;
        tail_pick(four, s.drive != 0, mono, buf, out + 2u * sb * (u32)SUB, t);
        amp = target; atk = atk1;
    }
    v.p1 = o.p1; v.p2 = o.p2; v.p3 = o.p3; v.p4 = o.p4; v.pl = pl; v.flip = o.flip; v.rng = rng;
    v.lo1 = t.lo1; v.bd1 = t.bd1; v.lo2 = t.lo2; v.bd2 = t.bd2;
    v.amp = amp; v.atk = atk;
}

}  // namespace df
