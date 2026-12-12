// Dragonfly for the OP-1 Field: a synth engine of its own (levels 9 and 10 of open-field's base) made for arpeggios,
// and for Anchor Arp above all. It changes no place of the firmware and names no address of it.
//
// What the owner meets:
//   `dragonfly` in the unit's list of engines (shift + T1 on a synth sound), among the unit's own engines by name, and
//   a folder `dragonfly` of four sounds in the sound list (after the next start).
//   T1 shows its page in the OP-1's own style: one header row with the four knobs' names in their colours and their
//   values large, the preset's name, and a small swamp: anchor notes ripple the water, movement notes send the
//   dragonfly flitting.
//   The knobs: blue picks a preset (129, in eight kinds: bass, lead, pluck, arp, pad, keys, bell, fx; each of an era: classic, pioneers, modern), shown by number in the header and
//   by name below it; picking one puts every other knob back in the middle, where it plays the preset as made. Second:
//   cutoff, third: resonance, red: morph (one knob moving several settings at once, as each preset has it set: from
//   darker, softer and tighter on the left to brighter, harder and wider on the right). With shift: split, sweep, accent, pan (mono in the middle; right of it ping-pong,
//   left of it random: how far from the middle is how many notes leave the middle; see place_of).
//   With Anchor Arp 9 on the same unit, Dragonfly reads which of Anchor Arp's notes is which (anchor, movement,
//   ratchet, jump) and where its loop stands: split voices anchor and movement notes apart, accent squelches ratchets
//   and jumps, sweep opens the filter over four loops and closes it over the next four. Without it, sweep follows an
//   eight-bar clock of its own, and hard notes take half the accent.
//
// The threads. render (synth.h) runs on the audio thread, one voice at a time; everything of a note lives in the voice
// memory it is handed. It reads Anchor Arp's link (single words) and leaves for the page a few single words: the last
// note's pitch and role, a count of notes, the tempo. The input function counts the blue knob's steps; the frame
// function turns them into a preset, puts the other knobs back, works out the sweep and paints the page.
//
// No runtime: nothing divides by / or % but by powers of two (df::udiv), no struct is copied whole.

#include "build_r6e_card.h"
#include "synth.h"
#include "aalink.h"
#include "gfx.h"

using df::u32;
using df::i32;
using df::u8;

enum { ASK = 0, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, BLOCK_LEVEL_9 = 52 };
static const char LOG_FILE[] = "op1f/dragonfly.cpp";

