// Anchor Arp for the OP-1 Field: a sequencer of its own (level 5 of open-field's base), the OP-XY player's anchor and
// movement arpeggiator. It changes no place of the firmware and names no address of it.
//
// What the owner meets:
//   `anchorarp` at the end of the synth's list of sequencers. Hold a chord: a sparse anchor pattern keeps the pulse on
//   the chord's low notes, a movement arpeggio fills the steps the anchor leaves free, and ratchets, mutes and octave
//   jumps vary some steps, picked by a seed so the variation repeats every loop.
//   Its page, in place of the sequencer's screen, drawn as the OP-XY's: a two-row header, then a light show (from
//   version 16, in place of the swamp reeds): two strings of fairy lights, the anchor's notes on the low one and the
//   movement's on the high one; or the lanes. The four knobs, in columns as on the OP-XY:
//     MAIN:     preset   | hold   | steps   | rate      shift: play   | mute  | pattern reset (under steps) | page
//     ANCHOR:   pattern  | length | octave  | sound     shift: -      | -     | voice (dragonfly duo) | page
//     MOVE:     move     | length | octave  | sound     shift: shape  | shift | voice (dragonfly duo) | page
//     VARY:     ratchet  | oct jump | humanize | roll (a dice: the seed)   shift: rt type | jmp type | - | page
//     JOURNEY:  key      | bars   | style   | evolve    shift: progression | chord length | chords | page  (only while hold is journey)
//   Hold shift and turn the red knob for the page (the picker over the scene). The knobs' clicks turn no page,
//   but HOLD's, set to journey, goes to JOURNEY (version 23). The page's name is at the foot's right.
//   Hold "journey" (Anchor Arp 16): while the tape plays and no key is held, the chord is the bar's of the journey's loop
//   (journey.h: 2 to 16 bars from the tape's start in a key and style, the chord opening up, the energy building, the
//   key lifting, by how far the journey goes), and the bar's settings (density, ratchets, jumps) are the journey's. Holding shift shows the shift row in the header.
//   A Sound and M Sound: each layer plays on the sound the unit is on ("this"), or on synth 1-8 or drum 1-8 as one of
//   the base's extra sounds (base 59), mixed into the unit's own so the tape records it. Mute: none, or one layer, to
//   record them on two tracks from the same seed.
//   A Voice and M Voice (Anchor Arp 15): where a layer plays on a synth sound riding dragonfly duo (Dragonfly's lean
//   two-sound engine), which of the duo's sounds it plays. Anchor Arp asks over its link and Dragonfly sets the duo's
//   own ANCHOR or MOVE knob, so the choice is kept in that sound (duolink.h).
//   The keys: every key is a chord note but the last (top E), which clears held and latched notes (31: the view is
//   MAIN's shift row, the white knob's click; a new seed is VARY's ROLL). The help key: help, in which a key or a
//   knob shows what it does (keys don't play); the help key again leaves it.
//   Stopping the tape (the stop key while it plays) lets go of held and latched notes, as the last key does, when no
//   key is down.
//   Its settings, seed and view are kept in anchorarp.bin, in a folder the computer does not see.
//
// The threads. `key` may come on the audio thread, `tick` on the sequencer thread, `run` and `octave` on the key thread;
// the engine (arp.h) is changed only inside op1f_mask sections, and the notes it asks for are sent after each section.
// The input function counts knob steps in single words; the frame function applies them, keeps the file and paints.
//
// No runtime: no struct is copied whole (a copy can compile to a call of memcpy, which the base does not offer, and the
// loader would leave the pack out), and nothing divides by / or % but by powers of two (aa::udiv, gfx::sdiv).

#include "build_r6e_card.h"
#include "arp.h"
#include "captions.h"
#include "gfx.h"
#include "aalink.h"
#include "duolink.h"
#include "follow.h"
#include "journey.h"
#include "digits.h"   // (18 Dec 2026) the big digits of the save box (as copy+paste's count)

using aa::u32;
using aa::i32;
using aa::u8;

enum { FOLDER = 0, ASK = 0, SETTLE_MS = 1000, LOG_PERIOD = 1024 };
enum { FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, TICK_LEVEL_5 = 32, KEY_LEVEL_5 = 32, MODE_TAPE = 2 };
// tape automation paints its level view over the tape screen after every pack: a box of ours over the tape asks it to
// leave that out for the frame (as Copy Paste does). "anchorarp.pack" sorts before "tape automation.pack". Weak: 0 without it.
#ifndef OP1F_HOST
extern "C" unsigned __attribute__((weak)) op1f_tape_auto_draw(unsigned what, unsigned frame) asm("op1f_tape_auto_draw");
#else
static unsigned (*const op1f_tape_auto_draw_p)(unsigned, unsigned) = 0;
#define op1f_tape_auto_draw (*op1f_tape_auto_draw_p)
#endif
enum { KEY_HELP = 0, CLICK_FIRST = 54, CLICK_LAST = 57, KEY_T1 = 6, KEY_T4 = 9 };
enum { LOW_KEY = 0, SEED_KEY = 22, LAST_KEY = 23 };
// The file: magic, version, the settings (5 words from version 3: 4 before it), the seed, the view.
// Version 1: views 0 colour, 1 grey, 2 lanes. Versions 1 and 2 hold 16 settings in 8 words in all.
// Version 3 (Anchor Arp 11 to 15): 9 words, 5 of settings. Version 4 (from 16): 6 words of settings (the journey's four).
enum { FILE_MAGIC = 0x50524141u /* "AARP" */, FILE_VERSION = 13, FILE_WORDS = 16, OLD_FILE_WORDS = 8, SETTING_WORDS = 12, V10_FILE_WORDS = 15, V10_SETTING_WORDS = 11,   // 11 (V2.0): the velocities
       V9_FILE_WORDS = 12, V9_SETTING_WORDS = 8,   // 10 (11, John): FEEL
       V6_FILE_WORDS = 11, V6_SETTING_WORDS = 7,
       V3_FILE_WORDS = 9, V3_SETTING_WORDS = 5, V4_FILE_WORDS = 10, V4_SETTING_WORDS = 6 };   // 5: play and chord (16)
enum { VIEW_LIGHTS = 0, VIEW_LANES = 1, VIEW_CITY = 2, VIEW_MORPH = 4, VIEW_FIREWORKS = 5, VIEWS = 6 };   // (V2.0, John) MORPH, the first view   // (0 was the reeds before version 16; 2, 3 new in 16)
// The page's two bands, each painted whole when it changes: the header, one row as the OP-1's own pages, and the scene
// below it down to the bottom.
enum { HEAD_BOTTOM = 54, SCENE_TOP = 54, GROUND = 194, SCREEN_H = 224, LAKE = 172 };   // (LAKE: the Lights view's waterline, 18 Dec 2026 a taller lake)

static const char LOG_FILE[] = "op1f/anchorarp.cpp";
static const char SAVED[] = "anchorarp.bin";

// The OP-XY page's palette (gen_panel.py), and the OP-1's four knob colours for the header's marks.
#define C(hex) OP1F_COLOUR(((hex) >> 16) & 0xff, ((hex) >> 8) & 0xff, (hex) & 0xff)
static const unsigned PBLACK = C(0x000000), P1 = C(0x151515), P2 = C(0x262626), P3 = C(0x3a3a3a), P4 = C(0x5a5a5a),
                      PWHITE = C(0xffffff), PBLUE_DIM = C(0x1d4c7a), PBLUE = C(0x3d9bff), PLILAC_DIM = C(0x3d2f66),
                      PLILAC = C(0xa98bff), PORANGE_DIM = C(0x6b2e12), PORANGE = C(0xff6a2a), PGREEN_DIM = C(0x4f7a3a),
                      PGREEN = C(0xb8e070), PRED = C(0xe8203c), PBROWN_DIM = C(0x7a5030), PBROWN = C(0xe09a58);
static const unsigned T_TITLE = C(0xcbcbcb), T_HELP = C(0xe0e0e0);
// (V2.0, John, after Arpeggio Lab: a layer always the same colour) the bass amber, the melody lilac: the scenes' warm and
// cool families' leads (the strings' flash), the lanes' cells, the BASS and MELODY names and the melody-only M
static const unsigned PBASS = C(0xffb02e), PBASS_DIM = C(0x6b4a12), PMEL = C(0xa98bff), PMEL_DIM = C(0x3d2f66), PMUTE = C(0x4a1820);
static const unsigned KNOB[4] = {C(0x72a2cc), C(0xcaa87e), C(0xa8aaac), C(0xff8c1a)};   // (V2.0) the OP-1 Field's blue, ochre, gray, orange; the knobs' colours as text on black

extern "C" const Op1fCard op1f_card_anchorarp OP1F_NAMED("op1f_card_anchorarp");

static void copy_settings(aa::Settings& d, const aa::Settings& s) { for (u32 i = 0; i < aa::FCount; ++i) d.v[i] = s.v[i]; }

// ---------------------------------------------------------------- shared words

static aa::Engine engine;            // changed only inside op1f_mask sections
static aa::Settings live;            // the settings the engine plays: written by the frame function inside a section
// (V2.0, 18 Dec 2026) MORPH's copies of the settings are made a byte at a time (copy_settings), never with "=": a
// struct copy compiles to a word loop through an index register, and on the unit the engine's copy made that way came
// out wrong (the seven settings MORPH moves read 0, or full, whatever the knob), so MORPH was heard as nothing.
static void set_live(const aa::Settings& s) { aa::Settings e; copy_settings(e, s); aa::with_morph(e); volatile u8* d = live.v; for (u32 i = 0; i < aa::FCount; ++i) d[i] = e.v[i]; }   // (V2.0) MORPH: the engine's copy
static volatile u32 ready;           // the first frame has read the file and set up the engine
static volatile u32 help_on;         // help: keys show their help instead of playing
static volatile u32 help_key;        // the key last pressed for help, its number + 1
static volatile u32 help_keys;       // a count of help keys and help toggles, so the frame sees a new one
static volatile u32 view;            // the page's view (Shift + last key)
static volatile u32 page;            // the knobs' page (input's; the frame takes a pick on shift's release)
// A song pack's link (swlink.h): weak, so Anchor Arp runs without it (the address is then 0).
extern "C" SwLink songwriter_link OP1F_NAMED("songwriter_link") __attribute__((weak));
extern "C" const char op1f_tape_capture_1 OP1F_NAMED("op1f_tape_capture_1") __attribute__((weak));   // base 71's marks: the tape's place
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));
static volatile u32 follow_ticks, follow_chords;   // pulses the song's chord was asked for, and the chords it gave, for the log
static volatile u32 song_state, song_p;            // the song hold, for the page: 0 the tape not playing, 1 in the range (at song_p), 2 past it
static volatile u32 journey_state, journey_bar_now;   // the journey hold, for the page: 0 the tape not playing, 1 playing (at bar journey_bar_now)
static aa::Settings journey_live;                     // the bar's settings while the journey plays (tick's)
static u32 tape_flags_now;   // the tape's flags as tape_place last read them (OP1F_TAPE_RECORDS: it records)
static bool tape_place(u32& frame) {   // where the tape is (base 71), when it plays forward at normal speed
    tape_flags_now = 0;
    if (!&op1f_tape_capture_1 || !op1f_tape_now) return false;
    Op1fTapeNow tn;
    tn.bytes = sizeof tn;
    if (op1f_tape_now(&tn) != 0) return false;
    frame = tn.place;
    tape_flags_now = tn.flags;
    return (tn.flags & (u32)OP1F_TAPE_PLAYS) && (tn.flags & (u32)OP1F_TAPE_NORMAL);
}
// The play setting (FPlay, as Simple Looper's play mode):
//   tape+arp: the tape's play starts the arp on the last chord played (or the journey, by the tape's place); the tape's
//             stop ends it. Keys lead whenever held.
//   arp:      PLAY on Anchor Arp's page starts the arp alone, on its own clock, the tape standing: the last chord played,
//             or the journey from its first bar; PLAY again or STOP ends it. Elsewhere the keys are the unit's.
//   print:    the tape's recording takes the arp down: the journey once through from its first bar, then it stops (the
//             tape records on); with another hold, the last chord until the tape stops.
enum { KEY_REC = 33, KEY_PLAY = 34, KEY_STOP = 35 };   // the unit's transport keys
static volatile u32 want_solo, want_solo_stop, solo_taken;   // PLAY and STOP on the page in arp play (input's)
static u32 seen_solo, seen_solo_stop;                          // (tick's)
static u32 solo;              // the arp runs alone (arp play), or prints (print play): 1 running, 2 printed (print: until the tape stops)
// (version 17, as Dragonfly) fingers do not land together, and the anchor wants the whole chord's root: a new chord's
// first step waits GATHER pulses (about 20 ms at 120 BPM) from the last finger down, up to GATHER_MOST in all while the
// chord has no clear root yet (one or two fingers). The steps after it keep their places: the wait's pulses are played
// at once when it ends.
enum { GATHER = 4, GATHER_MOST = 12 };
static u32 gathered;          // pulses the chord's first step has waited
static void gather_done(const aa::Settings& s) {
    engine.wait = 0;
    for (u32 i = 0; i <= gathered && i <= (u32)GATHER_MOST; ++i) aa::tick(engine, s);
    gathered = 0;
}
// (18 Dec 2026, John: "hard to get a chord change exact enough to sound seamless", latch and hold) QUANTISE: with a chord playing, the keys
// pressed (and let go) are held until the next step begins, then taken all together, so a change lands on the grid and a whole chord is
// in for its first step. Automatic, one step (John will try it; a setting for beat, bar or off may follow).
// (18 Dec 2026, John) the octave a user slot keeps: oct_net, the unit's octave buttons counted from power-on (the pack only hears each move),
// and oct_extra, what a slot's recall moved the chord besides; a chord played from all keys up is at the keyboard's octave again (extra 0).
static volatile i32 oct_net, oct_extra;
enum { QUANT_QUEUE = 16 };
struct QEv { i32 key; u32 note, velocity, down; };
static QEv qev[QUANT_QUEUE];
static volatile u32 qn;
static void quant_flush(const aa::Settings& s) {
    const u32 n = qn;
    u32 downs = 0;
    for (u32 i = 0; i < n; ++i) downs += qev[i].down;
    for (u32 i = 0; i < n; ++i) {
        if (qev[i].down) { if (!engine.down_n) oct_extra = 0; aa::press(engine, s, qev[i].key, qev[i].note, qev[i].velocity, downs >= 2u ? 1u : (u32)GATHER, true); }
        else aa::release(engine, s, qev[i].key, qev[i].note);
    }
    qn = 0;
    if (downs >= 2u) { engine.wait = 0; gathered = 0; }   // the whole chord landed within the step: its first step on this very pulse
    else if (engine.wait) gathered = 0;                   // one key: as a key at any time (it may be a transpose; the fingers' wait)
}
static bool q_beat_armed, q_bar_armed;  // a beat / bar line passed since the last step began
static bool quant_ok(u32 q, bool at_step) {   // the held keys may be taken on this pulse (q: QUANTISE, in simple mode the fixed beat)
    if (q >= 3u || !engine.running || engine.following) return true;
    if (!at_step) return false;
    return q == 0u || (q == 1u && q_beat_armed) || (q == 2u && q_bar_armed);
}
// The beat and bar lines, by the position `at` (pulses: the tape's while it plays, the arp's own count alone, else from its start) and METER:
// a beat is a quarter note (96 pulses) in 4/4, 3/4 and 5/4, a dotted quarter (144) in 6/8, and 7/8's 2 + 2 + 3 eighths (96, 96, 144).
static bool beat_start(u32 meter, u32 in_bar) {
    u32 r;
    switch (meter) {
    case 3: (void)aa::udivmod(in_bar, 144u, &r); return r == 0u;
    case 4: return in_bar == 0u || in_bar == 96u || in_bar == 192u;
    default: (void)aa::udivmod(in_bar, 96u, &r); return r == 0u;
    }
}
static void quant_count(u32 at, u32 meter) {
    if (!engine.running) { q_beat_armed = q_bar_armed = false; return; }
    u32 in_bar;
    (void)aa::udivmod(at, aa::meter_pulses(meter), &in_bar);
    if (in_bar == 0u) q_bar_armed = true;
    if (beat_start(meter, in_bar)) q_beat_armed = true;
}
static u32 restart_last, run_pulse;   // (version 23) RESTART: the bar span counted at the last pulse, plus one; pulses played
static u32 journey_last;      // the journey's bar at the last pulse, plus one (0: not playing): journey_wrapped
static u32 own_pulse;         // pulses since the arp started alone or the print began: the journey's bar
static u8 mem_chord[8];       // the last chord the keys played, for play to start with
static u32 mem_n;
static u32 tape_was, rec_was;  // the tape played, recorded, last pulse
// The octave keys (36 down, 37 up, as the unit numbers them; learnt from the unit's own octave call when it comes): the
// unit calls anchorarp_octave on the pulse after one, but not always (a latched chord with no key held stayed where it
// was, John 15 Dec 2026). A key the call did not follow within OCT_WAIT pulses moves the chord here.
enum { KEY_OCT_DOWN = 36, KEY_OCT_UP = 37, OCT_WAIT = 48 };
static volatile u32 oct_keys[2], oct_calls;   // octave keys pressed (input's), octave calls (the unit's)
static volatile i32 oct_last;                  // the last call's steps
static u32 seen_oct_keys[2], seen_oct_calls, oct_pending, oct_age, oct_moved;
static i32 oct_dir[2] = {-1, 1};
static volatile u32 turned[aa::kSlots];   // knob steps by slot, totals only the input function writes
static volatile u32 last_slot, slot_turns, key_downs;
static volatile u32 save_opens, save_confirms;   // (18 Dec 2026, John) shift + PRESET's click opens the save box; PRESET's click in it saves
static volatile u32 random_clicks;   // (V2.0, John, after Arpeggio Lab) PRESET's click: RANDOM
static volatile u32 jroll_clicks;   // (19 Dec 2026, John) shift + grey on the magic page: each click rolls the loop's four chords
static volatile u32 key_tip_showing;   // (19 Dec 2026, John) the key box is up: the orange click closes it, a chord played sets the key
// (19 Dec 2026, John: shift + a chord "does not work. Shift brings up the shift header and picker and notes play an arp
// pattern") while the key box is up, the keys name the key instead of playing: their notes are kept here (by key, so each
// one's up is ours too), and the frame reads them. box_downs counts the downs.
static volatile u8 box_note[8], box_key[8];
static volatile u32 box_n, box_downs;
static volatile u32 tip_showing, tip_dismiss;   // (18 Dec 2026, John) a tip is up (not the key's offer), and the orange clicks that sent it away
static volatile u32 tips_off, tips_flips, change_clicks, minor_clicks, magic_clicks, magic_want;
// (11, John) VARY and FEEL as one page, VARIATION (page 3): four rows, VARY's two then FEEL's two; var_row the one the
// knobs turn (shift + a click picks it: blue the first ... red the fourth). FEEL's page is no longer in the round.
enum { PAGE_VAR = 3 };
static volatile u32 var_row;
static volatile u32 timing_hover;   // (18 Dec 2026, John) the page picker's last tab, TIMING (QUANTISE, or magic's TIMING), stood on: the orange click opens its box
static volatile u32 tip_ask, tip_asks;   // (18 Dec 2026, John) VARIATION: a knob clicked asks for its tip (the slot + 1, and a count)
static u32 knob_slot(u32 k, bool shift) {
    if (page != (u32)PAGE_VAR) return aa::slot_of(page, k, shift);
    if (shift && k == 3u) return aa::slot_of(0u, 3u, true);   // the picker, as on every page (MAIN's PAGE slot: VARIATION's own hold the velocities)
    return aa::slot_of(var_row >= 2u ? (u32)aa::kPageFeel : (u32)PAGE_VAR, k, (var_row & 1u) != 0u);
}   // magic_clicks (11): the picker's magic tab clicked
// (31, John) simple: only MAIN and AUTOMAGIC (with hold magic), and no shift row but MAIN's; the presets set the rest.
// MAIN, shift: the foot offers both, the blue knob's click simple, the ochre's advanced. Kept in the view word's bit 9
// (files from before: advanced; no file, a new install: simple).
static volatile u32 simple_mode = 1u, shift_now;
// (11, John) the first-run guide: four steps that wait for you to do each (a chord held; another preset; HOLD latch and
// the keys let go; HOLD magic and the tape played), then a word on advanced. A new install starts it; the help key skips
// it; shift + the help key plays it again. guide_on: a step showing (the input's copy); bit 10 of the view word: still to do.
static volatile u32 guide_on = 1u, guide_asks, guide_skips;
static volatile u32 knob_touches;
// (19 Dec 2026, John) the MIXER box (simple mode's last picker tab): the blue and ochre knobs turn bass and melody level, their clicks mute them
static volatile i32 mix_turns[2];
static volatile u32 mix_clicks[2];
static volatile u32 sig_open, sig_turns;   // (V2.0, John) a setting's picker open: 0 none, PICK_SIG (MAIN's grey click: TIME SIG), PICK_TIMING (the magic page's: TIMING); the blue knob turns it, a click closes it
enum { PICK_SIG = 1, PICK_TIMING = 2, PICK_SAVE = 3, PICK_MIXER = 4 };   // (V2.0, John) every knob turn or click: a value that takes turns shows its first at once
static inline u32 extra_n() { return simple_mode ? 1u : 3u; }                         // the picker's extra tabs (not pages): TIME SIG, TIMING (advanced) and MIXER
static inline u32 extra_kind(u32 h) { return h == extra_n() ? (u32)PICK_SAVE : h == 2u ? (u32)PICK_TIMING : (u32)PICK_SIG; }   // the last is SAVE (19 Dec 2026, John)
static volatile u32 knob_reset_slot, knob_resets;   // (18 Dec 2026, John) a knob clicked with nothing else to do: its setting back to the default (the slot, and a count)
static volatile u32 drum_resets[2];   // (11, John) DRUM's click (the white knob, on a drum): back to the kick, the hat
static bool page_on(u32 p, u32) { return p < (u32)aa::kPages && p != (u32)aa::kPageFeel && p != (u32)aa::kPageMorph && (!simple_mode || p == 0u || p == (u32)aa::kPageJourney); }
static u32 pages_list(u32 hold, u32* out) { u32 n = 0; for (u32 p = 0; p < (u32)aa::kPages; ++p) if (page_on(p, hold)) out[n++] = p; return n; }
static u32 next_view(u32 v) { return v == (u32)VIEW_MORPH ? (u32)VIEW_LIGHTS : v == (u32)VIEW_LIGHTS ? (u32)VIEW_CITY : v == (u32)VIEW_CITY ? (u32)VIEW_FIREWORKS : v == (u32)VIEW_FIREWORKS ? (u32)VIEW_LANES : (u32)VIEW_MORPH; }   // (18 Dec 2026, John) fireworks in blocks' place: its code stays (a saved blocks view still shows), but the click no longer reaches it
static u32 view_word() { return view | (tips_off << 8) | (simple_mode << 9) | ((guide_on ? 1u : 0u) << 10); }   // (31) minor_clicks: AUTOMAGIC, KEY's click   // (28) change_clicks: JOURNEY, shift + the red click, CHANGE on   // (25, John) shift + help turns the knobs' tips off and on (kept with the view)   // key_downs (25): every key down, for the knob's tip to go
static volatile u32 refused, sent;   // note calls the base refused, and took
static volatile u32 downs, ups, ups_lost;   // keys down and up taken, and ups no held key matched
static volatile u32 tape_stops;             // the tape stopped under a held or latched chord
static volatile u32 tkey_taken;              // T1 to T4 (bits 0 to 3) pressed as the footer's clicks, their ups still to take
static volatile u32 other_key, other_keys;  // the last key outside the keyboard pressed (its number), and a count: for the log
static u32 last_clock;                      // the clock the last tick ran on (tick's)

struct Outbox { u32 n; aa::Ev ev[24]; };
static void take(Outbox& box) {
    box.n = engine.out_n;
    for (u32 i = 0; i < box.n; ++i) {
        box.ev[i].what = engine.out[i].what; box.ev[i].pitch = engine.out[i].pitch;
        box.ev[i].velocity = engine.out[i].velocity; box.ev[i].role = engine.out[i].role;
    }
    engine.out_n = 0;
}
// The link (aalink.h): what Dragonfly, or any pack that imports anchorarp_link, may read of the notes and the loop.
extern "C" AaLink anchorarp_link OP1F_NAMED("anchorarp_link");
AaLink anchorarp_link = {(unsigned)sizeof(AaLink), (unsigned)AA_LINK_VERSION, 0, 0, 0, 0, 0, 0, 0, 0, {0}, {0}, {0}};
static void tell(const aa::Ev& e, bool unplayed) {   // a note on: its pitch and role into the next place, then counted
    const u32 n = anchorarp_link.head, place = n & (u32)(AA_LINK_PLACES - 1);
    anchorarp_link.pitch[place] = e.pitch;
    // (19 Dec 2026, John: with MELODY muted dd played bass notes in the melody's sound) a muted layer's note is still told
    // (the lights show it) but marked AA_ROLE_UNPLAYED, so that a reader matching the notes it hears passes it by
    anchorarp_link.role[place] = (u8)((e.role ? e.role : (u8)AA_ROLE_ARP) | (unplayed ? (u8)AA_ROLE_UNPLAYED : (u8)0));
    anchorarp_link.at[place] = anchorarp_link.pulses;
    anchorarp_link.head = n + 1u;
}
// The base's extra sounds (base 59), as weak names: on an older base each address is 0, and every layer plays on the
// sound the unit is on. A layer set to another sound plays there as an extra: rendered beside the unit's own sound and
// mixed into it, so a tape take records it too. The extras are the base's four for every pack together.
extern "C" const char op1f_extra_1 OP1F_NAMED("op1f_extra_1") __attribute__((weak));
extern "C" int op1f_extra_join(const Op1fCard* card) OP1F_NAMED("op1f_extra_join") __attribute__((weak));
extern "C" int op1f_extra_note_on(const Op1fCard* card, unsigned sound, unsigned note, unsigned velocity) OP1F_NAMED("op1f_extra_note_on") __attribute__((weak));
extern "C" int op1f_extra_note_off(const Op1fCard* card, unsigned sound, unsigned note) OP1F_NAMED("op1f_extra_note_off") __attribute__((weak));
extern "C" int op1f_extra_stop(const Op1fCard* card) OP1F_NAMED("op1f_extra_stop") __attribute__((weak));
extern "C" int op1f_extra_lost(const Op1fCard* card, Op1fExtraLost* out) OP1F_NAMED("op1f_extra_lost") __attribute__((weak));
extern "C" const volatile Op1fExtraState* op1f_extra_state(void) OP1F_NAMED("op1f_extra_state") __attribute__((weak));
static volatile u32 joined;                       // the card is on the base's list of packs that play extras
static const volatile Op1fExtraState* extras;     // the base's record of what is free
static volatile u32 extra_lost;                   // notes of ours the base refused or let go (a count)
enum { WHERE_NONE = 0, WHERE_LIVE = 1, WHERE_EXTRA = 2 };   // where a pitch of ours sounds: WHERE_EXTRA + the sound (0 to 15)
static volatile u8 where_[128];
static volatile u8 sent_[128];                    // the note an extra was given for each pitch (a drum's key)

static bool extras_offered() { return &op1f_extra_1 && op1f_extra_join && op1f_extra_note_on && op1f_extra_note_off && op1f_extra_state; }
// Where a note of this role goes now: nowhere (its layer is solo'd out), the unit's sound, or an extra sound.
static u32 target_of(u32 role) {
    const bool move = (role & (u32)AA_ROLE_MOVE) != 0;
    const u32 solo = live.v[aa::FMute];
    if ((solo == (u32)aa::MuteMelody && move) || (solo == (u32)aa::MuteBass && !move)) return WHERE_NONE;
    const u32 v = live.v[move ? aa::FMSound : aa::FASound];
    if (v == 0 || !joined) return WHERE_LIVE;
    const u32 sound = v - 1u;
    if (extras && extras->live == (int)sound) return WHERE_LIVE;   // the unit is on that sound: it plays it itself
    return WHERE_EXTRA + sound;
}
// A drum sound takes the notes 53 to 76 (its 24 keys). On a drum each layer plays one key whatever its pitch, as its
// DRUM picks (shift, the white knob): the bass the kick (the lowest F, 53, on the stock kits and a song pack's drum
// map), the melody the closed hat (the lower C#), unless turned.
enum { DRUM_KICK = 53 };
static u32 note_for(u32 where, u32 pitch, u32 role) {   // (11, John) each layer on its own drum key: BASS's and MELODY's DRUM (shift)
    if (where < (u32)WHERE_EXTRA + 8u) return pitch;
    const bool move = (role & (u32)AA_ROLE_MOVE) != 0;
    u32 k = live.v[move ? aa::FMDrum : aa::FADrum];
    if (move && k == 0u) {   // MELODY's "as played": the notes folded onto the drum's keys by octaves
        while (pitch < 53u) pitch += 12u;
        while (pitch > 76u) pitch -= 12u;
        return pitch;
    }
    if (move) --k;
    return (u32)DRUM_KICK + (k < 24u ? k : 0u);
}
static void send(const Outbox& box) {
    for (u32 i = 0; i < box.n; ++i) {
        const aa::Ev& e = box.ev[i];
        const u32 p = e.pitch & 127u;
        int ok = 1;
        if (e.what == aa::EvOn) {
            const u32 role = e.role ? e.role : (u32)AA_ROLE_ARP;
            const u32 w = target_of(role);
            tell(e, w == (u32)WHERE_NONE);
            if (w == (u32)WHERE_LIVE) ok = op1f_note_on(&op1f_card_anchorarp, p, e.velocity, 0);
            else if (w >= (u32)WHERE_EXTRA) {
                const u32 n = note_for(w, p, role);
                sent_[p] = (u8)n;
                ok = op1f_extra_note_on(&op1f_card_anchorarp, w - WHERE_EXTRA, n, e.velocity);
                if (!ok) extra_lost = extra_lost + 1u;
            }
            where_[p] = (u8)(ok && w != (u32)WHERE_NONE ? w : (u32)WHERE_NONE);
            if (w == (u32)WHERE_NONE) continue;
        } else {
            const u32 w = where_[p];
            where_[p] = WHERE_NONE;
            if (w == (u32)WHERE_NONE) continue;
            if (w == (u32)WHERE_LIVE) ok = op1f_note_off(&op1f_card_anchorarp, p, 0);
            else ok = op1f_extra_note_off(&op1f_card_anchorarp, w - WHERE_EXTRA, sent_[p]);
        }
        if (ok) ++sent; else ++refused;
    }
}
// Every note of ours on an extra sound ended; the base ends our notes on the unit's sound itself after a stop.
static void stop_extras() {
    if (joined && op1f_extra_stop) (void)op1f_extra_stop(&op1f_card_anchorarp);
    for (u32 i = 0; i < 128; ++i) where_[i] = WHERE_NONE;
}

// ---------------------------------------------------------------- the sequencer's calls

// dragonfly duo's link (duolink.h): weak, so Anchor Arp runs without Dragonfly (the address is then 0).
extern "C" DuoLink dragonfly_duo_link OP1F_NAMED("dragonfly_duo_link") __attribute__((weak));
static const DuoLink* duo_link() {
    const DuoLink* l = &dragonfly_duo_link;
    if (l == 0 || l->bytes < (u32)DUO_LINK_BYTES_OLD || l->version != (u32)DUO_LINK_VERSION || !l->count || !l->names) return 0;
    return l;
}
// The synth sound (0..7) a layer plays on, or -1 (a drum, or "this" while the base has not said which sound it is).
// (11, John) on drum 1-8 a layer's white knob picks its drum key (DRUM) in OCTAVE's place
static bool on_drum(bool move) { return live.v[move ? aa::FMSound : aa::FASound] > 8u; }
static i32 duo_sound_of(bool move) {
    const u32 v = live.v[move ? aa::FMSound : aa::FASound];
    if (v == 0) return extras && extras->live >= 0 && extras->live < 8 ? (i32)extras->live : -1;
    return v <= 8u ? (i32)v - 1 : -1;
}

extern "C" int anchorarp_key(const Op1fKey* e) OP1F_NAMED("anchorarp_key");
extern "C" int anchorarp_key(const Op1fKey* e) {
    if (!ready || e->bytes < (u32)KEY_LEVEL_5 || e->note > 127u) return 0;
    const bool down = e->what == (u32)OP1F_DOWN;
    if (!down && e->what != (u32)OP1F_UP) return 0;
    const bool keys = e->from == (u32)OP1F_FROM_KEYS;
    Outbox box;
    box.n = 0;
    if (!down && keys) for (u32 i = 0; i < box_n; ++i) if (box_key[i] == (u8)e->key) {   // a key the key box took: its up is ours
        for (u32 j = i + 1u; j < box_n; ++j) { box_note[j - 1u] = box_note[j]; box_key[j - 1u] = box_key[j]; }
        box_n = box_n - 1u;
        return 1;
    }
    if (down) key_downs = key_downs + 1u;   // (25) the knob's tip goes at a key
    if (down && keys) {
        if (help_on) {   // help (on with the help key): a key shows its help; shift + any key: off
            if (e->shift) { help_on = 0u; help_key = 0; }
            else help_key = (u32)(e->key + 1);
            ++help_keys;
            return 1;                                   // its up finds no key held and is dropped
        }
        if (key_tip_showing && e->key != LAST_KEY && !e->shift) {   // the key box: the key names a key, and plays nothing
            if (box_n < 8u) { box_note[box_n] = (u8)e->note; box_key[box_n] = (u8)e->key; box_n = box_n + 1u; }
            box_downs = box_downs + 1u;
            return 1;
        }
        if (e->key == LAST_KEY) {
            u32 was = op1f_mask();                      // clear
            aa::stop(engine);
            take(box);
            op1f_unmask(was);
            send(box);
            return 1;
        }
    }
    {   // QUANTISE: a chord is playing on latch or hold: this key waits for the next step
        const u32 mode = live.v[aa::FHold];
        if (keys && (mode == (u32)aa::Latch || mode == (u32)aa::HoldAll) && (simple_mode ? 1u : (u32)live.v[aa::FQuant]) < 3u && engine.running && !engine.following && engine.chord_n && !engine.wait
            && (down || qn) && qn < (u32)QUANT_QUEUE) {
            QEv& q = qev[qn];
            q.key = e->key; q.note = e->note; q.velocity = e->velocity; q.down = down ? 1u : 0u;
            qn = qn + 1u;
            return 1;
        }
    }
    u32 was = op1f_mask();
    bool found = true;
    if (down) {
        const bool gathering = engine.wait != 0;
        if (!engine.down_n) oct_extra = 0;
        aa::press(engine, live, e->key, e->note, e->velocity, (u32)GATHER);
        if (gathering && gathered < (u32)GATHER_MOST) engine.wait = (u32)GATHER;   // another finger: the wait from it
        else if (!gathering && engine.wait) gathered = 0;
    } else {
        if (engine.wait && engine.down_n == 1u) gather_done(live);   // a tap shorter than the wait still plays
        found = aa::release(engine, live, e->key, e->note);
    }
    take(box);
    op1f_unmask(was);
    send(box);
    if (down) ++downs; else { ++ups; if (!found) ++ups_lost; }
    return 1;
}

