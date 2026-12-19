// The link between dragonfly duo and Anchor Arp (two packs for open-field on the OP-1 Field). Both packs keep this file.
//
// Dragonfly (from the build with dragonfly duo) exports one of these under the name `dragonfly_duo_link`: the duo's
// sounds by name, and for each synth sound that plays dragonfly duo its ANCHOR and MOVE, written by Dragonfly's frame
// function every frame. Anchor Arp imports the name weakly (the address is then 0 without Dragonfly) and asks for
// sounds through its own link (aalink.h: duo_asks, duo_sound, duo_anchor, duo_move); Dragonfly sets the knobs, so the
// choice is the sound's own: kept when the sound is saved, shown on Dragonfly's page.
// Every field is a single word written by one side only (Dragonfly); a reader treats what it reads as a hint.
#pragma once

enum { DUO_LINK_VERSION = 1, DUO_LINK_SOUNDS = 8, DUO_NAME_BYTES = 16, DUO_LINK_BYTES_OLD = 84, DUO_LINK_BYTES = 88 };

struct DuoLink {
    unsigned bytes, version;
    unsigned count;                         // the duo's sounds, 0 .. count - 1
    const char* names;                      // their names, DUO_NAME_BYTES each (ended by a zero byte)
    volatile unsigned riding;               // bit n: synth sound n (0..7) plays dragonfly duo
    volatile int anchor[DUO_LINK_SOUNDS];   // each such sound's ANCHOR, and its MOVE (-1: not riding)
    volatile int move[DUO_LINK_SOUNDS];
    unsigned bass;                          // (from 88 bytes) the first `bass` sounds are BASS's; the others MELODY's (0: no split)
};
static_assert(sizeof(DuoLink) == 88, "the link's form is fixed: add fields only at its end and grow `bytes`");
