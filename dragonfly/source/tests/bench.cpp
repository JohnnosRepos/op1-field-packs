// The preset benchmark (14 Dec 2026, John: "measure them up against what are considered great and useful sounds").
// Every preset plays one held note (C4, basses C3 so their octave-down sounds C2) at velocity 100 for 1.5 s, then lets
// go and rings out to 4 s, dry and through its own dragonfly fx; and a short note at velocities 40 and 127.
// One line a preset of measures (tools/bench.py reads it, scores each preset against what its kind and its namesake
// should measure, and finds near twins). A second file (argv[1], optional) gets each preset's fingerprint: its
// spectrum in 24 bands at three moments and its loudness contour, for the twin search.
//   c++ -std=gnu++11 -O2 -o /tmp/bench tests/bench.cpp && /tmp/bench /tmp/bench_fp.txt > /tmp/bench.txt
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
#include "../synth.h"
#include "../fx.h"
using namespace df;

static const double FS = 44100.0;   // the voice renders at 88.2 kHz; every second sample is kept (as dragonfly fx does)
static dfx::State fxs;

struct Take { std::vector<double> l, r; };

static Take play(u32 p, int note, int vel, double hold, double total, bool fx) {
    Voice v; std::memset(&v, 0, sizeof v);
    i32 vals[PCount] = {(i32)p, 50, 50, 50, 50, 50, 50, 50};
    const int blocks = (int)(total * 88200.0 / FRAMES), up = (int)(hold * 88200.0 / FRAMES);
    std::vector<i32> L, R;
    for (int b = 0; b < blocks; ++b) {
        u32 ev = b == 0 ? (u32)(EvFresh | EvBegins) : 0u;
        if (b == up) ev |= (u32)EvEnds;
        i32 o[2 * FRAMES];
        render(v, vals, kNoteStep[note], (u32)vel << 24, ev, 60211200u, 0, 0, 0, 0, o);
        for (int k = 0; k < FRAMES; k += 2) { L.push_back(o[2 * k]); R.push_back(o[2 * k + 1]); }
    }
    if (fx) {
        const FxSet& f = kFx[p];
        int kn[4] = {f.drive, f.chorus, f.delay, f.reverb};
        int m[dfx::MCount] = {f.tone, f.speed, f.repeats, f.size, f.time, -1, 50, 50, 50};
        dfx::reset(fxs);
        for (size_t at = 0; at + 64 <= L.size(); at += 64) dfx::process(fxs, &L[at], &R[at], 64, kn, m, true, at == 0, 120u << 18, chorus_full(p));
    }
    Take t;
    for (size_t i = 0; i < L.size(); ++i) { t.l.push_back(L[i] / 2147483648.0); t.r.push_back(R[i] / 2147483648.0); }
    return t;
}

static void fft(std::vector<std::complex<double>>& a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2 * M_PI / len; const std::complex<double> wl(cos(ang), sin(ang));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) {
            auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } }
    }
}

// Power spectrum of the mid signal, 4096 points (93 ms) centred at t seconds.
static std::vector<double> spec(const Take& t, double at) {
    const int N = 4096; std::vector<std::complex<double>> a(N);
    int c = (int)(at * FS) - N / 2; if (c < 0) c = 0;
    for (int i = 0; i < N; ++i) { const size_t k = c + i; const double x = k < t.l.size() ? (t.l[k] + t.r[k]) / 2 : 0;
        a[i] = x * (0.5 - 0.5 * cos(2 * M_PI * i / (N - 1))); }
    fft(a); std::vector<double> p(N / 2); for (int i = 0; i < N / 2; ++i) p[i] = std::norm(a[i]); return p;
}

