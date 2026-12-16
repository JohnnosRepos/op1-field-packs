// Copy Paste on a pretend unit: the unit's lift and drop played with a clipboard, a two-place queue and snapshots.
// Checks tape + lift (the loop copied, the tape as it was), tape + drop, the paste by overwrite and by
// insert (what follows the loop moved later on every track), a paste after the clipboard took something else (the
// copy lifted again), and the refusals.
// c++ -std=gnu++11 -O1 -w -I. -I../../module -o /tmp/cpflow tests/flow_test.cpp && /tmp/cpflow
#include <cstdio>
#include <cstring>
#include <vector>
#define CP_HOST_TEST 1
#define static_assert(...) typedef int cp_no_assert_on_the_host
#include "../copypaste.cpp"
#undef static_assert

static int fails;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

const Op1fCard op1f_card_copy_paste = {};
const char op1f_level_6 = 1;

static Op1fTapeNow tape;
static std::vector<int> track[8];
extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
// the screen, when a test wants to look at it (tests/render.cpp)
static unsigned short* screen;
extern "C" void op1f_paint_box(void*, int x, int y, int w, int h, unsigned col) {
    if (!screen) return;
    for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) if (i >= 0 && i < 480 && j >= 0 && j < 240) screen[j * 480 + i] = (unsigned short)col;
}
extern "C" void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* a, int stride, unsigned col) {
    if (!screen) return;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int X = x + i, Y = y + j, k = a[j * stride + i];
        if (X < 0 || X >= 480 || Y < 0 || Y >= 240 || !k) continue;
        unsigned short& p = screen[Y * 480 + X];
        const int r0 = (p >> 11) & 31, g0 = (p >> 5) & 63, b0 = p & 31, r1 = (col >> 11) & 31, g1 = (col >> 5) & 63, b1 = col & 31;
        p = (unsigned short)(((r0 + (r1 - r0) * k / 255) << 11) | ((g0 + (g1 - g0) * k / 255) << 5) | (b0 + (b1 - b0) * k / 255));
    }
}
extern "C" int op1f_tape_now(Op1fTapeNow* n) { if (!n || n->bytes < 32) return 1; *n = tape; n->bytes = 32; return 0; }

