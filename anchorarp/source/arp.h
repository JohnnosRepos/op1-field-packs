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
// (version 25, John: ratchets got too wild) Ratchet's amount 0 to 50%; six ratchet types (were 13, mostly mixes)
const u32 kRatchetN = 11;
const u32 kRatchetMinUs = 60000;   // (18 Dec 2026) a ratchet's hits at least 60 ms apart: at 120 bpm a 1/16 gives x2 at most
// (V2.0, John, after Arpeggio Lab) RATCHET TYPE: 0 mute, 1-3 x2-x4, 4-5 x2/x3 arp, 6-8 mixed (mute or x2, x2 or x3,
// x3 or x4, each step its own); OCT JUMP's way 0-8. Both again from 9 on, on the melody only (the bass steady).
const u32 kRTypeBase = 9, kJTypeBase = 9;
// An older settings file's ratchet type (of 13) as one of the six: mixes to the nearer plain type.
const u8 kRTypeOld[13] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 4, 5, 5, 5};
const u32 kHolds = 7, kSteps = 61, kLens = 11, kSwings = 6, kRTypes = 18, kJTypes = 18, kOcts = 25;
// Straight rates in pulses (96 a quarter): 1/1, 1/2, 1/4, 3/16, 1/4t, 1/8, 1/8t, 1/16, 1/16t, 1/32, 1/64.
const u16 kRatePulses[kStraight] = {384, 192, 96, 72, 64, 48, 32, 24, 16, 12, 6};
// (11, John) magic is no longer a HOLD value one turns to: the picker's magic tab, clicked, sets FHold to HoldJourney
// (on) or back to FHoldKeys (off), the HOLD kept for the keys meanwhile; HOLD turns among off to toggle only.
// HoldSong: off (the keys lead), and the song's chord plays while the tape plays. HoldJourney (from version 16): the same,
// the chords of the journey's loop (journey.h).
enum Hold { HoldOff, HoldAll, Latch, ChordHold, Toggle, HoldSong, HoldJourney };
inline bool hold_off(u32 mode) { return mode == HoldOff || mode == HoldSong || mode == HoldJourney; }
const u16 kLenPct[kLens] = {10, 25, 50, 75, 90, 100, 150, 200, 300, 400, 0};   // 0: hold until the voice's next note
const u8 kSwingD[kSwings] = {8, 16, 24, 32, 40, 50};   // 54..75 %: how much longer the on-beat step, shorter the off-beat
const u8 kSwingBase[3] = {48, 24, 12};                 // the swung rates: eighths, sixteenths, thirty-seconds

// The settings, in the preset table's order, then Preset and Hold.
// After Hold, from version 11: the sound each layer plays on and which layers play (no preset sets them); from version
// 16 the journey's key (C..B), bars (2..16 as 0..14), style and amount (0..100 in fives): journey.h.
enum Field { FRate, FAnchor, FShape, FDensity, FShift, FRatchet, FJump, FHuman, FSteps, FALen, FMLen, FRType, FJType, FOcts,
             FPreset, FHold, FASound, FMSound, FMute, FJKey, FJBars, FJStyle, FJAmount, FPlay, FJChord, FRestart,
             FJProg, FJRoll, FJChange, FJMinor, FBassLow, FADrum, FMDrum,
             FAccent, FAType, FWander, FWRange, FGroove, FGLong, FStack, FClimb, FHoldKeys, FMeter, FAVel, FMVel, FMorph, FQuant, FChordHit, FCount };   // FQuant (18 Dec 2026, John): latch and hold take a new chord at the next step (0, the default), beat (1), bar (2), or at once (3)   // FMeter (V2.0, John): the bar's meter, kMeterPulses   // FHoldKeys (11): HOLD kept while magic is on   // the FEEL page (11, John): below   // FADrum, FMDrum (11, John): the drum key a layer plays on drum 1-8 (0..23: F to E, two octaves; FMDrum 0 "as played", the notes folded onto the keys, then 1..24)   // FBassLow (11, John): the bass on the chord's root (0) or the lowest key held (1)
// FEEL (11, John, after Futurephonic's Rhythmizer and the usual arps): ACCENT (0..100%) makes the notes FAType picks
// louder and the rest softer (beats, offbeats, every 3, every 2, random); WANDER (0..100%) is how often a melody note
// steps off the chord to a nearby note of the chord's scale, FWRange + 1 scale notes at most; GROOVE (0..100%) how
// often a melody note lasts 2, 4 or 8 steps (FGLong), the melody resting under it; STACK: 1, 2 or 3 chord notes at once.
// CLIMB (VARY, shift; after Ableton's Transpose): off, or each pass of the pattern a scale note higher (up 2, 3, 4: that
// many passes, then back) or lower (down 2, 3, 4), the bass and the melody together.
// FJProg (from version 25, John): the journey's progression, 0 the style's own, 1..16 journey.h's list. FJRoll: the
// chords dice, 0 not rolled, else the roll the progression is made from (it wins over FJProg; turning FJProg clears it).
const u32 kJProgs = 17, kJRolls = 255;
// FJChange (from version 28, John): when the journey's chord changes: on the bar line, pushed an eighth early, or the
// loop's last bar split, its second half a turnaround chord.
enum JChange { JChangeBar, JChangePush, JChangeSplit, kJChanges };
// FJMinor (from version 31, John): the automagic key minor (1) or major (0); KEY's click turns it. Until 30 a style
// was major or minor itself; now every style plays in either.
// FRestart (from version 23, John): the pattern from step 1 again on a bar line: never (0), every 1, 2 or 4 bars.
const u32 kRestarts = 5;   // (V2.0, John) 4: on every new chord, as Arpeggio Lab's retrig
// FJChord (from version 16): how long each of the journey's chords lasts, 1, 2 or 4 bars.
// FPlay (from version 16): what the unit's play and stop keys do for the arp, as Simple Looper's play mode.
enum Play { PlayTape, PlayArp, PlayPrint, kPlays };
const u32 kJStyles = 14;   // journey.h's styles (V2.0: blues, gospel)
const u32 kSounds = 17;   // 0 the sound the unit is on, 1 to 8 the synth's sounds 1 to 8, 9 to 16 the drum's 1 to 8
enum Mute { MuteNone, MuteBass, MuteMelody, kMutes };   // (13, John) the layer muted; before, SOLO named the one that played
const u32 kMeters = 5;
// (V2.0, John, after Arpeggio Lab) VELOCITY of each layer (FAVel the bass, FMVel the melody): 0..10 as played with an
// offset of -50..+50 (5: as played, the default), 11..15 fixed at 40, 60, 80, 100, 127. Presets do not set them.
const u32 kVels = 16, kVelPlayed = 5;
inline i32 layer_velocity(u32 v, i32 played) {
    static const u8 kFixed[5] = {40, 60, 80, 100, 127};
    const i32 out = v > 10u ? static_cast<i32>(kFixed[v - 11u]) : played + (static_cast<i32>(v) - 5) * 10;
    return out < 1 ? 1 : out > 127 ? 127 : out;
}
const u32 kFields = 14, kPresets = 52;   // (V2.0) five presets of FEEL and CLIMB: ladder, shuffle, bloom, bounce, drift
const u8 kFieldN[FCount] = {kRates, kAnchors, kShapes, kPct, kShiftN, kRatchetN, kPct, kPct, kSteps, kLens, kLens, kRTypes,
                            kJTypes, kOcts, kPresets, kHolds, kSounds, kSounds, kMutes, 12, 15, kJStyles, 21, kPlays, 3, 4,
                            kJProgs, kJRolls, kJChanges, 2, 2, 24, 25,
                            kPct, 5, kPct, 4, kPct, 3, 3, 7, 5, kMeters, kVels, kVels, 41, 4, kPct};   // FMorph: 41 (half steps, from 18 Dec 2026)

