// Quick Click (quickclick): the unit's own metronome off and back on with one press, on OS 1.7.3 (1.7.3+0 and +1).
//
//   shift + metronome key, on any screen   the metronome off, or back on, without leaving the screen
//   shift + orange knob click, tempo screen the same
//
// Off: the metronome's level (0 to 64, the orange knob on the tempo screen) goes to 0 and the pack remembers what it
// was. On: the remembered level comes back; with none remembered (the unit started with the level at 0) it is 32.
//
// How. The unit keeps its tempo settings in one object made once at the start. Its metronome level is the object's
// fourth setting (index 3), an integer from 0 to 64. The pack moves it with the object's own "turn a setting"
// function, the one the tempo screen calls when the orange knob turns, so the metronome, the screen and the saved
// settings follow exactly as they do for a turn of the knob. That function is called only from the input function on
// the firmware's key thread (OP1F_KEY_THREAD), where the firmware calls it itself. Before any call the pack checks
// the object's table of functions, the setting's own place and its range; if any differs it does nothing and the
// keys go to the firmware as ever.
//
// Interface used (OS 1.7.3, worked out from the owner's own os.ldr; no byte of the firmware here):
//   0x849a8bd0   byte: not 0 once the tempo settings object has been made
//   0x849a8bd8   the tempo settings object; its first word is its table of functions, 0x840106fc
//   0x84010714   in that table: the "turn a setting" function, void (object, index, turn) with turn as an encoder's
//                (1024 a step, positive clockwise, a 16-bit amount), 0x8c0c5444
//   0x84010730   that function's case for index 3, the metronome level, 0x8c0c5574
//   object+0x68  the metronome level setting: +0x0c the step (1), +0x10 the value, +0x14 least (0), +0x18 most (64),
//                byte +0x1c not 0 when the knob's direction is turned round
//
// The frame function paints a short notice (text in Inter, SIL Open Font Licence, font.h) and writes the log; the input
// function writes neither.
//
// The accent (version 5): beat one of every bar is louder, through the unit's own click. The unit's metronome makes its
// click in one routine of the firmware (two, for the metronome's two sounds) that adds the click into the sound's two
// buffers once a block, and keeps a flag that says the beat is the first of a bar (four beats). Two small routines of
// the pack stand at the first instructions of those two (hook.s): one keeps the 64 samples of the left buffer, the
// firmware's routine runs as ever, and the other takes what the click added out again and mixes a copy of it, played 1.5 times as fast (a fifth higher), into both buffers, on a beat
// one. The click so keeps its level, its sound and its place in the sound; nothing of it is played by the pack.
// The patch table is made from profile.json; the routines run on the audio thread.
// Words it reads (read only): the flag of the first beat of a bar, one byte, and the two buffers.
//
#include "build_r6e_card.h"
#include "font.h"

typedef unsigned int u32;
typedef unsigned char u8;

enum { KEY_METRONOME = 1, KNOB_ORANGE = 3, CLICK0 = 54, PRESS0 = 61, SCREEN_TEMPO = 42 };
enum { INPUT_LEVEL_4 = 40, FRAME_LEVEL_4 = 40 };
enum { LEVEL_MOST = 64, LEVEL_FIRST_ON = 32, STEP_MOST = 16, TRIES = 10, NOTICE_MS = 1200 };

static const u32 TEMPO_MADE = 0x849a8bd0u;
static const u32 TEMPO = 0x849a8bd8u;
static const u32 TEMPO_TABLE = 0x840106fcu;
static const u32 TABLE_TURN = 0x84010714u;
static const u32 TURN_FN = 0x8c0c5444u;
static const u32 TURN_CASE_3 = 0x84010730u;
static const u32 CASE_3 = 0x8c0c5574u;
static const u32 METRONOME = 0x68u;      // the level setting inside the object
static const int METRONOME_INDEX = 3;

typedef void (*TurnFn)(void* object, int index, int turn);

static const char LOG_FILE[] = "op1f/quickclick.cpp";
static const unsigned ORANGE = OP1F_COLOUR(0xe5, 0x28, 0x17);
static const unsigned LIGHT_GREY = OP1F_COLOUR(0xcd, 0xd0, 0xc2);
static const unsigned DARK = OP1F_COLOUR(0x10, 0x10, 0x10);

extern "C" const Op1fCard op1f_card_quickclick OP1F_NAMED("op1f_card_quickclick");