static std::vector<int> clip_audio; static u32 clip_len_w, clip_n, clip_tracks[8], q_write, busy_ticks, lifts, drops_made;
static const u32 LIST_AT = 0x8cb07408u;
static u32 host_tracks = 4;
static u32 live_rec;   // the undo's live record: one on for a step, one back for an undo
u32 cp_host_tracks() { return host_tracks; }
u32 cp_host_word(u32 a) {
    if (a == PR_QWRITE) return q_write;
    if (a == PR_UNDO_LIVE) return live_rec;
    if (a == PR_LEN) return clip_len_w;
    if (a == PR_LIST_A) return LIST_AT;
    if (a == PR_LIST_B) return LIST_AT + 4u * clip_n;
    if (a >= LIST_AT && a < LIST_AT + 32u) return clip_tracks[(a - LIST_AT) / 4u];
    return 0;
}
static std::vector<std::vector<int> > history[8];
// The tape's clips: each track's, as from and to frames, kept in order. A lift cuts the clips at its bounds and takes
// what is between; a drop makes one clip over all it drops (as the unit does: gaps in it come back inside one clip).
typedef std::vector<std::pair<u32, u32> > Clips;
static Clips segs[8];
static std::vector<Clips> seg_history[8];
static void cut_out(u32 k, u32 from, u32 to) {
    Clips out;
    for (size_t i = 0; i < segs[k].size(); ++i) {
        const u32 a = segs[k][i].first, b = segs[k][i].second;
        if (b <= from || a >= to) { out.push_back(segs[k][i]); continue; }
        if (a < from) out.push_back(std::make_pair(a, from));
        if (b > to) out.push_back(std::make_pair(to, b));
    }
    segs[k] = out;
}
static void add_clip(u32 k, u32 from, u32 to) {
    cut_out(k, from, to);
    size_t i = 0; while (i < segs[k].size() && segs[k][i].first < from) ++i;
    segs[k].insert(segs[k].begin() + i, std::make_pair(from, to));
}
static i32 free_now = 100000;   // free chunks of the tape's storage
static void snap_keep();
static void snap() { live_rec = (live_rec + 1u) & 7u; snap_keep(); }
static void snap_keep() { for (int k = 0; k < 8; ++k) { history[k].push_back(track[k]); seg_history[k].push_back(segs[k]); } }
static u32 stuck_busy, fail_drop_at;   // the edits never idle; the n-th one-track drop refused (0: none)
static u32 h_busy() { return (busy_ticks || stuck_busy) ? 1u : 0u; }
static u32 h_lift(u32 from, u32 to, const CutVec* v) {
    if (busy_ticks || from >= to) return 0;
    copypaste_undo_begin(0, -1);   // the lift-all job begins its undo step, through the pack's table
    const u32 n = (u32)(v->end - v->begin);
    clip_n = n; clip_len_w = to - from; clip_audio.assign((size_t)n * (to - from), 0);
    for (u32 i = 0; i < n; ++i) {
        const u32 tk = v->begin[i]; clip_tracks[i] = tk;
        std::vector<int>& t = track[tk];
        for (u32 f = from; f < to; ++f) if (f < t.size()) { clip_audio[(size_t)i * (to - from) + (f - from)] = t[f]; t[f] = 0; }
        cut_out(tk, from, to);
    }
    q_write ^= 1u; busy_ticks = 5; ++lifts; return 1;
}
static u32 h_has_clip(u32 tk, u32 from, u32 to) {
    for (size_t i = 0; i < segs[tk].size(); ++i) if (segs[tk][i].first < to && segs[tk][i].second > from) return 1;
    return 0;
}
static void h_drop(u32 at) {
    if (busy_ticks || !clip_n || at + clip_len_w > OP1F_TAPE_FRAMES) return;
    copypaste_undo_begin((i32)clip_n * 2, -1);   // the drop job, likewise
    free_now -= (i32)clip_n * 2;                 // the drop takes its chunks
    for (u32 i = 0; i < clip_n; ++i) {
        std::vector<int>& t = track[clip_tracks[i]];
        if (t.size() < at + clip_len_w) t.resize(at + clip_len_w, 0);
        for (u32 f = 0; f < clip_len_w; ++f) t[at + f] = clip_audio[(size_t)i * clip_len_w + f];
        add_clip(clip_tracks[i], at, at + clip_len_w);
    }
    q_write ^= 1u; busy_ticks = 7; ++drops_made; tape.place = at + clip_len_w;   // as the unit: the playhead to the drop's end
}
static u32 drops_to;
static u32 mixes;
static u32 h_track_drop(u32 tk, u32 at, u32, u32 mix, u32) {   // the drop key's: the clipboard's one track onto `tk`
    if (busy_ticks || clip_n != 1u || at + clip_len_w > OP1F_TAPE_FRAMES) return 0;
    if (fail_drop_at && --fail_drop_at == 0) return 0;
    copypaste_undo_begin(2, -1);   // its job begins an undo step, through the pack's table
    free_now -= 2;
    std::vector<int>& t = track[tk];
    if (t.size() < at + clip_len_w) t.resize(at + clip_len_w, 0);
    for (u32 f = 0; f < clip_len_w; ++f) t[at + f] = mix ? t[at + f] + clip_audio[f] : clip_audio[f];
    add_clip(tk, at, at + clip_len_w);
    if (mix) ++mixes;
    q_write ^= 1u; busy_ticks = 7; ++drops_made; ++drops_to; tape.place = at + clip_len_w; return 1;
}
static void h_delay(u32 ticks) { for (u32 i = 0; i < (ticks ? ticks : 1u); ++i) if (busy_ticks) --busy_ticks; frame_ms += 1; }
static u32 h_rec[7];
static void* h_clips() { return (void*)h_rec; }
static const u32* h_clip_record(void*, u32 id) {   // id: track x 64 + its clip's place
    const u32 k = id / 64u, i = id % 64u;
    if (k >= 8u || i >= segs[k].size()) return 0;
    std::memset(h_rec, 0, sizeof h_rec); h_rec[0] = k; h_rec[5] = segs[k][i].first; h_rec[6] = segs[k][i].second; return h_rec;
}
static u32 h_next_clip(u32 after, u32 k) {
    const u32 i = after == 0xffffffffu ? 0u : after % 64u + 1u;
    return i < segs[k].size() ? k * 64u + i : 0xffffffffu;
}
static u32 steps, dirty;
static int t8 = 0, t8_join = 0;   // 8 tracks 22 stood in for: present, and its join state
static u32 asides, aside_what;   // tape automation stood in for: its op1f_tape_auto_draw asked
extern "C" unsigned op1f_tape_auto_draw(unsigned what, unsigned) { ++asides; aside_what = what; return what; }
extern "C" int op1f_undo_join(int on) { if (!t8) return 0; t8_join = on ? 1 : 0; return 1; }
static void h_undo_begin(i32 need, i32) {
    if (free_now < need) free_now = need;   // makes the room
    if (t8 && t8_join == 2) { ++dirty; return; }
    if (t8 && t8_join == 1) t8_join = 2;
    snap(); ++steps; ++dirty;
}
static i32 h_free() { return free_now; }
static void h_dirty() { ++dirty; }
static void undo_once() {
    live_rec = (live_rec + 7u) & 7u;
    for (int k = 0; k < 8; ++k) { track[k] = history[k].back(); history[k].pop_back(); segs[k] = seg_history[k].back(); seg_history[k].pop_back(); }
}
static u32 places_set;
static void h_set_place(i32 p) { tape.place = (u32)p >> 6; ++places_set; }
void* cp_host_fn(u32 i) {
    switch (i) { case 0: return (void*)&h_busy; case 1: return (void*)&h_lift; case 2: return (void*)&h_drop; case 4: return (void*)&h_has_clip;
                 case 5: return (void*)&h_clips; case 6: return (void*)&h_clip_record; case 7: return (void*)&h_next_clip;
                 case 8: return (void*)&h_undo_begin; case 9: return (void*)&h_free; case 10: return (void*)&h_dirty;
                 case 11: return (void*)&h_track_drop; case 12: return (void*)&h_set_place;
                 default: return (void*)&h_delay; }
}