// Presets: choice indices for every setting but Preset and Hold (the OP-XY player's table; 25: ratchet types as the six).
const u8 kPreset[kPresets][kFields] = {
    // rate an shp den sft rat jmp hum  stp al ml rt jt oct
    {5, 8, 0, 20, 16, 0, 0, 0, 4, 5, 3, 1, 0, 12},     // init: eighths, the root on the quarters (as before, at the rate heard)
    {7, 7, 19, 20, 16, 0, 0, 0, 12, 2, 2, 1, 0, 8},     // trance
    {7, 3, 21, 18, 16, 4, 2, 0, 28, 5, 3, 1, 0, 13},    // uplift
    {7, 7, 22, 12, 16, 0, 0, 0, 12, 4, 1, 1, 0, 7},     // pump: offbeat root, blips on some sixteenths
    {7, 14, 10, 20, 16, 0, 0, 0, 12, 3, 2, 1, 0, 7},     // rolling
    {18, 23, 9, 12, 16, 0, 0, 2, 12, 2, 2, 1, 0, 13},    // house: swung sixteenths heard
    {20, 9, 13, 10, 16, 3, 0, 3, 12, 3, 2, 1, 0, 12},    // garage
    {7, 16, 0, 0, 16, 3, 4, 0, 12, 1, 2, 1, 0, 7},     // techno
    {7, 15, 25, 10, 16, 2, 6, 0, 12, 10, 2, 1, 4, 7},    // acid
    {5, 35, 0, 20, 16, 4, 0, 0, 16, 5, 3, 4, 0, 13},    // bigrm
    {7, 0, 2, 20, 16, 0, 0, 1, 12, 5, 1, 1, 0, 13},    // pluck
    {9, 2, 19, 12, 16, 6, 0, 0, 12, 5, 2, 2, 0, 12},    // stutter
    {7, 11, 34, 6, 16, 0, 2, 0, 12, 4, 3, 1, 0, 8},     // hard
    {7, 14, 0, 0, 16, 0, 0, 0, 12, 2, 3, 1, 0, 7},     // psy
    {2, 19, 29, 20, 16, 0, 0, 4, 12, 10, 6, 1, 0, 7},    // deep: quarters (as before, at the rate heard)
    {5, 0, 22, 20, 16, 0, 0, 0, 12, 5, 3, 1, 0, 11},    // octave
    {7, 8, 0, 20, 16, 0, 0, 0, 12, 4, 3, 1, 0, 12},    // pedal
    {7, 30, 0, 0, 16, 0, 0, 0, 12, 3, 3, 1, 0, 7},     // gallop: eighth and two sixteenths on the anchor alone (version 16: the movement filled the gaps to straight eighths)
    {5, 19, 28, 20, 16, 0, 0, 0, 12, 5, 2, 1, 0, 13},    // neon
    {7, 0, 3, 14, 16, 0, 4, 2, 12, 5, 4, 1, 0, 13},    // chime
    {7, 13, 13, 8, 16, 3, 0, 0, 12, 2, 1, 1, 0, 8},     // robot
    {7, 0, 15, 20, 16, 0, 0, 0, 8, 5, 2, 1, 0, 12},     // poly 12
    {7, 39, 0, 0, 16, 0, 0, 0, 12, 1, 3, 1, 0, 12},    // offbeat: on every offbeat eighth
    {6, 2, 31, 20, 16, 0, 0, 4, 12, 10, 6, 1, 0, 8},    // dream
    {7, 0, 30, 16, 16, 2, 0, 0, 12, 5, 3, 4, 0, 12},    // hop
    {5, 0, 22, 20, 16, 0, 0, 0, 12, 5, 2, 1, 0, 6},     // kling
    {7, 14, 34, 20, 16, 0, 0, 0, 12, 2, 1, 1, 0, 7},     // europa
    {7, 13, 13, 14, 16, 6, 0, 0, 12, 1, 0, 0, 0, 12},    // eins
    {7, 1, 0, 20, 16, 0, 6, 0, 12, 5, 1, 1, 0, 13},    // pocket
    {5, 1, 19, 20, 16, 0, 0, 4, 28, 10, 7, 1, 0, 12},   // oxygen
    {7, 8, 21, 20, 16, 0, 0, 0, 12, 2, 2, 1, 0, 8},     // solstic
    {19, 9, 30, 16, 16, 0, 5, 2, 12, 3, 2, 1, 4, 12},    // fields
    {7, 1, 33, 12, 16, 0, 8, 0, 12, 3, 0, 1, 0, 13},    // laser
    // classic synth: more pioneers (names only hint at the record)
    {7, 8, 22, 20, 16, 0, 0, 0, 12, 2, 2, 1, 0, 7},     // munich: the Munich disco pulse, root eighths under an octave bounce
    {7, 19, 29, 20, 16, 0, 0, 1, 28, 3, 3, 1, 0, 12},    // railway: a long hypnotic rolling sixteenth line
    {5, 3, 0, 14, 16, 0, 0, 0, 12, 1, 1, 1, 0, 12},    // catwalk: crisp staccato eighths over a quarter-note root
    {7, 1, 3, 20, 16, 0, 0, 0, 12, 5, 2, 1, 0, 13},    // dataluv: a tight up-and-down sixteenth arpeggio, an octave up
    {5, 2, 30, 20, 16, 0, 6, 0, 12, 2, 2, 1, 0, 13},    // basildn: a bright bouncy eighth riff with octave hops
    {7, 3, 22, 20, 16, 4, 0, 0, 12, 2, 2, 1, 0, 7},     // factory: driving octave sixteenths, stuttered now and then
    {13, 22, 9, 16, 16, 0, 0, 1, 12, 2, 2, 1, 0, 12},    // upstair: punchy syncopated eighths, a little swing
    // modern electronic, house and trance
    {5, 34, 39, 20, 16, 0, 0, 2, 12, 5, 6, 1, 0, 13},    // kids: cascading dream-house eighths, falling
    {6, 1, 31, 16, 16, 0, 3, 6, 12, 10, 7, 1, 2, 13},   // crystal: a slow, soft, drifting ambient wave
    {14, 2, 0, 20, 16, 0, 0, 4, 12, 6, 4, 1, 0, 12},    // rainbow: a warm, swung, nostalgic up arpeggio
    {7, 25, 30, 18, 16, 4, 4, 0, 12, 2, 2, 4, 4, 13},    // orchard: a playful bouncing line with arpeggiated ratchets
    {7, 1, 21, 20, 16, 0, 0, 1, 60, 10, 3, 1, 0, 12},   // flicker: a 64-step slow build over two octaves, anchor held
    {7, 19, 22, 20, 16, 2, 2, 0, 12, 3, 2, 1, 0, 12},    // nitecity: an anthemic octave sixteenth hook
    {7, 18, 19, 20, 16, 0, 0, 1, 12, 6, 2, 1, 0, 13},    // sadbot: bright, emotional two-octave sixteenths
    // (V2.0) the FEEL and CLIMB presets (kPresetFeel below)
    {7, 8, 0, 20, 16, 0, 0, 0, 12, 3, 2, 1, 0, 12},     // ladder: up sixteenths that climb the scale four rounds, then home
    {19, 9, 13, 16, 16, 0, 0, 2, 12, 2, 2, 1, 0, 12},    // shuffle: swung skips, offbeats leaning in, notes held over
    {5, 1, 31, 18, 16, 0, 0, 3, 12, 10, 6, 1, 0, 13},    // bloom: a slow wave of two-note chords that wanders and lingers
    {7, 7, 2, 20, 16, 2, 0, 0, 12, 2, 1, 1, 0, 12},     // bounce: up-down sixteenths, every offbeat punched
    {5, 1, 37, 14, 16, 0, 2, 4, 28, 10, 6, 1, 0, 12}};   // drift: a long loose line that strays from the chord and sinks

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