extern "C" const Op1fCard op1f_card_dragonfly OP1F_NAMED("op1f_card_dragonfly");
extern "C" int op1f_extra_engine_twice(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_extra_engine_twice") __attribute__((weak));
// Anchor Arp's link: weak, so Dragonfly runs without Anchor Arp (or with one older than 8): the address is then 0.
extern "C" AaLink anchorarp_link OP1F_NAMED("anchorarp_link") __attribute__((weak));

static const AaLink* link() {
    const AaLink* l = &anchorarp_link;
    if (l == 0 || l->bytes < (u32)sizeof(AaLink) || l->version != (u32)AA_LINK_VERSION) return 0;
    return l;
}

// ---------------------------------------------------------------- the audio thread

static volatile u32 sweep_word;          // where the sweep stands, 0..32767: the frame function's
static volatile u32 beat_frames;         // frames of 88,200 a beat, from the last block's period: render's
static volatile u32 notes_begun, last_pitch, last_role;   // for the page: render's
static u32 pong, pong_share, pan_rng = 0x2545f491u;   // the walk's step, the share's running sum, a random word (render's)
// The ping-pong walk: half right, right, half right, half left, left, half left, a step for each note sent out.
static const i32 PONG_WALK[6] = {16384, 32767, 16384, -16384, -32767, -16384};

// Where a note goes in the stereo field. pan (the knob, 0..100): 50 mono; above it ping-pong, below it random, the
// distance from the middle the share of notes that leave the middle (100 or 0: every note). Ping-pong sends its share
// evenly (a running sum), each to the walk's next step; random gives each note that chance of a place anywhere.
// Anchor Arp's anchor notes stay in the middle.
static i32 place_of(i32 pan, u32 role) {
    if ((role & (u32)df::RLinked) && !(role & (u32)df::RMove)) return 0;
    const i32 off = df::clampi(pan, 0, 100) - 50;
    if (off > 0) {
        pong_share += (u32)(off * 2);
        if (pong_share < 100u) return 0;
        pong_share -= 100u;
        pong = pong >= 5u ? 0u : pong + 1u;
        return PONG_WALK[pong];
    }
    if (off < 0) {
        pan_rng = pan_rng * 1664525u + 1013904223u;
        if ((i32)(((pan_rng >> 16) * 100u) >> 16) >= -off * 2) return 0;   // a chance in a hundred
        return (i32)((pan_rng & 0xffffu)) - 32768;
    }
    return 0;
}
static u32 taken[AA_LINK_PLACES];        // the link's places already matched to a voice, as head + 1 (render's)

using df::mod12;

// The role of a note that began on a voice playing `step`: the newest place of the link, sent no more than half a beat
// ago and not yet matched, whose pitch is the note's (or, failing that, the same note in another octave: the sound's
// octave setting moves what the engine plays). 0 for a note that was not Anchor Arp's.
static u32 role_of(u32 step) {
    const AaLink* l = link();
    if (!l) return 0;
    const i32 note = (df::note_of(step) + 128) >> 8;
    const u32 head = l->head, now = l->pulses;
    i32 best = -1;
    u32 best_exact = 0;
    for (u32 back = 1; back <= (u32)AA_LINK_PLACES && back <= head; ++back) {
        const u32 n = head - back, place = n & (u32)(AA_LINK_PLACES - 1);
        if (taken[place] == n + 1u) continue;
        if (now - l->at[place] > 48u) continue;
        const i32 pitch = (i32)l->pitch[place];
        if (pitch == note) { best = (i32)place; best_exact = n + 1u; break; }
        if (best < 0 && mod12(pitch - note) == 0) { best = (i32)place; best_exact = n + 1u; }
    }
    if (best < 0) return 0;
    taken[best] = best_exact;
    return (u32)l->role[best] | (u32)df::RLinked;
}

extern "C" void dragonfly_render(const Op1fVoiceBlock* now) OP1F_NAMED("dragonfly_render");
extern "C" void dragonfly_render(const Op1fVoiceBlock* now) {
    i32* out = now->out;
    df::Voice* v = (df::Voice*)now->state;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || v == 0) {
        for (u32 k = 0; k < 2u * (u32)df::FRAMES; ++k) out[k] = 0;
        return;
    }
    u32 events = 0, role = 0;
    i32 side = 0;
    if (now->events & (u32)OP1F_VOICE_FRESH) events |= (u32)df::EvFresh;
    if (now->events & (u32)OP1F_VOICE_ENDS) events |= (u32)df::EvEnds;
    if (now->events & (u32)OP1F_VOICE_BEGINS) {
        events |= (u32)df::EvBegins;
        role = role_of(now->step);
        last_pitch = (u32)((df::note_of(now->step) + 128) >> 8);
        last_role = role;
        side = place_of(now->values[df::PPan], role);
        notes_begun = notes_begun + 1u;
    }
    if (now->period) beat_frames = ((now->period >> 10) * 192u) >> 8;
    df::render(*v, now->values, now->step, now->velocity, events, now->period, role, (i32)sweep_word, now->voice, side, out);
}

// On the display thread, the frame after a voice is handed over: its memory cleared.
extern "C" void dragonfly_reset(unsigned slot, unsigned voice, void* state) OP1F_NAMED("dragonfly_reset");
extern "C" void dragonfly_reset(unsigned slot, unsigned voice, void* state) {
    (void)slot;
    if (state) df::voice_clear(*(df::Voice*)state, voice + 1u);
}

static volatile u32 shown_where, shown_how;
extern "C" void dragonfly_shown(unsigned where, unsigned how) OP1F_NAMED("dragonfly_shown");
extern "C" void dragonfly_shown(unsigned where, unsigned how) { shown_where = where; shown_how = how; }

// ---------------------------------------------------------------- the knobs