static u32 ms = 1000;
static void frame() {
    Op1fFrame f; std::memset(&f, 0, sizeof f); f.bytes = 40; f.ms = ms; f.mode = 2;
    copypaste_frame(&f); ms += 16;
}
static int key(u32 k, u32 what, bool = false) {
    Op1fInput e; std::memset(&e, 0, sizeof e); e.bytes = 40; e.what = what; e.key = k; e.mode = 2; e.thread = OP1F_KEY_THREAD;
    return copypaste_input(&e);
}
static int turn(u32 knob, int by) {
    Op1fInput e; std::memset(&e, 0, sizeof e); e.bytes = 40; e.what = OP1F_TURN; e.key = knob; e.turn = by; e.mode = 2; e.thread = OP1F_KEY_THREAD;
    return copypaste_input(&e);
}
static void tape_drop_n(int turns, bool shift = false) {
    key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, shift ? OP1F_DOWN_SHIFT : OP1F_DOWN, false);
    for (int i = 0; i < (turns < 0 ? -turns : turns); ++i) turn(3, turns < 0 ? -1024 : 1024);
    frame(); key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame();
}
static int pattern(u32 k, u32 f) { return (int)((k + 1u) * 1000u + (f % 7919u) + 1u); }
static void reset(u32 li, u32 len, u32 audio_bits) {
    for (int k = 0; k < 8; ++k) { history[k].clear(); seg_history[k].clear(); segs[k].clear(); track[k].assign(li + len, 0); }
    for (u32 k = 0; k < 4; ++k) if (audio_bits & (1u << k)) {
        for (u32 f = li; f < li + len; ++f) track[k][f] = pattern(k, f);
        add_clip(k, li, li + len);
    }
    std::memset(&tape, 0, sizeof tape); tape.bytes = 32; tape.loop_in = li; tape.loop_out = li + len; tape.place = li; tape.flags = OP1F_TAPE_LOOP;
    clip_n = 0; clip_len_w = 0; busy_ticks = 0; lifts = 0; drops_made = 0; steps = 0;
    cut_state = CUT_IDLE; copy_have = 0; msg = 0; cut_ok = 1;
}
static void tape_lift(bool all = true) { key(KEY_TAPE, OP1F_DOWN, false); key(KEY_LIFT, all ? OP1F_DOWN_SHIFT : OP1F_DOWN, false); key(KEY_LIFT, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame(); }
static void tape_shift_drop() { key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, OP1F_DOWN_SHIFT, false); key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame(); }
static void tape_drop() { key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, OP1F_DOWN, false); key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame(); }
static bool holds_copy(u32 k, u32 li, u32 len, u32 at) {   // track k holds the loop's audio at `at`
    if (track[k].size() < at + len) return false;
    for (u32 f = 0; f < len; f += 97) if (track[k][at + f] != pattern(k, li + f)) return false;
    return true;
}

