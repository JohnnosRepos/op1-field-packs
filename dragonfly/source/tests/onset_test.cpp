// (14 Dec 2026, John: "six keys ... and a lot of other hard attack presets sound better with a slightly lesser attack")
// every browsable preset's onset at C4, velocity 100, all knobs in the middle: the level's rise (10% -> 90% of the peak
// of the first 300 ms, in ms, from a 0.5 ms peak follower), the level 2 ms in against that peak (dB; near 0 = a hard
// step), and the share above ~2.5 kHz in the first 30 ms against the whole note (dB, as tests/attack_test.cpp).
//   c++ -std=gnu++11 -O2 -o /tmp/onset tests/onset_test.cpp && /tmp/onset
// columns: number name cat aatk fatk arp pump rise10_90 at2ms hf30
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../synth.h"
using namespace df;
int main() {
    const char* cats[] = {"bass", "lead", "pluck", "arp", "pad", "keys", "bell", "fx"};
    for (int p = 0; p < kPresetCount; ++p) {
        if ((int)kAlias[p] != p) continue;
        const Preset& P = kPresets[p];
        Voice v; memset(&v, 0, sizeof v); i32 vals[PCount] = {p, 50, 50, 50, 50, 50, 50, 50};
        const double fs = 88200, w = 2 * M_PI * 2500 / fs, c = (1 - w / 2) / (1 + w / 2);
        static double env[30000]; double y1 = 0, x1 = 0, z1 = 0, py = 0, hp30 = 0, all30 = 0, body = 0; long n30 = 0, nb = 0;
        const int N = (int)(0.3 * fs);
        for (int b = 0; b * FRAMES < N; ++b) {
            i32 o[2 * FRAMES];
            render(v, vals, kNoteStep[60], 100u << 24, b == 0 ? (u32)(EvFresh | EvBegins) : 0u, 60211200u, 0, 0, 0, 0, o);
            for (int k = 0; k < FRAMES; ++k) {
                const long t = (long)b * FRAMES + k; if (t >= N) break;
                const double x = (o[2 * k] + (double)o[2 * k + 1]) / 4294967296.0;
                const double y = c * (y1 + x - x1); x1 = x; y1 = y;
                const double z = c * (z1 + y - py); py = y; z1 = z;
                if (t < (long)(0.03 * fs)) { hp30 += z * z; all30 += x * x; ++n30; } else { body += x * x; ++nb; }
                env[t] = fabs(x);
            }
        }
        // the peak follower over 0.5 ms windows (44 samples), reported at each window's end
        const int Wn = 44, nw = N / Wn; static double pk[1000]; double top = 0;
        for (int i = 0; i < nw; ++i) { double m = 0; for (int k = 0; k < Wn; ++k) m = fmax(m, env[i * Wn + k]); pk[i] = m; top = fmax(top, m); }
        int i10 = -1, i90 = -1; for (int i = 0; i < nw; ++i) { if (i10 < 0 && pk[i] >= 0.1 * top) i10 = i; if (i90 < 0 && pk[i] >= 0.9 * top) { i90 = i; break; } }
        const double rise = (i90 - i10) * Wn / fs * 1000, at2 = 20 * log10(pk[3] / top + 1e-9);
        const double hf = 10 * log10(hp30 / n30 / ((all30 + body) / (n30 + nb)) + 1e-12);
        printf("%3d %-15s %-5s %3d %3d %d %3d %6.1f %6.1f %6.1f\n", p, P.name, cats[P.cat], P.aatk, P.fatk, arp_controls(p) ? 1 : 0, P.pump, rise, at2, hf);
    }
}
