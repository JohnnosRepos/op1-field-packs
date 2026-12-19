// Mixer Levels (mixerlevels): new tapes start with tracks 1 to 4 at 70 on the mixer, not 99, on OS 1.7.3.
//
// Why. On a new tape (the tape list's T3) and on a copy of a tape (shift and T3) the unit sets the levels of tracks 1
// to 4 to 99, the top: 99 is unity gain and the mixer only cuts, so a track can never be pushed up later. 70 is about
// 3 dB down, room to bring a track up.
//
// What it does.
//   A new tape           tracks 1 to 4 go to 70. Pans stay as the unit sets them (centre).
//   A copy of a tape     tracks 1 to 4 go back to the original tape's levels (the unit would set them to 99). The pack
//                        keeps the four levels with every tape, in the tape's own file, as the member
//                        mixerlevels_levels (level 7), so the copy carries them. A tape saved before the pack was
//                        installed has no such member: its copy starts at 70, as a new tape.
//   Any other tape load  nothing changes: the unit puts back the tape's own levels as ever. The pack only notes them.
//   Tracks 5 to 8        (the 8 tracks pack) are left alone.
// It shows nothing on the screen.
//
// How. The four levels are words the unit keeps (Q31 gains, read as they are by the mixer screen and the tape's file).
// After the base tells of a tape just made (OP1F_KEPT_MADE), the frame function writes the words, then tells the unit
// that the tape changed, as the mixer's own knob does after a turn, so the unit writes the tape's file with the new
// levels. Whenever the four words change (a knob turn, a load), the frame function sets the member to them, and once
// they have stood still for a moment it tells the unit again, so the file holds the member as well as the levels.
//
// Interface used (OS 1.7.3, worked out from the owner's own os.ldr; no byte of the firmware here):
//   0x11b01eb0  four words: the levels of tracks 1 to 4, Q31, 0x7fffffff full (shown 99). The mixer screen shows
//               (high half x 99) / 32767, rounded down; the knob sets the high half and clears the low one. Pans follow
//               at +0x10 (not touched)
//   0x849a8bac  byte: not 0 once the tape's "changed" object has been made (the getter below makes it on first use)
//   0x849a8bc0  that object: telling it (the call below) makes the unit write the tape's file
//   0x8c0c1dd0  the getter of that object, called by the mixer's knob after a turn and by the tempo settings
//   0x8fca1ed2  void tell(object): marks an object changed and wakes whoever watches it; safe from any thread (it
//               posts to the unit's own queue)
//   0x8c0bb428  the mixer knob's case for the levels page, which names the four words
// Before writing or telling anything the pack checks a CRC-32 of those three pieces of code (tools/place_sum.py's
// sum): on any other code it does nothing but log one line.

#include "build_r6e_card.h"

typedef unsigned int u32;
typedef unsigned char u8;

enum { TRACKS = 4, FRAME_LEVEL_4 = 40, SETTLE_MS = 400 };
static const u32 LEVEL_START = 0x5a820000u;   // high half 23170: shown 70, about -3 dB
static const char KEPT[] = "mixerlevels_levels";
static const char LOG_FILE[] = "op1f/mixerlevels.cpp";

static const u32 LEVELS = 0x11b01eb0u;
static const u32 TAPE_CHANGED_MADE = 0x849a8bacu;
static const u32 TAPE_CHANGED = 0x849a8bc0u;
enum { CODE_PIECES = 3 };
#ifndef ML_HOST_TEST
#define ML_TABLE const
#else
#define ML_TABLE   // a computer's test sets the sums of its pretend code
#endif
static ML_TABLE struct { u32 at, bytes, crc; } CODE[CODE_PIECES] = {
    {0x8fca1ed2u, 50u, 0x9c9de0e5u},   // tell
    {0x8c0c1dd0u, 52u, 0x0b1bea80u},   // the getter of the tape's "changed" object
    {0x8c0bb428u, 44u, 0x054e0de1u},   // the mixer knob's levels case
};

extern "C" const Op1fCard op1f_card_mixerlevels OP1F_NAMED("op1f_card_mixerlevels");

