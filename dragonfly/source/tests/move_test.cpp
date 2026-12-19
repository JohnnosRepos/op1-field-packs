// MOVEMENT's reach (14 Dec 2026, John: "not much movement" on the presets he tried): for every live preset but the
// arps, how deep its moving parts go at MOVEMENT 50 (as made) and at 100, from the engine's own shape (shape_of):
//   vibrato in cents, the filter LFO in semitones, the pulse width's / wavetable's wander (only where there is a pulse
//   or a wavetable), FM's breathing, and analog drift. Score: vib/15 + filter/6 + pwm/30 (pulse) + fm/30 + drift/100 + tremolo dB/1.5,
//   about 1 = plainly heard. "gain" is what MOVEMENT's right end adds; flagged under 1.5.
//   c++ -std=gnu++11 -O2 -I. -o /tmp/move tests/move_test.cpp && /tmp/move [-v]
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include "../synth.h"
using namespace df;
static double trem_of(const Shape& s) { return s.trem; }
static double score(u32 p, int move, double* parts) {
    i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, 50, 50};
    vals[PAccent] = move;
    Shape s; shape_of(vals, s);
    const Preset& q = kPresets[p];
    const bool lfo = s.l2rate != 0;
    const double vib = lfo ? s.l2vib * 1.0 : 0, cut = lfo ? s.l2cut * 0.24 : 0;
    const bool pulse = q.mode == MWave || q.w1 == WSqr || q.w2 == WSqr;
    const double pwm = pulse ? s.pwm * 0.4 : 0, fm = s.l2fm * 0.75, drift = s.drift;
    const double trem = trem_of(s) > 0 ? -20 * log10(1 - trem_of(s) / 100.0) : 0;   // the tremolo's dip, dB
    parts[0] = vib; parts[1] = cut; parts[2] = pwm; parts[3] = fm; parts[4] = drift; parts[5] = trem;
    return vib / 15 + cut / 6 + pwm / 30 + fm / 30 + drift / 100 + trem / 1.5;
}
int main(int argc, char** argv) {
    const bool verbose = argc > 1;
    int weak = 0, all = 0; double sum0 = 0, sum1 = 0;
    std::vector<std::pair<double, u32>> list;
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        if (kAlias[p] != p || arp_controls(p)) continue;
        double a0[6], a1[6];
        const double a = score(p, 50, a0), b = score(p, 100, a1);
        ++all; sum0 += a; sum1 += b;
        list.push_back({b - a, p});
        if (b - a < 1.5) ++weak;
        if (verbose) printf("%-18s as made %.2f right %.2f gain %+.2f | vib %3.0f->%3.0f c  filter %4.1f->%4.1f st  pwm %4.1f->%4.1f  fm %4.1f->%4.1f  drift %3.0f->%3.0f  trem %.1f->%.1f dB\n",
                            kPresets[p].name, a, b, b - a, a0[0], a1[0], a0[1], a1[1], a0[2], a1[2], a0[3], a1[3], a0[4], a1[4], a0[5], a1[5]);
    }
    std::sort(list.begin(), list.end());
    printf("weakest:"); for (int i = 0; i < 10 && i < (int)list.size(); ++i) printf(" %s (%+.2f)", kPresets[list[i].second].name, list[i].first); printf("\n");
    printf("%d presets: mean score %.2f as made, %.2f at the right (gain %.2f); %d gain under 1.5\n", all, sum0 / all, sum1 / all, (sum1 - sum0) / all, weak);
    return 0;
}
