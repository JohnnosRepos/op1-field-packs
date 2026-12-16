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
// The accent (version 3, a tick since version 6): while the tape plays and the metronome is on, a sound stage at the master's out adds a short
// tick, like the metronome's own click, on beat one of every bar (four beats, as the unit's metronome counts them), and on the loop's first
// beat each time the tape's loop comes round. Its level follows the metronome's level, so off is silent too. The bar
// line is found from the tape's place and the block's period: the place's phase in a bar falls back while the place
// moves on by less than half a bar. The tape's words it reads (read only; Tape Suite names them):
//   0x11905a18  the tape's place: frames (44,100 a second) times 64, signed
//   0x84c62220  the tape loop's in, in frames
//   0x11905a4d  a byte, not 0 while the tape loop is set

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
static volatile u32 accent_level;       // written by the frame function: the metronome's level now, 0 when unknown
static volatile u32 accent_kind;        // written by the frame function: the metronome's sound (0 or 1), 0 when unknown
static volatile u32 accents;            // written by the stage: accents played since the start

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


// ---- the accent: a sound stage at the master's out, on the audio thread. It allocates nothing, writes no line and
// calls nothing; no division but its own shift and subtract, nothing in 64 bits.
static const u32 TAPE_PLACE = 0x11905a18u;
static const u32 TAPE_LOOP_IN = 0x84c62220u;
static const u32 TAPE_LOOP_SET = 0x11905a4du;
enum { BLOCK_LEVEL_6 = 36, LOOP_NEAR64 = 1024 * 64 };   // a wrap that lands within 1024 frames of the loop's in
static const short kSine[64] = {0, 3212, 6393, 9512, 12539, 15446, 18204, 20787, 23170, 25329, 27245, 28898, 30273, 31356,
    32137, 32609, 32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329, 23170, 20787, 18204, 15446, 12539, 9512, 6393,
    3212, 0, -3212, -6393, -9512, -12539, -15446, -18204, -20787, -23170, -25329, -27245, -28898, -30273, -31356, -32137,
    -32609, -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329, -23170, -20787, -18204, -15446, -12539, -9512,
    -6393, -3212};
static u32 umod(u32 a, u32 b) {                            // a mod b, b not 0: shift and subtract
    u32 r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= b) r -= b;
    }
    return r;
}
static int sat_add(int a, int b) {
    const int r = (int)((u32)a + (u32)b);
    if (a > 0 && b > 0 && r < 0) return 0x7fffffff;
    if (a < 0 && b < 0 && r >= 0) return (int)0x80000000u;
    return r;
}
static u32 had, last_place, last_phase;                    // the stage's alone
static u32 ping_a, ping_env, ping_step, ping_fall;

extern "C" void quickclick_accent(const Op1fBlock* b) OP1F_NAMED("quickclick_accent");
extern "C" void quickclick_accent(const Op1fBlock* b) {
    if (b->bytes < (u32)BLOCK_LEVEL_6) return;
    const u32 level = accent_level;
    const int raw = number(TAPE_PLACE);
    const u32 bar = (b->period >> 5) * 3u;                 // four beats in frames times 64
    if (!b->playing || level == 0 || bar == 0 || raw < 0) had = 0;
    else {
        const u32 place = (u32)raw, phase = umod(place, bar);
        bool hit = false;
        if (!had) hit = phase < 128u * 64u;                // the tape starts on a bar line
        else {
            const int moved = (int)(place - last_place);
            if (moved >= 0 && (u32)moved < (bar >> 1)) hit = phase < last_phase;   // on past a bar line
            else if (byte(TAPE_LOOP_SET)) {                // a jump: the loop came round to its first beat
                const int in = number(TAPE_LOOP_IN);
                const int off = raw - in * 64;
                hit = in >= 0 && off > -LOOP_NEAR64 && off < LOOP_NEAR64;
            }
        }
        if (hit) { ping_a = 0; ping_env = 32767u;
                  if (accent_kind) { ping_step = 97391548u; ping_fall = 7; }   // the second sound: 1 kHz, shorter
                  else { ping_step = 184070025u; ping_fall = 8; }             // the first: 1.9 kHz, a major third above 1.5
                  accents = accents + 1u; }
        had = 1; last_place = place; last_phase = phase;
    }
    if (!ping_env) return;
    const int gain = accent_kind ? (int)((level * 51u) >> 3) : (int)((level * 9u) >> 1);   // in step with the metronome; the second sound 3 dB louder: level 64 is 408 or 288
    int* l = b->left; int* r = b->right;
    for (u32 i = 0; i < b->frames; ++i) {
        const int v = (((int)kSine[ping_a >> 26] * (int)ping_env) >> 10) * gain;   // one sine
        l[i] = sat_add(l[i], v); r[i] = sat_add(r[i], v);
        ping_a += ping_step;
        ping_env -= (ping_env >> ping_fall) + 1u;          // a short tick: down by half in some 2 to 4 ms
        if (ping_env > 32767u || ping_env < 16u) { ping_env = 0; break; }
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
static const char VERSION_TEXT[] = "v4";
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
    u32 seen, refusals_seen, said_start, said_kind;
    u32 until;                                             // the notice shows until this time, in ms
} state;

// The metronome's sound (the red knob's click on the tempo screen): taken to be the setting after the level, at +0x88,
// read only and only when it looks like a setting of two values (step 1, least 0, most 1). Otherwise -1.
static int kind_of(u32 t) {
    const u32 k = t + 0x88u;
    if (number(k + 0x0c) != 1 || number(k + 0x14) != 0 || number(k + 0x18) != 1) return -1;
    const int v = number(k + 0x10);
    return v == 0 || v == 1 ? v : -1;
}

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
        op1f_log(3, LOG_FILE, 1, tempo() ? "quickclick v4: ready, shift + metronome switches the metronome"
                                         : "quickclick: the tempo settings are not where OS 1.7.3 keeps them yet");
    }
    { const u32 t = tempo(); accent_level = t ? (u32)number(t + METRONOME + 0x10) : 0u;
      const int k = t ? kind_of(t) : -1; accent_kind = k > 0 ? 1u : 0u;
      if (t && !state.said_kind) { state.said_kind = 1; op1f_log(3, LOG_FILE, 4, "quickclick v4: the metronome's sound %s", k < 0 ? "not found at +0x88, the first sound's tick" : k ? "is the second" : "is the first"); } }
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
