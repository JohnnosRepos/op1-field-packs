// (14 Dec 2026, John: "many [fm seven] still have a harsh immediate attack") each named preset's first 30 ms against
// its body (30..300 ms) at C4, velocity 100 and 127: the level above ~2.5 kHz (a 2nd-order high-pass) in the first
// 30 ms against the whole note's level (dB; higher = a harsher, glassier strike), and the first 30 ms' rms against the
// body's (the strike's jump). Run with the preset names: /tmp/attack "seven ep" "seven tine" ...
//   c++ -std=gnu++11 -O2 -o /tmp/attack tests/attack_test.cpp
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "../synth.h"
using namespace df;
int main(int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        int p = -1; for (int i = 0; i < kPresetCount; ++i) if (!strcmp(kPresets[i].name, argv[a])) { p = i; break; }
        if (p < 0) { printf("%s: no such preset\n", argv[a]); continue; }
        printf("%-15s", argv[a]);
        for (int vel : {100, 127}) {
            Voice v; memset(&v, 0, sizeof v); i32 vals[PCount] = {p, 50, 50, 50, 50, 50, 50, 50};
            const double fs = 88200, w = 2 * M_PI * 2500 / fs, c = (1 - w / 2) / (1 + w / 2);
            double y1 = 0, x1 = 0, z1 = 0, hp30 = 0, all30 = 0, body = 0; long n30 = 0, nb = 0; double py = 0;
            for (int b = 0; b < (int)(0.3 * fs / FRAMES); ++b) {
                i32 o[2 * FRAMES];
                render(v, vals, kNoteStep[60], (u32)vel << 24, b == 0 ? (u32)(EvFresh | EvBegins) : 0u, 60211200u, 0, 0, 0, 0, o);
                for (int k = 0; k < FRAMES; ++k) {
                    const double x = (o[2 * k] + (double)o[2 * k + 1]) / 4294967296.0;
                    const double y = c * (y1 + x - x1); x1 = x; y1 = y;            // one pole high-pass
                    const double z = c * (z1 + y - py); py = y; z1 = z;            // twice
                    const long t = (long)b * FRAMES + k;
                    if (t < (long)(0.03 * fs)) { hp30 += z * z; all30 += x * x; ++n30; } else { body += x * x; ++nb; }
                }
            }
            printf("  v%d: hf %6.1f dB  strike %+5.1f dB", vel, 10 * log10(hp30 / n30 / ((all30 + body) / (n30 + nb)) + 1e-12), 10 * log10((all30 / n30) / (body / nb) + 1e-12));
        }
        printf("\n");
    }
}