extern "C" void anchorarp_tick(const Op1fTick* now) OP1F_NAMED("anchorarp_tick");
extern "C" void anchorarp_tick(const Op1fTick* now) {
    engine.pulse_us = now->us;   // (18 Dec 2026) for the ratchets' floor
    if (!ready || now->bytes < (u32)TICK_LEVEL_5) return;
    Outbox box;
    const bool tape_stopped = last_clock == (u32)OP1F_CLOCK_TAPE && now->clock != (u32)OP1F_CLOCK_TAPE;
    last_clock = now->clock;
    u32 was = op1f_mask();
    const u32 play = live.v[aa::FPlay], hold = live.v[aa::FHold];
    if (engine.bass_low != live.v[aa::FBassLow]) { engine.bass_low = live.v[aa::FBassLow]; aa::rebass(engine, true, false); }   // (11) BASS NOTE turned
    u32 frame = 0;
    const bool tape_playing = now->tempo && tape_place(frame);
    const bool recording = tape_playing && (tape_flags_now & (u32)OP1F_TAPE_RECORDS);
    const bool tape_started = tape_playing && !tape_was, rec_started = recording && !rec_was;
    tape_was = tape_playing ? 1u : 0u; rec_was = recording ? 1u : 0u;
    if (engine.down_n) {   // the keys' chord, kept for play to start with
        for (u32 i = 0; i < engine.chord_n && i < 8u; ++i) mem_chord[i] = engine.chord[i];
        mem_n = engine.chord_n < 8u ? engine.chord_n : 8u;
    }
    const bool own_hold = hold != (u8)aa::HoldSong && hold != (u8)aa::HoldJourney;   // a chord of the keys' (not the song's or journey's)
    const bool was_running = engine.running != 0;   // a loop started below (by play, the song or the journey) plays its first pulse at once
    // arp play: PLAY on the page starts or stops the arp alone; STOP stops it
    while (seen_solo != want_solo) {
        ++seen_solo;
        if (play != (u8)aa::PlayArp) continue;
        if (solo || engine.running) { solo = 0; u8 none[1] = {0}; aa::follow_chord(engine, live, none, 0); aa::stop(engine); }
        else { solo = 1; own_pulse = 0; if (own_hold && mem_n && !engine.down_n) aa::follow_chord(engine, live, mem_chord, mem_n); }
    }
    while (seen_solo_stop != want_solo_stop) {
        ++seen_solo_stop;
        if (solo == 1u || engine.running) { solo = play == (u8)aa::PlayPrint && solo ? 2u : 0u; u8 none[1] = {0}; aa::follow_chord(engine, live, none, 0); aa::stop(engine); }
    }
    if (play != (u8)aa::PlayArp && play != (u8)aa::PlayPrint) solo = 0;
    if (play == (u8)aa::PlayPrint) {   // print: the tape's recording starts it; the tape's stop ends it, ready for the next
        if (rec_started) { solo = 1; own_pulse = 0; if (own_hold && mem_n && !engine.down_n) { aa::stop(engine); aa::follow_chord(engine, live, mem_chord, mem_n); } }
        if (!tape_playing && solo) { solo = 0; u8 none[1] = {0}; aa::follow_chord(engine, live, none, 0); }
    }
    if (play == (u8)aa::PlayTape && tape_started && own_hold && mem_n && !engine.running && !engine.down_n)   // tape+arp: the tape's play starts the last chord
        aa::follow_chord(engine, live, mem_chord, mem_n);
    if (tape_stopped && engine.running && engine.down_n == 0 && !(play == (u8)aa::PlayArp && solo)) {   // the tape stopped: a held, latched or played chord lets go
        u8 none[1] = {0};
        aa::follow_chord(engine, live, none, 0);
        aa::stop(engine);
        ++tape_stops;
    }
    if (hold == (u8)aa::HoldSong && &songwriter_link && now->tempo && engine.down_n == 0) {   // the song's chord, by the tape's place
        u32 p = 0, n = 0;
        u8 notes[8];
        const bool playing = tape_playing;
        const bool here = playing && aa::song_pulse(songwriter_link, frame, now->tempo, p);
        ++follow_ticks;
        song_state = !playing ? 0u : here ? 1u : 2u; if (here) song_p = p;
        if (here && aa::song_chord(songwriter_link, p, notes, n)) { aa::follow_chord(engine, live, notes, n); ++follow_chords; }
        else if (!here || !songwriter_link.ready) aa::follow_chord(engine, live, notes, 0);
    }
    // the journey's chord and settings for its bar: by the tape's place (tape+arp), or by its own count from the start
    // (arp: alone; print: from the recording's start, once through); a key held leads, as with song
    bool journey = false, journey_round = false;
    if (hold == (u8)aa::HoldJourney && now->tempo) {
        ++follow_ticks;
        const aa::Journey j = aa::journey_of(live);
        const u32 bars = aa::jbars(j.bars);
        bool on = false;
        u32 bar = 0, in_bar = 0;   // (28) in_bar: the pulse within the bar, for CHANGE
        const u32 blen = aa::meter_pulses(live.v[aa::FMeter]);   // (V2.0) METER's bar
        if (play == (u8)aa::PlayTape) { on = tape_playing; if (on) { const u32 pp = aa::pulses_of_frame(frame, now->tempo); bar = aa::umod(aa::udiv(pp, blen), bars); in_bar = aa::umod(pp, blen); } }
        else if (solo == 1u) {
            bar = aa::udiv(own_pulse, blen); in_bar = aa::umod(own_pulse, blen);
            if (play == (u8)aa::PlayPrint && bar >= bars) solo = 2u;   // printed once through: it stops, the tape records on
            else { on = true; bar = aa::umod(bar, bars); }
        }
        if (on) {   // (11, John) a key held plays its chord in place of the bar's; the loop goes on counting under it
            aa::JBar b;
            aa::journey_bar(j, aa::journey_chord_bar(j, bar, in_bar, blen), b, aa::journey_late(j, bar, in_bar, blen));
            if (play == (u8)aa::PlayPrint && aa::journey_chord_bar(j, bar, in_bar, blen) >= bars) aa::journey_bar(j, bar, b);   // print: no push past the end
            if (engine.down_n == 0) aa::follow_chord(engine, live, b.notes, b.n);
            aa::journey_settings(live, b, journey_live);
            journey = true;
            journey_round = aa::journey_wrapped(journey_last, bar, true);   // back at bar 1: the pattern from its first step
            journey_state = 1u; journey_bar_now = bar;
        } else {
            u8 none[1] = {0};
            if (engine.down_n == 0) aa::follow_chord(engine, live, none, 0);
            journey_state = 0u;
        }
        if (!journey) journey_last = 0;
    } else journey_last = 0;
    if (solo == 1u) ++own_pulse;
    // the octave keys the unit's call did not follow
    for (u32 k = 0; k < 2u; ++k) while (seen_oct_keys[k] != oct_keys[k]) { ++seen_oct_keys[k]; if (!oct_pending) oct_age = 0; oct_pending = ((oct_pending & 0xffu) + 1u) | ((k + 1u) << 8); }
    if (seen_oct_calls != oct_calls) {   // the call came: it moved the chord; it says which way the key goes
        seen_oct_calls = oct_calls;
        if (oct_pending && oct_last) oct_dir[(oct_pending >> 8) - 1u] = oct_last > 0 ? 1 : -1;
        if (oct_pending & 0xffu) oct_pending = (oct_pending & 0xffu) - 1u ? oct_pending - 1u : 0u;
    } else if (oct_pending && ++oct_age >= (u32)OCT_WAIT) {
        aa::octave(engine, oct_dir[(oct_pending >> 8) - 1u] * (i32)(oct_pending & 0xffu));
        oct_net = oct_net + oct_dir[(oct_pending >> 8) - 1u] * (i32)(oct_pending & 0xffu);
        ++oct_moved;
        oct_pending = 0;
    }
    // (version 23) RESTART: on every 1, 2 or 4 bars' line the pattern goes back to step 1. The bars are the tape's while it
    // plays, the arp's own count when it plays alone, else counted from when the arp started.
    bool bar_round = false;
    {
        const aa::Settings& rs = journey ? journey_live : live;
        const u32 every = rs.v[aa::FRestart] == 3u ? 4u : rs.v[aa::FRestart];
        if (!engine.running) { run_pulse = 0; restart_last = 0; }
        else if (every) {
            const u32 at = tape_playing ? aa::pulses_of_frame(frame, now->tempo) : solo == 1u && own_pulse ? own_pulse - 1u : run_pulse;
            const u32 span = aa::udiv(at, every * aa::meter_pulses(live.v[aa::FMeter])) + 1u;   // (V2.0) METER's bars
            bar_round = restart_last && span != restart_last && was_running;
            restart_last = span;
        } else restart_last = 0;
        if (engine.running) ++run_pulse;
    }
    if ((now->jumped || (journey_round && was_running) || bar_round) && engine.running) aa::start_loop(engine, journey ? journey_live : live);   // the tape started, the clock was reset or the journey came round: from step 1
    if (engine.wait && (!engine.running || !engine.chord_n || engine.following)) engine.wait = 0;
    quant_count(tape_playing ? aa::pulses_of_frame(frame, now->tempo) : solo == 1u && own_pulse ? own_pulse - 1u : run_pulse - 1u, live.v[aa::FMeter]);   // (run_pulse: counted on just above)
    if (qn && !engine.wait && quant_ok(simple_mode ? 1u : (u32)live.v[aa::FQuant], engine.sub == 0)) quant_flush(live);
    if (engine.sub == 0) q_beat_armed = q_bar_armed = false;   // QUANTISE: the keys held for the step, taken at its start
    if (engine.wait) {   // a new chord's fingers landing: its first step once they are all down (and its root known)
        ++gathered;
        if (--engine.wait == 0 && !engine.bass_sure && gathered < (u32)GATHER_MOST) engine.wait = 1;
        if (!engine.wait) gather_done(live);
    } else if (was_running || !engine.running || !engine.following) aa::tick(engine, journey ? journey_live : live);
    take(box);
    anchorarp_link.pulses = anchorarp_link.pulses + 1u;   // where the loop stands, for the link
    anchorarp_link.running = engine.running && engine.chord_n ? 1u : 0u;
    anchorarp_link.pos = engine.pos; anchorarp_link.sub = engine.sub; anchorarp_link.len = engine.len;
    anchorarp_link.steps = aa::steps_of(live); anchorarp_link.loops = engine.loops;
    anchorarp_link.level_bass = (u32)live.v[aa::FAVel] + 1u; anchorarp_link.level_melody = (u32)live.v[aa::FMVel] + 1u;   // (19 Dec 2026, John) the mixer's levels, for a reader with a volume of its own (dragonfly duo)
    op1f_unmask(was);
    send(box);
}

// Switched on, or to stop: the engine forgets its notes; at a stop the base ends them itself after this call.
extern "C" void anchorarp_run(unsigned host, unsigned how) OP1F_NAMED("anchorarp_run");
extern "C" void anchorarp_run(unsigned host, unsigned how) {
    (void)host; (void)how;
    u32 was = op1f_mask();
    aa::forget(engine);
    engine.out_n = 0;
    op1f_unmask(was);
    stop_extras();
}

// The octave keys: the chord moves with them (0: the pack owns its notes, the base moves none).
extern "C" int anchorarp_octave(unsigned host, int steps) OP1F_NAMED("anchorarp_octave");
extern "C" int anchorarp_octave(unsigned host, int steps) {
    (void)host;
    u32 was = op1f_mask();
    aa::octave(engine, steps);
    oct_net = oct_net + steps;
    oct_calls = oct_calls + 1u;
    oct_last = steps;
    op1f_unmask(was);
    return 0;
}

extern "C" int anchorarp_playing(unsigned host) OP1F_NAMED("anchorarp_playing");
extern "C" int anchorarp_playing(unsigned host) {
    (void)host;
    return engine.running ? 1 : 0;
}

static volatile u32 shown_how;
extern "C" void anchorarp_shown(unsigned where, unsigned how) OP1F_NAMED("anchorarp_shown");
extern "C" void anchorarp_shown(unsigned where, unsigned how) {
    (void)where;
    shown_how = how;
}

// ---------------------------------------------------------------- the knobs and keys of its page

extern "C" int anchorarp_input(const Op1fInput* e) OP1F_NAMED("anchorarp_input");
extern "C" int anchorarp_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    if ((e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) && (e->key < 13u || e->key > 53u)) { other_key = e->key; ++other_keys; }
    if ((e->key == (u32)KEY_OCT_DOWN || e->key == (u32)KEY_OCT_UP) && e->what == (u32)OP1F_DOWN) oct_keys[e->key - KEY_OCT_DOWN] = oct_keys[e->key - KEY_OCT_DOWN] + 1u;
    if (e->key == (u32)KEY_STOP && (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT)) ++want_solo_stop;   // STOP, on any screen and in every play: the arp stops (the unit's stop too)
    if (!e->mine) return 0;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key > 3u) return 0;
        ++knob_touches;
        const u32 slot = knob_slot(e->key, e->shift != 0);   // (11) VARIATION: its row's
        if (aa::kSlot[slot] == aa::kPageSel) {   // (version 21) shift + the red knob: the page, at once; the picker shows
            const i32 d = e->turn >> 10;         // while shift is held, and knobs 1 to 3 go on with the new page's shift row
            u32 list[aa::kPages];   // (31) the pages in use, simple's two or all
            const u32 n = pages_list(live.v[aa::FHold], list);
            u32 i = 0;
            while (i < n && list[i] != page) ++i;
            if (i >= n) i = 0;
            if (sig_open) { if (sig_open == (u32)PICK_TIMING || sig_open == (u32)PICK_SIG) sig_turns = sig_turns + (u32)(e->turn >> 10); return 1; }   // a box is up (TIMING's, opened with shift held): the page stays; the orange knob turns it
            if (timing_hover) { if (d < 0) timing_hover = timing_hover - 1u; else if (d > 0 && timing_hover < extra_n()) timing_hover = timing_hover + 1u; }   // the extra tabs, and back from them to the last page
            else if (d > 0 && i + 1u < n) page = list[i + 1u];
            else if (d > 0 && i + 1u >= n) timing_hover = 1u;   // past the last page: the extra tabs (TIMING and MIXER; simple: MIXER)
            else if (d < 0 && i > 0u) page = list[i - 1u];
            else page = list[i];
            last_slot = slot;
            ++slot_turns;
            return 1;
        }
        if (sig_open == (u32)PICK_MIXER) { if (e->key < 2u) mix_turns[e->key] = mix_turns[e->key] + (e->turn >> 10); return 1; }   // (19 Dec 2026, John) the mixer: blue the bass's level, ochre the melody's
        if (sig_open) {   // (V2.0, John) TIME SIG's picker: the blue knob turns it, the others nothing
            if (sig_open == (u32)PICK_SAVE ? e->key == 0u : e->key == 3u) sig_turns = sig_turns + (u32)(e->turn >> 10);   // TIMING's and TIME SIG's box: the orange knob, which picked it; SAVE's: the blue
            return 1;
        }
        if (aa::kSlot[slot] == aa::kNoSlot) return 1;   // (V2.0) a column with no knob: nothing to turn
        if (simple_mode && e->shift && page != 0u) return 1;   // (31) simple: no shift row but MAIN's
        turned[slot] = turned[slot] + (u32)(e->turn >> 10);
        last_slot = slot;
        ++slot_turns;
        return 1;
    }
    if (live.v[aa::FPlay] == (u8)aa::PlayArp && e->key == (u32)KEY_PLAY) {   // arp play: PLAY is the arp's own
        if (e->what == (u32)OP1F_DOWN) { ++want_solo; solo_taken |= 1u << (e->key - KEY_PLAY); return 1; }
        if (e->what == (u32)OP1F_UP && (solo_taken & (1u << (e->key - KEY_PLAY)))) { solo_taken &= ~(1u << (e->key - KEY_PLAY)); return 1; }
        return 0;
    }
    if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
        // (18 Dec 2026, John) the footer's four items sit over T1 to T4: with shift held, on MAIN, magic and VARIATION, each key
        // does what its knob's click does (the clicks still do it too). The key is taken only where a footer is up.
        // (18 Dec 2026, John) VARIATION's columns: T1 to T4 pick the column with or without shift, and stay ours (not the unit's pages)
        const bool tkey = e->key >= (u32)KEY_T1 && e->key <= (u32)KEY_T4
                          && (page == (u32)PAGE_VAR || ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && (page == 0u || page == (u32)aa::kPageJourney)));
        if (tkey) tkey_taken |= 1u << (e->key - (u32)KEY_T1);
        if (tkey || (e->key >= (u32)CLICK_FIRST && e->key <= (u32)CLICK_LAST)) {   // (version 23, John) the knobs' clicks turn no page;
            ++knob_touches;
            const u32 k = tkey ? e->key - (u32)KEY_T1 : e->key - (u32)CLICK_FIRST;   // only HOLD's, set to journey, goes to JOURNEY
            if (sig_open == (u32)PICK_SAVE && !e->shift && e->what == (u32)OP1F_DOWN && k == 0u) { ++save_confirms; sig_open = 0u; return 1; }   // (18 Dec 2026, John) PRESET's click in the save box: save
            if (sig_open == (u32)PICK_MIXER && k < 2u) { mix_clicks[k] = mix_clicks[k] + 1u; return 1; }   // the mixer: blue mutes the bass, ochre the melody
            if (sig_open) { sig_open = 0u; return 1; }   // (V2.0, John) TIME SIG's picker: any click closes it
            if (key_tip_showing && !tkey && !e->shift && e->what == (u32)OP1F_DOWN && k == 3u) { tip_dismiss = tip_dismiss + 1u; return 1; }   // (19 Dec 2026, John) the key box: orange closes it
            if (tip_showing && !tkey && !e->shift && e->what == (u32)OP1F_DOWN) { tip_dismiss = tip_dismiss + 1u; return 1; }   // (18 Dec 2026, John) a knob's click sends a tip away at once (the orange one first; every one from the same day)
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == 0u && k == 0u) { sig_open = PICK_MIXER; return 1; }   // (19 Dec 2026, John) blue: the mixer
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == 0u && k == 2u) { view = next_view(view); return 1; }   // (31, John) white: the next view
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == 0u && k == 1u) { simple_mode = simple_mode ? 0u : 1u; return 1; }   // (31, John) ochre: simple, or advanced again
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == 0u && k == 3u) { tips_off = tips_off ? 0u : 1u; ++tips_flips; return 1; }
            if (!e->shift && e->what == (u32)OP1F_DOWN && page == 0u && k == 0u) { ++random_clicks; return 1; }   // (V2.0, John) PRESET's click: RANDOM
            if (page == (u32)PAGE_VAR) {   // (11, John) VARIATION: a T key picks the column; (18 Dec 2026) a knob's click asks for its tip
                if (tkey) { var_row = k; if (tip_showing) tip_dismiss = tip_dismiss + 1u; }   // a column picked: a tip up goes
                else if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) { tip_ask = knob_slot(k, false) + 1u; tip_asks = tip_asks + 1u; }
                return 1;
            }
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == (u32)aa::kPageJourney && k == 2u && !simple_mode) { ++jroll_clicks; return 1; }   // (19 Dec 2026, John: "why is this better than grey click a dice") shift + grey's click: new random chords
            if ((e->shift || e->what == (u32)OP1F_DOWN_SHIFT) && page == (u32)aa::kPageJourney && k == 0u) { magic_want = live.v[aa::FHold] == (u8)aa::HoldJourney ? 0u : 1u; ++magic_clicks; return 1; }   // (11, John) blue: magic off, ochre: on   // (18 Dec 2026, John) one cell, a toggle
            if (!e->shift && e->what == (u32)OP1F_DOWN && page == (u32)aa::kPageJourney && aa::kSlot[aa::slot_of(page, k, false)] == aa::FJKey) { ++minor_clicks; return 1; }   // (31, John) KEY's click: major / minor   // (28, John) CHANGE   // (25, John) MAIN, shift + the red knob's click: tips off / on
            if (!e->shift && e->what == (u32)OP1F_DOWN && (page == 1u || page == 2u) && aa::is_oct(aa::kSlot[aa::slot_of(page, k, false)])
                && live.v[page == 2u ? aa::FMSound : aa::FASound] > 8u) { drum_resets[page - 1u] = drum_resets[page - 1u] + 1u; return 1; }   // (11) DRUM's click
            if (!e->shift && e->what == (u32)OP1F_DOWN && page < (u32)aa::kPages) { knob_reset_slot = aa::slot_of(page, k, false); knob_resets = knob_resets + 1u; }   // (18 Dec 2026, John) any other knob's click: back to its default
            return 1;
        }
        if (e->key == (u32)KEY_HELP && (e->shift || e->what == (u32)OP1F_DOWN_SHIFT)) { ++guide_asks; help_on = 0u; return 1; }   // (11) the guide again
        if (e->key == (u32)KEY_HELP && guide_on) { ++guide_skips; return 1; }   // (11) the guide skipped
        if (e->key == (u32)KEY_HELP) { help_on = help_on ? 0u : 1u; help_key = 0; ++help_keys; return 1; }
        return 0;
    }
    if (e->what == (u32)OP1F_UP && e->key >= (u32)KEY_T1 && e->key <= (u32)KEY_T4 && (tkey_taken & (1u << (e->key - (u32)KEY_T1)))) {   // the up of a T key taken
        tkey_taken &= ~(1u << (e->key - (u32)KEY_T1)); return 1;
    }
    if (e->what == (u32)OP1F_UP && (e->key == (u32)KEY_HELP || (e->key >= (u32)CLICK_FIRST && e->key <= (u32)CLICK_LAST))) return 1;
    return 0;
}

// ---------------------------------------------------------------- the frame function's own

static struct {
    u32 started, stood, refusal_said;
    aa::Settings s;                  // the settings as the knobs set them
    aa::Settings tried;              // as anchorarp.bin holds them, or was last tried with
    aa::Settings before;
    u32 seed, tried_seed, tried_view;
    u32 rolls[16], roll_at, roll_n;
    u8 jrolls[16]; u32 jroll_n;   // (version 25) the chords dice turned right: the rolls before, to turn back to (not kept)   // (version 23) ROLL turned right: the seeds before, to turn back to (not kept)
    u8 faces[16], face, face_set;     // the dice's face for each, never the same twice in a row either way
    u32 seen[aa::kSlots];
    u32 changed_at;
    u32 help_item, seen_help_keys, seen_slot_turns, help_was_on;
    u32 dismiss_seen, morph_tipped;   // (18 Dec 2026, John) MAIN's MORPH knob's tip: shown once a power-on
    u32 user, save_at, save_seen, opens_seen, rc_n, rc_i, rc_wait, rc_e[2];   // (18 Dec 2026, John) the user slot on (0: none), the save box's, a recall's Dragonfly asks to come
    u32 box_seen, jroll_seen, knob_resets_seen, tip_asks_seen, tip_seen, tip_at, tip_on, tip_slot, tip_keys, flips_seen, change_seen, random_seen, random_on, random_rng, tip_missed, tip_reminded, held_sig, minor_seen, key_from_chord, key_offer, key_offer_at, guide, guide_at, guide_preset, guide_asks_seen, guide_skips_seen, drum_resets_seen[2], magic_seen, magic_left;   // (11, John) key_offer: a key a held chord offers, (key | minor << 8) + 1, until KEY is clicked or KEY_OFFER_MS   // (version 25) a knob's tip: the turns seen, when, which knob, the keys then
    u32 pack_drum_at;                     // when a note was last refused on a drum riding a pack drum engine (0: not lately)
    i32 duo_want[2], duo_want_sound[2];   // A Voice and M Voice: the duo sound last asked (-1: none waiting), on which sound
    u32 lost_seen, lost_shown, lost_at;   // the extras' lost notes: the count last seen, shown, and when (3 s)   // help_item: 0 start, 1..24 a key, 100 + slot a knob
    u32 countdown, said[7];
    u32 file[FILE_WORDS];
    char text[48], text2[24];
    // a copy of what the page shows, taken in one section
    u8 chord[8]; u32 chord_n, seed_now, loops, played, running, sub, len, pos;
    // the scene
    u32 last_ms, t, last_step;
    u8 glow[16], gust[16];
    i32 rip_x[4], rip_age[4];
    u32 rip_next;
    u32 morph_at, morph_seen, mp, mp_at;   // (V2.0) the MORPH view: when the knob last moved, its value then; the clock last seen, and when
    u32 valid[2], head_sig[2], scene_sig[2];   // what each of the two pictures holds, for a held page
    // the plan of the steps on show, kept until what it is made from changes
    u8 plan_settings[aa::FCount], plan_chord[8];
    u32 plan_chord_n, plan_seed, plan_loops, plan_base, plan_made;
} st;

static bool same(const aa::Settings& a, const aa::Settings& b) {
    for (u32 f = 0; f < aa::FCount; ++f) if (a.v[f] != b.v[f]) return false;
    return true;
}
static void pack_settings(u32* out, const aa::Settings& s) {   // SETTING_WORDS words, a setting a byte
    for (u32 w = 0; w < (u32)SETTING_WORDS; ++w) {
        u32 word = 0;
        for (u32 b = 0; b < 4; ++b) { const u32 f = 4 * w + b; if (f < aa::FCount) word |= (u32)s.v[f] << (8 * b); }
        out[w] = word;
    }
}
static void unpack_settings(const u32* in, u32 words, aa::Settings& s) {
    for (u32 w = 0; w < words; ++w)
        for (u32 b = 0; b < 4; ++b) { const u32 f = 4 * w + b; if (f < aa::FCount) s.v[f] = (u8)(in[w] >> (8 * b)); }
}

