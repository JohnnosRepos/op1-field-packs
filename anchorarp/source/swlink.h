// The link between the song pack and the packs that follow its song (Anchor Arp's "song" hold reads it).
//
// A song pack exports one of these under the name `songwriter_link`. Every time the song is built it writes the song's
// chords, in time order, each with the pulse it starts on (96 to the beat, from the song's start), a bass note and
// the chord's notes voiced as the song pack plays them. It also says which pulse of the song the tape's start falls on
// (the chosen range's first bar) and how long the range is, so a follower can work out the chord of the moment from
// the tape's place and the tempo alone, without the song pack being the sequencer that plays.
//
// A pack that reads it imports the name weakly, so it runs without the song pack (the address is then 0), and reads
// only words it knows (`bytes` first). `gen` is odd while the chords are being written, and is a new even number
// after each song: read it, read the chords, read it again, and take the chords only if it did not change. Every
// field is a single word, written by the song pack only. The song is the song pack's: it is only a hint to the reader.
//
// Version 2 adds, at the end, the song's sections in order (the pulse each starts on and its name: verse, chorus...),
// written with the chords under the same `gen`, so a follower can say where the song is. A reader checks `bytes`
// reaches them before it reads them (a version 1 writer's link ends at the chords).
#pragma once

enum { SW_LINK_VERSION = 2, SW_LINK_CHORDS = 320, SW_LINK_SECTIONS = 24 };

struct SwLinkChord {
    unsigned at;                  // the pulse the chord starts on, from the song's start
    unsigned char bass;           // its root, as a note (C2 to B2: 36 to 47)
    unsigned char n;              // notes in use, 3 or 4
    unsigned char notes[4];       // the chord voiced around middle C
    unsigned char spare[2];
};
struct SwLinkSection {
    unsigned at;                  // the pulse the section starts on, from the song's start
    char name[8];                 // its kind, ended by a 0: intro, verse, pre, chorus, middle, bridge, break, solo, outro
};
struct SwLink {
    unsigned bytes, version;
    volatile unsigned gen;        // odd while the chords are written; a new even number for each song
    volatile unsigned ready;      // 1 once a song has been written
    volatile unsigned n;          // chords in the list
    volatile unsigned from;       // the pulse of the song that the tape's start falls on
    volatile unsigned len;        // the chosen range's pulses (the tape plays it once, or round and round)
    volatile unsigned loop;       // 1: the range goes round and round on the tape
    volatile unsigned total;      // the song's pulses
    volatile unsigned meter;      // 0 4/4, 1 3/4, 2 6/8, 3 12/8
    SwLinkChord chord[SW_LINK_CHORDS];
    volatile unsigned n_sec;      // version 2: sections in the list (0 before the first song)
    SwLinkSection sec[SW_LINK_SECTIONS];
};
static_assert(sizeof(SwLinkChord) == 12, "a chord of the link is 12 bytes");
static_assert(sizeof(SwLinkSection) == 12, "a section of the link is 12 bytes");
static_assert(sizeof(SwLink) == 40 + 12 * SW_LINK_CHORDS + 4 + 12 * SW_LINK_SECTIONS, "the link's form is fixed: add fields only at its end and grow `bytes`");
enum { SW_LINK_V1_BYTES = 40 + 12 * SW_LINK_CHORDS };   // a version 1 link's size: the sections start here