// (V2.0, John) each preset's FEEL and CLIMB, in field order from FAccent: accent (0..20 for 0..100%), accent on, wander,
// reach (0..3: up to 1..4), groove, longest (0..2: 2, 4, 8 steps), stack (0..2: 1..3 notes), climb (0 off, 1..3 up 2..4,
// 4..6 down 2..4). A preset loaded sets them, so one preset's feel no longer stays on into the next.
const u32 kFeelFields = 8;
const u8 kPresetFeel[kPresets][kFeelFields] = {
    // acc on wan rch grv lng stk clm
    {0, 0, 0, 1, 0, 0, 0, 0},   // init
    {4, 0, 0, 1, 0, 0, 0, 0},   // trance: the beats lifted
    {0, 0, 0, 1, 0, 0, 0, 1},   // uplift: climbs two rounds
    {0, 0, 0, 1, 0, 0, 0, 0},   // pump
    {0, 0, 0, 1, 0, 0, 0, 0},   // rolling
    {4, 1, 0, 1, 4, 0, 0, 0},   // house: offbeats, some notes held
    {4, 3, 0, 1, 5, 0, 0, 0},   // garage: every 2, more held
    {6, 1, 0, 1, 0, 0, 0, 0},   // techno: offbeats punched
    {6, 2, 0, 1, 0, 0, 0, 0},   // acid: accents every 3, against the bar
    {0, 0, 0, 1, 0, 0, 0, 0},   // bigroom
    {0, 0, 0, 1, 0, 0, 0, 0},   // pluck
    {0, 0, 0, 1, 0, 0, 0, 0},   // stutter
    {0, 0, 0, 1, 0, 0, 0, 0},   // hard
    {0, 0, 0, 1, 0, 0, 0, 0},   // psy
    {0, 0, 0, 1, 0, 0, 0, 0},   // deep
    {0, 0, 0, 1, 0, 0, 0, 0},   // octave
    {0, 0, 0, 1, 0, 0, 0, 0},   // pedal
    {0, 0, 0, 1, 0, 0, 0, 0},   // gallop
    {0, 0, 0, 1, 0, 0, 0, 0},   // neon
    {0, 0, 0, 1, 0, 0, 1, 0},   // chime: two notes at once
    {0, 0, 0, 1, 0, 0, 0, 0},   // robot
    {0, 0, 0, 1, 0, 0, 2, 0},   // poly 12: three notes at once
    {0, 0, 0, 1, 0, 0, 0, 0},   // offbeat
    {0, 0, 5, 1, 0, 0, 0, 0},   // dream: wanders a little
    {0, 0, 0, 1, 0, 0, 0, 0},   // hop
    {0, 0, 0, 1, 0, 0, 0, 0},   // kling
    {0, 0, 0, 1, 0, 0, 0, 0},   // europa
    {0, 0, 0, 1, 0, 0, 0, 0},   // eins
    {0, 0, 0, 1, 0, 0, 0, 0},   // pocket
    {0, 0, 0, 1, 0, 0, 0, 0},   // oxygen
    {0, 0, 0, 1, 0, 0, 0, 0},   // solstice
    {0, 0, 0, 1, 0, 0, 0, 0},   // fields
    {0, 0, 0, 1, 0, 0, 0, 0},   // laser
    {0, 0, 0, 1, 0, 0, 0, 0},   // munich
    {0, 0, 0, 1, 0, 0, 0, 2},   // railway: climbs three rounds
    {0, 0, 0, 1, 0, 0, 0, 0},   // catwalk
    {0, 0, 0, 1, 0, 0, 0, 0},   // dataluv
    {0, 0, 0, 1, 0, 0, 0, 0},   // basildon
    {0, 0, 0, 1, 0, 0, 0, 0},   // factory
    {0, 0, 0, 1, 0, 0, 0, 0},   // upstairs
    {0, 0, 0, 1, 0, 0, 0, 0},   // kids
    {0, 0, 6, 2, 4, 1, 0, 0},   // crystal: wanders, lingers
    {0, 0, 0, 1, 0, 0, 0, 0},   // rainbow
    {0, 0, 0, 1, 0, 0, 0, 0},   // orchard
    {0, 0, 0, 1, 0, 0, 0, 0},   // flicker
    {0, 0, 0, 1, 0, 0, 0, 0},   // nitecity
    {0, 0, 0, 1, 0, 0, 0, 0},   // sadbot
    {4, 0, 0, 1, 0, 0, 0, 3},   // ladder: climbs four rounds
    {8, 1, 0, 1, 6, 0, 0, 0},   // shuffle
    {0, 0, 6, 2, 4, 1, 1, 0},   // bloom
    {10, 1, 0, 1, 0, 0, 0, 0},  // bounce
    {0, 0, 8, 3, 0, 0, 0, 4}};  // drift: wanders far, sinks two rounds

// (V2.0, John) the order PRESET's knob turns through: ten strong and different ones first (init, nitecity, acid, house,
// munich, bloom, ladder, stutter, gallop, apple), then the rest. A preset keeps its number (the table's place), so a
// saved setting and a preset's own roll (preset_seed) are as before.
const u8 kPresetOrder[kPresets] = {0, 45, 8, 5, 33, 49, 47, 11, 17, 43, 1, 2, 3, 4, 6, 7, 9, 10, 12, 13, 14, 15, 16, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 34, 35, 36, 37, 38, 39, 40, 41, 42, 44, 46, 48, 50, 51};
inline u32 preset_rank(u32 p) { for (u32 i = 0; i < kPresets; ++i) if (kPresetOrder[i] == p) return i; return 0; }

// (V2.0, John) METER: Anchor Arp's own bar, set by its own knob (no other pack needed), a bar's pulses at 96 a quarter
// note: 4/4 384 (0, the default and every older file's), 3/4 288, 5/4 480, 6/8 288, 7/8 336.
inline u32 meter_pulses(u32 m) { static const u16 kP[kMeters] = {384, 288, 480, 288, 336}; return kP[m < kMeters ? m : 0u]; }

struct Settings { u8 v[FCount]; };
// (V2.0, John, after Dragonfly's MORPH) MORPH: one knob from calm (0) through 10, the settings as they stand, to wild (20).
// Left, each of seven settings (density, accent, ratchet, oct jump, wander, groove, humanise) falls in proportion, to nothing
// at the end; right, each rises a part of the way to its top, the part (eighths of the way, kMorphW) set by the preset's kind:
// 0 driving, 1 glitchy, 2 groovy, 3 dreamy. The engine's copy only: the settings, and what the pages show, stay as set.
const u8 kMorphKind[kPresets] = {3, 0, 0, 0, 0, 2, 2, 0, 0, 0, 1, 1, 0, 0, 3, 0, 2, 0, 2, 3, 1, 3, 2, 3, 2, 1, 1, 3, 2, 3, 3, 3, 1, 2, 3, 1, 1, 2, 1, 2, 2, 3, 2, 2, 1, 2, 3, 2, 2, 3, 2, 3};
const u8 kMorphW[4][7] = {{5, 6, 5, 3, 1, 2, 1},    // driving
                          {3, 3, 8, 4, 3, 2, 3},    // glitchy
                          {4, 6, 2, 2, 2, 8, 4},    // groovy
                          {3, 1, 1, 3, 8, 1, 6}};   // dreamy