static void load() {
    aa::defaults(st.s);
    st.seed = 0x1234567u;
    view = VIEW_MORPH;
    simple_mode = 1u;   // (19 Dec 2026, John: "ensure a new install always starts in simple mode") no file: simple
    const int got = op1f_read(&op1f_card_anchorarp, FOLDER, SAVED, st.file, sizeof st.file);
    const bool now_form = got == (int)sizeof st.file && st.file[0] == (u32)FILE_MAGIC && (st.file[1] == (u32)FILE_VERSION || st.file[1] == 12u || st.file[1] == 11u);   // (12: MORPH in half steps; 13: MUTE, not SOLO; the same words)
    const bool v10_form = got == (int)(V10_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && st.file[1] == 10u;   // (V2.0) before the velocities
    const bool v9_form = got == (int)(V9_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && (st.file[1] == 7u || st.file[1] == 8u || st.file[1] == 9u);   // (11) before FEEL
    const bool v6_form = got == (int)(V6_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && (st.file[1] == 5u || st.file[1] == 6u);   // (28) before CHANGE
    const bool v4_form = got == (int)(V4_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && st.file[1] == 4u;
    const bool v3_form = got == (int)(V3_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && st.file[1] == 3u;
    const bool old_form = got == (int)(OLD_FILE_WORDS * 4) && st.file[0] == (u32)FILE_MAGIC && (st.file[1] == 1u || st.file[1] == 2u);
    if (now_form || v10_form || v9_form || v6_form || v4_form || v3_form || old_form) {
        aa::Settings s;
        aa::defaults(s);                                  // the settings an older file has not: as the defaults
        const u32 words = now_form ? (u32)SETTING_WORDS : v10_form ? (u32)V10_SETTING_WORDS : v9_form ? (u32)V9_SETTING_WORDS : v6_form ? (u32)V6_SETTING_WORDS : v4_form ? (u32)V4_SETTING_WORDS : v3_form ? (u32)V3_SETTING_WORDS : 4u;
        if (v3_form) {   // its fifth word's fourth byte was no setting then: leave the journey's key as the default
            const u32 key = s.v[aa::FJKey];
            unpack_settings(&st.file[2], words, s);
            s.v[aa::FJKey] = (u8)key;
        } else {
            unpack_settings(&st.file[2], words, s);
        }
        const u32 seed_at = 2u + words, view_word = st.file[seed_at + 1u];
        if (st.file[1] < 13u && s.v[aa::FMute] != 0u) s.v[aa::FMute] = (u8)(3u - s.v[aa::FMute]);   // (13) SOLO bass was MUTE melody, and the reverse
        if (st.file[1] == 11u) s.v[aa::FMorph] = (u8)(s.v[aa::FMorph] <= 20u ? s.v[aa::FMorph] * 2u : aa::kMorphMid);   // (12) whole steps then
        if (st.file[1] < 11u) { s.v[aa::FMorph] = (u8)aa::kMorphMid; s.v[aa::FAVel] = (u8)aa::kVelPlayed; s.v[aa::FMVel] = (u8)aa::kVelPlayed; }   // (V2.0) before the velocities: as played
        if (st.file[1] < 9u) s.v[aa::FMDrum] = 9;   // (11) before DRUM: the melody on the hat
        if (st.file[1] < 8u && aa::jstyle(s.v[aa::FJStyle]).minor) s.v[aa::FJMinor] = 1;   // (31) a minor style's key: minor
        if (st.file[1] < 6u) {   // (25) before the six ratchet types and Ratchet's 50%: as the nearest
            s.v[aa::FRType] = s.v[aa::FRType] < 13u ? aa::kRTypeOld[s.v[aa::FRType]] : (u8)0;
            if (s.v[aa::FRatchet] >= aa::kRatchetN) s.v[aa::FRatchet] = (u8)(aa::kRatchetN - 1u);
        }
        if (aa::valid(s)) {
            copy_settings(st.s, s);
            st.seed = st.file[seed_at] ? st.file[seed_at] : st.seed;
            // (3 was the blocks view, removed: a saved one opens on the lights)
            view = st.file[1] == 1u ? (view_word == 2u ? (u32)VIEW_LANES : (u32)VIEW_LIGHTS) : ((view_word & 0xffu) < (u32)VIEWS && (view_word & 0xffu) != 3u ? (view_word & 0xffu) : (u32)VIEW_LIGHTS);
            tips_off = st.file[1] == 1u ? 0u : (view_word >> 8) & 1u;
            simple_mode = st.file[1] <= 2u ? 1u : (view_word >> 9) & 1u;   // (19 Dec 2026, John: "ensure a new install always starts in simple mode") a published Anchor Arp 10's file (versions 1 and 2) is a new install of V2.0: simple
            guide_on = st.file[1] == 1u ? 0u : (view_word >> 10) & 1u;   // (11) files from before: no guide   // (31) a file from before: advanced   // (25) bit 8: tips off (older files: on)
            op1f_log(3, LOG_FILE, 1, "anchorarp: anchorarp.bin read: preset %s, hold %s", aa::kPresetCap[s.v[aa::FPreset]], aa::kHoldCap[s.v[aa::FHold]]);
            return;
        }
    }
    op1f_log(3, LOG_FILE, 2, "anchorarp: no settings read (answer %d): the defaults", got);
}
static void save() {
    st.file[0] = (u32)FILE_MAGIC;
    st.file[1] = (u32)FILE_VERSION;
    pack_settings(&st.file[2], st.s);
    st.file[2 + SETTING_WORDS] = st.seed;
    st.file[3 + SETTING_WORDS] = view_word();
    copy_settings(st.tried, st.s);
    st.tried_seed = st.seed;
    st.tried_view = view_word();
    const int answer = op1f_write(&op1f_card_anchorarp, FOLDER, SAVED, st.file, sizeof st.file);
    if (answer != (int)sizeof st.file) op1f_log(2, LOG_FILE, 3, "anchorarp: anchorarp.bin could not be written (answer %d)", answer);
}

// ---- the user slots (18 Dec 2026, John: "save this combo so I can always recall it"): four, in their own file (aauser.bin), after
// the presets at the end of PRESET's turn. A slot keeps every setting, the roll's seed, and what Dragonfly duo plays on the two
// layers' sounds (each sound's BASS and MELODY choice, a linked sound too), so a recall asks Dragonfly for them again.
enum { USER_SLOTS = 4, USER_WORDS = SETTING_WORDS + 4, USER_FILE_WORDS = 3 + USER_SLOTS * USER_WORDS, USER_MAGIC = 0x52535541, USER_VERSION = 2 };
static const char USER_SAVED[] = "aauser.bin";
static u32 user_file[USER_FILE_WORDS];   // [0] magic, [1] version, [2] the slots in use (a bit each), then a slot's settings, seed, two Dragonfly words
static u32 user_dd_word(bool move) {   // the layer's sound as Dragonfly plays it now: 0x80000000 | sound << 16 | (MOVE + 1) << 8 | ANCHOR + 1
    const DuoLink* l = duo_link();
    const i32 n = duo_sound_of(move);
    if (!l || n < 0 || !((l->riding >> (u32)n) & 1u)) return 0;
    const i32 a = l->anchor[n], m = l->move[n];
    if (a < 0 || m < 0) return 0;
    return 0x80000000u | ((u32)n << 16) | ((u32)(m + 1) << 8) | (u32)(a + 1);
}
static void load_user() {
    for (u32 i = 0; i < (u32)USER_FILE_WORDS; ++i) user_file[i] = 0;
    u32 buf[USER_FILE_WORDS];
    const int got = op1f_read(&op1f_card_anchorarp, FOLDER, USER_SAVED, buf, sizeof buf);
    if (got == (int)sizeof buf && buf[0] == (u32)USER_MAGIC && buf[1] == (u32)USER_VERSION) for (u32 i = 0; i < (u32)USER_FILE_WORDS; ++i) user_file[i] = buf[i];
}
static void user_save(u32 slot) {
    if (slot >= (u32)USER_SLOTS) return;
    const u32 at = 3u + slot * (u32)USER_WORDS;
    user_file[0] = (u32)USER_MAGIC; user_file[1] = (u32)USER_VERSION;
    pack_settings(&user_file[at], st.s);
    user_file[at + SETTING_WORDS] = st.seed;
    const u32 wa = user_dd_word(false), wm = user_dd_word(true);
    user_file[at + SETTING_WORDS + 1u] = wa;
    user_file[at + SETTING_WORDS + 2u] = wm == wa ? 0u : wm;   // the same sound for both layers: asked once
    { i32 o = oct_net + oct_extra; o = o < -31 ? -31 : o > 31 ? 31 : o; user_file[at + SETTING_WORDS + 3u] = (u32)(o + 32); }   // the chord's octave from the keyboard's
    user_file[2] |= 1u << slot;
    const int answer = op1f_write(&op1f_card_anchorarp, FOLDER, USER_SAVED, user_file, sizeof user_file);
    if (answer != (int)sizeof user_file) op1f_log(2, LOG_FILE, 4, "anchorarp: aauser.bin could not be written (answer %d)", answer);
}
static void user_recall(u32 slot) {   // PRESET turned to a user slot: its settings and seed back; an empty slot leaves the sound as it is
    st.user = slot + 1u;
    st.random_on = 0;
    if (!((user_file[2] >> slot) & 1u)) return;
    const u32 at = 3u + slot * (u32)USER_WORDS;
    aa::Settings s;
    aa::defaults(s);
    unpack_settings(&user_file[at], SETTING_WORDS, s);
    if (!aa::valid(s)) return;
    copy_settings(st.s, s);
    if (user_file[at + SETTING_WORDS]) st.seed = user_file[at + SETTING_WORDS];
    st.face_set = 0;
    st.rc_e[0] = user_file[at + SETTING_WORDS + 1u]; st.rc_e[1] = user_file[at + SETTING_WORDS + 2u];
    st.rc_n = 2; st.rc_i = 0; st.rc_wait = 0;
    if (const u32 w = user_file[at + SETTING_WORDS + 3u]) {   // the chord back in the octave it was saved in
        const i32 delta = (i32)w - 32 - (oct_net + oct_extra);
        if (delta) { const u32 was = op1f_mask(); aa::octave(engine, delta); op1f_unmask(was); oct_extra = oct_extra + delta; }
    }
}
// (19 Dec 2026, John, after trying a reset on switching: "preset with * to keep hidden changes; pressing reset will clear
// changes") in simple mode the settings it does not show are kept, but PRESET shows a "*" while any differs from the preset's
// (or the user slot's, as saved), and PRESET's click then puts them back (a click with no "*": RANDOM, as before). Not
// hidden: what simple shows (PRESET, HOLD, RATE, MORPH; PLAY, CHORD HITS, STEPS; AUTOMAGIC's; the mixer), the sounds and drum
// keys. After RANDOM none: its hidden settings are the roll.
static bool hidden_base(aa::Settings& p) {
    if (st.random_on) return false;
    aa::defaults(p);
    if (st.user) {
        const u32 slot = st.user - 1u;
        if (!((user_file[2] >> slot) & 1u)) return false;   // an empty slot: the sound as it is
        unpack_settings(&user_file[3u + slot * (u32)USER_WORDS], SETTING_WORDS, p);
        return aa::valid(p);
    }
    aa::preset_into(p, st.s.v[aa::FPreset]);
    return true;
}
static const u8 kHidden[] = {aa::FAnchor, aa::FShape, aa::FDensity, aa::FShift, aa::FRatchet, aa::FJump, aa::FHuman, aa::FALen, aa::FMLen,
                                 aa::FRType, aa::FJType, aa::FOcts, aa::FAccent, aa::FAType, aa::FWander, aa::FWRange, aa::FGroove, aa::FGLong,
                                 aa::FStack, aa::FClimb, aa::FBassLow, aa::FRestart, aa::FQuant, aa::FMeter,
                                 aa::FRate, aa::FSteps, aa::FChordHit};   // (not FHoldKeys: HOLD's own, kept while magic is on)
// (19 Dec 2026, John: "as made" means fully as made) RATE, STEPS and CHORD HITS, shown in simple mode, go back too; HOLD,
// MORPH, the sounds, the mute and the mixer's levels are the player's and stay
static bool hidden_changed() {
    aa::Settings p;
    if (!hidden_base(p)) return false;
    for (u32 i = 0; i < sizeof kHidden; ++i) if (st.s.v[kHidden[i]] != p.v[kHidden[i]]) return true;
    return false;
}
static void simple_reset() {
    aa::Settings p;
    if (!hidden_base(p)) return;
    if (st.s.v[aa::FMeter] != p.v[aa::FMeter]) { const u32 was = st.s.v[aa::FMeter]; st.s.v[aa::FMeter] = p.v[aa::FMeter]; aa::meter_turn(st.s, was); }   // TIME SIG first (it moves STEPS)
    for (u32 i = 0; i < sizeof kHidden; ++i) if (kHidden[i] != aa::FMeter) st.s.v[kHidden[i]] = p.v[kHidden[i]];   // then STEPS as made
}
static void user_asks() {   // a recall's Dragonfly asks, one each few frames (Dragonfly takes the latest ask it sees in a frame)
    if (st.rc_i >= st.rc_n) return;
    if (st.rc_wait) { --st.rc_wait; return; }
    const u32 e = st.rc_e[st.rc_i++];
    st.rc_wait = 3;
    const DuoLink* l = duo_link();
    if (!(e & 0x80000000u) || !l) return;
    const u32 n = (e >> 16) & 7u;
    if (!((l->riding >> n) & 1u)) return;
    anchorarp_link.duo_sound = n;
    anchorarp_link.duo_anchor = (i32)(e & 0xffu) - 1;
    anchorarp_link.duo_move = (i32)((e >> 8) & 0xffu) - 1;
    anchorarp_link.duo_asks = anchorarp_link.duo_asks + 1u;
}
static void preset_turn(i32 d) {   // PRESET turned d: the presets in their order, then the user slots
    const i32 last = (i32)aa::kPresets - 1;
    const i32 at = st.user ? last + (i32)st.user : (i32)aa::preset_rank(st.s.v[aa::FPreset]);
    i32 to = at + d;
    to = to < 0 ? 0 : to > last + (i32)USER_SLOTS ? last + (i32)USER_SLOTS : to;
    if (to == at) return;
    if (to > last) { user_recall((u32)(to - last - 1)); return; }
    const u32 v = aa::kPresetOrder[to];
    const u8 hold = st.s.v[aa::FHold];
    aa::preset_into(st.s, v);
    st.s.v[aa::FHold] = hold;
    st.seed = aa::preset_seed(v);
    st.face_set = 0;   // the preset's own roll: its face from the seed
    st.random_on = 0;  // (V2.0) RANDOM left
    st.user = 0;
}

// A Voice or M Voice turned d steps: where the layer plays on a sound riding dragonfly duo, ask Dragonfly for the duo
// sound d on from the one it has (or the one last asked, while Dragonfly has not set it yet). The ask's words first,
// then its count, which Dragonfly watches.
static void duo_turn(bool move, i32 d) {
    const DuoLink* l = duo_link();
    const i32 n = duo_sound_of(move);
    if (!l || n < 0 || !((l->riding >> (u32)n) & 1u)) return;
    const i32 has = move ? l->move[n] : l->anchor[n];
    const u32 k = move ? 1u : 0u;
    const i32 from = st.duo_want[k] >= 0 && st.duo_want_sound[k] == n ? st.duo_want[k] : has;
    i32 to = from + d;
    // (18 Dec 2026, John) BASS steps the basses, MELODY the others (a Dragonfly that says where they split)
    const i32 split = l->bytes >= (u32)DUO_LINK_BYTES ? (i32)l->bass : 0;
    const i32 lo = move ? split : 0, hi = !move && split > 0 ? split - 1 : (i32)l->count - 1;
    to = to < lo ? lo : to > hi ? hi : to;
    if (to == from) return;
    st.duo_want[k] = to; st.duo_want_sound[k] = n;
    anchorarp_link.duo_sound = (u32)n;
    anchorarp_link.duo_anchor = move ? -1 : to;
    anchorarp_link.duo_move = move ? to : -1;
    anchorarp_link.duo_asks = anchorarp_link.duo_asks + 1u;
}
// What A Voice or M Voice shows: the duo sound's name, "-" where the layer is not on dragonfly duo, "no dragonfly" without it.
static void duo_caption(char* out, u32 room, bool move) {
    const DuoLink* l = duo_link();
    if (!l) { aa::put_text(out, 0, room, "no duo"); return; }
    const i32 n = duo_sound_of(move);
    if (n < 0 || !((l->riding >> (u32)n) & 1u)) { aa::put_text(out, 0, room, "-"); return; }
    const u32 k = move ? 1u : 0u;
    i32 i = move ? l->move[n] : l->anchor[n];
    if (st.duo_want[k] >= 0 && st.duo_want_sound[k] == n) {
        if (st.duo_want[k] == i) st.duo_want[k] = -1;   // Dragonfly has set it
        else i = st.duo_want[k];                         // not yet: what was asked
    }
    if (i < 0 || (u32)i >= l->count) { aa::put_text(out, 0, room, "-"); return; }
    u32 at = 0;
    const char* name = l->names + (u32)i * (u32)DUO_NAME_BYTES;
    for (u32 j = 0; j < (u32)DUO_NAME_BYTES && name[j] && at + 1u < room; ++j) out[at++] = name[j];
    out[at] = 0;
}

// (version 23) a new roll: the seed before (and its face) kept to turn back to; the new face is any but the one before
static u32 face_of(u32 seed) { u32 f; aa::udivmod(seed >> 11, 6u, &f); return f; }
static void roll_on(u32 seed) {
    if (!st.face_set) { st.face = (u8)face_of(st.seed); st.face_set = 1; }
    st.rolls[st.roll_at & 15u] = st.seed; st.faces[st.roll_at & 15u] = st.face;
    ++st.roll_at; if (st.roll_n < 16u) ++st.roll_n;
    u32 step; aa::udivmod(seed >> 7, 5u, &step);
    u32 f = st.face + 1u + step;
    if (f >= 6u) f -= 6u;
    st.face = (u8)f;
    st.seed = seed;
}
// The knobs' steps since the last frame, applied: the preset knob loads a preset, every other knob moves its setting.
static void apply_knobs() {
    for (u32 slot = 0; slot < (u32)aa::kSlots; ++slot) {
        const u32 now = turned[slot];
        const i32 d = (i32)(now - st.seen[slot]);
        st.seen[slot] = now;
        if (!d) continue;
        const u32 f = aa::kSlot[slot];
        if (f == aa::kNoSlot || f == aa::kPageSel) continue;
        if (f == aa::kRoll) {   // (version 23) ROLL: right, a new roll (the key's); left, back through the last ones
            for (i32 i = 0; i < (d > 0 ? d : -d); ++i) {
                if (d > 0) roll_on(aa::hash(st.seed + 0x6d2b79f5u));
                else if (st.roll_n) { --st.roll_at; --st.roll_n; st.seed = st.rolls[st.roll_at & 15u]; st.face = st.faces[st.roll_at & 15u]; }
            }
            continue;
        }
        if (f == aa::kJRoll) continue;   // (19 Dec 2026, John: "putting the dice graphic back") CHORDS' dice: its click rolls (shift + grey), a turn nothing
        if (f == aa::FJProg && st.s.v[aa::FJRoll]) {   // (19 Dec 2026, John: "just click and put a dice in front") on a roll, a turn
            st.s.v[aa::FJRoll] = 0;                     // of PROGRESSION leaves it: the list, where it was
            continue;
        }
        if (aa::is_oct(f) && on_drum(f == (u32)aa::kOctM)) {   // (11) DRUM, in OCTAVE's place on a drum
            const u32 g = f == (u32)aa::kOctM ? aa::FMDrum : aa::FADrum;
            const i32 v = (i32)st.s.v[g] + d;
            st.s.v[g] = (u8)(v < 0 ? 0 : v >= (i32)aa::kFieldN[g] ? (i32)aa::kFieldN[g] - 1 : v);
            continue;
        }
        if (aa::is_duo(f)) { duo_turn(f == (u32)aa::kDuoM, d); continue; }
        if (aa::is_oct(f)) { st.s.v[aa::FOcts] = (u8)aa::oct_turn(st.s.v[aa::FOcts], f == (u32)aa::kOctM, d); continue; }
        if (f == aa::FChordHit && simple_mode) {   // (19 Dec 2026, John) simple: five stops, none, a quarter, half, most, all
            i32 stop = (i32)aa::udiv((u32)st.s.v[f] + 2u, 5u) + d;
            stop = stop < 0 ? 0 : stop > 4 ? 4 : stop;
            st.s.v[f] = (u8)(stop * 5);
            continue;
        }
        if (f == aa::FPreset) { preset_turn(d); continue; }   // (18 Dec 2026) the presets, then the user slots
        if (f == aa::FHold && st.s.v[aa::FHold] == (u8)aa::HoldJourney) {   // (11) magic on: HOLD turns the keys' one, for later
            u32 k = aa::knob_step(f, st.s.v[aa::FHoldKeys], d);
            if (simple_mode && k > (u32)aa::Latch) k = (u32)aa::Latch;   // (19 Dec 2026, John) simple: off, hold, latch
            st.s.v[aa::FHoldKeys] = (u8)k;
            continue;
        }
        i32 v = (i32)aa::knob_step(f, st.s.v[f], d);
        if (simple_mode && f == aa::FHold && v > (i32)aa::Latch) v = (i32)aa::Latch;   // (19 Dec 2026, John) simple: off, hold, latch (chord, toggle and song stay in advanced)
        if ((u32)v == st.s.v[f]) continue;
        if (f == aa::FMeter) { const u32 was = st.s.v[f]; st.s.v[f] = (u8)v; aa::meter_turn(st.s, was); continue; }   // (V2.0) STEPS along, if a bar
        if (f == aa::FPreset) {
            const u8 hold = st.s.v[aa::FHold];
            aa::preset_into(st.s, (u32)v);
            st.s.v[aa::FHold] = hold;
            st.seed = aa::preset_seed((u32)v);
            st.face_set = 0;   // the preset's own roll: its face from the seed
            st.random_on = 0;   // (V2.0) RANDOM left
        } else {
            st.s.v[f] = (u8)v;
            if (f == aa::FJProg) { st.s.v[aa::FJRoll] = 0; st.jroll_n = 0; }   // (25) a progression picked ends the roll
        }
    }
}

// ---------------------------------------------------------------- painting

static i32 clampi(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }

static void outline(void* c, i32 x, i32 y, i32 w, i32 h, i32 pen, unsigned colour);

// The extra sounds' state for page 3's fourth column: "-" while no layer plays on one, else whether the base offers
// them, is ready, and how many of our notes it refused or let go lately (the unit too busy, or every extra taken).
static u32 extras_word(char* out, u32 room) {
    out[0] = 0;
    const bool wanted = st.s.v[aa::FASound] || st.s.v[aa::FMSound];
    if (!wanted) { aa::put_text(out, 0, room, "-"); return 0; }
    if (!extras_offered()) { aa::put_text(out, 0, room, "old base"); return 1; }
    if (!joined || !extras || !extras->ready) { aa::put_text(out, 0, room, "wait"); return 2; }
    if (st.pack_drum_at) { aa::put_text(out, 0, room, "use different"); return 5; }   // a pack's drum engine: plays only on the unit's drum (2 lines)
    if (st.lost_shown) { aa::put_text(out, aa::put_number(out, 0, room, st.lost_shown), room, " lost"); return 3; }
    aa::put_text(out, 0, room, "ready");
    return 4;
}

// EVOLVE's value: a knob, its pointer on one of five dots round it (off at the lower left, home at the lower right, as
// a knob's sweep), centred under the title. (Version 17 named the stage beside a smaller knob; 18 shows the knob alone,
// John: the knob already shows it. The page's foot names what the bar playing does: "lifted", "home".)
enum { EVOLVE_X = 420, EVOLVE_Y = 40, EVOLVE_DOTS = 17 };   // the top dot clear of the title, the lowest inside the header
static void paint_evolve(void* c, u32 stage, unsigned colour) {
    const i32 cx = EVOLVE_X << 4, cy = EVOLVE_Y << 4;
    gfx::ellipse(c, cx, cy, 12 << 4, 12 << 4, 28, P4);                     // the knob's rim, 1.5 pixels
    for (u32 i = 0; i < (u32)aa::JStages; ++i) {                            // the five positions, 60 degrees apart
        const i32 a = (-1200 + 600 * (i32)i);                               // tenths of a degree from straight up
        const i32 x = cx + ((EVOLVE_DOTS * 16 * gfx::sine(a)) >> 10), y = cy - ((EVOLVE_DOTS * 16 * gfx::cosine(a)) >> 10);
        gfx::ellipse(c, x, y, i == stage ? 40 : 26, i == stage ? 40 : 26, 0, i == stage ? (colour == P3 ? P4 : PWHITE) : P4);
    }
    const i32 a = -1200 + 600 * (i32)stage, sx = gfx::sine(a), cs = gfx::cosine(a);
    static gfx::Shape sh;                                                    // the pointer: a bar from the middle to the rim
    gfx::begin(sh);
    const i32 hx = (cs * 28) >> 10, hy = (sx * 28) >> 10;                   // half its width (1.5 pixels), across it
    const i32 tx = cx + ((11 * 16 * sx) >> 10), ty = cy - ((11 * 16 * cs) >> 10);
    gfx::point(sh, cx - hx, cy - hy); gfx::point(sh, tx - hx, ty - hy); gfx::point(sh, tx + hx, ty + hy); gfx::point(sh, cx + hx, cy + hy);
    gfx::end(sh);
    gfx::fill(c, sh, colour);
}

// One half of Oct A M (version 19: an OCTAVE knob on each layer's page): changed from the preset?
static bool oct_tweaked(bool move) {
    const u32 p = st.s.v[aa::FPreset] < aa::kPresets ? st.s.v[aa::FPreset] : 0u;
    return aa::oct_half(st.s.v[aa::FOcts], move) != aa::oct_half(aa::kPreset[p][aa::FOcts], move);
}
// (version 23) a dice, 23 across with rounded corners, white on black, centred on (cx, cy), showing `pips` (1 to 6)
static void paint_dice(void* c, i32 cx, i32 cy, u32 pips, unsigned col = PWHITE, i32 h = 11) {   // h: half its side (11: 23 px; 8: 17 px)
    op1f_paint_box(c, cx - h + 2, cy - h, 2 * h - 3, 2 * h + 1, col);
    op1f_paint_box(c, cx - h, cy - h + 2, 2 * h + 1, 2 * h - 3, col);
    op1f_paint_box(c, cx - h + 1, cy - h + 1, 2 * h - 1, 2 * h - 1, col);
    static const aa::u16 kPip[7] = {0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16d};   // a 3 x 3 grid, bit 8 top left
    for (u32 b = 0; b < 9; ++b) {
        if (!((kPip[pips <= 6u ? pips : 1u] >> (8u - b)) & 1u)) continue;
        const i32 sp = h >= 11 ? 6 : 4; const aa::i8 kAt[9] = {(aa::i8)-sp, 0, (aa::i8)sp, (aa::i8)-sp, 0, (aa::i8)sp, (aa::i8)-sp, 0, (aa::i8)sp};   // no division here: the unit offers no helper for it
        const i32 px = cx + kAt[b], py = cy + kAt[b < 3u ? 0u : b < 6u ? 1u : 2u];
        gfx::ellipse(c, (px << 4) + 8, (py << 4) + 8, h >= 11 ? 40 : 28, h >= 11 ? 40 : 28, 0, PBLACK);
    }
}
// (25, John) RATCHET TYPE as a picture: the repeats as note bars, level (x2, x3, x4) or rising up the chord (arp);
// the mute, the words "mute note". Bars 8 wide, 5 apart, the tallest 24, on a base line at cy + 12.
static i32 rtype_bars(void* c, i32 x, i32 base, u32 n, bool arp, i32 bw, i32 gap, unsigned ink, bool draw) {   // its bars; answers the width
    static const aa::u8 kRise[2][3] = {{12, 24, 0}, {10, 17, 24}};   // arp heights: two bars, three bars
    for (u32 i = 0; draw && i < n; ++i) {
        const i32 h = arp ? (i32)kRise[n - 2u][i] : 24;
        op1f_paint_box(c, x + (i32)i * (bw + gap), base - h, bw, h, ink);
    }
    return (i32)n * bw + ((i32)n - 1) * gap;
}
// (V2.0, John) mixed (6-8): both kinds, small, a slash between; the melody's only (9 on): an M after, in the melody's colour
static void paint_rtype(void* c, i32 cx, i32 cy, u32 t, unsigned ink = PWHITE, unsigned mel_ink = PWHITE) {
    const i32 base = cy + 12;
    const bool mel = t >= aa::kRTypeBase;
    if (mel) t -= aa::kRTypeBase;
    const i32 mw = mel ? gfx::width(aa::kInter16, "M") + 6 : 0;
    if (t == 0u) {   // (27, John) the mute: the words
        const char* w = mel ? "mute" : "mute note";
        const i32 x = cx - ((gfx::width(aa::kInter24, w) + mw) >> 1);
        gfx::text(c, aa::kInter24, x, cy + 7, w, ink);
        if (mel) gfx::text(c, aa::kInter16, x + gfx::width(aa::kInter24, w) + 6, cy + 1, "M", mel_ink);
        return;
    }
    i32 w = 0, x = 0;
    if (t >= 6u) {   // mixed: a, a slash, b
        const u32 a = t - 6u;
        const i32 aw = a ? rtype_bars(c, 0, 0, a + 1u, false, 6, 3, ink, false) : gfx::width(aa::kInter16, "mute");
        const i32 sw = gfx::width(aa::kInter16, "/"), bw = rtype_bars(c, 0, 0, a + 2u, false, 6, 3, ink, false);
        w = aw + 5 + sw + 5 + bw;
        x = cx - ((w + mw) >> 1);
        if (a) rtype_bars(c, x, base, a + 1u, false, 6, 3, ink, true); else gfx::text(c, aa::kInter16, x, base - 6, "mute", ink);
        gfx::text(c, aa::kInter16, x + aw + 5, base - 4, "/", ink);
        rtype_bars(c, x + aw + 10 + sw, base, a + 2u, false, 6, 3, ink, true);
    } else {
        const bool arp = t >= 4u;
        const u32 n = arp ? t - 2u : t + 1u;
        w = rtype_bars(c, 0, 0, n, arp, 8, 5, ink, false);
        x = cx - ((w + mw) >> 1);
        rtype_bars(c, x, base, n, arp, 8, 5, ink, true);
    }
    if (mel) gfx::text(c, aa::kInter16, x + w + 6, base - 12, "M", mel_ink);
}
// (29, John: the names are not obvious) SHAPE as a picture and a word: the shape's first 12 melody notes on a 4-note
// chord as a contour line (4 px a step, 3 px a note, two octaves at most), a dot on the first note; its name beside it.
// The random shapes show one fixed draw.
static void paint_shape(void* c, i32 cx, i32 cy, u32 shape, unsigned ink = PWHITE) {
    u32 rng = 0x2545f491u, walk = 0;
    const char* name = aa::kShapeCap[shape < aa::kShapes ? shape : 0u];
    const i32 iw = 44, gap = 7, x0 = cx - 54, base = cy + 11;   // the contour at a fixed place, the name after it
    const aa::Font& font = gfx::width(aa::kInter16, name) <= 120 - 6 - iw - gap - 4 ? aa::kInter16 : aa::kInter13;   // a long name, smaller
    i32 px = 0, py = 0;
    for (u32 k = 0; k < 12u; ++k) {
        u32 i = aa::shape_index(shape, k, 4u, rng, walk);
        if (i > 7u) i = 7u;
        const i32 x = x0 + (i32)k * 4, y = base - 3 * (i32)i;
        if (k) op1f_paint_line(c, px, py, x, y, 2, ink);
        else op1f_paint_box(c, x - 2, y - 2, 5, 5, ink);
        px = x; py = y;
    }
    gfx::text(c, font, x0 + iw + gap, cy + 6, name, ink);
}
// (11, John) JUMP WAY as a picture: an arrow up, down or both, and how many octaves beside it; "any" in words.
static void paint_jump(void* c, i32 cx, i32 cy, u32 t, unsigned ink, bool big, unsigned mel_ink = PWHITE) {
    static const char* const kN[9] = {"1", "1", "2", "2", "1", "2", "1-2", "1-2", "any"};
    static const aa::u8 kDir[9] = {1, 2, 1, 2, 3, 3, 1, 2, 0};   // 1 up, 2 down, 3 both
    const bool mel = t >= aa::kJTypeBase && t < aa::kJTypes;   // (V2.0, John) the melody's only: an M after
    if (mel) t -= aa::kJTypeBase;
    if (t > 8u) t = 0u;
    const aa::Font& font = big ? aa::kInter24 : aa::kInter16;
    const aa::Font& mf = big ? aa::kInter16 : aa::kInter13;
    const i32 mw = mel ? gfx::width(mf, "M") + (big ? 6 : 4) : 0;
    const i32 base = cy + (big ? 7 : 6);
    if (!kDir[t]) {
        const i32 x = cx - ((gfx::width(font, kN[t]) + mw) >> 1);
        gfx::text(c, font, x, base, kN[t], ink);
        if (mel) gfx::text(c, mf, x + gfx::width(font, kN[t]) + (big ? 6 : 4), base - (big ? 6 : 4), "M", mel_ink);
        return;
    }
    const i32 h = big ? 22 : 15, head = big ? 7 : 5, top = cy - (h >> 1), aw = 2 * head - 1;
    const i32 w = aw + (big ? 7 : 5) + gfx::width(font, kN[t]), mx = cx - ((w + mw) >> 1) + head - 1;
    const i32 y0 = top + ((kDir[t] & 1u) ? head : 0), y1 = top + h - ((kDir[t] & 2u) ? head : 0);
    op1f_paint_box(c, mx - 1, y0, 3, y1 - y0, ink);
    for (i32 i = 0; i < head; ++i) {
        if (kDir[t] & 1u) op1f_paint_box(c, mx - i, top + i, 2 * i + 1, 1, ink);
        if (kDir[t] & 2u) op1f_paint_box(c, mx - i, top + h - 1 - i, 2 * i + 1, 1, ink);
    }
    const i32 tx = mx + head + (big ? 7 : 5);
    gfx::text(c, font, tx, base, kN[t], ink);
    if (mel) gfx::text(c, mf, tx + gfx::width(font, kN[t]) + (big ? 6 : 4), base - (big ? 6 : 4), "M", mel_ink);
}
// (11, John) CLIMB as a picture: a stair of as many steps as rounds, rising or falling; off in words.
// (19 Dec 2026, John) CHORD HITS as a picture: four cells, each a single note or, as far as the amount goes, a chord (three notes stacked).
static void paint_chords(void* c, i32 cx, i32 cy, u32 v, unsigned ink) {
    const u32 n = aa::udiv(v + 2u, 5u);
    const i32 cw = 22, gap = 5, nw = 6, nh = 5, x0 = cx - (4 * cw + 3 * gap) / 2;
    for (u32 i = 0; i < 4u; ++i) {
        const i32 mx = x0 + (i32)i * (cw + gap) + (cw - nw) / 2;
        if (i < n) for (i32 r = 0; r < 3; ++r) op1f_paint_box(c, mx, cy + 8 - r * 7, nw, nh, ink);
        else op1f_paint_box(c, mx, cy + 1, nw, nh, P3);
    }
}
static void paint_climb(void* c, i32 cx, i32 cy, u32 v, unsigned ink, bool big) {
    if (!v || v > 6u) { gfx::text_centre(c, big ? aa::kInter24 : aa::kInter16, cx, cy + (big ? 7 : 6), "off", ink); return; }
    const bool up = v <= 3u;
    const i32 n = up ? (i32)v + 1 : (i32)v - 2, bw = big ? 10 : 7, gap = big ? 3 : 2, rise = big ? 6 : 4;
    const i32 w = n * bw + (n - 1) * gap, x0 = cx - (w >> 1), bottom = cy + (big ? 12 : 8);
    for (i32 i = 0; i < n; ++i) {
        const i32 h = rise * (1 + (up ? i : n - 1 - i));
        op1f_paint_box(c, x0 + i * (bw + gap), bottom - h, bw, h, ink);
    }
}
// (11, John) the bass PATTERN as a picture: its sixteen steps, a bar where the bass plays (taller: a higher note of
// its line), a dot where it rests, and its number after them.
static void paint_pattern(void* c, i32 cx, i32 cy, u32 v, unsigned ink) {
    if (!v) { gfx::text_centre(c, aa::kInter24, cx, cy + 7, "off", ink); return; }
    char num[8]; const u32 nl = aa::put_number(num, 0, sizeof num, v);
    if (aa::tweaked(st.s, aa::FAnchor)) aa::put_text(num, nl, sizeof num, "*");
    const i32 w = 16 * 5 - 2 + 7 + gfx::width(aa::kInter16, num), x0 = cx - (w >> 1), bottom = cy + 11;
    for (u32 i = 0; i < 16u; ++i) {
        const u32 hit = aa::anchor_at(v, i, 0u);
        const i32 x = x0 + 5 * (i32)i;
        if (hit) { const i32 h = 9 + 4 * (i32)(hit - 1u); op1f_paint_box(c, x, bottom - h, 3, h, ink); }
        else op1f_paint_box(c, x, bottom - 3, 3, 3, P4);
    }
    gfx::text(c, aa::kInter16, x0 + 16 * 5 - 2 + 7, bottom, num, ink);
}
// The header, one row as the OP-1's own pages: each knob's title in its colour, its value large under it; the shift
// row while shift is held. A place with no knob stays empty. The page's name is at the foot (paint_page_name).
// (11, John) a setting with no effect now, for what others are set to: drawn grey (kept in its place, still turnable).
// A layer is silent with its PATTERN off (bass) or NOTES at 0% (melody), or solo'd out; on a drum with one drum key
// its pitch means nothing (BASS NOTE, SHAPE, WANDER, STACK); a kind or a range means nothing while its amount is 0.
static bool idle(u32 f) {
    const aa::Settings& s = st.s;
    const bool bass_off = s.v[aa::FAnchor] == 0 || s.v[aa::FMute] == (u8)aa::MuteBass;
    const bool mel_off = s.v[aa::FDensity] == 0 || s.v[aa::FMute] == (u8)aa::MuteMelody;
    const bool bass_key = s.v[aa::FASound] > 8u, mel_key = s.v[aa::FMSound] > 8u && s.v[aa::FMDrum] != 0u;
    switch (f) {
    case aa::FALen: case aa::kOctA: case aa::FASound: case aa::FADrum: return bass_off;
    case aa::FBassLow: return bass_off || bass_key;
    case aa::FJChange: return s.v[aa::FHold] != (u8)aa::HoldJourney;
    case aa::FQuant: return s.v[aa::FHold] != (u8)aa::Latch && s.v[aa::FHold] != (u8)aa::HoldAll;
    case aa::FMLen: case aa::kOctM: case aa::FMSound: case aa::FMDrum: case aa::FShift: case aa::FGroove: return mel_off;
    case aa::FShape: case aa::FWander: case aa::FStack: case aa::FChordHit: return mel_off || mel_key;
    case aa::FWRange: return mel_off || mel_key || s.v[aa::FWander] == 0;
    case aa::FGLong: return mel_off || s.v[aa::FGroove] == 0;
    case aa::FRType: return s.v[aa::FRatchet] == 0;
    case aa::FJType: return s.v[aa::FJump] == 0;
    case aa::FAType: return s.v[aa::FAccent] == 0;
    case aa::FClimb: return (bass_off || bass_key) && (mel_off || mel_key);
    case aa::FHold: return s.v[aa::FHold] == (u8)aa::HoldJourney;   // (11) magic leads: held keys only take over
    case aa::FJKey: case aa::FJBars: case aa::FJStyle: case aa::FJAmount: case aa::FJChord: case aa::FJProg: case aa::kJRoll:
        return s.v[aa::FHold] != (u8)aa::HoldJourney;   // (11) magic off
    }
    return false;
}
// (11, John: "can't work out why") why idle(f): the setting to change, in a few words for the tip
static const char* idle_why(u32 f) {
    const aa::Settings& s = st.s;
    switch (f) {
    case aa::FHold: return "Magic is on: keys take over.";
    case aa::FJKey: case aa::FJBars: case aa::FJStyle: case aa::FJAmount: case aa::FJChord: case aa::FJProg: case aa::kJRoll:
        return "Turn magic on: shift + click blue.";
    case aa::FRType: return "RATCHET is at 0%.";
    case aa::FJType: return "OCT JUMP is at 0%.";
    case aa::FAType: return "ACCENT is at 0%.";
    case aa::FGLong: if (s.v[aa::FGroove] == 0) return "GROOVE is at 0%."; break;
    case aa::FWRange: if (s.v[aa::FWander] == 0) return "WANDER is at 0%."; break;
    }
    const bool bass = f == aa::FALen || f == aa::kOctA || f == aa::FASound || f == aa::FADrum || f == aa::FBassLow;
    if (bass && s.v[aa::FMute] == (u8)aa::MuteBass) return "Bass is muted (the mixer).";
    if (bass && s.v[aa::FAnchor] == 0) return "PATTERN is off: no bass.";
    if (bass) return "Bass on one drum key.";
    if (f == aa::FClimb) return "No layer plays a pitch.";
    if (s.v[aa::FMute] == (u8)aa::MuteMelody) return "Melody is muted (the mixer).";
    if (s.v[aa::FDensity] == 0) return "NOTES is at 0%: no melody.";
    return "Melody on one drum key.";
}
static u32 rate_flip;   // (11, John) a value of two parts, taking turns: 0 its first (a swung RATE's swing, an amount, HOLD's keys), 1 its second
// (V2.0, John) a value's second part, shown in turn with its first: HOLD with magic on (first the keys' hold, which
// the knob turns, then "magic"). The amounts' types are not: VARIATION's rows show them already. False: one part.
static bool second_part(u32 f, char* out, u32 cap, u32& g) {
    g = aa::FCount;
    if (f != aa::FHold || st.s.v[aa::FHold] != (u8)aa::HoldJourney) return false;
    aa::put_text(out, 0, cap, "magic");
    return true;
}

static void paint_morph(void* c);
static u32 morph_sig();
static unsigned shade_of(u32 hex, u32 l);
static u32 role_hex(u32 role, u32 i);
static i32 head_dy;   // (11) VARIATION: the active row's place, the header's painting moved down
static void paint_header(void* c, bool shift) {
    for (u32 k = 0; k < 4; ++k) {
        const u32 slot = knob_slot(k, shift), f = aa::kSlot[slot];
        const i32 mid = 60 + 120 * (i32)k;
        if (f == aa::kNoSlot) continue;
        const bool dim = idle(f);   // (11) no effect now: grey
        const unsigned label = dim ? P3 : KNOB[k];
        if (simple_mode && shift && page != 0u && f != aa::kPageSel) continue;   // (31) simple: no shift row but MAIN's
        if (f == aa::kPageSel) {   // (version 21) the page picker shows it, over the scene
            continue;   // (11) TIMING, once here, is PACE's click: the foot shows it with shift held
        }
        if (f == aa::FShape) {   // (29) the shape drawn: its notes as a little piano roll
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "SHAPE", label);
            paint_shape(c, mid, 38 + head_dy, st.s.v[aa::FShape] < aa::kShapes ? st.s.v[aa::FShape] : 0u, dim ? P3 : PWHITE);
            continue;
        }
        if (f == aa::FRType) {   // (25) the ratchet's kind drawn: bars level or rising
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "RATCHET TYPE", label);
            paint_rtype(c, mid, 38 + head_dy, st.s.v[aa::FRType] < aa::kRTypes ? st.s.v[aa::FRType] : 0u, dim ? P3 : PWHITE, dim ? P3 : PMEL);
            continue;
        }
        if (f == aa::kRoll) {   // (version 23) ROLL: a dice whose face is the roll's (the same roll, the same face)
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "ROLL", KNOB[k]);
            if (!st.face_set) { st.face = (u8)face_of(st.seed); st.face_set = 1; }
            paint_dice(c, mid, 38 + head_dy, st.face + 1u);
            continue;
        }
        if (f == aa::kJRoll) {   // (version 25) CHORDS: a dice, its face the roll's; grey before the first roll
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "CHORDS", label);
            const u32 r = st.s.v[aa::FJRoll];
            paint_dice(c, mid, 38 + head_dy, r ? aa::umod(r, 6u) + 1u : 5u, r && !dim ? PWHITE : P3);
            continue;
        }
        if (aa::is_oct(f) && on_drum(f == (u32)aa::kOctM)) {   // (11, John) DRUM in OCTAVE's place on a drum (an octave means nothing there): the drum key
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "DRUM", label);
            aa::caption(st.text, sizeof st.text, st.s, f == (u32)aa::kOctM ? aa::FMDrum : aa::FADrum);
            gfx::fit(aa::kInter24, st.text, 112);
            gfx::text_centre(c, aa::kInter24, mid, 45 + head_dy, st.text, dim ? P3 : PWHITE);
            continue;
        }
        if (aa::is_oct(f)) {   // OCTAVE: -2 to +2, one half of FOcts
            const bool move = f == (u32)aa::kOctM;
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "OCTAVE", label);
            u32 n = aa::put_signed(st.text, 0, sizeof st.text, (i32)aa::oct_half(st.s.v[aa::FOcts], move) - 2);
            if (oct_tweaked(move)) aa::put_text(st.text, n, sizeof st.text, "*");
            gfx::text_centre(c, aa::kInter24, mid, 45 + head_dy, st.text, dim ? P3 : PWHITE);
            continue;
        }
        if (f == aa::FMorph) {   // (V2.0, John) MORPH, on MAIN's red knob: a little dial and its number
            if (view == (u32)VIEW_MORPH) continue;   // (18 Dec 2026, John) the MORPH view's own knob is the one: none in the header
            const i32 d2 = (i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid, d = d2 >> 1, ad = d2 < 0 ? -d2 : d2, dx = mid - 28, dyy = 36 + head_dy, t = (d2 * 135) >> 1;
            const unsigned ink = dim ? P3 : d2 < 0 ? C(0x40c0ff) : d2 > 0 ? C(0xff8c1a) : PWHITE; (void)d;
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "MORPH", label);
            gfx::ellipse(c, dx * 16, dyy * 16, 15 * 16, 15 * 16, 0, d2 ? shade_of(d2 < 0 ? 0x40c0ff : 0xff8c1a, 60u + (u32)ad * 5u) : P3);
            gfx::ellipse(c, dx * 16, dyy * 16, 12 * 16, 12 * 16, 0, PBLACK);
            op1f_paint_line(c, dx + ((5 * gfx::sine(t)) >> 10), dyy - ((5 * gfx::cosine(t)) >> 10), dx + ((13 * gfx::sine(t)) >> 10), dyy - ((13 * gfx::cosine(t)) >> 10), 3, ink);
            u32 n2 = aa::put_text(st.text, 0, sizeof st.text, "");
            aa::caption(st.text, sizeof st.text, st.s, f); (void)n2;
            gfx::text_centre(c, aa::kInter24, mid + 18, 45 + head_dy, st.text, ink);
            continue;
        }
        if (aa::is_duo(f)) {   // the layer's page with shift: dragonfly duo's sound, by name
            {   // (version 23, John) shown only while the layer plays on dragonfly duo; elsewhere the place stays empty
                const DuoLink* dl = duo_link();
                const i32 dn = duo_sound_of(f == (u32)aa::kDuoM);
                if (!dl || dn < 0 || !((dl->riding >> (u32)dn) & 1u)) continue;
            }
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "VOICE", KNOB[k]);
            duo_caption(st.text, sizeof st.text, f == (u32)aa::kDuoM);
            gfx::fit(aa::kInter14, st.text, 112);
            gfx::text_centre(c, aa::kInter14, mid, 41 + head_dy, st.text, PWHITE);
            continue;
        }
        if (f == aa::FJProg && st.s.v[aa::FJRoll]) {   // (19 Dec 2026, John) PROGRESSION on a roll: a small dice, its face the roll's, then the numerals
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "PROGRESSION", label);
            aa::caption(st.text, sizeof st.text, st.s, f);
            gfx::fit(aa::kInter24, st.text, 112 - 22);
            const i32 tw = gfx::width(aa::kInter24, st.text), left = mid - (17 + 7 + tw) / 2;   // a small dice 17, gap 7, the numerals
            paint_dice(c, left + 8, 37 + head_dy, aa::umod(st.s.v[aa::FJRoll], 6u) + 1u, dim ? P3 : PWHITE, 8);
            gfx::text(c, aa::kInter24, left + 24, 45 + head_dy, st.text, dim ? P3 : PWHITE);
            continue;
        }
        if (f == aa::FJAmount) {   // EVOLVE (version 17): a knob of five positions, and the stage's name beside it
            gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, "EVOLVE", label);
            paint_evolve(c, aa::stage_of(st.s.v[f]), dim ? P3 : KNOB[k]);
            continue;
        }
        u32 n = aa::put_text(st.text2, 0, sizeof st.text2, aa::kTitle[f]);
        for (u32 i = 0; i < n; ++i) if (st.text2[i] >= 'a' && st.text2[i] <= 'z') st.text2[i] = (char)(st.text2[i] - 32);   // RATE
        gfx::text_centre(c, aa::kInter13, mid, 17 + head_dy, st.text2, label);
        if ((f == aa::FJType || f == aa::FClimb) && aa::tweaked(st.s, f)) gfx::text(c, aa::kInter24, mid + (f == aa::FClimb ? 23 : (st.s.v[f] % aa::kJTypeBase == 6u || st.s.v[f] % aa::kJTypeBase == 7u ? 35 : 22) + (st.s.v[f] >= aa::kJTypeBase ? (st.s.v[f] % aa::kJTypeBase == 8u ? 14 : 8) : 0)), 45 + head_dy, "*", dim ? P3 : PWHITE);   // changed from the preset
        if (f == aa::FJType) { paint_jump(c, mid, 37 + head_dy, st.s.v[f], dim ? P3 : PWHITE, true, dim ? P3 : PMEL); continue; }
        if (f == aa::FClimb) { paint_climb(c, mid, 36 + head_dy, st.s.v[f], dim ? P3 : PWHITE, true); continue; }
        if (f == aa::FChordHit) { paint_chords(c, mid, 36 + head_dy, st.s.v[f], dim ? P3 : PWHITE); continue; }
        if (f == aa::FAnchor) { paint_pattern(c, mid, 37 + head_dy, st.s.v[f], dim ? P3 : PWHITE); continue; }
        if (f == aa::FRate && st.s.v[f] >= aa::kStraight) {   // (11, John) a swung rate: the rate, its swing small under it
            const char* cap = aa::kRateCap[st.s.v[f]];
            u32 at = 0; while (cap[at] && cap[at] != 's') ++at;
            if (rate_flip) n = aa::put_text(st.text, 0, sizeof st.text, cap[0] == '8' ? "1/8" : cap[0] == '1' ? "1/16" : "1/32");
            else { n = aa::put_text(st.text, 0, sizeof st.text, "swing "); n = aa::put_text(st.text, n, sizeof st.text, cap[at] ? cap + at + 1 : ""); }
            const bool changed_rate = aa::tweaked(st.s, f);
            gfx::fit(aa::kInter24, st.text, 116);
            if (changed_rate) { n = 0; while (st.text[n]) ++n; aa::put_text(st.text, n, sizeof st.text, "*"); }
            gfx::text_centre(c, aa::kInter24, mid, 45 + head_dy, st.text, dim ? P3 : PWHITE);
            continue;
        }
        u32 second = aa::FCount;
        const bool two = rate_flip && second_part(f, st.text, sizeof st.text, second);   // (V2.0, John) its second part's turn
        if (!two) aa::caption(st.text, sizeof st.text, st.s, f);
        const bool rnd = f == aa::FPreset && st.random_on;   // (V2.0) after RANDOM: random*, until PRESET turns
        if (rnd) aa::put_text(st.text, 0, sizeof st.text, "random");
        else if (f == aa::FPreset && st.user) {   // (18 Dec 2026, John) a user slot: "user 2", "user 2 empty" before anything is saved in it
            u32 un = aa::put_text(st.text, 0, sizeof st.text, "user ");
            un = aa::put_number(st.text, un, sizeof st.text, st.user);
            if (!((user_file[2] >> (st.user - 1u)) & 1u)) aa::put_text(st.text, un, sizeof st.text, " empty");
        }
        const bool changed = rnd || (f == aa::FPreset && simple_mode && hidden_changed()) || (two ? second < aa::FCount && aa::tweaked(st.s, second) : aa::tweaked(st.s, f));
        gfx::fit(aa::kInter24, st.text, changed ? 100 : 112);
        if (changed) { n = 0; while (st.text[n]) ++n; aa::put_text(st.text, n, sizeof st.text, "*"); }
        unsigned vc = dim && !(two && f == aa::FHold) ? P3 : PWHITE;   // "magic" white: it leads
        if (f == aa::FJKey && st.key_offer) {   // (11, John) the key a held chord offers, orange until KEY is clicked
            const u32 o = st.key_offer - 1u;
            const u32 at = aa::put_text(st.text, 0, sizeof st.text, aa::key_name(o & 0xffu, ((o >> 8) & 1u) != 0));
            if ((o >> 8) & 1u) aa::put_text(st.text, at, sizeof st.text, "m");
            vc = PORANGE;
        }
        gfx::text_centre(c, aa::kInter24, mid, 45 + head_dy, st.text, vc);
    }
}

