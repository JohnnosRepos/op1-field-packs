// Copy Paste for the OP-1 Field: copy and paste on the tape screen, with the unit's own lift and drop.
//
// Tape + lift: copies the loop (its in to its out) on the selected track; with shift, on every track, as the unit's
// lift and shift + lift take them. Nothing is lifted: the copy is where it lies.
// Tape + drop: pastes one copy at the playhead (at the loop's end when the playhead stands inside the copy), inserted:
// what follows on every track moves later by the copy's length. A one-track copy goes onto the selected track, an
// every-track copy onto its own tracks. Each clip of the copy is the unit's own drop with its red bar, split as the
// original is. A paste is one step of the unit's undo (the pack's table, copypaste_hook.s). Press again for another
// copy. No page (0.5): a short message on the tape screen says what was done.
//
// The threads. The input function (key thread) takes the keys and runs the lifts and drops there, as the unit's own
// keys do. The stage (audio thread) keeps the tempo's period. The frame function (display thread) does the rest.
//
// No runtime: no struct copied whole, no division but udiv, no 64-bit type.

#include "build_r6e_card.h"
#include "font.h"
#include "digits.h"   // '+' and the digits at 44 px, Inter Light, for the count

typedef unsigned u32;
typedef int i32;
typedef unsigned char u8;

extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));
// The pack 8 tracks (open-field-packs), when it runs: its word op1f_ext_api is 1. Then the tape has tracks 5 to 8.
extern "C" const unsigned op1f_ext_api OP1F_NAMED("op1f_ext_api") __attribute__((weak));

extern "C" const Op1fCard op1f_card_copy_paste OP1F_NAMED("op1f_card_copy_paste");
#define CARD (&op1f_card_copy_paste)

static const char VERSION_SHOWN[] = "2";
enum { VERSION = 2 };
enum { FRAME_LEVEL_4 = 40, INPUT_LEVEL_4 = 40, MODE_TAPE = 2 };
// The keys, as the firmware counts them. Lift 10 and drop 11: the tape screen's own key handler takes them by these
// numbers (its switch on the key's number, OS 1.7.3).
enum { KEY_HELP = 0, KEY_TAPE = 4, KEY_LIFT = 10, KEY_DROP = 11, CLICK_BLUE = 54, CLICK_OCHRE = 55, CLICK_GREY = 56,
       CLICK_RED = 57, PRESS_FIRST = 61, PRESS_LAST = 64 };

static const char LOG_FILE[] = "op1f/copypaste.cpp";

#define C(hex) OP1F_COLOUR(((hex) >> 16) & 0xff, ((hex) >> 8) & 0xff, (hex) & 0xff)
static const unsigned PBLACK = C(0x000000), P3 = C(0x3a3a3a), P5 = C(0x6a6a6a), P6 = C(0x9a9a9a), PWHITE = C(0xffffff),
                      PORANGE = C(0xff9a3c), PGREEN = C(0x5fd38a), PRED = C(0xe8203c),
                      PBOX_NOW = C(0x3a6ea5), PBOX_AFTER = C(0x3a8a5a);
static const unsigned KNOB[4] = {C(0x72a2cc), C(0xcaa87e), C(0xdcdcd4), C(0xe8203c)};

// ---------------------------------------------------------------- small helpers

static u32 udivmod(u32 n, u32 d, u32* rem) {
    if (d == 0) { if (rem) *rem = 0; return 0; }
    if (n < d) { if (rem) *rem = n; return 0; }
    u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    if (rem) *rem = r;
    return q;
}
static inline u32 udiv(u32 n, u32 d) { return udivmod(n, d, 0); }
static inline u32 umod(u32 n, u32 d) { u32 r; udivmod(n, d, &r); return r; }
static inline u32 absd(u32 a, u32 b) { return a > b ? a - b : b - a; }

static u32 put_text(char* t, u32 at, u32 room, const char* s) {
    while (*s && at + 1u < room) t[at++] = *s++;
    if (at < room) t[at] = 0;
    return at;
}
static u32 put_num(char* t, u32 at, u32 room, u32 v) {
    char d[12]; u32 n = 0;
    do { d[n++] = (char)('0' + umod(v, 10u)); v = udiv(v, 10u); } while (v && n < 10u);
    while (n && at + 1u < room) t[at++] = d[--n];
    if (at < room) t[at] = 0;
    return at;
}

// Text in Inter (font.h), its baseline at y.
static inline const aa::Glyph& glyph(const aa::Font& f, char ch) {
    const u32 c = (u32)(unsigned char)ch;
    return f.glyphs[c >= 32u && c < 127u ? c - 32u : '?' - 32u];
}
static inline i32 advance(const aa::Font& f, char ch) {
    const i32 a = glyph(f, ch).adv16;
    return ch == ' ' && a < f.size * 6 ? f.size * 6 : a;   // a space at least 0.375 of the size: Inter's own is narrow
}
static i32 text_width(const aa::Font& f, const char* t) {
    i32 w16 = 0;
    for (; *t; ++t) w16 += advance(f, *t);
    return (w16 + 8) >> 4;
}
static i32 text(void* c, const aa::Font& f, i32 x, i32 y, const char* t, unsigned colour) {
    i32 at16 = x << 4;
    for (; *t; ++t) {
        const aa::Glyph& g = glyph(f, *t);
        if (g.w && g.h) op1f_paint_mask(c, ((at16 + 8) >> 4) + g.x, y + g.y, g.w, g.h, f.data + g.at, g.w, colour);
        at16 += advance(f, *t);
    }
    return ((at16 + 8) >> 4) - x;
}

// ---------------------------------------------------------------- what the threads share (single words)

static volatile u32 period;                  // the stage's: a 96th of a beat in samples x 2^18 (0: not heard yet)
static volatile u32 tape_held;               // the tape key is down
// Tape + drop held (0.7): the red knob sets how many copies; letting go of drop pastes them.
enum { KNOB_RED = 3, COPIES_MOST = 32, STEPS_ELSE_N = 12, STEPS_AFTER_N = 11 };
static const u8 STEPS_ELSE[STEPS_ELSE_N] = {1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 24, 32};   // copies; the totals the same
static const u8 STEPS_AFTER[STEPS_AFTER_N] = {1, 2, 3, 4, 5, 6, 7, 11, 15, 23, 31};   // with the original: 2-8, 12, 16, 24, 32
static volatile u32 drop_held, drop_copies, drop_mix, drop_turns, drop_step, drop_after;
static volatile i32 drop_turned;
static volatile u32 frame_ms;                // the frame clock: the key thread reads it while it waits on the unit
static volatile u32 keys_seen, key_last;     // lift and drop with the tape key, counted for the log

// ---------------------------------------------------------------- the stage: the tempo

extern "C" void copypaste_stage(const Op1fBlock* b) OP1F_NAMED("copypaste_stage");
extern "C" void copypaste_stage(const Op1fBlock* b) {
    if (b && b->bytes >= 36u && b->period) period = b->period;
}
// A 4/4 bar in frames at the unit's tempo (0: not known yet). A beat is (period x 3) >> 13.
static u32 bar_frames() {
    const u32 p = period;
    return p ? ((p >> 5) * 3u * 4u) >> 8 : 0u;
}

static bool tape_now(Op1fTapeNow& tn) {
    if (!op1f_tape_now) return false;
    tn.bytes = sizeof tn;
    return op1f_tape_now(&tn) == 0;
}
static bool stands(const Op1fTapeNow& tn) { return (tn.flags & ((u32)OP1F_TAPE_MOVES | (u32)OP1F_TAPE_RECORDS)) == 0; }

