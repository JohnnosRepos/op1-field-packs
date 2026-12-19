// Anchor Arp's journey, on the host: every style's loop at every length and amount gives chords in range, named, with
// the notes the bar holds; the energy and lift follow the rules; prints one loop of each style.
//   c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/journey_test tests/journey_test.cpp && /tmp/journey_test
#include <cstdio>
#include "../follow.h"
#include "../journey.h"
#include "../captions.h"
#include <cstring>
using namespace aa;
static int fails = 0;
static void check(bool ok, const char* what, u32 s, u32 bars, u32 a, u32 bar) { if (!ok) { ++fails; if (fails < 20) printf("FAIL %s: style %s bars %u amount %u bar %u\n", what, kStyle[s].name, bars, a, bar); } }
int main() {
    for (u32 s = 0; s < kStyles; ++s) for (u32 bars = 2; bars <= 16; ++bars) for (u32 a = 0; a <= 100; a += 5) for (u32 key = 0; key < 12; ++key)
        for (u32 bar = 0; bar < bars; ++bar) {
            Journey j = {key, bars, s, a}; JBar b; journey_bar(j, bar, b);
            check(b.n >= 2 && b.n <= 7, "notes", s, bars, a, bar);
            bool sorted = true; for (u32 i = 1; i < b.n; ++i) sorted = sorted && b.notes[i] > b.notes[i - 1];
            check(sorted, "sorted", s, bars, a, bar);
            check(b.notes[0] >= 36 && b.notes[b.n - 1] <= 96, "range", s, bars, a, bar);
            check((u32)(b.notes[0] % 12) == b.root, "root lowest", s, bars, a, bar);
            if (a < 25) check(b.held == 2, "held whole when steady", s, bars, a, bar);
            if (a < 50) check(b.energy == 50, "energy flat", s, bars, a, bar);
            if (a < 75) check(b.lift == 0, "no lift", s, bars, a, bar);
            if (a >= 75 && a < 90 && bar >= bars / 2) check(b.lift == 2, "lift from halfway", s, bars, a, bar);
            if (a >= 50 && bar == 0) check(b.energy == 0, "energy from 0", s, bars, a, bar);
            if (a >= 50 && bar == bars - 1) check(b.energy == 100, "energy to 100", s, bars, a, bar);
            char t[12]; journey_name(b, t); check(t[0] != 0, "name", s, bars, a, bar);
            Settings base; defaults(base); preset_into(base, 8); Settings o; journey_settings(base, b, o);
            check(valid(o), "settings valid", s, bars, a, bar);
        }
    // played through the engine as the tick does it (a pulse at a time, the bar's chord followed and its settings
    // played): every note is one of the bar's chord's notes (in any octave), and the busier bars play more notes
    for (u32 s = 0; s < kStyles; ++s) for (u32 p = 0; p < kPresets; p += 5) {
        Settings live; defaults(live); preset_into(live, p);
        live.v[FHold] = HoldJourney; live.v[FJStyle] = (u8)s; live.v[FJBars] = 6; live.v[FJAmount] = 20; live.v[FJKey] = (u8)(s % 12);
        Engine e; init(e, preset_seed(p));
        const Journey j = journey_of(live);
        u32 per_bar[8] = {0};
        for (u32 pulse = 0; pulse < 8u * JPulsesBar; ++pulse) {
            const u32 bar = umod(udiv(pulse, JPulsesBar), jbars(j.bars));
            JBar b; journey_bar(j, bar, b);
            const bool was = e.running != 0;
            follow_chord(e, live, b.notes, b.n);
            Settings js; journey_settings(live, b, js);
            if (was || !e.running) tick(e, js);   // a loop follow_chord started has played its first pulse
            for (u32 i = 0; i < e.out_n; ++i) {
                if (e.out[i].what != EvOn) continue;
                ++per_bar[bar];
                bool in = false;
                for (u32 k = 0; k < b.n; ++k) in = in || (u32)(e.out[i].pitch % 12) == (u32)(b.notes[k] % 12);
                if (!in && fails < 6) printf("  pulse %u (bar %u, %u into it) pitch %u, preset %u rate %u sub %u\n", pulse, bar, pulse % 384, e.out[i].pitch, p, live.v[FRate], e.sub);
                check(in, "played note in the bar's chord", s, 8, 100, bar);
            }
            e.out_n = 0;
        }
        u32 first = per_bar[0] + per_bar[1], last = per_bar[6] + per_bar[7];
        check(last >= first, "builds toward the end", s, 8, 100, p);
    }
    // (version 17) the journey's loop coming round: the init preset, 2 bars, density 0, 4 to 16 steps, played as the
    // tick plays it: every pass of the loop starts with the anchor on bar 1's first pulse (5, 7, 9... steps lost it)
    for (u32 steps = 4; steps <= 16; ++steps) {
        Settings live; defaults(live); preset_into(live, 0);
        live.v[FHold] = HoldJourney; live.v[FJBars] = 0; live.v[FDensity] = 0; live.v[FSteps] = (u8)(steps - 4);
        Engine e; init(e, preset_seed(0));
        const Journey j = journey_of(live); const u32 bars = jbars(j.bars);
        u32 last = 0, missing = 0, notes = 0;
        for (u32 pulse = 0; pulse < 6u * bars * JPulsesBar; ++pulse) {
            const u32 bar = umod(udiv(pulse, JPulsesBar), bars);
            JBar b; journey_bar(j, bar, b);
            const bool was = e.running != 0;
            follow_chord(e, live, b.notes, b.n);
            Settings js; journey_settings(live, b, js);
            if (journey_wrapped(last, bar, true) && was) start_loop(e, js);
            if (was || !e.running || !e.following) tick(e, js);
            bool anchor = false;
            for (u32 i = 0; i < e.out_n; ++i) if (e.out[i].what == EvOn) { ++notes; anchor = anchor || !(e.out[i].role & 2u); }
            if (bar == 0 && umod(pulse, JPulsesBar) == 0 && !anchor) ++missing;
            e.out_n = 0;
        }
        if (missing) printf("  %u steps: %u passes of the loop began without the anchor\n", steps, missing);
        check(missing == 0 && notes > 6, "the anchor on every pass's first pulse", 0, bars, steps, 0);
    }
    // (version 17) EVOLVE: each of the five stages changes the loop from the one before, in loops of 2, 3, 4 and 8 bars
    for (u32 s = 0; s < kStyles; ++s) for (u32 bars = 2; bars <= 8; ++bars) for (u32 pace = 0; pace < 3; ++pace) for (u32 st = 1; st < (u32)JStages; ++st) {
        bool differs = false;
        for (u32 bar = 0; bar < bars; ++bar) {
            Journey a = {0, bars, s, 5u * kStageAmount[st - 1], pace}, b = {0, bars, s, 5u * kStageAmount[st], pace};
            JBar x, y; journey_bar(a, bar, x); journey_bar(b, bar, y);
            differs = differs || x.n != y.n || x.lift != y.lift || x.energy != y.energy || x.root != y.root || x.held != y.held ||
                      memcmp(x.notes, y.notes, x.n) != 0;
        }
        check(differs, "each stage does something", s, bars, kStageAmount[st] * 5u, pace);
    }
    // PACE: a loop always has two chords or more (slow in a loop of 4 bars is 2 bars a chord), fast one a bar
    for (u32 bars = 2; bars <= 16; ++bars) for (u32 pace = 0; pace < 3; ++pace) {
        Journey j = {0, bars, 0, 0, pace}; JBar first; journey_bar(j, 0, first);
        bool changes = false;
        for (u32 bar = 1; bar < bars; ++bar) { JBar b; journey_bar(j, bar, b); changes = changes || b.root != first.root; }
        check(changes, "pace leaves two chords", 0, bars, 0, pace);
    }
    // the knobs: EVOLVE by stage, CHORD LENGTH 1 to 4 bars, HOLD past song; a saved 70 shows as build
    {
        check(knob_step(FJAmount, 14, 1) == 15 && knob_step(FJAmount, 14, -1) == 5 && knob_step(FJAmount, 0, -1) == 0 && knob_step(FJAmount, 20, 3) == 20, "evolve steps", 0, 0, 0, 0);
        check(knob_step(FJChord, 0, 1) == 1 && knob_step(FJChord, 2, 1) == 2 && knob_step(FJChord, 2, -1) == 1 && knob_step(FJChord, 0, -1) == 0, "chord length turns longer to the right (19 Dec 2026: was PACE, slow to fast)", 0, 0, 0, 0);
        check(knob_step(FHold, 4, 1) == Toggle && knob_step(FHold, 3, 1) == Toggle && knob_step(FHold, 0, -1) == 0, "hold stops at toggle (11: magic is the picker's)", 0, 0, 0, 0);
        Settings t; defaults(t); char c[16];
        t.v[FJAmount] = 14; caption(c, sizeof c, t, FJAmount); check(!strcmp(c, "build"), "70 is build", 0, 0, 0, 0);
        t.v[FJChord] = 2; caption(c, sizeof c, t, FJChord); check(!strcmp(c, "4 bars"), "chord length: 4 bars", 0, 0, 0, 0);
        t.v[FJChord] = 0; caption(c, sizeof c, t, FJChord); check(!strcmp(c, "1 bar"), "chord length: 1 bar", 0, 0, 0, 0);
        t.v[FJKey] = 8; t.v[FJStyle] = 0; caption(c, sizeof c, t, FJKey); check(!strcmp(c, "Ab"), "Ab major", 0, 0, 0, 0);
        t.v[FJStyle] = 3; t.v[FJMinor] = 1; caption(c, sizeof c, t, FJKey); check(!strcmp(c, "G#m"), "G# minor", 0, 0, 0, 0);   // (31) the mode is the key's
        t.v[FJKey] = 6; t.v[FJStyle] = 0; t.v[FJMinor] = 0; caption(c, sizeof c, t, FJKey); check(!strcmp(c, "F#"), "F# major", 0, 0, 0, 0);
        // F major, pop (I V vi IV): the IV is Bb, not A#
        Journey j = {5, 4, 0, 0, 0}; JBar b; journey_bar(j, 3, b); journey_name(b, c); check(!strcmp(c, "Bb"), "Bb in F", 0, 0, 0, 0);
        Journey g = {7, 4, 0, 0, 0}; journey_bar(g, 1, b); journey_name(b, c); check(!strcmp(c, "D"), "D in G", 0, 0, 0, 0);
        Journey e = {4, 4, 0, 0, 0}; journey_bar(e, 2, b); journey_name(b, c); check(!strcmp(c, "C#m"), "C#m in E", 0, 0, 0, 0);
    }
    {   // (V2.0) METER's bar; push an eighth early and split at half, in any meter
        check(meter_pulses(0) == 384u && meter_pulses(1) == 288u && meter_pulses(2) == 480u, "meter 4/4 3/4 5/4", 0, 0, 0, 0);
        check(meter_pulses(3) == 288u && meter_pulses(4) == 336u && meter_pulses(9) == 384u, "meter 6/8 7/8, out of range", 0, 0, 0, 0);
        Journey j = {9, 2, 0, 0, 0}; j.change = JChangePush;
        check(journey_chord_bar(j, 0, 239, 288) == 0 && journey_chord_bar(j, 0, 240, 288) == 1, "push in 3/4", 0, 0, 0, 0);
        j.change = JChangeSplit;
        check(!journey_late(j, 3, 143, 288) && journey_late(j, 3, 144, 288), "split in 3/4", 0, 0, 0, 0);
    }
    for (u32 s = 0; s < kStyles; ++s) {
        printf("%-8s", kStyle[s].name);
        for (u32 bar = 0; bar < 8; ++bar) { Journey j = {9, 8, s, 100}; JBar b; journey_bar(j, bar, b); char t[12]; journey_name(b, t); printf(" %-7s(%u)", t, b.n); }
        printf("\n");
    }
    printf(fails ? "%d failed\n" : "all good\n", fails);
    return fails != 0;
}
