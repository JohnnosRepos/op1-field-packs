// dragonfly duo: a lean voice of Dragonfly for Anchor Arp, two sounds in one engine (15 Dec 2026, John: "a cut down
// version that focuses just on arp sounds for anchor arp, low cpu, so that it can be 2 voice multi timbral and take
// different sounds for anchor and movement in same synth").
//
// The same presets as Dragonfly (presets.h), those the lean voice plays as made (duo_list.h, tools/gen_duo.cpp): their
// knobs worked out by Dragonfly's own shape_of, so their morphs, trims and levels are Dragonfly's. Each note takes the
// sound of its role, as Anchor Arp tells it over its link: an anchor note (or a note Anchor Arp did not play) the ANCHOR
// sound, a movement note the MOVE sound.
//
// What makes it lean, against Dragonfly's render:
//   - it works at 44.1 kHz, half the unit's rate: 64 samples a block, each output pair a straight line between two
//     (the line takes a little off the top: about -1 dB at 10 kHz, -2.6 dB at 15 kHz);
//   - its filter is a state-variable filter of the "zero delay" kind (stable up to the top at the half rate), from a
//     table of its word for each semitone; 2 or 4 poles, low-pass only;
//   - one pass a voice in the middle of the field (or two gains, for a note Anchor Arp's PAN sends to a side);
//   - the knobs' work (shape_of, with its divisions) done once for each sound, not once a voice a block;
//   - none of: wavetables, ring, five saws (three), the saws' spread, the second LFO, the analog drift, warmth, fold.
//
// Rules of the audio thread as synth.h's: no division but by powers of two (recip31 and udiv), no 64-bit products, no
// floats, no struct copied whole.
#pragma once
#include "synth.h"