static volatile u32 preset_turns;        // the blue knob's steps, a running total (input's)
static volatile u32 preset_turned;       // a count of turns, so the frame sees a new one
static volatile u32 shift_down, shift_used, shift_latched;   // shift as a toggle (input's)
static volatile u32 row_turns[8], row_turned;                // the knobs' steps while latched (input's)
static u32 seen_row_turns[8], seen_row_turned;               // the frame's
enum { KEY_SHIFT = 38 };

extern "C" int dragonfly_input(const Op1fInput* e) OP1F_NAMED("dragonfly_input");
extern "C" int dragonfly_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    // Shift as a toggle: a tap of shift (down and up with no knob turned and no key pressed between) flips the page's
    // knobs to the shift row (split, sweep, accent, pan) and leaves them there, so both hands are free to play; another
    // tap flips them back. Held, shift still works as before and shows the other row. Shift's key may come on the audio
    // thread: only single words here.
    if (e->key == (u32)KEY_SHIFT && e->what != (u32)OP1F_TURN) {
        if (e->what == (u32)OP1F_DOWN) { shift_down = 1; shift_used = 0; return e->mine ? OP1F_SEEN : 0; }
        if (e->what == (u32)OP1F_UP) {
            if (shift_down && !shift_used && e->mine) shift_latched ^= 1u;
            shift_down = 0;
        }
        return 0;
    }
    if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) { shift_used = 1; return 0; }   // a key: not a tap
    if (!e->mine || e->what != (u32)OP1F_TURN || e->key > 3u) return 0;
    if (e->shift) shift_used = 1;
    // the row the knobs work on now: the shift row while shift is held or latched, not both
    const bool row2 = (e->shift != 0) != (shift_latched != 0);
    const i32 steps = e->turn >> 10, step = steps ? steps : (e->turn > 0 ? 1 : -1);
    if (!row2 && e->key == 0u) {   // the blue knob: a preset at a time
        preset_turns = preset_turns + (u32)step;
        preset_turned = preset_turned + 1u;
        return 1;
    }
    if (!shift_latched) return 0;  // not latched: every other knob moves its value as the unit moves it
    const u32 slot = (row2 ? 4u : 0u) + e->key;   // latched: Dragonfly moves the value itself, in the frame function
    row_turns[slot] = row_turns[slot] + (u32)step;
    row_turned = row_turned + 1u;
    return 1;
}

// ---------------------------------------------------------------- the frame function's own

#define C(hex) OP1F_COLOUR(((hex) >> 16) & 0xff, ((hex) >> 8) & 0xff, (hex) & 0xff)
static const unsigned BLACK = C(0x000000), WHITE = C(0xffffff), GREY = C(0x8c8c8c), DIM = C(0x2a2a2a), MID = C(0x4a4a4a),
                      WATER = C(0x0b1a26), BLUE = C(0x72a2cc), SEL = C(0x1d4c7a), ORANGE = C(0xff6a2a), RED = C(0xe8203c),
                      REED = C(0x4f7a3a), REED_HI = C(0xb8e070), WING = C(0x8c74d8),
                      BULRUSH = C(0x8a5a2b), BULRUSH_DARK = C(0x6b4220), WARM = C(0xff9a3a);
static const unsigned KNOB[4] = {C(0x72a2cc), C(0xcaa87e), C(0xdcdcd4), C(0xe8203c)};
static const char* const TITLES[8] = {"PRESET", "CUTOFF", "RESONANCE", "MORPH", "SPLIT", "SWEEP", "ACCENT", "PAN"};
static const char* const GROUPS[df::GGroups] = {"classic", "pioneers", "modern"};
static const char* const CATS[df::CCats] = {"bass", "lead", "pluck", "arp", "pad", "keys", "bell", "fx"};
enum { HEAD_H = 62, WATER_TOP = 192, SCREEN_W = 480, SCREEN_H = 224 };

static struct {
    u32 stood, refusal_said, twice, said_link;
    u32 seen_turns, seen_turned;
    u32 seen_notes, fly_x, fly_y, fly_tx, fly_ty, fly_rate;
    u32 rip_x[4], rip_at[4], rip_next;
} st;