struct SpecM { double cen, inh, fund, hf, tot; };   // centroid in harmonics (amplitude-weighted, nearer what the ear calls bright), share off the harmonics, share in the fundamental, share above 4 kHz
static SpecM measure(const std::vector<double>& p, double f0) {
    const double bin = FS / 4096; double tot = 0, at = 0, cw = 0, off = 0, fund = 0, hf = 0;
    const double floor_ = *std::max_element(p.begin(), p.end()) * 1e-5;   // the centroid counts what is within 50 dB of the loudest
    for (size_t i = 2; i < p.size(); ++i) {
        const double f = i * bin; if (f < 25) continue;
        const double a = p[i] > floor_ ? sqrt(p[i]) : 0; tot += p[i]; at += a; cw += a * f;
        const double h = f / f0, near = std::fabs(h - std::round(h));
        if (h > 0.6 && near > 0.12) off += p[i];
        if (h > 0.6 && h < 1.4) fund += p[i];
        if (f > 4000) hf += p[i];
    }
    SpecM m; m.tot = tot; if (tot <= 1e-20) { m.cen = 0; m.inh = 0; m.fund = 0; m.hf = 0; return m; }
    m.cen = cw / at / f0; m.inh = off / tot; m.fund = fund / tot; m.hf = hf / tot; return m;
}

// 24 bands from f0/2 up by half octaves (to f0 x 2^11.5): the fingerprint's spectrum, in dB against the loudest band.
static std::vector<double> bands(const std::vector<double>& p, double f0) {
    const double bin = FS / 4096; std::vector<double> b(24, 1e-20);
    for (size_t i = 1; i < p.size(); ++i) { const double f = i * bin, o = log2(f / (f0 / 2)) * 2; if (o < 0 || o >= 24) continue; b[(int)o] += p[i]; }
    double mx = *std::max_element(b.begin(), b.end());
    for (auto& x : b) x = std::max(-60.0, 10 * log10(x / mx));
    return b;
}

// Mid and side power spectra, 4096 points centred at t seconds (the Analog Lab measures, 14 Dec).
static void specms(const Take& t, double at, std::vector<double>& pm, std::vector<double>& ps) {
    const int N = 4096; std::vector<std::complex<double>> a(N), b(N);
    int c = (int)(at * FS) - N / 2; if (c < 0) c = 0;
    for (int i = 0; i < N; ++i) { const size_t k = c + i; const double w = 0.5 - 0.5 * cos(2 * M_PI * i / (N - 1));
        const double l = k < t.l.size() ? t.l[k] : 0, r = k < t.r.size() ? t.r[k] : 0; a[i] = (l + r) / 2 * w; b[i] = (l - r) / 2 * w; }
    fft(a); fft(b); pm.assign(N / 2, 0); ps.assign(N / 2, 0);
    for (int i = 0; i < N / 2; ++i) { pm[i] = std::norm(a[i]); ps[i] = std::norm(b[i]); }
}

static std::vector<double> envdb(const Take& t, double win) {   // rms in dB, windows of win seconds
    const int n = (int)(win * FS); std::vector<double> e;
    for (size_t i = 0; i + n <= t.l.size(); i += n) { double s = 0; for (int k = 0; k < n; ++k) { const double x = t.l[i + k], y = t.r[i + k]; s += (x * x + y * y) / 2; }
        e.push_back(10 * log10(s / n + 1e-14)); }
    return e;
}

