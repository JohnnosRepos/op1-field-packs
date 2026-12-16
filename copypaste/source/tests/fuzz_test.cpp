// Copy Paste against a reference model: thousands of random tapes, copies and pastes on the pretend unit of
// flow_test.cpp, each result checked against what the pack promises, worked out here on its own:
//   tape + lift          the clip under the playhead on the selected track; nothing on the tape changes
//   tape + shift + lift  the loop's in to its out on every track with a clip there; nothing changes; no loop: refused
//   tape + drop          the copies at the playhead (at the copy's end when the playhead stands inside it, on its own
//                        track), inserted: what follows on the tracks pasted onto moves later; other tracks untouched
//   tape + shift + drop  the copies added onto what lies there; nothing moves; onto the copy itself: refused
//   the copies keep the original's clips and gaps; one paste is one undo step; the undo gives back the tape exactly
//   and puts the playhead back where the paste found it; the red knob's steps
// c++ -std=gnu++11 -O1 -w -I. -I../../module -o /tmp/cpfuzz tests/fuzz_test.cpp && /tmp/cpfuzz [runs] [seed]
#define main flow_main
#include "flow_test.cpp"
#undef main
#include <cstdlib>
#include <algorithm>

static u32 rs = 12345u;
static u32 rnd(u32 n) { rs = rs * 1664525u + 1013904223u; return n ? (rs >> 8) % n : 0u; }
static const u32 BAR = 100;   // frames; small, so the tapes stay small

static int audio_at(const std::vector<int>& t, u32 f) { return f < t.size() ? t[f] : 0; }
static bool same_audio(const std::vector<int>& a, const std::vector<int>& b) {
    const size_t n = std::max(a.size(), b.size());
    for (size_t f = 0; f < n; ++f) if (audio_at(a, (u32)f) != audio_at(b, (u32)f)) return false;
    return true;
}
// A random tape: on each track a few clips, whole bars or not, apart or touching, each frame's audio unique.
static void random_tape(u32 tm) {
    for (int k = 0; k < 8; ++k) { history[k].clear(); seg_history[k].clear(); segs[k].clear(); track[k].clear(); }
    for (u32 k = 0; k < tm; ++k) {
        u32 at = rnd(3) * BAR / 2;
        const u32 n = rnd(5);
        for (u32 i = 0; i < n; ++i) {
            at += rnd(3) == 0 ? 0u : (rnd(4) + 1) * BAR / 2;                 // touching, or a gap
            const u32 len = rnd(4) == 0 ? rnd(BAR * 2) + 7 : (rnd(3) + 1) * BAR;   // odd lengths too
            if (track[k].size() < at + len) track[k].resize(at + len, 0);
            for (u32 f = at; f < at + len; ++f) track[k][f] = (int)((k + 1) * 1000000 + f + 1);
            add_clip(k, at, at + len);
            at += len;
        }
    }
    std::memset(&tape, 0, sizeof tape); tape.bytes = 32; tape.flags = OP1F_TAPE_LOOP;
    clip_n = 0; clip_len_w = 0; busy_ticks = 0; lifts = 0; drops_made = 0; steps = 0; free_now = 100000;
    cut_state = CUT_IDLE; copy_have = 0; msg = 0; cut_ok = 1; drop_held = 0; t8_join = 0;
}
static u32 tape_last(u32 tm) { u32 e = 0; for (u32 k = 0; k < tm; ++k) if (!segs[k].empty()) e = std::max(e, segs[k].back().second); return e; }