// Written on the key thread, read by the frame function: single words.
static volatile u32 switches;           // switches done since the start
static volatile u32 last_on, last_level, last_was;  // the last switch: on or off, the level now, the level before
static volatile u32 refusals;           // presses that found the settings not as expected
static volatile u32 armed;              // shift held when the orange knob went down on the tempo screen
static volatile int remembered;         // the level to come back to, 0 for none yet

static inline u32 word(u32 at) { return *(volatile u32*)at; }
static inline int number(u32 at) { return *(volatile int*)at; }
static inline u8 byte(u32 at) { return *(volatile u8*)at; }

// The tempo settings as the pack expects them, or 0.
static u32 tempo() {
    if (byte(TEMPO_MADE) == 0) return 0;
    if (word(TEMPO) != TEMPO_TABLE) return 0;
    if (word(TABLE_TURN) != TURN_FN) return 0;
    if (word(TURN_CASE_3) != CASE_3) return 0;
    const u32 s = TEMPO + METRONOME;
    if (number(s + 0x0c) != 1 || number(s + 0x14) != 0 || number(s + 0x18) != LEVEL_MOST) return 0;
    int v = number(s + 0x10);
    if (v < 0 || v > LEVEL_MOST) return 0;
    return TEMPO;
}

// Off when on, on when off. The key thread only.
static void flip() {
    const u32 t = tempo();
    if (t == 0) { ++refusals; return; }
    const u32 s = t + METRONOME;
    const int sign = byte(s + 0x1c) ? -1 : 1;
    const int was = number(s + 0x10);
    int want;
    if (was > 0) { remembered = was; want = 0; }
    else want = remembered > 0 ? remembered : (int)LEVEL_FIRST_ON;
    TurnFn turn = (TurnFn)TURN_FN;
    int now = was;
    for (int i = 0; i < TRIES && now != want; ++i) {
        int d = want - now;
        if (d > STEP_MOST) d = STEP_MOST;
        if (d < -STEP_MOST) d = -STEP_MOST;
        turn((void*)t, METRONOME_INDEX, d * sign * 1024);
        const int got = number(s + 0x10);
        if (got == now) break;                              // it no longer moves: stop
        now = got;
    }
    last_was = (u32)was;
    last_level = (u32)now;
    last_on = now > 0 ? 1u : 0u;
    switches = switches + 1u;
}

extern "C" int quickclick_input(const Op1fInput* e) OP1F_NAMED("quickclick_input");
extern "C" int quickclick_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_4) return 0;
    if (e->what == (u32)OP1F_UP) return 1;                  // the up of a down this pack took
    if (e->thread != (u32)OP1F_KEY_THREAD) return 0;        // the keyboard's keys: never ours
    if (e->what == (u32)OP1F_TURN) {
        if (e->key == (u32)KNOB_ORANGE) armed = 0;          // a press that turns is the knob's own
        return 0;
    }
    if (e->what == (u32)OP1F_DOWN_SHIFT && e->key == (u32)KEY_METRONOME) {
        if (tempo() == 0) { ++refusals; return 0; }         // not as expected: the firmware's, as ever
        flip();
        return 1;
    }
    if (e->screen != (u32)SCREEN_TEMPO) { armed = 0; return 0; }
    if (e->key == (u32)(PRESS0 + KNOB_ORANGE)) {
        if (e->what == (u32)OP1F_DOWN_SHIFT && tempo() != 0) { armed = 1; return 1; }
        armed = 0;
        return 0;
    }
    if (e->key == (u32)(CLICK0 + KNOB_ORANGE) && armed) {
        armed = 0;
        flip();
        return 1;
    }
    return 0;
}