// What each of the sixteen steps on show holds (a chord of C E G stands in when none is held, so the pattern shows).
struct Step { u8 section, reps, jumped, index; };
// A layer solo'd out: it keeps its place on the page, drawn grey and still, and sends no notes.
static bool layer_off(u32 section) {
    const u32 solo = st.s.v[aa::FMute];
    return (section == 0 && solo == (u32)aa::MuteBass) || (section == 1 && solo == (u32)aa::MuteMelody);
}
static Step steps_shown[16];
static u32 window_base;

static void plan_window() {
    const u32 steps = aa::steps_of(st.s);
    const u32 now = st.running && st.played < 64u ? st.played : 0;
    window_base = now & ~15u;
    bool same_plan = st.plan_made && st.plan_chord_n == st.chord_n && st.plan_seed == st.seed_now && st.plan_loops == st.loops &&
                     st.plan_base == window_base;
    for (u32 f = 0; same_plan && f < aa::FCount; ++f) same_plan = st.plan_settings[f] == st.s.v[f];
    for (u32 i = 0; same_plan && i < 8; ++i) same_plan = st.plan_chord[i] == st.chord[i];
    if (same_plan) return;
    st.plan_made = 1; st.plan_chord_n = st.chord_n; st.plan_seed = st.seed_now; st.plan_loops = st.loops; st.plan_base = window_base;
    for (u32 f = 0; f < aa::FCount; ++f) st.plan_settings[f] = st.s.v[f];
    for (u32 i = 0; i < 8; ++i) st.plan_chord[i] = st.chord[i];
    static const u8 kStandIn[3] = {60, 64, 67};
    const u8* chord = st.chord_n ? st.chord : kStandIn;
    const u32 n = st.chord_n ? st.chord_n : 3u;
    u32 moves = 0, rng = st.seed_now, walk = 0, last_anchor = 0;
    aa::Settings shown; copy_settings(shown, st.s); aa::with_morph(shown);   // (V2.0) MORPH: the steps as they will play
    for (u32 i = 0; i < 16; ++i) { steps_shown[i].section = 2; steps_shown[i].reps = 0; steps_shown[i].jumped = 0; steps_shown[i].index = 0; }
    for (u32 pos = 0; pos < steps && pos < window_base + 16u; ++pos) {
        const aa::StepPlan p = aa::plan_step(chord, n, chord, n, st.seed_now, st.loops, shown, pos, moves, rng, walk, last_anchor, n >= 2);
        if (p.section == 0) last_anchor = (u32)aa::fold(p.pitch);
        if (pos < window_base) continue;
        Step& s = steps_shown[pos - window_base];
        s.section = p.section; s.reps = p.reps; s.jumped = p.jumped; s.index = p.index;
    }
}

static u32 width_class(u32 len_choice) { const u32 p = aa::kLenPct[len_choice]; return p == 0 || p >= 150 ? 2 : p <= 50 ? 0 : 1; }
static const i32 kBarScale[3] = {614, 819, 1024};   // the lanes' bar for each width class
// The song hold's line at the page's foot: where the song is ("SONG  verse - Am7"), or what is missing (no song pack,
// no song yet, the tape stopped). Empty with another hold.
static char song_line[48];
static unsigned song_col;
// (31, John: graphics, not a load of words) the hold's line as pictures where it can be: an icon for what to do (play,
// record), the loop's chords as discs (the one playing lit), the bars as dots, home and lifted as marks.
struct Foot { u32 kind, icon, n, bar, bars, tag, held; i32 lit; char chord[4][12]; char word[12]; };
enum { FOOT_TEXT = 0, FOOT_CHORDS = 1, FOOT_SONG = 2, ICON_NONE = 0, ICON_PLAY = 1, ICON_REC = 2, TAG_NONE = 0, TAG_HOME = 1, TAG_LIFT = 2 };
static Foot foot;
static u32 song_done;          // the line is a done message (a print finished): painted with its disc
static u32 song_sig;
static void make_hold_line(u32 ms);
static u32 extras_word(char* out, u32 room);
// (version 19) the extra sounds' trouble, once a column of page 3, is a red message at the foot, shown only while
// there is trouble; it stands in for the hold's line (a print's done message stays).
static u32 asmade_at, asmade_on;   // (19 Dec 2026, John) PRESET's click put the hidden settings back: "hop as made", 2.5 s
static void make_song_line(u32 ms) {
    make_hold_line(ms);
    if (asmade_on && ms - asmade_at < 2500u) {   // green tick: done
        u32 n = st.user ? aa::put_number(song_line, aa::put_text(song_line, 0, sizeof song_line, "user "), sizeof song_line, st.user)
                        : aa::put_text(song_line, 0, sizeof song_line, aa::kPresetCap[st.s.v[aa::FPreset]]);
        aa::put_text(song_line, n, sizeof song_line, st.user ? " as saved" : " as made");
        song_col = PGREEN; song_done = 1; foot.kind = FOOT_TEXT;
        song_sig = aa::hash(0xa5ade000u + st.s.v[aa::FPreset] + st.user * 256u) | 1u;
        return;
    }
    asmade_on = 0;
    if (song_done) return;
    char w[24];
    const u32 how = extras_word(w, sizeof w);
    if (how != 1u && how != 3u && how != 5u) return;
    if (how == 1u) aa::put_text(song_line, 0, sizeof song_line, "extra sounds need a newer base");
    else if (how == 5u) aa::put_text(song_line, 0, sizeof song_line, "this drum engine can't play here");
    else aa::put_text(song_line, aa::put_text(song_line, 0, sizeof song_line, w), sizeof song_line, ": the unit is busy");
    song_col = PRED; song_done = 2; foot.kind = FOOT_TEXT;
    u32 h = 77u;
    for (u32 i = 0; song_line[i]; ++i) h = aa::hash(h + (u8)song_line[i]);
    song_sig = h | 1u;
}
static void make_hold_line(u32 ms) {
    static u32 ticks_seen, ticks_at;
    song_line[0] = 0; song_col = P4; song_done = 0; foot.kind = FOOT_TEXT; foot.n = 0; foot.lit = -1; foot.icon = ICON_NONE; foot.tag = TAG_NONE; foot.bars = 0; foot.held = 0; foot.word[0] = 0;
    const u32 hold = st.s.v[aa::FHold];
    if (hold != (u8)aa::HoldSong && hold != (u8)aa::HoldJourney) { song_sig = 0; return; }
    const u32 ft = follow_ticks;
    if (ft != ticks_seen) { ticks_seen = ft; ticks_at = ms; }
    const bool ticking = ms - ticks_at < 300u;   // the clock stood still: the tape is not playing
    if (hold == (u8)aa::HoldJourney) {   // "JOURNEY  bar 3 / 8  -  Am7", or what to do
        u32 at = 0;   // (version 19: no "JOURNEY" before it, the page's name at the right says it)
        const aa::Journey j = aa::journey_of(st.s);
        if (!&op1f_tape_capture_1) { aa::put_text(song_line, at, sizeof song_line, "needs base 71 or later"); song_col = PORANGE; }
        else if (st.s.v[aa::FPlay] == (u8)aa::PlayPrint && solo == 2u) { aa::put_text(song_line, 0, sizeof song_line, "printed: press stop"); song_col = PGREEN; song_done = 1; }
        else if (!ticking || journey_state == 0u) {
            const u8 pm = st.s.v[aa::FPlay];
            at = aa::put_text(song_line, at, sizeof song_line, pm == (u8)aa::PlayArp ? "press PLAY: " : pm == (u8)aa::PlayPrint ? "record the tape: " : "play the tape: ");
            // (version 25, John) the loop's chords by name, so a style, progression or roll is heard and seen
            aa::Journey plain = j; plain.amount = 0;
            const u32 bars = aa::jbars(j.bars);
            u32 per = j.chord > 2u ? 2u : j.chord;
            while (per && (2u << per) > bars) --per;
            const u32 shown = (bars >> per) < 4u ? (bars >> per) : 4u;   // (11, John) only the chords the loop plays
            for (u32 i = 0; i < shown; ++i) {
                aa::JBar b; char ch[12];
                aa::journey_bar(plain, i << per, b);
                aa::journey_name(b, ch);
                if (i) at = aa::put_text(song_line, at, sizeof song_line, "  ");
                at = aa::put_text(song_line, at, sizeof song_line, ch);
                aa::put_text(foot.chord[i], 0, sizeof foot.chord[i], ch);
            }
            song_col = T_TITLE;
            foot.kind = FOOT_CHORDS; foot.n = shown; foot.icon = pm == (u8)aa::PlayPrint ? ICON_REC : ICON_PLAY;
        } else {
            const u32 bar = journey_bar_now;
            aa::JBar b;
            aa::journey_bar(j, bar, b);
            char ch[12];
            aa::journey_name(b, ch);
            at = aa::put_text(song_line, at, sizeof song_line, "bar ");
            at = aa::put_number(song_line, at, sizeof song_line, bar + 1u);
            at = aa::put_text(song_line, at, sizeof song_line, " / ");
            at = aa::put_number(song_line, at, sizeof song_line, aa::jbars(j.bars));
            at = aa::put_text(song_line, at, sizeof song_line, "  -  ");
            at = aa::put_text(song_line, at, sizeof song_line, ch);
            if (b.home) aa::put_text(song_line, at, sizeof song_line, "  -  home");          // (version 18) what EVOLVE does here
            else if (b.lift) aa::put_text(song_line, at, sizeof song_line, "  -  lifted");
            song_col = PWHITE;
            // (31) the pictures: the loop's four chords, the one playing lit (as heard: EVOLVE may have moved it)
            aa::Journey plain = j; plain.amount = 0;
            const u32 bars = aa::jbars(j.bars);
            u32 per = j.chord > 2u ? 2u : j.chord;
            while (per && (2u << per) > bars) --per;
            const u32 shown = (bars >> per) < 4u ? (bars >> per) : 4u;   // (11, John) only the chords the loop plays
            for (u32 i = 0; i < shown; ++i) { aa::JBar pb; aa::journey_bar(plain, i << per, pb); aa::journey_name(pb, foot.chord[i]); }
            foot.lit = (i32)aa::umod((aa::umod(bar, bars) >> per), shown);
            aa::put_text(foot.chord[foot.lit], 0, sizeof foot.chord[0], ch);
            {   // (11, John) a chord held plays in its place: the lit disc names it
                u8 held[8]; u32 hn = 0;
                const u32 was = op1f_mask();
                for (u32 i = 0; i < engine.down_n && hn < 8u; ++i) held[hn++] = engine.down[i].note;
                op1f_unmask(was);
                if (hn) {
                    const u32 k = aa::chord_key(held, hn);
                    const u32 at2 = aa::put_text(foot.chord[foot.lit], 0, sizeof foot.chord[0], aa::key_name(k & 0xffu, (k & 0x100u) != 0));
                    if (k & 0x100u) aa::put_text(foot.chord[foot.lit], at2, sizeof foot.chord[0], "m");
                    foot.held = 1;
                    at = aa::put_text(song_line, at, sizeof song_line, "  held ");
                    aa::put_text(song_line, at, sizeof song_line, foot.chord[foot.lit]);
                }
            }
            foot.kind = FOOT_CHORDS; foot.n = shown; foot.bar = aa::umod(bar, bars); foot.bars = bars;
            foot.tag = b.home ? TAG_HOME : b.lift ? TAG_LIFT : TAG_NONE;
        }
        u32 h = song_col;
        for (u32 i = 0; song_line[i]; ++i) h = aa::hash(h + (u8)song_line[i]);
        song_sig = h | 1u;
        return;
    }
    u32 at = aa::put_text(song_line, 0, sizeof song_line, "SONG  ");
    if (!&songwriter_link) { aa::put_text(song_line, at, sizeof song_line, "Song Writer is not installed"); song_col = PORANGE; }
    else if (!songwriter_link.ready) { aa::put_text(song_line, at, sizeof song_line, "no song yet: open Song Writer first"); song_col = PORANGE; }
    else if (!ticking || song_state == 0u) {
        char sec[8];
        foot.kind = FOOT_SONG; foot.icon = ICON_PLAY;   // (31) a play mark, and the section it starts from
        if (aa::song_section(songwriter_link, songwriter_link.from, sec)) { aa::put_text(foot.word, 0, sizeof foot.word, sec); at = aa::put_text(song_line, at, sizeof song_line, "play the tape (from the "); at = aa::put_text(song_line, at, sizeof song_line, sec); aa::put_text(song_line, at, sizeof song_line, ")"); }
        else aa::put_text(song_line, at, sizeof song_line, "play the tape");
        song_col = T_TITLE;
    }
    else if (song_state == 2u) aa::put_text(song_line, at, sizeof song_line, "past the range's end");
    else {
        char sec[8], ch[12];
        const u32 p = song_p;
        if (aa::song_section(songwriter_link, p, sec)) { aa::put_text(foot.word, 0, sizeof foot.word, sec); at = aa::put_text(song_line, at, sizeof song_line, sec); at = aa::put_text(song_line, at, sizeof song_line, "  -  "); }
        if (aa::song_chord_name(songwriter_link, p, ch, sizeof ch)) { aa::put_text(song_line, at, sizeof song_line, ch); aa::put_text(foot.chord[0], 0, sizeof foot.chord[0], ch); foot.n = 1; foot.lit = 0; }
        song_col = PWHITE; foot.kind = FOOT_SONG;   // (31) the section's name, then its chord as a lit disc
    }
    u32 h = song_col;
    for (u32 i = 0; song_line[i]; ++i) h = aa::hash(h + (u8)song_line[i]);
    song_sig = h | 1u;
}
// (version 17) a print done says so as John's messages do: size 16, after a green disc with a tick (a pack cannot take
// the tape out of record, so the owner presses stop). The disc, 21 across, sits on the middle of size 16's lowercase.
enum { MARK = 21 };
static u8 mark_circle[MARK * MARK], mark_tick[MARK * MARK], mark_bang[MARK * MARK], mark_play[MARK * MARK], mark_rec[MARK * MARK], marks_made;
static bool in_stroke(i32 px, i32 py, i32 ax, i32 ay, i32 bx, i32 by, i32 half) {   // within half of the segment a-b (all x8)
    const i32 dx = bx - ax, dy = by - ay, qx = px - ax, qy = py - ay;
    const i32 len2 = dx * dx + dy * dy, dot = qx * dx + qy * dy;
    if (dot < 0 || dot > len2) return false;
    const i32 cr = qx * dy - qy * dx;
    return cr * cr <= half * half * len2;
}
static bool in_disc(i32 px, i32 py, i32 cx, i32 cy, i32 r) { const i32 dx = px - cx, dy = py - cy; return dx * dx + dy * dy <= r * r; }
static void make_marks() {   // Loop Repeat's marks, 4 x 4 samples a pixel, the tick's ink centred on the disc both ways
    const i32 M = MARK * 4;
    for (i32 y = 0; y < MARK; ++y) for (i32 x = 0; x < MARK; ++x) {
        u32 inc = 0, tick = 0, bang = 0, play = 0, rec = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
            const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1;
            if (in_disc(px, py, M, M, M)) ++inc;
            if ((px > M - 9 && px < M + 9 && py > M - 45 && py < M + 13) || in_disc(px, py, M, M + 35, 10)) ++bang;
            if (in_stroke(px, py, M - 36, M - 1, M - 12, M + 23, 9) || in_stroke(px, py, M - 12, M + 23, M + 36, M - 25, 9)
                || in_disc(px, py, M - 12, M + 23, 9)) ++tick;
            const i32 dy = py > M ? py - M : M - py;   // (31) play: a triangle pointing right, its weight on the middle
            if (px >= M - 26 && px <= M + 38 && dy * 2 <= M + 38 - px) ++play;
            if (in_disc(px, py, M, M, 34)) ++rec;   // (31) record: a dot
        }
        mark_circle[y * MARK + x] = (u8)aa::udiv(inc * 255u, 16u);
        mark_tick[y * MARK + x] = (u8)aa::udiv(tick * 255u, 16u);
        mark_bang[y * MARK + x] = (u8)aa::udiv(bang * 255u, 16u);
        mark_play[y * MARK + x] = (u8)aa::udiv(play * 255u, 16u);
        mark_rec[y * MARK + x] = (u8)aa::udiv(rec * 255u, 16u);
    }
    marks_made = 1;
}
// (version 19) the page's name at the foot's right, white: MAIN (ARP until version 23), ANCHOR, MOVE, VARY, JOURNEY (version 22: no dots).
enum { PAGE_RIGHT = 480, PAGE_CELL_W = 117, PAGE_CELL_H = 24 };   // (31, John) a lit picker tab, the size of the shift foot's cells (the fourth)
static const char* const kPageTab[aa::kPages] = {"main", "bass", "melody", "variation", "feel", "magic", "timing"};   // (30) the tabs' short names
static void paint_page_name(void* c) {
    const u32 pg = page_on(page, st.s.v[aa::FHold]) ? page : 0u;
    const i32 x = PAGE_RIGHT - PAGE_CELL_W, y = SCREEN_H - 8 - 18;   // the foot cells' row
    op1f_paint_box(c, x, y, PAGE_CELL_W, PAGE_CELL_H, P2);   // (John) unlit: a white block is too bright at night
    gfx::text_centre(c, aa::kInter13, x + PAGE_CELL_W / 2, y + 17, kPageTab[pg], pg == 1u ? PBASS : pg == 2u ? PMEL : PWHITE);   // (V2.0) a layer's page in its colour
}
// (31, John) MAIN, shift held: the foot offers simple (the blue knob's click) and advanced (the ochre's), each a disc in
// its knob's colour with a ring of ticks (a knob to click), the one in use lit as the picker's tab is: a white box.
static void paint_click_disc(void* c, i32 cx, i32 cy, unsigned col, unsigned tick) {
    gfx::ellipse(c, cx << 4, cy << 4, 5 << 4, 5 << 4, 0, col);
    static const aa::i8 kTick[8][2] = {{0, -8}, {6, -6}, {8, 0}, {6, 6}, {0, 8}, {-6, 6}, {-8, 0}, {-6, -6}};
    for (u32 i = 0; i < 8u; ++i) op1f_paint_box(c, cx + kTick[i][0] - 1, cy + kTick[i][1] - 1, 2, 2, tick);
}
// (31) one item: the disc and a grey label, then a white word; lit (white box, black ink) when it is the one in use
// (John) four equal cells, one a knob, under the knobs, the gap between them the page picker's (4); the words centred.
enum { FOOT_CELL = 117 };   // 4 x 117 + 3 x 4 = 480
static void paint_foot_item(void* c, u32 k, unsigned knob, const char* label, const char* word, bool lit, bool dim, bool click = true) {
    const i32 dw = click ? 18 + 5 : 0;   // (11, John) no click: the cell only says what is set
    const i32 lw = label[0] ? gfx::width(aa::kInter16, label) : 0, cw = dw + lw + gfx::width(aa::kInter16, word);
    const i32 base = SCREEN_H - 8, h = 24, y = base - 18, x = 121 * (i32)k, cx = x + 58 - cw / 2, tx = cx + dw;
    op1f_paint_box(c, x, y, FOOT_CELL, h, lit ? PWHITE : P2);
    if (click) paint_click_disc(c, cx + 9, y + h / 2, knob, lit ? PBLACK : P4);
    if (lw) gfx::text(c, aa::kInter16, tx, base - 2, label, P4);
    gfx::text(c, aa::kInter16, tx + lw, base - 2, word, lit ? PBLACK : dim ? P4 : PWHITE);
}
// (31, John) MAIN, shift: every click of the row at the foot, in its knob's colour and order: blue save (18 Dec 2026), ochre the
// other of simple and advanced, white the view, red tips on or off. No page name while shift is held.
static void paint_mode_choice(void* c) {
    static const char* const kView[VIEWS] = {"lights", "lanes", "city", "lights", "morph", "fireworks"};
    const char* label[4] = {"", "", view == (u32)VIEW_FIREWORKS ? "" : "view ", "tips "};   // ("view fireworks" would not fit its cell)
    const char* word[4] = {"mixer", simple_mode ? "advanced" : "simple", kView[view < (u32)VIEWS ? view : 0u], tips_off ? "off" : "on"};   // (18 Dec 2026, John) blue: save to a user slot; ochre: the other mode
    for (u32 k = 0; k < 4u; ++k) paint_foot_item(c, k, KNOB[k], label[k], word[k], false, k < 2u);   // (19 Dec 2026, John) blue: the mixer, one click from play; save is the picker's
}
// (31, John) a chord as a disc: round ends, its name inside; lit (the one playing) light with dark ink, else dark grey
// with grey ink, so nothing at the foot outshines the night.
enum { CHORD_H = 22 };
static i32 chord_w(const char* name) { const i32 w = gfx::width(aa::kInter13, name) + 12; return w < CHORD_H ? CHORD_H : w; }
static void paint_chord(void* c, i32 x, i32 mid, const char* name, bool lit, bool held = false) {
    const i32 w = chord_w(name), r = CHORD_H / 2;
    const unsigned fill = held ? PORANGE : lit ? T_TITLE : P2;   // (11) held: your chord, orange as the keys' own
    gfx::ellipse(c, (x + r) << 4, mid << 4, r << 4, r << 4, 0, fill);
    gfx::ellipse(c, (x + w - r) << 4, mid << 4, r << 4, r << 4, 0, fill);
    op1f_paint_box(c, x + r, mid - r, w - 2 * r, CHORD_H, fill);
    gfx::text_centre(c, aa::kInter13, x + w / 2, mid + 5, name, lit ? PBLACK : P4);
}
static void paint_mark(void* c, i32 x, i32 y, unsigned col, const u8* glyph) {
    if (!marks_made) make_marks();
    op1f_paint_mask(c, x, y, MARK, MARK, mark_circle, MARK, col);
    op1f_paint_mask(c, x, y, MARK, MARK, glyph, MARK, PBLACK);
}
// The pictures, from x, clear of right; false when they would not fit (the words are painted instead).
static bool paint_foot_pictures(void* c, i32 x, i32 right) {
    const i32 base = SCREEN_H - 8, mid = base - 5, my = base - 15;   // the discs' middle on size 16's lowercase, as the marks'
    i32 need = 0;
    for (u32 i = 0; i < foot.n; ++i) need += chord_w(foot.chord[i]) + 6;
    if (foot.icon) need += MARK + 10;
    if (foot.word[0]) need += gfx::width(aa::kInter16, foot.word) + 10;
    const i32 dots = foot.bars ? (i32)foot.bars * 7 + 4 : 0;
    const i32 tagw = foot.tag ? MARK + 4 : 0;
    if (x + need > right) return false;
    if (foot.icon) { paint_mark(c, x, my, PORANGE, foot.icon == ICON_REC ? mark_rec : mark_play); x += MARK + 10; }
    if (foot.word[0]) x += gfx::text(c, aa::kInter16, x, base, foot.word, foot.icon ? PORANGE : PWHITE) + 10;
    for (u32 i = 0; i < foot.n; ++i) { paint_chord(c, x, mid, foot.chord[i], (i32)i == foot.lit, (i32)i == foot.lit && foot.held); x += chord_w(foot.chord[i]) + 6; }
    if (dots && x + dots + tagw <= right) {   // the bars: one dot each, the one playing white, those played grey
        x += 4;
        for (u32 b = 0; b < foot.bars; ++b) op1f_paint_box(c, x + (i32)b * 7, mid - 2, 4, 4, b == foot.bar ? PWHITE : b < foot.bar ? P4 : P2);
        x += (i32)foot.bars * 7;
    }
    if (foot.tag && x + tagw <= right) {   // EVOLVE's bar: home (a down arrow, back to the key) or lifted (an up arrow)
        const i32 ax = x + 4 + MARK / 2;
        for (i32 k = 0; k < 7; ++k) {
            const i32 row = foot.tag == TAG_LIFT ? mid - 6 + k : mid + 6 - k;
            op1f_paint_box(c, ax - k, row, 2 * k + 1, 1, foot.tag == TAG_LIFT ? PGREEN : T_TITLE);
        }
    }
    return true;
}
// (11, John; 13 MUTE) muting a layer: a cell beside the page's tab, as it, "bass muted" or "melody muted" in orange.
// Shown only while one is muted; the foot's line keeps clear of it.
static const char* const kVarRow[4] = {"vary", "vary more", "feel", "feel more"};
static i32 paint_muted(void* c) {
    const u32 solo = st.s.v[aa::FMute];
    if (solo == (u32)aa::MuteNone) return PAGE_RIGHT - PAGE_CELL_W;
    const i32 x = PAGE_RIGHT - 2 * PAGE_CELL_W - 4, y = SCREEN_H - 8 - 18;
    op1f_paint_box(c, x, y, PAGE_CELL_W, PAGE_CELL_H, P2);
    const char* name = solo == (u32)aa::MuteBass ? "bass muted" : "melody muted";
    gfx::text_centre(c, aa::kInter13, x + PAGE_CELL_W / 2, y + 17, name, PORANGE);
    return x;
}
// (11, John) the magic page, shift held (the picker up): blue clicks magic off or on (18 Dec 2026: one cell, a toggle, lit while on);
// white steps TIMING. No page name meanwhile.
static void paint_magic_choice(void* c) {
    const bool on = st.s.v[aa::FHold] == (u8)aa::HoldJourney;
    paint_foot_item(c, 0, KNOB[0], "", on ? "magic on" : "magic off", on, true);   // (18 Dec 2026, John) one cell, a toggle: lit while magic is on
}
static void paint_song_line(void* c) {   // (version 23) size 16, as Loop Repeat's foot: a mark says what kind of line it is
    if (page == 0u && shift_now) { paint_mode_choice(c); return; }   // (31)
    if (page == (u32)aa::kPageJourney && shift_now) { paint_magic_choice(c); return; }   // (11)
    paint_page_name(c);
    i32 right = paint_muted(c);   // (11) the line's room ends here
    if (!song_line[0]) return;
    const i32 base = SCREEN_H - 8, y = base - 15;   // the disc's middle 4.5 above the baseline
    // red "!": trouble; green tick: done; orange "!": do this first; white, no mark: the journey as it plays
    const unsigned col = song_done == 2u ? PRED : song_done == 1u ? PGREEN : song_col == PWHITE ? PWHITE : PORANGE;
    i32 x = 6;
    if (foot.kind != FOOT_TEXT && paint_foot_pictures(c, x, right - 10)) return;   // (31)
    if (col != PWHITE) {
        if (!marks_made) make_marks();
        op1f_paint_mask(c, x, y, MARK, MARK, mark_circle, MARK, col);
        op1f_paint_mask(c, x, y, MARK, MARK, col == PGREEN ? mark_tick : mark_bang, MARK, PBLACK);
        x += MARK + 8;
    }
    const i32 room = right - 10 - x;   // clear of the page's tab (and the muted cell)
    if (gfx::width(aa::kInter16, song_line) <= room) gfx::text(c, aa::kInter16, x, base, song_line, col);
    else if (gfx::width(aa::kInter13, song_line) <= room) gfx::text(c, aa::kInter13, x, base, song_line, col);   // (11) else the mark alone: the cells keep the room
}

// (11, John; 18 Dec 2026 as columns) VARIATION: VARY's two rows and FEEL's two stand as four columns of four settings, the
// column the knobs turn lit on a faint band, its settings in the knobs' colours (blue, ochre, grey, orange from the top);
// the T keys under them pick the column (kVarRow's names, as the foot's cells). No page name: the columns say it.
enum { VAR_TOP = 4, VAR_PITCH = 46, VAR_COL_W = 120 };
static void paint_variation(void* c) {
    op1f_paint_box(c, 0, 0, 480, SCREEN_H, PBLACK);
    const u32 col = var_row & 3u;
    op1f_paint_box(c, (i32)col * VAR_COL_W, 0, VAR_COL_W, SCREEN_H, P1);
    op1f_paint_box(c, 2 * VAR_COL_W - 1, 0, 1, SCREEN_H, P2);   // VARY | FEEL
    for (u32 r = 0; r < 4u; ++r) {
        const u32 pg = r >= 2u ? (u32)aa::kPageFeel : (u32)PAGE_VAR;
        const i32 mid = (i32)r * VAR_COL_W + VAR_COL_W / 2;
        for (u32 k = 0; k < 4u; ++k) {
            const u32 f = aa::kSlot[aa::slot_of(pg, k, (r & 1u) != 0u)];
            if (f == aa::kNoSlot || f == aa::kPageSel) continue;
            const bool on = r == col;
            const i32 y = VAR_TOP + (i32)k * VAR_PITCH;
            const unsigned ink = on ? PWHITE : P4, lab = on ? KNOB[k] : P3;
            if (f == aa::kRoll) {
                gfx::text_centre(c, aa::kInter13, mid, y + 13, "ROLL", lab);
                paint_dice(c, mid, y + 31, st.face + 1u, ink);
                continue;
            }
            u32 n = aa::put_text(st.text2, 0, sizeof st.text2, aa::kTitle[f]);
            for (u32 i = 0; i < n; ++i) if (st.text2[i] >= 'a' && st.text2[i] <= 'z') st.text2[i] = (char)(st.text2[i] - 32);
            gfx::text_centre(c, aa::kInter13, mid, y + 13, st.text2, lab);
            if (f == aa::FJType) { paint_jump(c, mid, y + 26, st.s.v[f], ink, false, on ? PMEL : PMEL_DIM); continue; }
            if (f == aa::FClimb) { paint_climb(c, mid, y + 26, st.s.v[f], ink, false); continue; }
            aa::caption(st.text, sizeof st.text, st.s, f);
            gfx::fit(aa::kInter16, st.text, 112);
            gfx::text_centre(c, aa::kInter16, mid, y + 34, st.text, ink);
        }
    }
    for (u32 k = 0; k < 4u; ++k) paint_foot_item(c, k, KNOB[k], "", kVarRow[k], k == col, true, false);   // the T keys' cells
}