// (V2.0, John) the twelve presets at the top of the list have a MORPH of their own: the seven settings' shares, and a bass
// pattern for the calm end (d <= -6) and the wild end (d >= 6): 0 keeps the preset's. They are set from the numbers
// (tools: the five-position test) and not yet by ear.
struct MorphSet { u8 preset, w[7], calm, wild; };
const MorphSet kMorphSets[12] = {
    {0,  {5, 3, 4, 4, 4, 3, 4}, 3, 0},    // init: all round, the bass to quarters on calm
    {45, {2, 6, 3, 2, 2, 8, 4}, 0, 0},    // nitecity: the groove leads
    {8,  {3, 6, 8, 6, 2, 2, 1}, 0, 0},    // acid: ratchets and jumps, the accents
    {5,  {4, 8, 2, 1, 2, 8, 5}, 3, 0},    // house: accents and groove; calm four on the floor
    {33, {3, 4, 3, 2, 3, 6, 3}, 3, 0},    // munich: groove, calm quarters
    {49, {3, 1, 0, 3, 8, 1, 6}, 1, 2},    // bloom: wander and looseness; the bass one hit on calm, two on wild
    {47, {3, 6, 2, 2, 2, 3, 2}, 0, 0},    // ladder: accents
    {11, {3, 3, 8, 3, 2, 2, 2}, 0, 0},    // stutter: ratchets
    {17, {8, 6, 4, 2, 1, 2, 1}, 3, 20},   // gallop: wild opens the bass for the melody; calm quarters
    {43, {4, 3, 6, 4, 2, 2, 6}, 0, 0},    // orchard: ratchets and looseness
    {1,  {5, 6, 3, 3, 1, 2, 1}, 0, 0},    // trance: density and accents
    {14, {3, 1, 0, 3, 8, 1, 6}, 1, 3}};   // deep: wander and looseness; one hit on calm, quarters on wild
// (18 Dec 2026, John: the marker should move smoothly) MORPH turns in half steps: 0..40, kMorphMid (20) as set, so -10 to
// +10 is 40 clicks; d below is in half steps, -20..20.
const u32 kMorphMid = 20, kMorphN = 41;
inline u8 morphed(u32 v, i32 d, u32 n, u32 w) {   // d: -20..20 (half steps)
    const i32 top = static_cast<i32>(n) - 1, x = static_cast<i32>(v) > top ? top : static_cast<i32>(v);
    const i32 o = d < 0 ? (x * (20 + d) * 3277) >> 16 : x + (((top - x) * d * static_cast<i32>(w) * 410) >> 16);
    return static_cast<u8>(o < 0 ? 0 : o > top ? top : o);
}
inline void with_morph(Settings& s) {
    const i32 d = static_cast<i32>(s.v[FMorph]) - static_cast<i32>(kMorphMid);   // half steps
    if (!d) return;
    const u8* w = kMorphW[kMorphKind[s.v[FPreset] < kPresets ? s.v[FPreset] : 0u]];
    for (u32 k = 0; k < 12u; ++k) if (kMorphSets[k].preset == s.v[FPreset]) {
        w = kMorphSets[k].w;
        if (d <= -12 && kMorphSets[k].calm) s.v[FAnchor] = kMorphSets[k].calm;
        if (d >= 12 && kMorphSets[k].wild) s.v[FAnchor] = kMorphSets[k].wild;
    }
    static const u8 kOf[7] = {FDensity, FAccent, FRatchet, FJump, FWander, FGroove, FHuman};
    const u8 ratchet_was = s.v[FRatchet], jump_was = s.v[FJump];
    const u8 density_was = s.v[FDensity];
    for (u32 i = 0; i < 7u; ++i) s.v[kOf[i]] = morphed(s.v[kOf[i]], d, kFieldN[kOf[i]], w[i]);
    // (18 Dec 2026, John: "MORPH -10: no sounds") the calm end thins the notes but never to silence: at least a quarter of the
    // preset's density (and one step), so a preset that plays only melody still plays
    if (d < 0 && density_was > 0) {
        const u8 least = static_cast<u8>(((density_was + 3u) >> 2) > 0u ? ((density_was + 3u) >> 2) : 1u);
        if (s.v[FDensity] < least) s.v[FDensity] = least;
    }
    // (John, 18 Dec 2026: +10 played too many very short notes) wild ratchets rise to 60% at most (more only if set so)
    if (d > 0 && s.v[FRatchet] > 6u && s.v[FRatchet] > ratchet_was) s.v[FRatchet] = ratchet_was > 6u ? ratchet_was : 6u;
    // and wild octave jumps rise to 60% at most (more only if set so)
    if (d > 0 && s.v[FJump] > 6u && s.v[FJump] > jump_was) s.v[FJump] = jump_was > 6u ? jump_was : 6u;
    // and for every preset, whatever it has set: calm plays softer and longer, wild harder and shorter (a layer's velocity
    // as played only; a fixed one, and a "hold" length, are the player's own and stay)
    static const i8 kVelBy[21] = {-3, -3, -3, -2, -2, -2, -1, -1, -1, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2};
    static const i8 kLenBy[21] = {2, 2, 2, 2, 2, 1, 1, 1, 1, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, -1};   // (18 Dec) wild: one length shorter at most
    const u32 at = static_cast<u32>(d + 20) >> 1;
    for (u32 l = 0; l < 2u; ++l) {
        u8& v = s.v[l ? FMVel : FAVel];
        if (v <= 10u) { const i32 o = static_cast<i32>(v) + kVelBy[at]; v = static_cast<u8>(o < 0 ? 0 : o > 10 ? 10 : o); }
        u8& n = s.v[l ? FMLen : FALen];
        if (n < kLens - 1u) {   // (18 Dec) wild shortens no note below 50% (one already shorter stays as set)
            const i32 floor = n < 2u ? static_cast<i32>(n) : 2, o = static_cast<i32>(n) + kLenBy[at];
            n = static_cast<u8>(o < floor ? floor : o > static_cast<i32>(kLens) - 2 ? static_cast<i32>(kLens) - 2 : o);
        }
    }
}
static_assert(FCount <= 48, "anchorarp.bin holds 48 settings (SETTING_WORDS)");

inline void preset_into(Settings& s, u32 p) {
    if (p >= kPresets) p = 0;
    for (u32 f = 0; f < kFields; ++f) s.v[f] = kPreset[p][f];
    for (u32 f = 0; f < kFeelFields; ++f) s.v[FAccent + f] = kPresetFeel[p][f];   // (V2.0) the preset's feel too
    s.v[FPreset] = static_cast<u8>(p);
}
inline void defaults(Settings& s) {
    for (u32 f = 0; f < FCount; ++f) s.v[f] = 0;   // (19 Dec 2026: QUANTISE and CHORD HITS were left as found, so "hop*" stayed after PRESET's click) every value, then the ones below
    preset_into(s, 0); s.v[FHold] = HoldOff; s.v[FASound] = 0; s.v[FMSound] = 0; s.v[FMute] = MuteNone;
    s.v[FJKey] = 9; s.v[FJBars] = 6; s.v[FJStyle] = 0; s.v[FJAmount] = 10;   // A, 8 bars, pop, build (version 17: 50, a stage; 16's 70 played the same)
    s.v[FPlay] = PlayTape; s.v[FJChord] = 0; s.v[FRestart] = 0; s.v[FJProg] = 0; s.v[FJRoll] = 0; s.v[FJChange] = JChangeBar; s.v[FJMinor] = 0; s.v[FBassLow] = 0; s.v[FADrum] = 0; s.v[FMDrum] = 9;
    s.v[FAccent] = 0; s.v[FAType] = 0; s.v[FWander] = 0; s.v[FWRange] = 1; s.v[FGroove] = 0; s.v[FGLong] = 0; s.v[FStack] = 0; s.v[FClimb] = 0; s.v[FHoldKeys] = 0; s.v[FMeter] = 0; s.v[FAVel] = kVelPlayed; s.v[FMVel] = kVelPlayed; s.v[FMorph] = kMorphMid;   // (11) FEEL: all off   // (11) the kick (low F), the closed hat (low C#; FMDrum 0: as played, so keys from 1)
}
// Every value inside its range (a settings file from elsewhere, or nothing read).
inline bool valid(const Settings& s) {
    for (u32 f = 0; f < FCount; ++f) if (s.v[f] >= kFieldN[f]) return false;
    return true;
}
// Whether setting f is no longer the preset's (the page shows a *).
inline bool tweaked(const Settings& s, u32 f) {
    const u32 p = s.v[FPreset] < kPresets ? s.v[FPreset] : 0;
    if (f >= FAccent && f < FAccent + kFeelFields) return s.v[f] != kPresetFeel[p][f - FAccent];   // (V2.0) FEEL: the preset's too
    return f < kFields && s.v[f] != kPreset[p][f];
}

