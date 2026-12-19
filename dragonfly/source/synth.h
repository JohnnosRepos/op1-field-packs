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
    u8 drift;        // analog drift 0..100: each note a little off in pitch (+-12 cents at 100) and cutoff (+-1.5 semitones), slow wander
    // the flagship upgrades of 13 Dec 2026; every one 0 (none) in a preset made before them, which then sounds as it did
    u8 fatk, aatk;   // attack of the filter envelope and of the level, 0 none .. 100 (1 ms .. 6 s; 50 ~80 ms, 70 ~0.5 s)
    u8 fmode;        // the filter's response: 0 low-pass, 50 band-pass, 100 high-pass, blended between
    u8 warm;         // saturation before the filter, 0..100 (a hot mixer into the filter)
    u8 vamp, vcut;   // velocity's reach: on the level 0..100 (100: a soft key near silent), on the cutoff 0..100 (+-18 semitones)
    u8 wide;         // super mode: the outer saws spread left and right, 0 mono .. 100 hard
    u8 saws5;        // super mode: five saws, not three
    u8 l2rate, l2vib, l2cut, l2fade;   // the second LFO (a sine, from each note's start): rate 0..100 (0.1 .. 12 Hz),
                     // vibrato 0..100 (a semitone at 100), cutoff 0..100 (+-24 semitones), fade in 0 none .. 100 (6 s)
    u8 w3; i8 semi3; u8 det3, mix3;   // analog mode: a third oscillator, its wave, semitones, detune in cents, share 0..100
    u8 mk;           // a band-pass or high-pass filter's make-up, Q5 (32: none, up to 124: nearly 4x), set when its levels are matched
    i8 oct;          // octaves the oscillators sound from the key played (the basses -1); the filter still follows the key played
    // (14 Dec 2026) FM mode: a second operator pair, for the DX7's layered sounds (E.PIANO 1's tine over its body, an
    // organ's extra footage, a marimba's fourth partial): its carrier at semi3/det3 from the note with share mix3, its
    // modulator at kFmRatio[fmr2] above that carrier, depth fmi2 (0..100, 8 radians at 100) falling all the way with the
    // filter envelope (fdec: the tine's fall), and its carrier's level following that envelope by ftk (0 held .. 100 all).
    // All 0 in the presets made before: they sound as they did.
    u8 fmr2, fmi2, ftk;
    // (14 Dec 2026, John: a sidechain genre, linked to tempo) the pump: the level ducks at the start of each cycle of the
    // tempo LFO (wrate: its length, 1/4 is 2) and swells back, as a kick's sidechain does, 0 none .. 100 to silence.
    // It runs from each note's start (an engine is told the tempo, not where the beat falls). 0 in every older preset.
    u8 pump;
};

// What the MORPH knob does to a preset, at its far right (the far left is the mirror image): see tools/gen_presets.py.
// What a preset asks of dragonfly fx (see tools/gen_presets.py): the four amounts, the four characters, the echo's time.
struct FxSet { u8 drive, chorus, delay, reverb, tone, speed, repeats, size, time; };
// curve: each setting's own rate along the knob, two bits a setting in MORPH_FIELDS' order (cut in bits 0-1): see MCurve.
struct Morph { i8 cut, env, fdec, adec, det, pw, fmi, sync, fold, drive, wob, sub, lvr, lvl; u32 curve; };   // lvr, lvl: level trims at the right and left ends
// How a setting follows MORPH from the middle out (either way): evenly; early (most of it in the first part of the turn);
// late (little at first, most near the end); a hump (all of it at three fifths of the way, back to two fifths at the end).
enum MCurve { MEven = 0, MEarly, MLate, MHump };
enum { XCut = 0, XEnv, XFdec, XAdec, XDet, XPw, XFmi, XSync, XFold, XDrive, XWob, XSub };   // the settings, in the curve word's order

// The wobble's lengths in beats, Q10: 1 bar, 1/2, 1/4, 1/4 triplet, 1/8, 1/8 triplet, 1/16.
const u32 kWobLen[7] = {4096, 2048, 1024, 683, 512, 341, 256};
// the pump's ease down (a 24th of a beat, in the cycle's Q15 phase) and the reciprocals that keep it free of division
const i32 kPumpAtk[7] = {341, 683, 1365, 2047, 2731, 4100, 5461};
const i32 kPumpInvA[7] = {196800, 98256, 49164, 32784, 24573, 16368, 12288};   // 2^30 / atk / 16
const i32 kPumpInvR[7] = {33113, 33466, 34192, 34951, 35747, 37454, 39321};    // 2^30 / (32768 - atk)
// The FM modulator's ratio as semitones above the carrier, Q8: 0.5, 1, 2, 3, 3.5, 4, 5, 7, and (13 Dec 2026, for the
// DX-style presets) 14 (the electric piano's tine), 1.41 (bells), 9, 11.
const i32 kFmRatio[12] = {-3072, 0, 3072, 4869, 5554, 6144, 7132, 8625, 11696, 1536, 9738, 10627};

#include "presets.h"
// (14 Dec 2026) each preset's make-up at BRIGHTNESS's left end, in quarter decibels (-96..96: -24 .. +24 dB), measured by
// tests/dark_trim.cpp so the darkest end sits between about -9 and -3 dB of the middle's loudness: darker, a little
// quieter, as a filter closing is, but never lost. kDarkGain: a quarter decibel's gain, Q12, for -96..96 (at most 15.8x: a0 x it stays below 2^31).
const unsigned short kDarkGain[193] = {
    258, 266, 274, 282, 290, 298, 307, 316, 325, 335, 345, 355, 365, 376, 387, 398,
    410, 422, 434, 447, 460, 473, 487, 501, 516, 531, 546, 562, 579, 595, 613, 631,
    649, 668, 688, 708, 728, 750, 772, 794, 817, 841, 866, 891, 917, 944, 971, 1000,
    1029, 1059, 1090, 1122, 1154, 1188, 1223, 1259, 1295, 1333, 1372, 1412, 1453, 1496, 1539, 1584,
    1631, 1678, 1727, 1778, 1830, 1883, 1938, 1995, 2053, 2113, 2175, 2238, 2303, 2371, 2440, 2511,
    2584, 2660, 2738, 2817, 2900, 2984, 3072, 3161, 3254, 3349, 3446, 3547, 3651, 3757, 3867, 3980,
    4096, 4216, 4339, 4465, 4596, 4730, 4868, 5010, 5157, 5307, 5462, 5622, 5786, 5955, 6129, 6308,
    6492, 6681, 6876, 7077, 7284, 7497, 7715, 7941, 8173, 8411, 8657, 8910, 9170, 9438, 9713, 9997,
    10289, 10589, 10898, 11217, 11544, 11881, 12228, 12585, 12953, 13331, 13720, 14121, 14533, 14958, 15394, 15844,
    16306, 16783, 17273, 17777, 18296, 18830, 19380, 19946, 20529, 21128, 21745, 22380, 23034, 23706, 24398, 25111,
    25844, 26599, 27375, 28175, 28997, 29844, 30716, 31613, 32536, 33486, 34464, 35470, 36506, 37572, 38669, 39798,
    40960, 42156, 43387, 44654, 45958, 47300, 48681, 50103, 51566, 53071, 54621, 56216, 57858, 59547, 61286, 63075,
    64917};