// ---- the light show (Anchor Arp 16, in place of the reeds): three strings of fairy lights at three depths, hung
// between silhouetted trees on a starry night. A note lights a bulb on a string (version 17, row_of): the far string the
// anchor's, the middle one the movement's inside the chord, the near one the movement's above it; along a string, a
// bulb for each semitone. The
// anchor's notes light warm (amber, orange, red, gold), the movement's cool (cyan, violet, mint, pink, blue), so the two
// layers show apart at any depth. A lit bulb blazes with a halo (and, near, a wash of its colour on the ground) and
// fades in 0.9 s; a ratchet's repeats make its neighbours sparkle; a jump flashes its whole string. The chord held
// glows softly. Unlit bulbs are dim mixed glass that twinkles. Farther strings are smaller, higher, dimmer and hazier,
// for depth. Notes come from the link (aalink.h), which keeps the last eight sent with their pitch and role.

enum { ROWS = 3, MAX_BULBS = 24 };
struct Row { i32 n, gap, x0, end_y, sag, k, rx16, ry16, drop, light, wire_w; };
// The strings, far to near. A string's ends are at its trees (x 240 -+ half), sagging `sag` at the middle:
// y = end_y + sag - sag d^2 / half^2, with k = 2^22 / half^2.
static const Row kRow[ROWS] = {
    {24, 15, 68, SCENE_TOP + 26, 22, 129, 52, 68, 2, 235, 1},    // far: half 180 (18 Dec: the bass lives here only: larger bulbs, brighter glow)
    {24, 19, 22, SCENE_TOP + 28, 40, 80, 60, 80, 2, 205, 1},     // middle: half 229
    {16, 30, 15, SCENE_TOP + 30, 64, 62, 96, 128, 4, 256, 2},    // near: half 260
};
static const u32 WARM_HEX[4] = {0xffb02e, 0xff6a2a, 0xff3b3b, 0xffe066};
static const u32 COOL_HEX[5] = {0x40e0ff, 0xa98bff, 0x7dffb0, 0xff7ad9, 0x3d9bff};
static struct { u8 glow[ROWS][MAX_BULBS], role[ROWS][MAX_BULBS], flash[ROWS], flash_role[ROWS]; u32 seen, started; } lights;

static unsigned shade_of(u32 hex, u32 l) {   // hex at l/255 over black
    return OP1F_COLOUR((((hex >> 16) & 0xffu) * l) >> 8, (((hex >> 8) & 0xffu) * l) >> 8, ((hex & 0xffu) * l) >> 8);
}
// (18 Dec 2026, John: "lights have a black glow") a glow is light ADDED to what is behind it: hex at l/255 on top of `bg`
// (a 0xRRGGBB), not a darker disc painted over it
static unsigned glow_on(u32 hex, u32 l, u32 bg) {
    const u32 r = ((bg >> 16) & 0xffu) + ((((hex >> 16) & 0xffu) * l) >> 8), g = ((bg >> 8) & 0xffu) + ((((hex >> 8) & 0xffu) * l) >> 8),
              b = (bg & 0xffu) + (((hex & 0xffu) * l) >> 8);
    return OP1F_COLOUR(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b);
}
// the lights view's sky, in six bands of 24 (and the ground under it)
static const u32 kLightSky[6] = {0x050816, 0x080d20, 0x0c132b, 0x111a37, 0x172244, 0x1e2b52};
static u32 light_bg(i32 y) {
    if (y >= LAKE - 2) return 0x040a14u;   // the lake at the foot
    const i32 b = y < SCENE_TOP ? 0 : ((y - SCENE_TOP) * 683) >> 14;
    return kLightSky[b > 5 ? 5 : b];
}

