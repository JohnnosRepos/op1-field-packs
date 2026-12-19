// Host checks of dragonfly fx (fx.h): a Dragonfly preset played through it at 44,100 a second.
//   c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/fx_test tests/fx_test.cpp && /tmp/fx_test [folder for WAVs]
// at 0 the sound passes bit for bit; nothing runs away or sticks at full scale; switched off, the tails die to exact
// silence; the drive keeps the loudness about level; each wagon changes the sound.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../synth.h"
#include "../presets.h"
#include "../fx.h"

static dfx::State st;
static const unsigned PERIOD = 120u << 18;   // a 96th of a beat at 120 bpm at 44,100: 0.5 s / 96 = 229.7 frames; near enough

// one preset's arp, 4 s at 44,100 (rendered at 88,200 by Dragonfly, every other frame kept), as Q1.31 stereo
static void source(unsigned preset, std::vector<int>& l, std::vector<int>& r, unsigned seconds) {
    df::Voice v; std::memset(&v, 0, sizeof v);
    df::i32 vals[df::PCount] = {(df::i32)preset, 50, 50, 50, 50, 50, 50, 50};
    static const int notes[8] = {48, 55, 60, 63, 67, 72, 51, 58};
    const unsigned blocks = seconds * 88200u / df::FRAMES;
    for (unsigned b = 0; b < blocks; ++b) {
        unsigned ev = b == 0 ? (unsigned)df::EvFresh : 0u;
        if (b % 40 == 0) ev |= (unsigned)df::EvBegins;
        if (b % 40 == 25) ev |= (unsigned)df::EvEnds;
        const bool playing = b < blocks * 3 / 4;   // the last quarter silent: the tails
        if (!playing) ev &= ~(unsigned)df::EvBegins;
        df::i32 out[2 * df::FRAMES];
        df::render(v, vals, df::kNoteStep[notes[(b / 40) % 8]], 100u << 24, ev, 60211200u, df::RLinked, 0, 0, 0, out);
        for (int k = 0; k < df::FRAMES; k += 2) { l.push_back(out[2 * k]); r.push_back(out[2 * k + 1]); }
    }
}

static void wav(const char* path, const std::vector<int>& l, const std::vector<int>& r) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    const unsigned n = (unsigned)l.size(), bytes = n * 4;
    auto w32 = [&](unsigned v) { std::fwrite(&v, 4, 1, f); };
    auto w16 = [&](unsigned short v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(2); w32(44100); w32(44100 * 4); w16(4); w16(16);
    std::fwrite("data", 1, 4, f); w32(bytes);
    for (unsigned i = 0; i < n; ++i) { short a = (short)(l[i] >> 16), b = (short)(r[i] >> 16); std::fwrite(&a, 2, 1, f); std::fwrite(&b, 2, 1, f); }
    std::fclose(f);
}

struct Result { double rms; int clipped; double diff; bool tail_silent; };

static Result run(unsigned preset, const int* knobs, const int* more, bool switch_off_at_end, const char* folder, const char* name) {
    std::vector<int> l, r;
    source(preset, l, r, 4);
    std::vector<int> l0 = l, r0 = r;
    dfx::reset(st);
    const size_t n = l.size();
    Result res = {0, 0, 0, true};
    for (size_t at = 0; at + 64 <= n; at += 64) {
        const bool on = !(switch_off_at_end && at > n * 3 / 4);
        dfx::process(st, &l[at], &r[at], 64, knobs, more, on, at == 0, PERIOD);
    }
    double sum = 0, d = 0;
    for (size_t i = 0; i < n; ++i) {
        const double a = l[i] / 2147483648.0, b = r[i] / 2147483648.0;
        sum += a * a + b * b;
        d += std::fabs(a - l0[i] / 2147483648.0) + std::fabs(b - r0[i] / 2147483648.0);
        if (std::abs(l[i] >> 16) >= 32767 || std::abs(r[i] >> 16) >= 32767) ++res.clipped;
    }
    res.rms = std::sqrt(sum / (2.0 * n));
    res.diff = d / (2.0 * n);
    if (switch_off_at_end) {   // a further 4 s of silence, switched off: the tails must end in exact silence
        std::vector<int> zl(64), zr(64);
        bool last_silent = false;
        for (int b = 0; b < 90 * 44100 / 64; ++b) {
            std::fill(zl.begin(), zl.end(), 0); std::fill(zr.begin(), zr.end(), 0);
            dfx::process(st, zl.data(), zr.data(), 64, knobs, more, false, false, PERIOD);
            bool silent = true;
            for (int k = 0; k < 64; ++k) silent = silent && zl[k] == 0 && zr[k] == 0;
            last_silent = silent;
        }
        res.tail_silent = last_silent && st.dquiet >= (unsigned)dfx::DL && st.rquiet >= (unsigned)dfx::RL;
    }
    if (folder) { char p[512]; std::snprintf(p, sizeof p, "%.400s/%s.wav", folder, name); wav(p, l, r); }
    return res;
}

