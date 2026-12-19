// (14 Dec 2026, John: "tremolo strings have a weird click") every preset whose level moves with an LFO (the sidechain
// pump, MOVEMENT's tremolo, the tempo wobble) held for 1.6 s on C3 and C4 at MOVEMENT's middle and right end: the
// steepest change of the level between 0.5 ms windows after the attack (dB per ms) and the highest burst of clicks
// (the second difference's peak against the signal's rms). Flags over 4 dB/ms. Before the pump eased in (14 Dec) the pump presets read 3.5..7.8 in the top 12 dB and 8..18 over 30 dB; chords and detuned saws beat at up to ~3.
//   c++ -std=gnu++11 -O2 -o /tmp/click tests/click_test.cpp && /tmp/click
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
#include "../synth.h"
using namespace df;
static double steep(u32 p, int move, int note) {   // the level over two of the note's periods, every half ms
    Voice v; memset(&v, 0, sizeof v);
    i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, move, 50};
    const double fs = 88200; const int blocks = (int)((kPresets[p].aatk > 60 ? 2.6 : 1.8) * fs / FRAMES);
    std::vector<double> x;
    for (int b = 0; b < blocks; ++b) {
        i32 o[2 * FRAMES];
        render(v, vals, kNoteStep[note], 100u << 24, b == 0 ? (u32)(EvFresh | EvBegins) : 0u, 60211200u, 0, 0, 0, 0, o);
        for (int k = 0; k < FRAMES; ++k) x.push_back((o[2 * k] + (double)o[2 * k + 1]) / 4294967296.0);
    }
    const int heard = note + 12 * kPresets[p].oct;   // the preset's own octave (a bass plays two down)
    const int win = (int)lround(2 * fs / (440.0 * pow(2, (heard - 69) / 12.0))), hop = 44;
    std::vector<double> e;
    for (size_t at = 0; at + win < x.size(); at += hop) { double a = 0; for (int k = 0; k < win; ++k) a += x[at + k] * x[at + k]; e.push_back(10 * log10(a / win + 1e-14)); }
    double mx = 0, top = *std::max_element(e.begin(), e.end());
    const size_t from = (size_t)((kPresets[p].aatk > 60 ? 1.6 : 0.8) * 2000);   // past the attack and the envelopes' fall: what moves now is an LFO
    for (size_t i = from + 2; i < e.size(); ++i) if (e[i] > top - 12 && e[i - 2] > top - 12)   // (in the top 12 dB: near a gate's silence any smooth fade reads steep in dB)
            mx = std::max(mx, fabs(e[i] - e[i - 2]));   // per ms
    return mx;
}
int main() {
    int flagged = 0;
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        if (kAlias[p] != p) continue;
        const Preset& q = kPresets[p];
        double w = 0; const char* where = "";
        for (int move : {50, 100}) for (int note : {72}) { const double s = steep(p, move, note); if (s > w) { w = s; where = move == 50 ? "middle" : "right"; } }
        if (q.pump || q.wob || w > 4.0) printf("%3u %-18s pump %3d wob %3d rate %d  steepest %5.2f dB/ms (%s)%s\n", p, q.name, q.pump, q.wob, q.wrate, w, where, w > 4.0 ? "  CLICK" : "");
        flagged += w > 4.0;
    }
    printf("%d flagged\n", flagged);
}
