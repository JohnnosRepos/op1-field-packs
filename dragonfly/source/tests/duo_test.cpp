// dragonfly duo's host test (15 Dec 2026): every duo sound plays an Anchor Arp-like pattern through the lean voice and
// through Dragonfly's own render; their loudness (and a rough brightness: the first difference's share) compared, no
// clipping, silence before a note, each role taking its own sound, and the host's time for each (x86 or arm, -O2:
// compare the two with each other, not with the Blackfin).
//   c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/duo_test tests/duo_test.cpp && /tmp/duo_test
//   DF_DUO_TRIMS=tools/duo_trims.txt /tmp/duo_test   (writes the level trims gen_duo.cpp reads; then regenerate duo_list.h)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../duo.h"
using namespace df;

enum { VOICES = 4, NOTES = 32, NOTE_BLOCKS = 86 };   // sixteenths at 120 bpm: 86 blocks of 128 frames at 88.2 kHz
static const int PATTERN[8] = {48, 60, 67, 72, 48, 63, 67, 75};   // anchors on the lows, movement above

struct Take { double rms, diff, peak, ns; };

// duo: true for the lean voice (anchor and movement both sound k), false for Dragonfly's render of its preset.
static Take play(u32 k, bool duo, bool timed) {
    std::vector<DuoVoice> dv(VOICES); std::vector<Voice> fv(VOICES);
    std::memset(&dv[0], 0, sizeof(DuoVoice) * VOICES); std::memset(&fv[0], 0, sizeof(Voice) * VOICES);
    const i32 dvals[DCount] = {0, 0, 50, 50, 50, 50, 50, 50};   // (the sound k on both parts: the render is handed it, as a click on a sound knob does)
    const i32 fvals[PCount] = {(i32)kDuoPreset[k], 50, 50, 50, 50, 50, 50, 50};
    u32 step[VOICES] = {0}, begun[VOICES] = {0};
    double sum = 0, dsum = 0, peak = 0, ns = 0; long n = 0; i32 prev = 0;
    i32 o[2 * FRAMES]; i32 mix[2 * FRAMES];
    for (int b = 0; b < NOTES * NOTE_BLOCKS + 300; ++b) {
        std::memset(mix, 0, sizeof mix);
        for (u32 vi = 0; vi < (u32)VOICES; ++vi) {
            u32 ev = b == 0 ? (u32)EvFresh : 0u, role = 0;
            const int note = b / NOTE_BLOCKS, at = b % NOTE_BLOCKS;
            if (note < NOTES && (u32)(note % VOICES) == vi && at == 0) {
                ev |= (u32)EvBegins; begun[vi] = 1;
                const int pi = note & 7;
                step[vi] = kNoteStep[PATTERN[pi]];
                role = (u32)RLinked | (pi == 0 || pi == 4 ? 0u : (u32)RMove) | ((note & 15) == 13 ? (u32)RRatchet : 0u);
            }
            if (note < NOTES + VOICES && (u32)((note - 1 + VOICES) % VOICES) == vi && at == NOTE_BLOCKS / 2 && begun[vi]) ev |= (u32)EvEnds;
            const std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
            if (duo) duo_render(dv[vi], dvals, step[vi] ? step[vi] : kNoteStep[60], 100u << 24, ev, 60211200u, role, 0, vi, 0, o, false, (i32)k);
            else {   // (19 Dec 2026) a linked bass plays without its -2 in the duo: Dragonfly at the same pitch, to compare
                const u32 st = step[vi] ? step[vi] : kNoteStep[60];
                const bool up = k >= (u32)kDuoNight && kPresets[kDuoPreset[k]].oct < 0;
                render(fv[vi], fvals, up ? shift_step(st, -(i32)kPresets[kDuoPreset[k]].oct * (12 * 256)) : st, 100u << 24, ev, 60211200u, role, 0, vi, 0, o);
            }
            if (timed) ns += std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
            for (u32 j = 0; j < 2u * (u32)FRAMES; ++j) mix[j] = sat_add(mix[j], o[j]);
        }
        for (u32 j = 0; j < (u32)FRAMES; ++j) {
            const i32 x = mix[2u * j];
            const double y = x / 2147483648.0;
            sum += y * y; dsum += ((x >> 1) - (prev >> 1)) / 1073741824.0 * (((x >> 1) - (prev >> 1)) / 1073741824.0);
            if (std::fabs(y) > peak) peak = std::fabs(y);
            prev = x; ++n;
        }
    }
    Take t; t.rms = std::sqrt(sum / n); t.diff = std::sqrt(dsum / n); t.peak = peak; t.ns = ns / (NOTES * NOTE_BLOCKS + 300); return t;
}