// The blue knob's steps since the last frame: the next preset, and every other knob back to the middle.
static void apply_preset_turns(u32 where) {
    const u32 now = preset_turns, turned = preset_turned;
    const i32 d = (i32)(now - st.seen_turns);
    const bool moved = turned != st.seen_turned;
    st.seen_turns = now; st.seen_turned = turned;
    if (!moved) return;
    int cur = 0;
    if (op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &cur) != 0) return;
    const i32 next = df::clampi(cur + d, 0, (i32)df::kPresetCount - 1);
    if (next == cur) return;
    op1f_param_set(&op1f_card_dragonfly, ASK, where, df::PPreset, next);
    for (u32 i = 1; i < (u32)df::PCount; ++i) op1f_param_set(&op1f_card_dragonfly, ASK, where, i, 50);
}

// The knobs' steps while shift is latched: Dragonfly moves the values itself (the unit would move the other row).
static void apply_row_turns(u32 where) {
    const u32 turned = row_turned;
    if (turned == seen_row_turned) return;
    seen_row_turned = turned;
    for (u32 i = 1; i < (u32)df::PCount; ++i) {
        const u32 now = row_turns[i];
        const i32 d = (i32)(now - seen_row_turns[i]);
        seen_row_turns[i] = now;
        if (!d) continue;
        int cur = 50;
        if (op1f_param_get(&op1f_card_dragonfly, ASK, where, i, &cur) != 0) continue;
        op1f_param_set(&op1f_card_dragonfly, ASK, where, i, df::clampi(cur + d, 0, 100));
    }
}

// The sweep: from Anchor Arp's loop when it plays (a triangle over eight passes: four up, four down), else from an
// eight-bar clock of the frame's milliseconds at the last tempo the engine was handed.
static void work_out_sweep(u32 ms) {
    const AaLink* l = link();
    u32 frac = 0;   // 0..65535 through the eight
    if (l && l->running && l->steps && l->len) {
        const u32 loop = l->steps * l->len, total = loop * 8u;
        const u32 at = (l->loops & 7u) * loop + l->pos * l->len + (l->sub < l->len ? l->sub : 0u);
        frac = df::udiv(at, (total >> 16) + 1u);
    } else {
        u32 bf = beat_frames; if (bf < 2000u) bf = 44100u;
        const u32 bar_ms = df::udiv(bf * 4u, 88u) + 1u;              // frames of 88,200 to milliseconds, near enough
        const u32 cycle = bar_ms * 8u;
        u32 r; df::udivmod(ms, cycle, &r);
        frac = df::udiv(r, (cycle >> 16) + 1u);
    }
    if (frac > 65535u) frac = 65535u;
    sweep_word = frac < 32768u ? frac : 65535u - frac;
}

// ---------------------------------------------------------------- painting

static void reeds(void* c, i32 x0, i32 h, i32 sway, unsigned colour) {
    for (i32 i = 0; i < 9; ++i) {
        const i32 x = x0 + i * 7 + ((i * 7) & 3), hh = (h * (60 + ((i * 37) & 31))) >> 7;
        op1f_paint_line(c, x, WATER_TOP + 4, x + (sway >> 1), WATER_TOP + 4 - (hh >> 1), 2, colour);
        op1f_paint_line(c, x + (sway >> 1), WATER_TOP + 4 - (hh >> 1), x + sway, WATER_TOP + 4 - hh, 2, colour);
        if (!((0x92u >> i) & 1u)) op1f_paint_box(c, x + sway - 2, WATER_TOP + 4 - hh - 2, 5, 11, (i & 1) ? BULRUSH : BULRUSH_DARK);   // a brown head on two stalks in three
    }
}

static void ripple(void* c, i32 x, i32 age) {
    const i32 rx = 10 + ((age * 5) >> 6), ry = 2 + (age >> 7);   // grows to about 120 by 4 wide
    const unsigned col = age < 400 ? BLUE : age < 900 ? SEL : MID;
    i32 px = x + rx, py = WATER_TOP + 14;
    for (i32 k = 1; k <= 16; ++k) {
        const i32 t = k * 225;   // tenths of a degree
        const i32 nx = x + ((rx * gfx::cosine(t)) >> 10), ny = WATER_TOP + 14 + ((ry * gfx::sine(t)) >> 10);
        op1f_paint_line(c, px, py, nx, ny, 1, col);
        px = nx; py = ny;
    }
}

