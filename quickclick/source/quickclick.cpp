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

#include "build_r1_card.h"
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
static void notice(void* canvas, const char* t, unsigned colour) {
    const int w = text_width(t) + 40, h = 40;
    const int x = (480 - w) >> 1, y = 12;
    rounded(canvas, x, y, w, h, colour);
    rounded(canvas, x + 2, y + 2, w - 4, h - 4, DARK);
    op1f_paint_box(canvas, x + 14, y + (h >> 1) - 3, 6, 6, colour);   // a small square in the state's colour
    text(canvas, x + 26, y + 28, t, colour);
}

static struct {
    u32 seen, refusals_seen, said_start;
    u32 until;                                             // the notice shows until this time, in ms
} state;

static const char* text_for(u32 on) { return on ? "metronome on" : "metronome off"; }

extern "C" void quickclick_frame(const Op1fFrame* now) OP1F_NAMED("quickclick_frame");
extern "C" void quickclick_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!state.said_start) {
        state.said_start = 1;
        op1f_log(3, LOG_FILE, 1, tempo() ? "quickclick: ready, shift + metronome switches the metronome"
                                         : "quickclick: the tempo settings are not where OS 1.7.3 keeps them yet");
    }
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
    if (now->canvas == 0 || now->screen == (u32)SCREEN_TEMPO) return;
    if ((int)(state.until - now->ms) <= 0) return;
    const u32 on = last_on;
    notice(now->canvas, text_for(on), on ? ORANGE : LIGHT_GREY);
}
