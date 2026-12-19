// dragonfly duo's MORPH (19 Dec 2026, John: "build it with morph controls working. adjust presets if needed to use this
// knob properly"): every duo sound plays an Anchor Arp-like pattern through the lean voice at MORPH 0, 25, 50, 75 and
// 100. For each end it says how far the sound moved from the middle (brightness: the first difference's share of the
// level; length: the share of each note's energy after its first quarter; loudness), and fails a sound that does not
// move (flat), that clips, or that jumps in loudness.
//   c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/duo_morph tests/duo_morph_test.cpp && /tmp/duo_morph [-v]
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define DUO_MORPH_CONST
#include "../duo.h"
using namespace df;

enum { VOICES = 4, NOTES = 16, NOTE_BLOCKS = 86 };   // sixteenths at 120 bpm: 86 blocks of 128 frames at 88.2 kHz
static const int PATTERN[8] = {48, 60, 67, 72, 48, 63, 67, 75};

struct Take { double db, bright, sus, peak; };

static bool g_full;   // DF_FULL: Dragonfly's own render of the same preset, to compare
static Take play(u32 k, i32 morph) {
    std::vector<DuoVoice> dv(VOICES);
    std::memset(&dv[0], 0, sizeof(DuoVoice) * VOICES);
    std::vector<Voice> fv(VOICES); std::memset(&fv[0], 0, sizeof(Voice) * VOICES);
    const i32 fvals[PCount] = {(i32)kDuoPreset[k], 50, 50, morph, 50, 50, 50, 50};
    duo_shapes[0].valid = duo_shapes[1].valid = 0;
    const i32 dvals[DCount] = {0, 0, 50, 50, 50, 50, 50, 50};
    u32 step[VOICES] = {0}, begun[VOICES] = {0};
    double sum = 0, dsum = 0, peak = 0, head = 0, tail = 0; long n = 0; i32 prev = 0;
    i32 o[2 * FRAMES], mix[2 * FRAMES];
    for (int b = 0; b < NOTES * NOTE_BLOCKS + 200; ++b) {
        std::memset(mix, 0, sizeof mix);
        for (u32 vi = 0; vi < (u32)VOICES; ++vi) {
            u32 ev = b == 0 ? (u32)EvFresh : 0u, role = 0;
            const int note = b / NOTE_BLOCKS, at = b % NOTE_BLOCKS;
            if (note < NOTES && (u32)(note % VOICES) == vi && at == 0) {
                ev |= (u32)EvBegins; begun[vi] = 1;
                const int pi = note & 7;
                step[vi] = kNoteStep[PATTERN[pi]];
                role = (u32)RLinked | (pi == 0 || pi == 4 ? 0u : (u32)RMove);
            }
            if (note < NOTES + VOICES && (u32)((note - 1 + VOICES) % VOICES) == vi && at == NOTE_BLOCKS / 2 && begun[vi]) ev |= (u32)EvEnds;
            if (g_full) render(fv[vi], fvals, step[vi] ? step[vi] : kNoteStep[60], 100u << 24, ev, 60211200u, role, 0, vi, 0, o);
            else duo_render(dv[vi], dvals, step[vi] ? step[vi] : kNoteStep[60], 100u << 24, ev, 60211200u, role, 0, vi, 0, o, false, (i32)k, morph);
            for (u32 j = 0; j < 2u * (u32)FRAMES; ++j) mix[j] = sat_add(mix[j], o[j]);
        }
        const int at = b % NOTE_BLOCKS;
        for (u32 j = 0; j < (u32)FRAMES; ++j) {
            const i32 x = mix[2u * j];
            const double y = x / 2147483648.0, d = ((x >> 1) - (prev >> 1)) / 1073741824.0;
            sum += y * y; dsum += d * d;
            if (b < NOTES * NOTE_BLOCKS) { if (at < NOTE_BLOCKS / 4) head += y * y; else tail += y * y; }
            if (std::fabs(y) > peak) peak = std::fabs(y);
            prev = x; ++n;
        }
    }
    Take t;
    t.db = 10 * std::log10(sum / n + 1e-15);
    t.bright = 10 * std::log10((dsum + 1e-15) / (sum + 1e-15));
    t.sus = 10 * std::log10((tail + 1e-15) / (head + 1e-15));
    t.peak = peak;
    return t;
}