int main(int argc, char** argv) {
    const char* folder = argc > 1 ? argv[1] : 0;
    int bad = 0;
    const unsigned pluck = 50, pad = 80;
    int more[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 50, 50};
    {   // all at 0: bit for bit
        int k[4] = {0, 0, 0, 0};
        Result a = run(pluck, k, more, false, 0, "dry");
        if (a.diff != 0) { std::printf("at 0 the sound changed\n"); ++bad; }
        std::printf("dry rms %.4f\n", a.rms);
    }
    int k0[4] = {0, 0, 0, 0};
    const double dry = run(pluck, k0, more, false, 0, "x").rms;
    // the drive's loudness across its amount and tone
    for (int tone = 0; tone <= 100; tone += 50) for (int a = 25; a <= 100; a += 25) {
        int k[4] = {a, 0, 0, 0}; int m[dfx::MCount] = {tone, 30, 40, 50, 4, -1, 50, 50, 50};
        Result x = run(pluck, k, m, false, 0, "x");
        const double ratio = x.rms / dry;
        std::printf("drive %3d tone %3d: loudness x%.2f clipped %d\n", a, tone, ratio, x.clipped);
        if (ratio < 0.5 || ratio > 2.0) { std::printf("  the drive changes the level too much\n"); ++bad; }
    }
    // each wagon at full, and all four, at both ends of their characters: stable, changes the sound, tails end
    for (int c = 0; c <= 100; c += 100) for (int w = 0; w <= 4; ++w) {
        int k[4] = {0, 0, 0, 0};
        if (w < 4) k[w] = 100; else { k[0] = 60; k[1] = 60; k[2] = 60; k[3] = 60; }
        int m[dfx::MCount] = {c, c, c, c, c ? 7 : 0, -1, 50, 50, 50};
        static const char* const names[5] = {"drive", "chorus", "delay", "reverb", "all"};
        char nm[64]; std::snprintf(nm, sizeof nm, "%s_%d", names[w], c);
        Result x = run(w == 3 || w == 4 ? pad : pluck, k, m, true, folder, nm);
        std::printf("%-11s rms %.4f diff %.4f clipped %5d tail %s\n", nm, x.rms, x.diff, x.clipped, x.tail_silent ? "ends" : "RINGS ON");
        if (x.diff < 0.002) { std::printf("  hardly changes the sound\n"); ++bad; }
        if (x.clipped > 200) { std::printf("  clips\n"); ++bad; }
        if (!x.tail_silent) { std::printf("  the tail does not end\n"); ++bad; }
        if (x.rms > 0.5) { std::printf("  runs away\n"); ++bad; }
    }
    {   // WIDTH (14 Dec 2026): 0 mono, 100 a wider side than 50, on a stereo input through the chorus and reverb
        double sd[3] = {0, 0, 0};
        for (int wi = 0; wi < 3; ++wi) {
            static dfx::State st; dfx::reset(st);
            int k[4] = {0, 60, 0, 40}, m[dfx::MCount] = {50, 30, 40, 50, 4, -1, wi * 50, 50, 50};
            unsigned rng = 5;
            for (int b = 0; b < 400; ++b) {
                int L[64], R[64];
                for (int i = 0; i < 64; ++i) { rng = rng * 1664525u + 1013904223u; L[i] = ((int)(rng & 0x3fffffu) - 0x200000) << 7; R[i] = L[i] / 2; }
                dfx::process(st, L, R, 64, k, m, true, b == 0, 120u << 18);
                for (int i = 0; i < 64; ++i) sd[wi] += std::fabs((double)L[i] - (double)R[i]);
            }
        }
        std::printf("width: side %.3g at 0, %.3g at 50, %.3g at 100\n", sd[0], sd[1], sd[2]);
        if (sd[0] != 0 || !(sd[2] > sd[1] * 1.3)) { std::printf("  width does not narrow to mono or widen\n"); ++bad; }
    }
    {   // MORPH (14 Dec 2026): the middle as the knobs say, dry at the left end, a pad's room full at the right, a bass's
        // reverb left alone at the right; every value stays in range along the turn
        const int k0[4] = {30, 40, 25, 35}, m0[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 50, 50};
        for (unsigned path = 0; path < (unsigned)dfx::PATHS; ++path)
            for (int mo = 0; mo <= 100; ++mo) {
                int k[4], m[dfx::MCount];
                for (int i = 0; i < 4; ++i) k[i] = k0[i];
                for (int i = 0; i < dfx::MCount; ++i) m[i] = m0[i];
                m[dfx::MMorph] = mo;
                dfx::morphed(k, m, path);
                for (int i = 0; i < 4; ++i) if (k[i] < 0 || k[i] > 100) { std::printf("  morph path %u at %d: knob %d = %d\n", path, mo, i, k[i]); ++bad; }
                if (m[dfx::MRepeats] < 0 || m[dfx::MRepeats] > 100 || m[dfx::MSize] < 0 || m[dfx::MSize] > 100) { std::printf("  morph path %u at %d: repeats/size out\n", path, mo); ++bad; }
                if (mo == 50 && (k[0] != 30 || k[3] != 35 || m[dfx::MSize] != 50)) { std::printf("  morph moves the middle\n"); ++bad; }
                if (mo == 0 && (k[0] | k[1] | k[2] | k[3])) { std::printf("  morph's left end is not dry\n"); ++bad; }
                if (mo == 100 && path == 4 && k[3] != 100) { std::printf("  a pad's room is not full at the right (%d)\n", k[3]); ++bad; }
                if (mo == 100 && path == 0 && k[3] != 35) { std::printf("  a bass's reverb moved (%d)\n", k[3]); ++bad; }
            }
        int k[4] = {30, 40, 25, 35}, m[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 100, 50};
        dfx::morphed(k, m, 4);
        std::printf("morph: a pad at the right end: drive %d chorus %d delay %d reverb %d repeats %d size %d\n", k[0], k[1], k[2], k[3], m[dfx::MRepeats], m[dfx::MSize]);
    }
    {   // TONE (14 Dec 2026): 50 leaves the train as it was; right brighter, left darker (the first difference's energy
        // over the signal's), on noise through chorus and reverb
        double br[3];
        for (int ti = 0; ti < 3; ++ti) {
            static dfx::State st; dfx::reset(st);
            int k[4] = {0, 40, 0, 30}, m[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 50, ti * 50};
            unsigned rng = 9; double e = 0, h = 0; int last = 0, lpn = 0;   // darkened noise, so the measure has room both ways
            for (int b = 0; b < 300; ++b) {
                int L[64], R[64];
                for (int i = 0; i < 64; ++i) { rng = rng * 1664525u + 1013904223u; lpn += (((int)(rng & 0x3fffffu) - 0x200000) - lpn) / 8; L[i] = lpn << 7; R[i] = L[i]; }
                dfx::process(st, L, R, 64, k, m, true, b == 0, 120u << 18);
                for (int i = 0; i < 64; ++i) { const int x = L[i] >> 16; e += (double)x * x; h += (double)(x - last) * (x - last); last = x; }
            }
            br[ti] = 10 * std::log10(h / e);
        }
        std::printf("tone: brightness %.2f dB at 0, %.2f at 50, %.2f at 100\n", br[0], br[1], br[2]);
        if (!(br[2] > br[1] + 2 && br[0] < br[1] - 1.5)) { std::printf("  tone does not tilt\n"); ++bad; }
    }
    std::printf(bad ? "%d problem(s)\n" : "all good\n", bad);
    return bad ? 1 : 0;
}
