// Anchor Arp's journey (15 Dec 2026, John: "a set number of bars loop that progresses on its own through various
// stages, chord change, notes held, key etc. so you set it up and over 2 to 16 bars it creates a changing arp as the
// basis for a song").
//
// A loop of 2 to 16 bars made from four choices: the key, the bars, a style (a chord progression, major or minor, and
// one of Guitar Player's chord sets for the voicings) and how far it travels (EVOLVE, until version 16 JOURNEY: five
// stages, kept as 0..100). For each bar it gives
// the chord the arpeggio plays and how the bar's settings move:
//   - the chord: the progression's degree for the bar, voiced from the key's scale by the style's chord set;
//   - the notes held: early in the loop the chord is open (root and fifth), then the triad, then the whole chord and
//     its octave (from the stage open, 25);
//   - the energy: density, ratchets and jumps build toward the last bar and drop at the loop's top (build, 50);
//   - the key: up a tone from the halfway bar, back at the top (lift, 75; until version 16 only in loops of 8 bars);
//   - a turnaround: the last bar's chord the progression's own way home (home, 90; until 16 in loops of 4 bars).
// The journey of a Settings: its key, bars, style and amount fields (arp.h).
// Pure functions, no unit code, so the host tests build them as they are. Integer arithmetic only (no runtime: nothing
// divides but by powers of two or by aa::udiv, no 64-bit type).
#pragma once
#include "arp.h"