static double move_of(const Take& e, const Take& m) { return std::sqrt((e.bright - m.bright) * (e.bright - m.bright) + (e.sus - m.sus) * (e.sus - m.sus)); }
// DF_DUO_MORPH=1: works out each sound's own axis (the least of 0, 4 .. 16 that moves both ends 1.5 or more) and its end
// trims (each end's loudness to the middle's), and writes duo_morph.h
static void tune() {
    static const signed char AX[15] = {0, 4, 6, 8, 10, 12, 14, 16, -4, -6, -8, -10, -12, -14, -16};   // (less than 0: the other way round)
    for (u32 k = 0; k < (u32)kDuoCount; ++k) {
        kDuoMorphLv[k][0] = kDuoMorphLv[k][1] = 64;
        const Take m = play(k, 50);
        double best = -1; signed char pick = 0;
        for (u32 i = 0; i < 15u; ++i) {
            kDuoMorphX[k] = AX[i];
            const Take l = play(k, 0), r = play(k, 100);
            const double least = std::min(move_of(l, m), move_of(r, m));
            if (least >= 1.5) { pick = AX[i]; best = least; break; }
            if (least > best + 0.2) { best = least; pick = AX[i]; }   // (else the one that moves the least end most)
        }
        kDuoMorphX[k] = pick;
        for (int pass = 0; pass < 3; ++pass) {
            const Take l = play(k, 0), r = play(k, 100);
            const double tl = kDuoMorphLv[k][0] * std::pow(10.0, (m.db - l.db) / 20), tr = kDuoMorphLv[k][1] * std::pow(10.0, (m.db - r.db) / 20);
            kDuoMorphLv[k][0] = (unsigned char)std::lround(std::min(127.0, std::max(20.0, tl)));
            kDuoMorphLv[k][1] = (unsigned char)std::lround(std::min(127.0, std::max(20.0, tr)));
        }
        for (int pass = 0; pass < 3; ++pass) {   // (19 Dec 2026, v2) then an end that clips comes down under 0.95
            const Take l = play(k, 0), r = play(k, 100);
            if (l.peak > 0.95) kDuoMorphLv[k][0] = (unsigned char)std::max(20L, std::lround(kDuoMorphLv[k][0] * 0.93 / l.peak));
            if (r.peak > 0.95) kDuoMorphLv[k][1] = (unsigned char)std::max(20L, std::lround(kDuoMorphLv[k][1] * 0.93 / r.peak));
        }
        fprintf(stderr, "%-18s axis %2d trims %3d %3d\n", kDuoNames[k], kDuoMorphX[k], kDuoMorphLv[k][0], kDuoMorphLv[k][1]);
    }
    FILE* f = std::fopen("duo_morph.h", "w");
    fprintf(f, "// Written by tests/duo_morph_test.cpp (DF_DUO_MORPH=1); do not edit by hand.\n#pragma once\n#ifndef DUO_MORPH_CONST\n"
               "#define DUO_MORPH_CONST const   // (the test tunes them in place)\n#endif\n"
               "// each duo sound's own MORPH axis, -16..16 (less than 0: darker and longer to the right) (duo.h duo_morph_more), and its level trims at the left and right ends, 64ths\n"
               "DUO_MORPH_CONST signed char kDuoMorphX[kDuoCount] = {");
    for (u32 k = 0; k < (u32)kDuoCount; ++k) fprintf(f, "%s%d", k ? ", " : "", kDuoMorphX[k]);
    fprintf(f, "};\nDUO_MORPH_CONST unsigned char kDuoMorphLv[kDuoCount][2] = {");
    for (u32 k = 0; k < (u32)kDuoCount; ++k) fprintf(f, "%s{%d, %d}", k ? ", " : "", kDuoMorphLv[k][0], kDuoMorphLv[k][1]);
    fprintf(f, "};\n");
    std::fclose(f);
}

int main(int argc, char** argv) {
    if (std::getenv("DF_DUO_MORPH")) tune();
    const bool verbose = argc > 1 && !std::strcmp(argv[1], "-v");
    g_full = std::getenv("DF_FULL") != 0;
    int fails = 0, flat = 0;
    printf("%-18s %6s %6s %6s | %6s %6s %6s | %6s %6s %6s | %s\n", "sound", "L dB", "L br", "L len", "R dB", "R br", "R len", "L move", "R move", "peak", "");
    for (u32 k = 0; k < (u32)kDuoCount; ++k) {
        const Take m = play(k, 50), l = play(k, 0), r = play(k, 100), ql = play(k, 25), qr = play(k, 75);
        const double ml = std::sqrt((l.bright - m.bright) * (l.bright - m.bright) + (l.sus - m.sus) * (l.sus - m.sus));
        const double mr = std::sqrt((r.bright - m.bright) * (r.bright - m.bright) + (r.sus - m.sus) * (r.sus - m.sus));
        const double pk = std::max(std::max(l.peak, r.peak), std::max(ql.peak, qr.peak));
        const char* why = 0;
        if (pk >= 0.999) why = "clips";
        else if (std::fabs(l.db - m.db) > 4.5 || std::fabs(r.db - m.db) > 4.5) why = "loudness jumps";
        else if (ml < 1.0 || mr < 1.0) why = "flat";
        else if (l.db < -45 || r.db < -45) why = "too quiet at an end";
        if (why) { if (!std::strcmp(why, "flat")) ++flat; else ++fails; }
        if (why || verbose)
            printf("%-18s %+6.1f %+6.1f %+6.1f | %+6.1f %+6.1f %+6.1f | %6.1f %6.1f %6.3f | %s\n", kDuoNames[k], l.db - m.db, l.bright - m.bright, l.sus - m.sus,
                   r.db - m.db, r.bright - m.bright, r.sus - m.sus, ml, mr, pk, why ? why : "");
    }
    printf("%d sounds: %d flat, %d failing\n", (int)kDuoCount, flat, fails);
    return fails || flat ? 1 : 0;
}