static void place(u32 p) { tape.place = p; }
static bool holds_copy_on(u32 k, u32 src, u32 li, u32 len, u32 at) {   // track k holds track src's loop at `at`
    if (track[k].size() < at + len) return false;
    for (u32 f = 0; f < len; f += 97) if (track[k][at + f] != pattern(src, li + f)) return false;
    return true;
}

int main() {
    const u32 li = 88200, len = 88200;
    // tape + shift + lift: every track with audio (1 and 3); nothing lifted, the tape untouched, no undo step
    reset(li, len, 5u);
    std::vector<int> t0 = track[0], t2 = track[2];
    tape_lift(true);
    CHECK(cut_state == CUT_DONE && copy_have && copy_n == 2 && copy_bits == 5u && copy_len == len && copy_in == li && copy_all);
    CHECK(lifts == 0 && drops_made == 0 && track[0] == t0 && track[2] == t2 && steps == 0);
    CHECK(!msg && copy_n == 2 && copy_list[0] == 0 && copy_list[1] == 2 && copied_until);   // done: no foot message, the copied box
    // tape + lift: the clip under the playhead on the selected track, wherever the loop is; none there: refused
    reset(li, len, 5u); tape.track = 2; tape.loop_in = 0; tape.loop_out = 10; place(li + 100);
    tape_lift(false); CHECK(cut_state == CUT_DONE && copy_n == 1 && copy_list[0] == 2 && !copy_all && copy_in == li && copy_len == len);
    tape.track = 1; tape_lift(false); CHECK(cut_state == CUT_FAILED && cut_why == W_NO_CLIP && msg_col == PORANGE);
    tape.track = 2; place(li + len); tape_lift(false); CHECK(cut_state == CUT_FAILED && cut_why == W_NO_CLIP);   // just past its end
    tape.loop_out = tape.loop_in; place(li); tape_lift(false); CHECK(cut_state == CUT_DONE);   // no loop needed
    // one clip of several: only that one
    {
        reset(0, 1000, 1u); segs[0].clear(); track[0].assign(3000, 1); add_clip(0, 0, 1000); add_clip(0, 1000, 2500); add_clip(0, 2500, 3000);
        place(1200); tape_lift(false); CHECK(copy_in == 1000 && copy_len == 1500);
    }

    // tape + drop, the playhead inside the copy: one copy at its end, inserted; one undo step; again: another
    reset(li, len, 5u); tape_lift(true); place(li + len / 2); steps = 0;
    std::vector<int> before0 = track[0];
    tape_drop();
    CHECK(cut_state == CUT_DONE && steps == 1 && paste_at == li + len && paste_end == 1);
    CHECK(holds_copy(0, li, len, li) && holds_copy(0, li, len, li + len) && holds_copy(2, li, len, li + len));
    CHECK(!msg && paste_end);
    undo_once(); CHECK(track[0] == before0);
    for (int i = 0; i < 16; ++i) frame();
    CHECK(tape.place == li + len / 2);   // the undo took the playhead back where the paste found it
    tape_drop(); tape_drop(); CHECK(steps == 3 && holds_copy(0, li, len, li + len) && holds_copy(0, li, len, li + 2 * len));

    // the playhead before the copy: the copy goes there, the original moves later
    reset(li, len, 1u); tape_lift(false); place(0); steps = 0;
    tape_drop(); CHECK(cut_state == CUT_DONE && paste_at == 0 && paste_end == 0 && holds_copy(0, li, len, 0) && holds_copy(0, li, len, li + len) && steps == 1);
    CHECK(!paste_end);

    // at the loop's end, a paste onto track 1: track 2 (not pasted onto) stays where it is
    reset(li, len, 1u);
    track[1].assign(li + 3 * len, 0); for (u32 f = li + len; f < li + 2 * len; ++f) track[1][f] = 77 + (int)(f % 3);
    add_clip(1, li + len, li + 2 * len);
    std::vector<int> tail(track[1].begin() + li + len, track[1].begin() + li + 2 * len);
    tape_lift(false); place(li + len); lifts = 0; drops_made = 0; steps = 0;
    std::vector<int> pre1 = track[1], pre0 = track[0];
    tape_drop();
    CHECK(cut_state == CUT_DONE && steps == 1 && lifts == 1 && drops_made == 2);   // the copy: lift, back, once
    CHECK(holds_copy(0, li, len, li + len) && holds_copy(0, li, len, li));
    CHECK(track[1] == pre1);
    undo_once(); CHECK(track[1] == pre1 && track[0] == pre0);

    // John's test: track 1 four clips of a bar (A, B, B, B), track 2 one clip from bar 2 into bar 5. Copy bar 1, paste
    // at its end: track 1 A A B B B, five clips of a bar; track 2 a bar later, one clip.
    {
        const u32 bar = 1000;
        reset(0, bar, 1u);
        track[0].assign(4 * bar, 0); for (u32 f = 0; f < 4 * bar; ++f) track[0][f] = pattern(0, f);
        segs[0].clear(); for (u32 b = 0; b < 4; ++b) add_clip(0, b * bar, (b + 1) * bar);
        track[1].assign(4 * bar + bar / 2, 0); for (u32 f = bar; f < 4 * bar + bar / 2; ++f) track[1][f] = 55;
        add_clip(1, bar, 4 * bar + bar / 2);
        const Clips s0 = segs[0], s1 = segs[1]; const std::vector<int> a0 = track[0];
        tape_lift(false); CHECK(copy_have && copy_n == 1 && copy_len == bar);
        place(bar); steps = 0;
        tape_drop();
        CHECK(cut_state == CUT_DONE && steps == 1);
        CHECK(segs[0].size() == 5); for (u32 b = 0; b < 5 && b < segs[0].size(); ++b) CHECK(segs[0][b] == std::make_pair(b * bar, (b + 1) * bar));
        CHECK(segs[1] == s1);   // track 2 not pasted onto: where it was
        for (u32 f = 2 * bar; f < 5 * bar; f += 37) CHECK(track[0][f] == pattern(0, f - bar));
        undo_once(); CHECK(segs[0] == s0 && segs[1] == s1 && track[0] == a0);
        // a bar into the middle of a 2-bar clip: cut there, the second half a bar later
        reset(0, bar, 1u); track[0].resize(3 * bar, 0); for (u32 f = bar; f < 3 * bar; ++f) track[0][f] = 7;
        segs[0].clear(); add_clip(0, 0, bar); add_clip(0, bar, 3 * bar);
        tape_lift(false); place(2 * bar); tape_drop();
        Clips want; want.push_back(std::make_pair(0u, bar)); want.push_back(std::make_pair(bar, 2 * bar)); want.push_back(std::make_pair(2 * bar, 3 * bar)); want.push_back(std::make_pair(3 * bar, 4 * bar));
        CHECK(cut_state == CUT_DONE && segs[0] == want && holds_copy(0, 0, bar, 2 * bar) && track[0][3 * bar + 5] == 7);
    }
    // A loop over several clips with a gap: the copy split as the original, the gap a gap
    {
        const u32 bar = 1000;
        reset(0, 4 * bar, 1u);
        segs[0].clear(); add_clip(0, 0, bar); add_clip(0, bar, 2500); add_clip(0, 3000, 4 * bar);
        for (u32 f = 2500; f < 3000; ++f) track[0][f] = 0;
        const Clips s0 = segs[0];
        tape_lift(true); place(4 * bar); steps = 0;
        tape_drop(); CHECK(cut_state == CUT_DONE && steps == 1);
        Clips want = s0; want.push_back(std::make_pair(4 * bar, 5 * bar)); want.push_back(std::make_pair(5 * bar, 6500u)); want.push_back(std::make_pair(7000u, 8 * bar));
        CHECK(segs[0] == want);
        for (u32 f = 0; f < 4 * bar; f += 13) CHECK(track[0][4 * bar + f] == track[0][f]);
        undo_once(); CHECK(segs[0] == s0);
    }

    // a one-track copy goes onto the selected track: track 1's bar onto track 3
    {
        reset(li, len, 1u); tape_lift(false); CHECK(copy_n == 1);
        tape.track = 2; place(li + len); steps = 0; drops_to = 0;
        std::vector<int> t0b = track[0];
        tape_drop();
        CHECK(cut_state == CUT_DONE && steps == 1 && drops_to == 1 && paste_dst == 2);
        CHECK(holds_copy_on(2, 0, li, len, li + len) && track[0] == t0b);
        CHECK(paste_dst == 2);
        undo_once(); CHECK(track[0] == t0b);
        // the playhead inside the copy, onto another track: there, not at the copy's end
        reset(li, len, 1u); tape_lift(false); tape.track = 2; place(li + len / 2);
        tape_drop(); CHECK(cut_state == CUT_DONE && paste_at == li + len / 2 && holds_copy_on(2, 0, li, len, li + len / 2));
        CHECK(copy_in == li && copy_list[0] == 0 && segs[0].size() == 1);   // track 1 untouched
        tape.track = 3; place(0); tape_drop(); CHECK(cut_state == CUT_DONE && holds_copy_on(3, 0, li, len, 0));
        // every-track copy of one track: stays on its own track whatever is selected
        reset(li, len, 1u); tape_lift(true); tape.track = 2; place(li + len); drops_to = 0;
        tape_drop(); CHECK(cut_state == CUT_DONE && drops_to == 0 && holds_copy(0, li, len, li + len));
        tape.track = 0;
    }

    // tape + shift + drop: mixed onto what lies there, nothing pushed; onto the copy itself: refused
    {
        reset(li, len, 1u); track[0].resize(li + 2 * len, 0); for (u32 f = li + len; f < li + 2 * len; ++f) track[0][f] = 3;
        add_clip(0, li + len, li + 2 * len);
        tape_lift(false); place(li + len); steps = 0; mixes = 0; lifts = 0;
        tape_shift_drop();
        CHECK(cut_state == CUT_DONE && steps == 1 && mixes == 1 && lifts == 1 && paste_mixed);
        for (u32 f = 0; f < len; f += 97) CHECK(track[0][li + len + f] == 3 + pattern(0, li + f));
        CHECK(track[0].size() == li + 2 * len);   // nothing moved later
        place(li - len / 2); tape_shift_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_OVER);
        // onto another track
        reset(li, len, 1u); tape_lift(false); tape.track = 3; place(li); mixes = 0;
        tape_shift_drop(); CHECK(cut_state == CUT_DONE && mixes == 1 && holds_copy_on(3, 0, li, len, li)); tape.track = 0;
    }

    // John's test: track 1 bar 1 onto track 3 at bar 1. Track 3 empty: just pasted there, tracks 1 and 2 unmoved.
    // Track 3 with audio from there: that moves later, the others still unmoved.
    {
        const u32 bar = 1000;
        reset(0, bar, 3u); const Clips s0 = segs[0], s1 = segs[1];
        tape_lift(false); tape.track = 2; place(0);
        tape_drop(); CHECK(cut_state == CUT_DONE && holds_copy_on(2, 0, 0, bar, 0) && segs[0] == s0 && segs[1] == s1 && segs[2].size() == 1);
        reset(0, bar, 3u);
        track[2].assign(2 * bar, 0); for (u32 f = 0; f < 2 * bar; ++f) track[2][f] = 4; add_clip(2, 0, 2 * bar);
        tape_lift(false); tape.track = 2; place(0);
        tape_drop(); CHECK(cut_state == CUT_DONE && holds_copy_on(2, 0, 0, bar, 0) && segs[0] == s0 && segs[1] == s1);
        CHECK(segs[2].size() == 2 && segs[2][1] == std::make_pair(bar, 3 * bar) && track[2][bar + 5] == 4);
        tape.track = 0;
    }

    // held drop + red knob: three copies end to end, one step; turned down below one: one; other knobs: not taken
    {
        reset(li, len, 1u); tape_lift(false); place(li + len); steps = 0;
        CHECK(key(KEY_TAPE, OP1F_DOWN, false) == 0 || true);
        key(KEY_DROP, OP1F_DOWN, false); CHECK(cut_state == CUT_DONE || cut_state == CUT_IDLE);   // nothing yet
        CHECK(steps == 0 && drop_held == 1);
        CHECK(turn(3, 1024) == 1 && turn(3, 1024) == 1 && drop_copies == 3 && turn(0, 1024) == 0 && drop_copies == 3);
        frame(); key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame();
        CHECK(cut_state == CUT_DONE && steps == 1 && paste_copies == 3 );
        for (u32 c = 1; c <= 3; ++c) CHECK(holds_copy(0, li, len, li + c * len));
        reset(li, len, 1u); tape_lift(false); place(li + len); tape_drop_n(-5);
        CHECK(cut_state == CUT_DONE && paste_copies == 1);
        CHECK(turn(3, 1024) == 0);   // not held: the knob is the unit's
        reset(li, len, 1u); tape_lift(false); place(li + len); tape_drop_n(40);
        CHECK(paste_copies == 31 || cut_why == W_END || cut_why == W_ROOM);   // right after the original: 31 + it = 32
        // the steps: right after the original 1-7, 11, 15, 23, 31; elsewhere 1-8, 12, 16, 24, 32
        reset(li, len, 1u); tape_lift(false); place(li + len);
        key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, OP1F_DOWN, false);
        for (int i = 0; i < 8; ++i) turn(3, 1024);
        CHECK(drop_after == 1 && drop_copies == 15);
        turn(3, -1024); turn(3, -1024); CHECK(drop_copies == 7);
        key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame();
        reset(li, len, 1u); tape_lift(false); tape.track = 3; place(li);
        key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, OP1F_DOWN, false);
        for (int i = 0; i < 9; ++i) turn(3, 1024);
        CHECK(drop_after == 0 && drop_copies == 16);
        for (int i = 0; i < 9; ++i) turn(3, 1024);
        CHECK(drop_copies == 32);
        drop_held = 0; tape.track = 0;
    }

    // undo of a paste: the playhead back where the paste found it; moved by the owner first, or another edit: left alone
    {
        reset(li, len, 1u); tape_lift(false); place(li + len); places_set = 0;
        tape_drop_n(3);
        CHECK(cut_state == CUT_DONE && undo_watch == 1);
        CHECK(paste_copies == 4 && tape.place == li + 5 * len);   // the drops leave it at the end of the last copy
        for (int i = 0; i < 16; ++i) frame();
        CHECK(places_set == 0 && undo_watch == 1);
        undo_once(); for (int i = 0; i < 16; ++i) frame();
        CHECK(places_set == 1 && tape.place == li + len && undo_watch == 0);
        // moved first: left
        reset(li, len, 1u); tape_lift(false); place(li + len); places_set = 0;
        tape_drop_n(3); for (int i = 0; i < 16; ++i) frame();
        tape.place = 5; for (int i = 0; i < 16; ++i) frame();
        undo_once(); for (int i = 0; i < 16; ++i) frame();
        CHECK(places_set == 0 && tape.place == 5);
    }

    // a stock drop outside our work: its own step, as ever
    steps = 0; clip_n = 1; clip_len_w = 100; clip_tracks[0] = 0; h_drop(5000); CHECK(steps == 1 && !merge_on);

    // the tape's storage short of free chunks: a drop begins a step of its own (which makes the room)
    reset(li, len, 1u); tape_lift(false); steps = 0; free_now = 0; place(li + len);
    tape_drop(); CHECK(cut_state == CUT_DONE && steps == 3 && merge_split == 2); free_now = 100000;   // the lift; 2 drops short
    CHECK(holds_copy(0, li, len, li + len));

    // with 8 tracks 22: every begin goes to its undo_begin, which joins them; switched off after
    t8 = 1; reset(li, len, 1u); tape_lift(false); steps = 0; place(li + len);
    tape_drop(); CHECK(cut_state == CUT_DONE && steps == 1 && join_8 == 0 && t8_join == 0 && merge_joined == 0);
    steps = 0; clip_n = 1; clip_len_w = 100; clip_tracks[0] = 0; h_drop(9000); CHECK(steps == 1);
    t8 = 0;

    // refusals: no copy yet; the tape moving; no audio in the loop; no loop; a firmware not as expected
    reset(li, len, 1u); tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_NO_COPY && lifts == 0 && msg_col == PORANGE);
    reset(li, len, 1u); tape.flags |= OP1F_TAPE_MOVES; tape_lift(); CHECK(cut_state == CUT_FAILED && cut_why == W_MOVES && lifts == 0);
    reset(li, len, 0u); tape_lift(); CHECK(cut_state == CUT_FAILED && cut_why == W_EMPTY && lifts == 0 && msg_col == PRED);
    reset(li, len, 1u); tape.loop_out = tape.loop_in; tape_lift(); CHECK(cut_state == CUT_FAILED && cut_why == W_LOOP && msg_col == PORANGE);
    reset(li, len, 1u); cut_ok = 2; tape_lift(); CHECK(cut_state == CUT_FAILED && cut_why == W_FIRMWARE && lifts == 0);
    // lift or drop without the tape key, or in another mode: the unit's own
    reset(li, len, 1u); CHECK(key(KEY_LIFT, OP1F_DOWN) == 0 && key(KEY_DROP, OP1F_DOWN) == 0 && lifts == 0);
    { Op1fInput e; std::memset(&e, 0, sizeof e); e.bytes = 40; e.what = OP1F_DOWN; e.key = KEY_TAPE; e.mode = 0; copypaste_input(&e);
      e.key = KEY_DROP; CHECK(copypaste_input(&e) == 0 && drops_made == 0); e.key = KEY_TAPE; e.what = OP1F_UP; copypaste_input(&e); }

    std::printf(fails ? "%d check(s) failed\n" : "all checks passed\n", fails);
    return fails ? 1 : 0;
}