int main(int argc, char** argv) {
    FILE* fp = argc > 1 ? fopen(argv[1], "w") : 0;
    printf("name\tcat\tf0\tatk\td10\td20\tsus\trel\twrel\tcen0\tcen1\tcen2\tinh0\tinh1\tfund1\thf0\tmotion\twidth\twet\tvdb\tvcen\tpeak\tal14\tal4k\twlo\twhi\twdb\ttail\tbmove\n");
    for (u32 p = 0; p < (u32)kPresetCount; ++p) {
        const Preset& P = kPresets[p];
        const int note = P.cat == CBass ? 48 : 60;
        const double f0 = 440.0 * pow(2.0, (note + 12 * P.oct - 69) / 12.0);
        const double hold = 1.5, total = 6.0;
        Take dry = play(p, note, 100, hold, total, false), wet = play(p, note, 100, hold, total, true);
        // the level contour, 5 ms windows
        std::vector<double> e = envdb(dry, 0.005);
        const int up = (int)(hold / 0.005);
        int ipk = (int)(std::max_element(e.begin(), e.begin() + up) - e.begin()); const double pk = e[ipk];
        int ia = 0; while (ia < ipk && e[ia] < pk - 6) ++ia;   // (6 dB: a beating unison swings about 3)
        auto fall = [&](double db) { for (int i = ipk; i < up; ++i) if (e[i] < pk - db) return (i - ipk) * 0.005; return hold - ipk * 0.005; };
        const double d10 = fall(10), d20 = fall(20);
        double sus = e[(int)(1.4 / 0.005)] - pk;
        auto ring = [&](const std::vector<double>& ee, double ref) { int i = up; int last = up; for (; i < (int)ee.size(); ++i) if (ee[i] > ref - 40) last = i; return (last - up) * 0.005; };
        const double rel = ring(e, pk);
        // the fx's tail: how long the wet sound stays within 40 dB of its peak after the dry one has gone (40 dB down,
        // or the key-up if it still sounds then)
        std::vector<double> ew = envdb(wet, 0.005);
        int dend = up; for (int i = ipk; i < up; ++i) if (e[i] < pk - 40) { dend = i; break; }
        const double wpk = *std::max_element(ew.begin(), ew.begin() + up);
        int wl = dend; for (int i = dend; i < (int)ew.size(); ++i) if (ew[i] > wpk - 40) wl = i;
        const double wrel = (wl - dend) * 0.005;
        // spectrum: at the strike (30 ms after the level's peak, or 30 ms), at 0.3 s and at 1.2 s
        const double t0 = std::max(0.03, ipk * 0.005 + 0.02);
        auto s0 = spec(dry, t0), s1 = spec(dry, 0.3), s2 = spec(dry, 1.2);
        SpecM m0 = measure(s0, f0), m1 = measure(s1, f0), m2 = measure(s2, f0);
        if (m1.tot < m0.tot * 1e-3) m1.cen = m1.inh = m1.fund = 0;   // rung out (30 dB down): no colour to speak of
        if (m2.tot < m0.tot * 1e-5) m2.cen = 0;
        // motion: how much the spectrum's shape changes from one 93 ms frame to the next, 0.35..1.4 s (dB, mean over bands)
        // (while it still sounds: from the strike to 30 dB down, if that comes before 1.4 s; a zap moves early)
        double tend = 1.4; for (int i = ipk; i < up; ++i) if (e[i] < pk - 30) { tend = i * 0.005; break; }
        const double tbeg = tend < 0.6 ? std::max(0.05, ipk * 0.005) : 0.35;
        double motion = 0; int nm = 0; std::vector<double> prev;
        for (double t = tbeg; t < tend; t += 0.0465) { auto b = bands(spec(dry, t), f0); if (!prev.empty()) { double d = 0; for (int i = 0; i < 24; ++i) d += std::fabs(b[i] - prev[i]); motion += d / 24; ++nm; } prev = b; }
        motion /= nm ? nm : 1;
        // width: side against mid while held, wet; wet: how much louder the fx's sound is than the dry one while held
        double sm = 0, ss = 0, ed = 0, ewt = 0;
        for (size_t i = 0; i < (size_t)(hold * FS); ++i) { const double m = (wet.l[i] + wet.r[i]) / 2, s = (wet.l[i] - wet.r[i]) / 2; sm += m * m; ss += s * s;
            const double dm = (dry.l[i] + dry.r[i]) / 2; ed += dm * dm; ewt += (wet.l[i] - dry.l[i]) * (wet.l[i] - dry.l[i]); }
        const double width = sqrt(ss / (sm + 1e-20)), wetr = sqrt(ewt / (ed + 1e-20));
        // touch: a soft and a hard note, 0.3 s
        Take soft = play(p, note, 40, 0.3, 0.3, false), hard = play(p, note, 127, 0.3, 0.3, false);
        auto es = envdb(soft, 0.25), eh = envdb(hard, 0.25);
        const double vdb = eh[0] - es[0];
        SpecM ms = measure(spec(soft, 0.05), f0), mh = measure(spec(hard, 0.05), f0);
        const double vcen = mh.cen / (ms.cen > 1e-9 ? ms.cen : 1e-9);
        double peak = 0; for (size_t i = 0; i < wet.l.size(); ++i) peak = std::max(peak, std::max(std::fabs(wet.l[i]), std::fabs(wet.r[i])));
        // ---- the Analog Lab measures (14 Dec; /mnt/project-files/analog-lab/analog-lab-sound-analysis.md), all with fx:
        // al14/al4k energy 1-4 kHz / above 4 kHz against the whole (dB, while sounding); wlo/whi/wdb side against mid
        // under 250 Hz / over 2 kHz / overall (dB); tail seconds from the last loud moment (20 dB down, or key-up) to
        // 50 dB down; bmove the brightness's spread over the note, octaves (10th to 90th percentile)
        double e14 = 0, e4k = 0, eall = 0, mlo = 0, slo = 0, mhi = 0, shi = 0, mall = 0, sall = 0; std::vector<double> lc;
        double tsnd;
        std::vector<double> e2 = envdb(wet, 0.02);   // 20 ms: smooth even at C1
        const int up2 = (int)(hold / 0.02);
        int iwp = (int)(std::max_element(e2.begin(), e2.begin() + up2) - e2.begin()); const double wp2 = e2[iwp];
        int iloud = up2; for (int i = iwp; i < up2; ++i) if (e2[i] < wp2 - 20) { iloud = i; break; }
        int i50 = (int)e2.size() - 1; for (int i = iloud; i < (int)e2.size(); ++i) if (e2[i] < wp2 - 50) { i50 = i; break; }
        const double tail = (i50 - iloud) * 0.02;
        tsnd = std::min(hold, std::max(0.1, iloud * 0.02));
        int isnd30 = (int)e2.size() - 1; for (int i = iwp; i < (int)e2.size(); ++i) if (e2[i] < wp2 - 30) { isnd30 = i; break; }
        const double tmove = std::max(0.15, isnd30 * 0.02);
        for (double t = 0.05; t < tmove; t += 0.0465) {
            std::vector<double> pm, ps; specms(wet, t, pm, ps); const double bin = FS / 4096;
            double c = 0, w = 0;
            for (size_t i = 1; i < pm.size(); ++i) { const double f = i * bin, pw = pm[i] + ps[i]; c += pw * f; w += pw;
                if (t < tsnd) { eall += pw; if (f >= 1000 && f < 4000) e14 += pw; if (f >= 4000) e4k += pw;
                    mall += pm[i]; sall += ps[i]; if (f < 250) { mlo += pm[i]; slo += ps[i]; } if (f >= 2000) { mhi += pm[i]; shi += ps[i]; } } }
            if (w > 0) lc.push_back(log2(c / w));
        }
        std::sort(lc.begin(), lc.end());
        const double bmove = lc.size() > 3 ? lc[lc.size() * 9 / 10] - lc[lc.size() / 10] : 0;
        auto db = [](double a, double b) { return 10 * log10((a + 1e-20) / (b + 1e-20)); };
        const double al14 = db(e14, eall), al4k = db(e4k, eall), wlo = db(slo, mlo), whi = db(shi, mhi), wdb = db(sall, mall);
        printf("%s\t%d\t%.1f\t%.3f\t%.3f\t%.3f\t%.1f\t%.3f\t%.3f\t%.2f\t%.2f\t%.2f\t%.3f\t%.3f\t%.3f\t%.3f\t%.2f\t%.3f\t%.3f\t%.1f\t%.2f\t%.3f\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%.2f\t%.2f\n",
               P.name, (int)P.cat, f0, ia * 0.005, d10, d20, sus, rel, wrel, m0.cen, m1.cen, m2.cen, m0.inh, m1.inh, m1.fund, m0.hf,
               motion, width, wetr, vdb, vcen, peak, al14, al4k, wlo, whi, wdb, tail, bmove);
        if (fp) {
            fprintf(fp, "%s", P.name);
            for (double t : {t0, 0.3, 1.2}) { auto b = bands(t == t0 ? s0 : t == 0.3 ? s1 : s2, f0); for (double x : b) fprintf(fp, "\t%.1f", x); }
            std::vector<double> ce = envdb(dry, 0.05);   // the contour, 50 ms steps to 2 s, dB against its peak
            const double cm = *std::max_element(ce.begin(), ce.end());
            for (int i = 0; i < 40; ++i) fprintf(fp, "\t%.1f", std::max(-60.0, ce[i] - cm));
            fprintf(fp, "\n");
        }
    }
    if (fp) fclose(fp);
}