// The dragonfly, from plain lines and boxes (no smoothed shapes: those cost the most of all the page drew).
static void dragonfly(void* c, i32 x, i32 y, u32 ms, unsigned wing, u32 rate) {
    const i32 flap = ((gfx::sine((i32)((ms * rate) & 0x3fffffffu)) + 1024) >> 9);   // 0..4: the wings' flutter; rate: faster for brighter sounds
    op1f_paint_line(c, x - 2, y - 3, x - 24, y - 5 - flap, 4, wing);
    op1f_paint_line(c, x + 2, y - 3, x + 24, y - 5 - flap, 4, wing);
    op1f_paint_line(c, x - 2, y + 2, x - 19, y + 3 + (flap >> 1), 3, wing);
    op1f_paint_line(c, x + 2, y + 2, x + 19, y + 3 + (flap >> 1), 3, wing);
    op1f_paint_box(c, x - 3, y - 9, 6, 6, ORANGE);   // the head
    op1f_paint_box(c, x - 2, y - 3, 5, 8, RED);      // the thorax
    op1f_paint_box(c, x - 1, y + 5, 3, 18, RED);     // the tail
}

// ---- the knobs, drawn like hardware: a filter curve for cutoff and resonance, an LED ring for morph, a marker on a line
// for pan; each column is 120 wide with its name above, its value below.

// A low-pass curve at x0 (its corner), a peak of height pk (0..16), on the left a flat line and on the right a fall.
static void curve(void* c, i32 cx, i32 x0, i32 pk, unsigned colour) {
    const i32 l = cx - 44, r = cx + 44, top = 30, base = 52;
    const i32 xc = df::clampi(x0, l + 10, r - 12);
    op1f_paint_line(c, l, top + 6, xc - 6, top + 6, 2, colour);
    op1f_paint_line(c, xc - 6, top + 6, xc - 1, top + 6 - pk, 2, colour);
    op1f_paint_line(c, xc - 1, top + 6 - pk, xc + 4, top + 8, 2, colour);
    op1f_paint_line(c, xc + 4, top + 8, xc + 12, base, 2, colour);
    op1f_paint_line(c, xc + 12, base, r, base, 2, MID);
}

// Eleven LEDs in an arc from lower left to lower right: the top one is the middle; to the right they light for more,
// to the left for less.
// Eleven LEDs in an arc from lower left to lower right: the top one is the middle; to the right they light for more,
// to the left for less. Each stands for 10 steps, and the one being reached glows part way, so every step shows.
static unsigned shade(unsigned colour, i32 part) {   // colour at part/16 over DIM
    const i32 r0 = (DIM >> 11) & 31, g0 = (DIM >> 5) & 63, b0 = DIM & 31;
    const i32 r1 = (colour >> 11) & 31, g1 = (colour >> 5) & 63, b1 = colour & 31;
    return ((unsigned)(r0 + (((r1 - r0) * part) >> 4)) << 11) | ((unsigned)(g0 + (((g1 - g0) * part) >> 4)) << 5) | (unsigned)(b0 + (((b1 - b0) * part) >> 4));
}
static void led_ring(void* c, i32 cx, i32 cy, i32 v, unsigned colour) {
    const i32 a = v < 0 ? -v : v;   // 0..50: 10 to an LED
    for (i32 j = -5; j <= 5; ++j) {
        const i32 t = j * 300;   // tenths of a degree from the top
        const i32 x = cx + ((19 * gfx::sine(t)) >> 10), y = cy - ((19 * gfx::cosine(t)) >> 10);
        unsigned col = DIM;
        if (j == 0) col = v == 0 ? WHITE : MID;
        else if ((j > 0) == (v > 0) && v != 0) {
            const i32 k = j < 0 ? -j : j, fill = a - (k - 1) * 10;   // how far into this LED's ten
            if (fill >= 10) col = colour;
            else if (fill > 0) col = shade(colour, 3 + ((fill * 13 * 205) >> 11));
        }
        op1f_paint_box(c, x - 3, y - 3, 6, 6, col);
    }
    op1f_paint_box(c, cx - 2, cy - 2, 5, 5, v == 0 ? MID : colour);
}