struct Copy { bool ok; u32 why, in, len, bits, list[8], n; bool all; };
static Copy expect_copy(bool all, u32 tm) {
    Copy c; std::memset(&c, 0, sizeof c); c.all = all;
    if (!all) {
        const u32 k = tape.track;
        for (size_t i = 0; i < segs[k].size(); ++i)
            if (segs[k][i].first <= tape.place && tape.place < segs[k][i].second) {
                c.ok = true; c.in = segs[k][i].first; c.len = segs[k][i].second - c.in; c.bits = 1u << k; c.list[c.n++] = k; return c;
            }
        c.why = W_NO_CLIP; return c;
    }
    if (tape.loop_out <= tape.loop_in) { c.why = W_LOOP; return c; }
    for (u32 k = 0; k < tm; ++k) if (h_has_clip(k, tape.loop_in, tape.loop_out)) { c.bits |= 1u << k; c.list[c.n++] = k; }
    if (!c.n) { c.why = W_EMPTY; return c; }
    c.ok = true; c.in = tape.loop_in; c.len = tape.loop_out - tape.loop_in; return c;
}
// The clips of `segs` over [from, to), cut there, moved by `by`.
static Clips clips_in(const Clips& s, u32 from, u32 to, i32 by) {
    Clips out;
    for (size_t i = 0; i < s.size(); ++i) {
        const u32 a = std::max(s[i].first, from), b = std::min(s[i].second, to);
        if (a < b) out.push_back(std::make_pair((u32)(a + by), (u32)(b + by)));
    }
    return out;
}

static u32 edge_splits;
// A copy of the loop lifts each clip's part inside the loop and puts it back: a clip that runs over the loop's in or
// out comes back split there, as the unit's own lift of the loop splits it. The model expects that.
static Clips split_at(const Clips& s, u32 a, u32 b) {
    Clips out;
    for (size_t i = 0; i < s.size(); ++i) {
        std::vector<u32> cuts; cuts.push_back(s[i].first);
        if (s[i].first < a && a < s[i].second) cuts.push_back(a);
        if (s[i].first < b && b < s[i].second) cuts.push_back(b);
        cuts.push_back(s[i].second);
        for (size_t j = 0; j + 1 < cuts.size(); ++j) out.push_back(std::make_pair(cuts[j], cuts[j + 1]));
    }
    return out;
}
static u32 runs_done, copies_ok, copies_refused, pastes_ins, pastes_mix, pastes_refused, undos, places_back;