// (V2.0, John) MORPH as a view (the first one): the knob big in the middle, pulsing on the beat and flashing as it turns, with
// five rings of dots round it, one for each thing MORPH moves: the notes, the ratchets, the octave jumps, the wander and the
// feel (accent, groove, humanise). A ring lights from the middle line outwards, on the side the knob is turned (cool on the
// left, calm; warm on the right, wild), as far as that setting has gone of the way MORPH takes it at that end of the knob;
// one MORPH leaves alone stays dark. The pointer turns 135 degrees either way.
enum { MV_CX = 240, MV_CY = 120, MV_KR = 40, MV_RINGS = 5 };   // (18 Dec 2026, John) the knob stays in the middle
static void morph_rings(u32* fr) {   // each ring: how far its settings have gone, 0..16
    static const u8 kF[7] = {aa::FDensity, aa::FRatchet, aa::FJump, aa::FWander, aa::FAccent, aa::FGroove, aa::FHuman};
    static const u8 kR[7] = {0, 1, 2, 3, 4, 4, 4};   // a setting's ring
    const i32 d = (i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid;
    for (u32 r = 0; r < (u32)MV_RINGS; ++r) fr[r] = 0;
    if (!d) return;
    aa::Settings now, far; copy_settings(now, st.s); copy_settings(far, st.s);
    aa::with_morph(now);
    far.v[aa::FMorph] = d < 0 ? 0u : (u8)(aa::kMorphN - 1u);
    aa::with_morph(far);
    for (u32 i = 0; i < 7u; ++i) {
        const u32 f = kF[i];
        const u32 moved = now.v[f] > st.s.v[f] ? now.v[f] - st.s.v[f] : st.s.v[f] - now.v[f];
        const u32 total = far.v[f] > st.s.v[f] ? far.v[f] - st.s.v[f] : st.s.v[f] - far.v[f];
        u32 x = total ? aa::udiv(moved * 16u, total) : 0u;
        if (x > 16u) x = 16u;
        if (x > fr[kR[i]]) fr[kR[i]] = x;
    }
}
// The knob's glow, 0..16: full on each beat of the clock, fading through it (one a second when the clock is not running),
// or the flash of a turn (a quarter of a second) if that is brighter.
// (V2.0, John, 18 Dec 2026) the MORPH view's background: each note flashes the bands behind the knob, the bass the
// outer three in its warm colours, the melody the inner three in its cool ones, fading in 0.4 s; the rings stay still.
static struct { u8 bass, mel; u8 bass_c, mel_c; u8 line[2][5]; } mflash;
// (18 Dec 2026, John) and a stave either side of the knob, the bass's on the left and the melody's on the right: five
// dim lines, a note lighting the line for its height within its part's last 12 notes (the lowest of them the bottom
// line, the highest the top), so each stave climbs and falls with its own line; the newest stands out, the one before
// it halved at once
static struct { u8 p[2][12]; u8 n[2], at[2]; } mrange;
static u32 stave_line(u32 pitch, u32 role) {
    u8* h = mrange.p[role];
    h[mrange.at[role]] = (u8)pitch; mrange.at[role] = (u8)(mrange.at[role] + 1u >= 12u ? 0u : mrange.at[role] + 1u);
    if (mrange.n[role] < 12u) ++mrange.n[role];
    u32 lo = 127, hi = 0;
    for (u32 i = 0; i < mrange.n[role]; ++i) { if (h[i] < lo) lo = h[i]; if (h[i] > hi) hi = h[i]; }
    if (hi <= lo) return 2u;
    return aa::udiv((pitch - lo) * 8u + (hi - lo), (hi - lo) * 2u);   // rounded: lo the bottom line (0), hi the top (4)
}
static void morph_hit(u32 pitch, u32 role) {
    if (role) { mflash.mel = 255; mflash.mel_c = (u8)aa::umod(pitch, 5u); } else { mflash.bass = 255; mflash.bass_c = (u8)(pitch & 3u); }
    u8* line = mflash.line[role ? 1 : 0];
    for (u32 l = 0; l < 5u; ++l) line[l] = 0;   // (John) the newest note alone
    line[stave_line(pitch, role ? 1u : 0u)] = 255;
}
static void morph_fade(i32 fade) {
    mflash.bass = (u8)clampi((i32)mflash.bass - fade, 0, 255); mflash.mel = (u8)clampi((i32)mflash.mel - fade, 0, 255);
    // (John: the lanes must read clearly) the staves' lines blink: gone in about 0.15 s, so each lights for its own note
    for (u32 r = 0; r < 2u; ++r) for (u32 l = 0; l < 5u; ++l) mflash.line[r][l] = (u8)clampi((i32)mflash.line[r][l] - fade * 3 + (fade >> 1), 0, 255);
}
// (13, John: "which sounds are muted and playing, on every view") the two layers at the scene's top left: the sound each
// plays, muted in grey ("muted"), and a dot that lights on each of its notes (the ones the views light).
// (19 Dec 2026, John: on the MORPH view's magic page, text and an orange disc under bass and melody) one layer's cell: its
// light, its name and its sound. x is its left edge, or with right its right edge; room caps its width (the sound's name is
// cut to fit). Returns its width.
static i32 paint_layer_cell(void* c, u32 r, i32 x, i32 y, bool right = false, i32 room = 480) {
    const u32 mute = st.s.v[aa::FMute];
    {
        const bool off = r ? mute == (u32)aa::MuteMelody : mute == (u32)aa::MuteBass;
        char name[24];
        if (off) { const char* m = "muted"; u32 i = 0; for (; m[i]; ++i) name[i] = m[i]; name[i] = 0; }
        else {
            aa::caption(name, sizeof name, st.s, r ? (u32)aa::FMSound : (u32)aa::FASound);
            char duo[24];   // (14:39, John) a layer on dragonfly duo: the duo sound's own name
            duo_caption(duo, sizeof duo, r != 0u);
            if (duo[0] && duo[0] != '-' && !(duo[0] == 'n' && duo[1] == 'o' && duo[2] == ' ' && duo[3] == 'd')) {   // (not "-", nor "no duo")
                u32 i = 0; for (; duo[i]; ++i) name[i] = duo[i]; name[i] = 0; }
            else if (st.s.v[r ? (u32)aa::FMSound : (u32)aa::FASound] == 0u) name[0] = 0;   // (18 Dec 2026, John) "this" tells nothing: just the light and the layer's name
        }
        const char* label = !name[0] ? (r ? "melody" : "bass") : r ? "melody " : "bass ";
        if (name[0]) gfx::fit(aa::kInter13, name, room - 22 - gfx::width(aa::kInter13, label));
        const i32 w = 16 + gfx::width(aa::kInter13, label) + gfx::width(aa::kInter13, name) + 6;
        if (right) x -= w;
        op1f_paint_box(c, x, y, w, 17, P1);
        const unsigned hot = r ? PMEL : PBASS, dim = r ? PMEL_DIM : PBASS_DIM;
        const u32 lit = r ? mflash.mel : mflash.bass;
        op1f_paint_box(c, x + 5, y + 5, 7, 7, off ? PMUTE : lit > 90u ? hot : dim);
        const i32 tx = gfx::text(c, aa::kInter13, x + 16, y + 13, label, off ? P4 : dim);
        gfx::text(c, aa::kInter13, x + 16 + tx, y + 13, name, off ? P4 : hot);
        return w;
    }
}
static void paint_layers(void* c, i32 y = SCENE_TOP + 4) {   // the two cells side by side, from the left
    const i32 w = paint_layer_cell(c, 0u, 5, y);
    paint_layer_cell(c, 1u, 5 + w + 6, y);
}
static u32 morph_glow() {
    const u32 pulses = (u32)anchorarp_link.pulses;
    if (pulses != st.mp) { st.mp = pulses; st.mp_at = st.t; }
    const bool clock = aa::umod(st.t + 360000u - st.mp_at, 360000u) < 400u;
    const u32 ph = clock ? aa::umod(pulses, 96u) : aa::udiv(aa::umod(st.t, 1000u) * 96u, 1000u);
    const i32 left = 16 - (i32)aa::udiv(ph, 6u);
    u32 g = left > 0 ? (u32)((left * left) >> 4) : 0u;
    const u32 dt = aa::umod(st.t + 360000u - st.morph_at, 360000u);
    const u32 fl = dt < 256u ? 16u - (dt >> 4) : 0u;
    return fl > g ? fl : g;
}
// (18 Dec 2026, John: the marker moves smoothly) where the pointer is drawn, in sixteenths of a half step: each frame it
// goes a third of the way to MORPH's value (at least a sixteenth), so a turn glides there in about a fifth of a second.
static i32 mv_shown = 0x7fffffff;
static void morph_glide() {
    const i32 want = ((i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid) * 16;
    if (mv_shown == 0x7fffffff) { mv_shown = want; return; }
    const i32 gap = want - mv_shown;
    if (!gap) return;
    i32 step = (gap * 85) >> 8;
    if (!step) step = gap > 0 ? 1 : -1;
    mv_shown += step;
}
static u32 morph_sig() {
    morph_glide();
    u32 fr[MV_RINGS]; morph_rings(fr);
    u32 h = aa::hash(0x30b1u + st.s.v[aa::FMorph] * 8191u + (u32)(mv_shown + 4096) * 7u + (morph_glow() >> 1) * 97u + song_sig + (mflash.bass >> 4) * 131u + (mflash.mel >> 4) * 1031u);
    for (u32 r = 0; r < (u32)MV_RINGS; ++r) h = aa::hash(h + fr[r] * (r + 1u));
    for (u32 l = 0; l < 10u; ++l) h = aa::hash(h + ((&mflash.line[0][0])[l] >> 4) * (l + 3u));
    for (u32 i = 0; i < st.chord_n && i < 8u; ++i) h = aa::hash(h + st.chord[i]);
    return aa::hash(h + page * 16411u + st.running * 3u) | 64u;
}
// (18 Dec 2026, John: black gaps in the pulse bands) a disc too big for gfx::fill's shape limits (120 wide, 140 tall: it
// cut the bigger bands off on the right and at the foot), filled as its four quarters, each within them.
static void big_disc(void* c, i32 cx, i32 cy, i32 r, unsigned colour) {
    static gfx::Shape sh;
    for (i32 q = 0; q < 4; ++q) {
        gfx::begin(sh);
        gfx::point(sh, cx * 16, cy * 16);
        for (i32 k = 0; k <= 6; ++k) {
            const i32 t = q * 900 + (k * 900) / 6;
            gfx::point(sh, cx * 16 + ((r * 16 * gfx::cosine(t)) >> 10), cy * 16 + ((r * 16 * gfx::sine(t)) >> 10));
        }
        gfx::end(sh);
        gfx::fill(c, sh, colour);
    }
}
static void paint_morph(void* c) {
    const i32 d2 = (i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid, d = d2, ad = (d2 < 0 ? -d2 : d2) >> 1;   // ad: whole steps, 0..10
    const u32 hex = d < 0 ? 0x40c0ffu : 0xff8c1au, glow = morph_glow();
    const unsigned COOL = C(0x40c0ff), WARM = C(0xff8c1a);
    const unsigned tint = d < 0 ? COOL : WARM;
    u32 fr[MV_RINGS]; morph_rings(fr);
    op1f_paint_box(c, 0, 0, 480, SCREEN_H, PBLACK);   // (18 Dec 2026, John) the header's rows too: the bands reach behind it, its words over them
    const i32 cx = MV_CX, cy = MV_CY;
    // the bands behind the knob, outermost first: three for the bass, three for the melody, each a little brighter inwards
    for (i32 band = 5; band >= 0; --band) {
        const bool bass = band >= 3;
        const u32 g = bass ? mflash.bass : mflash.mel;
        const i32 rb = MV_KR + 6 + band * 8;
        const u32 lvl = (g * (u32)(bass ? 9 - band : 6 - band) * 14u) >> 8;   // at a note's start: 56 to 84 of 255
        big_disc(c, cx, cy, rb, lvl ? shade_of(role_hex(bass ? 0u : 1u, bass ? mflash.bass_c : mflash.mel_c), lvl) : PBLACK);
    }
    // the stave: five lines each side, from the rings out, 12 apart below the rings' names; a note lights its line
    for (u32 l = 0; l < 5u; ++l) {   // (John) the left stave the bass's, the right the melody's
        const i32 y = cy + 40 - (i32)l * 12;
        for (i32 side = -1; side <= 1; side += 2) {
            const bool mel = side > 0;
            const u32 g = mflash.line[mel ? 1 : 0][l];
            const u32 hx = g ? role_hex(mel ? 1u : 0u, mel ? mflash.mel_c : mflash.bass_c) : 0xcfcfcfu;
            const u32 top = g ? 90u + ((g * 165u) >> 8) : 55u;   // (John) to the edges, dim by the knob and brightest at the edge
            const i32 seg_w = ((side < 0 ? cx - 8 : 472 - cx) - 92) >> 3;   // the stave runs to the screen's edge: the right one is shorter
            for (u32 seg = 0; seg < 8u; ++seg) {
                const i32 x0 = 92 + (i32)seg * seg_w, x1 = x0 + seg_w;
                op1f_paint_line(c, cx + side * x0, y, cx + side * x1, y, g > 96u ? 3 : 1, shade_of(hx, (top * (seg + 1u)) >> 3));
            }
        }
    }
    // (John) the staves' names under them, at the outer ends: the anchor's (the bass) left, the movement's right
    // (19 Dec 2026, John: the cells at the foot clashed with its messages and chords) the layers' cells stand there instead,
    // each under its own stave, clear of the rings (they reach x 175..305 at this height) and of the foot's line
    paint_layer_cell(c, 0u, 5, cy + 46, false, cx - 80);
    paint_layer_cell(c, 1u, 475, cy + 46, true, cx - 80);
    // the knob: a rim, a dark gap, a face with its grille, all brighter on the beat
    gfx::ellipse(c, cx * 16, cy * 16, MV_KR * 16, MV_KR * 16, 0, ad ? shade_of(hex, 40u + (u32)ad * 4u + glow * 5u) : shade_of(0xcfcfcfu, 30u + glow * 4u));
    gfx::ellipse(c, cx * 16, cy * 16, (MV_KR - 3) * 16, (MV_KR - 3) * 16, 0, PBLACK);
    gfx::ellipse(c, cx * 16, cy * 16, (MV_KR - 6) * 16, (MV_KR - 6) * 16, 0, ad ? shade_of(hex, 22u + (u32)ad * 3u + glow * 2u) : shade_of(0xcfcfcfu, 14u + glow * 2u));
    for (i32 gy = -30; gy <= 30; gy += 6)
        for (i32 gx = -30; gx <= 30; gx += 6)
            if (gx * gx + gy * gy <= 31 * 31) op1f_paint_box(c, cx + gx - 1, cy + gy - 1, 2, 2, ad ? shade_of(hex, 50u + (u32)ad * 6u + glow * 3u) : shade_of(0xcfcfcfu, 36u + glow * 3u));
    // the rings: five, 8 apart, only their sides kept, each cut off higher than the one inside it so that its name has a place
    for (i32 ring = 0; ring < MV_RINGS; ++ring) {
        const i32 r = 50 + ring * 8, e = 22 + ring * 10;
        const u32 lit = fr[ring];
        for (i32 side = -1; side <= 1; side += 2) {
            for (i32 a = 0; a <= 600; a += 55) {
                for (i32 sgn = -1; sgn <= 1; sgn += 2) {
                    if (!a && sgn > 0) continue;
                    const i32 t = a * sgn, dy = (r * gfx::sine(t)) >> 10, ady = dy < 0 ? -dy : dy;
                    if (ady > e) continue;
                    const i32 x = cx + side * ((r * gfx::cosine(t)) >> 10), y = cy - dy;
                    const bool on = d && (side > 0) == (d > 0) && lit && (u32)ady * 16u <= lit * (u32)e;
                    op1f_paint_box(c, x - 2, y - 2, 4, 4, on ? shade_of(hex, 200u) : P3);
                }
            }
        }
        // (18 Dec 2026, John) no names: the rings alone show how far calm or wild has gone
    }
    // (18 Dec 2026, John) ticks on the rim at the middle and both ends, no number: the pointer shows where it is
    for (i32 k = -1; k <= 1; ++k) {
        const i32 tt = k * 1350;
        op1f_paint_line(c, cx + ((41 * gfx::sine(tt)) >> 10), cy - ((41 * gfx::cosine(tt)) >> 10), cx + ((48 * gfx::sine(tt)) >> 10), cy - ((48 * gfx::cosine(tt)) >> 10), k ? 2 : 3, k < 0 ? COOL : k > 0 ? WARM : PWHITE);
    }
    // the pointer, gliding (mv_shown: sixteenths of a half step; 20 half steps are 135 degrees)
    const i32 t = (mv_shown * 135) >> 5;
    op1f_paint_line(c, cx + ((16 * gfx::sine(t)) >> 10), cy - ((16 * gfx::cosine(t)) >> 10), cx + ((37 * gfx::sine(t)) >> 10), cy - ((37 * gfx::cosine(t)) >> 10), 4, d ? tint : PWHITE);
    if (!shift_now) {   // (18 Dec 2026, John) the label below the knob, where there is room, and gone with shift held
        // (19 Dec 2026, John: "orange disc should come before the morph word") the disc, then the word, the two centred
        const i32 w = gfx::width(aa::kInter10, "MORPH"), left = cx - ((w + 9) >> 1);   // disc 6 + gap 3 + word
        gfx::ellipse(c, (left + 3) * 16, (cy + 56) * 16, 3 * 16, 3 * 16, 0, KNOB[3]);
        gfx::text(c, aa::kInter10, left + 9, cy + 59, "MORPH", KNOB[3]);
    }
    gfx::text_centre(c, aa::kInter13, 36, cy - 22, "calm", d < 0 ? COOL : P4);
    gfx::text_centre(c, aa::kInter13, 444, cy - 22, "wild", d > 0 ? WARM : P4);
    paint_header(c, shift_now != 0);   // (18 Dec 2026, John) the header's words over the bands, which are no longer cut off by it
    paint_song_line(c);   // the chords and the page's tab at the foot, as on every page
    // (19 Dec 2026, John) no cells at the foot here: they stand under the staves, so every foot line has the foot to itself   // (19 Dec 2026, John: "hop as made" clipped under them) a done or trouble line has the foot to itself   // (the ring and its dial fill the top; (14:36, John) shift's foot cells take the foot)
}
static u32 role_hex(u32 role, u32 i) { return role ? COOL_HEX[aa::umod(i, 5u)] : WARM_HEX[i & 3u]; }
static i32 string_y(u32 r, i32 x) {
    const Row& w = kRow[r];
    const i32 d = x - 240;
    return w.end_y + w.sag - ((w.sag * d * d * w.k) >> 22);
}
// The string a note lights (version 17: until 16 only a note under 50 reached the far string, and the keys at octave 0
// start at 53, so it never lit): the anchor (the bass) the far one; the movement the middle one inside the chord held,
// the near one more than a minor third above its top note (above D5 with no chord known). `anchor`: the note is the anchor's.
static u32 row_of(u32 pitch, bool anchor) {
    if (anchor) return 0u;
    const u32 top = st.chord_n ? st.chord[(st.chord_n < 8u ? st.chord_n : 8u) - 1u] : 71u;
    return pitch <= top + 3u ? 1u : 2u;   // (3: of the 47 presets, the most light all three strings)
}
static u32 bulb_of(u32 r, u32 pitch) { return aa::umod(pitch + 120u, (u32)kRow[r].n); }
// (18 Dec 2026, John: not many bass lights) the bass's bulb is its pitch within its last 12 notes' range, spread along the
// whole far string: by pitch class the bass's few notes (a root and its octaves) shared two or three bulbs
static struct { u8 p[12]; u8 n, at; } bass_seen;
static u32 bass_bulb(u32 pitch, u32 n) {
    bass_seen.p[bass_seen.at] = (u8)pitch; bass_seen.at = (u8)(bass_seen.at + 1u >= 12u ? 0u : bass_seen.at + 1u);
    if (bass_seen.n < 12u) ++bass_seen.n;
    u32 lo = 127, hi = 0;
    for (u32 i = 0; i < bass_seen.n; ++i) { if (bass_seen.p[i] < lo) lo = bass_seen.p[i]; if (bass_seen.p[i] > hi) hi = bass_seen.p[i]; }
    if (hi <= lo) return aa::umod(pitch + 120u, n);
    return aa::udiv((pitch - lo) * (n - 1u) + ((hi - lo) >> 1), hi - lo);
}
static void light_up(u32 r, u32 b, u32 role, u32 g) {
    if (lights.glow[r][b] <= g) { lights.glow[r][b] = (u8)g; lights.role[r][b] = (u8)role; }
}

// ---- the city (Anchor Arp 16, the second scene): a skyline at night over a river, a Ferris wheel turning, boats
// drifting. Windows flicker on and off by themselves. A note lights a window at the height of its pitch (low notes the
// low floors, high notes the top ones), in the anchor's warm colours or the movement's cool ones, glowing and fading in
// 0.9 s; it lights the Ferris wheel's gondola for its pitch class too. A ratchet's repeats light the windows beside it;
// an octave jump flashes the boats and the wheel's spokes. Lit windows shimmer in the river.

enum { TOWERS = 11, FLARES = 24, RIVER = 184, WHEEL_X = 420, WHEEL_Y = 114, WHEEL_R = 54 };
struct Tower { short x, w, floors, cols; };
static const Tower kTower[TOWERS] = {{0, 34, 9, 5}, {36, 26, 13, 4}, {64, 40, 15, 6}, {106, 30, 11, 4}, {138, 22, 17, 3}, {162, 44, 14, 7},
                                     {208, 30, 10, 4}, {240, 36, 16, 5}, {278, 28, 8, 4}, {308, 40, 12, 6}, {350, 24, 6, 3}};
struct Flare { u8 tower, floor, col, role, glow; };
static struct { Flare f[FLARES]; u32 next, hits; u8 wheel[12], wheel_role[12], flash; } city;

static void city_flare(u32 t, u32 fl, u32 col, u32 role, u32 g) {
    Flare& x = city.f[city.next];
    x.tower = (u8)t; x.floor = (u8)fl; x.col = (u8)col; x.role = (u8)role; x.glow = (u8)g;
    city.next = city.next + 1u >= (u32)FLARES ? 0u : city.next + 1u;
}
static void city_hit(u32 pitch, u32 flags) {
    const u32 role = (flags & 2u) ? 1u : 0u;
    u32 fl = (u32)clampi(((i32)pitch - 30) >> 2, 0, 16);   // four semitones a floor
    u32 t = aa::umod(pitch * 7u + city.hits, (u32)TOWERS);
    for (u32 k = 0; k < (u32)TOWERS && (u32)kTower[t].floors <= fl; ++k) t = t + 1u >= (u32)TOWERS ? 0u : t + 1u;
    if ((u32)kTower[t].floors <= fl) { t = 4; fl = (u32)kTower[4].floors - 1u; }   // above them all: the spire's top
    const u32 cols = (u32)kTower[t].cols, col = aa::umod(pitch + city.hits * 3u, cols);
    city_flare(t, fl, col, role, 255);
    if (flags & 4u) {   // a ratchet's repeat: the windows beside it
        if (col) city_flare(t, fl, col - 1u, role, 170);
        if (col + 1u < cols) city_flare(t, fl, col + 1u, role, 170);
    }
    const u32 g = aa::umod(pitch, 12u);
    city.wheel[g] = 255; city.wheel_role[g] = (u8)role;
    if (flags & 16u) city.flash = 255;
    ++city.hits;
}
static void city_fade(i32 fade) {
    for (u32 i = 0; i < (u32)FLARES; ++i) city.f[i].glow = (u8)clampi((i32)city.f[i].glow - fade, 0, 255);
    for (u32 i = 0; i < 12u; ++i) city.wheel[i] = (u8)clampi((i32)city.wheel[i] - fade, 0, 255);
    city.flash = (u8)clampi((i32)city.flash - fade * 2, 0, 255);
}

// ---- the fireworks (18 Dec 2026, John: "fireworks. Bass one type, melody another."): a note sends up a rocket from the
// foot of the page, at the x of its pitch (C1 at the left, C7 at the right, so the bass fires on the left, the melody on the
// right). A bass note's rocket is slow and heavy and bursts low and wide: a round peony, two rings of fat warm sparks
// that fall under gravity. A melody note's is quick and bursts high and small: a cool starburst of spokes, with a ring of
// glittering sparks. A jump (an octave) flashes the sky. Each shell is its age in ms, advanced every frame.
enum { SHELLS = 12 };
// (18 Dec 2026, John: more fireworks) kind: 0 the role's own burst, 1 a willow (a jump: gold, long drooping trails), 2 a crackle (a ratchet:
// the burst, then white sparks snapping about it); haze: the smoke the bursts leave low in the sky, fading over seconds
struct Shell { short x, y; unsigned short age; u8 role, hue, live, kind; };
static struct { Shell s[SHELLS]; u32 next, hits; u8 flash, haze, rush, cool; } fire;   // rush: how fast the notes are coming; cool: the pause after a finale
static const unsigned short FIRE_RISE[2] = {520, 320}, FIRE_BURST[2] = {1680, 1180};
static const unsigned short FIRE_RISE_MUL[2] = {2016, 3277}, FIRE_BURST_MUL[2] = {624, 889};   // 1024 / the ms: a time to 0..1024 without a division
static void fire_hit(u32 pitch, u32 flags) {
    const u32 role = (flags & 2u) ? 1u : 0u, jit = aa::hash(pitch * 13u + fire.hits * 7u);
    Shell& x = fire.s[fire.next];
    x.x = (short)clampi(30 + ((i32)pitch - 24) * 6, 30, 450);
    x.y = (short)(role ? SCENE_TOP - 6 + (i32)(jit & 31u) : SCENE_TOP + 34 + (i32)(jit & 31u));   // (18 Dec 2026, John) higher: the bursts open behind the header too
    x.age = 0; x.role = (u8)role; x.hue = (u8)((jit >> 8) & 7u); x.live = 1; x.kind = (flags & 16u) ? 1u : (flags & 4u) ? 2u : 0u;
    {   // (18 Dec 2026, John: more fireworks) MORPH sets the mood: calm leaves little smoke, wild leaves plenty
        const i32 d = (i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid;
        fire.haze = (u8)clampi((i32)fire.haze + 38 + d * 2, 0, 255);
    }
    fire.rush = (u8)clampi((i32)fire.rush + 70, 0, 255);
    if (fire.rush >= 255u && fire.cool == 0u) {   // a dense run of notes: the finale, four shells across the sky at once
        for (u32 k = 0; k < 4u; ++k) {
            Shell& f = fire.s[fire.next];
            const u32 fj = aa::hash(jit + k * 977u);
            f.x = (short)(60 + (i32)k * 120 + (i32)(fj & 31u)); f.y = (short)(SCENE_TOP - 4 + (i32)((fj >> 5) & 47u));
            f.age = (unsigned short)(k * 90u); f.role = (u8)(k & 1u); f.hue = (u8)((fj >> 9) & 7u); f.live = 1; f.kind = 0;   // (staggered: the shells go up one after another)
            fire.next = fire.next + 1u >= (u32)SHELLS ? 0u : fire.next + 1u;
        }
        fire.rush = 0; fire.cool = 255; fire.flash = 255;
    }
    fire.next = fire.next + 1u >= (u32)SHELLS ? 0u : fire.next + 1u;
    if (flags & 16u) fire.flash = 255;
    ++fire.hits;
}
static void fire_fade(i32 ms_real, i32 fade) {
    // MORPH: calm, the shells go slowly (0.6x at the end); wild, quickly (1.5x)
    const i32 d = (i32)st.s.v[aa::FMorph] - (i32)aa::kMorphMid;
    const i32 ms = (ms_real * (1024 + (d < 0 ? d * 20 : d * 26))) >> 10;
    fire.rush = (u8)clampi((i32)fire.rush - (fade >> 1), 0, 255);
    fire.cool = (u8)clampi((i32)fire.cool - (fade >> 2), 0, 255);
    for (u32 i = 0; i < (u32)SHELLS; ++i) {
        Shell& x = fire.s[i];
        if (!x.live) continue;
        const u32 a = (u32)x.age + (u32)ms;
        if (a >= (u32)FIRE_RISE[x.role] + (u32)FIRE_BURST[x.role]) x.live = 0;
        x.age = (unsigned short)(a > 60000u ? 60000u : a);
    }
    fire.flash = (u8)clampi((i32)fire.flash - fade * 2, 0, 255);
    fire.haze = (u8)clampi((i32)fire.haze - (fade >> 3), 0, 255);
}

static void follow_lights(i32 ms) {
    morph_fade((ms * 653) >> 10);   // 255 in 0.4 s; (18 Dec 2026, John: the high notes never showed) before this frame's notes, so a
                                    // note's flash is painted whole, not first faded by the time since the last frame
    const u32 head = anchorarp_link.head;
    if (!lights.started) { lights.started = 1; lights.seen = head; }
    if (head - lights.seen > (u32)AA_LINK_PLACES) lights.seen = head - (u32)AA_LINK_PLACES;
    for (; lights.seen != head; ++lights.seen) {
        const u32 place = lights.seen & (u32)(AA_LINK_PLACES - 1);
        const u32 pitch = anchorarp_link.pitch[place], flags = anchorarp_link.role[place];
        const u32 role = (flags & 2u) ? 1u : 0u;
        {   // (18 Dec 2026, John, from his video) a layer solo'd out makes no sound: it lights nothing, in any view
            const u32 solo = live.v[aa::FMute];
            if ((solo == (u32)aa::MuteMelody && role == 1u) || (solo == (u32)aa::MuteBass && role == 0u)) continue;
        }
        const u32 r = row_of(pitch, role == 0u), n = (u32)kRow[r].n, b = role == 0u ? bass_bulb(pitch, n) : bulb_of(r, pitch);
        light_up(r, b, role, 255);
        if (role == 0u) {   // (John: not many bass lights) the bass's bulb also lights its two neighbours, a little
            light_up(r, b ? b - 1u : n - 1u, role, 120);
            light_up(r, b + 1u < n ? b + 1u : 0u, role, 120);
        }
        if (role == 1u) {   // (18 Dec 2026, John: better views) a melody note's glow spreads to its neighbours too, so a quick run ripples along the string
            light_up(r, b ? b - 1u : n - 1u, role, 70);
            light_up(r, b + 1u < n ? b + 1u : 0u, role, 70);
        }
        if (flags & 4u) {   // a ratchet's repeat: its neighbours sparkle
            light_up(r, b ? b - 1u : n - 1u, role, 170);
            light_up(r, b + 1u < n ? b + 1u : 0u, role, 170);
        }
        if (flags & 16u) { lights.flash[r] = 255; lights.flash_role[r] = (u8)role; }   // a jump: its string flashes
        city_hit(pitch, flags);
        morph_hit(pitch, role);
        fire_hit(pitch, flags);
    }
    const i32 fade = (ms * 283) >> 10;   // 255 in 0.9 s
    city_fade(fade);
    fire_fade(ms, fade);
    for (u32 r = 0; r < (u32)ROWS; ++r) {
        for (u32 i = 0; i < (u32)MAX_BULBS; ++i) lights.glow[r][i] = (u8)clampi((i32)lights.glow[r][i] - fade, 0, 255);
        lights.flash[r] = (u8)clampi((i32)lights.flash[r] - fade * 2, 0, 255);
    }
}

// What the light show looks like now, for a held page: the glows (in steps of 16), the chord, the twinkle's step, the
// foot line.
static u32 lights_sig(i32 t) {
    u32 h = aa::hash(0x1167u + (u32)(t >> 7) * 31u + song_sig);
    for (u32 r = 0; r < (u32)ROWS; ++r) {
        h = aa::hash(h + (lights.flash[r] >> 4) + lights.flash_role[r] * 977u);
        for (u32 i = 0; i < (u32)MAX_BULBS; ++i) h = aa::hash(h + ((lights.glow[r][i] >> 4) + (lights.role[r][i] << 5)) * (i + 1u));
    }
    for (u32 i = 0; i < st.chord_n && i < 8u; ++i) h = aa::hash(h + st.chord[i]);
    return h | 4u;
}

// A tree's silhouette: a trunk from `base` up into a crown of overlapping rounds about (x, cy), `scale` Q10.
static const signed char kCrown[9][3] = {{0, 0, 40}, {-30, 14, 30}, {30, 14, 30}, {-16, -24, 28}, {18, -26, 26},
                                         {-44, 36, 22}, {44, 34, 22}, {0, 32, 34}, {-4, -46, 18}};
static void paint_tree(void* c, i32 x, i32 cy, i32 base, i32 scale, unsigned colour) {
    // (18 Dec 2026, John) the crowns reach up behind the header
    const i32 tw = (10 * scale) >> 10;
    op1f_paint_box(c, x - (tw >> 1), cy, tw, base - cy, colour);
    op1f_paint_line(c, x, cy + ((60 * scale) >> 10), x + ((36 * scale) >> 10), cy + ((30 * scale) >> 10), 2, colour);   // boughs
    op1f_paint_line(c, x, cy + ((70 * scale) >> 10), x - ((34 * scale) >> 10), cy + ((44 * scale) >> 10), 2, colour);
    for (u32 k = 0; k < 9u; ++k) {
        const i32 dx = (kCrown[k][0] * scale) >> 6, dy = (kCrown[k][1] * scale) >> 6, rr = (kCrown[k][2] * scale) >> 6;   // sixteenths
        gfx::ellipse(c, (x << 4) + dx, (cy << 4) + dy, rr, (rr * 7) >> 3, 0, colour);
    }
}

static void paint_row(void* c, u32 r, i32 t, const u8* base) {
    const Row& w = kRow[r];
    // halos under the wire and the bulbs
    for (i32 i = 0; i < w.n; ++i) {
        const u32 g = lights.glow[r][i];
        if (g < 40u) continue;
        const i32 x = w.x0 + w.gap * i, y = string_y(r, x) + w.drop + (w.ry16 >> 4);
        const u32 hex = role_hex(lights.role[r][i], (u32)i), dim = (u32)w.light;
        const i32 rad = ((14 + (i32)((g * 18u) >> 8)) * w.light) >> 8;
        const u32 bg = light_bg(y);
        if (r) gfx::ellipse(c, x << 4, (LAKE + 6) << 4, (rad * 3) << 4, (4 + 3 * (i32)r) << 4, 0, glow_on(hex, (g * 34u * dim) >> 16, light_bg(LAKE + 6)));   // the ground lit
        gfx::ellipse(c, x << 4, y << 4, rad << 4, rad << 4, 0, glow_on(hex, (g * 36u * dim) >> 16, bg));
        gfx::ellipse(c, x << 4, y << 4, rad * 9, rad * 9, 0, glow_on(hex, (g * 80u * dim) >> 16, bg));
        gfx::ellipse(c, x << 4, y << 4, rad * 5, rad * 5, 0, glow_on(hex, (g * 140u * dim) >> 16, bg));
    }
    // the wire, from tree to tree
    const u32 fl = lights.flash[r];
    const unsigned wire = fl > 40u ? shade_of(lights.flash_role[r] ? 0xa98bff : 0xffb02e, ((60u + (fl >> 1)) * (u32)w.light) >> 8)
                                   : shade_of(0x5a5a5a, (u32)w.light);
    const i32 half = r == 0 ? 180 : r == 1 ? 229 : 260;
    i32 px = 240 - half, py = string_y(r, px);
    for (i32 x = px + 16; x <= 240 + half; x += 16) { const i32 y = string_y(r, x); op1f_paint_line(c, px, py, x, y, w.wire_w, wire); px = x; py = y; }
    // the bulbs: a drop, a cap, then glass shaded from its rim to a bright core, with a glint on the near two strings
    for (i32 i = 0; i < w.n; ++i) {
        const i32 x = w.x0 + w.gap * i, y = string_y(r, x);
        const bool lit = lights.glow[r][i] >= base[i];
        const u32 hex = lit && lights.glow[r][i] ? role_hex(lights.role[r][i], (u32)i) : base[i] ? role_hex(0, (u32)i)
                      : (i & 1) ? COOL_HEX[aa::umod((u32)i >> 1, 5u)] : WARM_HEX[((u32)i >> 1) & 3u];   // unlit: mixed glass
        const i32 tw = (gfx::sine(((t * 3) >> 3) + i * 1370 + (i32)r * 610) * 14) >> 10;
        u32 g = lit ? lights.glow[r][i] : base[i];
        g = (u32)clampi((i32)g + (i32)(fl >> 1), 0, 255);
        const u32 l = ((u32)clampi(40 + tw + (i32)((g * 215u) >> 8), 0, 255) * (u32)w.light) >> 8;
        const i32 cy16 = ((y + w.drop) << 4) + w.ry16;
        if (w.drop > 1) op1f_paint_line(c, x, y, x, y + w.drop, 1, shade_of(0x5a5a5a, (u32)w.light));
        op1f_paint_box(c, x - (w.rx16 >> 5), y + w.drop - 1, (w.rx16 >> 4) | 1, 2 + (i32)r, shade_of(0x3a3a3a, (u32)w.light));   // the cap
        gfx::ellipse(c, x << 4, cy16, w.rx16, w.ry16, 0, shade_of(hex, (l * 150u) >> 8));                                 // the rim
        gfx::ellipse(c, x << 4, cy16 - (w.ry16 >> 3), (w.rx16 * 5) >> 3, (w.ry16 * 5) >> 3, 0, shade_of(hex, l));          // the core
        if (r) gfx::ellipse(c, (x << 4) - (w.rx16 * 3 >> 3), cy16 - (w.ry16 * 3 >> 3), w.rx16 >> 2, w.ry16 >> 2, 0,        // the glint
                            shade_of(0xffffff, 50u + (l >> 1)));
        if (g > 190u && r) gfx::ellipse(c, x << 4, cy16 - (w.ry16 >> 3), w.rx16 >> 2, w.ry16 >> 2, 0, C(0xffffff));    // white hot
    }
}

static void paint_lights(void* c, i32 t) {
    // the sky: darkest overhead, a faint glow at the horizon; a few stars
    for (u32 b = 0; b < 6u; ++b) op1f_paint_box(c, 0, b ? SCENE_TOP + 24 * (i32)b : 0, 480, b ? 24 : SCENE_TOP + 24, C(kLightSky[b]));   // (18 Dec 2026, John) the sky from the very top: the header's words go over it
    for (u32 k = 0; k < 26u; ++k) {
        const u32 h = aa::hash(k * 7919u + 17u);
        const i32 sx = (i32)aa::umod(h, 480u), sy = 4 + (i32)((h >> 9) & 63u) + ((h >> 15) & 1u ? 0 : 50);   // (stars behind the header too)
        const i32 tw = (gfx::sine((t >> 2) + (i32)(h & 3599u)) * 40) >> 10;
        op1f_paint_box(c, sx, sy, 1, 1, shade_of(0xc8d4ff, (u32)clampi(120 + tw + (i32)((h >> 16) & 63u), 0, 255)));
    }
    // the far wood along the horizon, then the ground
    for (u32 k = 0; k < 17u; ++k) {
        const u32 h = aa::hash(k * 131u + 5u);
        gfx::ellipse(c, ((i32)k * 30) << 4, (LAKE - 4) << 4, (16 + (i32)(h & 7u)) << 4, (12 + (i32)((h >> 3) & 7u)) << 4, 0, C(0x0d1428));
    }
    op1f_paint_box(c, 0, LAKE - 2, 480, SCREEN_H - LAKE + 2, C(0x040a14));   // (18 Dec 2026, John: better views) a lake, with the lit bulbs in it
    // the chord held glows softly on its strings
    u8 base[ROWS][MAX_BULBS];
    for (u32 r = 0; r < (u32)ROWS; ++r) for (u32 i = 0; i < (u32)MAX_BULBS; ++i) base[r][i] = 0;
    for (u32 i = 0; i < st.chord_n && i < 8u; ++i) {
        const u32 r = row_of(st.chord[i], i == 0u), b = bulb_of(r, st.chord[i]);   // its lowest note the bass's
        base[r][b] = 110;   // in the anchor's warm colours
    }
    // far to near: each string after the trees that hold it, so a nearer tree stands in front of a farther string
        paint_tree(c, 60, SCENE_TOP + 8, LAKE, 420, C(0x0b1122));
    paint_tree(c, 420, SCENE_TOP + 8, LAKE, 440, C(0x0b1122));
    paint_row(c, 0, t, base[0]);
    paint_tree(c, 12, SCENE_TOP + 20, LAKE + 4, 640, C(0x05070f));
    paint_tree(c, 468, SCENE_TOP + 22, LAKE + 4, 660, C(0x05070f));
    paint_row(c, 1, t, base[1]);
    paint_tree(c, -22, SCENE_TOP + 36, SCREEN_H, 900, C(0x000000));
    paint_tree(c, 502, SCENE_TOP + 38, SCREEN_H, 920, C(0x000000));
    paint_row(c, 2, t, base[2]);
    // the lit bulbs in the lake: each mirrored below the waterline (squashed, wavering), with a rippling streak under it
    for (u32 r = 0; r < (u32)ROWS; ++r) {
        const Row& w = kRow[r];
        for (i32 i = 0; i < w.n; ++i) {
            const u32 g = lights.glow[r][i];
            if (g < 50u) continue;
            const i32 x = w.x0 + w.gap * i, by = string_y(r, x) + w.drop + (w.ry16 >> 4);
            const i32 my = LAKE + (((LAKE - by) * 3) >> 3) + 3;   // the reflection: nearer the waterline than the bulb is above it
            const u32 hex = role_hex(lights.role[r][i], (u32)i);
            const i32 wob = (gfx::sine((t >> 1) + i * 370 + (i32)r * 520) * 3) >> 10;
            gfx::ellipse(c, (x + wob) << 4, my << 4, w.rx16, (w.ry16 * 3) >> 3, 0, glow_on(hex, (g * 150u) >> 8, 0x040a14u));
            for (i32 k = 0; k < 3; ++k) {
                const i32 wk = (gfx::sine((t >> 1) + k * 1100 + i * 370 + (i32)r * 520) * (2 + k)) >> 10, hw = 3 + (i32)(g >> 6) - k;
                op1f_paint_box(c, x - hw + wk, my + 4 + (i32)((w.ry16 * 3) >> 7) + k * 4, hw * 2, 2, glow_on(hex, (g * (u32)(3 - k) * 75u) >> 8, 0x040a14u));
            }
        }
    }
    // fireflies drifting between the trees, brighter while the strings are lit (18 Dec 2026, John: better views)
    u32 lit_sum = 0;
    for (u32 r = 0; r < (u32)ROWS; ++r) for (u32 i = 0; i < (u32)MAX_BULBS; ++i) lit_sum += lights.glow[r][i];
    const u32 stir = lit_sum > 2000u ? 255u : (lit_sum * 255u) >> 11;
    for (u32 k = 0; k < 12u; ++k) {
        const u32 h = aa::hash(k * 4099u + 77u);
        const i32 sx = 30 + (((gfx::sine((t >> 3) * (3 + (i32)(h & 3u)) + (i32)(h & 2047u)) + 1024) * 420) >> 11),
                  sy = SCENE_TOP + 46 + (((gfx::sine((t >> 4) * (2 + (i32)((h >> 3) & 3u)) + (i32)((h >> 5) & 2047u)) + 1024) * 70) >> 11);
        const u32 tw = (u32)clampi(110 + ((gfx::sine((t >> 1) + (i32)(h & 3599u)) * 110) >> 10) + (i32)(stir >> 1), 20, 255);
        gfx::ellipse(c, sx << 4, sy << 4, 40, 40, 0, glow_on(0xc8e060, (tw * 40u) >> 8, light_bg(sy)));
        op1f_paint_box(c, sx, sy, 2, 2, shade_of(0xe8f080, tw));
    }
    paint_header(c, shift_now != 0);   // (the header's words over the sky)
    paint_song_line(c);
    paint_layers(c);
}

static u32 city_sig(i32 t) {
    u32 h = aa::hash(0xc17u + (u32)(t >> 7) * 31u + song_sig + city.flash * 7u);
    for (u32 i = 0; i < (u32)FLARES; ++i) h = aa::hash(h + (city.f[i].glow >> 4) * (i + 1u));
    for (u32 i = 0; i < 12u; ++i) h = aa::hash(h + (city.wheel[i] >> 4) + city.wheel_role[i] * 17u);
    return h | 8u;
}
static i32 window_y(u32 floor) { return RIVER - 7 * (i32)(floor + 1u) + 1; }
static i32 window_x(const Tower& w, u32 col) { return w.x + 3 + 6 * (i32)col + ((w.w - 6 * w.cols) >> 1); }

static void paint_city(void* c, i32 t) {
    // the sky, purple where the city lights it at the horizon; stars and a crescent moon
    static const u32 SKY[6] = {0x06051a, 0x0b0924, 0x120e30, 0x1b143c, 0x271948, 0x382052};
    for (u32 b = 0; b < 6u; ++b) op1f_paint_box(c, 0, b ? SCENE_TOP + 22 * (i32)b : 0, 480, b ? 22 : SCENE_TOP + 22, C(SKY[b]));   // (18 Dec 2026, John) from the very top
    for (u32 k = 0; k < 18u; ++k) {
        const u32 h = aa::hash(k * 7919u + 3u);
        const i32 tw = (gfx::sine((t >> 2) + (i32)(h & 3599u)) * 50) >> 10;
        op1f_paint_box(c, (i32)aa::umod(h, 480u), 4 + (i32)((h >> 9) & 31u) + ((h >> 15) & 1u ? 0 : 40), 1, 1, shade_of(0xd0d8ff, (u32)clampi(110 + tw, 0, 255)));
    }
    gfx::ellipse(c, 300 << 4, (SCENE_TOP + 20) << 4, 160, 160, 0, C(0xeae4c4));
    gfx::ellipse(c, 305 << 4, (SCENE_TOP + 17) << 4, 150, 150, 0, C(SKY[0]));
    // the far skyline, hazy, with a few dim windows
    for (u32 k = 0; k < 30u; ++k) {
        const u32 h = aa::hash(k * 211u + 9u);
        const i32 x = (i32)k * 16 - 6, w = 14 + (i32)(h & 7u), top = RIVER - 40 - (i32)((h >> 3) & 63u);
        op1f_paint_box(c, x, top, w, RIVER - top, C(0x221a44));
        for (i32 y = top + 4; y < RIVER - 4; y += 9) if ((aa::hash(h + (u32)y) & 7u) == 0u) op1f_paint_box(c, x + 3 + (i32)((h >> 8) & 7u), y, 2, 2, C(0x5a4a5a));
    }
    // the near towers, their windows flickering on and off by themselves, then the notes' windows
    for (u32 b = 0; b < (u32)TOWERS; ++b) {
        const Tower& w = kTower[b];
        const i32 top = RIVER - 7 * w.floors - 5;
        op1f_paint_box(c, w.x, top, w.w, RIVER - top, C(0x0b0916));
        if (b == 4u) {   // the spire, with its beacon blinking
            op1f_paint_line(c, w.x + (w.w >> 1), top, w.x + (w.w >> 1), top - 8, 1, C(0x0b0916));
            if (((t >> 9) & 1) == 0) gfx::ellipse(c, (w.x + (w.w >> 1)) << 4, (top - 8) << 4, 24, 24, 0, C(0xff2a2a));
        }
        for (u32 f = 0; f < (u32)w.floors; ++f) {
            for (u32 k = 0; k < (u32)w.cols; ++k) {
                const u32 id = b * 977u + f * 131u + k * 29u;
                const u32 epoch = ((u32)t + (aa::hash(id) & 4095u)) >> 12;   // each window decides again every 4 s, at its own time
                const u32 h = aa::hash(id + epoch * 7919u);
                if ((h & 15u) > 1u) continue;   // (18 Dec 2026, John: better views) fewer idle windows, so the notes stand out
                op1f_paint_box(c, window_x(w, k), window_y(f), 3, 4, (h & 8u) ? C(0x6a5222) : C(0x2c3e5c));
            }
        }
    }
    for (u32 i = 0; i < (u32)FLARES; ++i) {
        const Flare& fl = city.f[i];
        if (fl.glow < 24u) continue;
        const i32 x = window_x(kTower[fl.tower], fl.col), y = window_y(fl.floor);
        const u32 hex = role_hex(fl.role, fl.floor);
        if (fl.glow > 100u) {   // a glow round it, and the window's neighbours on its floor catch its light
            const Tower& tw = kTower[fl.tower];
            op1f_paint_box(c, tw.x, y - 1, tw.w, 6, glow_on(hex, (fl.glow * 20u) >> 8, 0x0b0916u));   // (18 Dec 2026, John: better views) the whole floor lights, so a note reads from across the room
            gfx::ellipse(c, (x << 4) + 24, (y << 4) + 32, 144, 144, 0, glow_on(hex, (fl.glow * 50u) >> 8, 0x0b0916u));
            gfx::ellipse(c, (x << 4) + 24, (y << 4) + 32, 80, 80, 0, glow_on(hex, (fl.glow * 110u) >> 8, 0x0b0916u));
        }
        op1f_paint_box(c, x, y, 3, 4, shade_of(fl.glow > 200u ? 0xffffff : hex, 90u + ((fl.glow * 165u) >> 8)));
    }
    // (18 Dec 2026, John: better views) the quay road along the foot of the towers, with cars' lights going both ways, and a plane
    // crossing the sky now and then with its lights blinking
    op1f_paint_box(c, 0, RIVER - 2, 480, 2, C(0x0a0818));
    for (u32 k = 0; k < 7u; ++k) {
        const bool right = (k & 1u) != 0u;
        const i32 pos = (((t * (3 + (i32)k)) >> 6) + (i32)k * 211) & 511;
        const i32 x = right ? pos : 511 - pos;
        if (x >= 480) continue;
        op1f_paint_box(c, x, RIVER - 2, 2, 1, right ? C(0xfff2c0) : C(0xff3a2a));
        op1f_paint_box(c, right ? x + 2 : x - 3, RIVER - 2, 1, 1, right ? C(0x6a5a40) : C(0x5a1a14));
    }
    {
        const i32 ph = t & 0x7fff;   // a 33 s round: in the sky for the first 12 s
        if (ph < 12000) {
            const i32 px = -10 + ((ph * 43) >> 10), py = SCENE_TOP + 14 + (ph >> 10);
            op1f_paint_box(c, px, py, 3, 1, C(0x8a86a0));
            if (((t >> 8) & 3) == 0) { gfx::ellipse(c, (px + 2) << 4, py << 4, 40, 40, 0, C(0x5a2030)); op1f_paint_box(c, px + 2, py, 1, 1, C(0xff3a2a)); }
            if (((t >> 8) & 7) == 4) op1f_paint_box(c, px, py - 1, 1, 1, C(0xffffff));
        }
    }
    // the Ferris wheel: legs, rim, spokes, and a gondola for each pitch class, turning once a minute
    const unsigned frame = city.flash > 40u ? shade_of(0xa98bff, 80u + (city.flash >> 1)) : C(0x3a3050);
    op1f_paint_line(c, WHEEL_X, WHEEL_Y, WHEEL_X - 30, RIVER, 2, C(0x2a2440));
    op1f_paint_line(c, WHEEL_X, WHEEL_Y, WHEEL_X + 30, RIVER, 2, C(0x2a2440));
    gfx::ellipse(c, WHEEL_X << 4, WHEEL_Y << 4, WHEEL_R << 4, WHEEL_R << 4, 24, frame);
    const i32 turn = (t * 61) >> 10;   // tenths of a degree: 3600 a minute
    for (u32 k = 0; k < 12u; ++k) {
        const i32 a = turn + (i32)k * 300, gx = WHEEL_X + ((WHEEL_R * gfx::cosine(a)) >> 10), gy = WHEEL_Y + ((WHEEL_R * gfx::sine(a)) >> 10);
        op1f_paint_line(c, WHEEL_X, WHEEL_Y, gx, gy, 1, frame);
    }
    gfx::ellipse(c, WHEEL_X << 4, WHEEL_Y << 4, 48, 48, 0, C(0x6a5a80));
    for (u32 k = 0; k < 12u; ++k) {
        const i32 a = turn + (i32)k * 300, gx = WHEEL_X + ((WHEEL_R * gfx::cosine(a)) >> 10), gy = WHEEL_Y + ((WHEEL_R * gfx::sine(a)) >> 10);
        const u32 g = city.wheel[k];
        if (g > 40u) {
            const u32 hex = role_hex(city.wheel_role[k], k);
            gfx::ellipse(c, gx << 4, (gy + 3) << 4, 160, 160, 0, glow_on(hex, (g * 60u) >> 8, 0x1b143cu));
            gfx::ellipse(c, gx << 4, (gy + 3) << 4, 64, 56, 0, shade_of(g > 200u ? 0xffffff : hex, 100u + ((g * 155u) >> 8)));
        } else {
            gfx::ellipse(c, gx << 4, (gy + 3) << 4, 48, 40, 0, C(0x7a6a48));
        }
    }
    // the river: dark water with the lit windows and gondolas shimmering in it, and the boats
    op1f_paint_box(c, 0, RIVER, 480, SCREEN_H - RIVER, C(0x05040f));
    op1f_paint_box(c, 0, RIVER, 480, 1, C(0x1a1430));
    for (u32 i = 0; i < (u32)FLARES; ++i) {
        const Flare& fl = city.f[i];
        if (fl.glow < 60u) continue;
        const i32 x = window_x(kTower[fl.tower], fl.col), d = RIVER - window_y(fl.floor);
        const unsigned col = shade_of(role_hex(fl.role, fl.floor), (fl.glow * 120u) >> 8);
        for (i32 j = 0; j < 3; ++j) {
            const i32 y = RIVER + 3 + ((d * (3 + j)) >> 4), wob = (gfx::sine((t >> 1) + j * 1200 + (i32)i * 500) * 2) >> 10;
            op1f_paint_box(c, x - 1 + wob, y, 5 - j, 1, col);
        }
    }
    for (u32 k = 0; k < 12u; ++k) {
        if (city.wheel[k] < 60u) continue;
        const i32 a = turn + (i32)k * 300, gx = WHEEL_X + ((WHEEL_R * gfx::cosine(a)) >> 10), d = RIVER - (WHEEL_Y + ((WHEEL_R * gfx::sine(a)) >> 10));
        const i32 wob = (gfx::sine((t >> 1) + (i32)k * 700) * 2) >> 10;
        op1f_paint_box(c, gx - 2 + wob, RIVER + 3 + ((d * 5) >> 4), 5, 1, shade_of(role_hex(city.wheel_role[k], k), (city.wheel[k] * 110u) >> 8));
    }
    for (u32 b = 0; b < 2u; ++b) {   // the boats: one each way, a slow minute and a half across
        const i32 run = (i32)aa::umod((u32)((t * (b ? 7 : 6)) >> 10) + b * 260u, 560u) - 40;
        const i32 x = b ? 480 - run : run, y = RIVER + 9 + 8 * (i32)b, len = b ? 46 : 36;
        op1f_paint_box(c, x - (len >> 1), y, len, 4, C(0x120e22));
        op1f_paint_box(c, x - (len >> 1) + 3, y + 4, len - 6, 2, C(0x120e22));
        op1f_paint_box(c, x - (len >> 2), y - 5, len >> 1, 5, C(0x18132c));
        const unsigned lit = city.flash > 40u ? shade_of(0xffffff, 120u + (city.flash >> 1)) : C(0xd0a040);
        for (i32 k = 0; k < (len >> 3); ++k) op1f_paint_box(c, x - (len >> 2) + 2 + 4 * k, y - 4, 2, 2, lit);
        op1f_paint_box(c, x, y - 11, 1, 6, C(0x18132c));
        gfx::ellipse(c, x << 4, (y - 11) << 4, 20, 20, 0, ((t >> 9) & 1) ? C(0xffffff) : C(0xff3030));
        op1f_paint_box(c, x - (len >> 1) + 2, y + 7, len - 4, 1, shade_of(0xd0a040, 60u));   // its lights in the water
    }
    paint_header(c, shift_now != 0);   // (the header's words over the sky)
    paint_song_line(c);
    paint_layers(c);
}


static void cbox(void* c, i32 x, i32 y, i32 w, i32 h, unsigned colour) {
    if (y < 0) { h += y; y = 0; }   // (18 Dec 2026, John) cut by the screen, not by the header: the header is painted over the scene
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (x < 0) { w += x; x = 0; }
    if (x + w > 480) w = 480 - x;
    if (w > 0 && h > 0) op1f_paint_box(c, x, y, w, h, colour);
}
static void cline(void* c, i32 x0, i32 y0, i32 x1, i32 y1, i32 width, unsigned colour) {
    const i32 lim = width >> 1;   // (the screen's top, not the header's foot)
    if (y0 < lim && y1 < lim) return;
    if (y0 < lim) { x0 = x0 + gfx::sdiv((x1 - x0) * (lim - y0), y1 - y0); y0 = lim; }
    if (y1 < lim) { x1 = x1 + gfx::sdiv((x0 - x1) * (lim - y1), y0 - y1); y1 = lim; }
    op1f_paint_line(c, x0, y0, x1, y1, width, colour);
}
static u32 fire_sig(i32 t) {
    u32 h = aa::hash(0xf12eu + song_sig + fire.flash * 7u + (fire.haze >> 4) * 13u + (u32)(t >> 8));
    for (u32 i = 0; i < (u32)SHELLS; ++i) if (fire.s[i].live) h = aa::hash(h + ((u32)fire.s[i].age >> 4) * (i + 3u));
    return h | 32u;
}
static u32 fire_light(u32 u) { return 255u - (((u * u) >> 10) * 255u >> 10); }   // 255 falling to 0 over u 0..1024, slowly at first
static void fire_spark(void* c, i32 x, i32 y, i32 s, unsigned col) { cbox(c, x - (s >> 1), y - (s >> 1), s, s, col); }
static void paint_fireworks(void* c, i32 t) {
    static const u32 SKY[5] = {0x02020a, 0x04041a, 0x07062a, 0x0b0836, 0x120a40};
    for (u32 b = 0; b < 5u; ++b) op1f_paint_box(c, 0, b ? SCENE_TOP + 28 * (i32)b : 0, 480, b ? 28 : SCENE_TOP + 28, shade_of(SKY[b], 255u + (fire.flash >> 1)));   // (18 Dec 2026, John) from the very top, so a burst is not cut off by the header
    for (u32 k = 0; k < 22u; ++k) {   // stars, twinkling
        const u32 h = aa::hash(k * 6151u + 5u);
        const i32 tw = (gfx::sine((t >> 2) + (i32)(h & 3599u)) * 90) >> 10;
        op1f_paint_box(c, (i32)aa::umod(h, 480u), 4 + (i32)((h >> 9) & 63u) + ((h >> 15) & 1u ? 0 : 50), 1, 1, shade_of(0xd8e0ffu, (u32)clampi(120 + tw, 20, 255)));
    }
    // the smoke the bursts leave, low in the sky, lit from under by the city
    if (fire.haze > 12u)
        for (i32 k = 0; k < 6; ++k) op1f_paint_box(c, 0, GROUND - 60 + k * 10, 480, 10, glow_on(0x6a78b0u, ((u32)fire.haze * (u32)(k + 1) * 3u) >> 8, SKY[4]));
    // the shells: rising trails, then bursts
    for (u32 i = 0; i < (u32)SHELLS; ++i) {
        const Shell& x = fire.s[i];
        if (!x.live) continue;
        const u32 role = x.role, age = x.age, rise = FIRE_RISE[role];
        const bool willow = x.kind == 1u;   // a jump: gold, and the sparks fall a long way
        const u32 hex = willow ? 0xffc860u : role ? COOL_HEX[aa::umod(x.hue, 5u)] : WARM_HEX[x.hue & 3u],
                  hex2 = willow ? 0xffeab0u : role ? 0xffffffu : WARM_HEX[(x.hue + 1u) & 3u];
        if (age < rise) {   // up: a bright head and a fading tail
            const i32 u = (i32)((age * FIRE_RISE_MUL[role]) >> 10), e = 1024 - (((1024 - u) * (1024 - u)) >> 10);   // fast at first, slowing
            const i32 hy = GROUND - (((GROUND - x.y) * e) >> 10);
            for (i32 k = 0; k < 5; ++k) cline(c, x.x, hy + k * 7, x.x, hy + k * 7 + 7, role ? 1 : 2, shade_of(0xffd890u, (u32)(220 - k * 44)));
            fire_spark(c, x.x, hy, role ? 3 : 4, C(0xffffff));
            continue;
        }
        const u32 a = age - rise;
        const i32 u = (i32)((a * FIRE_BURST_MUL[role]) >> 10);   // 0..1024 through the burst
        const i32 e = 1024 - (((1024 - u) * (1024 - u)) >> 10);   // out fast, then easing
        const u32 l = fire_light((u32)u);
        if (a < 130u) {   // the flash of the shell going off
            const i32 fr = role ? 9 : 15;
            gfx::ellipse(c, (i32)x.x << 4, x.y << 4, (fr + (i32)(a >> 5)) << 4, (fr + (i32)(a >> 5)) << 4, 0, shade_of(0xffffffu, 255u - a));
        }
        if (role == 0u || willow) {   // the peony: two rings of fat sparks that droop
            const i32 R = 66, g = willow ? (u * u * 60) >> 20 : (u * u * 26) >> 20;   // the droop, in pixels, grows through the burst
            for (u32 k = 0; k < 20u; ++k) {
                const i32 ang = (i32)(k * 180u) + (i32)(x.hue * 47u);
                const i32 sx = x.x + (((R * e >> 10) * gfx::cosine(ang)) >> 10), sy = x.y + (((R * e >> 10) * gfx::sine(ang)) >> 10) + g;
                const u32 tw = (aa::hash(k * 5u + (a >> 7) + i * 31u) & 3u) == 0u ? 150u : 256u;
                fire_spark(c, sx, sy, u < 700 ? 5 : 3, shade_of(hex, (l * tw) >> 8));
                if (u < 760) {   // a dimmer spark behind it: the tail
                    const i32 e2 = e - (e >> 3), rr = (R * e2) >> 10;
                    fire_spark(c, x.x + ((rr * gfx::cosine(ang)) >> 10), x.y + ((rr * gfx::sine(ang)) >> 10) + ((u * u * 22) >> 20), 3, shade_of(hex, (l * tw) >> 10));
                }
            }
            for (u32 k = 0; k < 10u; ++k) {
                const i32 ang = (i32)(k * 360u) + 90 + (i32)(x.hue * 47u);
                const i32 sx = x.x + ((((R >> 1) + 2) * e >> 10) * gfx::cosine(ang) >> 10), sy = x.y + ((((R >> 1) + 2) * e >> 10) * gfx::sine(ang) >> 10) + (g >> 1);
                fire_spark(c, sx, sy, 3, shade_of(hex2, l));
            }
        } else {   // the starburst: twelve spokes, each a bright head with a short tail, and a glittering ring
            const i32 R = 40;
            for (u32 k = 0; k < 12u; ++k) {
                const i32 ang = (i32)(k * 300u) + (i32)(a >> 2);   // turning a little
                const i32 r1 = (R * e) >> 10, r0 = r1 > 12 ? r1 - 12 : 0;
                const i32 x0 = x.x + ((r0 * gfx::cosine(ang)) >> 10), y0 = x.y + ((r0 * gfx::sine(ang)) >> 10);
                const i32 x1 = x.x + ((r1 * gfx::cosine(ang)) >> 10), y1 = x.y + ((r1 * gfx::sine(ang)) >> 10);
                cline(c, x0, y0, x1, y1, u < 450 ? 2 : 1, shade_of(hex, l));
                fire_spark(c, x1, y1, 2, shade_of(0xffffffu, l));
            }
            for (u32 k = 0; k < 12u; ++k) {
                if ((aa::hash(k * 3u + (a >> 6) + i * 17u) & 1u) == 0u) continue;   // glitter: each spark on and off
                const i32 ang = (i32)(k * 300u) + 150, rr = (28 * e) >> 10;
                fire_spark(c, x.x + ((rr * gfx::cosine(ang)) >> 10), x.y + ((rr * gfx::sine(ang)) >> 10), 2, shade_of(hex2, l));
            }
        }
        if (x.kind == 2u && u > 250 && u < 1000) {   // a ratchet's crackle: white sparks snapping about the burst
            const i32 rr = (((role ? 40 : 66) + 14) * e) >> 10;
            for (u32 k = 0; k < 16u; ++k) {
                const u32 hh = aa::hash(k * 977u + (a >> 6) * 31u + i * 7u);
                if (hh & 1u) continue;
                const i32 ang = (i32)(aa::umod(hh >> 4, 3600u)), rk = rr - (i32)((hh >> 16) & 15u);
                fire_spark(c, x.x + ((rk * gfx::cosine(ang)) >> 10), x.y + ((rk * gfx::sine(ang)) >> 10) + ((u * u * 14) >> 20), 2, shade_of(0xffffffu, l));
            }
        }
        // its light on the water, and the burst itself shimmering in it
        for (i32 k = 0; k < 4 && u < 800; ++k) {
            const i32 spread = 6 + ((e * (k + 2)) >> 8), wob = (gfx::sine((t >> 1) + k * 900 + (i32)i * 400) * 3) >> 10;
            op1f_paint_box(c, x.x - spread + wob, GROUND + 10 + k * 4, spread * 2, 1, shade_of(hex, (l * (u32)(4 - k)) >> 4));
        }
        if (u < 800) op1f_paint_box(c, x.x - 4, GROUND + 6, 8, 3 + (e >> 7), shade_of(hex, l >> 2));
    }
    // the skyline, a black silhouette with a few lit windows, and the water at its foot
    for (u32 k = 0; k < 30u; ++k) {
        const u32 h = aa::hash(k * 211u + 77u);
        const i32 bx = (i32)k * 16 - 4, bw = 14 + (i32)(h & 3u), top = GROUND - 14 - (i32)((h >> 3) & 31u);
        op1f_paint_box(c, bx, top, bw, GROUND - top, C(0x03030a));
        for (i32 wy = top + 4; wy < GROUND - 3; wy += 7) if ((aa::hash(h + (u32)wy) & 7u) == 0u) op1f_paint_box(c, bx + 3 + (i32)((h >> 8) & 7u), wy, 2, 2, C(0x6a5a38));
    }
    op1f_paint_box(c, 0, GROUND, 480, SCREEN_H - GROUND, C(0x05061a));
    paint_header(c, shift_now != 0);   // (the header's words over the sky and the bursts that reach up behind it)
    paint_song_line(c);
    paint_layers(c);
}

static void paint_lanes(void* c) {
    enum { A_TOP = 80, M_TOP = 138, CELL_H = 48 };
    gfx::text(c, aa::kInter13, 4, A_TOP + 32, "B", PBASS);
    gfx::text(c, aa::kInter13, 4, M_TOP + 32, "M", PMEL);
    const u32 steps = aa::steps_of(st.s);
    const u32 wa = width_class(st.s.v[aa::FALen]), wm = width_class(st.s.v[aa::FMLen]);
    for (u32 i = 0; i < 16; ++i) {
        if (window_base + i >= steps) continue;
        const Step& sp = steps_shown[i];
        const bool here = st.running && window_base + i == st.played;
        const bool a = sp.section == 0, m = sp.section == 1, mute = sp.reps == 0, rat = sp.reps > 1, jump = sp.jumped != 0;
        const i32 x = 26 + 28 * (i32)i;
        const unsigned empty = here ? P3 : P1;
        const bool off = layer_off(sp.section);
        op1f_paint_box(c, x, A_TOP, 24, CELL_H, a ? (off ? P2 : mute ? PMUTE : here ? PBASS : PBASS_DIM) : empty);
        op1f_paint_box(c, x, M_TOP, 24, CELL_H, m ? (off ? P2 : mute ? PMUTE : here ? PMEL : PMEL_DIM) : empty);
        const i32 rise = (i32)(sp.index & 7u) * 5;
        if ((a || m) && !mute) {
            const i32 w = (24 * kBarScale[a ? wa : wm]) >> 10, h = (5 * kBarScale[a ? wa : wm]) >> 10;
            const i32 top = a ? A_TOP : M_TOP;
            const i32 y = jump ? top + 2 : top + CELL_H - 8 - rise;
            op1f_paint_box(c, x, y, w, h < 2 ? 2 : h, off ? P4 : rat || jump ? PGREEN : here ? PWHITE : a ? PBASS : PMEL);
        }
        for (u32 r = 0; rat && !off && r < sp.reps; ++r)   // a ratchet: a dot for each hit, under its cell
            gfx::ellipse(c, (x + 4 + 5 * (i32)r) << 4, ((a ? A_TOP : M_TOP) + CELL_H + 4) << 4, 26, 26, 0, PGREEN);
    }
    if (st.running) op1f_paint_box(c, 26 + 28 * (i32)(st.played - window_base), M_TOP + CELL_H + 10, 24, 3, PWHITE);
    paint_song_line(c);
    paint_layers(c);
    const u32 bars = (steps + 15u) >> 4;   // past 16 steps: a mark for each 16
    for (u32 b = 0; steps > 16 && b < bars; ++b)
        op1f_paint_box(c, 470 - 10 * (i32)(bars - 1u - b), SCREEN_H - 7, 7, 3, b == (window_base >> 4) ? PWHITE : P4);
}

// Darkens everything painted so far (help's window stands over a faint page).
static u8 g_dark[480];
static void darken(void* c) {
    for (u32 i = 0; i < 480; ++i) g_dark[i] = 210;
    for (i32 y = 0; y < 224; ++y) op1f_paint_mask(c, 0, y, 480, 1, g_dark, 480, PBLACK);
}
static void outline(void* c, i32 x, i32 y, i32 w, i32 h, i32 pen, unsigned colour) {
    op1f_paint_box(c, x, y, w, pen, colour); op1f_paint_box(c, x, y + h - pen, w, pen, colour);
    op1f_paint_box(c, x, y, pen, h, colour); op1f_paint_box(c, x + w - pen, y, pen, h, colour);
}

// (V2.0, John) a setting's picker, over the scene as the page picker: a blue knob (the knob that turns it) with the
// setting's values round it, the one set white and the pointer on it; beside it the name, what it does and how to
// close. TIME SIG (MAIN) and TIMING (the magic page). kSigOrder: TIME SIG's dial, left to right (4/4 is 0).
const u8 kSigOrder[aa::kMeters] = {1, 0, 2, 3, 4};   // 3/4, 4/4, 5/4, 6/8, 7/8
static u32 sig_place(u32 m) { for (u32 i = 0; i < aa::kMeters; ++i) if (kSigOrder[i] == m) return i; return 1u; }
static bool timing_is_magic() { return st.s.v[aa::FHold] == (u8)aa::HoldJourney; }   // the box sets TIMING under magic, QUANTISE otherwise
static u32 pick_n() { return sig_open == (u32)PICK_SAVE ? (u32)USER_SLOTS : sig_open == (u32)PICK_TIMING ? (timing_is_magic() ? (u32)aa::kJChanges : 4u) : (u32)aa::kMeters; }
static u32 pick_place() { return sig_open == (u32)PICK_SAVE ? st.save_at : sig_open == (u32)PICK_TIMING ? (timing_is_magic() ? (st.s.v[aa::FJChange] < aa::kJChanges ? st.s.v[aa::FJChange] : 0u) : (st.s.v[aa::FQuant] < 4u ? st.s.v[aa::FQuant] : 0u)) : sig_place(st.s.v[aa::FMeter]); }
static void pick_set(u32 place) {   // the value at the dial's place; TIME SIG takes STEPS along if it made a bar
    if (sig_open == (u32)PICK_SAVE) { st.save_at = place; return; }
    if (sig_open == (u32)PICK_TIMING) { if (timing_is_magic()) st.s.v[aa::FJChange] = (u8)place; else st.s.v[aa::FQuant] = (u8)place; return; }
    const u32 was = st.s.v[aa::FMeter];
    if (kSigOrder[place] != was) { st.s.v[aa::FMeter] = kSigOrder[place]; aa::meter_turn(st.s, was); }
}
enum { SIG_Y = 60, SIG_H = 130, SIG_W = 320, SIG_KY = SIG_Y + 70, SIG_R = 22, SIG_LABELS = 48 };
// (19 Dec 2026, John: "overlays should have a very clear click to cancel") every box: the orange knob's click (the last knob, which selects and acts) closes it, said in a
// cell at the top right, the orange disc and its word (SAVE: cancel, as nothing is kept until blue's click)
static void paint_close_bar(void* c, i32 x, i32 y, i32 w, const char* word) {   // a bar under a box, as wide as it, so it cannot be missed
    const i32 h = 28;
    op1f_paint_box(c, x, y, w, h, P2);
    outline(c, x, y, w, h, 1, P3);
    const i32 tw = gfx::width(aa::kInter16, word), gx = x + w / 2 - (12 + 10 + tw) / 2;   // disc, gap, word, centred together
    paint_click_disc(c, gx + 5, y + h / 2, KNOB[3], P4);
    gfx::text(c, aa::kInter16, gx + 22, y + 19, word, PWHITE);
}
static void paint_cancel(void* c, const char* word) { paint_close_bar(c, 240 - SIG_W / 2, SIG_Y + SIG_H + 6, SIG_W, word); }
// (19 Dec 2026, John) a hint is the knob's disc and a word: a plain disc, what turning it sets; a disc with ticks, what its click does
static i32 hint_w(const char* turn, const char* click) { return (turn ? 18 + gfx::width(aa::kInter13, turn) : 0) + (turn && click ? 16 : 0) + (click ? 18 + gfx::width(aa::kInter13, click) : 0); }
static void paint_hint(void* c, i32 x, unsigned knob, const char* turn, const char* click, i32 y = SIG_Y + 118) {   // from x, to the right, on baseline y
    if (turn) { gfx::ellipse(c, (x + 5) << 4, (y - 5) << 4, 5 << 4, 5 << 4, 0, knob); gfx::text(c, aa::kInter13, x + 18, y, turn, P4); x += 18 + gfx::width(aa::kInter13, turn) + 16; }
    if (click) { paint_click_disc(c, x + 5, y - 5, knob, P4); gfx::text(c, aa::kInter13, x + 18, y, click, P4); }
}
static void paint_sig_picker(void* c) {
    const bool timing = sig_open == (u32)PICK_TIMING;
    const i32 bx = 240 - SIG_W / 2;
    op1f_paint_box(c, bx, SIG_Y, SIG_W, SIG_H, PBLACK);
    outline(c, bx, SIG_Y, SIG_W, SIG_H, 1, P3);
    const i32 kx = bx + 70, ky = SIG_KY;
    const u32 n = pick_n(), at = pick_place();
    const i32 first = -300 * ((i32)n - 1);   // the values 60 degrees apart, round the top, centred
    gfx::ellipse(c, kx << 4, ky << 4, SIG_R << 4, SIG_R << 4, 0, KNOB[3]);   // the orange knob, which picked the box (19 Dec 2026, John: both TIME SIG's and TIMING's)
    for (u32 i = 0; i < n; ++i) {
        const i32 a = first + 600 * (i32)i;
        const i32 x = kx + ((SIG_LABELS * gfx::sine(a)) >> 10), y = ky - ((SIG_LABELS * gfx::cosine(a)) >> 10);
        const char* word = timing_is_magic() ? aa::kJChangeCap[i] : aa::kQuantCap[i];
        if (!timing) { aa::Settings t; copy_settings(t, st.s); t.v[aa::FMeter] = kSigOrder[i]; aa::caption(st.text2, sizeof st.text2, t, aa::FMeter); word = st.text2; }
        gfx::text_centre(c, aa::kInter16, x, y + 6, word, i == at ? PWHITE : P4);
    }
    {   // the pointer, from the middle to the rim, black on the blue
        const i32 a = first + 600 * (i32)at, sx = gfx::sine(a), cs = gfx::cosine(a), cx = kx << 4, cy = ky << 4;
        static gfx::Shape sh;
        gfx::begin(sh);
        const i32 hx = (cs * 32) >> 10, hy = (sx * 32) >> 10;
        const i32 tx = cx + (((SIG_R - 3) * 16 * sx) >> 10), ty = cy - (((SIG_R - 3) * 16 * cs) >> 10);
        gfx::point(sh, cx - hx, cy - hy); gfx::point(sh, tx - hx, ty - hy); gfx::point(sh, tx + hx, ty + hy); gfx::point(sh, cx + hx, cy + hy);
        gfx::end(sh);
        gfx::fill(c, sh, PBLACK);
    }
    const i32 tx = bx + 144;
    gfx::text(c, aa::kInter24, tx, SIG_Y + 44, timing ? (timing_is_magic() ? "timing" : "quantise") : "time sig", PWHITE);
    if (timing && !timing_is_magic()) {   // (18 Dec 2026, John) latch and hold: when a new chord is taken
        static const char* const kQ[4][2] = {{"A new chord waits", "for the next step."}, {"A new chord waits", "for the next beat."}, {"A new chord waits", "for the next bar."}, {"A new chord starts", "at once."}};
        gfx::text(c, aa::kInter13, tx, SIG_Y + 72, kQ[at < 4u ? at : 0u][0], PWHITE);
        gfx::text(c, aa::kInter13, tx, SIG_Y + 91, kQ[at < 4u ? at : 0u][1], PWHITE);
    } else if (timing) {   // (V2.0, John: obvious) what the one set does, in two lines
        static const char* const kWhat[aa::kJChanges][2] = {{"Chords change on", "each new bar."}, {"Chords change an", "eighth before the bar."}, {"The last bar plays", "two chords, half each."}};
        gfx::text(c, aa::kInter13, tx, SIG_Y + 72, kWhat[at][0], PWHITE);
        gfx::text(c, aa::kInter13, tx, SIG_Y + 91, kWhat[at][1], PWHITE);
    } else gfx::text(c, aa::kInter13, tx, SIG_Y + 72, "beats in a bar", P4);
    paint_hint(c, tx, KNOB[3], timing ? (timing_is_magic() ? "timing" : "quantise") : "time sig", nullptr);
    paint_cancel(c, "close");
}

// (18 Dec 2026, John) the save box, the look of copy+paste's count box (itself the stock count-in's): a white frame, an orange
// cell with a down arrow ("put it down"), and a black cell with the slot's number, large. Turn blue for the slot, click blue to save.
enum { SB_LINE = 4, SB_R = 10, SB_CELL = 56, SB_CELL_R = SB_R - SB_LINE, SB_Y = 79, SB_H = 2 * SB_LINE + SB_CELL };
static u8 sb_corner[2][SB_R * SB_R * 4], sb_arrow[SB_CELL * SB_CELL], sb_made;
static void sb_make() {
    const i32 radius[2] = {SB_R, SB_CELL_R};
    for (u32 k = 0; k < 2; ++k) {
        const i32 r = radius[k];
        for (u32 q = 0; q < 4; ++q) for (i32 y = 0; y < r; ++y) for (i32 x = 0; x < r; ++x) {
            u32 in = 0;   // the circle's middle at the corner cell's inner corner: q 0 top left, 1 top right, 2 bottom left, 3 bottom right
            for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
                const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1;
                const i32 dx = (q & 1u) ? px : r * 8 - px, dy = (q & 2u) ? py : r * 8 - py;
                if (dx * dx + dy * dy <= r * r * 64) ++in;
            }
            sb_corner[k][q * (u32)(r * r) + (u32)(y * r + x)] = (u8)(in * 255u / 16u);
        }
    }
    for (i32 y = 0; y < SB_CELL; ++y) for (i32 x = 0; x < SB_CELL; ++x) {
        u32 in = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
            const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1, m = SB_CELL * 4;
            const i32 dx = px - m < 0 ? m - px : px - m;
            const bool shaft = dx <= 3 * 8 && py >= 9 * 8 && py <= 27 * 8;                       // the arrow, a little higher than the paste sign's
            const bool head = py >= 23 * 8 && py <= 37 * 8 && dx * 14 <= (37 * 8 - py) * 13;
            const bool tray = (py >= 42 * 8 && py <= 47 * 8 && dx <= 18 * 8) || (py >= 34 * 8 && py <= 47 * 8 && dx >= 14 * 8 && dx <= 18 * 8);   // (18 Dec 2026, John: "save") into a tray
            if (shaft || head || tray) ++in;
        }
        sb_arrow[y * SB_CELL + x] = (u8)(in * 255u / 16u);
    }
    sb_made = 1;
}
static void sb_round(void* c, i32 x, i32 y, i32 w, i32 h, u32 k, unsigned col) {   // k 0: the frame's radius, 1: a cell's
    const i32 r = k ? SB_CELL_R : SB_R;
    op1f_paint_box(c, x + r, y, w - 2 * r, h, col);
    op1f_paint_box(c, x, y + r, r, h - 2 * r, col);
    op1f_paint_box(c, x + w - r, y + r, r, h - 2 * r, col);
    const u8* m = sb_corner[k];
    op1f_paint_mask(c, x, y, r, r, m, r, col);
    op1f_paint_mask(c, x + w - r, y, r, r, m + r * r, r, col);
    op1f_paint_mask(c, x, y + h - r, r, r, m + 2 * r * r, r, col);
    op1f_paint_mask(c, x + w - r, y + h - r, r, r, m + 3 * r * r, r, col);
}
// (19 Dec 2026, John) simple mode's MIXER: bass and melody side by side, each a level (eleven notches, the middle as played) and a mute.
static void paint_mixer_box(void* c) {
    const i32 bx = 240 - SIG_W / 2;
    op1f_paint_box(c, bx, SIG_Y, SIG_W, SIG_H, PBLACK);
    outline(c, bx, SIG_Y, SIG_W, SIG_H, 1, P3);
    for (u32 k = 0; k < 2u; ++k) {
        const u32 f = k ? (u32)aa::FMVel : (u32)aa::FAVel;
        const bool muted = st.s.v[aa::FMute] == (k ? (u8)aa::MuteMelody : (u8)aa::MuteBass);
        const i32 cx = bx + SIG_W / 4 + (i32)k * (SIG_W / 2);
        const unsigned ink = muted ? P3 : (k ? PMEL : PBASS);
        gfx::text_centre(c, aa::kInter16, cx, SIG_Y + 26, k ? "melody" : "bass", muted ? P3 : PWHITE);
        const u32 lv = st.s.v[f] <= 10u ? st.s.v[f] : 5u;
        const i32 nw = 8, ng = 3, w = 11 * nw + 10 * ng, x0 = cx - w / 2;
        for (u32 i = 0; i < 11u; ++i) {
            const bool on = i <= lv;
            const i32 h = 8 + (i32)i * 2;
            op1f_paint_box(c, x0 + (i32)i * (nw + ng), SIG_Y + 66 - h, nw, h, on ? ink : P2);
        }
        aa::Settings t; copy_settings(t, st.s); t.v[f] = (u8)lv;
        aa::caption(st.text2, sizeof st.text2, t, f);
        gfx::text_centre(c, aa::kInter13, cx, SIG_Y + 90, muted ? "muted" : st.text2, muted ? PORANGE : P4);
        paint_hint(c, cx - hint_w("level", "mute") / 2, KNOB[k], "level", "mute");

    }
    paint_cancel(c, "close");
}
static void paint_save_box(void* c) {   // (18 Dec 2026, John) laid out as the time sig picker's box: its size and place, the picture left, the title (24) and words right
    if (!sb_made) sb_make();
    const u32 at = st.save_at < (u32)USER_SLOTS ? st.save_at : 0u;
    const i32 bx = 240 - SIG_W / 2, w = 3 * SB_LINE + 2 * SB_CELL, x = bx + 14, y = SIG_Y + (SIG_H - SB_H) / 2;
    const i32 top = y + SB_LINE, left = x + SB_LINE, right = left + SB_CELL + SB_LINE;
    op1f_paint_box(c, bx, SIG_Y, SIG_W, SIG_H, PBLACK);
    outline(c, bx, SIG_Y, SIG_W, SIG_H, 1, P3);
    sb_round(c, x, y, w, SB_H, 0, PWHITE);
    sb_round(c, left, top, SB_CELL, SB_CELL, 1, C(0xf2643a));
    op1f_paint_mask(c, left, top, SB_CELL, SB_CELL, sb_arrow, SB_CELL, PWHITE);
    sb_round(c, right, top, SB_CELL, SB_CELL, 1, PBLACK);
    const big::Glyph& g = big::kDigits44Glyphs[1 + 1 + at];   // '1'..'4'
    op1f_paint_mask(c, right + SB_CELL / 2 - g.w / 2, top + SB_CELL / 2 - g.h / 2, g.w, g.h, big::kDigits44Data + g.at, g.w, PWHITE);
    const bool used = ((user_file[2] >> at) & 1u) != 0;
    const i32 tx = bx + 162;   // (John: the picture needs more room before the words)
    gfx::text(c, aa::kInter24, tx, SIG_Y + 44, "save", PWHITE);
    gfx::text(c, aa::kInter13, tx, SIG_Y + 72, used ? "slot in use:" : "this slot", used ? PORANGE : P4);
    gfx::text(c, aa::kInter13, tx, SIG_Y + 91, used ? "saving replaces it" : "is empty", used ? PORANGE : P4);
    paint_hint(c, tx, KNOB[0], "slot", "save");
    paint_cancel(c, "cancel");
}

// (version 21, John) Shift held: the page picker, a box over the scene (the page still seen round it). A red disc (the
// red knob, which turns it) at a fixed place, the page's name after it, and the pages in a row under them, the page in
// hand white. Turning the red knob changes the page at once; knobs 1 to 3 stay the page's shift row.
enum { PICK_Y = 81, PICK_PAD = 6, PICK_BOX_W = 86, PICK_BOX_H = 28, PICK_PITCH = 90, PICK_NAME_H = 30,
       PICK_H1 = PICK_PAD + PICK_NAME_H + PICK_PAD + PICK_BOX_H + PICK_PAD, PICK_H = PICK_H1 + PICK_BOX_H + PICK_PAD };   // (19 Dec 2026, John) two rows: the pages, then the tabs that open a box
static void paint_picker(void* c) {
    static const char* const NAME[aa::kPages] = {"main", "bass", "melody", "variation", "feel", "automagic", "timing"};
    // (version 25, John: what changes what) a few words on what the page does, beside its name
    static const char* const WHAT[aa::kPages] = {"play, hold and timing", "the anchor: low root notes", "notes between the bass", "ratchets, accents, groove", "accents, wander, groove", "chords that play themselves", "when new chords land"};
    u32 list[aa::kPages];   // (31) the pages in use: simple's two, or all
    const u32 n = pages_list(st.s.v[aa::FHold], list);
    u32 sel = 0;
    while (sel < n && list[sel] != page) ++sel;
    if (sel >= n) sel = 0;
    const u32 ne = extra_n(), at_timing = timing_hover;   // (19 Dec 2026, John) the extra tabs, TIMING and MIXER (simple: MIXER): not pages; letting go of shift on one opens its box
    const u32 widest = n > ne ? n : ne;
    const i32 row_w = (i32)widest * PICK_PITCH - (PICK_PITCH - PICK_BOX_W);   // the longer row's width
    const i32 x0 = 240 - ((i32)n * PICK_PITCH - (PICK_PITCH - PICK_BOX_W)) / 2, x1 = 240 - ((i32)ne * PICK_PITCH - (PICK_PITCH - PICK_BOX_W)) / 2;   // each row centred
    // the box as wide as the widest page's name and words need (the same for every page, so it stands still)
    i32 inner = row_w;
    for (u32 k = 0; k < n; ++k) {
        const i32 need = MARK + 10 + gfx::width(aa::kInter24, NAME[list[k]]) + 12 + gfx::width(aa::kInter13, WHAT[list[k]]);
        if (need > inner) inner = need;
    }
    const i32 bx = 240 - inner / 2 - PICK_PAD, bw = inner + 2 * PICK_PAD, nx = bx + PICK_PAD;
    op1f_paint_box(c, bx, PICK_Y, bw, PICK_H, PBLACK);
    outline(c, bx, PICK_Y, bw, PICK_H, 1, P3);
    if (!marks_made) make_marks();
    const i32 base = PICK_Y + PICK_PAD + 23;   // size 24's baseline in the name's 30 rows
    op1f_paint_mask(c, nx, base - 17, MARK, MARK, mark_circle, MARK, at_timing && extra_kind(at_timing) == (u32)PICK_SAVE ? KNOB[0] : KNOB[3]);   // SAVE turns on the blue knob, the rest on the orange   // the disc's middle on the lowercase's (13 high)
    const char* const pname = at_timing ? (extra_kind(at_timing) == (u32)PICK_SIG ? "time sig" : extra_kind(at_timing) == (u32)PICK_SAVE ? "save" : timing_is_magic() ? "timing" : "quantise") : NAME[list[sel]];
    const char* const pwhat = at_timing ? "let go of shift to open it" : WHAT[list[sel]];
    gfx::text(c, aa::kInter24, nx + MARK + 10, base, pname, !at_timing && list[sel] == 1u ? PBASS : !at_timing && list[sel] == 2u ? PMEL : PWHITE);
    gfx::text(c, aa::kInter13, nx + MARK + 10 + gfx::width(aa::kInter24, pname) + 12, base, pwhat, P4);
    const i32 row_y = PICK_Y + PICK_PAD + PICK_NAME_H + PICK_PAD;
    for (u32 k = 0; k < n; ++k) {
        const i32 x = x0 + (i32)k * PICK_PITCH;
        const bool on = k == sel && !at_timing;
        op1f_paint_box(c, x, row_y, PICK_BOX_W, PICK_BOX_H, on ? PWHITE : P2);
        const bool off = list[k] == (u32)aa::kPageJourney && st.s.v[aa::FHold] != (u8)aa::HoldJourney;   // (11) magic off: its tab grey
        gfx::text_centre(c, aa::kInter13, x + PICK_BOX_W / 2, row_y + 19, kPageTab[list[k]], on ? (off ? P4 : PBLACK) : off ? P3 : P4);
    }
    for (u32 h = 1; h <= ne; ++h) {   // the extra tabs: the box they open with shift let go
        const i32 x = x1 + (i32)(h - 1u) * PICK_PITCH, y2 = row_y + PICK_BOX_H + PICK_PAD;
        const bool on = at_timing == h;
        op1f_paint_box(c, x, y2, PICK_BOX_W, PICK_BOX_H, on ? PWHITE : P2);
        gfx::text_centre(c, aa::kInter13, x + PICK_BOX_W / 2, y2 + 19, extra_kind(h) == (u32)PICK_SIG ? "time sig" : extra_kind(h) == (u32)PICK_SAVE ? "save" : "timing", on ? PBLACK : P4);
    }
}

// (version 23) PLAY set to print, nothing printed yet: an overlay like the page picker's says the arp waits for the
// tape to record, with the unit's record key drawn (a pale key, its orange dot flashing).
enum { REC_KEY = 41, REC_DOT = 15 };
static u8 rec_key[REC_KEY * REC_KEY], rec_dot[REC_DOT * REC_DOT], rec_made;
static void make_rec() {
    for (i32 y = 0; y < REC_KEY; ++y) for (i32 x = 0; x < REC_KEY; ++x) {
        u32 k = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) if (in_disc(x * 8 + sx * 2 + 1, y * 8 + sy * 2 + 1, REC_KEY * 4, REC_KEY * 4, REC_KEY * 4)) ++k;
        rec_key[y * REC_KEY + x] = (u8)(k * 255u / 16u);
    }
    for (i32 y = 0; y < REC_DOT; ++y) for (i32 x = 0; x < REC_DOT; ++x) {
        u32 k = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) if (in_disc(x * 8 + sx * 2 + 1, y * 8 + sy * 2 + 1, REC_DOT * 4, REC_DOT * 4, REC_DOT * 4)) ++k;
        rec_dot[y * REC_DOT + x] = (u8)(k * 255u / 16u);
    }
    rec_made = 1;
}
static const unsigned PREC_KEY = C(0xe6e4df), PREC_DOT = C(0xf2643a), PSTOP = C(0x5a5a5a);   // the keys' pale grey, record's orange, stop's grey, by eye
// The box (as the page picker's): a key drawn at the left, a line in size 24, and up to two in size 13 under it.
enum { KEY_REC_ICON = 0, KEY_STOP_ICON = 1 };
static void paint_key_box(void* c, u32 icon, bool lit, const char* l1, const char* l2, const char* l3) {
    if (!rec_made) make_rec();
    const i32 w1 = gfx::width(aa::kInter24, l1), w2 = gfx::width(aa::kInter13, l2), w3 = l3 ? gfx::width(aa::kInter13, l3) : 0;
    const i32 tw = w1 > w2 ? (w1 > w3 ? w1 : w3) : (w2 > w3 ? w2 : w3);
    const i32 h = PICK_H1 + (l3 ? 18 : 0), bw = REC_KEY + 14 + tw + 2 * 12, bx = 240 - bw / 2;
    op1f_paint_box(c, bx, PICK_Y, bw, h, PBLACK);
    outline(c, bx, PICK_Y, bw, h, 1, P3);
    const i32 kx = bx + 12, ky = PICK_Y + (h - REC_KEY) / 2;
    op1f_paint_mask(c, kx, ky, REC_KEY, REC_KEY, rec_key, REC_KEY, PREC_KEY);
    if (icon == (u32)KEY_REC_ICON && lit) op1f_paint_mask(c, kx + (REC_KEY - REC_DOT) / 2, ky + (REC_KEY - REC_DOT) / 2, REC_DOT, REC_DOT, rec_dot, REC_DOT, PREC_DOT);
    if (icon == (u32)KEY_STOP_ICON) op1f_paint_box(c, kx + (REC_KEY - 13) / 2, ky + (REC_KEY - 13) / 2, 13, 13, lit ? PSTOP : P3);
    const i32 tx = kx + REC_KEY + 14;
    gfx::text(c, aa::kInter24, tx, PICK_Y + 34, l1, PWHITE);
    gfx::text(c, aa::kInter13, tx, PICK_Y + 58, l2, PWHITE);
    if (l3) gfx::text(c, aa::kInter13, tx, PICK_Y + 76, l3, P4);
}
static void paint_waiting(void* c, u32 ms) {   // the arp's page: the key's dot flashing each half second
    // the unit: REC alone opens the tape; held with PLAY it records (or REC while the tape plays: a punch-in)
    paint_key_box(c, KEY_REC_ICON, (aa::udiv(ms, 500u) & 1u) != 0u, "waiting to record", "hold REC and press PLAY", "PLAY is set to print in MAIN");
}
// (version 23) over the tape's screen while it prints (REC and PLAY take the unit there): how far it has got, then
// "printed" with the stop key, as the unit cannot be told to stop its tape by a pack.
static bool tape_box_up;
static void paint_print_box(void* c, u32 ms) {
    if (solo == 2u) { paint_key_box(c, KEY_STOP_ICON, (aa::udiv(ms, 500u) & 1u) != 0u, "printed", "press STOP to end the recording", 0); return; }
    char t[32];
    if (st.s.v[aa::FHold] == (u8)aa::HoldJourney && journey_state == 1u) {
        const aa::Journey j = aa::journey_of(st.s);
        u32 at = aa::put_text(t, 0, sizeof t, "bar ");
        at = aa::put_number(t, at, sizeof t, journey_bar_now + 1u);
        at = aa::put_text(t, at, sizeof t, " of ");
        aa::put_number(t, at, sizeof t, aa::jbars(j.bars));
    } else aa::put_text(t, 0, sizeof t, "until the tape stops");
    paint_key_box(c, KEY_REC_ICON, true, "printing", t, 0);
}