// (14 Dec 2026, the loudness pass) kBright: the same at the right end, so the brightest end stays near the middle's
// loudness (about -4 .. 0 dB, ear-weighted) instead of falling away (breathy, noisy presets) or jumping up (vector pads).
#ifdef DF_DARK_GEN
extern i8 kDark[kPresetCount];
extern i8 kBright[kPresetCount];
#else
#include "dark_trim.h"
#endif
// (14 Dec 2026, John: "check whether timbre can always go from min to max, as some presets seem to have a smaller
// range") TIMBRE's reach per preset, sixteenths (16: as before, up to 64: four times), measured by tests/timbre_trim.cpp
// so every preset's TIMBRE changes its sound by about as much as the median preset's; with more than 16, a two-pair FM
// preset's TIMBRE reaches its first pair's depth too.
#ifdef DF_TIMBRE_GEN
extern u8 kTimbre[kPresetCount];
#else
#include "timbre_trim.h"
#endif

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
// Signed division by udiv, truncating toward zero exactly as C's / does (a signed / by a constant still calls ___divsi3 here).
inline i32 sdiv(i32 x, u32 d) { return x < 0 ? -(i32)udiv((u32)-x, d) : (i32)udiv((u32)x, d); }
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
// a + b, held to the 32-bit range.
inline i32 sat_add(i32 a, i32 b) {
#ifdef __bfin__
    return __builtin_bfin_add_fr1x32(a, b);
#else
    const i32 r = (i32)((u32)a + (u32)b);
    return ((a ^ r) & (b ^ r)) < 0 ? (a < 0 ? (i32)0x80000000u : 0x7fffffff) : r;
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
    u32 sounding;              // 1 once a note began; and 2 (14 Dec 2026) when it began lean (below)
    i32 atk;                   // the declick ramp at a note's start from silence, Q15
    u32 released;              // the key went up since the note began: the unit's release has it
    i32 shoff;                 // this note's sample-and-hold cutoff, semitones Q8
    i32 side;                  // this note's place in the field, -32767 left .. 32767 right (0 centre)
    u32 pl;                    // the wavetable layer's phase
    u32 dph;                   // the drift's slow wander: its phase
    i32 dn1, dn2;              // this note's drift draws: osc 1, the others
    u32 dcut;                  // and the cutoff's (upper half)
    i32 fatt, aatt;            // the attacks' ramps, Q15 (32767: done)
    u32 l2ph; i32 l2f;         // the second LFO: its phase, its fade in (Q15)
    u32 p5, p6;                // the five-saw supersaw's inner pair
    i32 lo1r, rdown;           // the side's filter (super mode spread wide); the tight release's fall so far (Q15, 0: none)
    i32 dm;                    // (14 Dec 2026) the drive's blend at the end of the last block, Q14 (-1: a note starts, no glide)
    i32 dg, fg, lv;            // and the gains into the drive and the fold, and the level (0: a note starts)
    i32 wlo;                   // WIDTH's low end (a one-pole on the note's middle): the part left in the centre
};

// Lean notes (14 Dec 2026, CPU: on the unit a busy Dragonfly sound took 56% of the sound block and the base switched
// the engine off; John chose lean voices). The frame function sets lean_now from the base's free room (op1f_sound_free,
// base 77) and each new note takes it at its start, so nothing changes in the middle of a note. A lean note plays
// without its heaviest extras: three saws for five and no wavetable layer (the third oscillator stays: chords are built
// on it); and its release after the
// key goes up is at most 66 (about 0.6 s), so long tails don't hold voices. Everything else is as made.
static volatile u32 lean_now;
enum { LEAN = 2, LEAN_RELEASE = 66 };
enum { VOICE_BYTES = 160 };
static_assert(sizeof(Voice) <= VOICE_BYTES, "a voice fits its memory");

inline void voice_clear(Voice& v, u32 seed) {
    u32* w = reinterpret_cast<u32*>(&v);
    for (u32 i = 0; i < sizeof(Voice) / 4u; ++i) w[i] = 0;
    v.rng = 0x9e3779b9u ^ (seed * 0x85ebca6bu);
    v.atk = 32767;
    v.p2 = seed * 0x3c6ef372u; v.p3 = seed * 0x7f4a7c15u; v.p4 = seed * 0x1b873593u;
    v.p5 = seed * 0x2545f491u; v.p6 = seed * 0x6c8e9cf5u;
    v.fatt = 32767; v.aatt = 32767; v.l2f = 32767;
    v.dm = -1;
}

// What the eight knobs make of a preset, for the page and for render.
struct Shape {
    const Preset* p;
    i32 cut8, env8, fdec, adec, res, sub;
    i32 det2, pw, fmi, sync8, wob, drive, fold;   // (level: in sixteenths of a step, 14 Dec 2026)
    i32 dk;       // (14 Dec 2026) BRIGHTNESS's ends: a preset's own make-up, Q12 (4096: none; a quarter .. 4x at the end)
    i32 trem;     // (14 Dec 2026) MOVEMENT's tremolo: the level dips with the second LFO, 0..100 (100: to silence)
    i32 pump;     // (14 Dec 2026) the sidechain pump's depth, 0..100 (MOVEMENT: none at the left, up to 1.6x at the right)
    i32 pos;                                 // wave mode: the place in the bank, 0..100
    i32 split, sweep, accent, level, pan;   // pan: -50 random .. 0 mono .. 50 ping-pong (the caller places notes)
    // the macros (14 Dec 2026): what TIME and MOVEMENT (and BRIGHTNESS and TIMBRE on FM's second pair) make of these
    i32 fmi2, aatk, rel, l2rate, l2vib, l2cut, pwm, drift, l2fm;
    bool arp;   // the arp controls (arp_controls): the page names the knobs CUTOFF, RESONANCE, SWEEP, ACCENT   // l2fm: MOVEMENT's LFO on FM's depth (0..40)
};

inline u32 preset_index(i32 v) { return kAlias[clampi(v, 0, (i32)kPresetCount - 1)]; }   // a retired preset plays its twin
// The preset knob's value keeps its first 129 numbers (0..128) as they were, so a sound saved before the 60 presets of
// 13 Dec 2026 still opens the preset it was saved with (the unit keeps a knob word scaled to the value's range, and that
// range stays 0..128). Presets 129 and on are the engine's more value "more preset" instead. From 13 Dec 2026 (later)
// the more value holds every preset exactly, 121 + its number, since the knob's word may not come back as the number
// set: 0 the knob's value (a sound saved before), 1..120 preset 128 + it (the first builds of more preset), 121 and on
// the preset 121 below.
enum { kOldPresets = 129, kMoreExact = 121, kMoreDefault = 511 };
// (14 Dec 2026, John: "set default to load on 1st one" of flagship) "more preset" starts at 511, which no preset uses: a
// Dragonfly just picked (preset knob at its start, 0) plays kDefaultPreset; a sound saved before the more value existed
// also gets 511 when loaded, and plays its knob's preset as before (only one saved on preset 0 would now open on the default)
inline i32 preset_of(i32 knob, i32 more) {
    if (more == (i32)kMoreDefault) return knob ? knob : (i32)kDefaultPreset;
    return more >= (i32)kMoreExact ? more - (i32)kMoreExact : more > 0 ? (i32)kOldPresets - 1 + more : knob;
}

// A morph's change at the knob's place mm (-50..50): its far-right amount times mm / 50 (41 / 2048 is 1 / 49.95); to the
// left it goes half as far, mirrored (a pluck turned all the way left is still a pluck, not a click).
inline i32 morphed(i32 amount, i32 mm) { return mm >= 0 ? (amount * mm * 41) >> 11 : (amount * mm * 41) >> 12; }
// The knob's place mm (-50..50) along a curve: the same sign, 0..50 shaped.
inline i32 curved(i32 mm, u32 curve) {
    const i32 x = mm < 0 ? -mm : mm > 50 ? 50 : mm;
    i32 y = x;
    switch (curve & 3u) {
        case MEarly: y = (x * (100 - x) * 41) >> 11; break;              // x (100 - x) / 50
        case MLate:  y = (x * x * 41) >> 11; break;                       // x^2 / 50
        case MHump:  y = x <= 30 ? (x * 1707) >> 10 : 50 - (((x - 30) * 3) >> 1); break;   // up to 50 at 30, 20 at 50
        default: break;
    }
    return mm < 0 ? -y : y;
}
// A setting's change: its far-right amount along its own curve (field: XCut and on).
inline i32 morphed_at(const Morph& m, u32 field, i32 amount, i32 mm) { return morphed(amount, curved(mm, m.curve >> (2u * field))); }

// The hybrid (14 Dec 2026, John: "could anchor arps have a separate set of controls ... and the other sounds the
// macros?"): the anchor arp genre's presets keep the arp controls on these knobs (cutoff, resonance, sweep, accent, as
// before the macros); every other preset gets the macros. The page names the knobs to match. (14 Dec 2026 13:15, John:
// italo arp had the arp controls; only the anchor arp genre should) the arps of the other genres get the macros too.
inline bool arp_controls(u32 pi) { return kGenreOf[pi] == (u8)kArpGenre; }
// (14 Dec 2026, John: "do all changes suggested") the june genre's chorus runs full range, as a Juno's does: its lows
// spread too. Every other preset's chorus keeps its lows in the middle (fx.h chorus_loop).
inline bool chorus_full(u32 pi) { return kGenreOf[pi] == (u8)kJuneGenre; }

