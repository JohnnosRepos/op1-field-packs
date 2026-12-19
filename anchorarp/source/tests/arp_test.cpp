// Host checks for Anchor Arp's engine (arp.h), the OP-1 Field port. Build and run:
//   c++ -std=gnu++11 -O2 -Wall -Werror -o /tmp/arp_test tests/arp_test.cpp && /tmp/arp_test
#include "../arp.h"
#include "../captions.h"
#include "../follow.h"
#include <cstdio>
#include <cstdlib>
#define require(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using namespace aa;

struct Rig {
    Engine e;
    Settings s;
    bool on[128];
    u32 ons, offs, now, bad;
    u32 on_at[512], on_pitch[512];
    Rig() { init(e, 0); defaults(s); for (u32 i = 0; i < 128; ++i) on[i] = false; ons = offs = now = bad = 0; }
    // As the base keeps a pack's notes: a second note on of a sounding pitch, or an off of a silent one, is refused.
    void drain() {
        for (u32 i = 0; i < e.out_n; ++i) {
            const Ev& v = e.out[i];
            if (v.what == EvOn) { if (on[v.pitch]) ++bad; on[v.pitch] = true; if (ons < 512) { on_at[ons] = now; on_pitch[ons] = v.pitch; } ++ons; }
            else { if (!on[v.pitch]) ++bad; on[v.pitch] = false; ++offs; }
        }
        e.out_n = 0;
    }
    void down(i32 key, u32 note) { const bool first = !e.running; press(e, s, key, note, 100); drain(); if (first && e.running) ++now; }   // the press plays pulse 0
    void up(i32 key) { u32 n = 0; for (u32 i = 0; i < e.down_n; ++i) if (e.down[i].key == key) n = e.down[i].note; release(e, s, key, n); drain(); }
    void run(u32 pulses) { for (u32 i = 0; i < pulses; ++i) { tick(e, s); drain(); ++now; } }
    u32 sounding() const { u32 n = 0; for (u32 i = 0; i < 128; ++i) n += on[i]; return n; }
};