static void one_run(u32 tm, bool with8) {
    host_tracks = tm; t8 = with8 ? 1 : 0;
    random_tape(tm);
    const u32 last = tape_last(tm) + BAR;
    // the copy
    tape.track = rnd(tm);
    tape.place = rnd(last);
    if (rnd(4)) { tape.loop_in = rnd(last); tape.loop_out = tape.loop_in + (rnd(3) + 1) * BAR / (rnd(2) + 1); } else tape.loop_in = tape.loop_out = 0;
    const bool all = rnd(3) == 0;
    const std::vector<int> t0[8] = {track[0], track[1], track[2], track[3], track[4], track[5], track[6], track[7]};
    Clips s0[8]; for (int k = 0; k < 8; ++k) s0[k] = segs[k];
    const Copy want = expect_copy(all, tm);
    steps = 0;
    tape_lift(all);
    ++runs_done;
    for (int k = 0; k < 8; ++k) CHECK(same_audio(track[k], t0[k]) && segs[k] == s0[k]);   // a copy changes nothing
    CHECK(steps == 0);
    if (!want.ok) { CHECK(cut_state == CUT_FAILED && cut_why == want.why && !copy_have); ++copies_refused; return; }
    CHECK(cut_state == CUT_DONE && copy_have && copy_in == want.in && copy_len == want.len && copy_bits == want.bits && copy_n == want.n);
    if (!(cut_state == CUT_DONE && copy_have)) return;
    ++copies_ok;

    // the paste
    const bool mix = rnd(4) == 0;
    tape.track = rnd(3) ? tape.track : rnd(tm);
    switch (rnd(4)) {
        case 0: tape.place = want.in + rnd(want.len); break;            // inside the copy
        case 1: tape.place = want.in + want.len; break;                 // its end
        default: tape.place = rnd(last + BAR); break;
    }
    const u32 dst_bits = want.all ? ((1u << tm) - 1u) : (1u << tape.track);
    const bool on_copy = (dst_bits & want.bits) != 0;
    const u32 at = (on_copy && want.in < tape.place && tape.place < want.in + want.len) ? want.in + want.len : tape.place;
    const bool after = on_copy && at == want.in + want.len;
    const u32 turns = rnd(4) ? rnd(4) : rnd(14);
    static const u32 ELSE[12] = {1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 24, 32}, AFTER[11] = {1, 2, 3, 4, 5, 6, 7, 11, 15, 23, 31};
    const u32 copies = after ? AFTER[std::min(turns, 10u)] : ELSE[std::min(turns, 11u)];
    const u32 len = want.len, shift = copies * len;
    // the source of each track pasted onto: a one-track copy goes onto the selected track; every track onto its own
    u32 src[8]; for (u32 k = 0; k < 8; ++k) src[k] = 0xff;
    if (want.all) { for (u32 i = 0; i < want.n; ++i) src[want.list[i]] = want.list[i]; } else src[tape.track] = want.list[0];
    // refusals
    u32 why = 0;
    if (mix && on_copy && want.in < at + shift && at < want.in + want.len) why = W_OVER;
    u32 tail_end = 0, tail_n = 0;
    if (!mix) for (u32 k = 0; k < tm; ++k) if (dst_bits & (1u << k)) for (size_t i = 0; i < segs[k].size(); ++i)
        if (segs[k][i].second > at) { ++tail_n; tail_end = std::max(tail_end, segs[k][i].second); }
    if (!why && at + shift > (u32)CUT_TAPE_END) why = W_END;
    const std::vector<int> t1[8] = {track[0], track[1], track[2], track[3], track[4], track[5], track[6], track[7]};
    Clips s1[8]; for (int k = 0; k < 8; ++k) s1[k] = segs[k];
    const u32 place_before = tape.place;
    steps = 0; places_set = 0;
    key(KEY_TAPE, OP1F_DOWN, false); key(KEY_DROP, mix ? OP1F_DOWN_SHIFT : OP1F_DOWN, false);
    for (u32 i = 0; i < turns; ++i) turn(3, 1024);
    CHECK(drop_copies == copies && drop_after == (after ? 1u : 0u));
    frame(); key(KEY_DROP, OP1F_UP, false); key(KEY_TAPE, OP1F_UP, false); frame();
    if (why) { CHECK(cut_state == CUT_FAILED && cut_why == why); ++pastes_refused;
        for (int k = 0; k < 8; ++k) CHECK(same_audio(track[k], t1[k]) && segs[k] == s1[k]);
        return; }
    if (cut_state != CUT_DONE) { std::printf("  run %u: paste failed (%u) at %u copies %u mix %d\n", runs_done, cut_why, at, copies, mix); CHECK(cut_state == CUT_DONE); return; }
    CHECK(steps == 1);   // one undo step
    // the clips as the paste finds them, the loop's edges cut in the copy's own tracks
    Clips s1c[8]; for (u32 k = 0; k < 8; ++k) s1c[k] = (want.all && (want.bits & (1u << k))) ? split_at(s1[k], want.in, want.in + len) : s1[k];
    // the audio
    for (u32 k = 0; k < 8; ++k) {
        std::vector<int> want_t = t1[k];
        if (k < tm && (dst_bits & (1u << k)) && src[k] != 0xff) {
            const u32 s = src[k];
            std::vector<int> piece(len); for (u32 f = 0; f < len; ++f) piece[f] = audio_at(t1[s], want.in + f);
            if (mix) {
                if (want_t.size() < at + shift) want_t.resize(at + shift, 0);
                for (u32 c = 0; c < copies; ++c) for (u32 f = 0; f < len; ++f) want_t[at + c * len + f] += piece[f];
            } else {
                std::vector<int> out(t1[k].begin(), t1[k].begin() + std::min<size_t>(at, t1[k].size()));
                out.resize(at, 0);
                for (u32 c = 0; c < copies; ++c) out.insert(out.end(), piece.begin(), piece.end());
                for (size_t f = at; f < t1[k].size(); ++f) out.push_back(t1[k][f]);
                want_t = out;
            }
        } else if (k < tm && (dst_bits & (1u << k)) && !mix) {   // pasted onto but nothing of the copy for it: pushed
            std::vector<int> out(t1[k].begin(), t1[k].begin() + std::min<size_t>(at, t1[k].size()));
            out.resize(at, 0); out.resize(at + shift, 0);
            for (size_t f = at; f < t1[k].size(); ++f) out.push_back(t1[k][f]);
            want_t = out;
        }
        if (!same_audio(track[k], want_t)) {
            std::printf("  run %u: track %u audio differs (copy %u+%u on %x all %d, paste at %u x%u onto %x mix %d)\n", runs_done, k + 1, want.in, len, want.bits, want.all, at, copies, dst_bits, mix);
            CHECK(same_audio(track[k], want_t));
        }
        // the clips (insert only: a mix's clips are the unit's own matter)
        if (!mix) {
            Clips want_s;
            if (k < tm && (dst_bits & (1u << k))) {
                want_s = clips_in(s1c[k], 0, at, 0);
                if (src[k] != 0xff) for (u32 c = 0; c < copies; ++c) {
                    const Clips cc = clips_in(s1c[src[k]], want.in, want.in + len, (i32)(at + c * len) - (i32)want.in);
                    want_s.insert(want_s.end(), cc.begin(), cc.end());
                }
                const Clips tail = clips_in(s1c[k], at, 0xffffffffu - shift, (i32)shift);
                want_s.insert(want_s.end(), tail.begin(), tail.end());
            } else want_s = s1c[k];
            if (segs[k] != want_s) {
                std::printf("  run %u: track %u clips differ (paste at %u x%u len %u)\n   got:", runs_done, k + 1, at, copies, len);
                for (size_t i = 0; i < segs[k].size(); ++i) std::printf(" %u-%u", segs[k][i].first, segs[k][i].second);
                std::printf("\n  want:"); for (size_t i = 0; i < want_s.size(); ++i) std::printf(" %u-%u", want_s[i].first, want_s[i].second);
                std::printf("\n");
                CHECK(segs[k] == want_s);
            }
        }
    }
    mix ? ++pastes_mix : ++pastes_ins;
    if (want.all) for (u32 i = 0; i < want.n; ++i) {   // count the loop edges that split an original clip
        const u32 k = want.list[i];
        for (size_t j = 0; j < s1[k].size(); ++j) {
            if (s1[k][j].first < want.in && want.in < s1[k][j].second) ++edge_splits;
            if (s1[k][j].first < want.in + len && want.in + len < s1[k][j].second) ++edge_splits;
        }
    }
    // the undo: the tape exactly as it was, and the playhead back
    for (int i = 0; i < 16; ++i) frame();
    undo_once(); ++undos;
    for (int k = 0; k < 8; ++k) CHECK(same_audio(track[k], t1[k]) && segs[k] == s1[k]);
    for (int i = 0; i < 16; ++i) frame();
    if (!(places_set == 1 && tape.place == place_before)) std::printf("  run %u: playhead %u, before %u; mix %d at %u x%u len %u; watch %u sig %x/%x\n", runs_done, tape.place, place_before, mix, at, copies, len, undo_watch, undo_sig_before, undo_sig_after);
    CHECK(places_set == 1 && tape.place == place_before);
    if (places_set) ++places_back;
}

