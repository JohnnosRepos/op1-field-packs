// The link between Anchor Arp and Dragonfly (two packs for open-field on the OP-1 Field).
//
// Anchor Arp (from version 9) exports one of these under the name `anchorarp_link`: before it sends a note on, it
// writes the note's pitch and role into the next of eight places and counts it in `head`; every pulse it writes
// where its loop stands. A pack that reads it imports the name weakly, so it runs without Anchor Arp (the address is
// then 0), and reads only words it knows (`bytes` first). Every field is a single word or byte, written by one side
// only (Anchor Arp), so neither side masks anything; a reader may see a place half way through a change and must
// treat what it reads as a hint.
//
// role: bit 0 always (Anchor Arp's note), bit 1 a movement note (else an anchor note), bit 2 a ratchet's repeat,
// bit 3 a ratcheted step, bit 4 an octave jump.
#pragma once

enum { AA_LINK_VERSION = 1, AA_LINK_PLACES = 8 };
enum { AA_ROLE_ARP = 1, AA_ROLE_MOVE = 2, AA_ROLE_REPEAT = 4, AA_ROLE_RATCHET = 8, AA_ROLE_JUMP = 16 };

struct AaLink {
    unsigned bytes, version;
    volatile unsigned head;                   // note ons written since the start
    volatile unsigned pulses;                 // Anchor Arp's pulses since the start
    volatile unsigned running;                // the arp is playing
    volatile unsigned pos, steps, sub, len;   // the step, the loop's steps, pulses into the step, the step's pulses
    volatile unsigned loops;                  // passes of the loop, 0..7
    volatile unsigned at[AA_LINK_PLACES];     // the pulse each place's note was sent on
    volatile unsigned char pitch[AA_LINK_PLACES], role[AA_LINK_PLACES];
};
static_assert(sizeof(AaLink) == 88, "the link's form is fixed: add fields only at its end and grow `bytes`");
