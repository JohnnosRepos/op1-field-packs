// Anchor Arp for the OP-1 Field: the arpeggiator itself, with nothing of the unit in it, so that the host tests build it
// as it is. Ported from the OP-XY player (opxy-machines/machines/anchorarp/player.cpp): the same anchor rhythms, movement
// shapes, modifiers and presets. What changed for the OP-1:
//   - time: the OP-1 hands a sequencer 96 pulses a quarter note (the OP-XY player had 240), so every length is in pulses;
//   - notes: a pack sequencer starts and ends notes itself (op1f_note_on / off), so the two voices are plain mono lines and
//     the OP-XY's silent "records" are gone;
//   - presets: the OP-1's knobs are endless, so a knob holds its setting; choosing a preset loads its settings and any knob
//     then changes its own (no pick-up or parking);
//   - no runtime: nothing divides by a variable with / or % (udiv / umod below), nothing is constructed at load time.
#pragma once

namespace aa {
typedef unsigned int u32;
typedef int i32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed char i8;

// Unsigned division by shift and subtract: the pack links no runtime, so the compiler's own division call is not there.
inline u32 udivmod(u32 n, u32 d, u32* rem) {
    if (d == 0) { if (rem) *rem = 0; return 0; }
    if (n < d) { if (rem) *rem = n; return 0; }
    u32 q = 0, r = 0;
    int top = 31;                                   // start at the numerator's highest byte: most numbers here are small
    if (!(n >> 16)) top = (n >> 8) ? 15 : 7;
    else if (!(n >> 24)) top = 23;
    for (int i = top; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    if (rem) *rem = r;
    return q;
}
inline u32 udiv(u32 n, u32 d) { return udivmod(n, d, 0); }
inline u32 umod(u32 n, u32 d) { u32 r; udivmod(n, d, &r); return r; }

const u32 kRates = 29, kStraight = 11, kAnchors = 64, kShapes = 40, kPct = 21, kShiftN = 33;
const u32 kHolds = 6, kSteps = 61, kLens = 11, kSwings = 6, kRTypes = 13, kJTypes = 9, kOcts = 25;
// Straight rates in pulses (96 a quarter): 1/1, 1/2, 1/4, 3/16, 1/4t, 1/8, 1/8t, 1/16, 1/16t, 1/32, 1/64.
const u16 kRatePulses[kStraight] = {384, 192, 96, 72, 64, 48, 32, 24, 16, 12, 6};
enum Hold { HoldOff, HoldAll, Latch, ChordHold, Toggle, HoldSong };   // HoldSong: off (the keys lead), and the song's chord plays while the tape plays
inline bool hold_off(u32 mode) { return mode == HoldOff || mode == HoldSong; }
const u16 kLenPct[kLens] = {10, 25, 50, 75, 90, 100, 150, 200, 300, 400, 0};   // 0: hold until the voice's next note
const u8 kSwingD[kSwings] = {8, 16, 24, 32, 40, 50};   // 54..75 %: how much longer the on-beat step, shorter the off-beat
const u8 kSwingBase[3] = {48, 24, 12};                 // the swung rates: eighths, sixteenths, thirty-seconds

// The settings, in the preset table's order, then Preset and Hold.
// After Hold, from version 11: the sound each layer plays on and which layers play (no preset sets them).
enum Field { FRate, FAnchor, FShape, FDensity, FShift, FRatchet, FJump, FHuman, FSteps, FALen, FMLen, FRType, FJType, FOcts,
             FPreset, FHold, FASound, FMSound, FSolo, FCount };
const u32 kSounds = 17;   // 0 the sound the unit is on, 1 to 8 the synth's sounds 1 to 8, 9 to 16 the drum's 1 to 8
enum Solo { SoloBoth, SoloAnchor, SoloMove, kSolos };
const u32 kFields = 14, kPresets = 47;
const u8 kFieldN[FCount] = {kRates, kAnchors, kShapes, kPct, kShiftN, kPct, kPct, kPct, kSteps, kLens, kLens, kRTypes,
                            kJTypes, kOcts, kPresets, kHolds, kSounds, kSounds, kSolos};

// Presets: choice indices for every setting but Preset and Hold (the OP-XY player's table, unchanged).
const u8 kPreset[kPresets][kFields] = {
    // rate an shp den sft rat jmp hum  stp al ml rt jt oct
    {5, 8, 0, 20, 16, 0, 0, 0,   4, 5, 3, 2, 0, 12},     // init: eighths, the root on the quarters (as before, at the rate heard)
    {7, 7, 19, 20, 16, 0, 0, 0,  12, 2, 2, 2, 0, 8},     // trance
    {7, 3, 21, 18, 16, 4, 2, 0,  28, 5, 3, 2, 0, 13},    // uplift
    {7, 7, 22, 12, 16, 0, 0, 0,  12, 4, 1, 2, 0, 7},     // pump: offbeat root, blips on some sixteenths
    {7, 14, 10, 20, 16, 0, 0, 0, 12, 3, 2, 2, 0, 7},     // rolling
    {18, 7, 9, 12, 16, 0, 0, 2, 12, 2, 2, 2, 0, 13},    // house: swung sixteenths heard
    {20, 9, 13, 10, 16, 3, 0, 3, 12, 3, 2, 2, 0, 12},    // garage
    {7, 11, 16, 8, 16, 3, 4, 0,  28, 2, 1, 3, 0, 13},    // techno: the root every three sixteenths against the bar, short stabs through the chord between
    {7, 15, 25, 10, 16, 2, 6, 0, 12, 10, 2, 2, 4, 7},    // acid
    {5, 8, 0, 10, 17, 4, 0, 0,   12, 3, 2, 9, 0, 13},    // bigrm: the root on every beat, a stab on every offbeat, a loop of 16
    {7, 2, 2, 20, 16, 0, 0, 1, 12, 5, 1, 2, 0, 13},    // pluck
    {7, 2, 19, 12, 16, 6, 0, 0, 12, 5, 2, 4, 0, 12},    // stutter
    {7, 11, 34, 6, 16, 0, 2, 0,  12, 4, 3, 2, 0, 8},     // hard
    {7, 14, 2, 20, 16, 0, 0, 0, 12, 2, 1, 2, 0, 13},     // psy
    {2, 3, 29, 20, 16, 0, 0, 4, 12, 10, 6, 2, 0, 7},    // deep: quarters (as before, at the rate heard)
    {5, 2, 22, 20, 16, 0, 0, 0, 12, 5, 3, 2, 0, 11},    // octave
    {7, 8, 0, 20, 16, 0, 0, 0,   12, 4, 3, 2, 0, 12},    // pedal
    {7, 14, 2, 6, 17, 0, 0, 0, 12, 3, 1, 2, 0, 13},    // gallop: eighth and two sixteenths on the root, short stabs up the chord in its gaps
    {5, 3, 28, 20, 16, 0, 0, 0, 12, 5, 2, 2, 0, 13},    // neon
    {7, 2, 3, 14, 16, 0, 4, 2, 12, 5, 4, 2, 0, 13},    // chime
    {7, 13, 13, 8, 16, 3, 0, 0,  12, 2, 1, 2, 0, 8},     // robot
    {7, 2, 15, 20, 16, 0, 0, 0, 12, 5, 2, 2, 0, 12},     // poly 12
    {7, 3, 2, 10, 16, 0, 0, 0, 12, 1, 2, 2, 0, 13},    // offbeat: on every offbeat eighth
    {5, 2, 31, 20, 16, 0, 0, 4, 12, 10, 6, 2, 0, 8},    // dream
    {7, 3, 30, 16, 16, 2, 0, 0, 12, 5, 3, 8, 0, 12},    // hop
    {5, 2, 22, 20, 16, 0, 0, 0, 12, 5, 2, 2, 0, 6},     // kling
    {7, 14, 34, 20, 16, 0, 0, 0, 12, 2, 1, 2, 0, 7},     // europa
    {7, 13, 13, 14, 16, 6, 0, 0, 12, 1, 0, 1, 0, 12},    // eins
    {7, 1, 0, 20, 16, 0, 6, 0,   12, 5, 1, 2, 0, 13},    // pocket
    {5, 3, 19, 20, 16, 0, 0, 4, 28, 10, 7, 2, 0, 12},   // o2
    {7, 8, 21, 20, 16, 0, 0, 0,  12, 2, 2, 2, 0, 8},     // solstic
    {19, 9, 30, 16, 16, 0, 5, 2, 12, 3, 2, 2, 4, 12},    // fields
    {7, 1, 33, 12, 16, 0, 8, 0,  12, 3, 0, 2, 0, 13},    // laser
    // classic synth: more pioneers (names only hint at the record)
    {7, 8, 22, 20, 16, 0, 0, 0,  12, 2, 2, 2, 0, 7},     // munich: the Munich disco pulse, root eighths under an octave bounce
    {7, 3, 29, 20, 16, 0, 0, 1, 28, 3, 3, 2, 0, 12},    // railway: a long hypnotic rolling sixteenth line
    {5, 3, 0, 14, 16, 0, 0, 0,   12, 1, 1, 2, 0, 12},    // catwalk: crisp staccato eighths over a quarter-note root
    {7, 1, 3, 20, 16, 0, 0, 0,   12, 5, 2, 2, 0, 13},    // dataluv: a tight up-and-down sixteenth arpeggio, an octave up
    {5, 2, 30, 20, 16, 0, 6, 0,  12, 2, 2, 2, 0, 13},    // basildn: a bright bouncy eighth riff with octave hops
    {7, 3, 22, 20, 16, 4, 0, 0,  12, 2, 2, 2, 0, 7},     // factory: driving octave sixteenths, stuttered now and then
    {13, 6, 9, 16, 16, 0, 0, 1, 12, 2, 2, 2, 0, 12},    // upstair: punchy syncopated eighths, a little swing
    // modern electronic, house and trance
    {5, 2, 39, 20, 16, 0, 0, 2, 12, 5, 6, 2, 0, 13},    // kids: cascading dream-house eighths, falling
    {5, 3, 31, 16, 16, 0, 3, 6, 12, 10, 7, 2, 2, 13},   // crystal: a slow, soft, drifting ambient wave
    {14, 2, 0, 20, 16, 0, 0, 4,  12, 6, 4, 2, 0, 12},    // rainbow: a warm, swung, nostalgic up arpeggio
    {7, 9, 30, 18, 16, 4, 4, 0, 12, 2, 2, 8, 4, 13},    // apple: a playful bouncing line with arpeggiated ratchets
    {7, 1, 21, 20, 16, 0, 0, 1,  60, 10, 3, 2, 0, 12},   // flicker: a 64-step slow build over two octaves, anchor held
    {7, 3, 22, 20, 16, 2, 2, 0, 12, 3, 2, 2, 0, 12},    // nitecity: an anthemic octave sixteenth hook
    {7, 2, 19, 20, 16, 0, 0, 1, 12, 6, 2, 2, 0, 13}};   // sadbot: bright, emotional two-octave sixteenths

// The anchor's sixteen rhythms (bit 0 the first step), simple to busy; pattern p (1..63) is rhythm (p-1)&15 with note
// sequence (p-1)>>4: the root alone, then more and more of the chord.
const u16 kAnchorRhythm[16] = {0x0001, 0x0101, 0x1111, 0x0909, 0x4949, 0x2491, 0x4444, 0x5555,
                               0x1919, 0x2929, 0x9249, 0x5151, 0x6565, 0xdddd, 0x5b5b, 0xffff};
const u8 kAnchorSeqLen[4] = {1, 4, 4, 8};
const u8 kAnchorSeq[4][8] = {{0}, {0, 0, 1, 0}, {0, 1, 2, 1}, {0, 2, 1, 3, 0, 3, 2, 1}};

struct Walk { u8 len; u8 at[12]; };
const Walk kWalksA[6] = {
    {6, {0, 2, 1, 3, 2, 4}}, {6, {4, 2, 3, 1, 2, 0}},
    {12, {0, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5}}, {12, {5, 4, 3, 4, 3, 2, 3, 2, 1, 2, 1, 0}},
    {12, {0, 1, 2, 3, 1, 2, 3, 4, 2, 3, 4, 5}}, {12, {5, 4, 3, 2, 4, 3, 2, 1, 3, 2, 1, 0}}};
const Walk kWalksB[13] = {
    {8, {0, 2, 1, 3, 2, 4, 3, 5}}, {4, {0, 2, 1, 2}}, {6, {0, 1, 2, 3, 2, 1}}, {6, {0, 3, 1, 3, 2, 3}},
    {8, {0, 1, 2, 3, 4, 3, 2, 1}}, {8, {0, 0, 1, 1, 2, 2, 3, 3}}, {8, {0, 4, 1, 5, 2, 6, 3, 7}}, {4, {0, 2, 4, 6}},
    {8, {0, 1, 0, 1, 2, 1, 2, 1}}, {8, {0, 2, 0, 2, 1, 3, 1, 3}}, {8, {0, 1, 3, 2, 4, 3, 5, 4}},
    {8, {0, 1, 2, 3, 4, 5, 6, 7}}, {8, {7, 6, 5, 4, 3, 2, 1, 0}}};
const i8 kJumps[kJTypes][4] = {{1, 1, 1, 1}, {-1, -1, -1, -1}, {2, 2, 2, 2}, {-2, -2, -2, -2}, {1, -1, 1, -1},
                               {2, -2, 2, -2}, {1, 2, 1, 2}, {-1, -2, -1, -2}, {1, -1, 2, -2}};

struct Settings { u8 v[FCount]; };

inline void preset_into(Settings& s, u32 p) {
    if (p >= kPresets) p = 0;
    for (u32 f = 0; f < kFields; ++f) s.v[f] = kPreset[p][f];
    s.v[FPreset] = static_cast<u8>(p);
}
inline void defaults(Settings& s) { preset_into(s, 0); s.v[FHold] = HoldOff; s.v[FASound] = 0; s.v[FMSound] = 0; s.v[FSolo] = SoloBoth; }
// Every value inside its range (a settings file from elsewhere, or nothing read).
inline bool valid(const Settings& s) {
    for (u32 f = 0; f < FCount; ++f) if (s.v[f] >= kFieldN[f]) return false;
    return true;
}
// Whether setting f is no longer the preset's (the page shows a *).
inline bool tweaked(const Settings& s, u32 f) { return f < kFields && s.v[f] != kPreset[s.v[FPreset] < kPresets ? s.v[FPreset] : 0][f]; }

inline u32 hash(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline u32 dice(u32 seed, u32 pos, u32 salt) { return hash(seed * 0x9e3779b9u + pos * 0x85ebca6bu + salt * 0xc2b2ae35u); }
inline u32 xorshift(u32& r) { if (!r) r = 0x2545f491u; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
inline u32 preset_seed(u32 p) { return p ? hash(0x5eed0000u + p) : 0x1234567u; }

const u8 kNone = 0xff;   // a voice that sounds nothing
enum { EvOff = 0, EvOn = 1 };
struct Ev { u8 what, pitch, velocity, role; };   // role: a note on's, for the link (aalink.h), else 0
struct Hit { u8 voice, pitch, velocity, role; u16 at, gate; };   // voice 0 anchor, 1 movement; gate 0 holds; role as Ev's
struct Down { i32 key; u8 note, pad[3]; };

// What one step is, without playing it: shared by the player and the page.
struct StepPlan {
    u8 section;    // 0 anchor, 1 movement, 2 rest
    u8 index;      // the ladder index
    u8 reps;       // hits (0 a mute)
    u8 arp;        // ratchet hits walk up the chord
    u8 jumped;     // an octave jump
    i32 pitch;     // before folding into 0..127
};

struct Engine {
    u8 chord[8]; u32 chord_n;      // the notes the arpeggio uses, low to high
    u8 bass[8]; u32 bass_n, bass_sure;   // the notes the anchor uses (bass_of), and whether they are a clear chord's
    Down down[8]; u32 down_n;      // keys held now, by key number, with the note each began as
    u8 sounding[2];                // the pitch each voice plays, kNone silent
    u16 off_at[2];                 // pulses until a voice's gate closes (0: none pending)
    u32 running, velocity;
    u32 pos, sub, len;             // the step in the loop, pulses into it, this step's length
    u32 moves;                     // movement notes since the loop began
    u32 loops;                     // passes of the loop (0..7), for the anchor's notes
    u32 seed, rng, walk;
    u32 last_anchor;
    u32 hit_n; Hit hits[8];
    u32 out_n; Ev out[24];         // notes to send, taken by the caller after each call
    u32 flags;                     // the step now, for the page: bit 0 anchor, 1 movement, 2 ratchet, 3 jump, 4 mute
    u32 played_pos;                // the step that played last
    u32 wait;                      // a new chord's first step is the caller's to play, once the whole chord is down
    u32 following;                 // the chord is the song's (follow.h), not held keys
    u32 notes;                     // notes played, for the page and the log
};

inline void zero(Engine& e) { u8* p = reinterpret_cast<u8*>(&e); for (u32 i = 0; i < sizeof e; ++i) p[i] = 0; }
inline void init(Engine& e, u32 seed) {
    zero(e);
    e.sounding[0] = e.sounding[1] = kNone;
    e.seed = seed ? seed : 0x1234567u;
}

inline i32 ladder(const u8* chord, u32 n, u32 i) {
    if (!n) return 60;
    u32 q, r;
    q = udivmod(i, n, &r);
    return static_cast<i32>(chord[r]) + 12 * static_cast<i32>(umod(q, 3u));
}
inline i32 fold(i32 p) { while (p < 0) p += 12; while (p > 127) p -= 12; return p; }
inline u32 steps_of(const Settings& s) { return 4u + s.v[FSteps]; }

// The notes the anchor plays from, low to high (15 Dec 2026, John: C F A is an F chord, the bass should be F). A major
// or minor triad, or one with a seventh, held in an inversion starts from its root, put under the chord. Anything else
// starts from its lowest note: fewer than three notes, a chord with no clear root, a sixth (C E G A, which is also Am7),
// and a chord over a bass note held more than an octave below the rest. Then the whole is moved by octaves to start in
// F2..E3, so a chord's bass is the same note however and wherever it is held. True: the chord was one with a clear root.
inline bool bass_of(const u8* chord, u32 n, u8* out) {
    for (u32 i = 0; i < n; ++i) out[i] = chord[i];
    if (!n) return false;
    bool sure = n >= 3 && chord[1] - chord[0] > 12;
    if (n >= 3 && !sure) {
        u32 mask = 0;
        for (u32 i = 0; i < n; ++i) mask |= 1u << umod(chord[i], 12u);
        for (u32 k = 0; k < n; ++k) {
            const u32 r = umod(chord[k], 12u), rot = ((mask >> r) | (mask << (12u - r))) & 0xfffu;
            if (rot != 0x091u && rot != 0x089u && rot != 0x491u && rot != 0x891u && rot != 0x489u) continue;
            sure = true;
            if (!k || (rot == 0x489u && umod(chord[0], 12u) == umod(r + 3u, 12u))) break;
            for (u32 i = 0; i < n; ++i) {
                u8 p = i < k ? chord[i] : static_cast<u8>(chord[i] >= 12 ? chord[i] - 12 : chord[i]);
                u32 j = i;
                while (j > 0 && out[j - 1] > p) { out[j] = out[j - 1]; --j; }
                out[j] = p;
            }
            break;
        }
    }
    i32 by = 0;
    while (out[0] + by > 52) by -= 12;
    while (out[0] + by < 41) by += 12;
    for (u32 i = 0; i < n; ++i) { const i32 p = out[i] + by; out[i] = static_cast<u8>(p < 0 ? 0 : p > 127 ? 127 : p); }
    return sure;
}

// (15 Dec 2026, John: the bass is the chord's root. Every pattern as made keeps to the first of the sequences below,
// the root alone; Anchor Arp's walked the chord's other notes in some.)
inline u32 anchor_at(u32 pattern, u32 pos, u32 loop) {
    if (!pattern) return 0;
    const u32 r = kAnchorRhythm[(pattern - 1) & 15u], level = (pattern - 1) >> 4, at = pos & 15u;
    if (!(r >> at & 1u)) return 0;
    u32 k = 0, hits = 0;
    for (u32 i = 0; i < at; ++i) k += r >> i & 1u;
    for (u32 i = 0; i < 16; ++i) hits += r >> i & 1u;
    k += (loop & 7u) * hits;
    return 1u + kAnchorSeq[level][umod(k, kAnchorSeqLen[level])];
}
inline bool moves_at(const Settings& s, u32 pos, u32 steps) {
    const u32 density = s.v[FDensity] * 5u;
    if (!density) return false;
    const u32 q = umod(pos + 16u + 4u * steps - s.v[FShift], steps);
    const u32 rank = ((q & 1u) ? 50u : 0u) + umod(hash(q + 0x51edu), 50u);
    return rank < density;
}
inline u32 shape_index(u32 shape, u32 k, u32 n, u32& rng, u32& walk) {
    if (n == 0) return 0;
    const u32 two = 2 * n;
    if (shape >= 13 && shape <= 18) { const Walk& w = kWalksA[shape - 13]; return w.at[umod(k, w.len)]; }
    if (shape >= 27 && shape < kShapes) { const Walk& w = kWalksB[shape - 27]; return w.at[umod(k, w.len)]; }
    switch (shape) {
    case 0: return umod(k, n);
    case 1: return n - 1 - umod(k, n);
    case 2: { if (n < 2) return 0; const u32 p = two - 2, i = umod(k, p); return i < n ? i : p - i; }
    case 3: { const u32 i = umod(k, two); return i < n ? i : two - 1 - i; }
    case 4: { if (n < 2) return 0; const u32 p = two - 2, i = umod(k, p); return i < n ? n - 1 - i : i - n + 1; }
    case 5: { const u32 i = umod(k, two); return i < n ? n - 1 - i : i - n; }
    case 6: { const u32 i = umod(k, n); return (i & 1u) ? n - 1 - i / 2 : i / 2; }
    case 7: { const u32 i = umod(k, n), m = (n - 1) / 2;
              return (i & 1u) ? (m + 1 + i / 2 < n ? m + 1 + i / 2 : n - 1) : (i / 2 <= m ? m - i / 2 : 0); }
    case 8: { if (n < 2) return 0; const u32 p = two - 2, i = umod(k, p), j = i < n ? i : p - i;
              return (j & 1u) ? n - 1 - j / 2 : j / 2; }
    case 9: { if (n < 2) return 0; const u32 i = umod(k, two - 2); return (i & 1u) ? n - 1 : i / 2; }
    case 10: { if (n < 2) return 0; const u32 i = umod(k, two - 2); return (i & 1u) ? 1 + i / 2 : 0; }
    case 11: { if (n < 2) return 0; const u32 i = umod(k, two - 2); return (i & 1u) ? n - 1 : n - 2 - i / 2; }
    case 12: { if (n < 2) return 0; const u32 i = umod(k, two - 2); return (i & 1u) ? n - 1 - i / 2 : 0; }
    case 19: return umod(k, two);
    case 20: return two - 1 - umod(k, two);
    case 21: { if (two < 2) return 0; const u32 p = 2 * two - 2, i = umod(k, p); return i < two ? i : p - i; }
    case 22: { const u32 i = umod(k, two); return (i & 1u) ? i / 2 + n : i / 2; }
    case 23: { const u32 i = umod(k, two); return (i & 1u) ? n - 1 - i / 2 : two - 1 - i / 2; }
    case 24: return umod(xorshift(rng), n);
    case 25:
        if (k == 0) walk = 0;
        else if (xorshift(rng) & 1u) walk = walk + 1 < two ? walk + 1 : walk - 1;
        else walk = walk ? walk - 1 : 1;
        return walk < two ? walk : 0;
    case 26: return umod(xorshift(rng), two);
    }
    return umod(k, n);
}
inline u32 gate_of(u32 len_choice, u32 len) {
    const u32 p = kLenPct[len_choice];
    if (!p) return 0;
    const u32 g = udiv(len * p, 100u);
    return g < 1 ? 1 : g;
}
inline u32 step_length(const Settings& s, u32 pos) {
    const u32 r = s.v[FRate];
    if (r < kStraight) return kRatePulses[r];
    u32 swing;
    const u32 group = udivmod(r - kStraight, kSwings, &swing);
    const u32 base = kSwingBase[group], delta = udiv(base * kSwingD[swing] + 50u, 100u);
    return (pos & 1u) ? base - delta : base + delta;
}
inline u32 ratchet_reps(u32 kind, u32 coin) {
    switch (kind) {
    case 0: return 0;
    case 1: return coin ? 2 : 0;
    case 2: return 2;
    case 3: return coin ? 3 : 2;
    case 4: return 3;
    case 5: return coin ? 4 : 3;
    default: return 4;
    }
}

// What step pos holds for this chord and seed. `moves` is the movement's count so far (it moves on when the step moves).
inline StepPlan plan_step(const u8* chord, u32 n, const u8* bass, u32 bn, u32 seed, u32 loops, const Settings& s, u32 pos, u32& moves, u32& rng,
                          u32& walk, u32 last_anchor, bool two_voices) {
    StepPlan p = {2, 0, 1, 0, 0, 0};
    if (!n) return p;
    const u32 steps = steps_of(s), oct = s.v[FOcts];
    u32 m5;
    const u32 a5 = udivmod(oct, 5u, &m5);
    const i32 a_oct = static_cast<i32>(a5) - 2, m_oct = static_cast<i32>(m5) - 2;
    const u32 a = anchor_at(s.v[FAnchor], pos, loops);
    if (a) {
        p.section = 0; p.index = static_cast<u8>(a - 1);
        p.pitch = ladder(bass, bn, p.index) + 12 * a_oct;
    } else if (moves_at(s, pos, steps)) {
        p.section = 1;
        p.index = static_cast<u8>(shape_index(s.v[FShape], moves++, n, rng, walk));
        p.pitch = ladder(chord, n, p.index) + 12 * m_oct;
        if (m_oct == 0 && static_cast<u32>(fold(p.pitch)) == last_anchor && two_voices) p.pitch += 12;
    } else {
        return p;
    }
    const u32 ramount = s.v[FRatchet] * 5u;
    if (ramount && umod(dice(seed, pos, 1), 100u) < ramount) {
        const u32 t = s.v[FRType];
        p.arp = t >= 7 ? 1 : 0;
        p.reps = static_cast<u8>(ratchet_reps(t >= 7 ? t - 6 : t, dice(seed, pos, 4) & 1u));
    }
    // Oct Jump on any step played, as Anchor Arp 16 (it was only on a ratcheted one, so SPICE's jumps waited on ratchets)
    const u32 jamount = s.v[FJump] * 5u;
    if (jamount && umod(dice(seed, pos, 2), 100u) < jamount) {
        p.pitch += 12 * kJumps[s.v[FJType]][dice(seed, pos, 3) & 3u];
        p.jumped = 1;
    }
    return p;
}

inline void put(Engine& e, u32 what, u32 pitch, u32 velocity, u32 role = 0) {
    if (e.out_n >= 24) return;
    Ev& v = e.out[e.out_n++];
    v.what = static_cast<u8>(what); v.pitch = static_cast<u8>(pitch); v.velocity = static_cast<u8>(velocity); v.role = static_cast<u8>(role);
}
inline void voice_off(Engine& e, u32 v) {
    if (e.sounding[v] != kNone) put(e, EvOff, e.sounding[v], 0);
    e.sounding[v] = kNone;
    e.off_at[v] = 0;
}
// A voice is a mono line: its own note ends first, and the other voice lets go of the same pitch (the base refuses a
// note on for a pitch the pack already sounds).
inline void voice_on(Engine& e, u32 v, u32 pitch, u32 velocity, u32 gate, u32 role = 0) {
    voice_off(e, v);
    if (e.sounding[1 - v] == pitch) voice_off(e, 1 - v);
    put(e, EvOn, pitch, velocity, role);
    e.sounding[v] = static_cast<u8>(pitch);
    e.off_at[v] = static_cast<u16>(gate > 65535u ? 65535u : gate);
}
// The movement takes the second voice when the chord has two notes or more, so an anchor note rings on under it.
inline u32 voice_of(const Engine& e, u32 section) { return section == 1 && e.chord_n >= 2 ? 1u : 0u; }

inline void build_step(Engine& e, const Settings& s) {
    e.hit_n = 0;
    e.flags = 0;
    if (!e.chord_n) return;
    const u32 len = e.len;
    const StepPlan p = plan_step(e.chord, e.chord_n, e.bass, e.bass_n, e.seed, e.loops, s, e.pos, e.moves, e.rng, e.walk, e.last_anchor,
                                 e.chord_n >= 2);
    if (p.section == 2) return;
    if (p.section == 0) e.last_anchor = static_cast<u32>(fold(p.pitch));
    e.flags |= p.section ? 2u : 1u;
    if (p.reps == 0) { e.flags |= 16u; return; }
    if (p.reps > 1) e.flags |= 4u;
    if (p.jumped) e.flags |= 8u;
    const u32 human = s.v[FHuman] * 5u;
    i32 vel = static_cast<i32>(e.velocity);
    if (p.section == 1) vel = (vel * 7) >> 3;
    u32 late = 0;
    if (human) {
        const u32 r = xorshift(e.rng);
        const i32 wobble = static_cast<i32>(r & 63u) - 32;
        const u32 mag = udiv(static_cast<u32>(wobble < 0 ? -wobble : wobble) * human, 100u);
        vel += wobble < 0 ? -static_cast<i32>(mag) : static_cast<i32>(mag);
        late = udiv(umod(r >> 8, (len >> 2) + 1u) * human, 100u);
    }
    if (vel < 1) vel = 1;
    if (vel > 127) vel = 127;
    const u32 part = udiv(len, p.reps);
    const u32 gate = gate_of(s.v[p.section ? FMLen : FALen], p.reps > 1 ? part : len);
    const u8* from = p.section ? e.chord : e.bass;
    const u32 from_n = p.section ? e.chord_n : e.bass_n;
    const i32 base = ladder(from, from_n, p.index);
    for (u32 j = 0; j < p.reps && e.hit_n < 8; ++j) {
        Hit& h = e.hits[e.hit_n++];
        i32 pitch = p.pitch;
        if (p.arp && j) pitch = ladder(from, from_n, p.index + j) + (p.pitch - base);
        h.voice = p.section;
        // the note's role for the link (aalink.h): Anchor Arp's, movement or anchor, a ratchet's repeat, a ratcheted step, a jump
        h.role = static_cast<u8>(1u | (p.section ? 2u : 0u) | (j ? 4u : 0u) | (p.reps > 1 ? 8u : 0u) | (p.jumped ? 16u : 0u));
        h.pitch = static_cast<u8>(fold(pitch));
        const i32 soft = (vel * 13) >> 4;
        h.velocity = static_cast<u8>(j ? (soft < 1 ? 1 : soft) : vel);
        h.at = static_cast<u16>(j * part + (j ? 0 : late));
        u32 g = gate;
        const u32 nine = udiv(part * 9u, 10u), most = nine < 1 ? 1 : nine;
        if (p.reps > 1 && (g == 0 || g > most)) g = most;
        h.gate = static_cast<u16>(g > 65535u ? 65535u : g);
    }
}

// Everything stops: both voices end, the chord empties. The keys still held stay known, so their ups find them.
inline void stop(Engine& e) {
    voice_off(e, 0); voice_off(e, 1);
    e.chord_n = 0; e.running = 0; e.hit_n = 0; e.flags = 0; e.following = 0;
}
// As stop, sending nothing: the base ends the pack's notes itself after a sequencer's stop.
inline void forget(Engine& e) {
    e.sounding[0] = e.sounding[1] = kNone; e.off_at[0] = e.off_at[1] = 0;
    e.chord_n = 0; e.down_n = 0; e.running = 0; e.hit_n = 0; e.flags = 0; e.following = 0;
}

inline void start_loop(Engine& e, const Settings& s) {
    e.pos = 0; e.sub = 0; e.moves = 0; e.walk = 0; e.loops = 0;
    e.len = step_length(s, 0);
    e.running = 1;
}

// One pulse.
inline void tick(Engine& e, const Settings& s) {
    if (e.running && hold_off(s.v[FHold]) && e.down_n == 0 && !e.following) stop(e);   // hold off: no key held, nothing plays
    if (!e.running || !e.chord_n) return;
    for (u32 v = 0; v < 2; ++v)
        if (e.off_at[v] && --e.off_at[v] == 0) voice_off(e, v);
    if (e.sub == 0) { build_step(e, s); e.played_pos = e.pos; }
    for (u32 i = 0; i < e.hit_n; ++i) {
        const Hit& h = e.hits[i];
        if (h.at != e.sub) continue;
        voice_on(e, voice_of(e, h.voice), h.pitch, h.velocity, h.gate, h.role);
        ++e.notes;
    }
    if (++e.sub >= e.len) {
        e.sub = 0;
        const u32 steps = steps_of(s);
        e.pos = e.pos + 1 >= steps ? 0 : e.pos + 1;
        if (e.pos == 0) { e.moves = 0; e.walk = 0; e.loops = (e.loops + 1u) & 7u; }
        e.len = step_length(s, e.pos);
    }
}

inline bool in(const u8* list, u32 n, u32 note) { for (u32 i = 0; i < n; ++i) if (list[i] == note) return true; return false; }
inline void insert(u8* list, u32& n, u32 note) {
    if (n >= 8 || in(list, n, note)) return;
    u32 i = n++;
    while (i > 0 && list[i - 1] > note) { list[i] = list[i - 1]; --i; }
    list[i] = static_cast<u8>(note);
}
inline void erase(u8* list, u32& n, u32 note) {
    u32 j = 0;
    for (u32 i = 0; i < n; ++i) if (list[i] != note) list[j++] = list[i];
    n = j;
}

// The chord changed: the anchor's notes with it. A chord with a clear root always takes over. One without does only
// from nothing or from another without: fingers lifting, or landing before the last chord's are up, leave the bass be.
// A bass note already sounding moves at once if the last finger down changed it (a chord rolled slower than the wait).
inline bool in(const u8* list, u32 n, u32 note);
inline void insert(u8* list, u32& n, u32 note);
inline void rebass(Engine& e, bool fresh, bool down) {
    if (!e.chord_n) return;
    u8 b[8];
    const bool sure = bass_of(e.chord, e.chord_n, b);
    if (!fresh && e.bass_n && !sure && (e.bass_sure || !down)) return;
    const i32 by = e.bass_n ? static_cast<i32>(b[0]) - e.bass[0] : 0;
    for (u32 i = 0; i < e.chord_n; ++i) e.bass[i] = b[i];
    e.bass_n = e.chord_n; e.bass_sure = sure;
    if (!fresh && down && by && e.running && !e.wait && (e.flags & 1u) && e.sounding[0] != kNone && e.off_at[0]) {
        voice_on(e, 0, static_cast<u32>(fold(e.sounding[0] + by)), e.velocity, e.off_at[0], 1u);
        e.last_anchor = e.sounding[0];
    }
}

// A key held turns out to be another note (its pitch was read while the unit still glided to it): the chord and the
// anchor's notes are made again from the keys held.
inline void rekey(Engine& e, i32 key, u32 note) {
    bool found = false, changed = false;
    for (u32 i = 0; i < e.down_n; ++i) if (e.down[i].key == key) {
        found = true; changed = e.down[i].note != note; e.down[i].note = static_cast<u8>(note);
    }
    if (!found || !changed || !e.chord_n) return;
    e.chord_n = 0;
    for (u32 i = 0; i < e.down_n; ++i) insert(e.chord, e.chord_n, e.down[i].note);
    rebass(e, e.wait != 0, true);
}

inline void press(Engine& e, const Settings& s, i32 key, u32 note, u32 velocity) {
    const u32 mode = s.v[FHold];
    if (e.following) { e.following = 0; e.chord_n = 0; voice_off(e, 0); voice_off(e, 1); e.running = 0; }   // a key: the song's chord lets go, the player's leads
    const bool was_empty = e.chord_n == 0, none_down = e.down_n == 0;
    bool restart = false;
    u32 at = e.down_n;
    for (u32 i = 0; i < e.down_n; ++i) if (e.down[i].key == key) at = i;
    if (at == e.down_n && e.down_n < 8) ++e.down_n;
    if (at < e.down_n) { e.down[at].key = key; e.down[at].note = static_cast<u8>(note); }
    if (mode == Toggle && in(e.chord, e.chord_n, note)) {
        erase(e.chord, e.chord_n, note);
        if (!e.chord_n) stop(e);
        rebass(e, false, false);
        return;
    }
    if (mode == Latch && none_down && !was_empty) { e.chord_n = 0; restart = true; }
    insert(e.chord, e.chord_n, note);
    rebass(e, was_empty || restart || !e.running, true);
    if (was_empty || restart || !e.running) {
        e.velocity = velocity ? velocity : 100;
        if (was_empty || !e.running) { voice_off(e, 0); voice_off(e, 1); }
        start_loop(e, s);
        if (!e.wait) tick(e, s);   // the first step plays at once
    }
}

// A key let go: found by its key number, or else by its note (should the unit number an up differently from its down).
// Answers false when no held key matched.
inline bool release(Engine& e, const Settings& s, i32 key, u32 note_up) {
    u32 at = e.down_n;
    for (u32 i = 0; i < e.down_n; ++i) if (e.down[i].key == key) at = i;
    if (at == e.down_n) for (u32 i = 0; i < e.down_n; ++i) if (e.down[i].note == note_up) at = i;
    if (at == e.down_n) {
        // Nothing matched. With hold off and no key known to be held, nothing should play.
        if (hold_off(s.v[FHold]) && e.down_n == 0 && e.running && !e.following) stop(e);
        return false;
    }
    const u32 note = e.down[at].note;
    for (u32 i = at + 1; i < e.down_n; ++i) e.down[i - 1] = e.down[i];
    --e.down_n;
    const u32 mode = s.v[FHold];
    if (hold_off(mode)) {
        bool still = false;   // another key still holds the same note
        for (u32 i = 0; i < e.down_n; ++i) still = still || e.down[i].note == note;
        if (!still) erase(e.chord, e.chord_n, note);
    } else if (mode == ChordHold && e.down_n == 0) {
        e.chord_n = 0;
    }
    if (!e.chord_n && e.running) stop(e);
    rebass(e, false, false);
    return true;
}

// The octave keys moved: the chord and the keys held move with them (their ups still find them by key).
inline void octave(Engine& e, i32 steps) {
    const i32 by = 12 * steps;
    for (u32 i = 0; i < e.chord_n; ++i) { const i32 p = static_cast<i32>(e.chord[i]) + by; if (p < 0 || p > 127) return; }
    for (u32 i = 0; i < e.down_n; ++i) { const i32 p = static_cast<i32>(e.down[i].note) + by; if (p < 0 || p > 127) return; }
    for (u32 i = 0; i < e.chord_n; ++i) e.chord[i] = static_cast<u8>(static_cast<i32>(e.chord[i]) + by);
    rebass(e, true, false);
    for (u32 i = 0; i < e.down_n; ++i) e.down[i].note = static_cast<u8>(static_cast<i32>(e.down[i].note) + by);
}
}  // namespace aa
