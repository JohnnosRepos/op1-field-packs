// Anchor Arp for the OP-1 Field: a sequencer of its own (level 5 of open-field's base), the OP-XY player's anchor and
// movement arpeggiator. It changes no place of the firmware and names no address of it.
//
// What the owner meets:
//   `anchorarp` at the end of the synth's list of sequencers. Hold a chord: a sparse anchor pattern keeps the pulse on
//   the chord's low notes, a movement arpeggio fills the steps the anchor leaves free, and ratchets, mutes and octave
//   jumps vary some steps, picked by a seed so the variation repeats every loop.
//   Its page, in place of the sequencer's screen, drawn as the OP-XY's: a two-row header, then the swamp reeds in
//   colour or the lanes. The four knobs, in columns as on the OP-XY:
//     page 1:  preset   | rate  | anchor  | move       shift: hold     | steps    | a length | m length
//     page 2:  oct jump | shift | ratchet | m shape    shift: jmp type | humanize | rt type  | oct a m
//   Click any knob to change page. Holding shift shows the shift row in the header.
//   The keys: every key is a chord note but the last (top E), which clears held and latched notes. Shift + last key: the
//   next view. Shift + the key before it: a new seed. Shift + the lowest F (or the help key): help, in which a key or a
//   knob shows what it does (keys don't play); shift + any key leaves it.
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

using aa::u32;
using aa::i32;
using aa::u8;

enum { FOLDER = 0, ASK = 0, SETTLE_MS = 1000, LOG_PERIOD = 1024 };
enum { FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, TICK_LEVEL_5 = 32, KEY_LEVEL_5 = 32 };
enum { KEY_HELP = 0, CLICK_FIRST = 54, CLICK_LAST = 57 };
enum { LOW_KEY = 0, SEED_KEY = 22, LAST_KEY = 23 };
enum { FILE_MAGIC = 0x50524141u /* "AARP" */, FILE_VERSION = 2, FILE_WORDS = 8 };   // version 1: views 0 colour, 1 grey, 2 lanes
enum { VIEW_REEDS = 0, VIEW_LANES = 1 };
// The page's two bands, each painted whole when it changes: the header, one row as the OP-1's own pages, and the scene
// below it down to the bottom (the reeds' ground at GROUND, the water under it).
enum { HEAD_BOTTOM = 54, SCENE_TOP = 54, GROUND = 194, SCREEN_H = 224 };
static i32 up(i32 v) { return (v * 1229) >> 10; }   // the scene's sizes from the OP-XY's, a fifth bigger

static const char LOG_FILE[] = "op1f/anchorarp.cpp";
static const char SAVED[] = "anchorarp.bin";

// The OP-XY page's palette (gen_panel.py), and the OP-1's four knob colours for the header's marks.
#define C(hex) OP1F_COLOUR(((hex) >> 16) & 0xff, ((hex) >> 8) & 0xff, (hex) & 0xff)
static const unsigned PBLACK = C(0x000000), P1 = C(0x151515), P2 = C(0x262626), P3 = C(0x3a3a3a), P4 = C(0x5a5a5a),
                      PWHITE = C(0xffffff), PBLUE_DIM = C(0x1d4c7a), PBLUE = C(0x3d9bff), PLILAC_DIM = C(0x3d2f66),
                      PLILAC = C(0xa98bff), PORANGE_DIM = C(0x6b2e12), PORANGE = C(0xff6a2a), PGREEN_DIM = C(0x4f7a3a),
                      PGREEN = C(0xb8e070), PBROWN_DIM = C(0x7a5030), PBROWN = C(0xe09a58);
static const unsigned T_TITLE = C(0xcbcbcb), T_HELP = C(0xe0e0e0);
static const unsigned KNOB[4] = {C(0x72a2cc), C(0xcaa87e), C(0xdcdcd4), C(0xe8203c)};   // the knobs' colours as text on black

extern "C" const Op1fCard op1f_card_anchorarp OP1F_NAMED("op1f_card_anchorarp");

static void copy_settings(aa::Settings& d, const aa::Settings& s) { for (u32 i = 0; i < aa::FCount; ++i) d.v[i] = s.v[i]; }

// ---------------------------------------------------------------- shared words

static aa::Engine engine;            // changed only inside op1f_mask sections
static aa::Settings live;            // the settings the engine plays: written by the frame function inside a section
static void set_live(const aa::Settings& s) { volatile u8* d = live.v; for (u32 i = 0; i < aa::FCount; ++i) d[i] = s.v[i]; }
static volatile u32 ready;           // the first frame has read the file and set up the engine
static volatile u32 help_on;         // help: keys show their help instead of playing
static volatile u32 help_key;        // the key last pressed for help, its number + 1
static volatile u32 help_keys;       // a count of help keys and help toggles, so the frame sees a new one
static volatile u32 view;            // the page's view (Shift + last key)
static volatile u32 page;            // the knobs' page, 0 or 1 (input's)
static volatile u32 turned[16];      // knob steps by slot, totals only the input function writes
static volatile u32 last_slot, slot_turns;
static volatile u32 refused, sent;   // note calls the base refused, and took
static volatile u32 downs, ups, ups_lost;   // keys down and up taken, and ups no held key matched
static volatile u32 tape_stops;             // the tape stopped under a held or latched chord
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
static void tell(const aa::Ev& e) {   // a note on: its pitch and role into the next place, then counted
    const u32 n = anchorarp_link.head, place = n & (u32)(AA_LINK_PLACES - 1);
    anchorarp_link.pitch[place] = e.pitch;
    anchorarp_link.role[place] = e.role ? e.role : (u8)AA_ROLE_ARP;
    anchorarp_link.at[place] = anchorarp_link.pulses;
    anchorarp_link.head = n + 1u;
}
static void send(const Outbox& box) {
    for (u32 i = 0; i < box.n; ++i) {
        const aa::Ev& e = box.ev[i];
        if (e.what == aa::EvOn) tell(e);
        const int ok = e.what == aa::EvOn ? op1f_note_on(&op1f_card_anchorarp, e.pitch, e.velocity, 0)
                                          : op1f_note_off(&op1f_card_anchorarp, e.pitch, 0);
        if (ok) ++sent; else ++refused;
    }
}