static void header(void* c, u32 where, bool shift, const df::Preset& p, u32 cur) {
    i32 v[df::PCount];
    for (u32 i = 0; i < (u32)df::PCount; ++i) { int t = 50; op1f_param_heard(&op1f_card_dragonfly, ASK, where, i, &t); v[i] = t; }
    df::Shape sh; df::shape_of(v, sh);
    for (u32 k = 0; k < 4; ++k) {
        const u32 slot = (shift ? 4u : 0u) + k;
        const i32 mid = 60 + 120 * (i32)k;
        const unsigned col = KNOB[k];
        gfx::text_centre(c, aa::kInter10, mid, 13, TITLES[slot], col);
        const i32 off = v[slot] - 50;
        switch (slot) {
            case df::PPreset:     // the preset's name where a number would be, its group under it
                gfx::text_centre(c, aa::kInter13, mid, 38, p.name, WHITE);
                {   // "pluck - classic": what kind of sound, and from which era
                    char tag[24]; u32 n = 0;
                    for (const char* t = CATS[p.cat]; *t; ++t) tag[n++] = *t;
                    tag[n++] = ' '; tag[n++] = '-'; tag[n++] = ' ';
                    for (const char* t = GROUPS[p.group]; *t; ++t) tag[n++] = *t;
                    tag[n] = 0;
                    gfx::text_centre(c, aa::kInter10, mid, 54, tag, GREY);
                }
                continue;
            case df::PCutoff: {   // the curve's corner moves with the cutoff: 24 to 130 semitones over 80 pixels
                curve(c, mid, mid - 40 + df::clampi((((sh.cut8 >> 8) - 24) * 3092) >> 12, 0, 80), 0, col);
                break;
            }
            case df::PRes:        // the corner stays; the peak grows
                curve(c, mid, mid - 6, (sh.res * 737) >> 12, col);
                break;
            case df::PMorph:
                led_ring(c, mid, 40, off, col);
                break;
            case df::PSplit: {    // anchor notes low, movement notes high: the more split, the further apart
                const i32 g = (sh.split * 1065) >> 12;
                op1f_paint_box(c, mid - 26, 44 - g / 2 + 4, 20, 6, col);
                op1f_paint_box(c, mid + 6, 34 - g / 2 + 4 - 4, 20, 6, WHITE);
                break;
            }
            case df::PSweep: {    // a ramp up and back: the higher, the further the filter travels
                const i32 h = 4 + ((sh.sweep * 1147) >> 12);
                op1f_paint_line(c, mid - 38, 52, mid, 52 - h, 2, col);
                op1f_paint_line(c, mid, 52 - h, mid + 38, 52, 2, col);
                break;
            }
            case df::PAccent: {   // three hits that all grow with the accent, the last (a ratchet or jump) most
                const i32 h1 = 6 + ((sh.accent * 492) >> 12), h3 = 6 + ((sh.accent * 1065) >> 12);
                op1f_paint_box(c, mid - 24, 52 - h1, 10, h1, sh.accent ? MID : DIM);
                op1f_paint_box(c, mid - 6, 52 - h1, 10, h1, sh.accent ? MID : DIM);
                op1f_paint_box(c, mid + 12, 52 - h3, 10, h3, col);
                break;
            }
            default: {            // pan: a line with a marker, in the middle for mono, right for ping-pong, left for random
                op1f_paint_line(c, mid - 44, 40, mid + 44, 40, 2, MID);
                op1f_paint_box(c, mid - 1, 33, 3, 14, DIM);
                op1f_paint_box(c, mid + ((off * 901) >> 10) - 4, 31, 8, 18, off == 0 ? GREY : col);
                if (off > 0) {        // ping-pong: a zigzag under the right half
                    op1f_paint_line(c, mid + 8, 56, mid + 18, 50, 2, col); op1f_paint_line(c, mid + 18, 50, mid + 28, 56, 2, col);
                    op1f_paint_line(c, mid + 28, 56, mid + 38, 50, 2, col);
                } else if (off < 0) { // random: scattered dots under the left half
                    op1f_paint_box(c, mid - 38, 52, 3, 3, col); op1f_paint_box(c, mid - 27, 56, 3, 3, col);
                    op1f_paint_box(c, mid - 19, 50, 3, 3, col); op1f_paint_box(c, mid - 10, 55, 3, 3, col);
                }
                break;
            }
        }
        // no number: the drawing shows the value
    }
}