#ifndef ML_HOST_TEST
static inline u32 word_at(u32 a) { return *(const volatile u32*)a; }
static inline void word_set(u32 a, u32 v) { *(volatile u32*)a = v; }
static inline u32 byte_at(u32 a) { return *(const volatile u8*)a; }
typedef void (*TellFn)(void* object);
static inline void tell(u32 object) { ((TellFn)0x8fca1ed2u)((void*)object); }
#else
u32 ml_host_word(u32 a);   // a computer's test plays the unit's words
void ml_host_word_set(u32 a, u32 v);
u32 ml_host_byte(u32 a);
void ml_host_tell(u32 object);
static inline u32 word_at(u32 a) { return ml_host_word(a); }
static inline void word_set(u32 a, u32 v) { ml_host_word_set(a, v); }
static inline u32 byte_at(u32 a) { return ml_host_byte(a); }
static inline void tell(u32 object) { ml_host_tell(object); }
#endif

static u32 crc32_at(u32 at, u32 bytes) {
    u32 c = 0xffffffffu;
    for (u32 i = 0; i < bytes; ++i) {
        c ^= byte_at(at + i);
        for (u32 b = 0; b < 8u; ++b) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}

// ---------------------------------------------------------------------------------------------------------------
// The member's text: "[w1,w2,w3,w4]", the four words as numbers. No division: digits by subtracting powers of ten.

static const u32 TENS[10] = {1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u};

static u32 put_number(char* out, u32 v) {
    u32 n = 0, started = 0;
    for (u32 i = 0; i < 10u; ++i) {
        u32 d = 0;
        while (v >= TENS[i]) { v -= TENS[i]; ++d; }
        if (d || started || i == 9u) { out[n++] = (char)('0' + d); started = 1; }
    }
    return n;
}

static void text_of(char* out, const u32* w) {   // room: 4 x 10 digits, 3 commas, 2 brackets, the end: 46
    u32 n = 0;
    out[n++] = '[';
    for (u32 t = 0; t < (u32)TRACKS; ++t) {
        if (t) out[n++] = ',';
        n += put_number(out + n, w[t]);
    }
    out[n++] = ']';
    out[n] = 0;
}

// 1 when `s` is a list of exactly four whole numbers from 0 to 0x7fffffff (spaces allowed), put into w.
static int parse_levels(const char* s, u32* w) {
    u32 t = 0;
    while (*s == ' ') ++s;
    if (*s++ != '[') return 0;
    for (;;) {
        while (*s == ' ') ++s;
        if (*s < '0' || *s > '9') return 0;
        u32 v = 0;
        while (*s >= '0' && *s <= '9') {
            const u32 d = (u32)(*s++ - '0');
            if (v > 214748364u || (v == 214748364u && d > 7u)) return 0;   // over 0x7fffffff
            v = v * 10u + d;
        }
        if (t >= (u32)TRACKS) return 0;
        w[t++] = v;
        while (*s == ' ') ++s;
        if (*s == ',') { ++s; continue; }
        if (*s == ']') break;
        return 0;
    }
    return t == (u32)TRACKS;
}

// ---------------------------------------------------------------------------------------------------------------
// What the base tells: noted only (the display thread, before the frame functions).

static volatile u32 told;
static volatile u32 last_load;   // OP1F_KEPT_LOADED or OP1F_KEPT_MADE: of two loads in one frame, the later counts

extern "C" void mixerlevels_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("mixerlevels_changed");
extern "C" void mixerlevels_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0 || how > 31u) return;
    told |= 1u << how;
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_MADE) last_load = how;
}

static struct {
    u32 code;        // 0 not checked yet, 1 OS 1.7.3's code, 2 not: the pack does nothing
    u32 pending;     // a load to take: 1 switched to (or the start), 2 just made
    u32 tape;        // a tape was told: the member may be set
    u32 kept[TRACKS];
    u32 kept_set;    // kept[] is what the member holds
    u32 save_due;    // tell the unit once the levels stand still
    u32 save_now;    // a tape just made: tell it at once
    u32 changed_ms;
    u32 said_made, said_copy, said_loads;
    char text[64];
} st;

static int code_ok() {
    if (st.code == 0u) {
        st.code = 1u;
        for (u32 i = 0; i < (u32)CODE_PIECES; ++i)
            if (crc32_at(CODE[i].at, CODE[i].bytes) != CODE[i].crc) {
                st.code = 2u;
                op1f_log(2, LOG_FILE, 1, "mixerlevels: the firmware at 0x%08x is not OS 1.7.3's: the pack does nothing", CODE[i].at);
                break;
            }
        if (st.code == 1u) op1f_log(3, LOG_FILE, 2, "mixerlevels 0.1: ready, new tapes start tracks 1-4 at 70");
    }
    return st.code == 1u;
}

static void tell_tape() {
    if (byte_at(TAPE_CHANGED_MADE) != 0u) tell(TAPE_CHANGED);
}