// ---- the accent: two routines on the audio thread, called by hook.s around the firmware's click routine. No division,
// nothing allocated, no line written, nothing in 64 bits.
static const u32 CLICK_LEFT = 0x11902aa0u;     // the sound's two buffers, 64 samples each, the click adds into both
static const u32 CLICK_RIGHT = 0x119029a0u;
static const u32 CLICK_START = 0x848c71fcu;    // a byte, not 0 in the block in which a click begins (the routine reads it as its first argument)
static const u32 COUNTING_IN = 0x84c680d4u;    // a byte, not 0 while the unit counts in: the routine that sets the two bytes below then takes its count-in path
static const u32 FIRST_BEAT = 0x848c71fdu;     // a byte, not 0 while the beat is the first of a bar
enum { CLICK_FRAMES = 64, BOOST_Q8 = 0 };      // the click itself is left as it is
enum { CAP = 2048, LAG_BLOCKS = 5, STEP_Q8 = 384, LAYER_Q8 = 384 };   // the layer: the click 1.5 times as fast (a fifth up), 2 blocks after it, half as loud again
static int snap[CLICK_FRAMES];
static int cap[CAP + 4];                        // what the click added, block after block, from the first beat's start
static u32 boost_now, pending, was_on, cap_n, rp, blocks, playing, click_calls, boosts;
static int sat_add(int a, int b) {
    const int r = (int)((u32)a + (u32)b);
    if (a > 0 && b > 0 && r < 0) return 0x7fffffff;
    if (a < 0 && b < 0 && r >= 0) return (int)0x80000000u;
    return r;
}
extern "C" void quickclick_click_before(void) OP1F_NAMED("quickclick_click_before");
extern "C" void quickclick_click_before(void) {
    boost_now = (byte(FIRST_BEAT) && !byte(COUNTING_IN)) ? 1u : 0u;      // no accent on the count-in
    ++click_calls;
    if (byte(CLICK_START)) pending = boost_now;            // a click begins in this block: a first beat's copy starts with it, any other beat's does not
    if (!boost_now) { was_on = 0; playing = 0; pending = 0; return; }
    const volatile int* l = (const volatile int*)CLICK_LEFT;
    for (u32 i = 0; i < (u32)CLICK_FRAMES; ++i) snap[i] = l[i];
}
extern "C" void quickclick_click_after(void) OP1F_NAMED("quickclick_click_after");
extern "C" void quickclick_click_after(void) {
    if (!boost_now) return;
    boost_now = 0;
    volatile int* l = (volatile int*)CLICK_LEFT;
    volatile int* r = (volatile int*)CLICK_RIGHT;
    if (pending) { pending = 0; was_on = 1; cap_n = 0; rp = 0; blocks = 0; playing = 1; ++boosts; }   // the first block of a click on a first beat
    if (!was_on) return;                                   // a first beat that began before the pack was there: left as it is
    const bool room = cap_n + CLICK_FRAMES <= (u32)CAP;
    for (u32 i = 0; i < (u32)CLICK_FRAMES; ++i) {
        const int d = (int)((u32)l[i] - (u32)snap[i]);     // what the click added to this sample
        if (room) cap[cap_n + i] = d;
        l[i] = snap[i];                                    // and taken out again: the low click is not heard on a first beat
        r[i] = (int)((u32)r[i] - (u32)d);
    }
    if (cap_n + CLICK_FRAMES <= (u32)CAP) cap_n += CLICK_FRAMES;
    ++blocks;
    if (!playing || blocks <= (u32)LAG_BLOCKS) return;
    for (u32 i = 0; i < (u32)CLICK_FRAMES; ++i) {
        const u32 pos = rp >> 8;
        if (pos + 1 >= cap_n) { playing = 0; break; }          // the copy has caught up with what the click has made so far: it ends here
        const int a = cap[pos], b = cap[pos + 1];
        const int v = a + (int)(((int)((u32)b - (u32)a) >> 8) * (int)(rp & 255u));
        const u32 left = cap_n - pos;                           // how much of the click is still ahead of the copy
        const int g = left >= 256u ? (int)LAYER_Q8 : (int)((LAYER_Q8 * left) >> 8);   // a fade-out as the copy nears it, so that it does not stop with a click
        const int add = (v >> 8) * g;
        l[i] = sat_add(l[i], add);
        r[i] = sat_add(r[i], add);
        rp += (u32)STEP_Q8;
    }
}