static int fails = 0;
static void check(bool ok, const char* what, const char* name) { if (!ok) { ++fails; printf("FAIL %s: %s\n", name, what); } }

// The recipe's range for a duo knob (its "high"), read from recipe.json (run from mine/dragonfly). The unit spreads a knob's turn over its
// range (about 106 clicks), so a list of 30 declared 0 to 30 took 4 clicks a sound: both knobs are declared 0 to 105 and the frame
// function holds them to their lists (BASS to its last bass, MELODY to its last melody).
static int recipe_high(const char* knob) {
    FILE* f = std::fopen("recipe.json", "r"); if (!f) return -1;
    char line[512]; bool in_duo = false, on = false; int high = -1;
    char want[64]; std::snprintf(want, sizeof want, "\"name\": \"%s\"", knob);
    while (std::fgets(line, sizeof line, f)) {
        if (std::strstr(line, "\"name\": \"dragonfly duo\"")) in_duo = true;
        else if (in_duo && std::strstr(line, want)) on = true;
        else if (on && std::strstr(line, "\"high\":")) { high = std::atoi(std::strstr(line, ":") + 1); break; }
    }
    std::fclose(f); return high;
}
int main() {
    { const int hb = recipe_high("bass"), hm = recipe_high("melody");
      if (hb >= 0) { check(hb == 105 && (int)kDuoBass < 105, "recipe.json: bass is declared 0 to 105 (one click a sound)", "recipe"); check(hm == 105 && (int)kDuoMelody < 105, "recipe.json: melody is declared 0 to 105 (one click a sound)", "recipe"); }
      else std::printf("(recipe.json not found here: knob ranges not checked)\n"); }
    FILE* trims = getenv("DF_DUO_TRIMS") ? fopen(getenv("DF_DUO_TRIMS"), "w") : 0;
    double tduo = 0, tfull = 0, worst = 0;
    printf("%-18s %8s %8s %7s %7s %6s %6s %5s\n", "sound", "duo ns", "full ns", "dB", "bright", "peak", "trim", "now");
    for (u32 k = 0; k < (u32)kDuoCount; ++k) {
        const char* name = kPresets[kDuoPreset[k]].name;
        play(k, true, false); play(k, false, false);   // warm the caches
        const Take d = play(k, true, true), f = play(k, false, true);
        const double db = 20.0 * std::log10(d.rms / f.rms);
        const double br = 20.0 * std::log10((d.diff / d.rms) / (f.diff / f.rms));
        // the trim that would bring the lean voice to Dragonfly's loudness, from the one it has now
        const int now = kDuoTrim[k], want = (int)std::lround(now * f.rms / d.rms);
        printf("%-18s %8.0f %8.0f %+7.2f %+7.2f %6.3f %6d %5d\n", name, d.ns, f.ns, db, br, d.peak, want, now);
        if (trims) fprintf(trims, "%s\t%d\n", name, want < 16 ? 16 : want > 160 ? 160 : want);
        check(d.rms > 0.003, "audible", name);
        check(d.peak < 0.999, "no clipping", name);
        check(std::fabs(db) < 1.5, "loudness within 1.5 dB of Dragonfly's", name);
        tduo += d.ns; tfull += f.ns;
        if (std::fabs(db) > worst) worst = std::fabs(db);
    }
    if (trims) fclose(trims);
    printf("time: duo %.0f, Dragonfly %.0f a block of four voices (%.0f%%); worst loudness %.2f dB\n",
           tduo / kDuoCount, tfull / kDuoCount, 100.0 * tduo / tfull, worst);

    // silence before a note begins, and after a fresh hand-over
    {
        DuoVoice v; std::memset(&v, 0x5a, sizeof v);
        const i32 vals[DCount] = {0, 1, 50, 50, 50, 50, 50, 50};
        i32 o[2 * FRAMES]; bool quiet = true;
        duo_render(v, vals, kNoteStep[60], 100u << 24, EvFresh, 0, 0, 0, 0, 0, o);
        for (u32 j = 0; j < 2u * (u32)FRAMES; ++j) quiet = quiet && o[j] == 0;
        check(quiet, "silent before a note", "fresh voice");
    }
    // each role its own sound: an anchor note ANCHOR's, a movement note MOVE's, a key not Anchor Arp's by its pitch (middle C and up MOVE's, below ANCHOR's)
    {
        DuoVoice v; std::memset(&v, 0, sizeof v);
        const i32 vals[DCount] = {3, 5, 50, 50, 50, 50, 50, 50};
        i32 o[2 * FRAMES];
        duo_render(v, vals, kNoteStep[48], 100u << 24, EvFresh | EvBegins, 0, (u32)RLinked, 0, 0, 0, o);
        check(v.sound == 3u, "an anchor note plays ANCHOR", "roles");
        duo_render(v, vals, kNoteStep[67], 100u << 24, EvBegins, 0, (u32)(RLinked | RMove), 0, 0, 0, o);
        check(v.sound == (u32)kDuoBass + 5u, "a movement note plays MOVE", "roles");
        {   // one sound for both parts (a click on a sound knob): the anchor and the movement note both play it; the knobs' values do not matter
            duo_render(v, vals, kNoteStep[48], 100u << 24, EvBegins, 0, (u32)RLinked, 0, 0, 0, o, false, (i32)kDuoNight + 2);
            check(v.sound == (u32)kDuoNight + 2u, "one sound: an anchor note plays it", "roles");
            duo_render(v, vals, kNoteStep[67], 100u << 24, EvBegins, 0, (u32)(RLinked | RMove), 0, 0, 0, o, false, (i32)kDuoNight + 2);
            check(v.sound == (u32)kDuoNight + 2u, "one sound: a movement note plays it", "roles");
            u32 ia, im;
            duo_ids(105, 105, &ia, &im); check(ia == (u32)kDuoBass - 1u && im == (u32)kDuoBass + (u32)kDuoMelody - 1u, "knobs past the lists stay on the last sounds", "roles");
            duo_ids(0, 0, &ia, &im); check(ia == 0u && im == (u32)kDuoBass, "knobs at 0: the first bass and the first melody", "roles");
        }
        duo_render(v, vals, kNoteStep[48], 100u << 24, EvBegins, 0, 0, 0, 0, 0, o);
        check(v.sound == 3u, "a key's note below middle C plays ANCHOR", "roles");
        duo_render(v, vals, kNoteStep[60], 100u << 24, EvBegins, 0, 0, 0, 0, 0, o);   // (18 Dec 2026) middle C and up, MOVE's
        check(v.sound == (u32)kDuoBass + 5u, "a key's note from middle C plays MOVE", "roles");
    }
    // the knobs' ends: no clipping, still sounding (brightness, balance, time, accent, split, pan at both ends)
    for (u32 knob = (u32)DBright; knob < (u32)DCount; ++knob)
        for (i32 end = 0; end <= 100; end += 100)
            for (u32 k = 0; k < (u32)kDuoCount; k += 7) {
                DuoVoice v; std::memset(&v, 0, sizeof v);
                i32 vals[DCount] = {(i32)(k % kDuoBass), (i32)((k + 3) % kDuoMelody), 50, 50, 50, 50, 50, 50};
                vals[knob] = end;
                i32 o[2 * FRAMES]; double pk = 0;
                for (int b = 0; b < 400; ++b) {
                    const u32 ev = b == 0 ? (u32)(EvFresh | EvBegins) : b == 200 ? (u32)EvEnds : 0u;
                    duo_render(v, vals, kNoteStep[60], 127u << 24, ev, 60211200u, (u32)(RLinked | RMove | RJump), 16384, 0, 20000, o);
                    for (u32 j = 0; j < 2u * (u32)FRAMES; ++j) { const double y = std::fabs(o[j] / 2147483648.0); if (y > pk) pk = y; }
                }
                check(pk < 0.999, "no clipping at a knob's end", kPresets[kDuoPreset[k]].name);
            }
    {   // the linked list: kDuoLinked sounds from kDuoNight to the end, none on the bass or melody lists, the first night drive
        check((u32)kDuoNight + (u32)kDuoLinked == (u32)kDuoCount, "the linked sounds are the last of the list", "linked");
        {   // (v4) the sounds made to slide are where duo_slide_of() says
        static const struct { unsigned n; const char* name; } kSl[] = {{0, "acid line"}, {2, "ratchet acid"}, {52, "night drive"}, {63, "one o one"}, {69, "acid pluck"}, {74, "sub sparkle"}};
        bool ok = true;
        for (auto& e : kSl) ok = ok && std::strcmp(kDuoNames[e.n], e.name) == 0 && duo_slide_of(e.n) > 0;
        check(ok, "the six sounds made to slide are at their numbers", "slide");
    }
    check(kDuoLinked == 26, "twenty-six linked sounds (19 Dec 2026: ten new, after the first sixteen)", "linked");
        check(!std::strcmp(kDuoNames[kDuoNight], "night drive"), "the first linked sound is night drive", "linked");
        for (u32 k = 0; k < (u32)kDuoNight; ++k)
            for (u32 j = kDuoNight; j < (u32)kDuoCount; ++j) check(kDuoPreset[k] != kDuoPreset[j], "a linked sound is not also on a bass or melody list", kDuoNames[j]);
    }
    printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