namespace df {

#include "duo_list.h"
#include "duo_morph.h"

// The knobs: ANCHOR and MOVE (a duo sound each, 0 .. kDuoCount - 1), BRIGHTNESS (both: as Dragonfly's cutoff, or its
// BRIGHTNESS macro, the middle as made), BALANCE (the middle both as made; left the movement softer, right the anchor);
// with shift SPLIT (as Dragonfly's), TIME (both sounds' falls and release, at the left half as long as made at most (18 Dec 2026: it went to a sixth), longer
// to the right), PUNCH (ratchets and jumps: none at the left, as made in the middle, twice at the right; Anchor Arp's own ACCENT is another thing), PAN (movement notes: as Dragonfly's).
enum { DAnchor = 0, DMove, DBright, DBalance, DSplit, DTime, DAccent, DPan, DCount };
enum { DMMorph = 0, DMSlide, DMCount };   // (v3) SLIDE (start 0, off) on shift + grey   // (19 Dec 2026) the duo's more values: MORPH (start 50), after its eight knob values; saved sounds without it open at 50
enum { DHALF = FRAMES / 2, DSUBS = SUBS / 2 };   // 64 samples a block at 44.1 kHz, four sixteenths of them

struct DuoVoice {
    u32 p1, p2, p3, p4;        // phases (at 44.1 kHz)
    u32 flip, rng;             // the sub's square; noise and sample and hold
    i32 c1, c2, c3, c4;        // the filter's two stages, their two states each
    i32 fenv, aenv, amp, vel;  // the filter envelope, the level contour, the level now (Q15), the velocity (Q15)
    i32 atk, aatt, fatt;       // the declick ramp from silence, the attacks' ramps (Q15, 32767: done)
    i32 rdown, lv, dm;         // the release's fall so far; the level and the drive's blend the last block ended on
    u32 role, sounding, released, sound;   // the note's role (as Anchor Arp told), 1 once begun, the key let go, its duo sound
    i32 shoff, side;           // this note's sample-and-hold draw, its place in the field
    u32 lfo;                   // the tempo wobble's phase
    i32 last;                  // the last half-rate sample of the block before (mono, Q1.31), for the line to the next
    i32 lastr;                 // and the right's, while the note is placed to a side
    i32 goff, gk;              // GLIDE: the pitch still to travel (1/256 semitones) and its fall a block (Q15)
};
enum { DUO_VOICE_BYTES = 128 };
static_assert(sizeof(DuoVoice) <= DUO_VOICE_BYTES, "a duo voice fits its memory");

inline void duo_clear(DuoVoice& v, u32 seed) {
    u32* w = reinterpret_cast<u32*>(&v);
    for (u32 i = 0; i < sizeof(DuoVoice) / 4u; ++i) w[i] = 0;
    v.rng = 0x9e3779b9u ^ (seed * 0x85ebca6bu);
    v.atk = 32767; v.aatt = 32767; v.fatt = 32767;
    v.p2 = seed * 0x3c6ef372u; v.p3 = seed * 0x7f4a7c15u; v.p4 = seed * 0x1b873593u;
    v.dm = -1;
}

inline u32 duo_index(i32 knob) { return (u32)clampi(knob, 0, (i32)kDuoCount - 1); }
// (18 Dec 2026, John) three lists: BASS's knob walks the basses (0 .. kDuoBass - 1), MELODY's the melodies (0 .. kDuoMelody - 1), and
// the linked sounds (kDuoLinked of them, from kDuoNight) are a list of their own: a click on either knob gives both parts the
// sound clicked, and a turn then walks those. Dragonfly's frame function keeps that state; the render is handed the one sound.
enum { kDuoMelody = kDuoCount - kDuoBass - kDuoLinked };
inline void duo_ids(i32 a, i32 m, u32* ia, u32* im) {
    *ia = (u32)clampi(a, 0, (i32)kDuoBass - 1);
    *im = (u32)kDuoBass + (u32)clampi(m, 0, (i32)kDuoMelody - 1);
}

// The two sounds' shapes, worked out only when what they are made from changes (the audio thread's own: render runs
// one voice at a time). key: the preset and the knobs shape_of reads.
struct DuoShape { i32 key[5]; u32 valid; Shape s; };
static DuoShape duo_shapes[2];

// (19 Dec 2026, John: "build it with morph controls working") MORPH, the duo's more value 0: Dragonfly's own morph of
// each preset (kMorphs, the middle as made), on both parts' sounds.
// Where a preset's own morph moves the lean voice too little (its morph worked on what the duo leaves out, such as the
// fold, or moved little in an arp's short notes), the duo adds an axis of its own, kDuoMorphX[sound] of 16: right of the
// middle brighter, a little more resonant and snappier (up to 12 semitones, +20 resonance, a fifth off the falls),
// left darker and longer (a negative axis the other way round: for a sound already at its brightest); and each end's level trim (kDuoMorphLv, 64ths at the end, on a line from the middle) keeps
// the loudness near. Both measured by tests/duo_morph_test.cpp (DF_DUO_MORPH=1 writes duo_morph.h).
inline void duo_morph_more(Shape& s, u32 sound, i32 morph) {
    const i32 mm = clampi(morph, 0, 100) - 50;
    if (!mm || sound >= (u32)kDuoCount) return;
    const i32 a = (i32)kDuoMorphX[sound];
    if (a) {
        s.cut8 += (mm * 61 * a) >> 4;
        s.env8 += mm > 0 ? (mm * 40 * a) >> 4 : (mm * 16 * a) >> 4;
        s.res = clampi(s.res + (mm > 0 ? (mm * a) >> 5 : 0), 0, 100);
        const i32 dd = (mm * 3 * a) >> 6;   // up to 12 of 100, either way
        s.fdec = clampi(s.fdec - dd, 0, 100);
        if (s.adec < 100) s.adec = clampi(s.adec - dd, 0, 99);
    }
    const i32 end = (i32)kDuoMorphLv[sound][mm > 0 ? 1 : 0], x = mm < 0 ? -mm : mm;
    const i32 trim = 64 + (((end - 64) * x * 41) >> 11);   // 64ths, x / 50 of the way to the end's
    s.level = clampi((s.level * trim) >> 6, 32, 2032);
}
inline const Shape& duo_shape(u32 which, u32 preset, i32 bright, i32 split, i32 morph = 50, u32 sound = 0xffffu) {
    DuoShape& d = duo_shapes[which & 1u];
    if (!d.valid || d.key[0] != (i32)preset || d.key[1] != bright || d.key[2] != split || d.key[3] != morph || d.key[4] != (i32)sound) {
        // the middle of every knob but brightness, morph and split: the preset as made (an arp's sweep and accent as made,
        // the rest's TIME and MOVEMENT in the middle: the duo's own TIME and ACCENT work on the shape after)
        i32 vals[PCount] = {(i32)preset, bright, 50, morph, split, 50, 50, 50};
        shape_of(vals, d.s);
        duo_morph_more(d.s, sound, morph);
        d.key[0] = (i32)preset; d.key[1] = bright; d.key[2] = split; d.key[3] = morph; d.key[4] = (i32)sound; d.valid = 1;
    }
    return d.s;
}

// One sixteenth (16 samples at 44.1 kHz) through the filter, the drive and the gain, into m (mono Q1.31).
// a1, a2, a3: the zero-delay filter's words (Q15), each stage: v3 = x - c2; v1 = a1 c1 + a2 v3; v2 = c2 + a2 c1 + a3 v3;
// c1 = 2 v1 - c1; c2 = 2 v2 - c2; the low-pass is v2. The second stage (FOUR) at a fixed, mild damping (b1..b3).
inline i32 mq(i32 a, i32 s) { return (a * (s >> 2)) >> 13; }   // a (Q15, 0..32767) times s (up to 2^17): no overflow
struct DuoTail { i32 c1, c2, c3, c4, a1, a2, a3, b1, b2, b3, g, dg, dgain, dmix, dms; };
template <bool FOUR, u32 DRIVE>
DF_LOOP void duo_tail(const i32* buf, i32* m, DuoTail& t) {
    i32 c1 = t.c1, c2 = t.c2, c3 = t.c3, c4 = t.c4, g = t.g, dmix = t.dmix;
    const i32 a1 = t.a1, a2 = t.a2, a3 = t.a3, b1 = t.b1, b2 = t.b2, b3 = t.b3, dg = t.dg, dgain = t.dgain, dms = t.dms;
    for (u32 k = 0; k < (u32)SUB; ++k) {
        const i32 x = clampi(buf[k], -131071, 131071);
        i32 v3 = x - c2;
        i32 v1 = mq(a1, c1) + mq(a2, v3);
        i32 v2 = c2 + mq(a2, c1) + mq(a3, v3);
        c1 = clampi(2 * v1 - c1, -131071, 131071); c2 = clampi(2 * v2 - c2, -131071, 131071);
        i32 y = clampi(v2, -65535, 65535);
        if (FOUR) {
            v3 = y - c4;
            v1 = mq(b1, c3) + mq(b2, v3);
            v2 = c4 + mq(b2, c3) + mq(b3, v3);
            c3 = clampi(2 * v1 - c3, -131071, 131071); c4 = clampi(2 * v2 - c4, -131071, 131071);
            y = clampi(v2, -65535, 65535);
        }
        if (DRIVE != (u32)DNone) {
            const i32 u = clampi((y * dgain) >> 8, -131071, 131071) + 131072;
            const u32 ti = (u32)u >> 10, tf = (u32)u & 1023u;
            const i32 c = kTanh[ti] + ((((i32)kTanh[ti + 1] - (i32)kTanh[ti]) * (i32)tf) >> 10);
            if (DRIVE == (u32)DBlend) { y += ((c - y) * dmix) >> 14; dmix += dms; } else y = c;
        }
        m[k] = sat_x4(y * g);   // Q14 gain on a 16-bit sample: Q30; four times that is Q1.31, held at full scale
        g += dg;
    }
    t.c1 = c1; t.c2 = c2; t.c3 = c3; t.c4 = c4; t.dmix = dmix;
}
inline void duo_tail_pick(bool four, u32 drive, const i32* buf, i32* m, DuoTail& t) {
    if (four) {
        if (drive == (u32)DFull) duo_tail<true, DFull>(buf, m, t);
        else if (drive == (u32)DBlend) duo_tail<true, DBlend>(buf, m, t);
        else duo_tail<true, DNone>(buf, m, t);
    } else {
        if (drive == (u32)DFull) duo_tail<false, DFull>(buf, m, t);
        else if (drive == (u32)DBlend) duo_tail<false, DBlend>(buf, m, t);
        else duo_tail<false, DNone>(buf, m, t);
    }
}
// The zero-delay filter's words for a corner (g, Q12, from kDuoG) and a damping k (Q14): a1 = 1 / (1 + g (g + k)),
// a2 = g a1, a3 = g a2, Q15. recip31 for the division (2^39 / d with d in Q24).
inline void duo_words(i32 g, i32 k, i32& a1, i32& a2, i32& a3) {
    const u32 d = (u32)(16777216 + g * (g + (k >> 2)));   // Q24
    const u32 r = recip31(d >> 8);                         // 2^39 / d: a1 in Q15
    a1 = (i32)(r > 32767u ? 32767u : r);
    a2 = (g * a1) >> 12;
    a3 = (g * a2) >> 12;
}

// From 64 half-rate samples to 128 frames: each odd frame the sample, each even one halfway from the one before.
DF_LOOP void duo_up_mono(const i32* m, i32* out, i32& last) {
    i32 a = last;
    for (u32 k = 0; k < (u32)DHALF; ++k) {
        const i32 b = m[k], h = (a >> 1) + (b >> 1);
        out[4u * k] = h; out[4u * k + 1u] = h; out[4u * k + 2u] = b; out[4u * k + 3u] = b;
        a = b;
    }
    last = a;
}
// Placed to a side: the left and right at their gains (Q15), each its own line.
DF_LOOP void duo_up_pan(const i32* m, i32* out, i32& last, i32& lastr, i32 gl, i32 gr) {
    i32 a = last, ar = lastr;
    for (u32 k = 0; k < (u32)DHALF; ++k) {
        const i32 x = m[k] >> 15;
        const i32 b = x * gl, br = x * gr;
        out[4u * k] = (a >> 1) + (b >> 1); out[4u * k + 1u] = (ar >> 1) + (br >> 1);
        out[4u * k + 2u] = b; out[4u * k + 3u] = br;
        a = b; ar = br;
    }
    last = a; lastr = ar;
}

// Renders one block of one voice, as synth.h's render: values the duo's eight knobs; role, sweep15, side as there.
// (19 Dec 2026, John) the layer's volume from Anchor Arp's mixer, 15-bit (32768: unity): bass (0) and melody (1). Set by the pack's frame, read by the voices.
inline i32* duo_gain() { static i32 g[2] = {32768, 32768}; return g; }
// GLIDE (prototype): each part's last note (1/256 semitones, after its octave; -1: none yet)
inline i32* duo_glide_last() { static i32 g[2] = {-1, -1}; return g; }
// PROTO: 1 the new PUNCH and SPLIT, 0 the old (to compare)
inline i32& duo_proto() { static i32 on = 1; return on; }
// (19 Dec 2026, John) the sounds made to slide: SLIDE opens at this when one of them is picked (the knob turns it after; a
// saved sound keeps its own), and their bass part slides too (an acid bass line); 0 for the rest. By duo sound number.
inline u32 duo_slide_of(u32 sound) {
    switch (sound) {
    case 0: return 30;    // acid line
    case 2: return 25;    // ratchet acid
    case 52: return 20;   // night drive
    case 63: return 35;   // one o one
    case 69: return 30;   // acid pluck
    case 74: return 20;   // sub sparkle
    default: return 0;
    }
}
inline i32& duo_slide_both() { static i32 on = 0; return on; }   // PROTO: 0 the melody only slides, 1 both parts
// the mixer's level 0..15 (5 as played, 11..15 a fixed velocity: unity) as that factor: below 5 down to a quarter, above it up to 125%
inline i32 level_gain(u32 level) {
    static const i32 k[11] = {8192, 13107, 18022, 22938, 27853, 32768, 34406, 36045, 37683, 39322, 40960};
    return level <= 10u ? k[level] : 32768;
}
inline void duo_render(DuoVoice& v, const i32* values, u32 step, u32 velocity, u32 events, u32 period, u32 role,
                       i32 sweep15, u32 voice_no, i32 side, i32* out, bool as_written = false, i32 one = -1, i32 morph = 50, i32 glide = 0) {
    if (events & (u32)EvFresh) duo_clear(v, voice_no + 1u);
    if ((events & (u32)EvEnds) && !(events & (u32)EvBegins)) v.released = 1;
    if (events & (u32)EvBegins) {
        v.vel = (i32)(velocity >> 16); if (v.vel < 2048) v.vel = 2048;
        v.role = role;
        // the sound of the note's role: a movement note MOVE's, any other ANCHOR's (taken at the note's start)
        // (18 Dec 2026, John: on "pluck", which plays no bass, a bass sound played) a note that was not Anchor Arp's (a played
        // key, or one the link could not match) used to take ANCHOR's sound whatever its pitch: now by pitch, as the page's
        // own rule does: middle C and up MOVE's, below ANCHOR's
        { u32 ia, im; duo_ids(values[DAnchor], values[DMove], &ia, &im);
          if (one >= 0 && one < (i32)kDuoCount) { ia = (u32)one; im = (u32)one; }   // (one sound for both parts: a click took it)
          const bool melodic = (role & (u32)RLinked) ? (role & (u32)RMove) != 0 : ((note_of(step) + 128) >> 8) >= 60;
          v.sound = melodic ? im : ia; }
        v.fenv = 32767; v.aenv = 32767;
        if (!v.sounding || v.released || v.amp < 3000) {   // a new note, not a legato one: ramped in from silence
            v.p1 = 0; v.flip = 0; v.atk = 0; v.aatt = 0; v.lv = 0; v.dm = -1;
        }
        v.sounding = 1u;
        v.fatt = 0;
        v.released = 0; v.rdown = 0;
        v.lfo = 0;
        v.rng = v.rng * 1664525u + 1013904223u;
        v.shoff = (i32)(v.rng >> 16) - 32768;
        v.side = clampi(side, -32767, 32767);
        v.lastr = v.last;   // the right's line starts where the middle's left off
        v.goff = 0x7fffffff;   // GLIDE: set below, once the note's octave is known
    }
    if (!v.sounding || (v.released && v.rdown > 32760)) {   // nothing begun, or faded out: silence for no work
        for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0;
        v.last = 0; v.lastr = 0;
        return;
    }

    const u32 which = v.role & (u32)RMove ? 1u : 0u;
    // (19 Dec 2026, John, v2) BRIGHTNESS has no knob: MORPH carries it at half its reach (MORPH 0 as BRIGHTNESS 25,
    // 100 as 75), and a saved BRIGHTNESS is not heard
    const i32 mo = clampi(morph, 0, 100);
    const Shape& s = duo_shape(which, kDuoPreset[v.sound], 50 + ((mo - 50) >> 1), clampi(values[DSplit], 0, 100), mo, v.sound);
    const Preset& p = *s.p;
    const i32 note8 = note_of(step);
    // as_written (15 Dec 2026, dragonfly arp): a pattern's notes already carry their octave, so the preset's own (-2 on
    // the basses) is left off, and a note under A1 comes up by octaves until it can be heard
    if (as_written) {
        i32 up = 0;
        for (i32 n8 = note8; n8 < 33 * 256; n8 += 12 * 256) up += 12 * 256;
        if (up) step = shift_step(step, up);
    } else {
        // (19 Dec 2026, John: night drive linked "too low, I had to shift up 2 octaves") a linked sound plays both
        // parts, the melody's notes too, so a bass's -2 (night drive, one o one) is left off there: the anchor's notes
        // are already low. On the bass list it keeps its -2.
        const i32 oct = v.sound >= (u32)kDuoNight && p.oct < 0 ? 0 : (i32)p.oct;
        if (oct) step = shift_step(step, oct * (12 * 256));
    }
    {   // SLIDE (prototype, 19 Dec 2026, John: "glide sounds messy ... only a few notes should glide"): an acid-style slide.
        // The knob sets how many notes slide (0 none, up to about half at 100), picked from the notes themselves so a loop
        // repeats its slides: small steps slide most, a leap of more than an octave never, nor a ratchet, repeat or octave
        // jump. A sliding note starts at the part's last note and gets there in a short, fixed time (25 to 50 ms), its
        // filter not plucked again (legato).
        i32* last = duo_glide_last();
        if (v.goff == 0x7fffffff) {
            const i32 here = note_of(step), g = clampi(glide, 0, 100);
            v.goff = 0;
            const bool may = g && last[which] >= 0 && !(v.role & (u32)(RRepeat | RRatchet | RJump)) && (which || duo_slide_both() || duo_slide_of(v.sound) != 0);
            if (may) {
                const i32 d = last[which] - here, ad = (d < 0 ? -d : d) >> 8;
                const i32 w = ad == 0 ? 0 : ad <= 2 ? 256 : ad <= 5 ? 200 : ad <= 7 ? 128 : ad <= 12 ? 48 : 0;   // of 256
                u32 h = (u32)last[which] * 0x9e3779b9u ^ (u32)here * 0x85ebca6bu ^ which * 0xc2b2ae35u;
                h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12;
                if ((i32)(h & 255u) < ((g * w * 164) >> 15)) {   // up to half the notes at 100 (a small step: 128 of 256)
                    v.goff = clampi(d, -24 * 256, 24 * 256);
                    v.gk = (i32)df::udiv(23777u, (u32)(25 + (g >> 2)));   // a 25 to 50 ms time constant
                    v.fenv = 16384;   // legato: the filter not plucked from the top again
                }
            }
            last[which] = here;
        }
        if (v.goff) {
            step = shift_step(step, v.goff);
            v.goff -= (v.goff * v.gk) >> 15;
            if (v.goff > -8 && v.goff < 8) v.goff = 0;
        }
    }

    // ---- the duo's TIME and ACCENT on the shape, then the note's role (as Dragonfly's render)
    const i32 time = 0;   // (19 Dec 2026, John, v2) TIME has no knob (MORPH lengthens and shortens): a saved TIME is not heard
    // (v3, 19 Dec 2026, John) PUNCH has no knob: MORPH carries it (right, harder; left, softer); a saved PUNCH is not heard
    const i32 accent = clampi(((i32)s.accent * (50 + ((mo - 50) >> 1)) * 41) >> 11, 0, 100);   // x 0 .. 1 .. 2 (x / 50)
    i32 cut8 = s.cut8 + (((note8 - 60 * 256) * (i32)p.key * 655) >> 16);
    const i32 tshift = (time >> 1) < -8 ? -8 : (time >> 1);   // (18 Dec 2026) eight steps down is about half the fall: the floor, with Anchor Arp's LENGTH and MORPH already shortening notes
    i32 env8 = s.env8, res = s.res, adec = s.adec >= 100 ? 100 : s.adec + tshift, sub = s.sub;
    i32 fdec = s.fdec + tshift;
    env8 = ((env8 >> 1) * (19661 + ((v.vel * 13107) >> 15))) >> 14;
    const i32 pd = mo < 50 ? (mo - 50) >> 1 : mo - 50;   // PUNCH, from MORPH's middle (softer to the left by half as much)
    if (duo_proto()) {   // (prototype) PUNCH on every note's front: a sharper, brighter, snappier attack to the right, softer to the left
        env8 += pd * 24; cut8 += pd * 30; fdec -= pd >> 2; res += pd >> 3;
    }
    if (v.role & (u32)RLinked) {
        const i32 sp = duo_proto() ? clampi((i32)p.split + 4 * (clampi(values[DSplit], 0, 100) - 50), 0, 100) : s.split;   // (prototype) twice the reach
        if (v.role & (u32)RMove) { cut8 += sp * 31; adec -= sp >> 2; sub -= sp >> 1; fdec -= (sp * 13) >> 6; }
        else { cut8 -= sp * 46; adec += sp >> 2; sub += sp >> 1; }
        if (v.role & (u32)(RRepeat | RRatchet | RJump)) { res += (accent * 13) >> 5; env8 += accent * 10; cut8 += accent * 15; }
    } else if (v.vel > 29000) {
        const i32 a = accent >> 1;
        res += (a * 13) >> 5; env8 += a * 10;
    }
    cut8 += (s.sweep * 102 * sweep15) >> 15;
    if (p.sh) cut8 += (v.shoff * (i32)p.sh * 92) >> 15;
    if (p.vcut) cut8 += ((v.vel - 16384) * (i32)p.vcut * 46) >> 14;
    if (as_written && note8 < 48 * 256) sub = 0;   // under C3 the sub would be below hearing: only mud
    res = clampi(res, 0, 100); adec = clampi(adec, 0, s.adec >= 100 ? 100 : 99); sub = clampi(sub, 0, 100); fdec = clampi(fdec, 0, 100);

    // ---- the block's numbers. The envelopes step once a sixteenth at 88.2 kHz in Dragonfly; here a sixteenth is
    // twice as long, so each falls twice (and each attack rises twice) a sixteenth.
    const u32 fk = decay_of(fdec), ak = p.adec >= 100 ? 32768u : decay_of(adec);
    const i32 asus = (i32)p.asus * 327;
    const i32 kq = 23000 - (res * 221);                                       // the damping, 1.4 .. 0.07, Q14
    const bool four = p.poles >= 4;
    u32 fpb = period ? ((period >> 10) * 192u) >> 8 : 44100u;
    if (fpb < 2000u) fpb = 2000u;
    if (s.wob) {
        const u32 cyc = (fpb * kWobLen[p.wrate > 6 ? 6 : p.wrate]) >> 10;
        v.lfo += recip31(cyc) << 8;
    }
    const i32 wob8 = s.wob ? (tri(v.lfo + 0x40000000u) * s.wob * 92) >> 15 : 0;
    const u32 pw = (u32)s.pw * 42949673u;

    Osc o;
    const bool fa = p.fatk != 0, aa = s.aatk != 0;
    const i32 fe0 = fa ? (v.fenv * v.fatt) >> 15 : v.fenv;
    u32 st = p.penv ? shift_step(step, ((i32)p.penv * 256 * (fe0 >> 1)) >> 14) : step;
    st = st >= 0x40000000u ? 0x7fffffffu : st << 1;                         // a step at 44.1 kHz
    o.s1 = st; o.i1 = inv_of(st);
    o.s2 = o.s3 = o.s4 = o.s1; o.i2 = o.i3 = o.i4 = o.i1;
    const i32 det8 = (s.det2 * 655) >> 8;
    const bool three = p.mode == MAnalog && p.mix3;
    if (p.mode == MAnalog) {
        o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 + det8); o.i2 = inv_of(o.s2);
        if (three) { o.s3 = shift_step(o.s1, (i32)p.semi3 * 256 + (((i32)p.det3 * 655) >> 8)); o.i3 = inv_of(o.s3); }
    } else if (p.mode == MSuper) {
        o.s3 = shift_step(o.s1, det8); o.s4 = shift_step(o.s1, -det8);
        o.s2 = shift_step(o.s1, (i32)p.semi2 * 256 - (det8 >> 1)); o.i2 = inv_of(o.s2); o.i3 = inv_of(o.s3); o.i4 = inv_of(o.s4);
    } else if (p.mode == MFm) {
        o.s2 = shift_step(o.s1, kFmRatio[p.fmr > 11 ? 11 : p.fmr]);
    }
    o.p1 = v.p1; o.p2 = v.p2; o.p3 = v.p3; o.p4 = v.p4; o.p5 = o.p6 = 0; o.flip = v.flip;
    enum { IN = 22000 };
    i32 fmk = s.fmi * 1669;
    if (p.mode == MFm && p.vcut) { const i32 vk = 32768 + (((v.vel - 16384) * (i32)p.vcut * 20) >> 11); fmk = ((fmk >> 5) * vk) >> 10; }
    const i32 g2r = (i32)p.mix2 * 327, g3r = three ? (i32)p.mix3 * 327 : 0, g1r = clampi(32767 - g2r - g3r, 0, 32767);
    const i32 g1 = (g1r * IN) >> 15, g2 = (g2r * IN) >> 15;
    const i32 gsub = (((sub * 327 * 3) >> 2) * IN) >> 15, gnoise = ((i32)p.noise * 200 * IN) >> 15;
    o.pw = pw; o.sub = gsub;
    switch (p.mode) {
        case MSuper: o.g1 = (12000 * IN) >> 15; o.g3 = (11000 * IN) >> 15; o.g5 = 0; o.g2 = (g2 * 3) >> 2; break;
        case MFm: o.g1 = sub ? (26000 * IN) >> 15 : IN; o.g2 = 0; o.g3 = 0; o.g5 = 0; break;
        default: o.g1 = g1; o.g2 = g2; o.g3 = (g3r * IN) >> 15; o.g5 = 0; break;
    }
    const u32 w3 = three ? (u32)p.w3 : (u32)WNone;
    const u32 w2 = (p.mode == MAnalog || p.mode == MSuper) && o.g2 ? (u32)p.w2 : (u32)WNone;

