// Every preset played dry and through its own kFx settings: loudness ratio, peak, clipping.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../synth.h"
#include "../presets.h"
#include "../fx.h"
static dfx::State st;
static const unsigned PERIOD = 120u << 18;
int main() {
    int bad = 0;
    for (unsigned p = 0; p < df::kPresetCount; ++p) {
        std::vector<int> l, r;
        df::Voice v; std::memset(&v, 0, sizeof v);
        df::i32 vals[df::PCount] = {(df::i32)p, 50, 50, 50, 50, 50, 50, 50};
        static const int notes[8] = {48, 55, 60, 63, 67, 72, 51, 58};
        const unsigned blocks = 4 * 88200u / df::FRAMES;
        for (unsigned b = 0; b < blocks; ++b) {
            unsigned ev = b == 0 ? (unsigned)df::EvFresh : 0u;
            if (b % 40 == 0) ev |= (unsigned)df::EvBegins;
            if (b % 40 == 25) ev |= (unsigned)df::EvEnds;
            df::i32 out[2 * df::FRAMES];
            df::render(v, vals, df::kNoteStep[notes[(b / 40) % 8]], 100u << 24, ev, 60211200u, df::RLinked, 0, 0, 0, out);
            for (int k = 0; k < df::FRAMES; k += 2) { l.push_back(out[2 * k]); r.push_back(out[2 * k + 1]); }
        }
        auto stat = [&](const std::vector<int>& a, const std::vector<int>& b, double& rms, double& pk) {
            double s = 0; pk = 0;
            for (size_t i = 0; i < a.size(); ++i) { double x = a[i] / 2147483648.0, y = b[i] / 2147483648.0; s += x*x + y*y; pk = std::fmax(pk, std::fmax(std::fabs(x), std::fabs(y))); }
            rms = std::sqrt(s / (2.0 * a.size()));
        };
        double r0, p0; stat(l, r, r0, p0);
        const df::FxSet& f = df::kFx[p];
        int k[4] = {f.drive, f.chorus, f.delay, f.reverb};
        int m[dfx::MCount] = {f.tone, f.speed, f.repeats, f.size, f.time, -1, 50, 50, 50};
        dfx::reset(st);
        std::vector<int> l2 = l, r2 = r;
        for (size_t at = 0; at + 64 <= l2.size(); at += 64) dfx::process(st, &l2[at], &r2[at], 64, k, m, true, at == 0, PERIOD, df::chorus_full(p));
        double r1, p1; stat(l2, r2, r1, p1);
        const double ratio = r1 / (r0 > 1e-9 ? r0 : 1e-9);
        const bool flag = (p0 > 0.01 && (ratio > 1.35 || ratio < 0.7)) || p1 > 0.97;   // a slow swell is near silent in these short notes
        if (flag) { ++bad; std::printf("%3u %-18s x%.2f peak %.2f -> %.2f\n", p, df::kPresets[p].name, ratio, p0, p1); }
    }
    std::printf("%d flagged\n", bad);
}