// A length as the message says it: "2 bars" when it is within 3% of whole 4/4 bars at the unit's tempo, else seconds
// to a tenth ("3.2 s").
static u32 put_length(char* t, u32 at, u32 room, u32 frames) {
    const u32 bar = bar_frames();
    if (bar) {
        u32 b = udiv(frames + (bar >> 1), bar);
        if (b && absd(frames, b * bar) <= udiv(bar * 3u, 100u)) {
            at = put_num(t, at, room, b);
            return put_text(t, at, room, b == 1u ? " bar" : " bars");
        }
    }
    const u32 tenths = udiv(frames + 2205u, 4410u);
    at = put_num(t, at, room, udiv(tenths, 10u));
    at = put_text(t, at, room, ".");
    at = put_num(t, at, room, umod(tenths, 10u));
    return put_text(t, at, room, " s");
}

// ---------------------------------------------------------------- the unit's own lift and drop
//
// The interface (OS 1.7.3, the user's own image; Loop Repeat's, docs/firmware-interfaces.md, the clipboard rows):
//   0x8f00bfbc  u32 clip_busy(void)       not 0 while the clipboard work has a job waiting or running
//   0x8f00c1a8  u32 tape_lift_all_post(u32 from, u32 to, const Vec* tracks)
//                                         the lift the tape's shift + lift asks for: on each track of the vector (a
//                                         std::vector of track numbers: its begin, end and capacity at +4, +8 and
//                                         +12), the clips cut at `from` and `to` and what lies between lifted. 1 when
//                                         posted, 0 while the work is busy
//   0x8f00c370  void tape_drop_post(u32 at)
//                                         the drop key's own post: what the tape has lifted, at frame `at`, every
//                                         lifted track on its own track. Posts nothing while the work is busy, nothing
//                                         is lifted or it would run past the tape's end: our code sees a post by the
//                                         queue's write place moving
//   0x8c051478  void task_delay(u32 ticks) the system's wait, as the posts themselves wait between their tries
//   0x8d4ee31c  u32 track_has_clip(u32 track, u32 from, u32 to)
//                                         not 0 when a clip of `track` lies over some of `from` to `to`
//   0x8d4ed944  void* clips(void), 0x8d4ed984 const u32* clip_record(void*, u32 id), 0x8d4edcb4 u32 next_clip(u32
//                                         after, u32 track): the tape's clips, to find where a track's audio ends
// For one undo step a copy or a paste (0.2), the unit's undo (src/dsp/tape_snapshots.cpp; how it was found: the
// clipboard jobs' calls of it, read in the user's image; docs/firmware-interfaces.md has undo_begin):
//   0x8fc23128  void undo_begin(i32 chunks, i32 tag)
//                                         begins one undo step before an edit: keeps the tape's clips as they are as
//                                         the step to go back to, then lets the oldest steps go until `chunks` chunks
//                                         of the tape's storage are free, then marks the tape changed
//   0x8fc22804  i32 free_chunks(void)     how many chunks no step holds
//   0x8fc22064  void mark_dirty(void)     marks the tape changed (undo_begin's last call)
// The lift-all and drop jobs call undo_begin just before their edit; the pack's table puts a call of ours there
// (copypaste_hook.s). Inside our work, after its first job, ours only marks the tape changed when the chunks the edit
// needs are free already, so the job's edit joins the step the first job began; when they are not, it calls
// undo_begin, which makes the room (a new step, which the next jobs join). It never lets a step go itself.
// With the pack 8 tracks: its own undo_begin stands at 0x8fc23128 (our calls go to it), and it hands a lift or a drop
// of tracks 1 to 4 on to the unit's jobs, so they reach our two places as on a unit without it. A lift or a drop that
// takes a track of 5 to 8 is made by 8 tracks' own code, which begins its steps itself. From its version 22 it offers
// op1f_undo_join, which joins them all (below); with an older one, those are one step a job.
// For a one-track copy pasted onto the selected track (0.4), the unit's own drop:
//   0x8f00c254  u32 track_drop_post(u32 track, u32 at, u32 0, u32 mix, u32 0)
//                                         posts the drop the tape's drop key asks for: what the clipboard holds
//                                         put onto `track` from frame `at`, written over what was there (mix 0;
//                                         shift + drop passes 1 and adds instead). 1 when posted, 0 when the
//                                         clipboard is empty, busy, or the drop would run past the tape's end. The
//                                         drop key passes the selected track and the tape's place, and 0 in the
//                                         two other words (read at its two callers in the user's image). Its job
//                                         begins an undo step as drop-all's does; the pack's table hooks that too.
// and words of the clipboard work: the queue's write place, the lifted length and the list of lifted tracks. Before
// calling any of them our code checks a CRC-32 of each function's code against OS 1.7.3's (tools/place_sum.py's sum):
// any other code and Copy Paste does nothing. Key thread only (the input function), never two at once.

#ifndef CP_HOST_TEST
static inline u32 word_at(u32 a) { return *(const volatile u32*)a; }
static u32 tracks_max() { return (&op1f_ext_api && op1f_ext_api == 1u) ? 8u : 4u; }
#else
u32 cp_host_word(u32 a);   // a computer's test plays the unit's words
static inline u32 word_at(u32 a) { return cp_host_word(a); }
u32 cp_host_tracks();
static u32 tracks_max() { return cp_host_tracks(); }
#endif
enum { PR_QWRITE = 0x84bdd934u, PR_LEN = 0x84bdd9e4u, PR_LIST_A = 0x84bdd948u, PR_LIST_B = 0x84bdd94cu,
       PR_UNDO_LIVE = 0x848cff90u };   // the undo's live record, 0 to 7 (as base 72 reads it): one back after an undo
static bool ddr(u32 a) { return a >= 0x80000000u && a < 0x90000000u && (a & 3u) == 0; }