namespace aa {

enum { JBarsMin = 2, JBarsMax = 16, JKeys = 12, JPulsesBar = 384 };

// Voicings, as Guitar Player's chord sets name them: 0 plain, 1 seventh, 2 ninth, 3 sus2, 4 sus4, 5 add9, 6 sixth,
// 7 power, 8 7sus4, 9 6/9, 10 eleventh.
enum Voicing { VPlain, VSeventh, VNinth, VSus2, VSus4, VAdd9, VSixth, VPower, V7Sus4, V69, VEleventh, VCount };
const char* const kVoicingTag[VCount] = {"", "7", "9", "sus2", "sus4", "add9", "6", "5", "7sus4", "6/9", "11"};

// A style: four degrees of the scale (0 the tonic), the turnaround's degree for the loop's last bar, major or minor,
// and the voicing each degree gets (as Guitar Player's chord sets: index = the degree).
struct Style { const char* name; u8 deg[4]; u8 home; u8 minor; u8 voice[7]; };
const u32 kStyles = kJStyles;
const Style kStyle[kStyles] = {
    {"pop",       {0, 4, 5, 3}, 4, 0, {0, 0, 0, 0, 0, 0, 7}},   // I V vi IV, plain
    {"anthem",    {5, 3, 0, 4}, 4, 0, {5, 1, 0, 5, 4, 1, 7}},   // vi IV I V, Guitar Player's pop set
    {"dreamy",    {0, 2, 5, 3}, 4, 0, {5, 3, 1, 5, 3, 1, 1}},   // I iii vi IV, its dreamy set
    {"synth",     {0, 5, 2, 6}, 6, 1, {4, 5, 4, 5, 4, 0, 7}},   // i VI III VII (minor), its synth set
    {"trance",    {0, 5, 6, 4}, 4, 1, {0, 0, 0, 0, 4, 0, 0}},   // i VI VII v, sus4 on the fifth
    {"dark",      {0, 3, 5, 4}, 4, 1, {7, 0, 0, 0, 0, 0, 7}},   // i iv VI v, power chords on the tonic
    {"epic",      {0, 6, 5, 6}, 4, 1, {3, 5, 0, 3, 4, 0, 3}},   // i VII VI VII, its worship set
    {"house",     {1, 4, 0, 5}, 4, 0, {2, 2, 1, 1, 10, 2, 2}},  // ii V I vi, (V2.0) ninths and an eleventh on V: apart from lofi
    {"neo soul",  {1, 4, 0, 3}, 4, 0, {2, 1, 1, 2, 2, 10, 1}},  // ii V I IV, its neosoul set
    {"indie",     {0, 3, 5, 4}, 4, 0, {5, 3, 4, 5, 4, 5, 7}},   // I IV vi V, its indie set
    {"lofi",      {3, 2, 1, 0}, 4, 0, {1, 1, 1, 1, 2, 1, 1}},   // IV iii ii I, sevenths
    {"drone",     {0, 0, 3, 0}, 4, 0, {9, 1, 10, 9, 8, 10, 1}},  // I I IV I, its sixth-nine set
    {"blues",     {0, 3, 0, 4}, 4, 0, {6, 1, 1, 6, 1, 1, 1}},   // (V2.0) I IV I V, sixths and a seventh on V
    {"gospel",    {3, 2, 5, 1}, 4, 0, {5, 1, 1, 5, 8, 1, 1}}    // (V2.0) IV iii vi ii, 7sus4 on V to turn round
};

const u8 kMajor[7] = {0, 2, 4, 5, 7, 9, 11};
const u8 kMinor[7] = {0, 2, 3, 5, 7, 8, 10};
const char* const kKeyName[JKeys] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
// (version 17) the same with flats, for the keys written with flats: a chord's root and the key's own name in them
const char* const kKeyFlat[JKeys] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
// Whether a key is written with flats: F, Bb, Eb, Ab and Db major; D, G, C, F, Bb and Eb minor. key 0..11 (C..B).
inline bool key_flats(u32 key, bool minor) {
    const u32 k = umod(key, 12u);
    return minor ? (k == 0u || k == 2u || k == 3u || k == 5u || k == 7u || k == 10u)
                 : (k == 1u || k == 3u || k == 5u || k == 8u || k == 10u);
}
// A key's name as written: Db, Eb, Ab and Bb major (not C#, D#...), Eb and Bb minor; the rest with sharps (F#, C#m, G#m).
inline const char* key_name(u32 key, bool minor) {
    const u32 k = umod(key, 12u);
    return key_flats(k, minor) ? kKeyFlat[k] : kKeyName[k];
}

// (version 17) EVOLVE, the knob that was JOURNEY: five stages, each adding to the one before. Kept as the amount
// (0..100 in fives, FJAmount as before, so settings saved by version 16 keep their meaning); the knob steps from stage
// to stage. A saved amount between two stages shows and plays as the lower one.
enum { JStages = 5 };
const char* const kStageName[JStages] = {"off", "open", "build", "lift", "home"};
const u8 kStageAmount[JStages] = {0, 5, 10, 15, 20};   // FJAmount: 0, 25, 50, 75 and 100
inline u32 stage_of(u32 v) { u32 st = 0; for (u32 i = 1; i < (u32)JStages; ++i) if (v >= kStageAmount[i]) st = i; return st; }

struct Journey { u32 key, bars, style, amount, chord, prog, roll, change, minor; };   // (31) minor: the key's, 0 or 1   // (28) change: JChange   // (25) prog: 0 the style's own, 1..16 kProg; roll: 0, or the chords dice's   // key 0..11 (C..B), bars 2..16, style, amount 0..100, chord: bars a chord as 0 1, 1 2, 2 4

// What one bar plays.
struct JBar {
    u8 notes[8]; u32 n;        // the chord for the arpeggio, low to high
    u32 root;                  // its root (0..11), for the name
    u32 minor_third;           // its third is minor (for the name)
    u32 major_seventh, flat_fifth;   // its seventh a major one, its fifth diminished (for the name)
    u32 voicing;               // Voicing
    u32 flats;                 // its root is written with a flat (the bar's key is one written with flats)
    u32 home;                  // (version 18) the bar is the turnaround home (EVOLVE's last stage), for the page's foot
    i32 lift;                  // semitones the key is lifted in this bar
    u32 energy;                // 0..100: how far the bar's settings build
    u32 held;                  // 0 open (root and fifth), 1 triad, 2 the whole chord, 3 and its octave
};

// (version 25, John) progressions to pick from, as degrees of the style's scale (0 the tonic), and the chords dice.
// In a minor style a degree whose chord would be diminished (the second) takes the fourth's; in a major one the
// seventh's takes the fifth's, so every chord is major or minor.
const u32 kProgs = 16;
const u8 kProg[kProgs][4] = {
    {0, 4, 5, 3}, {5, 3, 0, 4}, {0, 5, 3, 4}, {0, 3, 4, 3}, {0, 3, 5, 4}, {1, 4, 0, 5}, {0, 2, 3, 4}, {0, 4, 3, 4},
    {5, 4, 3, 4}, {0, 1, 3, 4}, {3, 0, 4, 5}, {0, 5, 1, 4}, {0, 3, 0, 4}, {3, 4, 5, 5}, {0, 2, 5, 3}, {5, 2, 3, 0}};
inline u32 jfix(u32 d, bool minor) { return (!minor && d == 6u) ? 4u : (minor && d == 1u) ? 3u : d; }
// A roll's progression: starts on the tonic (or, one roll in four, the sixth), no chord twice in a row, the last one
// leading home (the fifth, the fourth, or in minor the seventh).
inline void roll_degrees(u32 roll, bool minor, u8* out) {
    static const u8 kPoolMaj[5] = {1, 2, 3, 4, 5}, kPoolMin[5] = {2, 3, 4, 5, 6};
    const u8* pool = minor ? kPoolMin : kPoolMaj;
    out[0] = (dice(roll, 0, 7) & 3u) == 0u ? 5u : 0u;
    for (u32 i = 1; i < 4u; ++i) {
        u32 d = out[i - 1];
        for (u32 t = 0; t < 8u && (d == out[i - 1] || (i == 3u && d == out[0])); ++t) {
            const u32 h = dice(roll, i * 8u + t, 9);
            if (i == 3u && (h & 3u) != 0u) { const u32 c = (h >> 2) & 1u; d = c ? 4u : (minor ? 6u : 3u); }
            else { u32 r; udivmod(h >> 4, 5u, &r); d = pool[r]; }
        }
        out[i] = (u8)d;
    }
}
inline u32 jbars(u32 b) { return b < (u32)JBarsMin ? (u32)JBarsMin : b > (u32)JBarsMax ? (u32)JBarsMax : b; }
inline const Style& jstyle(u32 s) { return kStyle[s < kStyles ? s : 0]; }
// (30, John) A chord held on the AUTOMAGIC page, the tape stopped, sets the key: its root, and whether it is minor.
// The notes' pitch classes as a 12-bit set; a root whose major (4, 7) or minor (3, 7) triad is all in the set, the
// lowest note's first; else the lowest note, as it is (major unless its minor third alone is there). Answers the
// root, minor in bit 8.
inline u32 chord_key(const u8* notes, u32 n) {
    if (!n) return 0;
    u32 set = 0, low = notes[0];
    for (u32 i = 0; i < n; ++i) { set |= 1u << umod(notes[i], 12u); if (notes[i] < low) low = notes[i]; }
    const u32 lr = umod(low, 12u);
    auto has = [&](u32 r, u32 iv) { return (set >> umod(r + iv, 12u)) & 1u; };
    for (u32 t = 0; t < 13u; ++t) {   // the lowest note first, then the rest upwards
        const u32 r = t == 0u ? lr : t - 1u;
        if (t && r == lr) continue;
        if (!((set >> r) & 1u)) continue;
        if (has(r, 4u) && has(r, 7u)) return r;
        if (has(r, 3u) && has(r, 7u)) return r | 0x100u;
    }
    return lr | ((has(lr, 3u) && !has(lr, 4u)) ? 0x100u : 0u);
}

// The scale's note (semitones from the key) `steps` degrees above degree d, in octaves above as it climbs.
inline i32 scale_at(const u8* scale, u32 d, u32 steps) {
    const u32 k = d + steps;
    u32 r;
    const u32 oct = udivmod(k, 7u, &r);
    return (i32)scale[r] + 12 * (i32)oct;
}

// (version 25) the loop's four degrees: the chords dice's roll, else the progression picked, else the style's own
inline void journey_degrees(const Journey& j, u8* out) {
    const Style& st = jstyle(j.style);
    const bool minor = j.minor != 0;   // (31) the key's, not the style's
    if (j.roll) { roll_degrees(j.roll, minor, out); return; }
    for (u32 i = 0; i < 4u; ++i) out[i] = (u8)jfix(j.prog && j.prog <= kProgs ? kProg[j.prog - 1u][i] : st.deg[i], minor);
}
// A degree as a roman numeral, upper case for a major chord, lower for a minor one (the scale's own triad).
inline const char* degree_numeral(u32 d, bool minor) {
    static const char* const kMaj[7] = {"I", "ii", "iii", "IV", "V", "vi", "vii"};
    static const char* const kMin[7] = {"i", "ii", "III", "iv", "v", "VI", "VII"};
    return (minor ? kMin : kMaj)[d < 7u ? d : 0u];
}
// The bar's place in the loop, as a share 0..256 (the first bar 0, the last 256).
inline u32 jshare(u32 bar, u32 bars) { return bars > 1u ? udiv(bar * 256u, bars - 1u) : 0u; }

// (28) The bar whose chord sounds at pulse p of bar (0..JPulsesBar-1): a push takes the next bar's chord in the last
// eighth; else the bar's own. journey_bar's late says the split's second half.
// (V2.0) bar_len: the bar's pulses (meter_bar in arp.h), 384 in 4/4; a push is an eighth (48 pulses) early in any meter.
inline u32 journey_chord_bar(const Journey& j, u32 bar, u32 p, u32 bar_len = JPulsesBar) { return j.change == JChangePush && p >= bar_len - 48u ? bar + 1u : bar; }
inline bool journey_late(const Journey& j, u32 bar, u32 p, u32 bar_len = JPulsesBar) { return j.change == JChangeSplit && umod(bar, jbars(j.bars)) == jbars(j.bars) - 1u && p >= (bar_len >> 1); }
inline void journey_bar(const Journey& j, u32 bar, JBar& out, bool late = false) {
    const u32 bars = jbars(j.bars), amount = j.amount > 100u ? 100u : j.amount;
    bar = umod(bar, bars);
    const Style& st = jstyle(j.style);
    const u8* scale = j.minor ? kMinor : kMajor;   // (31) the key's mode
    const u32 share = jshare(bar, bars);

    // the chord: a degree a bar, the progression round and round; the last bar's the way home when the journey goes far
    // (version 17: PACE, each chord 1, 2 or 4 bars, at most half the loop, so a loop always has two chords or more)
    u32 per = j.chord > 2u ? 2u : j.chord;
    while (per && (2u << per) > bars) --per;
    u8 degs[4];
    journey_degrees(j, degs);
    u32 deg = degs[(bar >> per) & 3u];   // each chord held 1, 2 or 4 bars
    // (until version 16 home and lift waited for loops of 4 and 8 bars: now every stage does something from 2 bars)
    const bool home = amount >= 90u && bar == bars - 1u;
    if (home) deg = jfix(st.home, j.minor != 0);
    if (late) deg = deg == 4u ? 3u : 4u;   // (28) the split's second half: the fifth chord, leading home (the fourth, if on it)
    out.home = home ? 1u : 0u;
    const u32 v = st.voice[deg];

    // the key: lifted a tone from the halfway bar (not on the turnaround: the way home is in the loop's own key)
    out.lift = (amount >= 75u && bar >= (bars >> 1) && !home) ? 2 : 0;

    // the notes held: open, triad, whole, with its octave; the journey opens them up over the loop
    u32 held = 2u;
    if (amount >= 25u) held = share < 64u ? 0u : share < 128u ? 1u : share < 224u ? 2u : 3u;
    out.held = held;
    out.energy = amount >= 50u ? (share * 100u) >> 8 : 50u;
    out.voicing = v;

    // the chord's notes, above the key's tonic nearest middle C (60): C to F from it up, F# to B below it, so the arp
    // sits where the keys play at octave 0
    const u32 key = umod(j.key, 12u);
    const i32 base = (key < 6u ? 60 : 48) + (i32)key + out.lift;
    i32 iv[6]; u32 k = 0;
    const i32 r = scale_at(scale, deg, 0), third = scale_at(scale, deg, 2), fifth = scale_at(scale, deg, 4);
    const i32 seventh = scale_at(scale, deg, 6), ninth = scale_at(scale, deg, 8), second = scale_at(scale, deg, 1);
    const i32 fourth = scale_at(scale, deg, 3), sixth = scale_at(scale, deg, 5), eleventh = scale_at(scale, deg, 10);
    iv[k++] = r;
    switch (v) {
        case VSus2: iv[k++] = second; iv[k++] = fifth; break;
        case VSus4: iv[k++] = fourth; iv[k++] = fifth; break;
        case V7Sus4: iv[k++] = fourth; iv[k++] = fifth; iv[k++] = seventh; break;
        case VPower: iv[k++] = fifth; iv[k++] = r + 12; break;
        default: iv[k++] = third; iv[k++] = fifth; break;
    }
    switch (v) {
        case VSeventh: iv[k++] = seventh; break;
        case VNinth: iv[k++] = seventh; iv[k++] = ninth; break;
        case VAdd9: iv[k++] = ninth; break;
        case VSixth: iv[k++] = sixth; break;
        case V69: iv[k++] = sixth; iv[k++] = ninth; break;
        case VEleventh: iv[k++] = seventh; iv[k++] = eleventh; break;
        default: break;
    }
    out.root = umod((u32)(r + (i32)key + out.lift), 12u);
    out.flats = key_flats(key + (u32)out.lift, j.minor != 0) ? 1u : 0u;
    out.minor_third = (third - r) == 3 ? 1u : 0u;
    out.major_seventh = (seventh - r) == 11 ? 1u : 0u;
    out.flat_fifth = (fifth - r) == 6 ? 1u : 0u;

    // as many of them as the bar holds (the high notes come from Oct Jump and Oct A M)
    u32 take = k;
    if (held == 0u) {   // root and fifth (the power chord's own two)
        out.n = 0;
        out.notes[out.n++] = (u8)(base + r);
        out.notes[out.n++] = (u8)(base + fifth);
        return;
    }
    if (held == 1u && take > 3u) take = 3u;
    out.n = 0;
    for (u32 i = 0; i < take && out.n < 7u; ++i) {
        const i32 p = base + iv[i];
        if (p >= 0 && p <= 127) insert(out.notes, out.n, (u32)p);
    }
    if (held == 3u) insert(out.notes, out.n, (u32)(base + r + 12));
}

// The bar's settings: the pattern's (base), its density, ratchets and jumps built by the bar's energy. Energy 50 leaves
// them as the pattern has them; 0 thins them (density to three quarters, no ratchets or jumps), 100 builds them (density
// up a third, ratchets and jumps to the pattern's and half again, at least a little).
inline void journey_settings(const Settings& base, const JBar& b, Settings& s) {
    for (u32 i = 0; i < (u32)FCount; ++i) s.v[i] = base.v[i];
    const u32 e = b.energy > 100u ? 100u : b.energy;
    const u32 dens = base.v[FDensity], rat = base.v[FRatchet], jmp = base.v[FJump];
    if (e < 50u) {
        const u32 k = e * 2u;   // 0..100
        s.v[FDensity] = (u8)udiv(dens * (75u + (k >> 2)), 100u);
        s.v[FRatchet] = (u8)udiv(rat * k, 100u);
        s.v[FJump] = (u8)jmp;   // the jumps as set from the first bar (only the busier bars add to them)
    } else {
        const u32 k = (e - 50u) * 2u;   // 0..100
        u32 d = dens + udiv(dens * k, 300u); if (d > 20u) d = 20u;
        u32 r = rat + udiv((rat > 2u ? rat : 2u) * k, 200u); if (r > 12u) r = 12u;
        u32 jj = jmp + udiv((jmp > 2u ? jmp : 2u) * k, 200u); if (jj > 10u) jj = 10u;
        s.v[FDensity] = (u8)d; s.v[FRatchet] = (u8)r; s.v[FJump] = (u8)jj;
    }
}

// The chord's name: "Am7", "Fmaj7", "Fadd9", "G5", "Dsus4", "Bm7b5", "C#m9" (at most 9 characters and the 0).
inline void journey_name(const JBar& b, char* t) {
    u32 k = 0;
    const auto put = [&](const char* c) { for (; *c && k < 9u; ++c) t[k++] = *c; };
    put((b.flats ? kKeyFlat : kKeyName)[b.root < 12u ? b.root : 0u]);
    const u32 v = b.voicing < (u32)VCount ? b.voicing : 0u;
    const bool shows_third = v != VSus2 && v != VSus4 && v != V7Sus4 && v != VPower;
    const bool stacked = v == VSeventh || v == VNinth || v == VEleventh;   // a seventh's quality in the name
    if (shows_third && b.minor_third) put("m");
    if (stacked) {
        const char* n = v == VSeventh ? "7" : v == VNinth ? "9" : "11";
        if (b.minor_third && b.flat_fifth) put("7b5");
        else { if (b.major_seventh) put("maj"); put(n); }
    } else {
        if (shows_third && b.minor_third && b.flat_fifth) put("b5");
        put(kVoicingTag[v]);
    }
    t[k] = 0;
}

// The journey came round to its first bar (version 17): the pattern starts again from its first step there, so the
// first bar's anchor always plays on its first pulse. A pattern whose steps do not fill the bars evenly (5, 7, 9...
// steps) was somewhere in its middle when the loop came round, and the downbeat could be a rest. `last`: the bar of
// the pulse before, plus one (0: the journey was not playing); `on`: the journey plays this pulse. True once, on the
// first pulse of bar 0 after another bar.
inline bool journey_wrapped(u32& last, u32 bar, bool on) {
    const bool wrapped = on && last > 1u && bar == 0u;
    last = on ? bar + 1u : 0u;
    return wrapped;
}

inline Journey journey_of(const Settings& s) {
    Journey j;
    j.key = s.v[FJKey]; j.bars = 2u + s.v[FJBars]; j.style = s.v[FJStyle]; j.amount = 5u * s.v[FJAmount]; j.chord = s.v[FJChord];
    j.prog = s.v[FJProg]; j.roll = s.v[FJRoll]; j.change = s.v[FJChange]; j.minor = s.v[FJMinor] ? 1u : 0u;
    return j;
}

}  // namespace aa