inline void shape_of(const i32* values, Shape& s) {
    const u32 pi = preset_index(values[PPreset]);
    const Preset& p = kPresets[pi];
    const Morph& m = kMorphs[pi];
    s.p = &p;
    const bool arp = arp_controls(pi);
    s.arp = arp;
    const i32 knob1 = clampi(values[PCutoff], 0, 100) - 50, knob2 = clampi(values[PRes], 0, 100) - 50;
    const i32 cutoff = arp ? 0 : knob1, res = arp ? 0 : (knob2 * (i32)kTimbre[pi]) >> 4;   // the macros' reach (none on an arp's knobs; TIMBRE's per preset)
    const i32 mm = clampi(values[PMorph], 0, 100) - 50;
    // The macros (14 Dec 2026, John: Analog Lab's "simple but effective" row): every knob's middle is the preset as
    // made. BRIGHTNESS (the cutoff's place): the cutoff -18..+30 semitones, and with it the filter envelope's
    // reach (+10 semitones, brighter only) and FM's depth on both pairs, so FM and wavetable presets brighten too.
    // TIMBRE (the resonance's place): resonance +-30, more detune, a narrower pulse, a later place in a wavetable, a
    // little fold, a deeper second FM pair: the sound's character, darker and rounder to the left.
    // TIME (the sweep's place): the level's and the filter's fall, the attack and the release, shorter to the left and
    // longer to the right (about 3x either way); a preset made instant stays instant until past three quarters.
    // MOVEMENT (the accent's place): the second LFO's vibrato and filter movement, the pulse width's wander and the
    // analog drift, none at the left, three times at the right, with a slow filter LFO and a little vibrato added.
    const i32 time = arp ? 0 : clampi(values[PSweep], 0, 100) - 50, move = arp ? 0 : clampi(values[PAccent], 0, 100) - 50;
    // BRIGHTNESS (14 Dec 2026, John: it never got dark): left of the middle down 36 semitones at the end, as the arps'
    // CUTOFF, or as far as MIDI 28 (40 Hz) where the preset starts lower, spread over the whole turn so the knob keeps
    // darkening to its end (no flat stretch at the floor); the filter envelope's reach down to a quarter, so a note's
    // envelope cannot open it again; right of it +30 semitones and more reach, as before.
    {
        const i32 base = (i32)p.cut * 256 + morphed_at(m, XCut, m.cut * 256, mm);
        if (arp) s.cut8 = base + knob1 * 184;
        else if (cutoff >= 0) s.cut8 = base + cutoff * 154;
        else { const i32 tr8 = clampi(base - 28 * 256, 0, 36 * 256); s.cut8 = base + ((cutoff * tr8 * 41) >> 11); }   // (x/50 as 41/2048)
    }
    s.env8 = (i32)p.env * 256 + morphed_at(m, XEnv, m.env * 256, mm) + (cutoff > 0 ? cutoff * 51 : 0);
    if (!arp && cutoff < 0) s.env8 = (clampi(s.env8, -32767, 32767) * ((200 + 3 * cutoff) * 327)) >> 16;   // x (1 .. 1/4), 327/65536 = 1/200.4
    s.fdec = clampi((i32)p.fdec + morphed_at(m, XFdec, m.fdec, mm) + (time >> 1), 0, 100);
    s.adec = p.adec >= 100 ? 100 : clampi((i32)p.adec + morphed_at(m, XAdec, m.adec, mm) + (time >> 1), 0, 99);
    s.res = clampi((i32)p.res + (arp ? 2 * knob2 : sdiv(res * 3, 5)), 0, 100);   // arp: less to more, 0 .. 100 at the ends
    s.sub = clampi((i32)p.sub + morphed_at(m, XSub, m.sub, mm), 0, 100);
    s.det2 = clampi((i32)p.det2 + morphed_at(m, XDet, m.det, mm) + (sdiv(res * 2, 5)), 0, 100);
    s.pw = clampi((i32)p.pw + morphed_at(m, XPw, m.pw, mm) - (sdiv(res * 2, 5)), 3, 97);
    s.pos = clampi((i32)p.pw + morphed_at(m, XPw, m.pw, mm) + (sdiv(res, 2)), 0, 100);
    s.fmi = clampi((i32)p.fmi + morphed_at(m, XFmi, m.fmi, mm) + (p.mode == MFm ? sdiv(cutoff * 3, 5) + (p.mix3 ? (kTimbre[pi] <= 16u ? 0 : sdiv(res, 5)) : sdiv(res * 2, 5)) : 0), 0, 100);   // (FM with one pair: TIMBRE on its depth too)
    s.fmi2 = clampi((i32)p.fmi2 + (sdiv(cutoff * 3, 5)) + (sdiv(res * 3, 5)), 0, 100);
    s.sync8 = clampi((i32)p.semi2 * 256 + morphed_at(m, XSync, m.sync * 256, mm), 0, 48 * 256);
    s.wob = clampi((i32)p.wob + morphed_at(m, XWob, m.wob, mm), 0, 100);
    s.drive = clampi((i32)p.drive + morphed_at(m, XDrive, m.drive, mm), 0, 100);
    s.fold = clampi((i32)p.fold + morphed_at(m, XFold, m.fold, mm) + (res > 0 && p.mode != MWave ? sdiv(res * 3, 16) : 0), 0, 100);
    s.split = clampi((i32)p.split + 2 * (clampi(values[PSplit], 0, 100) - 50), 0, 100);
    // sweep and accent: an arp's knobs; for the rest the preset's own (their knobs are TIME and MOVEMENT)
    s.sweep = arp ? clampi((i32)p.sweep + 2 * (clampi(values[PSweep], 0, 100) - 50), 0, 100) : p.sweep;
    s.accent = arp ? clampi((i32)p.accent + 2 * (clampi(values[PAccent], 0, 100) - 50), 0, 100) : p.accent;
    s.aatk = p.aatk ? clampi((i32)p.aatk + (time >> 1), 1, 100) : time > 37 ? (time - 37) * 3 : 0;
    s.rel = clampi((i32)kRelease[pi] + (time >> 1), 0, 100);
    // (14 Dec 2026, John: "not much movement") right of the middle the preset's own movement grows to three times, and
    // every preset gains the same plain movement on top: the second LFO (its own, or a slow one of about 0.5 Hz; keys
    // and bells a motor's 4.5 Hz, like a vibraphone's or an electric piano's tremolo) on the filter, +-12 semitones at
    // the end (half that on a fast LFO), a little vibrato (15 cents, a bass 5), a tremolo (keys and bells -3 dB dips,
    // the rest -1 dB, a bass none), the pulse width's or wavetable's wander, and on FM the depth breathing (+-0.45x,
    // half on a fast LFO) instead of the filter. Left: none at the end.
    const i32 mf = move > 0 ? 50 + 2 * move : 50 + move;   // 0 .. 150: none .. three times the preset's
    s.l2vib = sdiv((i32)p.l2vib * mf, 50); s.l2cut = sdiv((i32)p.l2cut * mf, 50);
    s.pwm = clampi(sdiv((i32)p.pwm * mf, 50), 0, 100); s.drift = clampi(sdiv((i32)p.drift * mf, 50), 0, 100);
    s.l2rate = p.l2rate; s.l2fm = p.mode == MFm && move > 0 ? sdiv(move * 6, 5) : 0;
    s.trem = 0;
    s.pump = move == 0 ? (i32)p.pump : clampi(sdiv((i32)p.pump * (move > 0 ? 50 + sdiv(move * 6, 10) : 50 + move), 50), 0, 100);
    if (move > 0) {
        const bool keys = p.cat == CKeys || p.cat == CBell;
        if (!p.l2rate || (!p.l2vib && !p.l2cut)) s.l2rate = keys ? 80 : 34;   // none of its own: a slow one, keys a motor's
        if (s.l2fm && s.l2rate > 60) s.l2fm >>= 1;
        s.trem = p.cat == CBass ? 0 : keys ? sdiv(move * 3, 5) : sdiv(move, 5);
        if (!s.l2fm) s.l2cut += s.l2rate > 60 ? sdiv(move, 2) : move;
        s.l2vib += p.cat == CBass ? sdiv(move, 10) : sdiv(move * 3, 10);
        if (p.mode == MWave || p.w1 == WSqr || p.w2 == WSqr) s.pwm = clampi(s.pwm + sdiv(move * 3, 5), 0, 100);
    }
    s.l2vib = clampi(s.l2vib, 0, 100); s.l2cut = clampi(s.l2cut, 0, 100);
    // the level trims keep a morph's ends near the middle's loudness (measured: see tests/render_test.cpp)
    // (the trims follow the drive's curve, or the fold's, which are what change the loudness most)
    const i32 lm = curved(mm, m.curve >> (2u * (m.drive ? (u32)XDrive : m.fold ? (u32)XFold : (u32)XCut)));
    // (14 Dec 2026) in sixteenths of a level step, on a straight line from the middle to each end's trim: whole steps
    // were up to 1.6 dB apart on the quiet presets, a jump as morph passed them. The middle and both ends are as before.
    {
        const i32 end = lm >= 0 ? (m.lvr * 50 * 41) >> 11 : (m.lvl * 50 * 41) >> 11, x = lm < 0 ? -lm : lm;
        const i32 mag = (((end < 0 ? -end : end) * 16) * x * 1311) >> 16;   // x / 50 of the trim (1311 / 65536: 1 / 49.99)
        s.level = clampi((i32)p.level * 16 + (end < 0 ? -mag : mag), 32, 2032);
    }
    // the preset's dark-end make-up, in decibels on a straight line from none in the middle (so the knob darkens evenly
    // all the way, rather than the make-up catching up with the filter near the end)
    s.dk = cutoff < 0 ? (i32)kDarkGain[96 + (((i32)kDark[pi] * (-cutoff) * 41) >> 11)]
         : cutoff > 0 ? (i32)kDarkGain[96 + (((i32)kBright[pi] * cutoff * 41) >> 11)] : 4096;   // (and the bright end's)
    // the macros keep the loudness near: darker a little louder (up to 1.6x), brighter or more resonant a little softer
    if (cutoff || res > 0) {
        const i32 mk = 100 + (cutoff < 0 ? 0 : -(sdiv(cutoff, 2))) - (res > 0 ? sdiv(clampi(res, 0, 50) * 2, 3) : 0);   // 42 .. 100 % (darker: each preset's own make-up, s.dk)
        s.level = clampi(sdiv(s.level * mk, 100), 32, 2032);
    }
    s.pan = clampi(values[PPan], 0, 100) - 50;
}

