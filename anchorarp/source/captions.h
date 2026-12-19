// Anchor Arp for the OP-1 Field: the words its page shows (the OP-XY player's captions and help, the keys renamed for
// the OP-1's own help key).
#pragma once
#include "arp.h"
#include "journey.h"

namespace aa {
const char* const kRateCap[kRates] = {"1/1", "1/2", "1/4", "3/16", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/64",
    "8s54", "8s58", "8s62", "8s66", "8s70", "8s75", "16s54", "16s58", "16s62", "16s66", "16s70", "16s75",
    "32s54", "32s58", "32s62", "32s66", "32s70", "32s75"};
// (29, John: names that say it; the header draws each beside its contour)
const char* const kShapeCap[kShapes] = {"up", "down", "up-dn", "up-dn+", "dn-up", "dn-up+", "inward", "outward", "in-out", "pinky",
    "thumb", "pinky dn", "thumb dn", "skip", "skip dn", "3s up", "3s dn", "4s up", "4s dn", "up 2oct", "dn 2oct", "ud 2oct", "oct up",
    "oct dn", "rand", "walk", "rand 2oct", "zigzag", "alberti", "roll", "boing", "wave", "echo", "jump", "fifths", "trill", "pulse",
    "drift", "rise", "fall"};
const char* const kHoldCap[kHolds] = {"off", "hold", "latch", "chord", "toggle", "song", "magic"};   // (30, John) "magic": automagic chords (until 29 "journey")
const char* const kLenCap[kLens] = {"10%", "25%", "50%", "75%", "90%", "1 step", "1.5 steps", "2 steps", "3 steps", "4 steps", "hold"};   // (John) from a whole step on, in steps
const char* const kPresetCap[kPresets] = {"init", "trance", "uplift", "pump", "rolling", "house", "garage", "techno", "acid",
    "bigroom", "pluck", "stutter", "hard", "psy", "deep", "octave", "pedal", "gallop", "neon", "chime", "robot", "poly 12",
    "offbeat", "dream", "hop", "kling", "europa", "eins", "pocket", "oxygen", "solstice", "fields", "laser",
    "munich", "railway", "catwalk", "dataluv", "basildon", "factory", "upstairs",
    "kids", "crystal", "rainbow", "orchard", "flicker", "nitecity", "sadbot",
    "ladder", "shuffle", "bloom", "bounce", "drift"};
const char* const kRTypeCap[kRTypes] = {"mute note", "x2", "x3", "x4", "x2 arp", "x3 arp", "mute or x2", "x2 or x3", "x3 or x4",
    "mute melody", "x2 melody", "x3 melody", "x4 melody", "x2 arp mel", "x3 arp mel", "mute/x2 mel", "x2/x3 mel", "x3/x4 mel"};   // (V2.0) mixed; on the melody only
const char* const kJTypeCap[kJTypes] = {"+1", "-1", "+2", "-2", "+-1", "+-2", "+1 +2", "-1 -2", "any",
    "+1 melody", "-1 melody", "+2 melody", "-2 melody", "+-1 melody", "+-2 melody", "+1 +2 mel", "-1 -2 mel", "any melody"};
const char* const kNoteName[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

// The knobs: blue, the second, the third, red. Four pages, each with a shift row; page 4 (from Anchor Arp 16) is the
// journey's: key, bars, style, journey (with shift: chord length in place of key, play in place of bars). Page 3's shift row (from Anchor Arp 15) is
// A Voice and M Voice, the two sounds of dragonfly duo where a layer plays on it (kDuoA, kDuoM: not settings of ours,
// the duo's own knobs, set through the link), then mute and the extras as without shift.
// kNoSlot: a column with no knob, left empty.
// (Version 19, John's tidy-up of 16 Dec 2026) named pages, each about one thing, the shift row a detail of the knob
// above or more of the same page: ARP (preset, hold, rate, steps; shift: play, mute, humanize), ANCHOR and MOVE with the
// same knob for the same job (pattern or amount, length, octave, sound; shift on MOVE: shape and shift; shift + knob 4:
// the duo's voice), VARY (ratchet, oct jump; shift: their types) and JOURNEY (key, bars, style, evolve; shift: progression, chord length (19 Dec 2026, John: under BARS, which it divides)),
// in the clicks' round only while hold is journey. Oct A M is two knobs, kOctA and kOctM, each one half of FOcts.
// (version 20, John) shift + the red knob is PAGE on every page: it turns through the pages in use;
// the duo's VOICE moved to shift + knob 3 to make room.
// (version 23, John) VARY's knob 4 is ROLL, a dice: a new roll of which steps ratchet and jump (the seed); humanize
// moved from MAIN's shift row to VARY's knob 3.
const u8 kNoSlot = 0xff, kDuoA = 0xfe, kDuoM = 0xfd, kOctA = 0xfc, kOctM = 0xfb, kPageSel = 0xfa, kRoll = 0xf9, kJRoll = 0xf8;   // kJRoll (25): the chords dice
enum { kPages = 7, kPageFeel = 4, kPageJourney = 5, kPageMorph = 6, kSlots = 56, kShiftSlots = 28 };   // (V2.0, John) MORPH's page: MORPH's big dial   // (11, John) FEEL before AUTOMAGIC
const char* const kPageName[kPages] = {"MAIN", "BASS", "MELODY", "VARIATION", "FEEL", "AUTOMAGIC", "TIMING"};
const u8 kSlot[kSlots] = {FPreset, FHold, FRate, FMorph,          FAnchor, FALen, kOctA, FASound,     FDensity, FMLen, kOctM, FMSound,
                          FRatchet, FJump, FHuman, kRoll,         FAccent, FWander, FGroove, FStack,   FJKey, FJBars, FJStyle, FJAmount,   kNoSlot, kNoSlot, kNoSlot, FMorph,
                          FPlay, FChordHit, FSteps, kPageSel,         FBassLow, FRestart, kDuoA, kPageSel,  FShape, FShift, kDuoM, kPageSel,
                          FRType, FJType, FClimb, kNoSlot,         FAType, FWRange, FGLong, kNoSlot,   FJProg, FJChord, kJRoll, kPageSel,   kNoSlot, kNoSlot, kNoSlot, kPageSel};
inline u32 slot_of(u32 page, u32 knob, bool shift) { return (shift ? (u32)kShiftSlots : 0u) + page * 4u + knob; }
inline bool is_duo(u32 f) { return f == (u32)kDuoA || f == (u32)kDuoM; }
inline bool is_oct(u32 f) { return f == (u32)kOctA || f == (u32)kOctM; }
// the pages in the clicks' round: JOURNEY only while hold is journey
inline u32 pages_in_use(u32) { return 6u; }   // (11) magic's page always in the round
// (version 19) the layer's own page names it, so its knobs drop the A and M: PATTERN, LENGTH, OCTAVE, SOUND, SHAPE
const char* const kTitle[FCount] = {"Rate", "Pattern", "Shape", "Notes", "Nudge", "Ratchet", "Oct Jump", "Humanise",
                                    "Steps", "Length", "Length", "Ratchet Type", "Jump Way", "Octave", "Preset", "Hold",
                                    "Sound", "Sound", "Mute", "Key", "Bars", "Style", "Evolve", "Play", "Chord Length", "Pattern Reset", "Progression", "Chords", "Timing", "Mode", "Bass Note", "Drum", "Drum",
                                    "Accent", "Accent On", "Wander", "Reach", "Groove", "Longest", "Stack", "Climb", "Hold", "Time Sig", "Bass Vel", "Melody Vel", "Morph", "Quantise", "Chord Hits"};
const char* const kJChangeCap[kJChanges] = {"bar", "push", "split"};
const char* const kQuantCap[4] = {"step", "beat", "bar", "off"};
const char* const kRestartCap[kRestarts] = {"never", "1 bar", "2 bars", "4 bars", "chord"};
// PACE (version 17, until 16 "Chord" with 1 bar, 2 bars, 4 bars): how long each of the journey's chords lasts, kept as
// before (FJChord 0 = 1 bar a chord, 1 = 2, 2 = 4) and shown by its feel; the knob turns from slow to fast (knob_step).
const char* const kJChordCap[3] = {"1 bar", "2 bars", "4 bars"};   // (19 Dec 2026, John: "pace ... is it descriptive enough") CHORD LENGTH: what you get, in bars
const char* const kPlayCap[kPlays] = {"tape+arp", "arp", "print"};
const char* const kMuteCap[kMutes] = {"none", "bass", "melody"};

struct HelpText { const char* title; const char* line[4]; };
const HelpText kHelpStart = {"help - Anchor Arp V2.0", {   // the version, readable on the unit (John, 15 Dec 2026)
    "Press a key or turn a knob", "to see what it does.", "Tips: MAIN, shift + click orange.", "Guide again: shift + help."}};
const HelpText kHelpLowF = {"lowest F", {"A chord note.", "", "", ""}};
const HelpText kHelpNote = {"chord note", {"Hold keys: the chord", "arpeggiates. The bass on", "the low notes, the", "melody fills the gaps."}};
const HelpText kHelpSeed = {"key before last", {"A chord note.", "", "", ""}};   // (31) a new seed: VARY's ROLL
const HelpText kHelpClear = {"last key", {"Clear: lets go of held", "and latched notes.", "", ""}};   // (31) views: MAIN, shift, white click
// (version 25, John: as obvious and easy to understand as possible) what each knob does, in plain words: the help
// page's and the knob's tip (turned while the arp stands). Each line at most about 30 characters.
const HelpText kHelpDuo[2] = {
    {"bass voice", {"Which dragonfly duo sound", "plays the bass.", "", ""}},
    {"melody voice", {"Which dragonfly duo sound", "plays the melody.", "", ""}}};
const HelpText kHelpRoll = {"roll", {"New random ratchets", "and jumps.", "Turn back to undo.", ""}};
const HelpText kHelpPage = {"page", {"Changes page.", "", "", ""}};
const HelpText kHelpOct[2] = {
    {"bass octave", {"Moves the bass up", "or down an octave.", "", ""}},
    {"melody octave", {"Moves the melody up", "or down an octave.", "", ""}}};
const HelpText kHelpKnob[FCount] = {
    {"rate", {"How fast the notes go.", "Right: faster, up to 1/64.", "Past that: swung rates,", "8ths, 16ths, then 32nds."}},
    {"pattern", {"Picks a bass rhythm.", "1-16: the root note only.", "17-32: adds a 2nd note.", "33 up: more. 0: no bass."}},
    {"shape", {"The order the melody", "plays the chord notes:", "up, down, bounce...", ""}},
    {"notes", {"How many melody notes.", "0%: none.", "100%: as many as fit.", ""}},
    {"nudge", {"Moves the melody", "earlier or later.", "", ""}},
    {"ratchet", {"How often a note gets a", "ratchet. 0%: never, up to", "50%. Its type: click to", "the vary more row."}},
    {"oct jump", {"How often a note jumps", "an octave or two. 0%: never.", "Which way: click to the", "vary more row."}},
    {"humanise", {"Makes timing and loudness", "less exact, like a person", "playing. 0%: exact.", ""}},
    {"steps", {"How many steps before", "the pattern repeats.", "", ""}},
    {"length", {"How long each bass", "note lasts.", "", ""}},
    {"length", {"How long each melody", "note lasts.", "", ""}},
    {"ratchet type", {"Mute, repeat 2-4 times,", "arp up the chord, or mix", "two. Turn on for the same", "on the melody only (M)."}},
    {"jump way", {"Which way notes jump:", "up, down or both,", "by one or two octaves.", "Turn on: melody only (M)."}},
    {"octaves", {"How high the bass and", "the melody play.", "", ""}},
    {"preset", {"Loads a ready-made", "pattern. * marks a", "setting you changed.", "Click: random."}},
    {"hold", {"off: stops when you let go.", "hold, chord: play on. latch:", "one key moves the chord.", "toggle: a key on, then off."}},
    {"sound", {"Which sound plays the bass:", "this one, synth 1-8 or", "drum 1-8. On a drum, grey", "picks the drum key."}},
    {"sound", {"Which sound plays the", "melody: this one, synth", "1-8 or drum 1-8. On a drum,", "grey picks the drum key."}},
    {"mute", {"Which part is muted:", "none, bass or melody.", "", ""}},
    {"key", {"The key of the chords.", "Click: major or minor.", "Arp not playing? Hold a", "chord to change the key."}},
    {"bars", {"How long the chord loop", "is before it repeats.", "", ""}},
    {"style", {"The flavour of the chords:", "their progression and", "colour (7ths, sus...).", "Plays in major or minor."}},
    {"evolve", {"How much the chord loop", "changes as it plays.", "Off: it stays the same.", ""}},
    {"play", {"What starts the arp:", "the tape, its own PLAY,", "or recording (print).", ""}},
    {"chord length", {"How long each chord", "plays: 1, 2 or 4 bars.", "BARS 4 at 2 bars each:", "two chords in the loop."}},
    {"pattern reset", {"Resets the pattern to", "step 1 every 1, 2 or 4", "bars, on every new chord", "(chord), or never."}},
    {"progression", {"The loop's four chords:", "the style's own, then 16", "well-known ones. Random", "chords: shift + click grey."}},
    {"chords", {"", "", "", ""}},
    {"timing", {"When the chord changes: on", "bar, push (an eighth early),", "split (2 in the last bar).", "Click grey to change."}},
    {"mode", {"Major or minor:", "click KEY to change.", "", ""}},
    {"bass note", {"Which note the bass plays.", "root: the chord's own", "(C F A plays F).", "lowest: your lowest key (C)."}},
    {"bass drum", {"On a drum sound: which", "drum key the bass plays.", "Low F: the kick.", "Click: back to the kick."}},
    {"melody drum", {"On a drum sound: which", "drum key the melody plays.", "Far left: as played.", "Click: back to the hat."}},
    {"accent", {"Makes some notes louder", "and the rest softer. 0%: all", "even. Which notes: click", "to the feel more row."}},
    {"accent on", {"Which notes are loud:", "beats, offbeats, every 3,", "every 2 or random.", ""}},
    {"wander", {"How often a melody note", "steps off the chord to a", "nearby note in the key.", "0%: chord notes only."}},
    {"reach", {"How far a wandering note", "can step: 1 to 4 notes", "of the scale.", ""}},
    {"groove", {"How often a melody note", "lasts longer. 0%: never.", "How long: click to the", "feel more row."}},
    {"longest", {"How long a grooved note", "lasts: 2, 4 or 8 steps.", "", ""}},
    {"stack", {"How many chord notes the", "melody plays at once:", "1, 2 or 3.", ""}},
    {"climb", {"Each time round, the", "pattern moves a note up", "(or down) the scale, for", "2 to 4 rounds, then back."}},
    {"hold", {"", "", "", ""}},
    {"time sig", {"Beats in a bar: 4/4, 3/4,", "5/4, 6/8 or 7/8. Magic's", "chords, timing and pattern", "reset follow it."}},
    {"bass velocity", {"How hard the bass plays:", "as played, softer (-) or", "harder (+), or fixed at", "one level (40 to 127)."}},
    {"melody velocity", {"How hard the melody plays:", "as played, softer (-) or", "harder (+), or fixed at", "one level (40 to 127)."}},
    {"morph", {"Calm to wild in one turn.", "Calm: thinner, softer, longer.", "Wild: busier, harder, shorter.", "0: as you set it."}},
    {"quantise", {"On hold and latch: a new", "chord waits for the next", "step, beat or bar, so it", "lands in time. Off: at once."}},
    {"chord hits", {"How many of the melody's", "notes play as a chord, not", "one note: none, a quarter,", "half, most or all."}}};
const HelpText kHelpJRoll = {"chords", {"Click: new random chords", "in your key. Turn", "PROGRESSION to go back", "to its list."}};

// A knob's turn of d steps from v, for setting f (version 17): HOLD passes over song (5, kept for saved settings and
// still shown if saved, but no longer offered), EVOLVE steps from stage to stage, PACE turns from slow to fast; every
// other setting a step a click, held at its ends.
// (version 19) one half of FOcts (anchor * 5 + movement, each 0..4 for -2..+2): its value, and FOcts with it moved
inline u32 oct_half(u32 octs, bool move) { u32 m; const u32 a = udivmod(octs, 5u, &m); return move ? m : a; }
inline u32 oct_turn(u32 octs, bool move, i32 d) {
    u32 m; const u32 a = udivmod(octs, 5u, &m);
    i32 h = static_cast<i32>(move ? m : a) + d;
    h = h < 0 ? 0 : h > 4 ? 4 : h;
    return move ? a * 5u + static_cast<u32>(h) : static_cast<u32>(h) * 5u + m;
}
inline u32 knob_step(u32 f, u32 v, i32 d) {
    const i32 n = static_cast<i32>(kFieldN[f]);
    if (f == FJAmount) {
        i32 st = static_cast<i32>(stage_of(v)) + d;
        st = st < 0 ? 0 : st > JStages - 1 ? JStages - 1 : st;
        return kStageAmount[st];
    }
    if (f == FPreset) {   // (V2.0) through kPresetOrder
        i32 r = static_cast<i32>(preset_rank(v)) + d;
        r = r < 0 ? 0 : r > n - 1 ? n - 1 : r;
        return kPresetOrder[r];
    }
    i32 w = static_cast<i32>(v) + d;
    if (f == FHold) { const i32 top = static_cast<i32>(Toggle); return static_cast<u32>(w < 0 ? 0 : w > top ? top : w); }   // (11) magic: the picker's
    return static_cast<u32>(w < 0 ? 0 : w > n - 1 ? n - 1 : w);
}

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
    case FDensity: case FRatchet: case FJump: case FHuman: case FAccent: case FWander: case FGroove: case FChordHit: put_text(out, put_number(out, 0, cap, v * 5u), cap, "%"); return;
    case FShift: {   // (John) which way, in words
        if (v == 16u) { put_text(out, 0, cap, "0"); return; }
        put_text(out, put_number(out, 0, cap, v > 16u ? v - 16u : 16u - v), cap, v > 16u ? " late" : " early");
        return;
    }
    case FHold: put_text(out, 0, cap, kHoldCap[v == HoldJourney ? (s.v[FHoldKeys] <= Toggle ? s.v[FHoldKeys] : 0u) : v]); return;   // (11) magic on: the keys' HOLD, grey
    case FSteps: put_number(out, 0, cap, v + 4u); return;
    case FALen: case FMLen: put_text(out, 0, cap, kLenCap[v]); return;
    case FRType: put_text(out, 0, cap, kRTypeCap[v]); return;
    case FJType: put_text(out, 0, cap, kJTypeCap[v]); return;
    case FASound: case FMSound:
        if (v == 0) put_text(out, 0, cap, "this");
        else put_number(out, put_text(out, 0, cap, v <= 8 ? "synth " : "drum "), cap, v <= 8 ? v : v - 8u);
        return;
    case FMute: put_text(out, 0, cap, kMuteCap[v < kMutes ? v : 0]); return;
    case FJKey: { const bool m = s.v[FJMinor] != 0; const u32 at = put_text(out, 0, cap, key_name(v < 12u ? v : 0u, m)); if (m) put_text(out, at, cap, "m"); return; }   // (31) Am: minor
    case FJMinor: put_text(out, 0, cap, v ? "minor" : "major"); return;
    case FADrum: case FMDrum: {   // (11) the key: low or high, and what sits there on the stock kits
        if (f == FMDrum && v == 0u) { put_text(out, 0, cap, "as played"); return; }   // MELODY's far left: folded
        const u32 k = f == FMDrum ? v - 1u : v;
        static const char* const kName[12] = {"F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"};
        if (k == 0u || k == 8u) { put_text(out, 0, cap, k ? "hat" : "kick"); return; }   // low F, low C# on the stock kits
        put_text(out, put_text(out, 0, cap, k < 12u ? "low " : "high "), cap, kName[k < 12u ? k : k - 12u]);
        return;
    }
    case FBassLow: put_text(out, 0, cap, v ? "lowest" : "root"); return;   // (11)
    case FHoldKeys: put_text(out, 0, cap, kHoldCap[v <= Toggle ? v : 0u]); return;
    case FAType: { static const char* const kOn[5] = {"beats", "offbeats", "every 3", "every 2", "random"}; put_text(out, 0, cap, kOn[v < 5u ? v : 0u]); return; }
    case FWRange: put_number(out, put_text(out, 0, cap, "up to "), cap, v + 1u); return;
    case FGLong: put_text(out, put_number(out, 0, cap, 2u << v), cap, " steps"); return;
    case FClimb: { static const char* const kC[7] = {"off", "up 2", "up 3", "up 4", "down 2", "down 3", "down 4"}; put_text(out, 0, cap, kC[v < 7u ? v : 0u]); return; }
    case FMeter: { static const char* const kM[kMeters] = {"4/4", "3/4", "5/4", "6/8", "7/8"}; put_text(out, 0, cap, kM[v < kMeters ? v : 0u]); return; }
    case FMorph: {   // (V2.0) calm (-10) to wild (+10); (18 Dec 2026) in half steps, so +3.5 between +3 and +4
        const i32 d = static_cast<i32>(v) - static_cast<i32>(kMorphMid), ad = d < 0 ? -d : d;
        u32 n = put_text(out, 0, cap, d < 0 ? "-" : d > 0 ? "+" : "");
        n = put_number(out, n, cap, static_cast<u32>(ad >> 1));
        if (ad & 1) put_text(out, n, cap, ".5");
        return;
    }
    case FAVel: case FMVel:   // (V2.0) as played, its offset, or fixed
        if (v == kVelPlayed) put_text(out, 0, cap, "played");
        else if (v <= 10u) put_signed(out, 0, cap, (static_cast<i32>(v) - 5) * 10);
        else { static const char* const kF[5] = {"fixed 40", "fixed 60", "fixed 80", "fixed 100", "fixed 127"}; put_text(out, 0, cap, kF[v - 11u < 5u ? v - 11u : 0u]); }
        return;
    case FStack: put_text(out, put_number(out, 0, cap, v + 1u), cap, v ? " notes" : " note"); return;
    case FJBars: put_number(out, 0, cap, v + 2u); return;
    case FJStyle: put_text(out, 0, cap, kStyle[v < kStyles ? v : 0].name); return;
    case FJChange: put_text(out, 0, cap, kJChangeCap[v < kJChanges ? v : 0u]); return;
    case FJRoll: if (v) put_number(out, 0, cap, v); else put_text(out, 0, cap, "-"); return;   // (not shown: the dice is)
    case FJProg: {   // (25) the four chords in use, as numerals: "I V vi IV"
        Journey j = journey_of(s); u8 d[4]; journey_degrees(j, d);
        u32 at = 0;
        for (u32 i = 0; i < 4u; ++i) { if (i) at = put_text(out, at, cap, " "); at = put_text(out, at, cap, degree_numeral(d[i], j.minor != 0)); }
        return;
    }
    case FJAmount: put_text(out, 0, cap, kStageName[stage_of(v)]); return;
    case FPlay: put_text(out, 0, cap, kPlayCap[v < kPlays ? v : 0]); return;
    case FJChord: put_text(out, 0, cap, kJChordCap[v < 3u ? v : 0]); return;
    case FRestart: put_text(out, 0, cap, kRestartCap[v < kRestarts ? v : 0]); return;
    case FQuant: put_text(out, 0, cap, kQuantCap[v < 4u ? v : 0u]); return;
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
