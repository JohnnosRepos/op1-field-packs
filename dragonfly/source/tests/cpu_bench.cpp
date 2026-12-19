// Host CPU proxy (14 Dec 2026): every live preset, one voice held then released, timed by rdtsc over many renders
// (x86, -O2: compare runs with each other, not with the Blackfin). Also dragonfly fx per preset.
//   c++ -std=gnu++11 -O2 -o /tmp/cpu tests/cpu_bench.cpp && /tmp/cpu
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <vector>
#include <x86intrin.h>
#include "../synth.h"
#include "../fx.h"
using namespace df;
typedef unsigned long long u64;
static dfx::State fxs;
int main(int argc, char** argv) {
    const int reps = argc > 1 ? atoi(argv[1]) : 3;
    double tot = 0, ftot = 0; int n = 0;
    std::vector<std::pair<double, const char*>> rows;
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        if (kAlias[p] != p) continue;
        if (getenv("DF_ONLY") && strcmp(getenv("DF_ONLY"), kPresets[p].name)) continue;
        double best = 1e30, fbest = 1e30;
        for (int r = 0; r < reps; ++r) {
            Voice v; std::memset(&v, 0, sizeof v);
            i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, 50, 50};
            u64 c = 0; i32 o[2 * FRAMES];
            for (int b = 0; b < 700; ++b) {   // 1 s held, then released
                u32 ev = b == 0 ? (u32)(EvFresh | EvBegins) : b == 690 ? (u32)EvEnds : 0u;
                u64 t0 = __rdtsc(); render(v, vals, kNoteStep[60], 100u << 24, ev, 60211200u, 0, 0, 0, 0, o); c += __rdtsc() - t0;
            }
            best = std::min(best, c / 700.0);
            const FxSet& f = kFx[p]; int kn[4] = {f.drive, f.chorus, f.delay, f.reverb}; int m[dfx::MCount] = {f.tone, f.speed, f.repeats, f.size, f.time, -1, 50, 50, 50};
            dfx::reset(fxs); i32 L[64], R[64]; u64 fc = 0;
            for (int b = 0; b < 700; ++b) { for (int i = 0; i < 64; ++i) { L[i] = (i32)((i * 7919 + b * 31) & 0xffff) << 12; R[i] = L[i]; }
                u64 t0 = __rdtsc(); dfx::process(fxs, L, R, 64, kn, m, true, b == 0, 120u << 18); fc += __rdtsc() - t0; }
            fbest = std::min(fbest, fc / 700.0);
        }
        rows.push_back({best, kPresets[p].name}); tot += best; ftot += fbest; ++n;
    }
    std::sort(rows.begin(), rows.end());
    printf("voice: mean %.0f, peak %.0f (%s); fx: mean %.0f (host cycles a render)\n", tot / n, rows.back().first, rows.back().second, ftot / n);
    for (int i = (int)rows.size() - 1; i >= (int)rows.size() - 12; --i) printf("  %6.0f %s\n", rows[i].first, rows[i].second);
}