    // the level, as Dragonfly's (its preset level, the drive's drop, velocity), and BALANCE
    const i32 dgain = 256 + s.drive * 8;
    i32 lev = s.level * 30;
    const i32 dmix = s.drive >= (i32)DBLEND ? 16384 : s.drive * (16384 / DBLEND), dm0 = v.dm < 0 ? dmix : v.dm;
    const u32 dway = dm0 != dmix ? (u32)DBlend : dmix == 16384 ? (u32)DFull : dmix ? (u32)DBlend : (u32)DNone;
    if (dmix == 16384) lev = (lev * 3) >> 2; else if (dmix) lev -= ((lev >> 2) * dmix) >> 14;
    v.dm = dmix;
    if (p.vamp) lev = (lev * (32767 - ((((i32)p.vamp * 327) * (32767 - v.vel)) >> 15))) >> 15;
    {
        // (19 Dec 2026, John: "detect whether aa is loaded on duo, if so remove balance") a note Anchor Arp sent takes its
        // level from Anchor Arp's mixer alone (duo_gain, below): BALANCE moves only the notes it did not send
        const i32 b = (v.role & (u32)RLinked) ? 0 : clampi(values[DBalance], 0, 100) - 50;   // right: the anchor softer; left: the movement
        const i32 cut = which ? (b < 0 ? -b : 0) : (b > 0 ? b : 0);
        if (cut) lev = (lev * (32767 - cut * 655)) >> 15;          // to silence at the end
    }
    if (duo_proto() && (v.role & (u32)RLinked)) {   // (prototype) SPLIT spreads the parts' levels too: right the bass on top, left the melody
        const i32 dv = clampi(values[DSplit], 0, 100) - 50;
        if (which != (dv > 0 ? 0u : 1u)) lev = (lev * (32768 - (dv > 0 ? dv : -dv) * 240)) >> 15;   // the other part down, to -4 dB at the end
    }
    lev = (lev * duo_gain()[which]) >> 15;   // (19 Dec 2026, John) Anchor Arp's mixer level for this layer (32768: as played)
    if (kDuoTrim[v.sound] != 64) lev = (lev * (i32)kDuoTrim[v.sound]) >> 6;   // the lean voice's own trim (tests/duo_test.cpp)
    const i32 lev0 = v.lv ? v.lv : lev;
    v.lv = lev;
    const u32 ak2 = (u32)kAtk[clampi((s.aatk * 325) >> 8, 0, 127)], fk2 = (u32)kAtk[clampi(((i32)p.fatk * 325) >> 8, 0, 127)];
    const bool tight = v.released != 0;
    const i32 rk = (i32)decay_of(clampi(s.rel + (time >> 1), 0, 100));
    i32 rg = 32767 - v.rdown;
    i32 amp = v.amp, atk = v.atk;