static int key_on(u32 k, u32 what, u32 mode, u32 thread) {
    Op1fInput e; std::memset(&e, 0, sizeof e); e.bytes = 40; e.what = what; e.key = k; e.mode = mode; e.thread = thread;
    return copypaste_input(&e);
}
static void same_tape(const std::vector<int>* t, const Clips* sg, int line) {
    for (int k = 0; k < 8; ++k) if (!same_audio(track[k], t[k]) || segs[k] != sg[k]) { std::printf("FAIL %s:%d the tape changed (track %d)\n", __FILE__, line, k + 1); ++fails; return; }
}
#define KEEP std::vector<int> kt[8]; Clips ks[8]; for (int k = 0; k < 8; ++k) { kt[k] = track[k]; ks[k] = segs[k]; }
#define SAME same_tape(kt, ks, __LINE__)
// One case at a time: the refusals the random runs seldom or never reach, the keys, a failure halfway, the undo.
static void directed() {
    host_tracks = 4; t8 = 0;
    // no copy yet
    random_tape(4); segs[0].clear(); track[0].assign(400, 0); for (u32 f = 0; f < 100; ++f) track[0][f] = 5; add_clip(0, 0, 100);
    { KEEP; tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_NO_COPY); SAME; }
    // the tape moving: copy and paste refused
    tape.place = 50; tape_lift(false); CHECK(cut_state == CUT_DONE);
    tape.flags |= OP1F_TAPE_MOVES;
    { KEEP; tape_lift(false); CHECK(cut_why == W_MOVES); tape_drop(); CHECK(cut_why == W_MOVES); SAME; }
    tape.flags &= ~(u32)OP1F_TAPE_MOVES;
    // recording: the same
    tape.flags |= OP1F_TAPE_RECORDS;
    { KEEP; tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_MOVES); SAME; }
    tape.flags &= ~(u32)OP1F_TAPE_RECORDS;
    // not OS 1.7.3: nothing done
    cut_ok = 2; { KEEP; tape_drop(); CHECK(cut_why == W_FIRMWARE); tape_lift(true); CHECK(cut_why == W_FIRMWARE); SAME; } cut_ok = 1;
    // the edits never idle: refused, nothing done, no undo step
    stuck_busy = 1; tape.place = 200; steps = 0;
    { KEEP; tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_BUSY && steps == 0); SAME; }
    stuck_busy = 0;
    // a key from another thread than the keys': refused
    { KEEP; key(KEY_TAPE, OP1F_DOWN); key_on(KEY_DROP, OP1F_DOWN, 2, OP1F_KEY_THREAD); key_on(KEY_DROP, OP1F_UP, 2, OP1F_KEY_THREAD + 1u);
      key(KEY_TAPE, OP1F_UP); frame(); CHECK(cut_state == CUT_FAILED && cut_why == W_THREAD); SAME; }
    // too many clips to move after the playhead
    random_tape(4);
    track[1].assign(20000, 0);
    for (u32 i = 0; i < 100; ++i) { for (u32 f = 1000 + i * 20; f < 1000 + i * 20 + 10; ++f) track[1][f] = 7; add_clip(1, 1000 + i * 20, 1000 + i * 20 + 10); }
    for (u32 f = 0; f < 100; ++f) track[1][f] = 9; add_clip(1, 0, 100);
    tape.track = 1; tape.place = 10; tape_lift(false); CHECK(cut_state == CUT_DONE);
    tape.place = 500; { KEEP; tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_MANY); SAME; }
    // ...but a mix moves nothing: allowed there
    tape.place = 500; tape_shift_drop(); CHECK(cut_state == CUT_DONE);
    // the tape's end: the copies past it, or what follows pushed past it
    random_tape(4); track[2].assign(100, 0); for (u32 f = 0; f < 100; ++f) track[2][f] = 3; add_clip(2, 0, 100);
    tape.track = 2; tape.place = 0; tape_lift(false);
    tape.place = (u32)CUT_TAPE_END - 50; { KEEP; tape_drop(); CHECK(cut_state == CUT_FAILED && cut_why == W_END); SAME; }
    // a drop refused halfway: stopped with the red mark, and the one undo takes back all that was done
    random_tape(4); track[0].assign(1000, 0); for (u32 f = 0; f < 100; ++f) track[0][f] = 4; add_clip(0, 0, 100);
    for (u32 f = 300; f < 400; ++f) track[0][f] = 6; add_clip(0, 300, 400);
    tape.track = 0; tape.place = 0; tape_lift(false); tape.track = 3; tape.place = 200;
    { KEEP; steps = 0; fail_drop_at = 3; tape_drop_n(3);
      CHECK(cut_state == CUT_FAILED && cut_why == W_DROP && msg_col == PRED && steps == 1);
      undo_once(); SAME; fail_drop_at = 0; }
    // keys: lift and drop in other modes, or without the tape key, are the unit's; the red knob too unless drop is held
    random_tape(4); track[0].assign(100, 1); add_clip(0, 0, 100); tape.place = 0;
    CHECK(key_on(KEY_DROP, OP1F_DOWN, 2, OP1F_KEY_THREAD) == 0 && key_on(KEY_DROP, OP1F_UP, 2, OP1F_KEY_THREAD) == 0);
    key(KEY_TAPE, OP1F_DOWN); CHECK(key_on(KEY_LIFT, OP1F_DOWN, 1, OP1F_KEY_THREAD) == 0); key(KEY_TAPE, OP1F_UP);
    CHECK(turn(3, 1024) == 0 && turn(0, 1024) == 0);
    // the tape key let go before drop: the paste still comes when drop comes up
    tape_lift(false); tape.place = 100; steps = 0;
    key(KEY_TAPE, OP1F_DOWN); key(KEY_DROP, OP1F_DOWN); turn(3, 1024); key(KEY_TAPE, OP1F_UP); key(KEY_DROP, OP1F_UP); frame();
    CHECK(cut_state == CUT_DONE && paste_copies == 2 && steps == 1);
    // two pastes, two undos: the first undo takes the playhead back to where the second paste found it
    random_tape(4); track[0].assign(100, 1); add_clip(0, 0, 100);
    tape.place = 0; tape_lift(false); tape.place = 100; tape_drop(); const u32 p1 = tape.place; tape_drop();
    for (int i = 0; i < 16; ++i) frame();
    undo_once(); for (int i = 0; i < 16; ++i) frame(); CHECK(tape.place == p1);
    undo_once(); for (int i = 0; i < 16; ++i) frame(); CHECK(tape.place == p1);   // the second undo: the unit's alone
    // tape automation asked to leave its held view out while a box of ours is up, and not otherwise
    {   static unsigned char dummy;
        auto canvas_frame = [](){ Op1fFrame f; std::memset(&f, 0, sizeof f); f.bytes = 40; f.ms = frame_ms; f.mode = 2; f.frame = 7; f.canvas = &dummy; copypaste_frame(&f); };
        random_tape(4); track[0].assign(100, 1); add_clip(0, 0, 100); tape.place = 0;
        copied_until = 0; msg = 0; asides = 0; canvas_frame(); CHECK(asides == 0);
        tape_lift(false); asides = 0; canvas_frame(); CHECK(asides == 1 && aside_what == 1u);   // the copied box
        frame_ms += 2000; asides = 0; canvas_frame(); CHECK(asides == 0);          // gone
        key(KEY_TAPE, OP1F_DOWN); key(KEY_DROP, OP1F_DOWN); canvas_frame(); CHECK(asides == 1);   // the count box
        key(KEY_DROP, OP1F_UP); key(KEY_TAPE, OP1F_UP); frame(); }
    // a stock edit after the paste (not ours): the playhead is left alone
    random_tape(4); track[0].assign(100, 1); add_clip(0, 0, 100);
    tape.place = 0; tape_lift(false); tape.place = 300; tape_drop(); places_set = 0;
    for (int i = 0; i < 16; ++i) frame();
    snap(); add_clip(0, 600, 650); for (int i = 0; i < 16; ++i) frame();   // another edit: a step of its own
    undo_once(); for (int i = 0; i < 16; ++i) frame(); CHECK(places_set == 0);
}

int main(int argc, char** argv) {
    directed();
    std::printf("directed cases: %s\n", fails ? "failed" : "passed");
    const u32 runs = argc > 1 ? (u32)std::atoi(argv[1]) : 4000u;
    if (argc > 2) rs = (u32)std::atoi(argv[2]);
    for (u32 r = 0; r < runs && fails < 20; ++r) one_run(rnd(2) ? 4u : 8u, rnd(2) == 0);
    std::printf("loop edges that split an original clip: %u\n", edge_splits);
    std::printf("%u runs: %u copies (%u refused as they should be), %u inserts, %u mixes, %u pastes refused as they should be, %u undos (%u playheads back)\n",
                runs_done, copies_ok, copies_refused, pastes_ins, pastes_mix, pastes_refused, undos, places_back);
    if (fails) { std::printf("%d check(s) failed\n", fails); return 1; }
    std::printf("all checks passed\n");
    return 0;
}