static const aa::HelpText* help_of_slot(u32 slot) {   // a knob's help (the help page's and the tip's)
    const u32 f = aa::kSlot[slot < (u32)aa::kSlots ? slot : 0u];
    return f == aa::kNoSlot ? &aa::kHelpStart : f == aa::kPageSel ? &aa::kHelpPage : f == aa::kRoll ? &aa::kHelpRoll : f == aa::kJRoll ? &aa::kHelpJRoll
         : aa::is_oct(f) && on_drum(f == (u32)aa::kOctM) ? &aa::kHelpKnob[f == (u32)aa::kOctM ? aa::FMDrum : aa::FADrum]
         : aa::is_duo(f) ? &aa::kHelpDuo[f == (u32)aa::kDuoM ? 1 : 0] : aa::is_oct(f) ? &aa::kHelpOct[f == (u32)aa::kOctM ? 1 : 0] : &aa::kHelpKnob[f];
}
// (version 25, John) the arp standing: a knob turned shows what it does, in a box like the page picker's, under the
// header (whose value it changes). It goes 2.5 s after the last turn, at a key, or when the arp plays.
enum { TIP_MS = 2500, TIP_MORPH_MS = 6000, TIP_Y = 62, TIP_W = 300, TIP_NOTICE = 0xfffe, TIP_CHANGE = 0xfffd, TIP_REMIND = 0xfffc, TIP_KEY = 0xfffb, TIP_RANDOM = 0xfffa, TIP_REMIND_MS = 6000, KEY_OFFER_MS = 4000, GUIDE_END_MS = 10000 };   // (30, John) the reminder shows once: longer
// (11, John) the guide's box, as a tip's: its step, what to do, and how to skip it
static void paint_guide(void* c) {
    static const aa::HelpText kStep[5] = {
        {"getting started 1/4", {"Hold a chord on the keys", "and listen: the arp plays", "it, bass and melody.", ""}},
        {"getting started 2/4", {"Turn the blue knob to try", "other presets: each one", "is a new pattern and feel.", ""}},
        {"getting started 3/4", {"Turn the ochre knob (HOLD)", "to latch, then let go of", "the keys: it plays on.", ""}},
        {"getting started 4/4", {"Hold shift, turn orange to", "magic, then shift + click", "blue: on. Play the tape:", "chords that play themselves."}},
        {"well done", {"Advanced mode opens up a", "whole new world: bass,", "melody and surprises. MAIN:", "shift + click ochre."}}};
    const aa::HelpText& h = kStep[st.guide >= 1u && st.guide <= 5u ? st.guide - 1u : 0u];
    u32 n = aa::put_text(st.text2, 0, sizeof st.text2, h.title);
    for (u32 i = 0; i < n; ++i) if (st.text2[i] >= 'a' && st.text2[i] <= 'z') st.text2[i] = (char)(st.text2[i] - 32);
    u32 lines = 0;
    for (u32 l = 0; l < 4; ++l) if (h.line[l][0]) lines = l + 1u;
    const i32 bh = 34 + 20 * (i32)lines + 6, bx = 240 - TIP_W / 2;
    op1f_paint_box(c, bx, TIP_Y, TIP_W, bh, PBLACK);
    outline(c, bx, TIP_Y, TIP_W, bh, 1, P3);
    gfx::text(c, aa::kInter13, bx + 14, TIP_Y + 22, st.text2, PORANGE);
    if (st.guide < 5u) gfx::text_right(c, aa::kInter13, bx + TIP_W - 14, TIP_Y + 22, "help key: skip", P4);
    for (u32 l = 0; l < lines; ++l) gfx::text(c, aa::kInter16, bx + 14, TIP_Y + 46 + 20 * (i32)l, h.line[l], PWHITE);
}
// (19 Dec 2026, John: "on key change overlay, make this look same as all other overlays, with an orange click disc and
// the word close"; "when you turn knob 1 to change key, an overlay ... major / minor ... you can also set the key by holding
// shift and playing a chord") the key box: the key in size 16, where it came from, the blue knob's hints, and the close bar.
static void paint_key_box(void* c) {
    const i32 bw = TIP_W, bh = 92, bx = 240 - bw / 2, by = 52;   // clear of the header's values (their tails end at 49)
    op1f_paint_box(c, bx, by, bw, bh, PBLACK);
    outline(c, bx, by, bw, bh, 1, P3);
    gfx::text(c, aa::kInter13, bx + 14, by + 20, "KEY", KNOB[0]);
    char line[32];
    u32 n = aa::put_text(line, 0, sizeof line, aa::key_name(st.s.v[aa::FJKey], st.s.v[aa::FJMinor] != 0));
    aa::put_text(line, n, sizeof line, st.s.v[aa::FJMinor] ? " minor" : " major");
    gfx::text(c, aa::kInter24, bx + 14, by + 50, line, PWHITE);
    const bool set = st.key_from_chord >= 2u;
    gfx::text(c, aa::kInter16, bx + 14, by + 78, st.key_from_chord == 2u ? "Set from your chord." : st.key_from_chord == 3u ? "Already in this key." : "Play a chord to set the key.", set ? PGREEN : PWHITE);
    // the bar under it: blue's click (major / minor) and orange's (close), each a ticked disc and its word, in two halves
    const i32 y = by + bh + 6, h = 28;
    op1f_paint_box(c, bx, y, bw, h, P2);
    outline(c, bx, y, bw, h, 1, P3);
    static const char* const kWord[2] = {"major / minor", "close"};
    for (u32 i = 0; i < 2u; ++i) {
        const i32 tw = gfx::width(aa::kInter16, kWord[i]), mid = bx + bw / 4 + (i32)i * (bw / 2), gx = mid - (12 + 10 + tw) / 2;
        paint_click_disc(c, gx + 5, y + h / 2, KNOB[i ? 3u : 0u], P4);
        gfx::text(c, aa::kInter16, gx + 22, y + 19, kWord[i], PWHITE);
    }
}
static void paint_tip(void* c) {
    static const aa::HelpText kTipsOn = {"tips", {"On: turn a knob to see", "what it does. Off: on MAIN,", "shift + click orange.", ""}};
    static const aa::HelpText kTipsOff = {"tips", {"Off. To turn them on: on", "MAIN, shift + click orange.", "", ""}};
    static const aa::HelpText kRemind = {"reminder", {"Tips only show when", "the arp is not playing.", "", ""}};
    static const aa::HelpText kRandom = {"random", {"Every setting rolled.", "Hold a chord, click for more,", "or turn PRESET to go back.", "Add HUMANISE to loosen it."}};   // (John) the review's way: hold, roll, humanise   // (V2.0)
    static char key_line[32];
    static aa::HelpText kKeySet = {"key", {key_line, "", "", ""}};
    if (st.tip_slot == (u32)TIP_KEY) {   // (30, 31) KEY's click: "A minor"; (11, John) a held chord's key offered, or taken
        const u32 o = st.key_offer ? st.key_offer - 1u : 0u;
        const u32 key = st.key_offer ? (o & 0xffu) : st.s.v[aa::FJKey];
        const bool minor = st.key_offer ? ((o >> 8) & 1u) != 0 : st.s.v[aa::FJMinor] != 0;
        u32 n = aa::put_text(key_line, 0, sizeof key_line, st.key_offer ? "Change key to " : "");
        n = aa::put_text(key_line, n, sizeof key_line, aa::key_name(key, minor));
        n = aa::put_text(key_line, n, sizeof key_line, minor ? " minor" : " major");
        if (st.key_offer) n = aa::put_text(key_line, n, sizeof key_line, "?");
        (void)n;
        kKeySet.line[1] = st.key_offer ? "Click KEY to confirm." : st.key_from_chord == 2u ? "Set from your chord." : st.key_from_chord == 3u ? "Already the key." : "Click KEY: major/minor.";
        kKeySet.line[2] = "";
        kKeySet.line[3] = "";
    }
    const bool remind = st.tip_slot == (u32)TIP_REMIND;   // (29, John) once a power-on: a knob turned while it played
    const bool notice = st.tip_slot == (u32)TIP_NOTICE || remind, change = st.tip_slot == (u32)TIP_CHANGE, random = st.tip_slot == (u32)TIP_RANDOM;   // (28) change: CHANGE clicked
    const u32 slot = st.tip_slot < (u32)aa::kSlots ? st.tip_slot : change ? 3u : 0u, f = aa::kSlot[slot];
    if (st.tip_slot == (u32)TIP_KEY && !st.key_offer) { paint_key_box(c); return; }
    const aa::HelpText* h = random ? &kRandom : st.tip_slot == (u32)TIP_KEY ? &kKeySet : remind ? &kRemind : notice ? (tips_off ? &kTipsOff : &kTipsOn) : change ? &aa::kHelpKnob[aa::FJChange] : help_of_slot(slot);
    const char* title = random ? "Random" : st.tip_slot == (u32)TIP_KEY ? "Key" : remind ? "Reminder" : notice ? "TIPS" : change ? "Timing" : f == aa::kRoll ? "Roll" : f == aa::kJRoll ? "Chords" : aa::is_oct(f) ? (on_drum(f == (u32)aa::kOctM) ? "Drum" : "Octave") : aa::is_duo(f) ? "Voice" : f < aa::FCount ? aa::kTitle[f] : h->title;
    u32 n = aa::put_text(st.text2, 0, sizeof st.text2, title);
    if (st.tip_slot < (u32)aa::kSlots && idle(f)) n = aa::put_text(st.text2, n, sizeof st.text2, ": no effect now");   // (11) grey on the page
    for (u32 i = 0; i < n; ++i) if (st.text2[i] >= 'a' && st.text2[i] <= 'z') st.text2[i] = (char)(st.text2[i] - 32);
    u32 lines = 0;
    for (u32 l = 0; l < 4; ++l) if (h->line[l][0]) lines = l + 1u;
    const char* why = st.tip_slot < (u32)aa::kSlots && idle(f) ? idle_why(f) : 0;   // (11) why it does nothing: the last line, in orange
    if (why && lines < 4u) ++lines;
    const i32 bh = 34 + 20 * (i32)lines + 6, bx = 240 - TIP_W / 2;
    op1f_paint_box(c, bx, TIP_Y, TIP_W, bh, PBLACK);
    outline(c, bx, TIP_Y, TIP_W, bh, 1, P3);
    gfx::text(c, aa::kInter13, bx + 14, TIP_Y + 22, st.text2, notice ? PORANGE : KNOB[slot & 3u]);
    for (u32 l = 0; l < lines; ++l) gfx::text(c, aa::kInter16, bx + 14, TIP_Y + 46 + 20 * (i32)l, why && l == lines - 1u ? why : h->line[l], why && l == lines - 1u ? PORANGE : PWHITE);
}