static u32 shown(u32 w) {   // as the mixer screen: (high half x 99) / 32767, by subtraction
    u32 a = (w >> 16) * 99u, n = 0;
    while (a >= 32767u) { a -= 32767u; ++n; }
    return n;
}

// A tape just made: the copy's own levels from the member, or 70 for a new tape (or a copy of a tape without it).
// 0 when the base says not now: asked again at the next frame.
static int take_made() {
    int got = op1f_value_get(&op1f_card_mixerlevels, OP1F_KEEP_TAPE, 0, KEPT, st.text, sizeof st.text);
    if (got == OP1F_NOT_NOW) return 0;
    u32 w[TRACKS];
    const int copy = got > 0 && parse_levels(st.text, w);
    if (!copy) for (u32 t = 0; t < (u32)TRACKS; ++t) w[t] = LEVEL_START;
    for (u32 t = 0; t < (u32)TRACKS; ++t) word_set(LEVELS + 4u * t, w[t]);
    st.kept_set = 0;      // set the member below, whatever it held
    st.save_due = 1;
    st.save_now = 1;
    if (copy) { if (st.said_copy < 8u) { ++st.said_copy;
        op1f_log(3, LOG_FILE, 3, "mixerlevels: copied tape, tracks 1-4 back to %u %u %u %u", shown(w[0]), shown(w[1]), shown(w[2]), shown(w[3])); } }
    else if (st.said_made < 8u) { ++st.said_made;
        op1f_log(3, LOG_FILE, 4, got > 0 ? "mixerlevels: made tape, its member unreadable: tracks 1-4 at 70"
                                         : "mixerlevels: new tape, tracks 1-4 at 70"); }
    return 1;
}

// A tape switched to: the unit has put its own levels back. Note whether the member already holds them.
static int take_loaded() {
    int got = op1f_value_get(&op1f_card_mixerlevels, OP1F_KEEP_TAPE, 0, KEPT, st.text, sizeof st.text);
    if (got == OP1F_NOT_NOW) return 0;
    u32 w[TRACKS];
    st.kept_set = 0;
    if (got > 0 && parse_levels(st.text, w)) {
        st.kept_set = 1;
        for (u32 t = 0; t < (u32)TRACKS; ++t) st.kept[t] = w[t];
    }
    // whatever the member holds, the frame below sets it to the words if they differ (and saves)
    if (st.said_loads < 4u) { ++st.said_loads;
        op1f_log(3, LOG_FILE, 5, "mixerlevels: tape loaded, %s", st.kept_set ? "levels kept with it" : "no levels kept with it yet"); }
    return 1;
}

extern "C" void mixerlevels_frame(const Op1fFrame* now) OP1F_NAMED("mixerlevels_frame");
extern "C" void mixerlevels_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!code_ok()) return;
    const u32 bits = told;
    if (bits) {
        told = 0;
        if (bits & ((1u << OP1F_KEPT_LOADED) | (1u << OP1F_KEPT_MADE)))
            st.pending = last_load == (u32)OP1F_KEPT_MADE ? 2u : 1u;
        else if ((bits & (1u << OP1F_KEPT_START)) && !st.tape && !st.pending)
            st.pending = 1u;
    }
    if (now->disk) return;   // nothing written or saved while the disk mode is open: taken when it shuts
    if (st.pending) {
        if (!(st.pending == 2u ? take_made() : take_loaded())) return;
        st.pending = 0;
        st.tape = 1;
    }
    if (!st.tape) return;

    u32 w[TRACKS], same = st.kept_set;
    for (u32 t = 0; t < (u32)TRACKS; ++t) { w[t] = word_at(LEVELS + 4u * t); if (!st.kept_set || w[t] != st.kept[t]) same = 0; }
    if (!same) {
        text_of(st.text, w);
        const int answer = op1f_value_set(&op1f_card_mixerlevels, OP1F_KEEP_TAPE, 0, KEPT, st.text);
        if (answer == OP1F_NOT_NOW) return;   // a tape load not told yet: again at the next frame
        if (answer != 0) {
            if (st.said_loads < 8u) { ++st.said_loads; op1f_log(2, LOG_FILE, 6, "mixerlevels: the base did not keep the levels (%d)", answer); }
            return;
        }
        for (u32 t = 0; t < (u32)TRACKS; ++t) st.kept[t] = w[t];
        st.kept_set = 1;
        st.changed_ms = now->ms;
        st.save_due = 1;
    }
    if (st.save_due && (st.save_now || now->ms - st.changed_ms >= (u32)SETTLE_MS)) {
        st.save_due = 0;
        st.save_now = 0;
        tell_tape();
    }
}
