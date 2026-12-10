// Anchor Arp for the OP-1 Field: the words its page shows (the OP-XY player's captions and help, the keys renamed for
// the OP-1's own help key).
#pragma once
#include "arp.h"

namespace aa {
const char* const kRateCap[kRates] = {"1/1", "1/2", "1/4", "3/16", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/64",
    "8s54", "8s58", "8s62", "8s66", "8s70", "8s75", "16s54", "16s58", "16s62", "16s66", "16s70", "16s75",
    "32s54", "32s58", "32s62", "32s66", "32s70", "32s75"};
const char* const kShapeCap[kShapes] = {"up", "down", "up-dn", "updn+", "dn-up", "dnup+", "inward", "out", "in-out", "pinky",
    "thumb", "pinkyd", "thb dn", "skip", "skipdn", "3s up", "3s dn", "4s up", "4s dn", "up 2o", "dn 2o", "ud 2o", "oct up",
    "oct dn", "rnd", "walk", "rnd 2o", "zigzag", "alberti", "roll", "boing", "wave", "echo", "jump", "fifths", "trill", "pulse",
    "drift", "rise", "fall"};
const char* const kHoldCap[kHolds] = {"off", "hold", "latch", "chord", "toggle"};
const char* const kLenCap[kLens] = {"10%", "25%", "50%", "75%", "90%", "100%", "150%", "200%", "300%", "400%", "hold"};
const char* const kPresetCap[kPresets] = {"init", "trance", "uplift", "pump", "rolling", "house", "garage", "techno", "acid",
    "bigrm", "pluck", "stutter", "hard", "psy", "deep", "octave", "pedal", "gallop", "neon", "chime", "robot", "poly 12",
    "offbeat", "dream", "hop", "kling", "europa", "eins", "pocket", "o2", "solstic", "fields", "laser",
    "munich", "railway", "catwalk", "dataluv", "basildn", "factory", "upstair",
    "kids", "crystal", "rainbow", "apple", "flicker", "nitecity", "sadbot"};
const char* const kRTypeCap[kRTypes] = {"mute", "mute/2", "x2", "x2/x3", "x3", "x3/x4", "x4", "m/2a", "x2 arp", "x2-3a",
    "x3 arp", "x3-4a", "x4 arp"};
const char* const kJTypeCap[kJTypes] = {"+1", "-1", "+2", "-2", "+-1", "+-2", "+1 +2", "-1 -2", "any"};
const char* const kNoteName[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

// The knobs: blue, the second, the third, red; without shift on page 1, page 2, then with shift on each.
// Columns, as the OP-XY's: 1 the preset and jumps, 2 timing, 3 the anchor and ratchets, 4 the movement.
const u8 kSlot[16] = {FPreset, FRate, FAnchor, FDensity, FJump, FShift, FRatchet, FShape,
                      FHold, FSteps, FALen, FMLen, FJType, FHuman, FRType, FOcts};
const char* const kTitle[FCount] = {"Rate", "Anchor", "M Shape", "Move", "Shift", "Ratchet", "Oct Jump", "Humanize",
                                    "Steps", "A Length", "M Length", "Rt Type", "Jmp Type", "Oct A M", "Preset", "Hold"};

struct HelpText { const char* title; const char* line[4]; };
const HelpText kHelpStart = {"help", {"Press a key or turn a", "knob to see what it", "does. Keys don't play.", "Shift + any key: off."}};
const HelpText kHelpLowF = {"lowest F", {"A chord note.", "Shift + it: help on or", "off.", ""}};
const HelpText kHelpNote = {"chord note", {"Hold keys: the chord", "arpeggiates. Anchor on", "the low notes, the", "movement fills gaps."}};
const HelpText kHelpSeed = {"key before last", {"A chord note. Shift +", "it: a new seed, so new", "ratchets and jumps.", ""}};
const HelpText kHelpClear = {"last key", {"Clear: lets go of held", "and latched notes.", "Shift + it: the other", "view (reeds, lanes)."}};
const HelpText kHelpKnob[FCount] = {
    {"rate", {"Step length: 1/1 to", "1/64, triplets, 3/16,", "then swung 8ths, 16ths", "and 32nds (54..75%)."}},
    {"anchor", {"The pulse pattern. 1-16", "the root alone, 17-32", "add the 2nd note, 33+", "more. 0: off."}},
    {"m shape", {"How the movement walks", "the chord in the steps", "the anchor leaves free.", ""}},
    {"move", {"How many free steps", "get a movement note:", "every other step first.", "0: none."}},
    {"shift", {"Slides the movement's", "rhythm in time, -16 to", "+16 steps; its notes", "stay in order."}},
    {"ratchet", {"How many steps get the", "ratchet type (shift +", "this knob): a mute or", "quick repeats."}},
    {"oct jump", {"How many steps jump an", "octave or two. Which", "way: shift + this knob.", ""}},
    {"humanize", {"Loosens the timing and", "the velocity, more as", "it goes up.", ""}},
    {"steps", {"Loop length, 4 to 64", "steps. Past 16 the page", "shows the 16 playing.", ""}},
    {"a length", {"How long anchor notes", "last: 10% to 400% of a", "step, or hold until", "the next anchor note."}},
    {"m length", {"How long movement notes", "last: 10% to 400% of a", "step, or hold until", "the next one."}},
    {"rt type", {"What a ratchet does:", "mute, x2 to x4, or a", "mix; 'a' types play", "the repeats up a chord."}},
    {"jmp type", {"Which way a jump goes:", "up or down 1 or 2", "octaves, either way,", "or any."}},
    {"oct a m", {"Octave of the anchor,", "then of the movement:", "-2 to +2 each.", ""}},
    {"preset", {"Sets every setting but", "Hold. Other knobs then", "change their own; a *", "marks a change."}},
    {"hold", {"off follows the keys;", "hold adds; latch keeps", "a chord; chord, while a", "key is down; toggle."}}};

inline u32 put_text(char* out, u32 at, u32 cap, const char* t) { while (*t && at + 1 < cap) out[at++] = *t++; out[at] = 0; return at; }
inline u32 put_number(char* out, u32 at, u32 cap, u32 v) {
    char d[12]; u32 n = 0;
    do { u32 r; v = udivmod(v, 10u, &r); d[n++] = static_cast<char>('0' + r); } while (v && n < 10);
    while (n && at + 1 < cap) out[at++] = d[--n];
    out[at] = 0;
    return at;
}
inline u32 put_signed(char* out, u32 at, u32 cap, i32 v) {
    if (v == 0) return put_text(out, at, cap, "0");
    at = put_text(out, at, cap, v < 0 ? "-" : "+");
    return put_number(out, at, cap, static_cast<u32>(v < 0 ? -v : v));
}
inline u32 put_note(char* out, u32 at, u32 cap, u32 note) {
    u32 name;
    const u32 oct = udivmod(note, 12u, &name);
    at = put_text(out, at, cap, kNoteName[name]);
    if (oct == 0) return put_text(out, at, cap, "-1");
    return put_number(out, at, cap, oct - 1u);
}
// A setting's value as the page shows it.
inline void caption(char* out, u32 cap, const Settings& s, u32 f) {
    out[0] = 0;
    const u32 v = s.v[f];
    switch (f) {
    case FPreset: put_text(out, 0, cap, kPresetCap[v]); return;
    case FRate: put_text(out, 0, cap, kRateCap[v]); return;
    case FAnchor: if (v) put_number(out, 0, cap, v); else put_text(out, 0, cap, "off"); return;
    case FShape: put_text(out, 0, cap, kShapeCap[v]); return;
    case FDensity: case FRatchet: case FJump: case FHuman: put_text(out, put_number(out, 0, cap, v * 5u), cap, "%"); return;
    case FShift: put_signed(out, 0, cap, static_cast<i32>(v) - 16); return;
    case FHold: put_text(out, 0, cap, kHoldCap[v]); return;
    case FSteps: put_number(out, 0, cap, v + 4u); return;
    case FALen: case FMLen: put_text(out, 0, cap, kLenCap[v]); return;
    case FRType: put_text(out, 0, cap, kRTypeCap[v]); return;
    case FJType: put_text(out, 0, cap, kJTypeCap[v]); return;
    case FOcts: {
        u32 m;
        const u32 a = udivmod(v, 5u, &m);
        u32 at = put_signed(out, 0, cap, static_cast<i32>(a) - 2);
        at = put_text(out, at, cap, " ");
        put_signed(out, at, cap, static_cast<i32>(m) - 2);
        return;
    }
    }
}
}  // namespace aa