// The page, held: the base keeps the picture from frame to frame, and each band is painted again only when what it
// shows has changed since that picture (the display alternates two, so a band is compared with two frames before):
// the header when a value it shows changes, the swamp about fifteen times a second.
enum { SCENE_TOP = HEAD_H, SCENE_MS = 66 };
static struct { u32 valid[2], head[2], scene[2]; } pg;
static u32 mix(u32 h, u32 v) { h ^= v + 0x9e3779b9u + (h << 6) + (h >> 2); return h; }

static void paint(void* c, u32 where, u32 how, bool shift, u32 ms, u32 pic, bool held) {
    if (!held) pg.valid[pic] = 0;
    const bool all = !pg.valid[pic];
    int pv = 0;
    const u32 cur = op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &pv) == 0 ? df::preset_index(pv) : 0u;
    const df::Preset& p = df::kPresets[cur];
    u32 head = mix(cur, shift ? 7u : 3u);
    int morph = 50;
    {   // the wings beat faster for a brighter sound: the preset's cutoff and the knob's, 25 to 75 a second or so
        int cv = 50; op1f_param_heard(&op1f_card_dragonfly, ASK, where, df::PCutoff, &cv);
        const i32 semis = (i32)p.cut + (((cv - 50) * 184) >> 8);
        st.fly_rate = (u32)(25 + (df::clampi(semis - 40, 0, 100) >> 1));
    }
    for (u32 i = 0; i < (u32)df::PCount; ++i) {
        int v = 0;
        op1f_param_heard(&op1f_card_dragonfly, ASK, where, i, &v);
        if (i == (u32)df::PMorph) morph = v;
        head = mix(head, (u32)v);
    }
    if (all || pg.head[pic] != head) {
        op1f_paint_box(c, 0, 0, SCREEN_W, HEAD_H, BLACK);
        header(c, where, shift, p, cur);
        pg.head[pic] = head;
    }
    // the swamp: water, reeds swaying, ripples for anchor notes, the dragonfly for movement notes
    const AaLink* l = link();
    const u32 tick = df::udiv(ms, (u32)SCENE_MS);
    u32 scene = mix(tick, st.seen_notes);
    scene = mix(scene, (l && l->running) ? l->pos + 1u : 0u);
    scene = mix(scene, how & (u32)OP1F_SHOWN_OFF);
    scene = mix(scene, (u32)morph);
    scene = mix(scene, shift_latched);
    if (all || pg.scene[pic] != scene) {
        if (pg.scene[pic ^ 1u] != scene) {   // the dragonfly glides a step each new scene (not again for the other picture)
            st.fly_x += (u32)(((i32)st.fly_tx - (i32)st.fly_x + 1) >> 1);
            st.fly_y += (u32)(((i32)st.fly_ty - (i32)st.fly_y + 1) >> 1);
        }
        const u32 t = tick * (u32)SCENE_MS;
        op1f_paint_box(c, 0, SCENE_TOP, SCREEN_W, WATER_TOP - SCENE_TOP, BLACK);
        op1f_paint_box(c, 0, WATER_TOP, SCREEN_W, SCREEN_H - WATER_TOP, WATER);
        for (u32 i = 0; i < 4; ++i) if (st.rip_at[i] && t - st.rip_at[i] < 1400u) ripple(c, (i32)st.rip_x[i], (i32)(t - st.rip_at[i]));
        const i32 sway = gfx::sine((i32)((t >> 2) & 0x3fffffffu)) >> 7;   // one sway in 14 s
        reeds(c, 18, 70, sway, REED);
        reeds(c, 392, 78, (sway * 5) >> 2, REED);
        reeds(c, 412, 52, sway, REED_HI);
        // the dragonfly's wings take their colour from morph: cool to the left, violet in the middle, warm to the right
        const unsigned wing = morph < 40 ? BLUE : morph > 60 ? WARM : WING;
        const i32 bob = gfx::sine((i32)((t * 3u) & 0x3fffffffu)) >> 8;   // a hover: up and down a few pixels
        dragonfly(c, (i32)st.fly_x, (i32)st.fly_y + bob, t, wing, st.fly_rate);
        if (l && l->running) {
            gfx::text(c, aa::kInter10, 12, SCREEN_H - 8, "anchor arp", REED_HI);
            const u32 steps = l->steps > 32u ? 32u : l->steps;
            for (u32 i = 0; i < steps; ++i)
                op1f_paint_box(c, 280 + (i32)i * 6, SCREEN_H - 14, 4, 4, i == l->pos ? ORANGE : ((i & 3u) ? DIM : MID));
        }
        if (shift_latched) gfx::text(c, aa::kInter10, SCREEN_W - 70, SCREEN_H - 8, "shift lock", ORANGE);
        if (how & (u32)OP1F_SHOWN_OFF) gfx::text_centre(c, aa::kInter13, SCREEN_W / 2, 130, "switched off", RED);
        pg.scene[pic] = scene;
    }
    pg.valid[pic] = 1;
}