// ---------------------------------------------------------------- the sequencer's calls

extern "C" int anchorarp_key(const Op1fKey* e) OP1F_NAMED("anchorarp_key");
extern "C" int anchorarp_key(const Op1fKey* e) {
    if (!ready || e->bytes < (u32)KEY_LEVEL_5 || e->note > 127u) return 0;
    const bool down = e->what == (u32)OP1F_DOWN;
    if (!down && e->what != (u32)OP1F_UP) return 0;
    const bool keys = e->from == (u32)OP1F_FROM_KEYS;
    Outbox box;
    box.n = 0;
    if (down && keys) {
        if (help_on || (e->shift && e->key == LOW_KEY)) {   // help: on with shift + lowest F; a key shows its help; shift + any key: off
            if (e->shift) { help_on = help_on ? 0u : 1u; help_key = 0; }
            else help_key = (u32)(e->key + 1);
            ++help_keys;
            return 1;                                   // its up finds no key held and is dropped
        }
        if (e->key == LAST_KEY) {
            if (e->shift) { view = view == (u32)VIEW_REEDS ? (u32)VIEW_LANES : (u32)VIEW_REEDS; return 1; }   // the other view
            u32 was = op1f_mask();                      // clear
            aa::stop(engine);
            take(box);
            op1f_unmask(was);
            send(box);
            return 1;
        }
        if (e->key == SEED_KEY && e->shift) {           // a new seed
            u32 was = op1f_mask();
            engine.seed = aa::hash(engine.seed + 0x6d2b79f5u);
            op1f_unmask(was);
            return 1;
        }
    }
    u32 was = op1f_mask();
    bool found = true;
    if (down) aa::press(engine, live, e->key, e->note, e->velocity);
    else found = aa::release(engine, live, e->key, e->note);
    take(box);
    op1f_unmask(was);
    send(box);
    if (down) ++downs; else { ++ups; if (!found) ++ups_lost; }
    return 1;
}

extern "C" void anchorarp_tick(const Op1fTick* now) OP1F_NAMED("anchorarp_tick");
extern "C" void anchorarp_tick(const Op1fTick* now) {
    if (!ready || now->bytes < (u32)TICK_LEVEL_5) return;
    Outbox box;
    const bool tape_stopped = last_clock == (u32)OP1F_CLOCK_TAPE && now->clock != (u32)OP1F_CLOCK_TAPE;
    last_clock = now->clock;
    u32 was = op1f_mask();
    if (tape_stopped && engine.running && engine.down_n == 0) {   // the tape stopped: a held or latched chord lets go
        aa::stop(engine);
        ++tape_stops;
    }
    if (now->jumped && engine.running) aa::start_loop(engine, live);   // the tape started or the clock was reset: from step 1
    aa::tick(engine, live);
    take(box);
    anchorarp_link.pulses = anchorarp_link.pulses + 1u;   // where the loop stands, for the link
    anchorarp_link.running = engine.running && engine.chord_n ? 1u : 0u;
    anchorarp_link.pos = engine.pos; anchorarp_link.sub = engine.sub; anchorarp_link.len = engine.len;
    anchorarp_link.steps = aa::steps_of(live); anchorarp_link.loops = engine.loops;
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
}

// The octave keys: the chord moves with them (0: the pack owns its notes, the base moves none).
extern "C" int anchorarp_octave(unsigned host, int steps) OP1F_NAMED("anchorarp_octave");
extern "C" int anchorarp_octave(unsigned host, int steps) {
    (void)host;
    u32 was = op1f_mask();
    aa::octave(engine, steps);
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
    if (!e->mine) return 0;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key > 3u) return 0;
        const u32 slot = (e->shift ? 8u : 0u) + page * 4u + e->key;
        turned[slot] = turned[slot] + (u32)(e->turn >> 10);
        last_slot = slot;
        ++slot_turns;
        return 1;
    }
    if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
        if (e->key >= (u32)CLICK_FIRST && e->key <= (u32)CLICK_LAST) { page = page ? 0u : 1u; return 1; }
        if (e->key == (u32)KEY_HELP) { help_on = help_on ? 0u : 1u; help_key = 0; ++help_keys; return 1; }
        return 0;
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
    u32 seen[16];
    u32 changed_at;
    u32 help_item, seen_help_keys, seen_slot_turns, help_was_on;   // help_item: 0 start, 1..24 a key, 100 + slot a knob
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
    short run_x[480], run_w[480], run_top[480];   // the far bank, in runs of one height
    u32 runs;
    u32 valid[2], head_sig[2], scene_sig[2];   // what each of the two pictures holds, for a held page
    // the plan of the steps on show, kept until what it is made from changes
    u8 plan_settings[aa::FCount], plan_chord[8];
    u32 plan_chord_n, plan_seed, plan_loops, plan_base, plan_made;
} st;

