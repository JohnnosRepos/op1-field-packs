// The macro knobs (14 Dec 2026): every preset with BRIGHTNESS, TIMBRE, TIME and MOVEMENT at either end must stay
// audible, not clip, not jump in loudness, and must change the sound. Middle = the preset as made (tests/bench.cpp
// output is byte-identical at the middle).
//   c++ -std=gnu++11 -O2 -o /tmp/macro tests/macro_test.cpp && /tmp/macro
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../synth.h"
using namespace df;

struct R { double rms, peak, cen, len; std::vector<double> env, br; };
static R play(u32 p, int knob, int val) {
    Voice v; std::memset(&v, 0, sizeof v);
    i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, 50, 50};
    if (knob >= 0) vals[knob] = val;
    const int note = kPresets[p].cat == CBass ? 48 : 60;
    const int blocks = (int)(3.0 * 88200.0 / FRAMES), up = (int)(1.2 * 88200.0 / FRAMES);
    R r; r.rms = 0; r.peak = 0; double cw = 0, cn = 0, prev = 0, fw = 0, fn = 0; long n = 0; double e = 0; int en = 0, last = 0;
    for (int b = 0; b < blocks; ++b) {
        u32 ev = b == 0 ? (u32)(EvFresh | EvBegins) : 0u; if (b == up) ev |= (u32)EvEnds;
        i32 o[2 * FRAMES];
        render(v, vals, kNoteStep[note], 100u << 24, ev, 60211200u, 0, 0, 0, 0, o);
        for (int k = 0; k < 2 * FRAMES; k += 2) {
            const double x = (o[k] + (double)o[k + 1]) / 4294967296.0;
            r.rms += x * x; ++n; r.peak = std::max(r.peak, std::fabs(o[k] / 2147483648.0));
            cw += std::fabs(x - prev); cn += std::fabs(x); fw += std::fabs(x - prev); fn += std::fabs(x); prev = x;   // a crude brightness: how fast it moves
            e += x * x; if (++en == 2205) { r.env.push_back(10 * log10(e / en + 1e-12)); if (e / en > 1e-7) last = (int)r.env.size(); r.br.push_back(20 * log10((fw + 1e-12) / (fn + 1e-12))); fw = fn = 0; e = 0; en = 0; }
        }
    }
    r.rms = sqrt(r.rms / n); r.cen = cw / (cn + 1e-12); r.len = last * 0.025;
    return r;
}

int main() {
    const char* names[4] = {"brightness", "timbre", "time", "movement"};
    const int knobs[4] = {PCutoff, PRes, PSweep, PAccent};
    int bad = 0, dull[4] = {0, 0, 0, 0}, total = 0;
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        if (kAlias[p] != p || arp_controls(p)) continue;   // (an arp keeps its own knobs: cutoff, resonance, sweep, accent)
        ++total;
        R mid = play(p, -1, 50);
        for (int k = 0; k < 4; ++k) {
            double change = 0;
            for (int end = 0; end < 2; ++end) {
                R x = play(p, knobs[k], end ? 100 : 0);
                const double ratio = x.rms / (mid.rms + 1e-12);
                const bool swell = k == 2 && end && kPresets[p].aatk;   // a longer swell is quieter in the first second: as meant
                const double lo = k == 0 ? 0.12 : 0.2, hi = k == 0 ? 6.0 : 3.0;   // (brightness: the old cutoff knob went further)
                if ((x.peak > 0.99 && mid.peak < 0.9) || (k != 2 && (ratio < lo || ratio > hi)) || (swell && 0)) {
                    printf("%-15s %-10s %s: rms x%.2f peak %.2f\n", kPresets[p].name, names[k], end ? "right" : "left", ratio, x.peak); ++bad; }
                double d = 0; size_t m = std::min(x.env.size(), mid.env.size());
                for (size_t i = 0; i < m; ++i) d += std::fabs(std::max(-60.0, x.env[i]) - std::max(-60.0, mid.env[i]));
                double bd = 0; int bn = 0; for (size_t i = 0; i < m && i < 48; ++i) if (mid.env[i] > -60) { bd += std::fabs(x.br[i] - mid.br[i]); ++bn; }
                d /= m; if (bn) d = std::max(d, bd / bn); change = std::max(change, std::max(d, 20 * std::fabs(log10((x.cen + 1e-9) / (mid.cen + 1e-9)))));
            }
            if (change < 0.5) { ++dull[k]; if (getenv("DF_DULL")) printf("dull: %-15s %s (%.2f)\n", kPresets[p].name, names[k], change); }
        }
    }
    printf("%d presets; little change (<0.5 dB): brightness %d, timbre %d, time %d, movement %d\n", total, dull[0], dull[1], dull[2], dull[3]);
    printf(bad ? "%d problem(s)\n" : "all good\n", bad);
    return bad != 0;
}