inline u32 hash(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline u32 dice(u32 seed, u32 pos, u32 salt) { return hash(seed * 0x9e3779b9u + pos * 0x85ebca6bu + salt * 0xc2b2ae35u); }
inline u32 xorshift(u32& r) { if (!r) r = 0x2545f491u; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
// (V2.0, John, after Arpeggio Lab) RANDOM, PRESET's click: the pattern, shape, lengths, variation and feel rolled
// within musical bounds; a layer SOLO leaves out keeps its own. Rate, steps, hold, sounds, magic and velocity stay.
inline u32 roll_in(u32& r, u32 lo, u32 hi) { return lo + umod(xorshift(r), hi - lo + 1u); }
inline void randomise(Settings& s, u32& r) {
    const bool bass = s.v[FMute] != MuteBass, melody = s.v[FMute] != MuteMelody;
    if (bass) { s.v[FAnchor] = static_cast<u8>(roll_in(r, 1, kAnchors - 1u)); s.v[FALen] = static_cast<u8>(roll_in(r, 1, 7)); }
    if (melody) {
        s.v[FShape] = static_cast<u8>(roll_in(r, 0, kShapes - 1u)); s.v[FDensity] = static_cast<u8>(roll_in(r, 8, 20));
        s.v[FMLen] = static_cast<u8>(roll_in(r, 1, 6)); s.v[FShift] = (xorshift(r) & 3u) ? kShiftN / 2u : static_cast<u8>(roll_in(r, kShiftN / 2u - 2u, kShiftN / 2u + 2u));
        s.v[FWander] = static_cast<u8>((xorshift(r) & 1u) ? 0u : roll_in(r, 1, 8)); s.v[FWRange] = static_cast<u8>(roll_in(r, 0, 3));
        s.v[FClimb] = static_cast<u8>((xorshift(r) & 1u) ? 0u : roll_in(r, 1, 6)); s.v[FStack] = static_cast<u8>((xorshift(r) & 3u) ? 0u : roll_in(r, 1, 2));
    }
    s.v[FRatchet] = static_cast<u8>(roll_in(r, 0, 6)); s.v[FJump] = static_cast<u8>(roll_in(r, 0, 6)); s.v[FHuman] = static_cast<u8>(roll_in(r, 0, 6));
    s.v[FRType] = static_cast<u8>(roll_in(r, 0, kRTypes - 1u)); s.v[FJType] = static_cast<u8>(roll_in(r, 0, kJTypes - 1u));
    s.v[FAccent] = static_cast<u8>(roll_in(r, 0, 12)); s.v[FAType] = static_cast<u8>(roll_in(r, 0, 4));
    s.v[FGroove] = static_cast<u8>((xorshift(r) & 1u) ? 0u : roll_in(r, 1, 8)); s.v[FGLong] = static_cast<u8>(roll_in(r, 0, 2));
}
inline u32 preset_seed(u32 p) { return p ? hash(0x5eed0000u + p) : 0x1234567u; }

const u8 kNone = 0xff;   // a voice that sounds nothing
enum { EvOff = 0, EvOn = 1 };
struct Ev { u8 what, pitch, velocity, role; };   // role: a note on's, for the link (aalink.h), else 0
struct Hit { u8 voice, pitch, velocity, role; u16 at, gate; u8 stack_n, stack[2]; };   // stack (11): STACK's other notes   // voice 0 anchor, 1 movement; gate 0 holds; role as Ev's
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
    Down down[8]; u32 down_n;      // keys held now, by key number, with the note each began as
    u8 sounding[2];                // the pitch each voice plays, kNone silent
    u16 off_at[2];                 // pulses until a voice's gate closes (0: none pending)
    u32 running, velocity;
    u32 anchor_vel;                // (V2.0) the anchor's last note's velocity (its layer's VELOCITY), for a bass moved under it
    u32 pos, sub, len;             // the step in the loop, pulses into it, this step's length
    u32 moves;                     // movement notes since the loop began
    u32 loops;                     // passes of the loop (0..7), for the anchor's notes
    u32 seed, rng, walk;
    u32 last_anchor;
    u32 bass_low;                  // (11) FBassLow: the anchor plays from the lowest key held, no root found
    u32 hit_n; Hit hits[8];
    u32 out_n; Ev out[24];         // notes to send, taken by the caller after each call
    u32 flags;                     // the step now, for the page: bit 0 anchor, 1 movement, 2 ratchet, 3 jump, 4 mute
    u32 played_pos;                // the step that played last
    u32 following;                 // the chord is the song's (follow.h), not held keys
    u32 notes;                     // notes played, for the page and the log
    u8 bass[8]; u32 bass_n, bass_sure;   // (version 17) the notes the anchor uses (bass_of), and whether they are a clear chord's
    u32 wait;                      // (version 17) a new chord's first step is the caller's to play, once the whole chord is down
    u8 lifted[8]; u32 lifted_n;    // (version 18) latch: notes let go while other keys stayed down (press drops them)
    u32 rest_left;                 // (11) GROOVE: steps the melody rests under a long note
    u32 pulse_us;                  // (18 Dec 2026) microseconds a pulse at the tempo now (0: not known), for the ratchets' floor
    u32 climb;                     // (11) CLIMB: passes of the pattern, 0..11
    u8 latched[8]; u32 latched_n;  // (11, John) latch: the chord latched before a new first key, until it is known whether one key (a transpose) or a chord came
    u8 stacked[2]; u32 stacked_n, stack_v;   // (11) STACK: the other notes sounding, and on which voice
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
// (11) WANDER: pitch moved by `by` notes of the scale of root (0..11), major or minor; a pitch off the scale first
// snaps down to it. The pitch is kept above 0 by octaves.
inline i32 scale_step(i32 pitch, u32 root, bool minor, i32 by) {
    static const u8 kMaj[7] = {0, 2, 4, 5, 7, 9, 11}, kMin[7] = {0, 2, 3, 5, 7, 8, 10};
    const u8* sc = minor ? kMin : kMaj;
    const i32 rel = pitch - static_cast<i32>(root) + 120;   // 120: ten octaves, so it is never below 0
    u32 pc;
    const u32 oct = udivmod(static_cast<u32>(rel), 12u, &pc);
    u32 d = 0;
    for (u32 i = 0; i < 7; ++i) if (sc[i] <= pc) d = i;
    i32 deg = static_cast<i32>(oct * 7u + d) + by;
    if (deg < 0) deg = 0;
    u32 dm;
    const u32 o2 = udivmod(static_cast<u32>(deg), 7u, &dm);
    return static_cast<i32>(o2 * 12u + sc[dm]) + static_cast<i32>(root) - 120;
}
// (11) ACCENT: whether the step is one of the loud ones
// (V2.0, John) beats and offbeats by TIME SIG (meter, FMeter), counted on the steps as before: x/4 a beat every 4 steps,
// the offbeat halfway; 6/8 a beat every 6 (1 and 4 in eighths), 7/8 beats of 4, 4 and 6 steps (2+2+3 in eighths), each
// offbeat halfway through its beat.
inline bool accented(u32 type, u32 pos, u32 seed, u32 meter = 0) {
    if ((type == 0 || type == 1) && (meter == 3u || meter == 4u)) {
        const u32 off = type == 1 ? 1u : 0u;
        if (meter == 3u) return umod(pos, 6u) == off * 3u;
        const u32 at = umod(pos, 14u);
        return off ? (at == 2u || at == 6u || at == 11u) : (at == 0u || at == 4u || at == 8u);
    }
    switch (type) {
    case 0: return (pos & 3u) == 0;
    case 1: return (pos & 3u) == 2;
    case 2: return umod(pos, 3u) == 0;
    case 3: return (pos & 1u) == 0;
    }
    return (dice(seed, pos, 8) & 1u) != 0;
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

// (V2.0, John) TIME SIG turned from meter `was` to s's: STEPS that made exactly one bar of the old meter (at the rate's
// step, swung steps taken in pairs) becomes one bar of the new one, if that is a whole number of steps and STEPS can be
// it. Any other STEPS is the player's own choice and stays.
inline void meter_turn(Settings& s, u32 was) {
    const u32 r = s.v[FRate], step = r < kStraight ? kRatePulses[r] : kSwingBase[udiv(r - kStraight, kSwings)];
    u32 rest;
    const u32 old_steps = udivmod(meter_pulses(was), step, &rest);
    if (rest || 4u + s.v[FSteps] != old_steps) return;
    const u32 steps = udivmod(meter_pulses(s.v[FMeter]), step, &rest);
    if (rest || steps < 4u || steps > 3u + kSteps) return;
    s.v[FSteps] = static_cast<u8>(steps - 4u);
}

// The notes the anchor plays from, low to high (version 17, from Dragonfly; John: C F A is an F chord, the bass should
// be F). A major or minor triad, or one with a seventh, held in an inversion starts from its root, put under the chord.
// Anything else starts from its lowest note: fewer than three notes, a chord with no clear root, a sixth (C E G A, which
// is also Am7), and a chord over a bass note held more than an octave below the rest. Unlike Dragonfly's, the notes are
// not moved to an octave of their own: the anchor stays where the keys are played. True: a chord with a clear root.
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
    return sure;
}

// What step pos holds for this chord and seed. `moves` is the movement's count so far (it moves on when the step moves).
// The anchor plays from `bass` (bass_of), the movement from the chord.
inline StepPlan plan_step(const u8* chord, u32 n, const u8* bass, u32 bn, u32 seed, u32 loops, const Settings& s, u32 pos, u32& moves, u32& rng,
                          u32& walk, u32 last_anchor, bool two_voices, u32 climb = 0) {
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
        // (John, 18 Dec 2026: the bass barely changed on wild) from +5 on, now and then an anchor note off the bar's first
        // step plays the root's fifth or the octave above instead: chord tones only, so the bass stays rooted but moves
        // (10% at +5, 35% at +10); calm leaves it as it is
        const i32 md = static_cast<i32>(s.v[FMorph]) - static_cast<i32>(kMorphMid);
        if (md >= 10 && pos && umod(dice(seed, pos, 11), 100u) < static_cast<u32>((md * 5 >> 1) - 15)) {
            const i32 root = ladder(bass, bn, 0) + 12 * a_oct;
            bool flat5 = false, has5 = false;
            for (u32 i = 0; i < n; ++i) { const u32 iv = umod(static_cast<u32>(chord[i] + 120 - root), 12u); flat5 = flat5 || iv == 6u; has5 = has5 || iv == 7u; }
            const bool fifth = (dice(seed, pos, 12) & 1u) && (has5 || !flat5);
            p.pitch = root + (fifth ? 7 : 12);
        }
    } else if (moves_at(s, pos, steps)) {
        p.section = 1;
        p.index = static_cast<u8>(shape_index(s.v[FShape], moves++, n, rng, walk));
        p.pitch = ladder(chord, n, p.index) + 12 * m_oct;
        const u32 wander = s.v[FWander] * 5u;   // (11) WANDER: a step off the chord, in its scale
        if (wander && umod(dice(seed, pos, 5), 100u) < wander) {
            const u32 root = umod(bn ? bass[0] : chord[0], 12u);
            bool minor = false, major = false;
            for (u32 i = 0; i < n; ++i) { const u32 iv = umod(chord[i] + 12u - root, 12u); minor = minor || iv == 3u; major = major || iv == 4u; }
            const i32 by = 1 + static_cast<i32>(umod(dice(seed, pos, 6), s.v[FWRange] + 1u));
            p.pitch = scale_step(p.pitch, root, minor && !major, (dice(seed, pos, 7) & 1u) ? by : -by);
        }
        if (m_oct == 0 && static_cast<u32>(fold(p.pitch)) == last_anchor && two_voices) p.pitch += 12;
    } else {
        return p;
    }
    if (s.v[FClimb]) {   // (11) CLIMB: the pass's scale notes up or down
        const u32 c = s.v[FClimb], span = c <= 3u ? c + 1u : c - 2u, deg = umod(climb, span);
        if (deg) {
            const u32 root = umod(bn ? bass[0] : chord[0], 12u);
            bool minor = false, major = false;
            for (u32 i = 0; i < n; ++i) { const u32 iv = umod(chord[i] + 12u - root, 12u); minor = minor || iv == 3u; major = major || iv == 4u; }
            p.pitch = scale_step(p.pitch, root, minor && !major, c <= 3u ? static_cast<i32>(deg) : -static_cast<i32>(deg));
        }
    }
    const u32 ramount = s.v[FRatchet] * 5u;
    const bool r_mel = s.v[FRType] >= kRTypeBase, j_mel = s.v[FJType] >= kJTypeBase;   // (V2.0) the melody only
    if (ramount && !(r_mel && p.section == 0) && umod(dice(seed, pos, 1), 100u) < ramount) {
        u32 t = umod(s.v[FRType], kRTypeBase);
        if (t >= 6u) t = t - 6u + (dice(seed, pos, 8) & 1u);   // (V2.0) mixed: one of two, each step its own
        p.arp = t >= 4 ? 1 : 0;   // (25) mute, x2, x3, x4, x2 arp, x3 arp
        p.reps = static_cast<u8>(t == 0 ? 0u : t >= 4 ? t - 2u : t + 1u);
    }
    // Oct Jump on any step played (until version 16, only on a ratcheted one)
    const u32 jamount = s.v[FJump] * 5u;
    if (jamount && !(j_mel && p.section == 0) && umod(dice(seed, pos, 2), 100u) < jamount) {
        i32 oc = kJumps[umod(s.v[FJType], kJTypeBase)][dice(seed, pos, 3) & 3u];
        // (John, 18 Dec 2026: the bass leapt from C1 to C4 on wild) the anchor's jump is one octave at most once MORPH is wild
        if (p.section == 0 && s.v[FMorph] > kMorphMid) oc = oc > 1 ? 1 : oc < -1 ? -1 : oc;
        p.pitch += 12 * oc;
        p.jumped = 1;
    }
    return p;
}

inline bool in(const u8* list, u32 n, u32 note) { for (u32 i = 0; i < n; ++i) if (list[i] == note) return true; return false; }
inline void put(Engine& e, u32 what, u32 pitch, u32 velocity, u32 role = 0) {
    if (e.out_n >= 24) return;
    Ev& v = e.out[e.out_n++];
    v.what = static_cast<u8>(what); v.pitch = static_cast<u8>(pitch); v.velocity = static_cast<u8>(velocity); v.role = static_cast<u8>(role);
}
inline void voice_off(Engine& e, u32 v) {
    if (e.stacked_n && e.stack_v == v) { for (u32 i = 0; i < e.stacked_n; ++i) put(e, EvOff, e.stacked[i], 0); e.stacked_n = 0; }
    if (e.sounding[v] != kNone) put(e, EvOff, e.sounding[v], 0);
    e.sounding[v] = kNone;
    e.off_at[v] = 0;
}
// A voice is a mono line: its own note ends first, and the other voice lets go of the same pitch (the base refuses a
// note on for a pitch the pack already sounds).
inline void voice_on(Engine& e, u32 v, u32 pitch, u32 velocity, u32 gate, u32 role = 0, const u8* stack = 0, u32 stack_n = 0) {
    voice_off(e, v);
    if (e.sounding[1 - v] == pitch || (e.stacked_n && in(e.stacked, e.stacked_n, pitch))) voice_off(e, 1 - v);
    put(e, EvOn, pitch, velocity, role);
    for (u32 i = 0; i < stack_n && i < 2u; ++i) {   // (11) STACK: the other notes, on this voice, none twice
        const u32 q = stack[i];
        if (q == pitch || q == e.sounding[1 - v] || in(e.stacked, e.stacked_n, q)) continue;
        put(e, EvOn, q, velocity, role);
        e.stacked[e.stacked_n++] = static_cast<u8>(q);
        e.stack_v = v;
    }
    e.sounding[v] = static_cast<u8>(pitch);
    e.off_at[v] = static_cast<u16>(gate > 65535u ? 65535u : gate);
}
// The movement takes the second voice when the chord has two notes or more, so an anchor note rings on under it.
inline u32 voice_of(const Engine& e, u32 section) { return section == 1 && e.chord_n >= 2 ? 1u : 0u; }

inline void build_step(Engine& e, const Settings& s) {
    e.hit_n = 0;
    e.flags = 0;
    const bool resting = e.rest_left != 0;   // (11) GROOVE: a long melody note still sounds
    if (e.rest_left) --e.rest_left;
    if (!e.chord_n) return;
    const u32 len = e.len;
    const StepPlan p = plan_step(e.chord, e.chord_n, e.bass_n ? e.bass : e.chord, e.bass_n ? e.bass_n : e.chord_n, e.seed, e.loops, s, e.pos, e.moves, e.rng, e.walk, e.last_anchor,
                                 e.chord_n >= 2, e.climb);
    if (p.section == 2) return;
    if (p.section == 1 && resting) return;
    if (p.section == 0) e.last_anchor = static_cast<u32>(fold(p.pitch));
    // (John, 18 Dec 2026: ratchets sounded bad at 120 bpm) a ratchet's hits are never closer than kRatchetMinUs: at the
    // tempo now, fewer hits in the step (x4 to x3 to x2, or one note), so a quick tempo or rate plays fewer repeats
    u32 reps = p.reps;
    while (reps > 1u && e.pulse_us && e.len * e.pulse_us < kRatchetMinUs * reps) --reps;
    e.flags |= p.section ? 2u : 1u;
    if (reps == 0) { e.flags |= 16u; return; }
    if (reps > 1) e.flags |= 4u;
    if (p.jumped) e.flags |= 8u;
    const u32 human = s.v[FHuman] * 5u;
    i32 vel = layer_velocity(s.v[p.section ? FMVel : FAVel], static_cast<i32>(e.velocity));   // (V2.0) the layer's VELOCITY
    if (p.section == 1 && s.v[FMVel] <= 10u) vel = (vel * 7) >> 3;   // as played: the melody a little under the bass
    u32 late = 0;
    if (human) {
        const u32 r = xorshift(e.rng);
        const i32 wobble = static_cast<i32>(r & 63u) - 32;
        const u32 mag = udiv(static_cast<u32>(wobble < 0 ? -wobble : wobble) * human, 100u);
        vel += wobble < 0 ? -static_cast<i32>(mag) : static_cast<i32>(mag);
        late = udiv(umod(r >> 8, (len >> 2) + 1u) * human, 100u);
    }
    const u32 accent = s.v[FAccent] * 5u;   // (11) ACCENT: the chosen steps louder, the others softer
    if (accent && vel > 0) {
        if (accented(s.v[FAType], e.pos, e.seed, s.v[FMeter])) vel += static_cast<i32>(udiv(static_cast<u32>(127 - (vel < 127 ? vel : 127)) * accent, 100u));
        else vel -= static_cast<i32>(udiv(static_cast<u32>(vel) * accent, 200u));
    }
    if (vel < 1) vel = 1;
    if (vel > 127) vel = 127;
    const u32 part = udiv(len, reps);
    u32 span = len;   // (11) GROOVE: now and then a melody note lasts 2, 4 or 8 steps
    const u32 groove = s.v[FGroove] * 5u;
    if (p.section == 1 && reps == 1 && groove && umod(dice(e.seed, e.pos, 9), 100u) < groove) {
        const u32 steps = 2u << s.v[FGLong];
        e.rest_left = steps - 1u;
        span = len * steps;
    }
    const u32 gate = gate_of(s.v[p.section ? FMLen : FALen], reps > 1 ? part : span);
    const u8* from = p.section || !e.bass_n ? e.chord : e.bass;
    const u32 from_n = p.section || !e.bass_n ? e.chord_n : e.bass_n;
    const i32 base = ladder(from, from_n, p.index);
    // (19 Dec 2026, John) CHORD HITS: this share of the melody's steps (fixed by the roll, as GROOVE's) plays the chord's next two notes with it, whatever STACK says
    u32 stack_k = s.v[FStack];
    if (p.section == 1 && s.v[FChordHit] && umod(dice(e.seed, e.pos, 21), 100u) < s.v[FChordHit] * 5u) stack_k = 2;
    for (u32 j = 0; j < reps && e.hit_n < 8; ++j) {
        Hit& h = e.hits[e.hit_n++];
        i32 pitch = p.pitch;
        if (p.arp && j) pitch = ladder(from, from_n, p.index + j) + (p.pitch - base);
        h.voice = p.section;
        // the note's role for the link (aalink.h): Anchor Arp's, movement or anchor, a ratchet's repeat, a ratcheted step, a jump
        h.role = static_cast<u8>(1u | (p.section ? 2u : 0u) | (j ? 4u : 0u) | (reps > 1 ? 8u : 0u) | (p.jumped ? 16u : 0u));
        h.pitch = static_cast<u8>(fold(pitch));
        const i32 soft = (vel * 13) >> 4;
        h.velocity = static_cast<u8>(j ? (soft < 1 ? 1 : soft) : vel);
        h.at = static_cast<u16>(j * part + (j ? 0 : late));
        u32 g = gate;
        const u32 nine = udiv(part * 9u, 10u), most = nine < 1 ? 1 : nine;
        if (reps > 1 && (g == 0 || g > most)) g = most;
        h.gate = static_cast<u16>(g > 65535u ? 65535u : g);
        h.stack_n = 0;
        const i32 octs = static_cast<i32>(udiv(static_cast<u32>(p.pitch - base + 126), 12u)) * 12 - 120;   // the octaves only, not WANDER's step
        for (u32 k = 1; p.section == 1 && k <= stack_k && k <= 2u; ++k)   // (11) STACK: the chord's next notes up
            h.stack[h.stack_n++] = static_cast<u8>(fold(ladder(from, from_n, p.index + (p.arp ? j : 0u) + k) + octs));
    }
}

// Everything stops: both voices end, the chord empties. The keys still held stay known, so their ups find them.
inline void stop(Engine& e) {
    voice_off(e, 0); voice_off(e, 1);
    e.chord_n = 0; e.running = 0; e.hit_n = 0; e.flags = 0; e.following = 0; e.wait = 0; e.bass_n = 0; e.bass_sure = 0; e.lifted_n = 0; e.rest_left = 0; e.latched_n = 0;
}
// As stop, sending nothing: the base ends the pack's notes itself after a sequencer's stop.
inline void forget(Engine& e) {
    e.sounding[0] = e.sounding[1] = kNone; e.off_at[0] = e.off_at[1] = 0; e.stacked_n = 0; e.rest_left = 0;
    e.chord_n = 0; e.down_n = 0; e.running = 0; e.hit_n = 0; e.flags = 0; e.following = 0; e.wait = 0; e.bass_n = 0; e.bass_sure = 0; e.lifted_n = 0;
}

inline void start_loop(Engine& e, const Settings& s) {
    e.pos = 0; e.sub = 0; e.moves = 0; e.walk = 0; e.loops = 0; e.rest_left = 0; e.climb = 0;
    e.len = step_length(s, 0);
    e.running = 1;
}

// One pulse.
// (11, John) latch's transpose: once the fingers are down (the wait over), one key alone takes the latched chord with it,
// its root (bass_of, or the lowest note on BASS NOTE lowest) on the key; more keys are a new chord.
inline void rebass(Engine& e, bool fresh, bool down);
inline void insert(u8* list, u32& n, u32 note);
inline void latch_transpose(Engine& e) {
    const u32 n = e.latched_n;
    e.latched_n = 0;
    if (e.chord_n != 1 || n < 2) return;
    u8 b[8];
    if (!e.bass_low) bass_of(e.latched, n, b);
    const i32 root = e.bass_low ? e.latched[0] : b[0], by = static_cast<i32>(e.chord[0]) - root;
    for (u32 i = 0; i < n; ++i) { const i32 p = static_cast<i32>(e.latched[i]) + by; if (p < 0 || p > 127) return; }
    e.chord_n = 0;
    for (u32 i = 0; i < n; ++i) insert(e.chord, e.chord_n, static_cast<u32>(static_cast<i32>(e.latched[i]) + by));
    e.bass_n = 0;
    rebass(e, true, true);
}
inline void tick(Engine& e, const Settings& s) {
    if (e.latched_n && !e.wait) latch_transpose(e);
    if (e.running && hold_off(s.v[FHold]) && e.down_n == 0 && !e.following) stop(e);   // hold off: no key held, nothing plays
    if (!e.running || !e.chord_n) return;
    for (u32 v = 0; v < 2; ++v)
        if (e.off_at[v] && --e.off_at[v] == 0) voice_off(e, v);
    if (e.sub == 0) { build_step(e, s); e.played_pos = e.pos; }
    for (u32 i = 0; i < e.hit_n; ++i) {
        const Hit& h = e.hits[i];
        if (h.at != e.sub) continue;
        if (h.voice == 0) e.anchor_vel = h.velocity;
        voice_on(e, voice_of(e, h.voice), h.pitch, h.velocity, h.gate, h.role, h.stack, h.stack_n);
        ++e.notes;
    }
    if (++e.sub >= e.len) {
        e.sub = 0;
        const u32 steps = steps_of(s);
        e.pos = e.pos + 1 >= steps ? 0 : e.pos + 1;
        if (e.pos == 0) { e.moves = 0; e.walk = 0; e.loops = (e.loops + 1u) & 7u; e.climb = e.climb + 1u >= 12u ? 0u : e.climb + 1u; }
        e.len = step_length(s, e.pos);
    }
}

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

// The chord changed: the anchor's notes with it (version 17, from Dragonfly). A chord with a clear root always takes
// over. One without does only from nothing or from another without: fingers lifting, or landing before the last
// chord's are up, leave the bass be. A bass note already sounding moves at once if the last finger down changed it.
inline void rebass(Engine& e, bool fresh, bool down) {
    if (!e.chord_n) { e.bass_n = 0; e.bass_sure = 0; return; }
    u8 b[8];
    bool sure;
    if (e.bass_low) { for (u32 i = 0; i < e.chord_n; ++i) b[i] = e.chord[i]; sure = true; }   // (11, John) as held: C F A's bass is C
    else sure = bass_of(e.chord, e.chord_n, b);
    if (!fresh && e.bass_n && !sure && (e.bass_sure || !down)) return;
    const i32 by = e.bass_n ? static_cast<i32>(b[0]) - e.bass[0] : 0;
    for (u32 i = 0; i < e.chord_n; ++i) e.bass[i] = b[i];
    e.bass_n = e.chord_n; e.bass_sure = sure;
    if (!fresh && down && by && e.running && !e.wait && (e.flags & 1u) && e.sounding[0] != kNone && e.off_at[0]) {
        voice_on(e, 0, static_cast<u32>(fold(e.sounding[0] + by)), e.anchor_vel ? e.anchor_vel : e.velocity, e.off_at[0], 1u);
        e.last_anchor = e.sounding[0];
    }
}

// `gather`: pulses to wait before a new chord's first step (the caller counts them down and plays it: version 17).
// `keep` (18 Dec 2026, John): a chord quantised onto the grid takes over where the pattern is, rather than starting it again from step 1.
inline void press(Engine& e, const Settings& s, i32 key, u32 note, u32 velocity, u32 gather = 0, bool keep = false) {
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
    if (mode == Latch && none_down && !was_empty) {
        // (11, John) a key alone moves the latched chord to it (its root on the key); a new chord replaces it
        e.latched_n = 0;
        if (gather && e.chord_n >= 2) { for (u32 i = 0; i < e.chord_n; ++i) e.latched[i] = e.chord[i]; e.latched_n = e.chord_n; }
        e.chord_n = 0; restart = !keep;
    }
    if (mode == Latch && !none_down) {   // (version 18) a key moved while others stay down: the keys let go leave the chord
        for (u32 i = 0; i < e.lifted_n; ++i) {
            bool held = false;
            for (u32 k = 0; k < e.down_n; ++k) held = held || e.down[k].note == e.lifted[i];
            if (!held) erase(e.chord, e.chord_n, e.lifted[i]);
        }
    }
    if (mode == Latch) e.lifted_n = 0;
    if (s.v[FRestart] == 4u && e.running) restart = true;   // (V2.0, John) PATTERN RESET on chord: every new key, step 1
    insert(e.chord, e.chord_n, note);
    const bool fresh = was_empty || restart || !e.running;
    if (fresh) e.wait = gather;
    rebass(e, fresh || e.wait != 0, true);
    if (fresh) {
        e.velocity = velocity ? velocity : 100;
        if (was_empty || !e.running) { voice_off(e, 0); voice_off(e, 1); }
        start_loop(e, s);
        if (!e.wait) tick(e, s);   // the first step plays at once (or once the whole chord is down)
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
    // (version 18) latch: a key let go while others are still down is noted, and leaves the chord if another key goes
    // down before the last comes up (C E G held, E and G moved to F and A, gives C F A, John 16 Dec 2026). Keys let go
    // one by one with none pressed after them stay latched, all of them.
    if (mode == Latch) {
        if (e.down_n > 0) insert(e.lifted, e.lifted_n, note);
        else e.lifted_n = 0;
    }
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
