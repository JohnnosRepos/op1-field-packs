// Anchor Arp's "song" hold: the chord comes from the song a song pack holds (swlink.h), by where the tape is.
// Pure functions, no unit code, so the host tests build them as they are. Integer arithmetic only (no runtime: nothing
// divides but by powers of two or by aa::udiv, no 64-bit type).
#pragma once
#include "arp.h"
#include "swlink.h"
#include "captions.h"

namespace aa {
// A tape frame (44,100 a second) as pulses (96 a beat) at `tempo` (beats a minute in hundredths, 12000 is 120):
// frame x tempo x 96 / (44,100 x 60 x 100) = frame x tempo / 2,756,250. Split as frame = q x 22,050 + r, so that
// nothing passes 32 bits: q x tempo / 125 + r x tempo / 2,756,250 (a tape's six minutes: q to 722; tempo to 30,000).
inline u32 pulses_of_frame(u32 frame, u32 tempo) {
    u32 r;
    const u32 q = udivmod(frame, 22050u, &r);
    return udiv(q * tempo, 125u) + udiv(r * tempo, 2756250u);
}

// The song's pulse the tape's place is at, from the link's range: false when the tape is past a range that plays once.
inline bool song_pulse(const SwLink& L, u32 frame, u32 tempo, u32& p) {
    u32 q = pulses_of_frame(frame, tempo);
    const u32 len = L.len;
    if (len) {
        if (L.loop) q = umod(q, len);
        else if (q >= len) return false;
    }
    p = L.from + q;
    return true;
}

// The chord at song pulse p, as the notes Anchor Arp takes: the chord's own notes and its root an octave above the
// bass, low to high (what the anchor holds to). False when the link is not ready, is being written, or changed while it
// was read (the reader asks again a pulse later), or holds no chord.
inline bool song_chord(const SwLink& L, u32 p, u8* notes, u32& count) {
    const u32 g = L.gen;
    if ((g & 1u) || !L.ready) return false;
    const u32 n = L.n < (u32)SW_LINK_CHORDS ? L.n : (u32)SW_LINK_CHORDS;
    if (!n) return false;
    u32 k = 0;
    while (k + 1u < n && L.chord[k + 1u].at <= p) ++k;
    const SwLinkChord& c = L.chord[k];
    count = 0;
    u8 tmp[8]; u32 tn = 0;
    insert(tmp, tn, (u32)c.bass + 12u);
    for (u32 j = 0; j < c.n && j < 4u; ++j) insert(tmp, tn, c.notes[j]);
    for (u32 j = 0; j < tn; ++j) notes[j] = tmp[j];
    count = tn;
    return L.gen == g;
}

// Where the song is, for the page. The section the pulse is in (a version 2 link: its name, else false) and the chord's
// name ("Am7"), from its notes over its bass.
inline bool song_section(const SwLink& L, u32 p, char* name) {
    if (L.bytes < (u32)sizeof(SwLink) || L.version < 2u || !L.ready) return false;
    const u32 n = L.n_sec < (u32)SW_LINK_SECTIONS ? L.n_sec : (u32)SW_LINK_SECTIONS;
    if (!n) return false;
    u32 k = 0;
    while (k + 1u < n && L.sec[k + 1u].at <= p) ++k;
    u32 i = 0; for (; i < 7u && L.sec[k].name[i]; ++i) name[i] = L.sec[k].name[i];
    name[i] = 0;
    return i != 0;
}
inline bool song_chord_name(const SwLink& L, u32 p, char* out, u32 room) {
    if (!L.ready) return false;
    const u32 n = L.n < (u32)SW_LINK_CHORDS ? L.n : (u32)SW_LINK_CHORDS;
    if (!n) return false;
    u32 k = 0;
    while (k + 1u < n && L.chord[k + 1u].at <= p) ++k;
    const SwLinkChord& c = L.chord[k];
    const u32 root = umod(c.bass, 12u);
    u32 has = 0;
    for (u32 j = 0; j < c.n && j < 4u; ++j) has |= 1u << umod((u32)c.notes[j] + 12u - root, 12u);
    has |= 1u;
    static const struct { u32 bits; const char* tail; } kShape[] = {
        {0x091, ""}, {0x089, "m"}, {0x491, "7"}, {0x891, "maj7"}, {0x489, "m7"}, {0x085, "sus2"}, {0x0a1, "sus4"},
        {0x095, "add9"}, {0x049, "dim"}, {0x111, "aug"}, {0x449, "m7b5"}, {0x249, "dim7"}, {0x291, "6"}, {0x289, "m6"},
        {0x011, ""}, {0x009, "m"}, {0x411, "7"}, {0x811, "maj7"}, {0x409, "m7"}};   // the last five: no fifth
    const char* tail = 0;
    for (u32 i = 0; !tail && i < sizeof kShape / sizeof kShape[0]; ++i) if (kShape[i].bits == has) tail = kShape[i].tail;
    if (!tail) tail = (has & 0x10u) ? "" : (has & 0x8u) ? "m" : "";
    u32 at = put_text(out, 0, room, kNoteName[root]);
    put_text(out, at, room, tail);
    return true;
}

// The chord that is followed: the engine plays it as if its notes were held. A key held leads (the player's chord);
// no chord (n 0) lets go. The chord changing under a running loop changes the anchor's notes; the loop goes on.
inline void follow_chord(Engine& e, const Settings& s, const u8* notes, u32 n) {
    if (e.down_n) return;
    if (!n) {
        if (e.following) { e.following = 0; stop(e); }
        return;
    }
    u8 tmp[8]; u32 tn = 0;
    for (u32 i = 0; i < n; ++i) insert(tmp, tn, notes[i]);
    bool same = e.following && e.chord_n == tn;
    for (u32 i = 0; same && i < tn; ++i) same = e.chord[i] == tmp[i];
    if (same) return;
    for (u32 i = 0; i < tn; ++i) e.chord[i] = tmp[i];
    e.chord_n = tn;
    e.following = 1;
    e.wait = 0;
    rebass(e, true, false);   // the song's or the journey's chord: its root in the bass (version 17)
    if (!e.running) {
        e.velocity = 100;
        voice_off(e, 0); voice_off(e, 1);
        start_loop(e, s);
        tick(e, s);
    }
}
}  // namespace aa