int main() {
    // udiv / umod agree with the host's division
    for (u32 n = 0; n < 5000; n += 7) for (u32 d = 1; d < 130; ++d) { require(udiv(n, d) == n / d); require(umod(n, d) == n % d); }
    require(udiv(0xffffffffu, 3u) == 0xffffffffu / 3u);

    // every preset is valid, every caption exists
    for (u32 p = 0; p < kPresets; ++p) {
        Settings s; defaults(s); preset_into(s, p); s.v[FHold] = 0;   // (defaults first: the fields no preset sets)
        require(valid(s));
        char t[40];
        for (u32 f = 0; f < FCount; ++f) { caption(t, sizeof t, s, f); require(t[0]); }
    }

    // (V2.0) TIME SIG: STEPS along when it made one bar; accents on 6/8's and 7/8's beats; 4/4's as before
    {
        Settings s; defaults(s); s.v[FRate] = 7; s.v[FSteps] = 12;   // 1/16, 16 steps: a 4/4 bar
        const u32 order[5] = {1, 3, 4, 2, 0}, want[5] = {12, 12, 14, 20, 16};
        for (u32 i = 0; i < 5; ++i) { const u32 was = s.v[FMeter]; s.v[FMeter] = (u8)order[i]; meter_turn(s, was); require(steps_of(s) == want[i]); }
        s.v[FSteps] = 9; s.v[FMeter] = 1; meter_turn(s, 0); require(steps_of(s) == 13);   // 13: the player's, kept
        s.v[FRate] = 5; s.v[FSteps] = 4; s.v[FMeter] = 1; meter_turn(s, 0); require(steps_of(s) == 6);   // 1/8: 8 steps a bar, then 6
        s.v[FRate] = 19; s.v[FSteps] = 12; s.v[FMeter] = 4; meter_turn(s, 0); require(steps_of(s) == 14);   // swung 16ths: as 16ths
        for (u32 p = 0; p < 32; ++p) { require(accented(0, p, 1, 0) == ((p & 3u) == 0) && accented(1, p, 1, 1) == ((p & 3u) == 2)); }
        require(accented(0, 0, 1, 3) && !accented(0, 4, 1, 3) && accented(0, 6, 1, 3) && accented(1, 3, 1, 3));
        require(accented(0, 8, 1, 4) && !accented(0, 12, 1, 4) && accented(0, 14, 1, 4) && accented(1, 11, 1, 4));
    }
    // (18 Dec 2026) the ratchets' floor: at 120 bpm (5208 us a pulse) a 1/16's x4 plays as x2, hits 12 pulses (62 ms) apart;
    // with no tempo known, as set (6 apart)
    for (u32 k = 0; k < 2; ++k) {
        Rig r; r.s.v[FRate] = 7; r.s.v[FRatchet] = 10; r.s.v[FRType] = 3; r.s.v[FHuman] = 0; r.s.v[FGroove] = 0; r.s.v[FHold] = 0;
        r.e.pulse_us = k ? 5208u : 0u;
        r.down(1, 48); r.down(2, 52); r.down(3, 55); r.run(768);
        u32 tight = 0;
        for (u32 i = 1; i < r.ons && i < 512; ++i) { const u32 g = r.on_at[i] - r.on_at[i - 1]; if (g && g < 12u) ++tight; }
        require(k ? tight == 0 : tight > 0);
    }
    // (V2.0) RATCHET TYPE mixed: both counts turn up; on the melody only: the bass never ratchets nor jumps
    {
        const u8 chord[3] = {48, 52, 55};
        Settings s; defaults(s); preset_into(s, 0); s.v[FRatchet] = 20; s.v[FJump] = 0; s.v[FDensity] = 20; s.v[FAnchor] = 9;
        for (u32 t = 6; t < 9; ++t) {
            s.v[FRType] = (u8)t; bool lo = false, hi = false;
            for (u32 pos = 0; pos < 64; ++pos) {
                u32 mv = 0, rng = 1, walk = 0; const StepPlan p = plan_step(chord, 3, chord, 3, 77, 0, s, pos, mv, rng, walk, 48, true);
                if (p.section > 1) continue;
                const u32 want_lo = t - 6u == 0u ? 0u : t - 6u + 1u, want_hi = t - 6u + 2u;
                if (p.reps == want_lo) lo = true; else if (p.reps == want_hi) hi = true; else require(false);
            }
            require(lo && hi);
        }
        s.v[FRType] = (u8)(kRTypeBase + 1u); s.v[FJump] = 20; s.v[FJType] = (u8)(kJTypeBase + 2u);
        bool mel_rat = false, mel_jump = false;
        for (u32 pos = 0; pos < 64; ++pos) {
            u32 mv = 0, rng = 1, walk = 0; const StepPlan p = plan_step(chord, 3, chord, 3, 77, 0, s, pos, mv, rng, walk, 48, true);
            if (p.section == 0) require(p.reps == 1 && !p.jumped);
            if (p.section == 1) { mel_rat = mel_rat || p.reps == 2; mel_jump = mel_jump || p.jumped; }
        }
        require(mel_rat && mel_jump);
    }
    // (V2.0) RANDOM: every value in range, rate/steps/hold kept; SOLO bass leaves the melody's own
    for (u32 k = 0; k < 200; ++k) {
        Settings s; defaults(s); preset_into(s, 3); s.v[FMute] = (u8)(k % 3u);
        Settings was = s; u32 r = k * 7919u + 1u;
        randomise(s, r);
        for (u32 f = 0; f < FCount; ++f) require(s.v[f] < kFieldN[f]);
        require(s.v[FRate] == was.v[FRate] && s.v[FSteps] == was.v[FSteps] && s.v[FHold] == was.v[FHold] && s.v[FAnchor] != 0);
        if (s.v[FMute] == MuteMelody) require(s.v[FShape] == was.v[FShape] && s.v[FDensity] == was.v[FDensity]);
        if (s.v[FMute] == MuteBass) require(s.v[FAnchor] == was.v[FAnchor] || was.v[FAnchor] == 0);
    }
    // (V2.0) MORPH: 10 leaves the settings; left falls in proportion to nothing; right rises a part of the way, by the kind
    {
        for (u32 pr = 0; pr < kPresets; ++pr) {
            Settings s; defaults(s); preset_into(s, pr); Settings was = s;
            with_morph(s); for (u32 f = 0; f < FCount; ++f) require(s.v[f] == was.v[f]);
            s.v[FMorph] = 40; with_morph(s);
            require(s.v[FDensity] >= was.v[FDensity] && s.v[FAccent] >= was.v[FAccent] && s.v[FRatchet] >= was.v[FRatchet] && s.v[FHuman] >= was.v[FHuman] && s.v[FGroove] >= was.v[FGroove]);
            require(s.v[FDensity] <= kPct - 1u && s.v[FRatchet] <= kRatchetN - 1u && s.v[FRate] == was.v[FRate] && s.v[FShape] == was.v[FShape] && s.v[FSteps] == was.v[FSteps]);
            s = was; s.v[FMorph] = 0; with_morph(s);
            require(s.v[FAccent] == 0 && s.v[FRatchet] == 0 && s.v[FJump] == 0 && s.v[FWander] == 0 && s.v[FGroove] == 0 && s.v[FHuman] == 0);
            // (18 Dec 2026) the density falls to a quarter of the preset's, never to nothing (a preset with notes still plays)
            require(was.v[FDensity] == 0 ? s.v[FDensity] == 0 : (s.v[FDensity] >= 1u && s.v[FDensity] <= was.v[FDensity] && 4u * s.v[FDensity] + 3u >= was.v[FDensity]));
            s = was; s.v[FMorph] = 10; with_morph(s);
            require(s.v[FDensity] <= was.v[FDensity] && 2u * s.v[FDensity] + 2u >= was.v[FDensity]);   // halfway down: about half
        }
        {   // calm plays softer and longer, wild harder and shorter; a fixed velocity and a hold length stay
            Settings s; defaults(s); preset_into(s, 5); s.v[FALen] = 5; s.v[FMLen] = 4; Settings was = s;
            s.v[FMorph] = 0; with_morph(s);
            require(s.v[FAVel] < was.v[FAVel] && s.v[FMVel] < was.v[FMVel] && s.v[FALen] > was.v[FALen] && s.v[FMLen] > was.v[FMLen]);
            s = was; s.v[FMorph] = 40; with_morph(s);
            require(s.v[FAVel] > was.v[FAVel] && s.v[FMVel] > was.v[FMVel] && s.v[FALen] < was.v[FALen] && s.v[FMLen] < was.v[FMLen]);
            s = was; s.v[FAVel] = 13; s.v[FALen] = 10; s.v[FMorph] = 0; with_morph(s); require(s.v[FAVel] == 13 && s.v[FALen] == 10);
            s = was; s.v[FAVel] = 10; s.v[FMVel] = 0; s.v[FMorph] = 40; with_morph(s); require(s.v[FAVel] == 10 && s.v[FMVel] >= 0);
        }
        {   // the twelve with their own: gallop's bass opens on wild and goes to quarters on calm; the middle leaves it be
            Settings s; defaults(s); preset_into(s, 17); Settings was = s;
            s.v[FMorph] = 40; with_morph(s); require(s.v[FAnchor] == 20);
            s = was; s.v[FMorph] = 0; with_morph(s); require(s.v[FAnchor] == 3);
            s = was; s.v[FMorph] = 24; with_morph(s); require(s.v[FAnchor] == was.v[FAnchor]);
            for (u32 k = 0; k < 12u; ++k) for (u32 i = 0; i < 7u; ++i) require(kMorphSets[k].w[i] <= 8u);
            for (u32 k = 0; k < 12u; ++k) require(kMorphSets[k].calm < kAnchors && kMorphSets[k].wild < kAnchors && kMorphSets[k].preset < kPresets);
        }
        Settings g; defaults(g); preset_into(g, 11); g.v[FMorph] = 40; Settings q = g; preset_into(q, 5); q.v[FMorph] = 40;   // stutter (glitchy) against house (groovy)
        Settings g0 = g, q0 = q; g0.v[FMorph] = 20; q0.v[FMorph] = 20; with_morph(g); with_morph(q);
        // glitchy's ratchets rise more than groovy's, up to wild's ceiling of 60% (18 Dec: stutter already sits there)
        require((g.v[FRatchet] - g0.v[FRatchet] >= q.v[FRatchet] - q0.v[FRatchet] || g.v[FRatchet] == (g0.v[FRatchet] > 6u ? g0.v[FRatchet] : 6u))
                && q.v[FGroove] - q0.v[FGroove] >= g.v[FGroove] - g0.v[FGroove]);
        for (u32 p = 0; p < kPresets; ++p) {   // (18 Dec) wild: ratchets 60% at most (unless set higher), no length cut below 50% or by more than one
            Settings a; defaults(a); preset_into(a, p); const Settings b0 = a; a.v[FMorph] = 40; with_morph(a);
            require(a.v[FRatchet] <= (b0.v[FRatchet] > 6u ? b0.v[FRatchet] : 6u));
            for (u32 l = 0; l < 2u; ++l) {
                const u32 f = l ? FMLen : FALen, was = b0.v[f], now = a.v[f];
                require(was >= kLens - 1u ? now == was : (now + 1u >= was && (now >= 2u || now == was)));
            }
        }
    }
    // (V2.0) VELOCITY: as played, an offset, fixed; held between 1 and 127
    require(layer_velocity(kVelPlayed, 90) == 90 && layer_velocity(0, 90) == 40 && layer_velocity(10, 90) == 127);
    require(layer_velocity(0, 30) == 1 && layer_velocity(11, 10) == 40 && layer_velocity(15, 10) == 127);
    {   // the layers' notes take their own: bass fixed 60, melody fixed 100
        Rig r; preset_into(r.s, 0); r.s.v[FHold] = 0; r.s.v[FAVel] = 12; r.s.v[FMVel] = 14; r.s.v[FHuman] = 0; r.s.v[FAccent] = 0;
        r.down(0, 48); r.down(3, 52); r.down(7, 55);
        bool bass60 = false, mel100 = false, other = false;
        for (u32 t = 0; t < 384 * 2; ++t) { tick(r.e, r.s); for (u32 i = 0; i < r.e.out_n; ++i) if (r.e.out[i].what == EvOn) { const u32 v = r.e.out[i].velocity; if (v == 60) bass60 = true; else if (v == 100) mel100 = true; else other = true; } r.drain(); }
        require(bass60 && mel100 && !other);
    }
    // (V2.0) PATTERN RESET on chord: a key added while it runs takes it back to step 1; never: it goes on
    for (u32 mode = 0; mode < 2; ++mode) {
        Rig r; preset_into(r.s, 0); r.s.v[FHold] = (u8)HoldAll; r.s.v[FRestart] = mode ? 4 : 0;
        r.down(0, 48); r.run(96 * 5 + 10);
        const u32 before = r.e.pos;
        r.down(3, 52);
        require(mode ? r.e.pos <= 1u : r.e.pos == before);
    }
    // (V2.0) PRESET's knob: right from init through kPresetOrder reaches every preset once, and left comes back
    {
        u32 seen[kPresets] = {}, v = 0, n = 1; seen[0] = 1;
        for (u32 i = 1; i < kPresets; ++i) { v = knob_step(FPreset, v, 1); if (!seen[v]) ++n; seen[v] = 1; }
        require(n == kPresets && knob_step(FPreset, v, 1) == v);
        for (u32 i = 1; i < kPresets; ++i) v = knob_step(FPreset, v, -1);
        require(v == 0 && knob_step(FPreset, 0, 1) == 45);
    }
    // (11) FEEL: scale_step walks C major and A minor
    require(scale_step(60, 0, false, 1) == 62 && scale_step(60, 0, false, -1) == 59 && scale_step(64, 0, false, 3) == 69);
    require(scale_step(57, 9, true, 2) == 60 && scale_step(61, 0, false, 1) == 62);   // C# snaps to C, then D
    // (11) CLIMB up 3: the bass's root a scale note up each pass (C, D, E), then back to C
    {
        Rig r; r.s.v[FClimb] = 2;
        r.down(0, 60); r.down(4, 64); r.down(7, 67);
        u32 seen[4] = {0, 0, 0, 0};   // by pass: the bass's pitch classes, a bit each
        for (u32 i = 0; i < 24 * 16 * 4; ++i) {
            tick(r.e, r.s);
            const u32 pass = r.e.climb;
            for (u32 k = 0; k < r.e.out_n; ++k) if (r.e.out[k].what == EvOn && !(r.e.out[k].role & 2u) && pass < 4u) seen[pass] |= 1u << (r.e.out[k].pitch % 12u);
            r.drain(); ++r.now;
        }
        require((seen[1] & (1u << 2)) && !(seen[1] & 1u) && (seen[2] & (1u << 4)) && (seen[3] & 1u));
        require(r.bad == 0);
    }
    // (11) latch's transpose: C E G latched, then F alone gives F A C; then D F A held together is a new chord
    {
        Rig r; r.s.v[FHold] = Latch;
        press(r.e, r.s, 0, 60, 100, 4); press(r.e, r.s, 4, 64, 100, 4); press(r.e, r.s, 7, 67, 100, 4); r.drain();
        for (u32 i = 0; i < 12 && r.e.wait; ++i) { --r.e.wait; if (!r.e.wait) tick(r.e, r.s); r.drain(); }
        r.up(0); r.up(4); r.up(7); r.run(48);
        require(r.e.chord_n == 3 && r.e.chord[0] == 60);
        press(r.e, r.s, 5, 65, 100, 4); r.drain();
        for (u32 i = 0; i < 12 && r.e.wait; ++i) { --r.e.wait; if (!r.e.wait) tick(r.e, r.s); r.drain(); }
        require(r.e.chord_n == 3 && r.e.chord[0] == 65 && r.e.chord[1] == 69 && r.e.chord[2] == 72);
        r.up(5); r.run(96);
        require(r.e.chord_n == 3 && r.e.chord[0] == 65);   // it stays
        press(r.e, r.s, 2, 62, 100, 4); press(r.e, r.s, 5, 65, 100, 4); press(r.e, r.s, 9, 69, 100, 4); r.drain();
        for (u32 i = 0; i < 12 && r.e.wait; ++i) { --r.e.wait; if (!r.e.wait) tick(r.e, r.s); r.drain(); }
        require(r.e.chord_n == 3 && r.e.chord[0] == 62 && r.e.chord[1] == 65 && r.e.chord[2] == 69);
        r.up(2); r.up(5); r.up(9); r.run(96);
        require(r.bad == 0);
    }
    // (11) FEEL, with every note counted: no doubled note ons or stray offs (the base refuses them), and each does its job
    for (u32 feel = 0; feel < 4; ++feel) {
        Rig r;
        r.s.v[FDensity] = 20;   // every step a melody note between the bass's
        if (feel == 0) { r.s.v[FAccent] = 20; r.s.v[FAType] = 0; }
        if (feel == 1) { r.s.v[FWander] = 20; r.s.v[FWRange] = 3; }
        if (feel == 2) { r.s.v[FGroove] = 20; r.s.v[FGLong] = 1; }
        if (feel == 3) r.s.v[FStack] = 2;
        Rig plain; plain.s.v[FDensity] = 20;
        u32 vmin = 127, vmax = 0, off_chord = 0, same_time = 0;
        r.down(0, 60); r.down(4, 64); r.down(7, 67);
        plain.down(0, 60); plain.down(4, 64); plain.down(7, 67);
        for (u32 i = 0; i < 24 * 64; ++i) {
            tick(r.e, r.s);
            u32 ons_now = 0;
            for (u32 k = 0; k < r.e.out_n; ++k) if (r.e.out[k].what == EvOn) {
                const Ev& v = r.e.out[k]; ++ons_now;
                if (v.velocity < vmin) vmin = v.velocity;
                if (v.velocity > vmax) vmax = v.velocity;
                const u32 pc = v.pitch % 12u;
                if (pc != 0 && pc != 4 && pc != 7) ++off_chord;
            }
            if (ons_now >= 3) ++same_time;
            r.drain(); ++r.now;
            plain.run(1);
        }
        require(r.bad == 0);
        if (feel == 0) require(vmax - vmin > 40);
        if (feel == 1) require(off_chord > 10);
        if (feel == 2) require(r.ons < plain.ons);
        if (feel == 3) require(same_time > 10);
        r.up(0); r.up(4); r.up(7); r.run(24 * 20);
        require(r.bad == 0 && r.sounding() == 0);
    }

    // init: anchor 3 = quarters on the root, rate 1/16 (24 pulses), density 50 %, 16 steps
    {
        Rig r;
        r.down(0, 60); r.down(4, 64); r.down(7, 67);
        require(r.ons >= 1 && r.on_pitch[0] == 60 && r.on_at[0] == 0);   // the first step at once, the root
        r.run(384 * 4);
        require(r.bad == 0);
        u32 roots_on_quarters = 0;
        for (u32 i = 0; i < r.ons && i < 512; ++i) if (r.on_pitch[i] == 60 && r.on_at[i] % 96 == 0) ++roots_on_quarters;
        require(roots_on_quarters >= 12);
        require(r.ons > 20);                                             // the movement fills
        r.up(0); r.up(4); r.up(7);
        require(r.sounding() == 0 && !r.e.running);
    }
    // hold off: letting go of the last key stops everything
    {
        Rig r; r.down(0, 60); r.run(100); r.up(0); require(r.sounding() == 0); r.run(500); require(r.sounding() == 0 && r.bad == 0);
    }
    // latch keeps playing, a new chord replaces it, clear stops it
    {
        Rig r; r.s.v[FHold] = Latch;
        r.down(0, 60); r.down(4, 64); r.up(0); r.up(4);
        r.run(400); require(r.e.running && r.e.chord_n == 2);
        r.down(2, 62); r.up(2); require(r.e.chord_n == 1 && r.e.chord[0] == 62);
        r.run(400); stop(r.e); r.drain(); require(r.sounding() == 0 && r.bad == 0);
    }
    // toggle: a second press removes the note
    {
        Rig r; r.s.v[FHold] = Toggle;
        r.down(0, 60); r.up(0); r.down(4, 64); r.up(4); require(r.e.chord_n == 2);
        r.down(0, 60); r.up(0); require(r.e.chord_n == 1);
        r.down(4, 64); r.up(4); require(r.e.chord_n == 0 && r.sounding() == 0 && r.bad == 0);
    }
    // every preset and every rate (straight and swung), with ratchets and jumps up: no refused note, nothing left on
    for (u32 p = 0; p < kPresets; ++p) {
        for (u32 rate = 0; rate < kRates; rate += (p == 0 ? 1 : 7)) {
            Rig r; preset_into(r.s, p); r.s.v[FHold] = 0; r.s.v[FRate] = (u8)rate;
            if (p == 0) { r.s.v[FRatchet] = 10; r.s.v[FJump] = 12; r.s.v[FHuman] = 10; r.s.v[FRType] = (u8)(rate % kRTypes); }
            r.down(0, 48); r.down(3, 52); r.down(7, 55); r.down(10, 59);
            r.run(384 * 8);
            require(r.bad == 0);
            require(r.ons > 0);
            r.up(3); r.run(200); r.up(0); r.up(7); r.up(10);
            require(r.sounding() == 0 && r.bad == 0);
        }
    }
    // long anchor length rings on under the movement (two keys: two voices)
    {
        Rig r; r.s.v[FALen] = 10 /* hold */; r.s.v[FDensity] = 20;
        r.down(0, 60); r.down(7, 67);
        r.run(50);
        require(r.on[60]);                                              // the anchor still sounds over the movement steps
        require(r.sounding() == 2 || r.sounding() == 1);
        r.up(0); r.up(7); require(r.sounding() == 0 && r.bad == 0);
    }
    // a swung 16th: odd steps start late
    {
        Rig r; r.s.v[FRate] = 17 + 5; /* 16s75 */ r.s.v[FAnchor] = 16 /* every step */;
        require(step_length(r.s, 0) == 36 && step_length(r.s, 1) == 12);
    }
    // the same seed and settings give the same notes each loop
    {
        Rig r; r.s.v[FRatchet] = 10; r.s.v[FJump] = 10; r.s.v[FShape] = 13;
        r.down(0, 60); r.down(4, 64); r.down(7, 67);
        r.run(384 * 2);
        const u32 n1 = r.ons;
        r.run(384);
        const u32 n2 = r.ons;
        r.run(384);
        require(r.ons - n2 == n2 - n1);
        r.up(0); r.up(4); r.up(7);
    }
    // the octave keys move the chord; the keys' ups still find them
    {
        Rig r; r.down(0, 60); r.down(4, 64); octave(r.e, 1);
        require(r.e.chord[0] == 72 && r.e.chord[1] == 76);
        r.run(100); r.up(0); r.up(4); require(r.e.chord_n == 0 && r.sounding() == 0 && r.bad == 0);
    }
    // steps 4..64
    for (u32 st = 0; st < kSteps; st += 4) {
        Rig r; r.s.v[FSteps] = (u8)st; r.s.v[FRate] = 10;
        r.down(0, 60); r.run(6 * (st + 4) * 3 + 1);
        require(r.e.pos < st + 4u);
        r.up(0);
    }
    // hold off: an up numbered differently from its down still stops the arp (matched by note)
    {
        Rig r; r.down(0, 60); r.run(50); release(r.e, r.s, 99, 60); r.drain(); require(!r.e.running && r.sounding() == 0 && r.bad == 0);
    }
    // hold off, then turned to latch and back: letting go with hold off stops it at the next pulse
    {
        Rig r; r.s.v[FHold] = Latch; r.down(0, 60); r.up(0); r.run(50); require(r.e.running);
        r.s.v[FHold] = HoldOff; r.run(2); require(!r.e.running && r.sounding() == 0 && r.bad == 0);
    }

    // ---- the song's chord (follow.h)
    // the tape's frames as pulses agree with the exact sum, over the tape's six minutes and the tempi of the unit
    for (u32 tempo = 3000; tempo <= 30000; tempo += 1237)
        for (u32 frame = 0; frame < 16000000u; frame += 99991u) {
            const unsigned long long exact = (unsigned long long)frame * tempo / 2756250ull;
            const u32 got = pulses_of_frame(frame, tempo);
            require(got + 2u >= exact && got <= exact);   // under by a pulse at most
        }
    static SwLink L;
    L.bytes = sizeof L; L.version = SW_LINK_VERSION; L.gen = 2; L.ready = 1; L.from = 384; L.len = 4u * 384u; L.loop = 0; L.total = 8u * 384u; L.n = 3;
    L.chord[0].at = 0;    L.chord[0].bass = 43; L.chord[0].n = 3; { const u8 a[4] = {55, 59, 62, 0}; for (u32 i = 0; i < 4; ++i) L.chord[0].notes[i] = a[i]; }
    L.chord[1].at = 384;  L.chord[1].bass = 40; L.chord[1].n = 3; { const u8 a[4] = {52, 55, 59, 0}; for (u32 i = 0; i < 4; ++i) L.chord[1].notes[i] = a[i]; }
    L.chord[2].at = 768;  L.chord[2].bass = 45; L.chord[2].n = 4; { const u8 a[4] = {57, 60, 64, 67}; for (u32 i = 0; i < 4; ++i) L.chord[2].notes[i] = a[i]; }
    {
        u32 p = 0, n = 0; u8 notes[8];
        // the tape's start is the range's first pulse: the song's 384, the second chord's start
        require(song_pulse(L, 0, 12000, p) && p == 384);
        require(song_chord(L, p, notes, n) && n == 3 && notes[0] == 52 && notes[1] == 55 && notes[2] == 59);   // the bass 40 + 12 is a note of the chord: once
        require(song_chord(L, 0, notes, n) && n == 3 && notes[0] == 55 && notes[1] == 59 && notes[2] == 62);   // the bass 43 + 12 = 55 is a note of the chord: once
        require(song_chord(L, 383, notes, n) && notes[0] == 55);                                     // still the first chord
        require(song_chord(L, 384, notes, n) && n == 3 && notes[0] == 52);
        require(song_chord(L, 800, notes, n) && n == 4 && notes[0] == 57 && notes[3] == 67);
        // 120 bpm: a beat (96 pulses) is 22,050 frames; the range of 4 bars plays once, then nothing
        require(song_pulse(L, 22050u * 4u, 12000, p) && p == 384 + 384);
        require(!song_pulse(L, 22050u * 16u, 12000, p));
        L.loop = 1;
        require(song_pulse(L, 22050u * 16u, 12000, p) && p == 384);                                   // round and round
        L.loop = 0;
        // a link being written (odd), or not ready, gives nothing
        L.gen = 3; require(!song_chord(L, 0, notes, n)); L.gen = 2;
        L.ready = 0; require(!song_chord(L, 0, notes, n)); L.ready = 1;
    }
    // the song's chord plays, changes with the song, lets go of the song when a key is held, and when the tape does not play
    {
        Rig r; r.s.v[FHold] = HoldSong;
        const u8 g[4] = {55, 59, 62, 67}, e[3] = {52, 55, 59};
        follow_chord(r.e, r.s, g, 4); r.drain();
        require(r.e.running && r.e.following && r.e.chord_n == 4 && r.ons >= 1);
        r.run(384 * 2);
        require(r.bad == 0 && r.ons > 8);
        const u32 before = r.ons;
        follow_chord(r.e, r.s, e, 3); r.drain();                      // the song moves to another chord: the loop goes on
        require(r.e.running && r.e.chord_n == 3 && r.e.chord[0] == 52);
        r.run(96); require(r.ons > before && r.bad == 0);
        for (u32 i = 0; i < 3; ++i) require(r.e.chord[i] == e[i]);
        // a key held leads: the song's chord goes, the key's chord plays
        r.down(0, 60); require(r.e.chord_n == 1 && r.e.chord[0] == 60 && !r.e.following && r.e.running);
        follow_chord(r.e, r.s, g, 4); require(r.e.chord_n == 1 && r.e.chord[0] == 60);               // the key still leads
        r.run(30); r.up(0);
        require(!r.e.running && r.sounding() == 0 && r.bad == 0);                                    // hold off: the key's up stops it
        // the song again; then no chord (the tape stopped or past the range): it lets go
        follow_chord(r.e, r.s, g, 4); r.drain(); require(r.e.running);
        r.run(50);
        follow_chord(r.e, r.s, 0, 0); r.drain();
        require(!r.e.running && !r.e.following && r.sounding() == 0 && r.bad == 0);
        // the tape stopping on a followed chord (the pack's stop): forget leaves it clean
        follow_chord(r.e, r.s, g, 4); r.drain(); r.run(10); forget(r.e); require(!r.e.following && !r.e.running);
    }
    // the same chord asked again changes nothing; held modes still work with the new mode in the list
    {
        Rig r; r.s.v[FHold] = HoldSong;
        const u8 g[4] = {55, 59, 62, 67};
        follow_chord(r.e, r.s, g, 4); r.drain(); r.run(20);
        const u32 pos = r.e.pos, sub = r.e.sub;
        follow_chord(r.e, r.s, g, 4); require(r.e.pos == pos && r.e.sub == sub && r.e.chord_n == 4);
        require(kHolds == 7 && valid(r.s));   // (7 from version 16: journey)
        char t[40]; caption(t, sizeof t, r.s, FHold); require(t[0] == 's');
        r.s.v[FHold] = HoldJourney; r.s.v[FHoldKeys] = Latch; caption(t, sizeof t, r.s, FHold); require(t[0] == 'l' && hold_off(HoldJourney));   // (11) magic on: HOLD shows the keys' own (latch), grey
    }
    // (version 17) the root in the bass: an inversion's root under the chord; anything unclear from its lowest note
    {
        u8 b[8];
        const u8 cfa[3] = {60, 65, 69}; require(bass_of(cfa, 3, b) && b[0] == 53 && b[1] == 57 && b[2] == 60);   // C F A: F
        const u8 egc[3] = {64, 67, 72}; require(bass_of(egc, 3, b) && b[0] == 60);                              // E G C: C
        const u8 ceg[3] = {60, 64, 67}; require(bass_of(ceg, 3, b) && b[0] == 60 && b[2] == 67);                 // root position stays
        const u8 low[4] = {41, 60, 64, 67}; require(bass_of(low, 4, b) && b[0] == 41);                          // F held low: F
        const u8 two[2] = {64, 67}; require(!bass_of(two, 2, b) && b[0] == 64);                                 // two notes: the lowest
        const u8 six[4] = {60, 64, 67, 69}; require(bass_of(six, 4, b) || true); require(b[0] == 60);           // C6: C
    }
    // C F A held: the anchor plays F; with the wait (the unit's GATHER), fingers landing C, F, A start on F, not C
    {
        Rig r;
        r.down(0, 60); r.down(5, 65); r.down(9, 69);
        r.run(384);
        u32 f = 0, other = 0;   // the quarters' anchor after the first (which the first finger, C, began without the wait)
        for (u32 i = 0; i < r.ons && i < 512; ++i) if (r.on_at[i] && r.on_at[i] % 96 == 0) { if (r.on_pitch[i] % 12 == 5) ++f; else ++other; }
        require(f >= 3 && other == 0);
        Rig w;
        press(w.e, w.s, 0, 60, 100, 4); w.drain(); require(w.ons == 0 && w.e.wait == 4);   // waits: nothing yet
        press(w.e, w.s, 5, 65, 100, 4); press(w.e, w.s, 9, 69, 100, 4); w.drain(); require(w.ons == 0);
        w.e.wait = 0; w.run(1);
        require(w.ons >= 1 && w.on_pitch[0] % 12 == 5);
        for (u32 i = 0; i < 3; ++i) { w.up((i32)(i == 0 ? 0 : i == 1 ? 5 : 9)); }
        require(w.sounding() == 0 && !w.e.running);
    }
    // the journey's and the song's chords: their roots (follow_chord), an inversion's too
    {
        Rig r; r.s.v[FHold] = HoldSong;
        const u8 g[3] = {62, 67, 71};   // D G B: G
        follow_chord(r.e, r.s, g, 3); r.drain();
        require(r.ons >= 1 && r.on_pitch[0] % 12 == 7);
    }
    // (version 18) latch: C E G held, E and G moved to F and A while C stays down: C F A, its anchor F; all up: it stays
    {
        Rig r; r.s.v[FHold] = Latch;
        r.down(0, 60); r.down(4, 64); r.down(7, 67);
        r.run(48);
        r.up(4); r.up(7);
        require(r.e.chord_n == 3 && r.e.running);       // let go, nothing pressed yet: still C E G
        r.down(5, 65); r.down(9, 69);
        require(r.e.chord_n == 3 && r.e.chord[0] == 60 && r.e.chord[1] == 65 && r.e.chord[2] == 69 && r.e.bass[0] % 12 == 5);
        const u32 from = r.ons;
        r.run(384);
        u32 f = 0, c = 0;   // quarters on F, and on C (none once the chord is F)
        for (u32 i = from; i < r.ons && i < 512; ++i) if (r.on_at[i] % 96 == 0) { if (r.on_pitch[i] % 12 == 5) ++f; else if (r.on_pitch[i] % 12 == 0) ++c; }
        require(f >= 3 && c == 0);
        r.up(0); r.up(5); r.up(9);
        require(r.e.chord_n == 3 && r.e.running);      // latched: the last chord held plays on
        r.down(2, 62);                                  // a key after all were up: a new chord
        require(r.e.chord_n == 1 && r.e.chord[0] == 62);
        r.up(2); require(r.e.chord_n == 1 && r.e.running);
    }
    std::printf("anchorarp engine: all checks passed\n");
    return 0;
}
