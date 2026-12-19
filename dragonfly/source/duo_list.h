// Written by tools/gen_duo.cpp; do not edit by hand.
#pragma once
enum { kDuoCount = 78, kDuoBass = 18, kDuoLinked = 26, kDuoNight = 52 };   // the basses first (kDuoBass), then the melodies, then the linked sounds, kDuoLinked of them from kDuoNight, night drive
// each duo sound's preset (presets.h)
const unsigned short kDuoPreset[kDuoCount] = {2, 12, 190, 5, 11, 13, 14, 120, 142, 171, 179, 185, 186, 283, 292, 308, 323, 324, 63, 71, 73, 194, 195, 196, 197, 198, 60, 61, 67, 72, 178, 222, 290, 309, 48, 51, 57, 112, 166, 182, 183, 319, 333, 105, 109, 113, 163, 226, 274, 334, 335, 336, 9, 36, 295, 294, 34, 31, 24, 25, 284, 310, 126, 1, 293, 42, 307, 46, 349, 350, 351, 352, 353, 354, 355, 356, 357, 358};
// their names, for the pages (Dragonfly's and, over duolink.h, Anchor Arp's)
const char kDuoNames[kDuoCount][16] = {
    "acid line", "dark minimal", "ratchet acid", "jove sweep", "tempo wobble", "reese drift",
    "pump saw", "finger bass", "dx bass", "jungle reese", "electro buzz", "eskibeat",
    "early wob", "cs bass", "sh pwm bass", "six bass", "upright bass", "slap bass",
    "berlin school", "trance arp", "gate arp", "swamp seq", "octave hop", "fm ratchet",
    "sync stepper", "dragonfly arp", "autobahnish", "equinox arp", "italo arp", "bubble arp",
    "goa arp", "stereo pluck", "ms buzz arp", "six arp", "future pluck", "hyper pluck",
    "silk pluck", "dub chord", "june pluck", "minimal blip", "big room stab", "staccato bows",
    "koto", "music box", "harmonic drift", "gamelan", "jove bells", "prophecy mod",
    "frozen bell", "steel drum", "xylophone", "glockenspiel", "night drive", "chip square",
    "sh saw lead", "sh pwm lead", "supersaw", "home computer", "hollow fifth", "jove eight sync",
    "cs keys", "six keys", "house chord", "one o one", "sh seq", "jove pluck",
    "six chord", "string pluck", "glass marimba", "acid pluck", "choir mist", "brass sync",
    "hollow pipe", "tape keys", "sub sparkle", "chip grit", "detune stab", "bell bass"};
// each duo sound's level trim, 64ths (64: as Dragonfly plays it), measured by tests/duo_test.cpp
const unsigned char kDuoTrim[kDuoCount] = {64, 63, 64, 63, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 62, 64, 64, 63, 62, 66, 64, 63, 63, 64, 64, 65, 65, 61, 64, 64, 64, 70, 64, 64, 64, 65, 68, 64, 62, 64, 65, 64, 64, 64, 64, 64, 63, 62, 64, 64, 64, 65, 64, 64, 63, 60, 68, 64, 66, 64, 63, 64, 64, 64, 63, 66, 64, 65, 64, 65, 66, 64, 66, 64, 64, 65, 65, 64};
// tan(pi f / 44100) for each MIDI note's frequency f (held at 0.45 of the rate), Q12
const unsigned short kDuoG[144] = {
    2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6,
    6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 13, 13, 14,
    15, 16, 17, 18, 19, 20, 21, 23, 24, 25, 27, 29, 30, 32, 34, 36,
    38, 40, 43, 45, 48, 51, 54, 57, 61, 64, 68, 72, 76, 81, 86, 91,
    96, 102, 108, 114, 121, 128, 136, 144, 153, 162, 171, 182, 193, 204, 216, 229,
    243, 257, 272, 289, 306, 324, 344, 364, 386, 409, 433, 459, 487, 516, 547, 580,
    615, 652, 692, 734, 779, 826, 877, 931, 988, 1049, 1115, 1184, 1259, 1339, 1425, 1517,
    1616, 1722, 1838, 1962, 2098, 2246, 2407, 2585, 2781, 2998, 3241, 3515, 3827, 4185, 4601, 5094,
    5688, 6422, 7355, 8590, 10315, 12918, 17344, 25861, 25861, 25861, 25861, 25861, 25861, 25861, 25861, 25861};