struct CutVec { u32 head; u32* begin; u32* end; u32* cap; };
typedef u32 (*ClipBusyFn)(void);
typedef u32 (*TapeLiftAllFn)(u32 from, u32 to, const CutVec* tracks);
typedef void (*TapeDropFn)(u32 at);
typedef void (*TaskDelayFn)(u32 ticks);
typedef u32 (*HasClipFn)(u32 track, u32 from, u32 to);
typedef void* (*ClipsFn)(void);
typedef const u32* (*ClipRecordFn)(void* clips, u32 id);
typedef u32 (*NextClipFn)(u32 after, u32 track);
// 0x8f01e520  void tape_set_place(i32 place)   stores the tape's place (frames x 64), the word the unit's own code
//             sets when it puts the tape somewhere (read at its tape-loading key handler and in the tape engine, the
//             user's image); used only with the tape standing, to take the playhead back where a paste found it
//             when the unit's undo takes the paste away (0.9)
typedef void (*SetPlaceFn)(i32 place);
typedef void (*UndoBeginFn)(i32 chunks, i32 tag);
typedef i32 (*FreeChunksFn)(void);
typedef void (*MarkDirtyFn)(void);
typedef u32 (*TrackDropFn)(u32 track, u32 at, u32 zero_a, u32 mix, u32 zero_b);
enum { CUT_FNS = 13 };
static const struct { u32 at, bytes, crc; } CUT_CODE[CUT_FNS] = {
    {0x8f00bfbcu, 80u, 0x0af20d9eu},    // clip_busy
    {0x8f00c1a8u, 172u, 0xfe7bcb93u},   // tape_lift_all_post
    {0x8f00c370u, 180u, 0x3967507bu},   // tape_drop_post
    {0x8c051478u, 64u, 0x78b9aeceu},    // task_delay, its first 64 bytes
    {0x8d4ee31cu, 30u, 0x5009b35fu},    // track_has_clip
    {0x8d4ed944u, 60u, 0x5b332347u},    // clips
    {0x8d4ed984u, 160u, 0x2fdfad1au},   // clip_record
    {0x8d4edcb4u, 80u, 0xf04948c9u},    // next_clip
    {0x8fc23130u, 116u, 0xf7c9343au},   // undo_begin past its first 8 bytes, where 8 tracks puts its jump
    {0x8fc22804u, 48u, 0xef01c5d0u},    // free_chunks
    {0x8fc22064u, 20u, 0x3840cd37u},    // mark_dirty
    {0x8f00c254u, 284u, 0x1b498fcdu},   // track_drop_post
    {0x8f01e520u, 20u, 0x662139eeu},    // tape_set_place
};
enum { CUT_TAPE_END = 15876000u, CUT_WAIT_MS = 4000 };
#ifndef CP_HOST_TEST
enum { UNDO_BEGIN_AT = 0x8fc23128u };   // called at its entry: 8 tracks' own stands there when it runs
static inline void* cut_fn(u32 i) { return (void*)(unsigned long)(i == 8u ? (u32)UNDO_BEGIN_AT : CUT_CODE[i].at); }
#else
void* cp_host_fn(u32 i);   // a computer's test plays the unit's functions
static inline void* cut_fn(u32 i) { return cp_host_fn(i); }
#endif
static u32 crc32_at(u32 at, u32 bytes) {
    u32 c = 0xffffffffu;
    for (u32 i = 0; i < bytes; ++i) {
        c ^= *(const volatile u8*)(at + i);
        for (u32 b = 0; b < 8u; ++b) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}
static volatile u32 cut_ok;       // 1: the code is OS 1.7.3's (checked once by the frame function); 2: not
static volatile u32 cut_bad_at;

// What went wrong, as the tape screen says it.
enum { W_NONE, W_FIRMWARE, W_LOOP, W_MOVES, W_EMPTY, W_BUSY, W_LIFT, W_LIFTED, W_DROP, W_NO_COPY, W_END, W_ROOM,
       W_OVER, W_THREAD, W_MANY, W_EMPTY_TRACK, W_NO_CLIP };
static const char* const WHY[] = {
    "", "the firmware is not as expected", "set the loop first", "stop the tape first", "no audio in the loop",
    "the unit stayed busy: stopped", "the unit did not lift: nothing changed", "the lift went wrong",
    "a drop went wrong", "copy first: hold tape and press lift", "the copies run past the tape's end: fewer copies",
    "no room on the tape to push what follows: fewer copies", "the mix would land on the copy: move the tape",
    "not on the key thread", "too many clips after the playhead to move",
    "no audio on this track in the loop", "no clip at the playhead on this track"};

// The work: one at a time, on the key thread; its state in single words for the frame function.
enum { CUT_IDLE, CUT_RUNNING, CUT_DONE, CUT_FAILED };
enum { DID_COPY = 1, DID_PASTE = 2 };
static volatile u32 cut_state, cut_what, cut_why, cut_jobs, cut_total, cut_asked;
// The copy: where it came from and which tracks. Kept so that a paste can lift it again when the clipboard no longer
// holds it (insert's push uses the clipboard too).
static volatile u32 copy_have, copy_in, copy_len, copy_n, copy_bits, copy_all;
static u32 copy_list[8];
static volatile u32 paste_copies, paste_at, paste_end, paste_dst, paste_mixed;   // the last paste: copies, where they went, 1 when at the copy's end

static bool cut_wait_idle() {
    const ClipBusyFn busy = (ClipBusyFn)cut_fn(0);
    const TaskDelayFn delay = (TaskDelayFn)cut_fn(3);
    const u32 t0 = frame_ms;
    u32 tries = 0;
    for (;;) {
        if (busy() == 0) { delay(2); if (busy() == 0) return true; }
        delay(1);
        if (frame_ms - t0 > (u32)CUT_WAIT_MS || ++tries > 20000u) return false;
    }
}
static void cut_fail(u32 why) { cut_why = why; cut_state = CUT_FAILED; }

// One undo step for our work: on while our key-thread work runs; the clipboard's own thread reads it in its jobs.
static volatile u32 merge_on, merge_begun, merge_joined, merge_split, hook_calls;
// 8 tracks 22 or later joins the steps itself, on tracks 1 to 8 (its op1f_undo_join): then ours hands every begin to
// undo_begin, which is 8 tracks' own. Weak: without 8 tracks, or with an older one, the name is 0 and ours joins.
#ifndef CP_HOST_TEST
extern "C" int __attribute__((weak)) op1f_undo_join(int on) asm("op1f_undo_join");
#else
extern "C" int op1f_undo_join(int on);   // the test stands in for 8 tracks
#endif
// tape automation (14 or later) paints its level view over the tape screen half a second into a hold of the tape key,
// after every pack has drawn. While a box of ours is up, ours asks it to leave that view out for the frame (its
// op1f_tape_auto_draw, OP1F_TAPE_AUTO_PAGE: its marks, knobs and sound go on as before). Our file's name sorts before
// "tape automation.pack", so the asking comes before its paint. Weak: without tape automation its address is 0.
#ifndef CP_HOST_TEST
extern "C" unsigned __attribute__((weak)) op1f_tape_auto_draw(unsigned what, unsigned frame) asm("op1f_tape_auto_draw");
#else
extern "C" unsigned op1f_tape_auto_draw(unsigned what, unsigned frame);   // the test stands in for tape automation
#endif
enum { TAPE_AUTO_PAGE = 1 };
static void tape_auto_aside(u32 frame) { if (&op1f_tape_auto_draw) op1f_tape_auto_draw((unsigned)TAPE_AUTO_PAGE, (unsigned)frame); }
static volatile u32 join_8;
static void merge_start() {
    merge_begun = 0; merge_joined = 0; merge_split = 0; hook_calls = 0;
    join_8 = (&op1f_undo_join != 0 && op1f_undo_join(1) == 1) ? 1u : 0u;
    merge_on = 1;
}
static void merge_end() { merge_on = 0; if (join_8) { op1f_undo_join(0); join_8 = 0; } }
// Called by copypaste_hook.s where the lift-all and drop jobs begin their undo step (the clipboard's thread).
extern "C" void copypaste_undo_begin(i32 chunks, i32 tag) OP1F_NAMED("copypaste_undo_begin");
extern "C" void copypaste_undo_begin(i32 chunks, i32 tag) {
    hook_calls = hook_calls + 1u;
    if (join_8) { ((UndoBeginFn)cut_fn(8))(chunks, tag); return; }   // 8 tracks joins them
    if (!merge_on || !merge_begun) {
        if (merge_on) merge_begun = 1;
        ((UndoBeginFn)cut_fn(8))(chunks, tag);
        return;
    }
    // inside our work: the edit joins the step begun when its chunks are free already; else a step of its own,
    // which makes the room as the unit does (and with 8 tracks as 8 tracks does)
    if (chunks > 0 && ((FreeChunksFn)cut_fn(9))() < chunks) { ((UndoBeginFn)cut_fn(8))(chunks, tag); merge_split = merge_split + 1u; return; }
    ((MarkDirtyFn)cut_fn(10))();
    merge_joined = merge_joined + 1u;
}

// The clips of the tracks in `bits` over `from` to `to`, cut to those bounds, in the order of their starts (the
// earliest first); tail_last_end the latest end. TAIL_MOST + 1 when there are more than that.
enum { TAIL_MOST = 96 };
struct TailClip { u32 track, from, to; };
static TailClip tail[TAIL_MOST];
static u32 tail_last_end;
static u32 clips_over(u32 at, u32 to, u32 bits) {
    void* list = ((ClipsFn)cut_fn(5))();
    const ClipRecordFn rec = (ClipRecordFn)cut_fn(6);
    const NextClipFn next = (NextClipFn)cut_fn(7);
    const u32 tm = tracks_max();
    u32 n = 0; tail_last_end = at;
    for (u32 k = 0; k < tm; ++k) {
        if (!(bits & (1u << k))) continue;
        u32 id = 0xffffffffu;
        for (u32 g = 0; g < 512u; ++g) {
            id = next(id, k);
            if (id == 0xffffffffu) break;
            const u32* r = rec(list, id);
            if (!r || r[0] != k || r[6] <= at || r[5] >= to || r[6] > (u32)CUT_TAPE_END || r[5] >= r[6]) continue;
            if (n == (u32)TAIL_MOST) return TAIL_MOST + 1u;
            const u32 cf = r[5] > at ? r[5] : at, ct = r[6] < to ? r[6] : to;
            u32 j = n++;   // kept in order of starts, word by word
            while (j && tail[j - 1].from > cf) { tail[j].track = tail[j - 1].track; tail[j].from = tail[j - 1].from; tail[j].to = tail[j - 1].to; --j; }
            tail[j].track = k; tail[j].from = cf; tail[j].to = ct;
            if (ct > tail_last_end) tail_last_end = ct;
        }
    }
    return n;
}

// Does the clipboard hold `len` frames of exactly these tracks?
static bool clip_holds(u32 len, const u32* list, u32 n) {
    if (word_at(PR_LEN) != len) return false;
    const u32 la = word_at(PR_LIST_A), le = word_at(PR_LIST_B);
    if (!ddr(la) || !ddr(le) || le != la + 4u * n) return false;
    for (u32 i = 0; i < n; ++i) if (word_at(la + 4u * i) != list[i]) return false;
    return true;
}
// One lift-all of `from` to `to` on `list` (n tracks), checked; then, unless `at` is ~0, its drop at `at`.
static bool cut_lift(u32 from, u32 to, const u32* list, u32 n) {
    const TapeLiftAllFn lift_all = (TapeLiftAllFn)cut_fn(1);
    u32 tl[8]; for (u32 i = 0; i < n; ++i) tl[i] = list[i];
    CutVec v; v.head = 0; v.begin = tl; v.end = tl + n; v.cap = tl + n;
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    const u32 qw0 = word_at(PR_QWRITE);
    if (!lift_all(from, to, &v)) { cut_fail(W_LIFT); return false; }
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    ++cut_jobs;
    if (word_at(PR_QWRITE) == qw0 || !clip_holds(to - from, list, n)) { cut_fail(W_LIFTED); return false; }
    return true;
}
static bool cut_drop_to(u32 track, u32 at, bool mix) {   // onto one track, as the drop key (mix: shift + drop) does
    const TrackDropFn drop = (TrackDropFn)cut_fn(11);
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    const u32 q = word_at(PR_QWRITE);
    if (!drop(track, at, 0u, mix ? 1u : 0u, 0u) || word_at(PR_QWRITE) == q) { cut_fail(W_DROP); return false; }
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    ++cut_jobs;
    return true;
}
static bool cut_drop(u32 at) {
    const TapeDropFn drop = (TapeDropFn)cut_fn(2);
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    const u32 q = word_at(PR_QWRITE);
    drop(at);
    if (word_at(PR_QWRITE) == q) { cut_fail(W_DROP); return false; }
    if (!cut_wait_idle()) { cut_fail(W_BUSY); return false; }
    ++cut_jobs;
    return true;
}

// Tape + lift: the loop, every track with audio there, lifted and dropped straight back. One undo step (0.2); the
// tape as it was, the clipboard holding the copy.
// The clip of `track` under the place `at` (its first frame at or before it, its end after it): 1 and its bounds, or 0.
static bool clip_under(u32 track, u32 at, u32& from, u32& to) {
    void* list = ((ClipsFn)cut_fn(5))();
    const ClipRecordFn rec = (ClipRecordFn)cut_fn(6);
    const NextClipFn next = (NextClipFn)cut_fn(7);
    u32 id = 0xffffffffu;
    for (u32 g = 0; g < 512u; ++g) {
        id = next(id, track);
        if (id == 0xffffffffu) break;
        const u32* r = rec(list, id);
        if (r && r[0] == track && r[5] <= at && at < r[6] && r[6] <= (u32)CUT_TAPE_END) { from = r[5]; to = r[6]; return true; }
    }
    return false;
}

// As the unit's own keys pick what they lift (read at the lift key's handlers in the user's image): tape + lift the
// clip under the playhead on the selected track (the one the tape shows red), wherever the loop is; tape + shift +
// lift the loop's in to its out on every track with audio there. Nothing is lifted: the paste takes the clips from
// where they lie, one by one, so the tape stays as it is and a copy is no step of undo.
static void copy_work(bool all) {
    cut_state = CUT_RUNNING; cut_what = DID_COPY; cut_why = 0; cut_jobs = 0; cut_total = 0;
    Op1fTapeNow tn;
    if (cut_ok != 1u) { cut_fail(W_FIRMWARE); return; }
    if (!tape_now(tn)) { cut_fail(W_FIRMWARE); return; }
    if (!stands(tn)) { cut_fail(W_MOVES); return; }
    u32 in, out, list[8], n = 0, bits = 0;
    if (!all) {
        if (tn.track >= tracks_max() || !clip_under(tn.track, tn.place, in, out)) { cut_fail(W_NO_CLIP); return; }
        list[n++] = tn.track; bits = 1u << tn.track;
    } else {
        if (tn.loop_out <= tn.loop_in) { cut_fail(W_LOOP); return; }
        in = tn.loop_in; out = tn.loop_out;
        const HasClipFn has_clip = (HasClipFn)cut_fn(4);
        const u32 tm = tracks_max();
        for (u32 k = 0; k < tm; ++k) if (has_clip(k, in, out)) { list[n++] = k; bits |= 1u << k; }
        if (!n) { cut_fail(W_EMPTY); return; }
    }
    copy_have = 0;
    for (u32 i = 0; i < n; ++i) copy_list[i] = list[i];
    copy_in = in; copy_len = out - in; copy_n = n; copy_bits = bits; copy_all = all ? 1u : 0u; copy_have = 1;
    cut_state = CUT_DONE;
}

// Which tracks a paste writes: a one-track copy goes onto the selected track, as the unit's drop does; a copy of
// several tracks onto its own tracks, as its drop of every track does.
static u32 paste_track(const Op1fTapeNow& tn) {
    if (copy_all) return copy_n == 1u ? copy_list[0] : 0xffu;   // all tracks stay on their own
    return (copy_n == 1u && tn.track < tracks_max()) ? tn.track : (copy_n == 1u ? copy_list[0] : 0xffu);
}
static u32 paste_bits(const Op1fTapeNow& tn) {
    if (copy_all) return (1u << tracks_max()) - 1u;   // all tracks, as the unit's drop of every track: empty ones too
    return copy_n == 1u ? 1u << paste_track(tn) : copy_bits;
}
// Where a paste goes: the tape's place; inside the copy, on its own track, the copy's end.
static u32 paste_place(const Op1fTapeNow& tn) {
    const u32 p = tn.place;
    const bool same = (paste_bits(tn) & copy_bits) != 0;
    return (copy_have && same && p > copy_in && p < copy_in + copy_len) ? copy_in + copy_len : p;
}

// The red click: the copies end to end from the loop's end. Insert first moves what follows the loop's end on every
// track later by the copies' length (a lift-all and its drop), then lifts the copy again (the push took the
// clipboard) and puts it back; overwrite drops at once when the clipboard still holds the copy.
static u32 tape_sig(u32 bits) {
    void* list = ((ClipsFn)cut_fn(5))();
    const ClipRecordFn rec = (ClipRecordFn)cut_fn(6);
    const NextClipFn next = (NextClipFn)cut_fn(7);
    u32 sig = 0x811c9dc5u;
    for (u32 k = 0; k < 8u; ++k) {
        if (!(bits & (1u << k))) continue;
        u32 id = 0xffffffffu;
        for (u32 g = 0; g < 512u; ++g) {
            id = next(id, k);
            if (id == 0xffffffffu) break;
            const u32* r = rec(list, id);
            if (!r || r[0] != k) continue;
            sig = (sig ^ (r[5] + k)) * 16777619u;
            sig = (sig ^ r[6]) * 16777619u;
        }
    }
    return sig;
}
// After a paste: the tape's clips before and after it, and where the playhead stood. When the unit's undo takes the
// paste away (the clips as they were before), the playhead goes back there, if it was not moved since.
static volatile u32 undo_watch, undo_bits, undo_sig_before, undo_sig_after, undo_place_before, undo_place_after, undo_backs,
                    undo_live_before, undo_live_after;
static void paste_work(u32 copies, bool mix) {   // inserted, or (mix) added onto what lies there
    cut_state = CUT_RUNNING; cut_what = DID_PASTE; cut_why = 0; cut_jobs = 0; cut_total = 0;
    Op1fTapeNow tn;
    if (cut_ok != 1u) { cut_fail(W_FIRMWARE); return; }
    if (!copy_have) { cut_fail(W_NO_COPY); return; }
    if (!tape_now(tn)) { cut_fail(W_FIRMWARE); return; }
    if (!stands(tn)) { cut_fail(W_MOVES); return; }
    const u32 at = paste_place(tn), len = copy_len, shift = copies * len;
    if (at + shift > (u32)CUT_TAPE_END) { cut_fail(W_END); return; }
    u32 from = copy_in;
    const u32 dst = paste_track(tn), dst_bits = paste_bits(tn);
    undo_watch = 0; undo_bits = dst_bits; undo_place_before = tn.place; undo_sig_before = tape_sig(dst_bits);
    undo_live_before = word_at(PR_UNDO_LIVE) & 7u;
    const bool moved = copy_n == 1u && dst != copy_list[0];   // onto another track
    // a mix never lands on the copy itself (insert moves it out of the way first)
    if (mix && (dst_bits & copy_bits) && from < at + shift && at < from + len) { cut_fail(W_OVER); return; }
    bool pushed = false;
    if (!mix) {
        // What follows the paste's place on the tracks pasted onto (only those: 0.6) moves later, clip by clip: each
        // clip lifted on its own track and dropped `shift` later, the last first, so every clip keeps its own bounds
        // and the gaps stay gaps. A clip that runs over the paste's place is cut there; its part after it moves.
        const u32 n = clips_over(at, (u32)CUT_TAPE_END, dst_bits);
        if (n == TAIL_MOST + 1u) { cut_fail(W_MANY); return; }
        if (n) {
            if (tail_last_end + shift > (u32)CUT_TAPE_END) { cut_fail(W_ROOM); return; }
            cut_total = 2u * n;
            for (u32 i = n; i-- > 0;) {
                const TailClip& c = tail[i];
                if (!cut_lift(c.from, c.to, &c.track, 1u) || !cut_drop(c.from + shift)) return;
            }
            pushed = (copy_bits & dst_bits) != 0;   // the copy's own tracks moved too
            if (pushed && from >= at) { from += shift; copy_in = from; }   // the copy moved with what followed
        }
    }
    // The copy, clip by clip as it lies: each lifted on its own track, put back, and dropped once for each copy at
    // the same place in it, so the copies are split as the original is and the original stays as it was.
    // When insert pushed from a place inside the copy (onto another track), the copy's part after that place lies
    // `shift` later now: it is taken from there, in a second pass.
    const bool split = pushed && from < at && at < from + len;
    u32 done = 0;
    for (u32 pass = 0; pass < (split ? 2u : 1u); ++pass) {
        const u32 lo = pass ? at + shift : from, hi = split ? (pass ? from + len + shift : at) : from + len;
        const u32 base = pass ? from + shift : from;   // where the copy's start would lie for these clips
        const u32 n = clips_over(lo, hi, copy_bits);
        if (n == TAIL_MOST + 1u) { cut_fail(W_MANY); return; }
        cut_total = cut_total + n * (2u + copies); done += n;
        for (u32 i = 0; i < n; ++i) {
            const TailClip& c = tail[i];
            if (!cut_lift(c.from, c.to, &c.track, 1u) || !cut_drop(c.from)) return;
            for (u32 k = 0; k < copies; ++k) {
                const u32 to = at + k * len + (c.from - base);
                const bool ok = mix ? cut_drop_to(moved ? dst : c.track, to, true) : moved ? cut_drop_to(dst, to, false) : cut_drop(to);
                if (!ok) return;
            }
        }
    }
    if (!done) { cut_fail(W_EMPTY); return; }
    // the original no longer lies in one piece: the copy is now the one just pasted (the next paste takes it)
    if (split && moved && copies) { copy_in = at; copy_list[0] = dst; copy_bits = 1u << dst; }
    Op1fTapeNow left;   // where the drops left the playhead (each puts it at its end)
    undo_sig_after = tape_sig(dst_bits); undo_place_after = tape_now(left) ? left.place : 0xffffffffu;
    undo_live_after = word_at(PR_UNDO_LIVE) & 7u;
    // watched when the undo can be seen: the live record moved on (a step of its own; with 8 tracks too), or the clips
    undo_watch = (undo_live_after != undo_live_before || undo_sig_after != undo_sig_before) ? 1u : 0u;
    paste_copies = copies; paste_at = at; paste_end = at == tn.place ? 0u : 1u; paste_dst = moved ? dst : 0xffu;
    cut_state = CUT_DONE;
}

static void cut_copy(bool all) { merge_start(); copy_work(all); merge_end(); }
static void cut_paste(u32 copies, bool mix) { merge_start(); paste_work(copies, mix); merge_end(); }

// Once, from the frame function: is the code the one of OS 1.7.3?
static void cut_check() {
    if (cut_ok) return;
    for (u32 i = 0; i < (u32)CUT_FNS; ++i)
        if (crc32_at(CUT_CODE[i].at, CUT_CODE[i].bytes) != CUT_CODE[i].crc) { cut_bad_at = CUT_CODE[i].at; cut_ok = 2; break; }
    if (!cut_ok) cut_ok = 1;
    if (cut_ok == 1u) op1f_log(3, LOG_FILE, 30, "copypaste: the unit's lift-all and drop are as on OS 1.7.3");
    else op1f_log(2, LOG_FILE, 31, "copypaste: the code at %x is not OS 1.7.3's: copy and paste do nothing", cut_bad_at);
}

// ---------------------------------------------------------------- input

extern "C" int copypaste_input(const Op1fInput* e) OP1F_NAMED("copypaste_input");
extern "C" int copypaste_input(const Op1fInput* e) {
    if (!e || e->bytes < (u32)INPUT_LEVEL_4) return 0;
    const bool down = e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT;
    if (e->key == (u32)KEY_TAPE && e->what != (u32)OP1F_TURN) {   // watched, never taken: the tape key stays the unit's
        tape_held = down ? 1u : 0u;
        return down ? (int)OP1F_SEEN : 0;
    }
    // Tape + lift on the tape screen: copy. Tape + drop: paste.
    if (tape_held && e->mode == (u32)MODE_TAPE && (e->key == (u32)KEY_LIFT || e->key == (u32)KEY_DROP)) {
        const bool drop = e->key == (u32)KEY_DROP;
        if (drop && down) {   // held: the count starts at one; the paste waits for drop to come up
            // the steps: totals of 2-8, 12, 16, 24, 32 bars. Right after the original on its own track the original
            // counts, so one fewer copy each; elsewhere the copies alone make the total.
            Op1fTapeNow tn;
            drop_after = (copy_have && tape_now(tn) && (paste_bits(tn) & copy_bits) && paste_place(tn) == copy_in + copy_len) ? 1u : 0u;
            drop_step = 0; drop_copies = 1u; drop_turned = 0; drop_turns = 0; drop_mix = e->what == (u32)OP1F_DOWN_SHIFT ? 1u : 0u; drop_held = 1u;
            return 1;
        }
        if (!down && !drop) return 1;
        if (!drop) {
            key_last = e->key; keys_seen = keys_seen + 1u;
            if (cut_state == (u32)CUT_RUNNING) return 1;
            if (e->thread != (u32)OP1F_KEY_THREAD) { cut_what = DID_COPY; cut_fail(W_THREAD); }
            else cut_copy(e->what == (u32)OP1F_DOWN_SHIFT);
            cut_asked = cut_asked + 1u;
            return 1;
        }
    }
    // the red knob while tape + drop is held: the count
    if (drop_held && e->what == (u32)OP1F_TURN && e->key == (u32)KNOB_RED) {
        // 1024 a step (the base's measure); a turn may carry more or less than one step, so the rest is kept
        drop_turned += e->turn;
        const i32 steps = drop_turned >= 0 ? drop_turned >> 10 : -((-drop_turned) >> 10);
        drop_turned -= steps * 1024;
        const i32 n = (i32)drop_step + steps;
        const u32 most = drop_after ? (u32)STEPS_AFTER_N : (u32)STEPS_ELSE_N;
        drop_step = n < 0 ? 0u : n >= (i32)most ? most - 1u : (u32)n;
        drop_copies = (drop_after ? STEPS_AFTER : STEPS_ELSE)[drop_step];
        drop_turns = drop_turns + 1u;
        return 1;
    }
    // drop up (tape still held or not): paste what was counted
    if (drop_held && e->key == (u32)KEY_DROP && !down && e->what != (u32)OP1F_TURN) {
        drop_held = 0u;
        key_last = e->key; keys_seen = keys_seen + 1u;
        if (cut_state == (u32)CUT_RUNNING) return 1;
        paste_mixed = drop_mix;
        if (e->thread != (u32)OP1F_KEY_THREAD) { cut_what = DID_PASTE; cut_fail(W_THREAD); }
        else cut_paste(drop_copies, paste_mixed != 0u);
        cut_asked = cut_asked + 1u;
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the marks and the message

// The message's mark, 21 x 21: a red disc with "!" (went wrong, or a limit to know), an orange one with "!" (do this
// first), a green one with a tick (done). Worked out once, 4 x 4 samples a pixel, each sign's ink centred on the
// disc's middle both ways.
enum { MARK = 21 };   // odd, so its middle can sit exactly on the middle of the text's lowercase (9 tall)
static u8 mark_circle[MARK * MARK], mark_tick[MARK * MARK], mark_bang[MARK * MARK], marks_made;
static bool in_stroke(i32 px, i32 py, i32 ax, i32 ay, i32 bx, i32 by, i32 half) {   // within half of the segment a-b (all x8)
    const i32 dx = bx - ax, dy = by - ay, qx = px - ax, qy = py - ay;
    const i32 len2 = dx * dx + dy * dy, dot = qx * dx + qy * dy;
    if (dot < 0 || dot > len2) return false;
    const i32 cr = qx * dy - qy * dx;
    return cr * cr <= half * half * len2;   // 32 bits hold it at this scale: no 64-bit multiply (the loader offers none)
}
static bool in_disc(i32 px, i32 py, i32 cx, i32 cy, i32 r) { const i32 dx = px - cx, dy = py - cy; return dx * dx + dy * dy <= r * r; }
static void make_marks() {
    const i32 M = MARK * 4;   // the middle, in eighths of a pixel
    for (i32 y = 0; y < MARK; ++y) for (i32 x = 0; x < MARK; ++x) {
        u32 inc = 0, tick = 0, bang = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
            const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1;
            if (in_disc(px, py, M, M, M)) ++inc;
            if (in_stroke(px, py, M - 36, M - 1, M - 12, M + 23, 9) || in_stroke(px, py, M - 12, M + 23, M + 36, M - 25, 9)
                || in_disc(px, py, M - 12, M + 23, 9)) ++tick;
            if ((px > M - 9 && px < M + 9 && py > M - 45 && py < M + 13) || in_disc(px, py, M, M + 35, 10)) ++bang;
        }
        mark_circle[y * MARK + x] = (u8)(inc * 255u / 16u);
        mark_tick[y * MARK + x] = (u8)(tick * 255u / 16u);
        mark_bang[y * MARK + x] = (u8)(bang * 255u / 16u);
    }
    marks_made = 1;
}
static i32 paint_mark(void* c, i32 x, i32 baseline, unsigned col) {   // the mark for this colour; answers the text's x
    if (col != PRED && col != PGREEN && col != PORANGE) return x;
    if (!marks_made) make_marks();
    const i32 y = baseline - 15;   // the disc's middle on the middle of size 16's lowercase (9 tall)
    op1f_paint_mask(c, x, y, MARK, MARK, mark_circle, MARK, col);
    op1f_paint_mask(c, x, y, MARK, MARK, col == PGREEN ? mark_tick : mark_bang, MARK, PBLACK);
    return x + MARK + 8;
}
// The message, size 16: one line, or two when it is wider than the room (after ": " when both halves fit).
enum { FOOT_Y1 = 192, FOOT_Y2 = 213, FOOT_RIGHT = 464 };
#define FOOT_FONT aa::kInter16
static void paint_foot(void* c, i32 y1, const char* t, unsigned col) {
    const i32 tx = paint_mark(c, 16, y1, col), room = FOOT_RIGHT - tx;
    if (text_width(FOOT_FONT, t) <= room) { text(c, FOOT_FONT, tx, y1, t, col); return; }
    char one[96]; u32 cut = 0;
    for (u32 i = 0; t[i] && i + 1u < sizeof one; ++i) {
        if (t[i] != ' ') continue;
        for (u32 k = 0; k < i; ++k) one[k] = t[k];
        one[i] = 0;
        if (text_width(FOOT_FONT, one) <= room) cut = i; else break;
    }
    for (u32 i = 0; t[i] && t[i + 1] && i + 2u < sizeof one; ++i) {
        if (t[i] != ':' || t[i + 1] != ' ') continue;
        for (u32 k = 0; k <= i; ++k) one[k] = t[k];
        one[i + 1] = 0;
        if (text_width(FOOT_FONT, one) <= room && text_width(FOOT_FONT, t + i + 2) <= room) { cut = i + 1; break; }
    }
    if (!cut) { text(c, aa::kInter14, tx, y1, t, col); return; }
    for (u32 k = 0; k < cut; ++k) one[k] = t[k];
    one[cut] = 0;
    text(c, FOOT_FONT, tx, y1, one, col);
    text(c, FOOT_FONT, tx, y1 + (FOOT_Y2 - FOOT_Y1), t + cut + 1, col);
}


// ---------------------------------------------------------------- the message

static const char* msg;   // a line for the tape screen
static unsigned msg_col;
static u32 msg_until;     // on the tape screen: shown until this time of the frame clock
// After tape + lift, a moment: the length copied, over "copied" (the tape itself shows no change).
static char copied_text[24];
static volatile u32 copied_until;
static char msg_text[72];
static void say(const char* s, unsigned col) { msg = s; msg_col = col; msg_until = frame_ms + 2500u; }

// On the tape screen, for a moment after tape + lift or a paste: the message on a black band at the screen's foot.
static void paint_note(void* c) {
    op1f_paint_box(c, 0, 172, 480, 68, PBLACK);
    paint_foot(c, 199, msg, msg_col);
}

// What the key thread did, said once in the log and as a message.
static u32 seen_asked, seen_keys;
static void report() {
    if (seen_keys != keys_seen) { seen_keys = keys_seen; op1f_log(3, LOG_FILE, 36, "copypaste: tape + key %u", key_last); }
    if (seen_asked == cut_asked || cut_state == (u32)CUT_RUNNING) return;
    seen_asked = cut_asked;
    msg_text[0] = 0;
    if (cut_state == (u32)CUT_DONE && cut_what == (u32)DID_COPY) {
        u32 at = put_text(msg_text, 0, sizeof msg_text, "copied ");
        at = put_length(msg_text, at, sizeof msg_text, copy_len);
        at = put_text(msg_text, at, sizeof msg_text, copy_n == 1u ? ": track " : ": tracks ");
        for (u32 i = 0; i < copy_n; ++i) { if (i) at = put_text(msg_text, at, sizeof msg_text, " "); at = put_num(msg_text, at, sizeof msg_text, copy_list[i] + 1u); }
        put_length(copied_text, 0, sizeof copied_text, copy_len); copied_until = frame_ms + 1200u; if (!copied_until) copied_until = 1u;
        op1f_log(3, LOG_FILE, 32, "copypaste: copied %u frames from %u, %u track(s); undo: %u begin(s) seen, %u joined, %u apart", copy_len, copy_in, copy_n, hook_calls, merge_joined, merge_split);
    } else if (cut_state == (u32)CUT_DONE) {
        u32 at = put_text(msg_text, 0, sizeof msg_text, paste_mixed ? "mixed " : "pasted ");
        if (paste_copies > 1u) { at = put_num(msg_text, at, sizeof msg_text, paste_copies); at = put_text(msg_text, at, sizeof msg_text, " x "); }
        at = put_length(msg_text, at, sizeof msg_text, copy_len);
        at = put_text(msg_text, at, sizeof msg_text, paste_end ? " at the loop's end" : " at the playhead");
        if (paste_dst < 8u) { at = put_text(msg_text, at, sizeof msg_text, ", track "); put_num(msg_text, at, sizeof msg_text, paste_dst + 1u); }
        op1f_log(3, LOG_FILE, 33, "copypaste: pasted %u copies (knob events %u) at %u: %u job(s); undo: %u begin(s) seen, %u joined, %u apart, 8 tracks joins %u", paste_copies, drop_turns, paste_at, cut_jobs, hook_calls, merge_joined, merge_split, join_8);
    } else if (cut_state == (u32)CUT_FAILED) {
        const u32 w = cut_why < sizeof WHY / sizeof WHY[0] ? cut_why : 0u;
        say(WHY[w], (w == W_LOOP || w == W_MOVES || w == W_NO_COPY || w == W_OVER || w == W_NO_CLIP) ? PORANGE : PRED);
        op1f_log(2, LOG_FILE, 34, "copypaste: %s stopped (%u) after %u of %u job(s): %s", cut_what == (u32)DID_COPY ? "copy" : "paste",
                 cut_why, cut_jobs, cut_total, WHY[w]);
    }
}

enum { COUNT_GAP = 8 };   // between the length and "copied"
#define COUNT_FONT aa::kInter24
#define COUNT_WORD_FONT aa::kInter14
// While tape + drop is held, the count as the unit shows its count-in (matched by eye from the unit's screen, nothing
// of it copied): a white box with round corners, two square cells side by side, the left filled orange with the drop
// sign (a white arrow pointing down), the right black with the number ("+" before it for a mix). After tape + lift,
// a moment: one black cell in the same frame with the length over "copied". Corners and arrow are worked out here,
// 4 x 4 samples a pixel.
enum { BOX_LINE = 4, BOX_R = 10, CELL = 56, CELL_R = BOX_R - BOX_LINE, BOX_Y = 97, BOX_H = 2 * BOX_LINE + CELL, NUM_PAD = 11 };
static const unsigned PCOUNT = C(0xf2643a);   // the count-in's orange, by eye
static u8 corner[2][BOX_R * BOX_R * 4], arrow[CELL * CELL], shapes_made;   // corner[k]: four corners of radius BOX_R / CELL_R
static void make_shapes() {
    const i32 radius[2] = {BOX_R, CELL_R};
    for (u32 k = 0; k < 2; ++k) {
        const i32 r = radius[k];
        for (u32 q = 0; q < 4; ++q) for (i32 y = 0; y < r; ++y) for (i32 x = 0; x < r; ++x) {
            u32 in = 0;   // the circle's middle at the corner cell's inner corner: q 0 top left, 1 top right, 2 bottom left, 3 bottom right
            for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
                const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1;
                const i32 dx = (q & 1u) ? px : r * 8 - px, dy = (q & 2u) ? py : r * 8 - py;
                if (dx * dx + dy * dy <= r * r * 64) ++in;
            }
            corner[k][q * r * r + y * r + x] = (u8)(in * 255u / 16u);
        }
    }
    for (i32 y = 0; y < CELL; ++y) for (i32 x = 0; x < CELL; ++x) {
        u32 in = 0;
        for (i32 sy = 0; sy < 4; ++sy) for (i32 sx = 0; sx < 4; ++sx) {
            const i32 px = x * 8 + sx * 2 + 1, py = y * 8 + sy * 2 + 1, m = CELL * 4;   // eighths; m the middle
            const i32 dx = px - m < 0 ? m - px : px - m;
            const bool shaft = dx <= 3 * 8 && py >= 14 * 8 && py <= 32 * 8;                   // 6 px wide
            const bool head = py >= 28 * 8 && py <= 42 * 8 && dx * 14 <= (42 * 8 - py) * 13;  // 26 px wide at its top (no division: the loader has none)
            if (shaft || head) ++in;
        }
        arrow[y * CELL + x] = (u8)(in * 255u / 16u);
    }
    shapes_made = 1;
}
static void round_box(void* c, i32 x, i32 y, i32 w, i32 h, u32 k, unsigned col) {   // k 0: the frame's radius, 1: a cell's
    const i32 r = k ? CELL_R : BOX_R;
    op1f_paint_box(c, x + r, y, w - 2 * r, h, col);
    op1f_paint_box(c, x, y + r, r, h - 2 * r, col);
    op1f_paint_box(c, x + w - r, y + r, r, h - 2 * r, col);
    const u8* m = corner[k];
    op1f_paint_mask(c, x, y, r, r, m, r, col);
    op1f_paint_mask(c, x + w - r, y, r, r, m + r * r, r, col);
    op1f_paint_mask(c, x, y + h - r, r, r, m + 2 * r * r, r, col);
    op1f_paint_mask(c, x + w - r, y + h - r, r, r, m + 3 * r * r, r, col);
}
// The count's number: '+' and digits only, Inter Light 44 (digits.h), its ink centred in a cell both ways.
static const big::Glyph& big_glyph(char ch) { return big::kDigits44Glyphs[ch == '+' ? 0 : 1 + (ch - '0')]; }
static i32 big_ink(const char* t) {   // the ink's width, the first glyph's left to the last's right
    i32 w16 = 0, last_x = 0, last_right = 0;
    for (const char* p = t; *p; ++p) { const big::Glyph& g = big_glyph(*p); last_x = (w16 + 8) >> 4; last_right = g.x + g.w; w16 += g.adv16; }
    return t[0] ? last_x + last_right - big_glyph(t[0]).x : 0;
}
static void big_text_centred(void* c, i32 cx, i32 cy, const char* t, unsigned col) {
    i32 w16 = 0, top = 0, bottom = 0, last_x = 0, last_right = 0;
    for (const char* p = t; *p; ++p) {
        const big::Glyph& g = big_glyph(*p);
        if (p == t || g.y < top) top = g.y;
        if (p == t || g.y + g.h > bottom) bottom = g.y + g.h;
        last_x = (w16 + 8) >> 4; last_right = g.x + g.w;
        w16 += g.adv16;
    }
    if (!t[0]) return;
    const i32 left = big_glyph(t[0]).x, ink = last_x + last_right - left;   // the ink, first glyph's left to last's right
    i32 at16 = (cx - ink / 2 - left) << 4;
    const i32 base = cy - (top + bottom) / 2;
    for (const char* p = t; *p; ++p) {
        const big::Glyph& g = big_glyph(*p);
        op1f_paint_mask(c, ((at16 + 8) >> 4) + g.x, base + g.y, g.w, g.h, big::kDigits44Data + g.at, g.w, col);
        at16 += g.adv16;
    }
}
static void paint_count(void* c, u32 n, bool mix) {
    if (!shapes_made) make_shapes();
    char num[8]; u32 at = 0;
    if (mix) at = put_text(num, 0, sizeof num, "+");
    put_num(num, at, sizeof num, n);
    // the number's cell as wide as the widest count needs (32, or +32 for a mix), so it stands still as the knob turns
    const i32 most = big_ink(mix ? "+32" : "32") + 2 * NUM_PAD, num_w = most > CELL ? most : CELL;
    const i32 w = 3 * BOX_LINE + CELL + num_w, x = (480 - w) / 2;
    const i32 left = x + BOX_LINE, right = left + CELL + BOX_LINE, top = BOX_Y + BOX_LINE;
    round_box(c, x, BOX_Y, w, BOX_H, 0, PWHITE);
    round_box(c, left, top, CELL, CELL, 1, PCOUNT);
    op1f_paint_mask(c, left, top, CELL, CELL, arrow, CELL, PWHITE);
    round_box(c, right, top, num_w, CELL, 1, PBLACK);
    big_text_centred(c, right + num_w / 2, top + CELL / 2, num, PWHITE);
}
static void paint_copied(void* c, const char* len) {
    if (!shapes_made) make_shapes();
    const aa::Glyph &digit = glyph(COUNT_FONT, '0'), &tall = glyph(COUNT_WORD_FONT, 'd'), &low = glyph(COUNT_WORD_FONT, 'p');
    const i32 lw = text_width(COUNT_FONT, len), inner = (lw > 2 * CELL + BOX_LINE ? lw : 2 * CELL + BOX_LINE);
    const i32 w = inner + 2 * BOX_LINE, x = (480 - w) / 2, top = BOX_Y + BOX_LINE;
    round_box(c, x, BOX_Y, w, BOX_H, 0, PWHITE);
    round_box(c, x + BOX_LINE, top, inner, CELL, 1, PBLACK);
    const i32 ink = digit.h + COUNT_GAP + (low.y + low.h - tall.y), y0 = top + (CELL - ink) / 2;
    text(c, COUNT_FONT, (480 - lw) / 2, y0 - digit.y, len, PWHITE);
    text(c, COUNT_WORD_FONT, (480 - text_width(COUNT_WORD_FONT, "copied")) / 2, y0 + digit.h + COUNT_GAP - tall.y, "copied", P6);
}

// ---------------------------------------------------------------- the frame

static u32 started_log, undo_frames;
static void undo_check() {
    if (!undo_watch || cut_state == (u32)CUT_RUNNING || cut_ok != 1u || (++undo_frames & 7u)) return;
    Op1fTapeNow tn;
    if (!tape_now(tn) || !stands(tn)) { undo_watch = 0; return; }   // played or recording: the owner has moved on
    if (undo_place_after == 0xffffffffu) undo_place_after = tn.place;   // where the paste left it
    if (tn.place != undo_place_after) { undo_watch = 0; return; }     // moved by the owner: leave it
    // the undo of ours: the live record back where the paste found it (the clips as they were, when those differ)
    const u32 now = tape_sig(undo_bits), live = word_at(PR_UNDO_LIVE) & 7u;
    if (live == undo_live_after && now == undo_sig_after) return;   // as the paste left it
    undo_watch = 0;
    if (undo_live_after != undo_live_before ? live != undo_live_before : false) return;   // another edit
    if (undo_sig_after != undo_sig_before && now != undo_sig_before) return;               // the clips: not ours
    ((SetPlaceFn)cut_fn(12))((i32)(undo_place_before << 6));
    undo_backs = undo_backs + 1u;
    op1f_log(3, LOG_FILE, 37, "copypaste: undo of a paste: the playhead back from %u to %u", undo_place_after, undo_place_before);
}

extern "C" void copypaste_frame(const Op1fFrame* now) OP1F_NAMED("copypaste_frame");
extern "C" void copypaste_frame(const Op1fFrame* now) {
    if (!now || now->bytes < (u32)FRAME_LEVEL_4) return;
    frame_ms = now->ms;
    if (!started_log) { started_log = 1; op1f_log(3, LOG_FILE, 9, "copypaste: started (version %u, shown %s)", (u32)VERSION, VERSION_SHOWN); }
#ifndef CP_HOST_TEST   // a computer has none of the unit's memory to read
    cut_check();
#endif
    undo_check();
    report();
    if (now->canvas && drop_held && now->mode == (u32)MODE_TAPE) { tape_auto_aside(now->frame); paint_count(now->canvas, drop_copies, drop_mix != 0u); }
    else if (now->canvas && copied_until && now->mode == (u32)MODE_TAPE && (i32)(copied_until - now->ms) > 0) { tape_auto_aside(now->frame); paint_copied(now->canvas, copied_text); }
    else if (now->canvas && msg && now->mode == (u32)MODE_TAPE && (i32)(msg_until - now->ms) > 0) paint_note(now->canvas);
}