inline u32 decay_of(i32 v100) { return kDecay[clampi((v100 * 325) >> 8, 0, 127)]; }   // 0..100 onto 0..127

// The oscillators' state for one block: phases (written back to the voice after), steps, 1/steps for the saws' smoothing,
// pulse width, gains (Q15, the filter's input scale in them), the sub square.
struct Osc { u32 p1, p2, p3, p4, p5, p6, s1, s2, s3, s4, s5, s6, i1, i2, i3, i4, i5, i6, pw; i32 g1, g2, g3, g5, sub; u32 flip; };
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
// Osc 1 (with the sub on its wraps), osc 2 and osc 3 (WNone: none; osc 3 on the phase p3). o.flip: the sub's square.
inline void osc_pick(u32 w1, u32 w2, u32 w3, i32* buf, Osc& o) {
    i32 sg = o.flip ? o.sub : -o.sub;
    if (o.sub) { wave_pick<false, true>(w1, buf, o.p1, o.s1, o.i1, o.pw, o.g1, sg); o.flip = sg > 0; }
    else wave_pick<false, false>(w1, buf, o.p1, o.s1, o.i1, o.pw, o.g1, sg);
    if (w2 != (u32)WNone) wave_pick<true, false>(w2, buf, o.p2, o.s2, o.i2, o.pw, o.g2, sg);
    if (w3 != (u32)WNone) wave_pick<true, false>(w3, buf, o.p3, o.s3, o.i3, o.pw, o.g3, sg);
}
// The supersaw: three detuned saws (the middle one g1 with the sub, the outer two g3), or five (the inner pair p5, p6
// at g5), and osc 2 (w2, g2). sl, sr (not 0): spread wide, the saws above the middle go to sl and those below to sr
// (alternately, so each side has one far and one near), the middle and osc 2 to buf.
inline void super_pick(u32 w2, i32* buf, i32* sl, i32* sr, bool five, Osc& o) {   // (spread_mix sums sl, sr into buf)
    i32 sg = o.flip ? o.sub : -o.sub;
    if (o.sub) { wave_loop<WSaw, false, true>(buf, o.p1, o.s1, o.i1, 0, o.g1, sg); o.flip = sg > 0; }
    else wave_loop<WSaw, false, false>(buf, o.p1, o.s1, o.i1, 0, o.g1, sg);
    if (sl) {
        wave_loop<WSaw, false, false>(sl, o.p3, o.s3, o.i3, 0, o.g3, sg);
        wave_loop<WSaw, false, false>(sr, o.p4, o.s4, o.i4, 0, o.g3, sg);
        if (five) {
            wave_loop<WSaw, true, false>(sr, o.p5, o.s5, o.i5, 0, o.g5, sg);
            wave_loop<WSaw, true, false>(sl, o.p6, o.s6, o.i6, 0, o.g5, sg);
        }
    } else {
        wave_loop<WSaw, true, false>(buf, o.p3, o.s3, o.i3, 0, o.g3, sg);
        wave_loop<WSaw, true, false>(buf, o.p4, o.s4, o.i4, 0, o.g3, sg);
        if (five) {
            wave_loop<WSaw, true, false>(buf, o.p5, o.s5, o.i5, 0, o.g5, sg);
            wave_loop<WSaw, true, false>(buf, o.p6, o.s6, o.i6, 0, o.g5, sg);
        }
    }
    if (w2 != (u32)WNone) wave_pick<true, false>(w2, buf, o.p2, o.s2, o.i2, o.pw, o.g2, sg);
}
// Spread wide: the middle gets both sides (so the sound in mono is the sound unspread), side the difference at w (Q15).
DF_LOOP void spread_mix(i32* buf, i32* side, const i32* sl, i32 w) {
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 l = sl[k], r = side[k];
        buf[k] += l + r;
        side[k] = ((l - r) * w) >> 15;
    }
}
// The side's own filter (one pole, low-pass, near the voice's cutoff: cheap, and the side is the saws' detuned part
// only), added to the left and taken from the right at their gains (Q14, as tail_loop): left the middle plus twice the
// upper saws, right plus twice the lower, at w full.
struct Side { i32 lo, spare; };
template <bool HIGH>   // HIGH: a high-pass instead (what the one pole leaves out), for the presets filtered so
DF_LOOP void side_loop(const i32* side, i32* o, Side& sd, i32 f, i32 gl, i32 dl, i32 gr, i32 dr) {
    i32 lo = sd.lo;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        lo += ((side[k] - lo) * f) >> 14;
        const i32 y = HIGH ? side[k] - lo : lo;
        o[2u * k] = sat_add(o[2u * k], sat_x4(y * gl));
        o[2u * k + 1u] = sat_add(o[2u * k + 1u], -sat_x4(y * gr));
        gl += dl; gr += dr;
    }
    sd.lo = lo;
}
// WIDTH's throw: the note's middle above about 200 Hz (a one-pole high-pass, 464 / 32768 at 88.2 kHz) added to the left
// and taken from the right at g (Q15, its sign the side): the low end stays in the middle.
DF_LOOP void width_loop(i32* o, i32& lo_, i32 g) {
    i32 lo = lo_;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 m = ((o[2u * k] >> 16) + (o[2u * k + 1u] >> 16)) >> 1;
        lo += ((m - lo) * 464) >> 15;
        const i32 d = sat_x4((((m - lo) * g) >> 15) << 14);
        o[2u * k] = sat_add(o[2u * k], d);
        o[2u * k + 1u] = sat_add(o[2u * k + 1u], -d);
    }
    lo_ = lo;
}
// Warm: a soft clip before the filter (the gain wg into it Q8, the make-up comp after it Q14).
DF_LOOP void warm_loop(i32* buf, i32 wg, i32 comp) {
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 u = clampi((buf[k] * wg) >> 8, -131071, 131071) + 131072;
        const u32 ti = (u32)u >> 10, tf = (u32)u & 1023u;
        const i32 y = kTanh[ti] + ((((i32)kTanh[ti + 1] - (i32)kTanh[ti]) * (i32)tf) >> 10);
        buf[k] = (y * comp) >> 14;
    }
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
// FM's second pair (14 Dec 2026): a sine carrier (p3, s3) moved by a sine modulator (p4, s4), added to the first.
DF_LOOP void fm2_loop(i32* buf, Osc& o, i32 idx, i32 g) {
    u32 c = o.p3, m = o.p4;
    const u32 s3 = o.s3, s4 = o.s4;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        buf[k] += (sine(c + (u32)sine(m) * (u32)idx) * g) >> 15;
        c += s3; m += s4;
    }
    o.p3 = c; o.p4 = m;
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
// switches. gl/dl: the gain (Q14) on the left at the first sample and its step, likewise gr/dr on the right. OUT: OMono,
// the right is the left (one multiply fewer); OPan, both at their gains. MODE: the response blended from low-pass, band-pass and high-pass by wl, wb,
// wh (Q12, at most two of them not 0, together under 32000 so the sum stays in 32 bits), at each stage.
struct Tail { i32 lo1, bd1, lo2, bd2, f, damp, dgain, gl, dl, gr, dr, wl, wb, wh, dmix, dms; };
enum { OMono = 0, OPan };
// The drive's ways (14 Dec 2026): none; full (the clip alone); blend (drive 1 to DBLEND-1: the clip mixed in by dmix,
// Q14, so the drive comes in smoothly from 0 instead of all at once; John heard air pad jump as morph took it 0 to 1)
enum { DNone = 0, DFull, DBlend };
enum { DBLEND = 8 };
template <bool FOUR, u32 DRIVE, u32 OUT, bool MODE>
DF_LOOP void tail_loop(const i32* buf, i32* o, Tail& t) {
    i32 lo1 = t.lo1, bd1 = t.bd1, lo2 = t.lo2, bd2 = t.bd2, gl = t.gl, gr = t.gr, dmix = t.dmix;
    const i32 f = t.f, damp = t.damp, dgain = t.dgain, dms = t.dms, dl = t.dl, dr = t.dr, wl = t.wl, wb = t.wb, wh = t.wh;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 x = buf[k];
        lo1 += (f * bd1) >> 14;
        i32 hi = clampi(x - lo1 - ((damp * bd1) >> 14), -131071, 131071);
        bd1 = clampi(bd1 + ((f * hi) >> 14), -65535, 65535);
        lo1 = clampi(lo1, -65535, 65535);
        i32 y = MODE ? ((lo1 >> 1) * wl + (bd1 >> 1) * wb + (hi >> 1) * wh) >> 11 : lo1;
        if (FOUR) {
            lo2 += (f * bd2) >> 14;
            hi = clampi(y - lo2 - ((23000 * bd2) >> 14), -131071, 131071);
            bd2 = clampi(bd2 + ((f * hi) >> 14), -65535, 65535);
            lo2 = clampi(lo2, -65535, 65535);
            y = MODE ? ((lo2 >> 1) * wl + (bd2 >> 1) * wb + (hi >> 1) * wh) >> 11 : lo2;
        }
        if (DRIVE == (u32)DBlend) y = clampi(y, -65535, 65535);   // (so the blend's product stays in 32 bits)
        if (DRIVE != (u32)DNone) {
            const i32 u = clampi((y * dgain) >> 8, -131071, 131071) + 131072;
            const u32 ti = (u32)u >> 10, tf = (u32)u & 1023u;
            const i32 c = kTanh[ti] + ((((i32)kTanh[ti + 1] - (i32)kTanh[ti]) * (i32)tf) >> 10);
            if (DRIVE == (u32)DBlend) { y += ((c - y) * dmix) >> 14; dmix += dms; } else y = c;
        } else if (MODE) y = clampi(y, -65535, 65535);
        // Q14 gain on a 16-bit sample is Q30; four times that is the unit's Q1.31, held at full scale
        const i32 l = sat_x4(y * gl);
        o[2u * k] = l;
        if (OUT == (u32)OMono) o[2u * k + 1u] = l;
        else if (OUT == (u32)OPan) { o[2u * k + 1u] = sat_x4(y * gr); gr += dr; }
        gl += dl;
    }
    t.lo1 = lo1; t.bd1 = bd1; t.lo2 = lo2; t.bd2 = bd2;
}
template <bool FOUR, u32 DRIVE, u32 OUT> inline void tail_pick3(bool mode, const i32* buf, i32* o, Tail& t) {
    if (mode) tail_loop<FOUR, DRIVE, OUT, true>(buf, o, t); else tail_loop<FOUR, DRIVE, OUT, false>(buf, o, t);
}
template <bool FOUR, u32 DRIVE> inline void tail_pick2(u32 out, bool mode, const i32* buf, i32* o, Tail& t) {
    if (out == (u32)OMono) tail_pick3<FOUR, DRIVE, OMono>(mode, buf, o, t);
    else tail_pick3<FOUR, DRIVE, OPan>(mode, buf, o, t);
}
inline void tail_pick(bool four, u32 drive, u32 out, bool mode, const i32* buf, i32* o, Tail& t) {
    if (four) {
        if (drive == (u32)DFull) tail_pick2<true, DFull>(out, mode, buf, o, t);
        else if (drive == (u32)DBlend) tail_pick2<true, DBlend>(out, mode, buf, o, t);
        else tail_pick2<true, DNone>(out, mode, buf, o, t);
    } else {
        if (drive == (u32)DFull) tail_pick2<false, DFull>(out, mode, buf, o, t);
        else if (drive == (u32)DBlend) tail_pick2<false, DBlend>(out, mode, buf, o, t);
        else tail_pick2<false, DNone>(out, mode, buf, o, t);
    }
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
        v.sounding |= 1u;
        v.fenv = 32767; v.aenv = 32767;
        v.vel = (i32)(velocity >> 16); if (v.vel < 2048) v.vel = 2048;
        v.role = role;
        if (v.released || v.amp < 3000) {   // a new note, not a legato one: the same start every time, ramped in
            v.sounding = 1u | (lean_now ? (u32)LEAN : 0u);   // lean or not for the whole note
            v.p1 = 0; v.pl = 0; v.flip = 0; v.atk = 0;
            v.aatt = 0; v.l2ph = 0; v.l2f = 0; v.dm = -1; v.dg = 0; v.fg = 0; v.lv = 0; v.wlo = 0;                                  // the level's attack and the second LFO start again
        }
        v.fatt = 0;                                                             // the filter envelope's attack: every note
        v.released = 0; v.rdown = 0;
        v.lfo = 0;
        v.rng = v.rng * 1664525u + 1013904223u;
        v.shoff = (i32)(v.rng >> 16) - 32768;                                  // scaled by sh below
        v.side = clampi(side, -32767, 32767);
        // analog drift: this note's draws, scaled by the preset's drift in the block below
        v.rng = v.rng * 1664525u + 1013904223u;
        const u32 r1 = v.rng;
        v.rng = v.rng * 1664525u + 1013904223u;
        v.dn1 = (i32)((r1 >> 16) & 0xffffu) - 32768;
        v.dn2 = (i32)(r1 & 0xffffu) - 32768;
        v.dcut = v.rng;
        if (events & (u32)EvFresh) v.dph = v.rng * 2654435761u;   // the wander starts anywhere
    }
    if (!v.sounding || (v.released && v.rdown > 32760)) { for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0; return; }   // faded out: silence for no work

    const bool lean = (v.sounding & (u32)LEAN) != 0;
    Shape s;
    shape_of(values, s);
    const Preset& p = *s.p;
    const i32 note8 = note_of(step);
    if (p.oct) step = shift_step(step, (i32)p.oct * (12 * 256));            // the preset's octave: the oscillators only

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
    // analog drift: the note's own offsets (at 100: +-31, 12 cents, for each oscillator; +-384, 1.5 semitones, for the
    // cutoff) and a slow wander between the oscillators (0.2 to 0.45 Hz, a voice its own; +-13, 5 cents, at 100)
    i32 d1 = 0, d2 = 0;
    if (s.drift) {
        const i32 dr = s.drift;
        v.dph += 2500000u + ((u32)v.dn2 & 0x7fffu) * 95u;                     // a block: 128 frames of 44.1 kHz
        const i32 wander = (tri(v.dph) * dr * 13) >> 22;
        d1 = ((v.dn1 * dr * 31) >> 22) + wander;
        d2 = ((v.dn2 * dr * 31) >> 22) - wander;
        cut8 += (((i32)(v.dcut >> 16) - 32768) * dr * 384) >> 22;
    }
    // velocity's reach on the cutoff: +-18 semitones at 100, a middling key (64) none
    if (p.vcut) cut8 += ((v.vel - 16384) * (i32)p.vcut * 46) >> 14;
    // the second LFO: a sine from the note's start, faded in; vibrato on every oscillator, and the cutoff
    i32 vib = 0, l2now = 0;
    if (s.l2fm && !s.l2rate) v.l2ph += kL2Step[34];   // MOVEMENT on an FM preset without an LFO: a slow one (~1.2 Hz)
    if (s.l2fm) l2now = sine(v.l2ph);
    if (s.l2rate && (s.l2vib || s.l2cut)) {
        v.l2ph += kL2Step[s.l2rate > 100 ? 100 : s.l2rate];
        if (v.l2f < 32767) v.l2f = p.l2fade ? clampi(v.l2f + 8 * (i32)kAtk[clampi(((i32)p.l2fade * 325) >> 8, 0, 127)], 0, 32767) : 32767;
        const i32 l2 = (sine(v.l2ph) * v.l2f) >> 15;
        l2now = l2;
        vib = (l2 * s.l2vib * 5) >> 16;                                      // a semitone (256) at 100
        cut8 += (l2 * s.l2cut * 61) >> 15;                              // +-24 semitones at 100
    }
    res = clampi(res, 0, 100); adec = clampi(adec, 0, 100); sub = clampi(sub, 0, 100); fdec = clampi(fdec, 0, 100);

    // ---- the block's numbers
    const u32 fk = decay_of(fdec), ak = p.adec >= 100 ? 32768u : decay_of(adec);
    const i32 asus = (i32)p.asus * 327;
    const i32 q1 = 23000 - (res * 221);                                      // 1.4 .. 0.07, Q14
    const u32 four = p.poles >= 4;
    // tempo: frames of 88,200 a beat; 120 bpm without a clock
    u32 fpb = period ? ((period >> 10) * 192u) >> 8 : 44100u;
    if (fpb < 2000u) fpb = 2000u;
    if (s.wob || s.pump) {
        const u32 cyc = (fpb * kWobLen[p.wrate > 6 ? 6 : p.wrate]) >> 10;
        v.lfo += recip31(cyc) << 8;                                          // 2^39 / cyc
    }
    v.pwm += 5600000u;                                                       // about 0.9 Hz
    const i32 wob8 = s.wob ? (tri(v.lfo + 0x40000000u) * s.wob * 92) >> 15 : 0;   // from the top of the wave: +-36 semitones at 100
    u32 pwv = (u32)s.pw;
    if (s.pwm) pwv = (u32)clampi(s.pw + ((tri(v.pwm) * s.pwm * 45) >> 22), 3, 97);   // +-~40 at 100
    const u32 pw = pwv * 42949673u;
    // wave mode's place for the block, Q15 (the envelope's push is added sixteenth by sixteenth): the preset's, its slow
    // wander (+-30% at 100) and the wobble (+-50% at 100)
    i32 wq = 0;
    if (p.mode == MWave) {
        wq = s.pos * 327;
        if (s.pwm) wq += (tri(v.pwm) * s.pwm * 3) >> 10;
        if (s.wob) wq += (tri(v.lfo + 0x40000000u) * s.wob * 5) >> 10;
    }

    // oscillators' steps
    Osc o;
    // the filter envelope as heard (its attack, when the preset has one, rising first)
    const bool fa = p.fatk != 0, aa = s.aatk != 0;
    const i32 fe0 = fa ? (v.fenv * v.fatt) >> 15 : v.fenv;
    o.s1 = (p.penv || d1 || vib) ? shift_step(step, (p.penv ? ((i32)p.penv * 256 * (fe0 >> 1)) >> 14 : 0) + d1 + vib) : step; o.i1 = inv_of(o.s1);
    o.s2 = o.s3 = o.s4 = o.s1; o.i2 = o.i3 = o.i4 = o.i1;
    const i32 det8 = (s.det2 * 655) >> 8;                                    // cents to semitones Q8
    const bool three = p.mode == MAnalog && p.mix3, fm2 = p.mode == MFm && p.mix3, five = p.mode == MSuper && p.saws5 && !lean,
               wide = p.mode == MSuper && p.wide;
    if (p.mode == MAnalog || p.mode == MRing || p.mode == MWave) {
        o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 + det8 + d2 - d1); o.i2 = inv_of(o.s2);
        if (three) { o.s3 = shift_step(o.s1, (i32)p.semi3 * 256 + (((i32)p.det3 * 655) >> 8) + ((d2 - d1) >> 1)); o.i3 = inv_of(o.s3); }
    } else if (p.mode == MSuper) {
        o.s3 = shift_step(o.s1, det8 + (d2 >> 1)); o.s4 = shift_step(o.s1, -det8 - (d2 >> 1));
        o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 - (det8 >> 1) + d2 - d1); o.i2 = inv_of(o.s2); o.i3 = inv_of(o.s3); o.i4 = inv_of(o.s4);
        if (five) {   // the inner pair at a little under half the spread (a JP-8000's saws are spaced so, not evenly)
            const i32 in8 = (det8 * 115) >> 8;
            o.s5 = shift_step(o.s1, in8 - (d2 >> 2)); o.s6 = shift_step(o.s1, -in8 + (d2 >> 2)); o.i5 = inv_of(o.s5); o.i6 = inv_of(o.s6);
        }
    } else if (p.mode == MFm) {
        o.s2 = shift_step(o.s1, kFmRatio[p.fmr > 11 ? 11 : p.fmr]);
        if (fm2) {   // the second pair: its carrier (step s3, phase p3) and its modulator (s4, p4)
            o.s3 = shift_step(o.s1, (i32)p.semi3 * 256 + (((i32)p.det3 * 655) >> 8) + ((d2 - d1) >> 1));
            o.s4 = shift_step(o.s3, kFmRatio[p.fmr2 > 11 ? 11 : p.fmr2]);
        }
    }
    o.p1 = v.p1; o.p2 = v.p2; o.p3 = v.p3; o.p4 = v.p4; o.p5 = v.p5; o.p6 = v.p6; o.flip = v.flip;
    i32 fmk = s.fmi * 1669;                                                  // depth: 0..8 radians at 100
    // FM with velocity: a harder key a brighter tone (vcut also sets the depth, 0.5x .. 1.5x at 100), as on a DX
    // every gain into the filter carries its input scale (22000 / 32768): no multiply for it sample by sample
    enum { IN = 22000 };
    i32 fmk2 = fm2 ? s.fmi2 * 1669 : 0;
    if (s.l2fm) {   // MOVEMENT on FM: the depth breathes with the slow LFO (+-0.3x at the right end)
        const i32 f = (l2now * s.l2fm) >> 7;
        fmk += ((fmk >> 8) * f) >> 8; fmk2 += ((fmk2 >> 8) * f) >> 8;
    }
    if (p.mode == MFm && p.vcut) {
        const i32 vk = 32768 + (((v.vel - 16384) * (i32)p.vcut * 20) >> 11);
        fmk = ((fmk >> 5) * vk) >> 10;
        fmk2 = ((fmk2 >> 5) * vk) >> 10;
    }
    const i32 g2fm = fm2 ? (((i32)p.mix3 * 327) * IN) >> 15 : 0;   // the second carrier's share (the first gives it up)
    // the wavetable layer (the normal modes only): its step an octave or so above the note, its gain, its place
    const bool layer = p.lmix && p.mode != MWave && !lean;
    u32 pl = v.pl, sl = 0;
    i32 gl_ = 0;
    if (layer) { sl = shift_step(o.s1, (i32)p.lsemi * 256); gl_ = (((i32)p.lmix * 327) * IN) >> 15; }
    const i32 g2r = (i32)p.mix2 * 327, g3r = three ? (i32)p.mix3 * 327 : 0,
              g1r = clampi(32767 - g2r - g3r, 0, 32767);
    const i32 g1 = (g1r * IN) >> 15, g2 = (g2r * IN) >> 15;
    const i32 gsub = (((sub * 327 * 3) >> 2) * IN) >> 15, gnoise = ((i32)p.noise * 200 * IN) >> 15;
    o.pw = pw; o.sub = gsub;
    switch (p.mode) {
        case MSuper:
            if (five) { o.g1 = (10000 * IN) >> 15; o.g3 = (8500 * IN) >> 15; o.g5 = (9000 * IN) >> 15; }
            else { o.g1 = (12000 * IN) >> 15; o.g3 = (11000 * IN) >> 15; o.g5 = 0; }
            o.g2 = (g2 * 3) >> 2; break;
        case MFm: o.g1 = sub ? (26000 * IN) >> 15 : IN; o.g2 = 0; o.g3 = 0; o.g5 = 0;
            if (fm2) o.g1 = (o.g1 * (32767 - (i32)p.mix3 * 327)) >> 15;
            break;
        default: o.g1 = g1; o.g2 = g2; o.g3 = (g3r * IN) >> 15; o.g5 = 0; break;
    }
    const u32 w3 = three ? (u32)p.w3 : (u32)WNone;
    const u32 w2 = (p.mode == MAnalog || p.mode == MSuper) && o.g2 ? (u32)p.w2 : (u32)WNone;
    const i32 dgain = 256 + s.drive * 8;                                    // 1x .. 4x into the clip
    const i32 fgain = 256 + s.fold * 20;                                    // 1x .. 8.8x into the fold
    i32 lev = s.level * 30;                                                  // Q15: 68 (x16) is unity (up to 1.46)
    // the place in the stereo field the caller gave the note (none while pan is in the middle); a balance law, so a
    // note in the middle is as loud as in mono and one at the side no louder
    const i32 px = s.arp && s.pan ? v.side : 0;   // (14 Dec 2026: only the arps place notes; the rest have WIDTH)
    const i32 gl = px > 0 ? 32767 - px : 32767, gr = px < 0 ? 32767 + px : 32767;
    const bool mono = px == 0;
    // the drive's level drop (3/4) comes in with the drive's blend, so it is smooth from 0 too
    // (a change of the drive glides across the block from where the last block left it, as does its level drop, so
    // turning morph through it doesn't click)
    const i32 dmix = s.drive >= (i32)DBLEND ? 16384 : s.drive * (16384 / DBLEND), dm0 = v.dm < 0 ? dmix : v.dm;
    const u32 dway = dm0 != dmix ? (u32)DBlend : dmix == 16384 ? (u32)DFull : dmix ? (u32)DBlend : (u32)DNone;
    if (dmix == 16384) lev = (lev * 3) >> 2; else if (dmix) lev -= ((lev >> 2) * dmix) >> 14;
    v.dm = dmix;
    // the gains into the drive and the fold glide too, a sixteenth at a time (a step of morph moved them 3% and 8% at
    // once: on a folded or clipped wave, a click)
    const i32 dg0 = v.dg ? v.dg : dgain, fg0 = v.fg ? v.fg : fgain;
    const bool fold = s.fold || fg0 != fgain;
    v.dg = dgain; v.fg = fgain;
    // velocity's reach on the level: at 100 the softest key near silent, the hardest as before
    if (p.vamp) {
        const i32 vk = 32767 - ((((i32)p.vamp * 327) * (32767 - v.vel)) >> 15);
        lev = (lev * vk) >> 15;
    }
    // MOVEMENT's tremolo: the level dips as the second LFO falls (none at its top), gliding with the rest
    if (s.trem) lev = (lev * (32767 - ((s.trem * 327 * ((32767 - l2now) >> 1)) >> 15))) >> 15;
    // the sidechain pump: down by its depth at the cycle's start, back up along (1 - x)^3 (most of the way by half way).
    // (14 Dec 2026, John: "tremolo strings have a weird click") the duck no longer drops in one block: it eases down
    // over about a 24th of a beat (kPumpAtk: ~20 ms at 120 bpm whatever the length, a 1/16's sixth), then swells back.
    if (s.pump) {
        const u32 r = p.wrate > 6 ? 6u : (u32)p.wrate;
        const i32 x = (i32)(v.lfo >> 17), a = kPumpAtk[r];
        i32 d;   // how far down, Q15
        if (x < a) { const i32 t = (x * kPumpInvA[r]) >> 11; d = (((t * t) >> 15) * (98304 - 2 * t)) >> 15; }   // smoothstep in
        else { const i32 u = 32767 - (((x - a) * kPumpInvR[r]) >> 15); d = (((u * u) >> 15) * u) >> 15; }
        lev = (lev * (32767 - ((s.pump * 327 * d) >> 15))) >> 15;
    }
    // the level glides across the block from where the last block left it (morph, its trims and the drive's drop move it)
    const i32 lev0 = v.lv ? v.lv : lev;
    v.lv = lev;
    // the filter's response, the warmth before it, the spread
    const bool mode = p.fmode != 0;
    const i32 fm_ = p.fmode > 100 ? 100 : p.fmode;
    // (Q12 after the make-up mk; the band-pass made up twice over and the high-pass half again, since they let less of a
    // note through)
    const i32 mk = p.mk > 124 ? 124 : p.mk < 8 ? 8 : p.mk;
    const i32 wl = ((fm_ < 50 ? (50 - fm_) * 164 : 0) * mk) >> 6, wb = ((fm_ < 50 ? fm_ * 328 : (100 - fm_) * 328) * mk) >> 6,
              wh = ((fm_ > 50 ? (fm_ - 50) * 246 : 0) * mk) >> 6;
    const i32 wg = 256 + (i32)p.warm * 13, wcomp = kWarmComp[p.warm > 100 ? 100 : p.warm];
    // WIDTH (14 Dec 2026, the shift row's fourth knob on every preset but the arps, John): the middle as made; to the
    // left the saws' spread narrows to none (mono); to the right it grows to twice, and each note's upper part (over
    // about 200 Hz) is thrown to a side of its own, further the further right: chords and runs open out, the bass stays
    // in the middle. (dragonfly fx follows the same knob for its own stereo: fx.h, MWidth.)
    const i32 wk = s.arp ? 0 : s.pan;
    i32 ww = (i32)(p.wide > 100 ? 100 : p.wide) * 327;
    if (wk) ww = (ww * (50 + wk) * 1311) >> 16;                              // x (50 + wk) / 50: none .. twice
    const i32 wthrow = wk > 0 ? (v.shoff * wk * 655) >> 15 : 0;               // the note's throw, Q15 (shoff: its own draw)
    const u32 ak2 = (u32)kAtk[clampi((s.aatk * 325) >> 8, 0, 127)], fk2 = (u32)kAtk[clampi(((i32)p.fatk * 325) >> 8, 0, 127)];

    i32 buf[SUB], ring[SUB], right[SUB];
    Tail t;
    t.lo1 = v.lo1; t.bd1 = v.bd1; t.lo2 = v.lo2; t.bd2 = v.bd2; t.dms = (dmix - dm0) >> 7; t.dmix = dm0;
    t.wl = wl; t.wb = wb; t.wh = wh;
    Side sd; sd.lo = v.lo1r; sd.spare = 0;
    i32 wlo = v.wlo;
    u32 rng = v.rng;
    i32 amp = v.amp, atk = v.atk;
    // each preset's own release (kRelease): after the key goes up the engine fades by it itself, whatever release the
    // sound's envelope (T2) has, so a long T2 release lets every preset end as it was made
    const bool tight = v.released != 0;
    const i32 rk = (i32)decay_of(lean && s.rel > (i32)LEAN_RELEASE ? (i32)LEAN_RELEASE : s.rel);
    i32 rg = 32767 - v.rdown;
    // Resting (14 Dec 2026): a note held past its decay on a preset with no sustain (keys, plucks, bells) gives exactly 0
    // until a new note comes, yet it cost as much as a sounding one. Now its envelopes, its oscillators' places and its
    // noise move on as they would, and nothing is rendered. The filters' state (fed a sound no one heard) goes to 0, as
    // in a voice not used before: the next note's first block or two differ a little, under its 1.5 ms ramp from silence.
    if (amp == 0 && v.aenv == 0 && asus == 0 && p.mode != MSync && !(events & (u32)EvBegins)) {
        for (u32 sb = 0; sb < (u32)SUBS; ++sb) {
            if (fa && v.fatt < 32767) v.fatt = clampi(v.fatt + (i32)fk2, 0, 32767);
            else v.fenv = (v.fenv * (i32)fk) >> 15;
            if (aa && v.aatt < 32767) v.aatt = clampi(v.aatt + (i32)ak2, 0, 32767);   // (the level's fall is at 0 and stays)
            if (tight) rg = (rg * rk) >> 15;
        }
        const u32 n = (u32)FRAMES;
        o.p1 += o.s1 * n;
        switch (p.mode) {
            case MSuper: o.p3 += o.s3 * n; o.p4 += o.s4 * n; if (five) { o.p5 += o.s5 * n; o.p6 += o.s6 * n; } if (w2 != (u32)WNone) o.p2 += o.s2 * n; break;
            case MFm: o.p2 += o.s2 * n; if (fm2) { o.p3 += o.s3 * n; o.p4 += o.s4 * n; } break;
            case MRing: o.p2 += o.s2 * n; break;
            case MWave: if (o.g2) o.p2 += o.s2 * n; break;
            default: if (w2 != (u32)WNone) o.p2 += o.s2 * n; if (w3 != (u32)WNone) o.p3 += o.s3 * n; break;
        }
        if (layer) pl += sl * n;
        if (gnoise) for (u32 k = 0; k < n; ++k) rng = rng * 1664525u + 1013904223u;
        for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0;
        v.p1 = o.p1; v.p2 = o.p2; v.p3 = o.p3; v.p4 = o.p4; v.p5 = o.p5; v.p6 = o.p6; v.pl = pl; v.rng = rng;
        v.lo1 = v.bd1 = v.lo2 = v.bd2 = v.lo1r = 0;   // the filters at rest, as in a voice not used before
        v.atk = 32767;   // (eight steps of 4096 always reach the top)
        v.rdown = 32767 - rg;
        return;
    }
    for (u32 sb = 0; sb < (u32)SUBS; ++sb) {
        // the envelopes, and the filter's word for this sixteenth
        // (an attack rising holds its envelope's fall back until it is done)
        if (fa && v.fatt < 32767) v.fatt = clampi(v.fatt + (i32)fk2, 0, 32767);
        else v.fenv = (v.fenv * (i32)fk) >> 15;
        if (aa && v.aatt < 32767) v.aatt = clampi(v.aatt + (i32)ak2, 0, 32767);
        else v.aenv = (v.aenv * (i32)ak) >> 15;
        const i32 fe = fa ? (v.fenv * v.fatt) >> 15 : v.fenv;
        i32 target = asus + (((32767 - asus) * v.aenv) >> 15);
        if (aa) target = (target * v.aatt) >> 15;
        if (tight) { rg = (rg * rk) >> 15; target = (target * rg) >> 15; }
        const i32 c8 = clampi(cut8 + ((env8 * (fe >> 1)) >> 14) + wob8, 0, 142 * 256);
        const u32 ci = (u32)c8 >> 8, cf = (u32)c8 & 255u;
        const i32 f = (i32)kCutF[ci] + ((((i32)kCutF[ci + 1] - (i32)kCutF[ci]) * (i32)cf) >> 8);
        t.f = f;
        t.damp = (q1 * (16384 - (f >> 2))) >> 14;                            // less damping high up keeps it stable
        if (mode) t.wb = (wb * t.damp) >> 14;                                // the band-pass by its damping: as loud at any resonance

        // the oscillators
        switch (p.mode) {
            case MSuper: if (wide) super_pick(w2, buf, ring, right, five, o); else super_pick(w2, buf, 0, 0, five, o); break;
            case MFm:
                fm_loop(buf, o, ((fmk >> 4) * (8192 + ((fe * 24575) >> 15))) >> 11);
                if (fm2) fm2_loop(buf, o, (fmk2 >> 4) * (fe >> 4) >> 7, (g2fm * (32767 - (((i32)p.ftk * 327 * (32767 - fe)) >> 15))) >> 15);
                break;
            case MSync: {
                const i32 slave8 = s.sync8 + (((i32)p.det2 * 256 * fe) >> 15);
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
                const i32 fq = wq + ((s.fmi * (fe >> 1) * 5) >> 8);   // up to the whole bank at 100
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
            default: osc_pick(p.w1, w2, w3, buf, o); break;
        }
        if (layer) {   // a quiet wavetable under the sound: its place wanders a little and the filter envelope pushes it on
            const i32 lq = p.lpos * 327 + (tri(v.pwm) >> 3) + (((fe >> 1) * 8192) >> 14);
            i32 ml, sgl = 0;
            const short* fl = wt_frame(p.lb, lq, sl, ml);
            wt_loop<true, false>(buf, pl, sl, fl, ml, gl_, sgl);
        }
        if (wide) spread_mix(buf, right, ring, ww);
        const i32 fgs = fg0 + (((fgain - fg0) * (i32)(sb + 1u)) >> 3);
        if (fold) { if (gnoise) pre_loop<true, true>(buf, fgs, gnoise, rng); else pre_loop<true, false>(buf, fgs, gnoise, rng); }
        else if (gnoise) pre_loop<false, true>(buf, fgain, gnoise, rng);
        if (p.warm) warm_loop(buf, wg, wcomp);

        // the gain for these sixteen samples: the level contour ramped from where it was to its target, the declick
        // ramp (1.5 ms from a note's start in silence), the level and the place in the field, together, Q14
        const i32 atk1 = atk + 4096 > 32767 ? 32767 : atk + 4096;
        const i32 lvs = lev0 + (((lev - lev0) * (i32)sb) >> 3), lve = lev0 + (((lev - lev0) * (i32)(sb + 1u)) >> 3);
        t.dmix = dm0 + (((dmix - dm0) * (i32)sb) >> 3);
        t.dgain = dg0 + (((dgain - dg0) * (i32)(sb + 1u)) >> 3);
        i32 a0 = (((((amp * lvs) >> 15) * atk) >> 15)) >> 1, a1 = (((((target * lve) >> 15) * atk1) >> 15)) >> 1;
        if (s.dk != 4096) { a0 = (a0 * s.dk) >> 12; a1 = (a1 * s.dk) >> 12; }   // BRIGHTNESS's ends: the preset's make-up
        const i32 l0 = (a0 * gl) >> 15, l1 = (a1 * gl) >> 15, r0 = (a0 * gr) >> 15, r1 = (a1 * gr) >> 15;
        t.gl = l0; t.dl = (l1 - l0) >> 4; t.gr = r0; t.dr = (r1 - r0) >> 4;
        tail_pick(four, dway, mono ? (u32)OMono : (u32)OPan, mode, buf, out + 2u * sb * (u32)SUB, t);
        if (wide) {
            if (fm_ > 50) side_loop<true>(right, out + 2u * sb * (u32)SUB, sd, t.f > 16384 ? 16384 : t.f, l0, t.dl, r0, t.dr);
            else side_loop<false>(right, out + 2u * sb * (u32)SUB, sd, t.f > 16384 ? 16384 : t.f, l0, t.dl, r0, t.dr);
        }
        if (wthrow) width_loop(out + 2u * sb * (u32)SUB, wlo, wthrow);
        amp = target; atk = atk1;
    }
    v.p1 = o.p1; v.p2 = o.p2; v.p3 = o.p3; v.p4 = o.p4; v.p5 = o.p5; v.p6 = o.p6; v.pl = pl; v.flip = o.flip; v.rng = rng;
    v.lo1 = t.lo1; v.bd1 = t.bd1; v.lo2 = t.lo2; v.bd2 = t.bd2;
    v.lo1r = sd.lo; v.wlo = wlo;
    v.amp = amp; v.atk = atk; v.rdown = 32767 - rg;
}

}  // namespace df
