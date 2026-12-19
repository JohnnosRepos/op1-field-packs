#include <cstdlib>
// Host checks of Dragonfly's voice: every preset plays an anchor-and-movement pattern at 120 bpm through two voices,
// as Anchor Arp would; the test checks it is never silent, never stuck at full scale, never runs away, and prints each
// preset's loudness so the presets' levels can be matched. With a folder argument it also writes a WAV of each.
//   c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/df_test tests/render_test.cpp && /tmp/df_test [folder]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../synth.h"

using namespace df;

static void wav(const char* path, const std::vector<short>& s) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    const unsigned rate = 44100, n = (unsigned)s.size(), bytes = n * 2;
    auto w32 = [&](unsigned v) { std::fwrite(&v, 4, 1, f); };
    auto w16 = [&](unsigned short v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(1); w32(rate); w32(rate * 2); w16(2); w16(16);
    std::fwrite("data", 1, 4, f); w32(bytes);
    std::fwrite(s.data(), 2, n, f);
    std::fclose(f);
}

struct Note { int start, len, pitch, vel; unsigned role; };

int main(int argc, char** argv) {
    const char* folder = argc > 1 ? argv[1] : 0;
    // 16 steps of a sixteenth at 120 bpm: 11,025 frames at 88.2 kHz; chord C2 C3 Eb3 G3. Anchor on steps 0, 6, 10;
    // movement the rest, with a ratchet on step 13 and a jump on step 15.
    const int stepf = 11025;
    std::vector<Note> notes;
    const int chord[4] = {36, 48, 51, 55};
    for (int loop = 0; loop < 4; ++loop)
        for (int st = 0; st < 16; ++st) {
            const int at = (loop * 16 + st) * stepf;
            const bool anchor = st == 0 || st == 6 || st == 10;
            if (anchor) { notes.push_back({at, stepf * 2, chord[(st / 6) & 1], 100, (unsigned)RLinked}); continue; }
            int pitch = chord[1 + (st % 3)];
            unsigned role = RLinked | RMove;
            if (st == 15) { pitch += 12; role |= RJump; }
            if (st == 13) {
                notes.push_back({at, stepf / 2 - 200, pitch, 87, role | RRatchet});
                notes.push_back({at + stepf / 2, stepf / 2 - 200, pitch, 70, role | RRatchet | RRepeat});
                continue;
            }
            notes.push_back({at, (stepf * 7) / 10, pitch, 87, role});
        }
    const int total = 64 * stepf + 44100;
    const unsigned period = (unsigned)(229.6875 * 262144.0);   // 1/96 beat at 120 bpm, frames of 44.1 kHz, Q18

    int bad = 0;
    for (u32 pi = 0; pi < (u32)kPresetCount; ++pi) {
        i32 values[PCount] = {(i32)pi, 50, 50, 50, 50, 50, 50, 50};
        Voice v[2];
        std::memset(v, 0, sizeof v);
        int cur[2] = {-1, -1};         // the note index each voice plays
        u32 fresh[2] = {EvFresh, EvFresh};
        std::vector<short> outw;
        double sum = 0, win = 0; int peak = 0, clipped = 0, wn = 0;
        std::vector<double> wins;
        size_t next = 0;
        for (int at = 0; at < total; at += FRAMES) {
            u32 ev[2] = {fresh[0], fresh[1]};
            fresh[0] = fresh[1] = 0;
            while (next < notes.size() && notes[next].start < at + FRAMES) {
                const int vn = (notes[next].role & RMove) ? 1 : 0;
                cur[vn] = (int)next; ev[vn] |= EvBegins; ++next;
            }
            i32 mix[FRAMES] = {0};
            for (int vn = 0; vn < 2; ++vn) {
                const int ni = cur[vn];
                u32 step = kNoteStep[60], vel = 100u << 24, role = 0;
                bool gate = false;
                if (ni >= 0) {
                    const Note& n = notes[(size_t)ni];
                    step = kNoteStep[n.pitch]; vel = (u32)n.vel << 24; role = n.role;
                    gate = at < n.start + n.len;
                    if (!gate && at - FRAMES < n.start + n.len) ev[vn] |= EvEnds;
                }
                const i32 sweep = (i32)((at % (stepf * 64)) * 32767.0 / (stepf * 64));
                i32 out[2 * FRAMES];
                render(v[vn], values, step, vel, ev[vn], period, role, sweep, (u32)vn, 0, out);
                // a stand-in for the unit's envelope: on while the key is down, a 30 ms release after
                for (int k = 0; k < FRAMES; ++k) {
                    double g = 1.0;
                    if (ni >= 0 && !gate) {
                        const Note& n = notes[(size_t)ni];
                        const double since = (at + k - (n.start + n.len)) / 88200.0;
                        g = since > 0 ? std::exp(-since / 0.03) : 1.0;
                    }
                    mix[k] += (i32)((out[2 * k] >> 16) * g);
                }
            }
            for (int k = 0; k < FRAMES; ++k) {
                const int y = mix[k];
                if (std::abs(y) > peak) peak = std::abs(y);
                if (std::abs(y) >= 32767) ++clipped;
                sum += (double)y * y; win += (double)y * y;
                if (++wn == 882) { wins.push_back(std::sqrt(win / wn)); win = 0; wn = 0; }
                if (k % 2 == 0) outw.push_back((short)(y > 32767 ? 32767 : y < -32767 ? -32767 : y));
            }
        }
        const double rms = std::sqrt(sum / total);
        std::sort(wins.begin(), wins.end());
        const double loud = wins[wins.size() * 99 / 100];   // the loudness while it plays: the 99th centile of 10 ms windows
        const int suggest = (int)std::lround(kPresets[pi].level * 6000.0 / (loud + 1));
        const double db = 20 * std::log10(rms / 32767.0 + 1e-9);
        const bool swell = kPresets[pi].aatk >= 75;   // a slow swell (a second or more) is near silent on sixteenths: held, not arped
        const bool ok = (rms > 300 || swell) && clipped < total / 200;
        if (!ok) ++bad;
        std::printf("%2u %-15s rms %6.0f (%6.1f dBFS) loud %6.0f peak %6d clipped %6d level %3d->%3d%s\n", pi,
                    kPresets[pi].name, rms, db, loud, peak, clipped, kPresets[pi].level, suggest, ok ? "" : "  <-- check");
        if (folder) {
            char path[4096];
            std::snprintf(path, sizeof path, "%.200s/%03u %.15s.wav", folder, pi, kPresets[pi].name);
            wav(path, outw);
        }
    }
    // pan (the arps' own: the rest have WIDTH): in the middle both sides alike; ping-pong at full puts a left note only
    // left, a right note only right, and keeps an anchor note (side 0) in the middle
    i32 arp0 = 0;
    while (arp0 < (i32)kPresetCount - 1 && !arp_controls((u32)arp0)) ++arp0;
    {
        i32 vals[PCount] = {arp0, 50, 50, 50, 50, 50, 50, 100};
        const int sides[3] = {-32767, 32767, 0};
        for (int si = 0; si < 3; ++si) {
            Voice pv; std::memset(&pv, 0, sizeof pv);
            i32 o[2 * FRAMES];
            double l = 0, r = 0;
            for (int b = 0; b < 40; ++b) {
                render(pv, vals, kNoteStep[60], 100u << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, sides[si], o);
                for (int k = 0; k < FRAMES; ++k) { l += std::fabs((double)o[2 * k]); r += std::fabs((double)o[2 * k + 1]); }
            }
            const bool ok = sides[si] < 0 ? (r == 0 && l > 0) : sides[si] > 0 ? (l == 0 && r > 0) : std::fabs(l - r) < 1;
            if (!ok) { std::printf("pan side %d: left %.0f right %.0f\n", sides[si], l, r); ++bad; }
        }
        vals[PPan] = 50;
        Voice pv; std::memset(&pv, 0, sizeof pv);
        i32 o[2 * FRAMES];
        render(pv, vals, kNoteStep[60], 100u << 24, EvFresh | EvBegins, 0, 0, 0, 0, 1, o);
        for (int k = 0; k < FRAMES; ++k) if (o[2 * k] != o[2 * k + 1]) { std::printf("mono pan differs\n"); ++bad; break; }
        // half way: a note half right is full on the right and half on the left
        vals[PPan] = 100;
        Voice hv; std::memset(&hv, 0, sizeof hv);
        double l = 0, r = 0;
        for (int b = 0; b < 40; ++b) {
            render(hv, vals, kNoteStep[60], 100u << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, 16384, o);
            for (int k = 0; k < FRAMES; ++k) { l += std::fabs((double)o[2 * k]); r += std::fabs((double)o[2 * k + 1]); }
        }
        if (std::fabs(l / r - 0.5) > 0.02) { std::printf("half pan: left/right %.3f\n", l / r); ++bad; }
    }
    // WIDTH (14 Dec 2026, every preset but the arps): the caller's place does nothing; at 0 a spread preset is mono; at
    // 100 its side (left minus right) is wider than as made, and a note's side holds little under 150 Hz
    {
        i32 wp = 0;
        while (wp < (i32)kPresetCount - 1 && !(kPresets[wp].mode == MSuper && kPresets[wp].wide && !arp_controls((u32)wp) && kAlias[wp] == (u32)wp)) ++wp;
        double side[3] = {0, 0, 0};
        const int wv[3] = {0, 50, 100};
        for (int wi = 0; wi < 3; ++wi) {
            i32 vals[PCount] = {wp, 50, 50, 50, 50, 50, 50, wv[wi]};
            Voice wv_; std::memset(&wv_, 0, sizeof wv_);
            i32 o[2 * FRAMES];
            for (int b = 0; b < 60; ++b) {
                render(wv_, vals, kNoteStep[60], 100u << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, 32767, o);
                for (int k = 0; k < FRAMES; ++k) side[wi] += std::fabs((double)o[2 * k] - (double)o[2 * k + 1]);
            }
        }
        if (side[0] != 0) { std::printf("width 0 of %s is not mono\n", kPresets[wp].name); ++bad; }
        if (!(side[2] > side[1] * 1.5)) { std::printf("width 100 of %s: side %.3g against %.3g as made\n", kPresets[wp].name, side[2], side[1]); ++bad; }
        // the side a held low note gets at full width (a plain preset, no spread of its own): little next to its middle
        i32 pp = 0;
        while (pp < (i32)kPresetCount - 1 && !(kPresets[pp].cat == CBass && !kPresets[pp].wide && !arp_controls((u32)pp) && kAlias[pp] == (u32)pp)) ++pp;
        i32 vals[PCount] = {pp, 50, 50, 50, 50, 50, 50, 100};
        Voice bv; std::memset(&bv, 0, sizeof bv);
        i32 o[2 * FRAMES];
        double mid = 0, sd = 0;
        for (int b = 0; b < 60; ++b) {
            render(bv, vals, kNoteStep[36], 100u << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, 0, o);
            for (int k = 0; k < FRAMES; ++k) { mid += std::fabs((double)o[2 * k] + (double)o[2 * k + 1]); sd += std::fabs((double)o[2 * k] - (double)o[2 * k + 1]); }
        }
        std::printf("width: %s side x%.2f at 100, mono at 0; %s at full width: side %.0f%% of its middle\n", kPresets[wp].name, side[2] / side[1], kPresets[pp].name, 100 * sd / mid);
        if (sd > 0.35 * mid) { std::printf("width throws %s's low end to the side\n", kPresets[pp].name); ++bad; }
    }
    double strength[kPresetCount];
    // morph: for every preset the two ends play, do not clip, differ from the middle and from each other; the middle is
    // the preset as made; resonance in the middle is the preset's own
    for (u32 pi = 0; pi < (u32)kPresetCount; ++pi) {
        double e[3] = {0, 0, 0}; int pk[3] = {0, 0, 0}; std::vector<double> sig[3];
        const int mv[3] = {0, 50, 100};
        for (int mi = 0; mi < 3; ++mi) {
            i32 vals[PCount] = {(i32)pi, 50, 50, mv[mi], 50, 50, 50, 50};
            Voice mvx; std::memset(&mvx, 0, sizeof mvx);
            i32 o[2 * FRAMES];
            for (int b = 0; b < 120; ++b) {
                render(mvx, vals, kNoteStep[60], 100u << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, 0, o);   // the key held: the release is the preset's own (kRelease), not morph's
                for (int k = 0; k < FRAMES; ++k) {
                    const double y = o[2 * k] / 65536.0;
                    e[mi] += y * y; if (std::abs((int)y) > pk[mi]) pk[mi] = std::abs((int)y); sig[mi].push_back(y);
                }
            }
            if (pk[mi] >= 32767) { std::printf("morph %d on %s clips\n", mv[mi], kPresets[pi].name); ++bad; }
        }
        double d01 = 0, d12 = 0, n1 = 1e-9;
        for (size_t i = 0; i < sig[1].size(); ++i) { d01 += (sig[0][i] - sig[1][i]) * (sig[0][i] - sig[1][i]); d12 += (sig[2][i] - sig[1][i]) * (sig[2][i] - sig[1][i]); n1 += sig[1][i] * sig[1][i]; }
        if (d01 / n1 < 1e-4 || d12 / n1 < 1e-4) { std::printf("morph of %s does nothing audible (%.5f, %.5f)\n", kPresets[pi].name, d01 / n1, d12 / n1); ++bad; }
        strength[pi] = (d01 + d12) / n1;
        if (const char* lv = std::getenv("DF_LEVELS")) {   // each end's peak against the middle's, for gen_presets.py
            FILE* f = std::fopen(lv, pi == 0 ? "w" : "a");
            if (f) { std::fprintf(f, "%s\t%.4f\t%.4f\n", kPresets[pi].name, (double)pk[0] / (pk[1] + 1), (double)pk[2] / (pk[1] + 1)); std::fclose(f); }
        }
        const double loud = (double)pk[2] / (pk[1] + 1), soft = (double)pk[0] / (pk[1] + 1);   // by peak: a longer note holds more energy
        if (loud > 1.6 || loud < 0.6 || soft > 1.6 || soft < 0.6) { std::printf("morph of %s changes the level too much (left %.2fx, right %.2fx)\n", kPresets[pi].name, soft, loud); ++bad; }
        Shape sh; i32 mid[PCount] = {(i32)pi, 50, 50, 50, 50, 50, 50, 50}; shape_of(mid, sh);
        const Preset& pm = kPresets[preset_index((i32)pi)];   // a retired number plays its twin
        if (sh.res != pm.res || sh.drive != pm.drive || sh.fold != pm.fold || sh.cut8 != pm.cut * 256) { std::printf("middle of %s is not the preset\n", kPresets[pi].name); ++bad; }
    }
    {   // the weakest morphs, to listen to first
        u32 ord[kPresetCount]; for (u32 i = 0; i < (u32)kPresetCount; ++i) ord[i] = i;
        std::sort(ord, ord + kPresetCount, [&](u32 a, u32 b) { return strength[a] < strength[b]; });
        std::printf("weakest morphs:");
        for (int i = 0; i < 8; ++i) std::printf(" %s (%.2f)", kPresets[ord[i]].name, strength[ord[i]]);
        std::printf("\n");
    }
    {   // the upgrades of 13 Dec 2026, each heard where a preset uses it
        auto find = [](const char* n) { for (u32 i = 0; i < (u32)kPresetCount; ++i) if (!std::strcmp(kPresets[i].name, n)) return (i32)i; return -1; };
        // one note, 0.8 s: the energy of the left and right in [from, to) frames, and of their difference
        auto play = [](i32 pi, u32 vel, int from, int to, double* l, double* r, double* d) {
            i32 vals[PCount] = {pi, 50, 50, 50, 50, 50, 50, 50};
            Voice vv; std::memset(&vv, 0, sizeof vv);
            *l = *r = *d = 0;
            for (int b = 0; b < 550; ++b) {
                i32 o[2 * FRAMES];
                render(vv, vals, kNoteStep[60], vel << 24, b == 0 ? (EvFresh | EvBegins) : 0, 0, 0, 0, 0, 0, o);
                for (int k = 0; k < FRAMES; ++k) {
                    const int at = b * FRAMES + k;
                    if (at < from || at >= to) continue;
                    const double x = o[2 * k] / 65536.0, y = o[2 * k + 1] / 65536.0;
                    *l += x * x; *r += y * y; *d += (x - y) * (x - y);
                }
            }
        };
        double l1, r1, d1, l2, r2, d2;
        const i32 pad = find("air pad"), saw = find("hyper saw"), keys = find("velo keys"), lead = find("drift lead");
        if (pad < 0 || saw < 0 || keys < 0 || lead < 0) { std::printf("an upgrade preset is missing\n"); ++bad; }
        else {
            play(pad, 100, 0, 1764, &l1, &r1, &d1); play(pad, 100, 26460, 28224, &l2, &r2, &d2);
            if (l1 > 0.05 * l2) { std::printf("air pad's attack: its first 20 ms not quiet (%.3f of later)\n", l1 / l2); ++bad; }
            play(saw, 100, 8820, 44100, &l1, &r1, &d1);
            if (d1 < 0.05 * (l1 + r1)) { std::printf("hyper saw is not spread (%.3f)\n", d1 / (l1 + r1)); ++bad; }
            play(lead, 100, 8820, 44100, &l2, &r2, &d2);
            if (d2 > 1e-6 * (l2 + r2)) { std::printf("drift lead is not mono\n"); ++bad; }
            play(keys, 30, 0, 22050, &l1, &r1, &d1); play(keys, 127, 0, 22050, &l2, &r2, &d2);
            if (l1 > 0.4 * l2) { std::printf("velo keys: a soft key not softer (%.2f)\n", l1 / l2); ++bad; }
        }
    }
    // the helpers
    for (int n = 1; n < 127; ++n) {
        const i32 got = note_of(kNoteStep[n] + 1);
        if ((got >> 8) != n) { std::printf("note_of(%d) = %d\n", n, got >> 8); ++bad; }
    }
    const u32 up12 = shift_step(kNoteStep[60], 12 * 256), down7 = shift_step(kNoteStep[60], -7 * 256);
    if (std::abs((int)up12 - (int)kNoteStep[72]) > 200 || std::abs((int)down7 - (int)kNoteStep[53]) > 200) {
        std::printf("shift_step: %u vs %u, %u vs %u\n", up12, kNoteStep[72], down7, kNoteStep[53]); ++bad;
    }
    std::printf(bad ? "%d problem(s)\n" : "all good\n", bad);
    return bad ? 1 : 0;
}