// ---- the notice: a rounded box with a thin rim in the state's colour, the text in Inter 24 in the middle.
static const aa::Glyph& glyph(char ch) {
    const u32 c = (u32)(unsigned char)ch;
    return aa::kInter24.glyphs[c >= 32u && c < 127u ? c - 32u : '?' - 32u];
}
static int text_width(const char* t) {
    int w16 = 0;
    for (; *t; ++t) w16 += glyph(*t).adv16;
    return (w16 + 8) >> 4;
}
static void text(void* canvas, int x, int y, const char* t, unsigned colour) {   // y: the baseline
    int at16 = x << 4;
    for (; *t; ++t) {
        const aa::Glyph& g = glyph(*t);
        if (g.w && g.h) op1f_paint_mask(canvas, ((at16 + 8) >> 4) + g.x, y + g.y, g.w, g.h, aa::kInter24.data + g.at, g.w, colour);
        at16 += g.adv16;
    }
}
// How far in each of a corner's top rows starts, for a radius of 8.
static const u8 CORNER[8] = {5, 3, 2, 1, 1, 0, 0, 0};
static void rounded(void* canvas, int x, int y, int w, int h, unsigned colour) {
    for (int r = 0; r < h; ++r) {
        int in = 0;
        if (r < 8) in = CORNER[r];
        else if (r >= h - 8) in = CORNER[h - 1 - r];
        op1f_paint_box(canvas, x + in, y + r, w - 2 * in, 1, colour);
    }
}
// The pack's version, shown dim at the right of every notice so it can be read on the unit (the recipe's version).
static const char VERSION_TEXT[] = "v6";
static const unsigned DIM = OP1F_COLOUR(0x60, 0x62, 0x5c);
static void notice(void* canvas, const char* t, unsigned colour) {
    const int tw = text_width(t), vw = text_width(VERSION_TEXT);
    const int w = tw + vw + 56, h = 40;
    const int x = (480 - w) >> 1, y = 12;
    rounded(canvas, x, y, w, h, colour);
    rounded(canvas, x + 2, y + 2, w - 4, h - 4, DARK);
    op1f_paint_box(canvas, x + 14, y + (h >> 1) - 3, 6, 6, colour);   // a small square in the state's colour
    text(canvas, x + 26, y + 28, t, colour);
    text(canvas, x + 26 + tw + 16, y + 28, VERSION_TEXT, DIM);
}

static struct {
    u32 seen, refusals_seen, said_start, said_boost;
    u32 until;                                             // the notice shows until this time, in ms
} state;

static const char* text_for(u32 on) { return on ? "metronome on" : "metronome off"; }

// ---- showing and clearing the notice. A pack page may hold its picture (base 33: Anchor Arp, Dragonfly): the firmware
// then draws nothing under the notice, and what was painted stays. When the notice goes, or changes width, the base is
// told that a part changed (op1f_show, on a byte of this pack's own that stands for a part): it then draws the next
// three frames whole, and the page paints itself again as it is now. Nothing from under the notice is kept and put
// back: the header under it changes while it shows (shift let go), and a kept copy would be stale.
enum { PART_BYTES = 0x60 };
static unsigned char part[PART_BYTES];
static struct { u32 up, on, turn; } shown;
static void redraw_whole() { shown.turn ^= 1u; op1f_show(part, (int)shown.turn); }
static void show_notice(const Op1fFrame* now) {
    const bool show = now->screen != (u32)SCREEN_TEMPO && (int)(state.until - now->ms) > 0;
    const u32 on = last_on;
    if (shown.up && (!show || shown.on != on)) redraw_whole();
    shown.up = show ? 1u : 0u; shown.on = on;
    if (!show || now->canvas == 0) return;
    notice(now->canvas, text_for(on), on ? ORANGE : LIGHT_GREY);
}

extern "C" void quickclick_frame(const Op1fFrame* now) OP1F_NAMED("quickclick_frame");
extern "C" void quickclick_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!state.said_start) {
        state.said_start = 1;
        op1f_log(3, LOG_FILE, 1, tempo() ? "quickclick v5: ready, shift + metronome switches the metronome"
                                         : "quickclick: the tempo settings are not where OS 1.7.3 keeps them yet");
    }
    if (!state.said_boost && boosts) { state.said_boost = 1; op1f_log(3, LOG_FILE, 4, "quickclick v5: the first beat's click boosted (%u clicks seen, %u boosted)", click_calls, boosts); }
    const u32 n = switches;
    if (n != state.seen) {
        state.seen = n;
        state.until = now->ms + (u32)NOTICE_MS;
        op1f_log(3, LOG_FILE, 2, "quickclick: metronome %s (level %u, was %u)", last_on ? "on" : "off", last_level, last_was);
    }
    const u32 r = refusals;
    if (r != state.refusals_seen) {
        state.refusals_seen = r;
        op1f_log(2, LOG_FILE, 3, "quickclick: the tempo settings were not as expected, nothing switched (%u since the start)", r);
    }
    show_notice(now);
}
