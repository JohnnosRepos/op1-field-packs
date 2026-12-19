// Steps in the knobs (14 Dec 2026, John: hyper saw "jumps" where morph takes the drive from 0 to 1): every live preset,
// each knob swept a step at a time, a held note rendered fresh at each step; flags a step whose loudness (RMS) moves
// more than 1 dB, or whose brightness (the energy of its first difference over its own, in dB) more than 1.5 dB, where
// the steps beside it move a third as much or less.
//   c++ -std=gnu++11 -O2 -o /tmp/jump tests/jump_test.cpp && /tmp/jump [knob: 1 cutoff, 2 res, 3 morph ...]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "../synth.h"
using namespace df;
static void measure(u32 p, int knob, int val, double& rms, double& zc) {
    Voice v; memset(&v, 0, sizeof v);
    i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, 50, 50};
    vals[knob] = val;
    i32 o[2 * FRAMES];
    double e = 0, h = 0; long n = 0; i32 last = 0;
    for (int b = 0; b < 100; ++b) {   // 0.15 s; measured from 15 ms
        render(v, vals, kNoteStep[60], 100u << 24, b == 0 ? (u32)(EvFresh | EvBegins) : 0u, 60211200u, 0, 0, 0, 0, o);
        if (b < 10) continue;
        for (u32 k = 0; k < (u32)FRAMES; ++k) {
            const i32 x = (o[2 * k] >> 17) + (o[2 * k + 1] >> 17);
            e += (double)x * x; h += (double)(x - last) * (x - last); ++n; last = x;
        }
    }
    rms = 10 * log10(e / n + 1e-9); zc = 10 * log10((h + 1e-9) / (e + 1e-9));
}
int main(int argc, char** argv) {
    const int knob = argc > 1 ? atoi(argv[1]) : (int)PMorph;
    int flagged = 0;
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        if (kAlias[p] != p) continue;
        double r[101], z[101];
        for (int s = 0; s <= 100; ++s) measure(p, knob, s, r[s], z[s]);
        for (int s = 1; s < 100; ++s) {   // a step unlike both of its neighbours' steps
            if (r[s] < 30 || r[s + 1] < 30) continue;   // (near silence)
            const double d = r[s + 1] - r[s], dn = fabs(r[s] - r[s - 1]) + (s < 99 ? fabs(r[s + 2] - r[s + 1]) : 0);
            const double c = z[s + 1] - z[s], cn = fabs(z[s] - z[s - 1]) + (s < 99 ? fabs(z[s + 2] - z[s + 1]) : 0);
            if ((fabs(d) > 1.0 && fabs(d) > 1.5 * dn) || (fabs(c) > 1.5 && fabs(c) > 1.5 * cn)) {
                printf("%-18s knob %d step %d->%d: level %+.1f dB, brightness %+.1f dB\n", kPresets[p].name, knob, s, s + 1, d, c);
                ++flagged;
            }
        }
    }
    printf("%d steps flagged\n", flagged);
    return 0;
}