// Notes since the last frame: an anchor note ripples the water under its pitch, a movement note (or a played one
// above middle C) sends the dragonfly there.
static void follow_notes(u32 ms) {
    const u32 n = notes_begun;
    if (n == st.seen_notes) return;
    st.seen_notes = n;
    const i32 pitch = (i32)last_pitch, role = (i32)last_role;
    const i32 x = df::clampi(26 + (pitch - 24) * 6, 26, SCREEN_W - 26);   // the whole width: C1 at the left, C7 at the right
    const bool moving = (role & df::RLinked) ? (role & df::RMove) != 0 : pitch >= 60;
    // the dragonfly's height follows the pitch (high notes fly high) whichever note it is; a movement note sends it there
    const i32 y = df::clampi(166 - (((pitch - 24) * 1294) >> 10), HEAD_H + 12, 166);   // the whole height under the knobs
    // the dragonfly goes to every note, left and right as well as up and down; an anchor note also ripples the water
    st.fly_tx = (u32)x; st.fly_ty = (u32)y;
    if (!moving) { st.rip_x[st.rip_next] = (u32)x; st.rip_at[st.rip_next] = ms | 1u; st.rip_next = (st.rip_next + 1u) & 3u; }
}

extern "C" void dragonfly_frame(const Op1fFrame* now) OP1F_NAMED("dragonfly_frame");
extern "C" void dragonfly_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!st.stood) {
        if (op1f_page_stand_in(&op1f_card_dragonfly, ASK, 0)) {
            st.stood = 1;
            st.fly_x = st.fly_tx = 240; st.fly_y = st.fly_ty = 140; st.fly_rate = 40;
        } else if (!st.refusal_said) {
            st.refusal_said = 1;
            op1f_log(2, LOG_FILE, 1, "dragonfly: the base did not take its page; T1 shows the base's blank page with its name");
        }
    }
    if (!st.said_link) {
        st.said_link = 1;
        op1f_log(3, LOG_FILE, 2, link() ? "dragonfly: anchor arp's link found: split, accent and sweep follow its notes"
                                        : "dragonfly: no link of anchor arp 8 on this unit: sweep follows its own clock");
        op1f_log(3, LOG_FILE, 3, "dragonfly: held pages offered: %u", op1f_hold_1);   // names the base's mark for op1f_page_hold
    }
    // Everything of a note lives in the voice memory render is handed: so Dragonfly may sound on several sounds at once.
    if (!st.twice && &op1f_extra_engine_twice != 0) st.twice = op1f_extra_engine_twice(&op1f_card_dragonfly, "dragonfly") ? 1u : 0u;
    work_out_sweep(now->ms);
    const u32 how = shown_how, where = shown_where;
    if (how & (u32)OP1F_SHOWN_UP) { apply_preset_turns(where); apply_row_turns(where); }
    follow_notes(now->ms);
    if (now->page == &op1f_card_dragonfly && now->canvas != 0 && (how & (u32)OP1F_SHOWN_UP)) {
        op1f_page_hold(&op1f_card_dragonfly, 0);   // keep the picture: paint() paints only what changed
        paint(now->canvas, where, how, (now->shift != 0) != (shift_latched != 0), now->ms, op1f_frame_picture(now) & 1u, op1f_frame_held(now) != 0);
    }
}