static bool same(const aa::Settings& a, const aa::Settings& b) {
    for (u32 f = 0; f < aa::FCount; ++f) if (a.v[f] != b.v[f]) return false;
    return true;
}
static void pack_settings(u32* out, const aa::Settings& s) {
    for (u32 w = 0; w < 4; ++w)
        out[w] = (u32)s.v[4 * w] | ((u32)s.v[4 * w + 1] << 8) | ((u32)s.v[4 * w + 2] << 16) | ((u32)s.v[4 * w + 3] << 24);
}
static void unpack_settings(const u32* in, aa::Settings& s) {
    for (u32 w = 0; w < 4; ++w)
        for (u32 b = 0; b < 4; ++b) s.v[4 * w + b] = (u8)(in[w] >> (8 * b));
}

static void load() {
    aa::defaults(st.s);
    st.seed = 0x1234567u;
    view = VIEW_REEDS;
    const int got = op1f_read(&op1f_card_anchorarp, FOLDER, SAVED, st.file, sizeof st.file);
    if (got == (int)sizeof st.file && st.file[0] == (u32)FILE_MAGIC && (st.file[1] == 1u || st.file[1] == (u32)FILE_VERSION)) {
        aa::Settings s;
        unpack_settings(&st.file[2], s);
        if (aa::valid(s)) {
            copy_settings(st.s, s);
            st.seed = st.file[6] ? st.file[6] : st.seed;
            view = st.file[1] == 1u ? (st.file[7] == 2u ? (u32)VIEW_LANES : (u32)VIEW_REEDS) : (st.file[7] == (u32)VIEW_LANES ? (u32)VIEW_LANES : (u32)VIEW_REEDS);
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
    st.file[6] = st.seed;
    st.file[7] = view;
    copy_settings(st.tried, st.s);
    st.tried_seed = st.seed;
    st.tried_view = view;
    const int answer = op1f_write(&op1f_card_anchorarp, FOLDER, SAVED, st.file, sizeof st.file);
    if (answer != (int)sizeof st.file) op1f_log(2, LOG_FILE, 3, "anchorarp: anchorarp.bin could not be written (answer %d)", answer);
}

// The knobs' steps since the last frame, applied: the preset knob loads a preset, every other knob moves its setting.
static void apply_knobs() {
    for (u32 slot = 0; slot < 16; ++slot) {
        const u32 now = turned[slot];
        const i32 d = (i32)(now - st.seen[slot]);
        st.seen[slot] = now;
        if (!d) continue;
        const u32 f = aa::kSlot[slot];
        const i32 n = (i32)aa::kFieldN[f];
        i32 v = (i32)st.s.v[f] + d;
        v = v < 0 ? 0 : v > n - 1 ? n - 1 : v;
        if ((u32)v == st.s.v[f]) continue;
        if (f == aa::FPreset) {
            const u8 hold = st.s.v[aa::FHold];
            aa::preset_into(st.s, (u32)v);
            st.s.v[aa::FHold] = hold;
            st.seed = aa::preset_seed((u32)v);
        } else {
            st.s.v[f] = (u8)v;
        }
    }
}

// ---------------------------------------------------------------- painting

static i32 clampi(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }

static void outline(void* c, i32 x, i32 y, i32 w, i32 h, i32 pen, unsigned colour);

// The header, one row as the OP-1's own pages: each knob's title in its colour, its value large under it; the shift
// row while shift is held. Two marks at the right: the page.
static void paint_header(void* c, bool shift) {
    for (u32 k = 0; k < 4; ++k) {
        const u32 slot = (shift ? 8u : 0u) + page * 4u + k, f = aa::kSlot[slot];
        const i32 mid = 60 + 120 * (i32)k;
        u32 n = aa::put_text(st.text2, 0, sizeof st.text2, aa::kTitle[f]);
        for (u32 i = 0; i < n; ++i) if (st.text2[i] >= 'a' && st.text2[i] <= 'z') st.text2[i] = (char)(st.text2[i] - 32);   // RATE
        gfx::text_centre(c, aa::kInter13, mid, 17, st.text2, KNOB[k]);
        aa::caption(st.text, sizeof st.text, st.s, f);
        const bool changed = aa::tweaked(st.s, f);
        gfx::fit(aa::kInter24, st.text, changed ? 100 : 112);
        if (changed) { n = 0; while (st.text[n]) ++n; aa::put_text(st.text, n, sizeof st.text, "*"); }
        gfx::text_centre(c, aa::kInter24, mid, 45, st.text, PWHITE);
    }
    // the page: two squares stacked at the right edge, the page in hand filled white, the other an outline
    for (u32 pg = 0; pg < 2; ++pg) {   // numbered: 1 above 2
        const i32 y = 9 + 19 * (i32)pg;
        const char num[2] = {(char)('1' + pg), 0};
        if (pg == page) { op1f_paint_box(c, 464, y, 14, 14, PWHITE); gfx::text_centre(c, aa::kInter10, 471, y + 11, num, PBLACK); }
        else { outline(c, 464, y, 14, 14, 1, P4); gfx::text_centre(c, aa::kInter10, 471, y + 11, num, P4); }
    }
}

// What each of the sixteen steps on show holds (a chord of C E G stands in when none is held, so the pattern shows).
struct Step { u8 section, reps, jumped, index; };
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
    for (u32 i = 0; i < 16; ++i) { steps_shown[i].section = 2; steps_shown[i].reps = 0; steps_shown[i].jumped = 0; steps_shown[i].index = 0; }
    for (u32 pos = 0; pos < steps && pos < window_base + 16u; ++pos) {
        const aa::StepPlan p = aa::plan_step(chord, n, st.seed_now, st.loops, st.s, pos, moves, rng, walk, last_anchor, n >= 2);
        if (p.section == 0) last_anchor = (u32)aa::fold(p.pitch);
        if (pos < window_base) continue;
        Step& s = steps_shown[pos - window_base];
        s.section = p.section; s.reps = p.reps; s.jumped = p.jumped; s.index = p.index;
    }
}

static u32 width_class(u32 len_choice) { const u32 p = aa::kLenPct[len_choice]; return p == 0 || p >= 150 ? 2 : p <= 50 ? 0 : 1; }
static const i32 kHeadScale[3] = {768, 1024, 1382};
static const i32 kBarScale[3] = {614, 819, 1024};
static const i32 kBladeHalf16[3] = {21, 32, 48};   // a blade's half width at its foot, sixteenths of a pixel (1.3, 2, 3 px)

// The swamp's ground: the sky down to the far bank, the bank down to the water, a run of equal height at a time.
static void paint_swamp_ground(void* c) {
    for (u32 r = 0; r < st.runs; ++r) {
        const i32 x = st.run_x[r], w = st.run_w[r], top = st.run_top[r];
        op1f_paint_box(c, x, SCENE_TOP, w, top - SCENE_TOP, PBLACK);
        op1f_paint_box(c, x, top, w, GROUND - top, P1);
    }
}

static gfx::Shape shape;
static gfx::Place where;

// A reed's lean now, in tenths of a degree, in steps of half a degree (so a held page draws it again only when it moves).
static i32 reed_tilt(u32 i, const Step& sp, i32 t) {
    const i32 gust = st.gust[i];
    const i32 age = ((255 - gust) * 2008) >> 8;                                             // ms since it played
    const i32 swing = gust ? (gfx::sine((age * 3520) >> 10) * gust * 257) >> 16 : 0;        // Q10
    const i32 sway = (gfx::sine(((t * 3349) >> 10) + (i32)i * 400) * 17) >> 10;             // tenths of a degree
    const i32 tilt = sp.section == 0 ? sway + ((swing * 200) >> 10) : ((sway * 3) >> 1) + ((swing * 290) >> 10);
    return ((tilt + 1000) * 205 >> 10) * 5 - 1000;                                         // to a multiple of 5
}

// One reed: a cattail for an anchor note, grass blades for a movement note, a stub for a rest. It sways, and bends in a
// gust as it plays.
static void paint_reed(void* c, u32 i, const Step& sp, bool here, bool colour, i32 tilt_now) {
    const i32 x16 = (52 << 4) + (i32)i * 424, y16 = GROUND << 4;   // 26.5 px apart
    const bool a = sp.section == 0, m = sp.section == 1, mute = sp.reps == 0, rat = sp.reps > 1, jump = sp.jumped != 0;
    const bool lit = here || st.glow[i] > 160;
    const i32 pitch = jump ? 8 : (i32)(sp.index & 7u);
    if (a) {
        const i32 tilt = tilt_now;
        i32 h = mute ? 20 : 46 + pitch * 5;
        if (!mute && h > 100 - (i32)sp.reps * 12) h = 100 - (i32)sp.reps * 12;
        const unsigned stalk = mute ? P2 : colour ? (lit ? PGREEN : PGREEN_DIM) : (lit ? PWHITE : P4);
        gfx::set_place(where, x16, y16, up((h * 655) >> 6), tilt);   // h / 100, Q10
        gfx::begin(shape);   // the stalk and its leaf, authored 100 px tall
        gfx::put(shape, where, -21, 0);
        gfx::quad(shape, where, -21, 0, 32, -800, -19, -1600);
        gfx::put(shape, where, 19, -1600);
        gfx::quad(shape, where, 19, -1600, 70, -800, 21, 0);
        gfx::move(shape);
        gfx::put(shape, where, 0, -480);
        gfx::quad(shape, where, 0, -480, -160, -880, -208, -1152);
        gfx::quad(shape, where, -208, -1152, -96, -896, 16, -544);
        gfx::end(shape);
        gfx::fill(c, shape, stalk);
        const i32 s = gfx::sine(tilt), co = gfx::cosine(tilt);
        const unsigned head = colour ? (rat ? (lit ? PORANGE : PORANGE_DIM) : (lit ? PBROWN : PBROWN_DIM)) : (lit ? PWHITE : P4);
        const u32 wa = width_class(st.s.v[aa::FALen]);
        for (u32 r = 0; !mute && r < sp.reps; ++r) {   // a cattail head for each hit
            const i32 d = up(h + 10 + (i32)r * 12);
            gfx::set_place(where, x16 + ((d * s) >> 6), y16 - ((d * co) >> 6), up(kHeadScale[wa]), tilt);
            gfx::begin(shape);
            gfx::put(shape, where, -56, -96); gfx::put(shape, where, 56, -96); gfx::put(shape, where, 56, 96); gfx::put(shape, where, -56, 96);
            gfx::end(shape);
            gfx::fill(c, shape, head);
        }
        if (jump) {
            i32 d = up(h + 10 + (i32)sp.reps * 12);
            if (d > GROUND - SCENE_TOP - 8) d = GROUND - SCENE_TOP - 8;   // the bud stays under the header (a held page keeps it as it was)
            gfx::ellipse(c, x16 + ((d * s) >> 6), y16 - ((d * co) >> 6), 42, 42, 0, colour ? (lit ? PORANGE : PORANGE_DIM) : (lit ? PWHITE : P4));
        }
    } else if (m) {
        const i32 tilt = tilt_now;
        const i32 h = 30 + pitch * 5;
        const u32 wm = width_class(st.s.v[aa::FMLen]);
        const i32 hw = kBladeHalf16[wm];
        const unsigned blade = colour ? (rat ? (lit ? PORANGE : PORANGE_DIM) : (lit ? PGREEN : PGREEN_DIM)) : (lit ? PWHITE : P4);
        for (u32 r = 0; !mute && r < sp.reps; ++r) {   // a blade for each hit, fanned
            const i32 fan = ((i32)r * 2 - (i32)sp.reps + 1) * 80;
            gfx::set_place(where, x16, y16, up((h * 1092) >> 6), tilt + fan);   // h / 60, Q10
            gfx::begin(shape);   // authored 60 px tall
            gfx::put(shape, where, -hw, 0);
            gfx::quad(shape, where, -hw, 0, 64 - hw / 2, -576, 48, -960);
            gfx::quad(shape, where, 48, -960, 64 + hw / 2, -576, hw, 0);
            gfx::end(shape);
            gfx::fill(c, shape, blade);
        }
        if (mute) { op1f_paint_box(c, (x16 >> 4) - 1, GROUND - 8, 2, 8, colour ? PORANGE_DIM : P3); gfx::box_add((x16 >> 4) - 1, GROUND - 8, (x16 >> 4) + 1, GROUND); }
        if (jump) {
            const i32 s = gfx::sine(tilt), co = gfx::cosine(tilt), d = up(h + 5);
            gfx::ellipse(c, x16 + ((d * s) >> 6), y16 - ((d * co) >> 6), 42, 42, 0, colour ? (lit ? PORANGE : PORANGE_DIM) : (lit ? PWHITE : P4));
        }
    } else {
        op1f_paint_box(c, (x16 >> 4) - 1, GROUND - 8, 2, 8, P2);   // a stub
        gfx::box_add((x16 >> 4) - 1, GROUND - 8, (x16 >> 4) + 1, GROUND);
    }
}

// The background of the scene inside a box (sky, bank), as paint_swamp paints it; the water is its own band.
static void restore(void* c, i32 x0, i32 y0, i32 x1, i32 y1) {
    if (y0 < SCENE_TOP) y0 = SCENE_TOP;
    if (y1 > GROUND) y1 = GROUND;
    if (x0 < 0) x0 = 0;
    if (x1 > 480) x1 = 480;
    if (x0 >= x1 || y0 >= y1) return;
    for (u32 r = 0; r < st.runs; ++r) {
        i32 a = st.run_x[r], b = a + st.run_w[r];
        if (b <= x0 || a >= x1) continue;
        if (a < x0) a = x0;
        if (b > x1) b = x1;
        const i32 top = st.run_top[r];
        if (y0 < top) op1f_paint_box(c, a, y0, b - a, (y1 < top ? y1 : top) - y0, PBLACK);
        if (y1 > top) { const i32 ya = y0 > top ? y0 : top; op1f_paint_box(c, a, ya, b - a, y1 - ya, P1); }
    }
}
static void paint_water(void* c, bool colour, i32 t) {
    op1f_paint_box(c, 0, GROUND, 480, SCREEN_H - GROUND, colour ? P1 : PBLACK);
    for (u32 d = 0; d < 8; ++d) {
        const i32 x = (i32)aa::umod(d * 61u + (((u32)t * 1093u) >> 16), 500u) - 10, y = GROUND + 5 + (i32)(d & 3u) * 6;   // t / 60
        op1f_paint_box(c, x, y, 18, 1, colour ? PBLUE_DIM : P2);
    }
    for (u32 g = 0; g < 6; ++g) {
        const i32 x = (i32)aa::umod(g * 83u + (((u32)t * 1638u) >> 16), 480u), y = GROUND + 3 + (i32)aa::umod(g * 7u, 24u);   // t / 40
        op1f_paint_box(c, x, y, 4, 1, colour ? PBLUE : P4);
    }
    for (u32 r = 0; r < 4; ++r) {
        if (st.rip_age[r] < 0 || st.rip_age[r] >= 400) continue;
        const i32 grow = 512 + ((st.rip_age[r] * 3932) >> 10);   // Q10: 0.5 to 2 times its 12 px
        gfx::ellipse(c, st.rip_x[r] << 4, (GROUND + 5) << 4, (96 * grow) >> 10, (29 * grow) >> 10, 10, colour ? PBLUE : P4);
    }
    const u32 steps = aa::steps_of(st.s);
    if (steps > 16) {   // a loop longer than 16 steps: a mark for each 16, the one on show lit
        const u32 bars = (steps + 15u) >> 4;
        for (u32 b = 0; b < bars; ++b)
            op1f_paint_box(c, 470 - 10 * (i32)(bars - 1u - b), SCREEN_H - 7, 7, 3, b == (window_base >> 4) ? PWHITE : P4);
    }
}

enum { OBJECTS = 17, FIREFLY = 16 };   // the sixteen reeds, then the firefly
static struct { u32 sig[2][OBJECTS]; i32 box[2][OBJECTS][4]; u32 water[2]; } held;

static void firefly_at(i32 t, i32& fx16, i32& fy16) {
    const u32 now = st.running ? st.played - window_base : 0;
    // How far through the step playing: between a step's last pulse and the next step's first, the engine already counts
    // the next step (pos) while the one played is still the old one, and the firefly stays at the old step's end.
    i32 frac = st.running && st.len && st.sub < st.len ? (i32)aa::udiv(st.sub * 1024u, st.len) : 0;
    if (st.running && st.pos != st.played) frac = 1024;
    fx16 = (52 << 4) + ((((i32)now * 1024 + frac) * 424) >> 10);   // 26.5 px a step
    fy16 = ((SCENE_TOP + 22) << 4) + ((gfx::sine((t * 970) >> 10) * 80) >> 10) + ((gfx::sine((t * 2169) >> 10) * 32) >> 10);
}

// The reeds. With `whole` everything is painted; otherwise (a held picture) only the objects whose look changed since
// this picture was last painted, each over its own patch of background, and anything whose box meets a patch.
static void paint_reeds(void* c, bool colour, i32 t, u32 pic, bool whole) {
    const u32 steps = aa::steps_of(st.s);
    u32 sig[OBJECTS];
    i32 tilt[OBJECTS];
    i32 fx16, fy16;
    firefly_at(t, fx16, fy16);
    const u32 wa = width_class(st.s.v[aa::FALen]), wm = width_class(st.s.v[aa::FMLen]);
    for (u32 i = 0; i < 16; ++i) {
        const Step& sp = steps_shown[i];
        const bool shown = window_base + i < steps;
        tilt[i] = shown ? reed_tilt(i, sp, t) : 0;
        const bool lit = st.running && window_base + i == st.played ? true : st.glow[i] > 160;
        sig[i] = shown ? aa::hash(((u32)(tilt[i] + 4000) << 12) ^ ((u32)sp.section << 8) ^ ((u32)sp.reps << 4) ^ (sp.jumped ? 2u : 0u) ^
                                   (lit ? 1u : 0u) ^ ((u32)(sp.index & 7u) << 16) ^ ((wa * 3u + wm) << 20) ^ (colour ? 1u << 26 : 0u))
                       : 0x5eedu;
    }
    sig[FIREFLY] = aa::hash(((u32)(fx16 >> 2) << 16) ^ (u32)(fy16 >> 2));
    const u32 water = aa::hash(window_base * 7u + aa::steps_of(st.s) * 977u + (((u32)t * 1093u) >> 16) * 31u + (((u32)t * 1638u) >> 16) + (colour ? 7u : 0u) +
                               (u32)(st.rip_age[0] < 400 ? st.rip_age[0] >> 4 : 99) * 131u + (u32)(st.rip_age[1] < 400 ? st.rip_age[1] >> 4 : 99) * 137u +
                               (u32)(st.rip_age[2] < 400 ? st.rip_age[2] >> 4 : 99) * 139u + (u32)(st.rip_age[3] < 400 ? st.rip_age[3] >> 4 : 99) * 149u);
    bool redo[OBJECTS];
    if (whole) {
        paint_swamp_ground(c);
        for (u32 i = 0; i < OBJECTS; ++i) redo[i] = true;
    } else {
        for (u32 i = 0; i < OBJECTS; ++i) redo[i] = sig[i] != held.sig[pic][i];
        for (bool grew = true; grew;) {   // what meets a patch to be cleared is drawn again too
            grew = false;
            for (u32 i = 0; i < OBJECTS; ++i) {
                if (!redo[i]) continue;
                const i32* a = held.box[pic][i];
                for (u32 j = 0; j < OBJECTS; ++j) {
                    if (redo[j]) continue;
                    const i32* b = held.box[pic][j];
                    if (a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3]) { redo[j] = true; grew = true; }
                }
            }
        }
        for (u32 i = 0; i < OBJECTS; ++i) if (redo[i]) restore(c, held.box[pic][i][0], held.box[pic][i][1], held.box[pic][i][2], held.box[pic][i][3]);
    }
    if (whole || water != held.water[pic]) { paint_water(c, colour, t); held.water[pic] = water; }
    for (u32 i = 0; i < 16; ++i) {
        if (!redo[i]) continue;
        gfx::box_reset();
        if (window_base + i < steps) paint_reed(c, i, steps_shown[i], st.running && window_base + i == st.played, colour, tilt[i]);
        held.box[pic][i][0] = gfx::g_bx0; held.box[pic][i][1] = gfx::g_by0; held.box[pic][i][2] = gfx::g_bx1; held.box[pic][i][3] = gfx::g_by1;
        held.sig[pic][i] = sig[i];
    }
    if (redo[FIREFLY]) {   // the playhead: a firefly drifting over the reeds, as far through its step as the player is
        gfx::box_reset();
        gfx::ellipse(c, fx16, fy16, 112, 112, 0, P2);
        gfx::ellipse(c, fx16, fy16, 32, 32, 0, PWHITE);
        held.box[pic][FIREFLY][0] = gfx::g_bx0; held.box[pic][FIREFLY][1] = gfx::g_by0;
        held.box[pic][FIREFLY][2] = gfx::g_bx1; held.box[pic][FIREFLY][3] = gfx::g_by1;
        held.sig[pic][FIREFLY] = sig[FIREFLY];
    }
}

