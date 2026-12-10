// Host checks for Anchor Arp's engine (arp.h), the OP-1 Field port. Build and run:
//   c++ -std=gnu++11 -O2 -Wall -Werror -o /tmp/arp_test tests/arp_test.cpp && /tmp/arp_test
#include "../arp.h"
#include "../captions.h"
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
        Settings s; preset_into(s, p); s.v[FHold] = 0;
        require(valid(s));
        char t[40];
        for (u32 f = 0; f < FCount; ++f) { caption(t, sizeof t, s, f); require(t[0]); }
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
            if (p == 0) { r.s.v[FRatchet] = 12; r.s.v[FJump] = 12; r.s.v[FHuman] = 10; r.s.v[FRType] = (u8)(rate % kRTypes); }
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
    std::printf("anchorarp engine: all checks passed\n");
    return 0;
}