static void paint_help(void* c) {
    const aa::HelpText* h = &aa::kHelpStart;
    const u32 item = st.help_item;
    if (item >= 1 && item <= 24) h = item == 1 ? &aa::kHelpLowF : item == SEED_KEY + 1u ? &aa::kHelpSeed : item == LAST_KEY + 1u ? &aa::kHelpClear : &aa::kHelpNote;
    else if (item >= 100 && item < 100u + (u32)aa::kSlots) {
        h = help_of_slot(item - 100u);
    }
    darken(c);
    const i32 bx = 50, by = 41;
    op1f_paint_box(c, bx, by, 380, 136, PBLACK);
    outline(c, bx, by, 380, 136, 2, PORANGE);
    gfx::text(c, aa::kInter14, bx + 14, by + 22, h->title, PORANGE);
    for (u32 l = 0; l < 4; ++l) if (h->line[l][0]) gfx::text(c, aa::kInter13, bx + 14, by + 46 + 18 * (i32)l, h->line[l], T_HELP);
    // the way out, down the right: "help key" boxed, an arrow, EXIT (version 23: the help key again closes it)
    const i32 ox = bx + 306, oy = by + 22, mid = ox + 32;
    outline(c, ox, oy, 64, 36, 1, PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 16, "help", PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 29, "key", PORANGE);
    op1f_paint_line(c, mid, oy + 41, mid, oy + 59, 1, PORANGE);
    op1f_paint_line(c, mid - 4, oy + 55, mid, oy + 59, 1, PORANGE);
    op1f_paint_line(c, mid + 4, oy + 55, mid, oy + 59, 1, PORANGE);
    outline(c, ox + 8, oy + 64, 48, 20, 1, PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 78, "EXIT", PORANGE);
    if (item >= 100 && item < 100u + (u32)aa::kSlots && aa::kSlot[item - 100] != aa::kNoSlot && !aa::is_duo(aa::kSlot[item - 100])
        && !aa::is_oct(aa::kSlot[item - 100]) && aa::kSlot[item - 100] != aa::kPageSel && aa::kSlot[item - 100] != aa::kRoll && aa::kSlot[item - 100] != aa::kJRoll) {   // a knob: where it is now
        const u32 f = aa::kSlot[item - 100];
        u32 at = aa::put_text(st.text, 0, sizeof st.text, "now: ");
        aa::caption(st.text + at, sizeof st.text - at, st.s, f);
        while (st.text[at]) ++at;
        if (f < aa::kFields) aa::put_text(st.text, at, sizeof st.text, aa::tweaked(st.s, f) ? ", changed" : ", as preset");
        gfx::text(c, aa::kInter13, bx + 14, by + 46 + 72, st.text, PORANGE);
    }
}

static void say_period() {
    u32 now[7];
    now[0] = sent; now[1] = refused; now[2] = downs; now[3] = ups; now[4] = ups_lost; now[5] = tape_stops; now[6] = other_keys;
    bool moved = false;
    for (u32 i = 0; i < 7; ++i) moved = moved || now[i] != st.said[i];
    if (!moved) return;
    op1f_log(3, LOG_FILE, 4, "anchorarp: %u note calls taken, %u refused; keys %u down, %u up (%u matched no held key); %u notes played; %u tape stops let go; other keys %u pressed, the last number %u",
             now[0] - st.said[0], now[1] - st.said[1], now[2] - st.said[2], now[3] - st.said[3], now[4] - st.said[4], engine.notes,
             now[5] - st.said[5], now[6] - st.said[6], other_key);
    for (u32 i = 0; i < 7; ++i) st.said[i] = now[i];
    static u32 said_oct;
    const u32 o = oct_keys[0] + oct_keys[1] + oct_calls + oct_moved;
    if (o != said_oct) {
        said_oct = o;
        op1f_log(3, LOG_FILE, 4, "anchorarp: octave keys %u down %u up, the unit's octave calls %u (last %d), moved here %u",
                 oct_keys[0], oct_keys[1], oct_calls, oct_last, oct_moved);
    }
}

static void start() {
    st.started = 1;
    load();
    load_user();
    copy_settings(st.tried, st.s);
    st.tried_seed = st.seed;
    st.tried_view = view_word();
    for (u32 i = 0; i < (u32)aa::kSlots; ++i) st.seen[i] = turned[i];
    st.seen_help_keys = help_keys;
    st.seen_slot_turns = slot_turns;
    for (u32 r = 0; r < 4; ++r) { st.rip_age[r] = 100000; st.rip_x[r] = 0; }
    st.last_step = 0xffffffffu;
    st.duo_want[0] = st.duo_want[1] = -1;
    op1f_log(3, LOG_FILE, 6, "anchorarp: started; held pages offered: %u", op1f_hold_1);
    u32 was = op1f_mask();
    aa::init(engine, st.seed);
    set_live(st.s);
    st.morph_seen = st.s.v[aa::FMorph];
    op1f_unmask(was);
    ready = 1;
}

extern "C" void anchorarp_frame(const Op1fFrame* now) OP1F_NAMED("anchorarp_frame");
extern "C" void anchorarp_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!st.started) { start(); st.last_ms = now->ms; }
    if (!st.stood) {
        if (op1f_page_stand_in(&op1f_card_anchorarp, ASK, 0)) st.stood = 1;
        else if (!st.refusal_said) { st.refusal_said = 1; op1f_log(2, LOG_FILE, 5, "anchorarp: the base did not take its page"); }
    }
    if (!joined && extras_offered() && (st.s.v[aa::FASound] || st.s.v[aa::FMSound]) && op1f_extra_join(&op1f_card_anchorarp)) {
        extras = op1f_extra_state();
        joined = 1;
    }
    if (joined && op1f_extra_lost) {   // read the ring of our lost notes every frame (rule 4), so it never overflows
        Op1fExtraLost rec;
        for (u32 n = 0; n < 16 && op1f_extra_lost(&op1f_card_anchorarp, &rec); ++n) {
            extra_lost = extra_lost + 1u;
            // a drum sound on a drum engine that sounds (base 63, dragonfly drums) plays only as the unit's own sound
            if (rec.how == (u8)OP1F_EXTRA_REFUSED && rec.why == (u8)OP1F_EXTRA_WHY_PACK_ENGINE && rec.sound >= 8u) {
                st.pack_drum_at = now->ms | 1u;
            }
        }
    }
    if (st.pack_drum_at && now->ms - st.pack_drum_at > 3000u) st.pack_drum_at = 0;
    if (extra_lost != st.lost_seen) { st.lost_shown += extra_lost - st.lost_seen; st.lost_seen = extra_lost; st.lost_at = now->ms; }
    else if (st.lost_shown && now->ms - st.lost_at > 3000u) st.lost_shown = 0;
    copy_settings(st.before, st.s);
    const u32 seed_before = st.seed;
    apply_knobs();
    // help: what it shows
    if (help_on && !st.help_was_on) { st.help_item = 0; st.seen_slot_turns = slot_turns; }
    st.help_was_on = help_on;
    if (help_keys != st.seen_help_keys) { st.seen_help_keys = help_keys; st.help_item = help_key; }
    if (slot_turns != st.seen_slot_turns) { st.seen_slot_turns = slot_turns; st.help_item = 100u + (last_slot < (u32)aa::kSlots ? last_slot : 0u); }
    // (19 Dec 2026, John: "too aggressive, it shows up every time I try and play a chord") a chord held names no key: the key box's chord does that (box_downs)
    if (st.knob_resets_seen != knob_resets) {   // (18 Dec 2026, John) a knob clicked: its setting back to the default (PRESET's click is RANDOM; the octaves and the drums have their own)
        st.knob_resets_seen = knob_resets;
        const u32 sl = knob_reset_slot, f = sl < (u32)aa::kSlots ? (u32)aa::kSlot[sl] : 0xffu;
        if (f < (u32)aa::FCount && f != (u32)aa::FPreset) {
            // (19 Dec 2026, John: on europa a click on RATE gave "1/8*") back to the loaded preset's own value, as the page's
            // * compares with (aa::tweaked); a setting no preset holds keeps the general default
            const u32 p = st.s.v[aa::FPreset] < aa::kPresets ? st.s.v[aa::FPreset] : 0u;
            if (f < aa::kFields) st.s.v[f] = aa::kPreset[p][f];
            else if (f >= (u32)aa::FAccent && f < (u32)aa::FAccent + aa::kFeelFields) st.s.v[f] = aa::kPresetFeel[p][f - (u32)aa::FAccent];
            else { aa::Settings d; aa::defaults(d); st.s.v[f] = d.v[f]; }
            last_slot = sl; ++slot_turns;   // its tip, as a turn's
        }
    }
    for (u32 m = 0; m < 2u; ++m) if (st.drum_resets_seen[m] != drum_resets[m]) {   // (11) DRUM clicked: its default
        st.drum_resets_seen[m] = drum_resets[m];
        st.s.v[m ? aa::FMDrum : aa::FADrum] = m ? 9u : 0u;
        last_slot = aa::slot_of(m + 1u, 2u, false); ++slot_turns;   // its tip, as a turn's
    }
    {   // (11, John) the guide: each step waits for it to be done
        if (st.guide_asks_seen != guide_asks) { st.guide_asks_seen = guide_asks; st.guide = 1; guide_on = 1u; }
        if (st.guide_skips_seen != guide_skips) { st.guide_skips_seen = guide_skips; st.guide = 0; guide_on = 0u; }
        if (guide_on && !st.guide) st.guide = 1;   // a new install, or one left part way
        const u32 hold = st.s.v[aa::FHold];
        if (st.guide == 1u && engine.running) { st.guide = 2; st.guide_preset = st.s.v[aa::FPreset]; }
        else if (st.guide == 2u && st.s.v[aa::FPreset] != st.guide_preset) st.guide = 3;
        else if (st.guide == 3u && hold == (u32)aa::Latch && engine.running && engine.down_n == 0) st.guide = 4;
        else if (st.guide == 4u && hold == (u32)aa::HoldJourney && journey_state == 1u) { st.guide = 5; st.guide_at = now->ms; guide_on = 0u; }
        else if (st.guide == 5u && now->ms - st.guide_at >= (u32)GUIDE_END_MS) st.guide = 0;
    }
    while (st.jroll_seen != jroll_clicks) {   // (19 Dec 2026, John) shift + grey's click: a new random four in the key (its dice's face not the one before), shown as the dice before PROGRESSION's numerals
        ++st.jroll_seen;
        const u32 was = st.s.v[aa::FJRoll];
        u32 r = was, salt = 0;
        do { u32 m; aa::udivmod(aa::hash(r * 2654435761u + 0x51ed27u + salt++ + now->ms), 254u, &m); r = m + 1u; }
        while ((r == was || (was && aa::umod(r, 6u) == aa::umod(was, 6u))) && salt < 16u);
        st.s.v[aa::FJRoll] = (u8)r;
    }
    if (box_downs != st.box_seen) {   // (19 Dec 2026, John) the key box up: a chord of three notes or more played sets the key
        st.box_seen = box_downs;
        u8 held[8]; u32 hn = 0, sig = 0;
        const u32 was = op1f_mask();
        for (u32 i = 0; i < box_n && hn < 8u; ++i) held[hn++] = box_note[i];
        op1f_unmask(was);
        for (u32 i = 0; i < hn; ++i) sig |= 1u << aa::umod(held[i], 12u);
        u32 pcs = 0; for (u32 b = sig; b; b &= b - 1u) ++pcs;
        if (pcs >= 3u && st.tip_on && st.tip_slot == (u32)TIP_KEY) {
            const u32 k = aa::chord_key(held, hn), key = k & 0xffu;
            const bool minor = (k & 0x100u) != 0;
            const bool same = st.s.v[aa::FJKey] == key && st.s.v[aa::FJMinor] == (minor ? 1u : 0u);
            st.s.v[aa::FJKey] = (u8)key; st.s.v[aa::FJMinor] = minor ? 1u : 0u; st.key_offer = 0;
            st.tip_at = now->ms; st.key_from_chord = same ? 3u : 2u;   // the box stays, 4 s more, and says so
        }
    }
    if (st.key_offer && now->ms - st.key_offer_at >= (u32)KEY_OFFER_MS) { st.key_offer = 0; if (st.tip_slot == (u32)TIP_KEY) st.tip_on = 0; }   // no click: the key stays
    while (st.minor_seen != minor_clicks) {   // (31) KEY clicked: major and minor in turn; (11) a key offered: taken
        ++st.minor_seen;
        if (st.key_offer) {
            const u32 o = st.key_offer - 1u;
            st.s.v[aa::FJKey] = (u8)(o & 0xffu); st.s.v[aa::FJMinor] = (o >> 8) & 1u; st.key_offer = 0;
            st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_KEY; st.tip_keys = key_downs; st.key_from_chord = 2;   // "set"
            continue;
        }
        st.s.v[aa::FJMinor] = st.s.v[aa::FJMinor] ? 0u : 1u;
        st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_KEY; st.tip_keys = key_downs; st.key_from_chord = 0;   // (19 Dec 2026, John) the key box, always
    }
    while (st.magic_seen != magic_clicks) {   // (11, John) the picker's magic, clicked: on, or back to the keys' HOLD
        ++st.magic_seen;
        const bool on = st.s.v[aa::FHold] == (u8)aa::HoldJourney;
        if (on == (magic_want != 0u)) continue;
        st.magic_left = on ? 1u : 0u;   // (John) off: MAIN once shift is let go; on: stay on magic
        if (on) st.s.v[aa::FHold] = st.s.v[aa::FHoldKeys] <= (u8)aa::Toggle ? st.s.v[aa::FHoldKeys] : (u8)0;
        else { st.s.v[aa::FHoldKeys] = st.s.v[aa::FHold] <= (u8)aa::Toggle ? st.s.v[aa::FHold] : (u8)0; st.s.v[aa::FHold] = (u8)aa::HoldJourney; }
    }
    while (st.opens_seen != save_opens) {   // (18 Dec 2026, John) the save box opened: on the first empty slot (all in use: the one on, or the first)
        st.opens_seen = save_opens;
        u32 s0 = 0;
        while (s0 < (u32)USER_SLOTS && ((user_file[2] >> s0) & 1u)) ++s0;
        st.save_at = s0 < (u32)USER_SLOTS ? s0 : st.user ? st.user - 1u : 0u;
    }
    while (st.save_seen != save_confirms) {   // PRESET clicked in the save box: saved there, and that slot is the one on
        ++st.save_seen;
        user_save(st.save_at);
        st.user = st.save_at + 1u;
        st.random_on = 0;
    }
    user_asks();
    while (st.random_seen != random_clicks) {   // (V2.0, John, after Arpeggio Lab) PRESET clicked: RANDOM, a new roll too
        ++st.random_seen;
        if (simple_mode && hidden_changed()) { simple_reset(); asmade_at = now->ms; asmade_on = 1; continue; }   // simple, PRESET with a "*": the hidden changes cleared first
        st.random_rng = aa::hash(st.random_rng + now->ms * 2654435761u + st.random_seen);
        {   // (18 Dec 2026, John: "a new random preset should reset knobs": MORPH stayed where it was and every new one was auditioned there) the knobs the roll leaves are the init preset's; HOLD, the sounds, the mute and the preset the turn goes on from stay
            const u8 hold = st.s.v[aa::FHold], preset = st.s.v[aa::FPreset];
            aa::preset_into(st.s, 0);
            st.s.v[aa::FHold] = hold; st.s.v[aa::FPreset] = preset;
            st.s.v[aa::FMorph] = (u8)aa::kMorphMid; st.morph_seen = st.s.v[aa::FMorph];
            st.s.v[aa::FAVel] = (u8)aa::kVelPlayed; st.s.v[aa::FMVel] = (u8)aa::kVelPlayed;
        }
        { u32 r = st.random_rng; aa::randomise(st.s, r); st.random_rng = r; }
        st.seed = aa::hash(st.random_rng ^ 0x5eedu); st.face_set = 0;
        st.random_on = 1; st.user = 0;
        if (!tips_off && !st.running) { st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_RANDOM; st.tip_keys = key_downs; }
        else if (!tips_off) st.tip_missed = 1;
    }
    while (st.change_seen != change_clicks) {   // (28) CHANGE clicked on: on bar, push, split, round; its tip
        ++st.change_seen;
        if (!tips_off && !st.running) { st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_CHANGE; st.tip_keys = key_downs; }
        else if (!tips_off) st.tip_missed = 1;
        const u32 v = st.s.v[aa::FJChange] + 1u;
        st.s.v[aa::FJChange] = (u8)(v >= aa::kJChanges ? 0u : v);
    }
    if (tip_asks != st.tip_asks_seen) {   // (18 Dec 2026, John) a knob's tip, asked by a click on VARIATION: shown with tips off too
        st.tip_asks_seen = tip_asks;
        const u32 sl = tip_ask ? tip_ask - 1u : 0u;
        if (sl < (u32)aa::kSlots && aa::kSlot[sl] != aa::kNoSlot && aa::kSlot[sl] != aa::kPageSel) { st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = sl; st.tip_keys = key_downs; }
    }
    if (tip_dismiss != st.dismiss_seen) { st.dismiss_seen = tip_dismiss; st.tip_on = 0; st.key_offer = 0; }
    if (slot_turns != st.tip_seen) {   // (25) a knob turned: its tip, unless it is the page's (the picker shows that)
        st.tip_seen = slot_turns;
        const u32 ls = last_slot < (u32)aa::kSlots ? last_slot : 0u;
        if (!tips_off && aa::kSlot[ls] == aa::FMorph && st.morph_tipped) {}   // (18 Dec 2026, John) the MORPH knob's tip is said once: turning it again shows nothing
        else if (aa::kSlot[ls] == aa::FJKey) { st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_KEY; st.tip_keys = key_downs; st.key_from_chord = 0; }   // (19 Dec 2026, John) KEY turned: the key box, always
        else if (page == (u32)PAGE_VAR) {}   // (18 Dec 2026, John) VARIATION: its tips are asked for (a knob's click), not shown on a turn: they hid the columns
        else if (!tips_off && !st.running && page != (u32)aa::kPageMorph && aa::kSlot[ls] != aa::kPageSel && aa::kSlot[ls] != aa::kNoSlot) { if (aa::kSlot[ls] == aa::FMorph) st.morph_tipped = 1; st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = ls; st.tip_keys = key_downs; }
        else if (!tips_off && st.running && aa::kSlot[ls] != aa::kPageSel && aa::kSlot[ls] != aa::kNoSlot) st.tip_missed = 1;   // (29) said once the arp stops
        else if (aa::kSlot[ls] == aa::kPageSel) st.tip_on = 0;   // (26, John) the page knob: the tip goes at once, the picker is there
    }
    const bool changed = !same(st.before, st.s), reseeded = st.seed != seed_before;
    u32 was = op1f_mask();
    if (changed) set_live(st.s);
    if (st.s.v[aa::FMorph] != st.morph_seen) { st.morph_seen = st.s.v[aa::FMorph]; st.morph_at = st.t; }   // (V2.0) the MORPH view's flash
    {   // (V2.0, diagnostic) MORPH: what the engine plays, once the knob has rested, and every 3 s while it plays (at most 40 lines)
        static u32 diag_at, diag_n; static u8 diag_was = (u8)aa::kMorphMid; static bool diag_want;
        if (st.s.v[aa::FMorph] != diag_was) { diag_was = st.s.v[aa::FMorph]; diag_want = true; diag_at = now->ms; }
        else if (diag_n < 40u && ((diag_want && now->ms - diag_at >= 400u) || (diag_was != (u8)aa::kMorphMid && engine.running && now->ms - diag_at >= 3000u))) {
            diag_want = false; diag_at = now->ms; ++diag_n;
            op1f_log(3, LOG_FILE, 7, "anchorarp: morph %d plays: notes %u accent %u ratchet %u jump %u wander %u groove %u human %u bass pattern %u; running %u, chord %u keys; note calls taken %u, refused %u",
                     (int)diag_was - (int)aa::kMorphMid, (u32)live.v[aa::FDensity] * 5u, (u32)live.v[aa::FAccent] * 5u, (u32)live.v[aa::FRatchet] * 5u, (u32)live.v[aa::FJump] * 5u,
                     (u32)live.v[aa::FWander] * 5u, (u32)live.v[aa::FGroove] * 5u, (u32)live.v[aa::FHuman] * 5u, (u32)live.v[aa::FAnchor],
                     (u32)engine.running, (u32)engine.chord_n, sent, refused);
        }
    }
    if (reseeded) engine.seed = st.seed;
    else if (st.seed != engine.seed) {                   // shift + the key before last rolled it in the engine: a roll as ROLL's
        const u32 rolled = engine.seed;
        roll_on(rolled);
    }
    st.chord_n = engine.chord_n;
    for (u32 i = 0; i < 8; ++i) st.chord[i] = engine.chord[i];
    st.seed_now = engine.seed;
    st.loops = engine.loops;
    st.played = engine.played_pos;
    st.running = engine.running;
    anchorarp_link.running = engine.running && engine.chord_n ? 1u : 0u;   // (19 Dec 2026, John: Dragonfly's sign stayed after a stop) each frame too: no tick comes after the clock stops
    st.sub = engine.sub;
    st.len = engine.len;
    st.pos = engine.pos;
    op1f_unmask(was);
    if (changed || st.seed != seed_before) st.changed_at = now->ms;
    const bool on_page = now->page == &op1f_card_anchorarp;
    if ((!same(st.s, st.tried) || st.seed != st.tried_seed || view_word() != st.tried_view) && !now->disk &&
        (now->ms - st.changed_at >= (u32)SETTLE_MS || !on_page)) save();
    // time, and each step's flash (0.4 s) and gust (2 s) since it last played
    const i32 ms = clampi((i32)(now->ms - st.last_ms), 0, 1000);
    st.last_ms = now->ms;
    st.t = aa::umod(st.t + (u32)ms, 360000u);   // wrapped every 6 minutes, so the products below stay inside 32 bits
    for (u32 i = 0; i < 16; ++i) {
        st.glow[i] = (u8)clampi((i32)st.glow[i] - ((ms * 653) >> 10), 0, 255);   // gone in 0.4 s
        st.gust[i] = (u8)clampi((i32)st.gust[i] - ((ms * 131) >> 10), 0, 255);   // gone in 2 s
    }
    for (u32 r = 0; r < 4; ++r) st.rip_age[r] = clampi(st.rip_age[r] + ms, 0, 100000);
    follow_lights(ms);
    tape_box_up = !on_page && now->canvas != 0 && now->mode == (u32)MODE_TAPE && st.s.v[aa::FPlay] == (u8)aa::PlayPrint && solo != 0u;
    if (tape_box_up) {
        if (&op1f_tape_auto_draw) op1f_tape_auto_draw(1u, now->frame);   // tape automation: leave its level view out this frame
        paint_print_box(now->canvas, now->ms);
    }
    if (on_page && now->canvas != 0) {
        void* c = now->canvas;
        plan_window();
        const bool fresh = st.running && st.played != st.last_step;
        st.last_step = st.running ? st.played : 0xffffffffu;
        if (fresh) {
            const u32 i = st.played - window_base;
            if (i < 16 && steps_shown[i].section != 2 && steps_shown[i].reps && !layer_off(steps_shown[i].section)) {
                st.glow[i] = 255; st.gust[i] = 255;
                const u32 r = st.rip_next & 3u;
                st.rip_x[r] = 52 + (i32)((i * 53u) >> 1);
                st.rip_age[r] = 0;
                st.rip_next = (r + 1) & 3u;
            }
        }
        const bool shift = now->shift != 0;
        if (!shift && timing_hover) { if (!sig_open && !help_on) { sig_open = extra_kind(timing_hover); if (sig_open == (u32)PICK_SAVE) ++save_opens; } timing_hover = 0u; }   // (19 Dec 2026, John) let go of shift on an extra tab: its box opens
        const u32 v = view, pic = op1f_frame_picture(now) & 1u;
        make_song_line(now->ms);
        // A held page: the base keeps the picture, and each band is painted again only when what it shows has changed
        // since this picture was last painted (two frames ago). Help paints everything every frame and holds nothing.
        {   // (V2.0, John) TIME SIG's picker: the blue knob's turns, along the dial; STEPS along if it made a bar
            static u32 sig_seen;
            const i32 d = (i32)(sig_turns - sig_seen); sig_seen = sig_turns;
            if ((simple_mode && sig_open != (u32)PICK_SAVE && sig_open != (u32)PICK_MIXER) ) sig_open = 0u;
            if (sig_open == (u32)PICK_MIXER) {   // (19 Dec 2026, John) bass and melody: the level (velocity, as played -50 to +50) and the mute
                static i32 mt_seen[2]; static u32 mc_seen[2];
                for (u32 k = 0; k < 2u; ++k) {
                    const i32 dt = mix_turns[k] - mt_seen[k]; mt_seen[k] = mix_turns[k];
                    const u32 f = k ? (u32)aa::FMVel : (u32)aa::FAVel;
                    if (dt) { i32 lv = st.s.v[f] <= 10u ? (i32)st.s.v[f] : 5; lv += dt; st.s.v[f] = (u8)(lv < 0 ? 0 : lv > 10 ? 10 : lv); set_live(st.s); }
                    if (mc_seen[k] != mix_clicks[k]) {
                        mc_seen[k] = mix_clicks[k];
                        const u8 m = k ? (u8)aa::MuteMelody : (u8)aa::MuteBass;
                        st.s.v[aa::FMute] = st.s.v[aa::FMute] == m ? (u8)aa::MuteNone : m; set_live(st.s);
                    }
                }
            }
            if (d && sig_open) {
                i32 at = (i32)pick_place() + d;
                at = at < 0 ? 0 : at > (i32)pick_n() - 1 ? (i32)pick_n() - 1 : at;
                pick_set((u32)at); set_live(st.s);
            }
        }
        const bool sig_up = sig_open != 0u && (!shift || sig_open != (u32)PICK_SAVE) && !help_on;   // (V2.0) TIME SIG's picker over the scene
        const bool picking = shift && !help_on;   // (version 21) shift held: the page picker stands over the scene
        const bool waiting = st.s.v[aa::FPlay] == (u8)aa::PlayPrint && solo == 0u;   // (version 23) print, not yet recording
        if (st.tip_missed && !st.running && !st.tip_reminded && !tips_off) {   // (29, John) tips were missed while it played: say why, once
            st.tip_reminded = 1; st.tip_missed = 0; st.tip_at = now->ms; st.tip_on = 1; st.tip_slot = TIP_REMIND; st.tip_keys = key_downs;
        }
        if (st.tip_on && (now->ms - st.tip_at >= (st.tip_slot == (u32)TIP_REMIND ? (u32)TIP_REMIND_MS : st.tip_slot == (u32)TIP_KEY ? (u32)KEY_OFFER_MS : (st.tip_slot < (u32)aa::kSlots && aa::kSlot[st.tip_slot] == aa::FMorph) ? (u32)TIP_MORPH_MS : (u32)TIP_MS) || (st.tip_slot != (u32)TIP_KEY && (st.running || key_downs != st.tip_keys)))) st.tip_on = 0;   // (30) the key's box stays while the chord sounds   // (25) the tip goes
        tip_showing = st.tip_on != 0u && st.tip_slot != (u32)TIP_KEY ? 1u : 0u;
        key_tip_showing = st.tip_on != 0u && st.tip_slot == (u32)TIP_KEY ? 1u : 0u;
        const bool tipping = st.tip_on != 0u && !help_on;   // (25, John) over the picker too: a shift row's knob turned
        const bool guiding = st.guide != 0u && !help_on && !tipping;   // (11) the guide, under a tip (the key's offer asks)
        const bool helping = help_on != 0 || picking || waiting || tipping || guiding || sig_up;
        if (!helping) op1f_page_hold(&op1f_card_anchorarp, 0);
        if (helping || !op1f_frame_held(now)) st.valid[pic] = 0;
        if (helping) st.valid[pic ^ 1u] = 0;
        if (!page_on(page, st.s.v[aa::FHold])) page = 0;   // (31) a page not in use (hold left magic, or simple): MAIN   // hold left journey: JOURNEY leaves the round
        if (!shift && page == (u32)aa::kPageJourney && st.s.v[aa::FHold] != (u8)aa::HoldJourney) page = 0;   // (11, John) magic off: its page only in the picker; let go, MAIN
        shift_now = shift ? 1u : 0u;
        u32 head = aa::hash(page * 2u + (shift ? 1u : 0u) + aa::pages_in_use(st.s.v[aa::FHold]) * 16u + simple_mode * 4096u + (view == (u32)VIEW_MORPH ? 65536u : 0u));
        for (u32 f = 0; f < aa::FCount; ++f) head = aa::hash(head + st.s.v[f]);
        {   // (11, John) a value's two parts, 1.5 s each; (V2.0, John) any turn or click shows the first, until 1.5 s after the last
            static u32 rate_at, rate_touches;
            if (rate_touches != knob_touches) { rate_touches = knob_touches; rate_flip = 0; rate_at = now->ms; }
            else if (now->ms - rate_at >= 1500u) { rate_flip ^= 1u; rate_at = now->ms; }
        }
        head = aa::hash(head + rate_flip * 262139u + st.face * 7u + st.face_set + tips_off * 1009u + st.s.v[aa::FJChange] * 4099u + st.key_offer * 131071u);   // (version 23) ROLL's dice
        if ((page == 1u || page == 2u) && shift) {   // VOICE on ANCHOR and MOVE: what the duo's link says, and what was asked
            const DuoLink* dl = duo_link();
            for (u32 m = 0; m < 2u; ++m) {
                const i32 n = duo_sound_of(m != 0);
                const i32 has = dl && n >= 0 ? (m ? dl->move[n] : dl->anchor[n]) : -2;
                head = aa::hash(head + (u32)(has + 3) * 257u + (u32)(st.duo_want[m] + 3) * 7u + (u32)(n + 3) * 65537u + (dl ? dl->riding : 0u));
            }
        }
        u32 scene = aa::hash(head + st.chord_n * 977u + st.running * 31u + st.played * 7919u + st.loops * 131u + st.seed_now + v * 65537u);
        for (u32 i = 0; i < st.chord_n && i < 8; ++i) scene = aa::hash(scene + st.chord[i]);
        scene = aa::hash(scene + song_sig);
        scene |= 2u;   // (bit 1: the lanes' pictures; the light show's have bit 2)
        const bool all = !st.valid[pic];
        if (page == (u32)PAGE_VAR) {   // (11, John) VARIATION: its rows in place of the header and the scene
            const u32 vs = aa::hash(scene + head + var_row * 8191u + st.s.v[aa::FMute] * 127u) | 4u;
            if (all || st.head_sig[pic] != vs) { paint_variation(c); st.head_sig[pic] = vs; st.scene_sig[pic] = 0; }
        } else
        if (all || st.head_sig[pic] != head) {
            op1f_paint_box(c, 0, 0, 480, HEAD_BOTTOM, PBLACK);
            paint_header(c, shift);
            st.head_sig[pic] = head;
            if (v == (u32)VIEW_MORPH || v == (u32)VIEW_LIGHTS || v == (u32)VIEW_CITY || v == (u32)VIEW_FIREWORKS) st.scene_sig[pic] = 0;   // (the sky views reach up behind the header: they are painted again with it)
        }
        if (page == (u32)PAGE_VAR) {}
        else if (v == (u32)VIEW_LANES) {
            if (all || st.scene_sig[pic] != scene) {
                op1f_paint_box(c, 0, SCENE_TOP, 480, SCREEN_H - SCENE_TOP, PBLACK);
                paint_lanes(c);
                st.scene_sig[pic] = scene;
            }
        } else {
            const u32 ls = v == (u32)VIEW_MORPH ? morph_sig() : v == (u32)VIEW_CITY ? city_sig((i32)st.t) : v == (u32)VIEW_FIREWORKS ? fire_sig((i32)st.t) : lights_sig((i32)st.t);
            if (all || st.scene_sig[pic] != ls) {
                if (v == (u32)VIEW_MORPH) paint_morph(c);
                else if (v == (u32)VIEW_CITY) paint_city(c, (i32)st.t);
                else if (v == (u32)VIEW_FIREWORKS) paint_fireworks(c, (i32)st.t);
                else paint_lights(c, (i32)st.t);
                st.scene_sig[pic] = ls;
            }
        }
        st.valid[pic] = helping ? 0u : 1u;
        if (help_on) paint_help(c);
        else if (tipping) paint_tip(c);
        else if (guiding) paint_guide(c);   // (11) the guide stands over the scene until its step is done (the tip stands in the picker's place while it shows; the picker comes back after)
        else if (sig_up) { if (sig_open == (u32)PICK_SAVE) paint_save_box(c); else if (sig_open == (u32)PICK_MIXER) paint_mixer_box(c); else paint_sig_picker(c); }
        else if (picking) paint_picker(c);
        else if (waiting) paint_waiting(c, now->ms);
    }
    if (++st.countdown >= (u32)LOG_PERIOD) { st.countdown = 0; say_period(); }
}
