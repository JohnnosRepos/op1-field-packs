// Writes duo_list.h: the sounds of dragonfly duo (duo.h), the lean two-layer engine for Anchor Arp, and its filter's table.
// A preset is a duo sound when the lean voice plays everything it uses (analog with up to three oscillators, three
// saws, hard sync, or one FM pair; no wavetable, ring, layer, fold, warmth, band- or high-pass, or pump) and it is made
// for arps: the anchor arp genre first, then the arps, plucks, basses and bells, each in the presets' own order.
// The lean voice leaves out what it cannot play cheaply: five saws play as three, wide saws in the middle, the second
// LFO and the analog drift not at all.
//   c++ -std=gnu++11 -O2 -o /tmp/gen_duo tools/gen_duo.cpp && /tmp/gen_duo > duo_list.h
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstring>
#include <map>
#include <string>
#include "../synth.h"
using namespace df;

// the "both" sounds, by preset name (resolved below): lean-playable, short or held, with body low and edge high
static const char* const kBothNames[] = {"night drive", "chip square", "sh saw lead", "sh pwm lead", "supersaw", "home computer", "hollow fifth",
                                         "jove eight sync", "cs keys", "six keys", "house chord",
                                         "one o one", "sh seq", "jove pluck", "six chord", "string pluck",
                                         // (19 Dec 2026, John) the new ones, made for it (tools/gen_presets.py DUO_NEW): after, so saved sounds keep their numbers
                                         "glass marimba", "acid pluck", "choir mist", "brass sync", "hollow pipe", "tape keys",
                                         "sub sparkle", "chip grit", "detune stab", "bell bass"};
struct Both { unsigned preset; };
static Both kBoth[sizeof kBothNames / sizeof *kBothNames];
static unsigned kNightDrive;

static bool lean_plays(const Preset& p) {
    const bool mode = p.mode == MAnalog || p.mode == MSuper || p.mode == MSync || (p.mode == MFm && !p.mix3);
    return mode && !p.lmix && !p.fold && !p.warm && !p.fmode && !p.pump;
}

int main() {
    for (size_t b = 0; b < sizeof kBothNames / sizeof *kBothNames; ++b) {
        kBoth[b].preset = (unsigned)kPresetCount;
        for (unsigned i = 0; i < (unsigned)kPresetCount; ++i) if (!strcmp(kPresets[i].name, kBothNames[b])) kBoth[b].preset = i;
        if (kBoth[b].preset >= (unsigned)kPresetCount || kAlias[kBoth[b].preset] != kBoth[b].preset || !lean_plays(kPresets[kBoth[b].preset])) {
            fprintf(stderr, "both sound %s: not a lean sound\n", kBothNames[b]); return 1;
        }
    }
    kNightDrive = kBoth[0].preset;
    std::vector<unsigned> list;
    // (18 Dec 2026, John: different sounds for bass and melody) the basses first (Anchor Arp's own genre's first), then
    // the rest for the melody: the genre's other sounds, the arps, plucks and bells, each in the presets' own order. Last, the
    // linked sounds (the "both" sounds): not on either knob's list, but a list of their own, reached by a click on either knob
    // (that click gives both parts the sound clicked, and a turn then walks these).
    const unsigned stages = 6;
    unsigned bass = 0, night = 0;
    for (unsigned o = 0; o < stages; ++o) {
        for (unsigned i = 0; i < (unsigned)kPresetCount; ++i) {
            if (kAlias[i] != i || !lean_plays(kPresets[i])) continue;
            bool linked = false;
            for (size_t b = 0; b < sizeof kBoth / sizeof *kBoth; ++b) if (kBoth[b].preset == i) linked = true;
            if (linked) continue;
            const bool arp = kGenreOf[i] == (u8)kArpGenre, bs = kPresets[i].cat == (u8)CBass;
            const unsigned c = kPresets[i].cat;
            const bool take = o == 0 ? arp && bs : o == 1 ? !arp && bs : o == 2 ? arp && !bs
                            : o == 3 ? !arp && !bs && c == (unsigned)CArp : o == 4 ? !arp && !bs && c == (unsigned)CPluck
                            : !arp && !bs && c == (unsigned)CBell;
            if (take) list.push_back(i);
        }
        if (o == 1) bass = (unsigned)list.size();
    }
    night = (unsigned)list.size();
    for (size_t b = 0; b < sizeof kBoth / sizeof *kBoth; ++b) list.push_back(kBoth[b].preset);
    printf("// Written by tools/gen_duo.cpp; do not edit by hand.\n#pragma once\n");
    printf("enum { kDuoCount = %u, kDuoBass = %u, kDuoLinked = %u, kDuoNight = %u };   // the basses first (kDuoBass), then the melodies, then the linked sounds, kDuoLinked of them from kDuoNight, night drive\n", (unsigned)list.size(), bass, (unsigned)(sizeof kBoth / sizeof *kBoth), night);
    printf("// each duo sound's preset (presets.h)\nconst unsigned short kDuoPreset[kDuoCount] = {");
    for (size_t k = 0; k < list.size(); ++k) printf("%s%u", k ? ", " : "", list[k]);
    printf("};\n// their names, for the pages (Dragonfly's and, over duolink.h, Anchor Arp's)\nconst char kDuoNames[kDuoCount][16] = {");
    for (size_t k = 0; k < list.size(); ++k) printf("%s\"%s\"", k % 6 ? ", " : k ? ",\n    " : "\n    ", kPresets[list[k]].name);
    printf("};\n");
    // each sound's level trim (64: none), from tests/duo_test.cpp's measure against Dragonfly's own render, kept in
    // tools/duo_trims.txt as lines "<preset name>\t<trim>"
    std::map<std::string, int> trims;
    if (FILE* t = fopen("tools/duo_trims.txt", "r")) {
        char line[128];
        while (fgets(line, sizeof line, t)) {
            char* tab = strchr(line, '\t');
            if (!tab) continue;
            *tab = 0; trims[line] = atoi(tab + 1);
        }
        fclose(t);
    }
    printf("// each duo sound's level trim, 64ths (64: as Dragonfly plays it), measured by tests/duo_test.cpp\nconst unsigned char kDuoTrim[kDuoCount] = {");
    for (size_t k = 0; k < list.size(); ++k) {
        const std::map<std::string, int>::const_iterator it = trims.find(kPresets[list[k]].name);
        printf("%s%d", k ? ", " : "", it == trims.end() ? 64 : it->second);
    }
    printf("};\n");
    // The filter's word for each semitone (MIDI numbers 0..143) at 44.1 kHz: tan(pi f / 44100), Q12, held below 0.45 of
    // the rate (about 19.8 kHz), where the tangent runs away.
    printf("// tan(pi f / 44100) for each MIDI note's frequency f (held at 0.45 of the rate), Q12\nconst unsigned short kDuoG[144] = {");
    for (int n = 0; n < 144; ++n) {
        double f = 440.0 * std::pow(2.0, (n - 69) / 12.0);
        if (f > 0.45 * 44100.0) f = 0.45 * 44100.0;
        const long g = std::lround(std::tan(M_PI * f / 44100.0) * 4096.0);
        printf("%s%ld", n == 0 ? "\n    " : n % 16 ? ", " : ",\n    ", g < 1 ? 1L : g);
    }
    printf("};\n");
}