static void paint_lanes(void* c) {
    enum { A_TOP = 64, M_TOP = 130, CELL_H = 54 };
    gfx::text(c, aa::kInter13, 4, A_TOP + 32, "A", PBLUE);
    gfx::text(c, aa::kInter13, 4, M_TOP + 32, "M", PLILAC);
    const u32 steps = aa::steps_of(st.s);
    const u32 wa = width_class(st.s.v[aa::FALen]), wm = width_class(st.s.v[aa::FMLen]);
    for (u32 i = 0; i < 16; ++i) {
        if (window_base + i >= steps) continue;
        const Step& sp = steps_shown[i];
        const bool here = st.running && window_base + i == st.played;
        const bool a = sp.section == 0, m = sp.section == 1, mute = sp.reps == 0, rat = sp.reps > 1, jump = sp.jumped != 0;
        const i32 x = 26 + 28 * (i32)i;
        const unsigned empty = here ? P3 : P1;
        op1f_paint_box(c, x, A_TOP, 24, CELL_H, a ? (mute ? PORANGE_DIM : here ? PBLUE : PBLUE_DIM) : empty);
        op1f_paint_box(c, x, M_TOP, 24, CELL_H, m ? (mute ? PORANGE_DIM : here ? PLILAC : PLILAC_DIM) : empty);
        const i32 rise = (i32)(sp.index & 7u) * 5;
        if ((a || m) && !mute) {
            const i32 w = (24 * kBarScale[a ? wa : wm]) >> 10, h = (5 * kBarScale[a ? wa : wm]) >> 10;
            const i32 top = a ? A_TOP : M_TOP;
            const i32 y = jump ? top + 2 : top + CELL_H - 8 - rise;
            op1f_paint_box(c, x, y, w, h < 2 ? 2 : h, rat || jump ? PORANGE : here ? PWHITE : a ? PBLUE : PLILAC);
        }
        for (u32 r = 0; rat && r < sp.reps; ++r)   // a ratchet: a dot for each hit, under its cell
            gfx::ellipse(c, (x + 4 + 5 * (i32)r) << 4, ((a ? A_TOP : M_TOP) + CELL_H + 4) << 4, 26, 26, 0, PORANGE);
    }
    if (st.running) op1f_paint_box(c, 26 + 28 * (i32)(st.played - window_base), M_TOP + CELL_H + 10, 24, 3, PWHITE);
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

static void paint_help(void* c) {
    const aa::HelpText* h = &aa::kHelpStart;
    const u32 item = st.help_item;
    if (item >= 1 && item <= 24) h = item == 1 ? &aa::kHelpLowF : item == SEED_KEY + 1u ? &aa::kHelpSeed : item == LAST_KEY + 1u ? &aa::kHelpClear : &aa::kHelpNote;
    else if (item >= 100 && item < 116) h = &aa::kHelpKnob[aa::kSlot[item - 100]];
    darken(c);
    const i32 bx = 50, by = 41;
    op1f_paint_box(c, bx, by, 380, 136, PBLACK);
    outline(c, bx, by, 380, 136, 2, PORANGE);
    gfx::text(c, aa::kInter14, bx + 14, by + 22, h->title, PORANGE);
    for (u32 l = 0; l < 4; ++l) if (h->line[l][0]) gfx::text(c, aa::kInter13, bx + 14, by + 46 + 18 * (i32)l, h->line[l], T_HELP);
    // the way out, down the right: "Shift + any key" boxed, an arrow, EXIT
    const i32 ox = bx + 306, oy = by + 22, mid = ox + 32;
    outline(c, ox, oy, 64, 36, 1, PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 16, "Shift +", PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 29, "any key", PORANGE);
    op1f_paint_line(c, mid, oy + 41, mid, oy + 59, 1, PORANGE);
    op1f_paint_line(c, mid - 4, oy + 55, mid, oy + 59, 1, PORANGE);
    op1f_paint_line(c, mid + 4, oy + 55, mid, oy + 59, 1, PORANGE);
    outline(c, ox + 8, oy + 64, 48, 20, 1, PORANGE);
    gfx::text_centre(c, aa::kInter10, mid, oy + 78, "EXIT", PORANGE);
    if (item >= 100 && item < 116) {   // a knob: where it is now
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
}

static void start() {
    st.started = 1;
    load();
    copy_settings(st.tried, st.s);
    st.tried_seed = st.seed;
    st.tried_view = view;
    for (u32 i = 0; i < 16; ++i) st.seen[i] = turned[i];
    st.seen_help_keys = help_keys;
    st.seen_slot_turns = slot_turns;
    for (u32 r = 0; r < 4; ++r) { st.rip_age[r] = 100000; st.rip_x[r] = 0; }
    st.last_step = 0xffffffffu;
    // The far bank: 136 - 6 sin(x/70 + 1) - 4 sin(x/23), x in pixels, angles in radians (573 tenths of a degree each).
    st.runs = 0;
    for (u32 x = 0; x < 480; ++x) {
        const i32 a1 = (i32)aa::udiv(x * 5730u, 700u) + 573, a2 = (i32)aa::udiv(x * 5730u, 230u);
        const short top = (short)(GROUND - 14 - ((6 * gfx::sine(a1) + 4 * gfx::sine(a2)) >> 10));
        if (st.runs && st.run_top[st.runs - 1] == top) { ++st.run_w[st.runs - 1]; continue; }
        st.run_x[st.runs] = (short)x; st.run_w[st.runs] = 1; st.run_top[st.runs] = top; ++st.runs;
    }
    op1f_log(3, LOG_FILE, 6, "anchorarp: started; the bank in %u runs; held pages offered: %u", st.runs, op1f_hold_1);
    u32 was = op1f_mask();
    aa::init(engine, st.seed);
    set_live(st.s);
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
    copy_settings(st.before, st.s);
    const u32 seed_before = st.seed;
    apply_knobs();
    // help: what it shows
    if (help_on && !st.help_was_on) { st.help_item = 0; st.seen_slot_turns = slot_turns; }
    st.help_was_on = help_on;
    if (help_keys != st.seen_help_keys) { st.seen_help_keys = help_keys; st.help_item = help_key; }
    if (slot_turns != st.seen_slot_turns) { st.seen_slot_turns = slot_turns; st.help_item = 100u + (last_slot & 15u); }
    const bool changed = !same(st.before, st.s), reseeded = st.seed != seed_before;
    u32 was = op1f_mask();
    if (changed) set_live(st.s);
    if (reseeded) engine.seed = st.seed;
    else st.seed = engine.seed;                          // shift + the key before last rolls it in the engine
    st.chord_n = engine.chord_n;
    for (u32 i = 0; i < 8; ++i) st.chord[i] = engine.chord[i];
    st.seed_now = engine.seed;
    st.loops = engine.loops;
    st.played = engine.played_pos;
    st.running = engine.running;
    st.sub = engine.sub;
    st.len = engine.len;
    st.pos = engine.pos;
    op1f_unmask(was);
    if (changed || st.seed != seed_before) st.changed_at = now->ms;
    const bool on_page = now->page == &op1f_card_anchorarp;
    if ((!same(st.s, st.tried) || st.seed != st.tried_seed || view != st.tried_view) && !now->disk &&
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
    if (on_page && now->canvas != 0) {
        void* c = now->canvas;
        plan_window();
        const bool fresh = st.running && st.played != st.last_step;
        st.last_step = st.running ? st.played : 0xffffffffu;
        if (fresh) {
            const u32 i = st.played - window_base;
            if (i < 16 && steps_shown[i].section != 2 && steps_shown[i].reps) {
                st.glow[i] = 255; st.gust[i] = 255;
                const u32 r = st.rip_next & 3u;
                st.rip_x[r] = 52 + (i32)((i * 53u) >> 1);
                st.rip_age[r] = 0;
                st.rip_next = (r + 1) & 3u;
            }
        }
        const bool shift = now->shift != 0;
        const u32 v = view, pic = op1f_frame_picture(now) & 1u;
        // A held page: the base keeps the picture, and each band is painted again only when what it shows has changed
        // since this picture was last painted (two frames ago). Help paints everything every frame and holds nothing.
        const bool helping = help_on != 0;
        if (!helping) op1f_page_hold(&op1f_card_anchorarp, 0);
        if (helping || !op1f_frame_held(now)) st.valid[pic] = 0;
        if (helping) st.valid[pic ^ 1u] = 0;
        u32 head = aa::hash(page * 2u + (shift ? 1u : 0u));
        for (u32 f = 0; f < aa::FCount; ++f) head = aa::hash(head + st.s.v[f]);
        u32 scene = aa::hash(head + st.chord_n * 977u + st.running * 31u + st.played * 7919u + st.loops * 131u + st.seed_now + v * 65537u);
        for (u32 i = 0; i < st.chord_n && i < 8; ++i) scene = aa::hash(scene + st.chord[i]);
        scene |= 2u;   // never 1: the reeds' mark
        const bool all = !st.valid[pic];
        if (all || st.head_sig[pic] != head) {
            op1f_paint_box(c, 0, 0, 480, HEAD_BOTTOM, PBLACK);
            paint_header(c, shift);
            st.head_sig[pic] = head;
        }
        if (v == (u32)VIEW_LANES) {
            if (all || st.scene_sig[pic] != scene) {
                op1f_paint_box(c, 0, SCENE_TOP, 480, SCREEN_H - SCENE_TOP, PBLACK);
                paint_lanes(c);
                st.scene_sig[pic] = scene;
            }
        } else {
            paint_reeds(c, true, (i32)st.t, pic, all || st.scene_sig[pic] != 1u);   // only what moved, on a held picture
            st.scene_sig[pic] = 1u;
        }
        st.valid[pic] = helping ? 0u : 1u;
        if (helping) paint_help(c);
    }
    if (++st.countdown >= (u32)LOG_PERIOD) { st.countdown = 0; say_period(); }
}