    // resting: a note held past its decay on a preset with no sustain gives 0 until the next note, for no work
    if (amp == 0 && v.aenv == 0 && asus == 0 && p.mode != MSync && !(events & (u32)EvBegins)) {
        for (u32 k = 0; k < 2u * (u32)FRAMES; ++k) out[k] = 0;
        v.c1 = v.c2 = v.c3 = v.c4 = 0; v.last = v.lastr = 0;
        return;
    }

    i32 buf[SUB], m[DHALF];
    DuoTail t;
    t.c1 = v.c1; t.c2 = v.c2; t.c3 = v.c3; t.c4 = v.c4;
    t.dgain = dgain; t.dms = (dmix - dm0) >> 6; t.dmix = dm0;
    // the second stage's words: a mild damping (1.4), at the same corner, worked out with the first's each sixteenth
    u32 rng = v.rng;
    for (u32 sb = 0; sb < (u32)DSUBS; ++sb) {
        for (u32 twice = 0; twice < 2u; ++twice) {
            if (fa && v.fatt < 32767) v.fatt = clampi(v.fatt + (i32)fk2, 0, 32767);
            else v.fenv = (v.fenv * (i32)fk) >> 15;
            if (aa && v.aatt < 32767) v.aatt = clampi(v.aatt + (i32)ak2, 0, 32767);
            else v.aenv = (v.aenv * (i32)ak) >> 15;
            if (tight) rg = (rg * rk) >> 15;
        }
        const i32 fe = fa ? (v.fenv * v.fatt) >> 15 : v.fenv;
        i32 target = asus + (((32767 - asus) * v.aenv) >> 15);
        if (aa) target = (target * v.aatt) >> 15;
        if (tight) target = (target * rg) >> 15;
        const i32 c8 = clampi(cut8 + ((env8 * (fe >> 1)) >> 14) + wob8, 0, 142 * 256);
        const u32 ci = (u32)c8 >> 8, cf = (u32)c8 & 255u;
        const i32 g = (i32)kDuoG[ci] + ((((i32)kDuoG[ci + 1] - (i32)kDuoG[ci]) * (i32)cf) >> 8);
        duo_words(g, kq, t.a1, t.a2, t.a3);
        if (four) duo_words(g, 23000, t.b1, t.b2, t.b3);

        switch (p.mode) {
            case MSuper: super_pick(w2, buf, 0, 0, false, o); break;
            case MFm: fm_loop(buf, o, ((fmk >> 4) * (8192 + ((fe * 24575) >> 15))) >> 11); break;
            case MSync: {
                const i32 slave8 = s.sync8 + (((i32)p.det2 * 256 * fe) >> 15);
                o.s3 = shift_step(o.s1, slave8); o.i3 = inv_of(o.s3);
                sync_loop(buf, o);
                break;
            }
            default: osc_pick(p.w1, w2, w3, buf, o); break;
        }
        if (gnoise) pre_loop<false, true>(buf, 256, gnoise, rng);

        // the gain for these sixteen samples: the contour ramped to its target, the declick ramp (two of Dragonfly's
        // steps a sixteenth: 1.5 ms as there), the level, Q14
        const i32 atk1 = atk + 8192 > 32767 ? 32767 : atk + 8192;
        const i32 lvs = lev0 + (((lev - lev0) * (i32)sb) >> 2), lve = lev0 + (((lev - lev0) * (i32)(sb + 1u)) >> 2);
        i32 a0 = ((((amp * lvs) >> 15) * atk) >> 15) >> 1, a1 = ((((target * lve) >> 15) * atk1) >> 15) >> 1;
        if (s.dk != 4096) { a0 = (a0 * s.dk) >> 12; a1 = (a1 * s.dk) >> 12; }
        t.g = a0; t.dg = (a1 - a0) >> 4;
        duo_tail_pick(four, dway, buf, m + sb * (u32)SUB, t);
        amp = target; atk = atk1;
    }
    // the place in the field: Anchor Arp's PAN sends a movement note to a side (a balance law, as Dragonfly's)
    const i32 px = v.side;
    if (px == 0) duo_up_mono(m, out, v.last);
    else {
        const i32 gl = px > 0 ? 32767 - px : 32767, gr = px < 0 ? 32767 + px : 32767;
        duo_up_pan(m, out, v.last, v.lastr, gl, gr);
    }
    v.p1 = o.p1; v.p2 = o.p2; v.p3 = o.p3; v.p4 = o.p4; v.flip = o.flip; v.rng = rng;
    v.c1 = t.c1; v.c2 = t.c2; v.c3 = t.c3; v.c4 = t.c4;
    v.amp = amp; v.atk = atk; v.rdown = 32767 - rg;
}

}  // namespace df
