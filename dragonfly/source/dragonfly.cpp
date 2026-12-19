// Dragonfly for the OP-1 Field: a synth engine of its own (levels 9 and 10 of open-field's base) made for arpeggios,
// and for Anchor Arp above all. It changes no place of the firmware and names no address of it.
//
// What the owner meets:
//   `dragonfly` in the unit's list of engines (shift + T1 on a synth sound), among the unit's own engines by name, and
//   a folder `dragonfly` of four sounds in the sound list (after the next start).
//   T1 shows its page in the OP-1's own style: one header row with the four knobs' names in their colours and their
//   values large, the preset's name, and a small swamp: anchor notes ripple the water, movement notes send the
//   dragonfly flitting.
//   The knobs: blue picks a preset within its genre (in its genres, kGenreOf; shift + blue picks the genre; each
//   preset also of a kind: bass, lead, pluck, arp, pad, keys, bell, fx; and an era: classic, pioneers, modern), shown in the header and
//   by name below it; picking one puts every other knob back in the middle, where it plays the preset as made. Second:
//   cutoff, third: resonance, orange: morph (one knob moving several settings at once, as each preset has it set: from
//   darker, softer and tighter on the left to brighter, harder and wider on the right). With shift: genre, sweep, accent, pan (split is the preset's own) (mono in the middle; right of it ping-pong,
//   left of it random: how far from the middle is how many notes leave the middle; see place_of).
//   With Anchor Arp 9 on the same unit, Dragonfly reads which of Anchor Arp's notes is which (anchor, movement,
//   ratchet, jump) and where its loop stands: split voices anchor and movement notes apart, accent squelches ratchets
//   and jumps, sweep opens the filter over four loops and closes it over the next four. Without it, sweep follows an
//   eight-bar clock of its own, and hard notes take half the accent.
//
// The threads. render (synth.h) runs on the audio thread, one voice at a time; everything of a note lives in the voice
// memory it is handed. It reads Anchor Arp's link (single words) and leaves for the page a few single words: the last
// note's pitch and role, a count of notes, the tempo. The input function counts the blue knob's steps; the frame
// function turns them into a preset, puts the other knobs back, works out the sweep and paints the page.
//
// No runtime: nothing divides by / or % but by powers of two (df::udiv), no struct is copied whole.

#include "build_r6e_card.h"
#include "synth.h"
#include "fx.h"
#include "aalink.h"
#include "duo.h"
#include "duolink.h"
#include "gfx.h"

using df::u32;
using df::i32;
using df::u8;

// Ask 2 is "spare" (recipe.json), 4 bytes of memory where the drum mode's ask was until 19 Dec 2026: it keeps dragonfly
// duo at ask 3, as its saved sounds know it.
enum { ASK = 0, FX_ASK = 1, DUO_ASK = 3, SWAMP_ASK = 4, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, BLOCK_LEVEL_9 = 52, FX_BLOCK_LEVEL_8 = 44 };
static const char LOG_FILE[] = "op1f/dragonfly.cpp";

extern "C" const Op1fCard op1f_card_dragonfly OP1F_NAMED("op1f_card_dragonfly");
extern "C" int op1f_extra_engine_twice(const Op1fCard* card, const char* name) OP1F_NAMED("op1f_extra_engine_twice") __attribute__((weak));
// Base 77's free room of the sound (per mille of a block under the guard's line): weak, so Dragonfly runs on an older base.
extern "C" const unsigned op1f_sound_free_1 OP1F_NAMED("op1f_sound_free_1") __attribute__((weak));
extern "C" unsigned op1f_sound_free() OP1F_NAMED("op1f_sound_free") __attribute__((weak));
// Lean notes (synth.h): on under 150 per mille free (the heaviest moment replayed takes over 75% of a block), off again
// over 250. The base's figure keeps its heaviest moment until PERFS's orange click starts the peaks over.
enum { LEAN_ON_UNDER = 150, LEAN_OFF_OVER = 250 };
// Anchor Arp's link: weak, so Dragonfly runs without Anchor Arp (or with one older than 8): the address is then 0.
extern "C" AaLink anchorarp_link OP1F_NAMED("anchorarp_link") __attribute__((weak));

static const AaLink* link() {
    const AaLink* l = &anchorarp_link;
    if (l == 0 || l->bytes < (u32)AA_LINK_BYTES_8 || l->version != (u32)AA_LINK_VERSION) return 0;   // (88: Anchor Arp 9 to 14)
    return l;
}

// ---------------------------------------------------------------- the audio thread

static volatile u32 sweep_word;          // where the sweep stands, 0..32767: the frame function's
static volatile u32 beat_frames;         // frames of 88,200 a beat, from the last block's period: render's
static volatile u32 notes_begun, last_pitch, last_role, last_vel;   // for the page: render's
static volatile u32 duo_link_hits;   // (19 Dec 2026) dragonfly duo's notes matched to Anchor Arp's, for the page's link sign: render's
// (19 Dec 2026, John: "detect whether aa is loaded on duo") 1 for a duo sound Anchor Arp plays: set by a note of its own on
// that sound, cleared by a note it did not send while it is not playing (the keyboard, another sequencer). It stays set
// while Anchor Arp is stopped, so BALANCE does not come and go with the transport. render's; the page reads it
static volatile u8 duo_aa_on[8];
static u32 duo_bal_blocked;   // (19 Dec 2026) BALANCE turned while Anchor Arp sets the levels: the page says where they are
static u32 pong, pong_share, pan_rng = 0x2545f491u;   // the walk's step, the share's running sum, a random word (render's)
// The ping-pong walk: half right, right, half right, half left, left, half left, a step for each note sent out.
static const i32 PONG_WALK[6] = {16384, 32767, 16384, -16384, -32767, -16384};

// Where a note goes in the stereo field. pan (the knob, 0..100): 50 mono; above it ping-pong, below it random, the
// distance from the middle the share of notes that leave the middle (100 or 0: every note). Ping-pong sends its share
// evenly (a running sum), each to the walk's next step; random gives each note that chance of a place anywhere.
// Anchor Arp's anchor notes stay in the middle.
static i32 place_of(i32 pan, u32 role) {
    if ((role & (u32)df::RLinked) && !(role & (u32)df::RMove)) return 0;
    const i32 off = df::clampi(pan, 0, 100) - 50;
    if (off > 0) {
        pong_share += (u32)(off * 2);
        if (pong_share < 100u) return 0;
        pong_share -= 100u;
        pong = pong >= 5u ? 0u : pong + 1u;
        return PONG_WALK[pong];
    }
    if (off < 0) {
        pan_rng = pan_rng * 1664525u + 1013904223u;
        if ((i32)(((pan_rng >> 16) * 100u) >> 16) >= -off * 2) return 0;   // a chance in a hundred
        return (i32)((pan_rng & 0xffffu)) - 32768;
    }
    return 0;
}
static u32 taken[AA_LINK_PLACES];        // the link's places already matched to a voice, as head + 1 (render's)

using df::mod12;

// The role of a note that began on a voice playing `step`: a place of the link sent no more than half a beat ago and not
// yet matched, whose pitch is the note's moved by the octaves the sound plays at, the newest such. 0 for a note that was
// not Anchor Arp's.
// (19 Dec 2026, John: hop on upright bass and a melody, all of it played in the melody's sound) the sound's octave
// setting moves what the engine plays away from what Anchor Arp sent, and the old fallback (any place of the same note
// name, the newest first) took a melody note's place for a bass note whenever the two layers share note names, as
// octave patterns do. Now the offset is learnt: for each note, every offset of whole octaves (-3 .. +3) that a waiting
// place fits scores a point and the scores fade; only the true offset fits every note, so it leads within a few notes
// and the note takes the newest place at that offset. A place a muted layer told (AA_ROLE_UNPLAYED) is passed by.
static i32 oct_score[7];   // render's: each offset's fading score, offset (k - 3) octaves
static u32 role_of(u32 step) {
    const AaLink* l = link();
    if (!l) return 0;
    const i32 note = (df::note_of(step) + 128) >> 8;
    const u32 head = l->head, now = l->pulses;
    i32 at_off[7];   // the newest fitting place for each offset, -1 when none
    u32 n_off[7];    // and its count (head - back)
    for (u32 k = 0; k < 7u; ++k) { at_off[k] = -1; n_off[k] = 0; }
    u32 any = 0;
    i32 fresh = -1; u32 fresh_n = 0;   // the oldest place told in the last few pulses, matched or not by pitch
    for (u32 back = 1; back <= (u32)AA_LINK_PLACES && back <= head; ++back) {
        const u32 n = head - back, place = n & (u32)(AA_LINK_PLACES - 1);
        if (taken[place] == n + 1u) continue;
        if (now - l->at[place] > 48u) continue;
        if (l->role[place] & (u8)AA_ROLE_UNPLAYED) continue;
        if (now - l->at[place] <= 6u) { fresh = (i32)place; fresh_n = n; }
        const i32 d = note - (i32)l->pitch[place];
        if (mod12(d) != 0) continue;
        for (i32 o = 0; o < 7; ++o) if (d == (o - 3) * 12 && at_off[o] < 0) { at_off[o] = (i32)place; n_off[o] = n; any = 1; }
    }
    if (!any) {
        // (19 Dec 2026, John: hop's notes still in the melody's sound on the unit) the pitch the engine is handed has the
        // unit's glide, bend and pitch LFO in it, so a note Anchor Arp sent a moment ago may fit no place by pitch. Then
        // the oldest place told in the last 6 pulses (a sixteenth of a beat): Anchor Arp tells each note just before it
        // sends it, so the voice that begins now is that note.
        if (fresh < 0) return 0;
        taken[fresh] = fresh_n + 1u;
        return ((u32)l->role[fresh] & 0x7fu) | (u32)df::RLinked;
    }
    i32 best = -1, best_score = -1;
    u32 best_n = 0;
    for (u32 o = 0; o < 7u; ++o) {
        oct_score[o] -= oct_score[o] >> 4;
        if (at_off[o] >= 0) oct_score[o] += 256;
    }
    for (u32 o = 0; o < 7u; ++o)
        if (at_off[o] >= 0 && (oct_score[o] > best_score || (oct_score[o] == best_score && o == 3u))) { best = at_off[o]; best_score = oct_score[o]; best_n = n_off[o]; }
    const u32 place = (u32)best;
    taken[place] = best_n + 1u;
    return ((u32)l->role[place] & 0x7fu) | (u32)df::RLinked;
}

extern "C" void dragonfly_render(const Op1fVoiceBlock* now) OP1F_NAMED("dragonfly_render");
extern "C" void dragonfly_render(const Op1fVoiceBlock* now) {
    i32* out = now->out;
    df::Voice* v = (df::Voice*)now->state;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || v == 0) {
        for (u32 k = 0; k < 2u * (u32)df::FRAMES; ++k) out[k] = 0;
        return;
    }
    u32 events = 0, role = 0;
    i32 side = 0;
    if (now->events & (u32)OP1F_VOICE_FRESH) events |= (u32)df::EvFresh;
    if (now->events & (u32)OP1F_VOICE_ENDS) events |= (u32)df::EvEnds;
    if (now->events & (u32)OP1F_VOICE_BEGINS) {
        events |= (u32)df::EvBegins;
        role = role_of(now->step);
        last_pitch = (u32)((df::note_of(now->step) + 128) >> 8);
        last_role = role;
        last_vel = now->velocity >> 24;
        side = place_of(now->values[df::PPan], role);
        notes_begun = notes_begun + 1u;
    }
    if (now->period) beat_frames = ((now->period >> 10) * 192u) >> 8;
    i32 vals[df::PCount];   // the preset: the knob's value, or "more preset" for presets 129 and on
    for (u32 i = 0; i < (u32)df::PCount; ++i) vals[i] = now->values[i];
    unsigned mc = 0; const int* more = op1f_more_of_voice(now, &mc);
    if (more && mc) vals[df::PPreset] = df::preset_of(vals[df::PPreset], more[0]);
    df::render(*v, vals, now->step, now->velocity, events, now->period, role, (i32)sweep_word, now->voice, side, out);
}

// On the display thread, the frame after a voice is handed over: its memory cleared.
extern "C" void dragonfly_reset(unsigned slot, unsigned voice, void* state) OP1F_NAMED("dragonfly_reset");
extern "C" void dragonfly_reset(unsigned slot, unsigned voice, void* state) {
    (void)slot;
    if (state) df::voice_clear(*(df::Voice*)state, voice + 1u);
}

static volatile u32 shown_where, shown_how;
extern "C" void dragonfly_shown(unsigned where, unsigned how) OP1F_NAMED("dragonfly_shown");
extern "C" void dragonfly_shown(unsigned where, unsigned how) { shown_where = where; shown_how = how; }

// ---------------------------------------------------------------- dragonfly fx, the pack's effect (fx.h)

// (19 Dec 2026, John: list Dragonfly suite, whose effect must run on fx train's wagons) dragonfly fx declares wagons
// (recipe.json). On a host's wagon it plays at OP1F_PLACE_HOSTED + n, and the base hands such a run its four knobs and
// only the starts of its more values: so the effect keeps each wagon's more values itself, here, and in the wagon's
// kept text (member "m": two hex digits a value, every one but MFor, at most OP1F_HOSTED_KEPT_MOST bytes in all),
// which the host saves with its train. On a wagon dragonfly fx is a plain effect: it follows no preset (MFor -1).
enum { WAGONS = 64 };   // OP1F_PLACE_HOSTED + 0..63 (the base's places 32 to 95)
static i32 wagon_more[WAGONS][dfx::MCount];   // the frame's to write; the audio thread reads it once wagon_ok is set
static volatile u8 wagon_ok[WAGONS];          // 1: wagon_more holds the wagon's values (else the starts)
static volatile u8 wagon_ran[WAGONS];         // 1: a run at that wagon was seen (the audio thread's)
static volatile u8 wagon_fresh[WAGONS];       // 1: its kept text to be read again (reset's: a new instance)
static char wagon_text[WAGONS][20];           // the text last read or written, to see the host hand another
static const i32 kFxStarts[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 50, 50};   // recipe.json's starts
static bool is_wagon(u32 place) { return place >= (u32)OP1F_PLACE_HOSTED && place < (u32)OP1F_PLACE_HOSTED + (u32)WAGONS; }

extern "C" void dragonfly_fx_process(const Op1fEffectBlock* now) OP1F_NAMED("dragonfly_fx_process");
extern "C" void dragonfly_fx_process(const Op1fEffectBlock* now) {
    if (now->bytes < (u32)FX_BLOCK_LEVEL_8 || now->state == 0) return;
    i32 more[dfx::MCount] = {50, 30, 40, 50, 4, -1, 50, 50, 50};   // the starts, for a host that hands none
    if (is_wagon(now->place)) {   // a wagon: its values as the effect keeps them (above)
        const u32 n = now->place - (u32)OP1F_PLACE_HOSTED;
        wagon_ran[n] = 1;
        if (wagon_ok[n]) for (u32 i = 0; i < (u32)dfx::MCount; ++i) more[i] = wagon_more[n][i];
        more[dfx::MFor] = -1;
    } else {
        unsigned count = 0;
        const int* m = op1f_more_of_effect(now, &count);
        for (u32 i = 0; m && i < count && i < (u32)dfx::MCount; ++i) more[i] = m[i];
    }
    // MORPH (14 Dec 2026): the knobs and characters as it has them, along the path of the preset's kind (fx.h)
    i32 knobs[dfx::KCount];
    for (u32 i = 0; i < (u32)dfx::KCount; ++i) knobs[i] = now->values[i];
    const u32 path = more[dfx::MFor] >= 0 ? (u32)df::kPresets[df::preset_index(more[dfx::MFor])].cat : (u32)dfx::PATH_NONE;
    const bool full = more[dfx::MFor] >= 0 && df::chorus_full(df::preset_index(more[dfx::MFor]));
    dfx::morphed(knobs, more, path);
    dfx::process(*(dfx::State*)now->state, now->left, now->right, now->frames, knobs, more, now->on != 0,
                 now->fresh != 0, now->period, full);
}
extern "C" void dragonfly_fx_reset(unsigned place, void* state) OP1F_NAMED("dragonfly_fx_reset");
extern "C" void dragonfly_fx_reset(unsigned place, void* state) {
    if (is_wagon(place)) wagon_fresh[place - (u32)OP1F_PLACE_HOSTED] = 1;   // a new instance there: read its kept text again
    if (state) dfx::reset(*(dfx::State*)state);
}

// A wagon's kept text, "0123..." (two hex digits a value but MFor), into its values; false if it is not one.
static bool wagon_parse(const char* t, i32* out) {
    u32 i = 0, v = 0;
    const char* q = t;
    if (*q == '"') ++q;
    for (u32 k = 0; k < (u32)dfx::MCount; ++k) {
        if (k == (u32)dfx::MFor) { out[k] = -1; continue; }
        v = 0;
        for (u32 d = 0; d < 2u; ++d, ++i) {
            const char c = q[i];
            const u32 h = c >= '0' && c <= '9' ? (u32)(c - '0') : c >= 'a' && c <= 'f' ? (u32)(c - 'a' + 10) : 99u;
            if (h > 15u) return false;
            v = (v << 4) | h;
        }
        out[k] = (i32)(v > 100u ? 100u : v);
    }
    return true;
}
// The values as the text wagon_parse reads, quoted: a JSON string.
static void wagon_write(const i32* in, char* t) {
    static const char hex[] = "0123456789abcdef";
    u32 i = 0;
    t[i++] = '"';
    for (u32 k = 0; k < (u32)dfx::MCount; ++k) {
        if (k == (u32)dfx::MFor) continue;
        const u32 v = (u32)df::clampi(in[k], 0, 100);
        t[i++] = hex[v >> 4]; t[i++] = hex[v & 15u];
    }
    t[i++] = '"'; t[i] = 0;
}
static bool same_text(const char* a, const char* b) { for (u32 i = 0;; ++i) { if (a[i] != b[i]) return false; if (!a[i]) return true; } }
static void copy_text(char* to, const char* from, u32 room) { u32 i = 0; for (; i + 1u < room && from[i]; ++i) to[i] = from[i]; to[i] = 0; }
// Once a frame: each wagon seen running takes its kept text when it is new to it, or when the host handed another
// (a train loaded); a wagon without one plays the starts.
static void wagons_keep() {
    for (u32 n = 0; n < (u32)WAGONS; ++n) {
        if (!wagon_ran[n]) continue;
        char t[24];
        const int got = op1f_value_get(&op1f_card_dragonfly, (u32)OP1F_KEEP_HOSTED, n, "m", t, sizeof t);
        if (got <= 0) t[0] = 0;
        if (!wagon_fresh[n] && wagon_ok[n] && same_text(t, wagon_text[n])) continue;
        wagon_fresh[n] = 0;
        i32 v[dfx::MCount];
        if (!(got > 0 && wagon_parse(t, v))) for (u32 k = 0; k < (u32)dfx::MCount; ++k) v[k] = kFxStarts[k];
        wagon_ok[n] = 0;   // the audio thread takes the starts while the values change
        for (u32 k = 0; k < (u32)dfx::MCount; ++k) wagon_more[n][k] = v[k];
        wagon_ok[n] = 1;
        copy_text(wagon_text[n], t, sizeof wagon_text[n]);
    }
}
// dragonfly fx's more values at a place: a sound's or the master's from the base, a wagon's from its store above.
static int fx_more_get(u32 where, u32 idx, int* out) {
    if (!is_wagon(where)) return op1f_more_get(&op1f_card_dragonfly, FX_ASK, where, idx, out);
    if (idx >= (u32)dfx::MCount) return -1;
    const u32 n = where - (u32)OP1F_PLACE_HOSTED;
    *out = idx == (u32)dfx::MFor ? -1 : wagon_ok[n] ? wagon_more[n][idx] : kFxStarts[idx];
    return 0;
}
static void fx_more_set(u32 where, u32 idx, int value) {
    if (!is_wagon(where)) { op1f_more_set(&op1f_card_dragonfly, FX_ASK, where, idx, value); return; }
    if (idx >= (u32)dfx::MCount || idx == (u32)dfx::MFor) return;
    const u32 n = where - (u32)OP1F_PLACE_HOSTED;
    i32 v[dfx::MCount];
    for (u32 k = 0; k < (u32)dfx::MCount; ++k) v[k] = wagon_ok[n] ? wagon_more[n][k] : kFxStarts[k];
    v[idx] = df::clampi(value, 0, idx == (u32)dfx::MTime ? 7 : 100);
    wagon_more[n][idx] = v[idx];
    if (!wagon_ok[n]) { for (u32 k = 0; k < (u32)dfx::MCount; ++k) wagon_more[n][k] = v[k]; wagon_ok[n] = 1; }
    char t[24];
    wagon_write(v, t);
    if (op1f_value_set(&op1f_card_dragonfly, (u32)OP1F_KEEP_HOSTED, n, "m", t) == 0) copy_text(wagon_text[n], t, sizeof wagon_text[n]);
}
static volatile u32 fx_where, fx_how;
extern "C" void dragonfly_fx_shown(unsigned where, unsigned how) OP1F_NAMED("dragonfly_fx_shown");
extern "C" void dragonfly_fx_shown(unsigned where, unsigned how) { fx_where = where; fx_how = how; }


// ---------------------------------------------------------------- dragonfly duo, the lean engine for Anchor Arp (duo.h)
// Two sounds in one: Anchor Arp's anchor notes play ANCHOR's, its movement notes MOVE's. The same link, sweep, PAN and
// page words as Dragonfly's own engine.

// (18 Dec 2026, John) a click on either sound knob gives both parts the sound clicked (the frame function sets this, the render reads it):
// 0: duo mode, else the one sound both parts play, plus one; turns then walk the linked sounds
static volatile u8 duo_one[8];
static u32 dice_at, dice_face = 5;   // (v4) the dice's last roll (ms | 1) and the face it landed on
static u8 duo_last[8];   // (19 Dec 2026, John) the linked sound a part was on when the knobs were given back, plus one: a click to link again returns to it
extern "C" void dragonfly_duo_render(const Op1fVoiceBlock* now) OP1F_NAMED("dragonfly_duo_render");
extern "C" void dragonfly_duo_render(const Op1fVoiceBlock* now) {
    i32* out = now->out;
    df::DuoVoice* v = (df::DuoVoice*)now->state;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || v == 0) {
        for (u32 k = 0; k < 2u * (u32)df::FRAMES; ++k) out[k] = 0;
        return;
    }
    u32 events = 0, role = 0;
    i32 side = 0;
    if (now->events & (u32)OP1F_VOICE_FRESH) events |= (u32)df::EvFresh;
    if (now->events & (u32)OP1F_VOICE_ENDS) events |= (u32)df::EvEnds;
    if (now->events & (u32)OP1F_VOICE_BEGINS) {
        events |= (u32)df::EvBegins;
        role = role_of(now->step);
        if (role & (u32)df::RLinked) duo_link_hits = duo_link_hits + 1u;
        if (now->slot < 8u) {
            if (role & (u32)df::RLinked) duo_aa_on[now->slot] = 1;
            else { const AaLink* al = link(); if (!al || !al->running) duo_aa_on[now->slot] = 0; }
        }
        last_pitch = (u32)((df::note_of(now->step) + 128) >> 8);
        last_role = role;
        last_vel = now->velocity >> 24;
        side = place_of(now->values[df::DPan], role);
        notes_begun = notes_begun + 1u;
    }
    if (now->period) beat_frames = ((now->period >> 10) * 192u) >> 8;
    const u32 one = now->slot < 8u ? duo_one[now->slot] : 0u;
    unsigned mc = 0; const int* more = op1f_more_of_voice(now, &mc);
    const i32 morph = more && mc > (unsigned)df::DMMorph ? more[df::DMMorph] : 50;
    const i32 slide = more && mc > (unsigned)df::DMSlide ? more[df::DMSlide] : 0;   // (v3) saved sounds without it: no slides
    df::duo_render(*v, now->values, now->step, now->velocity, events, now->period, role, (i32)sweep_word, now->voice, side, out, false, one ? (i32)one - 1 : -1, morph, slide);
}
extern "C" void dragonfly_duo_reset(unsigned slot, unsigned voice, void* state) OP1F_NAMED("dragonfly_duo_reset");
extern "C" void dragonfly_duo_reset(unsigned slot, unsigned voice, void* state) {
    (void)slot;
    if (state) df::duo_clear(*(df::DuoVoice*)state, voice + 1u);
}
static volatile u32 duo_where, duo_how;
extern "C" void dragonfly_duo_shown(unsigned where, unsigned how) OP1F_NAMED("dragonfly_duo_shown");
extern "C" void dragonfly_duo_shown(unsigned where, unsigned how) { duo_where = where; duo_how = how; }

// The duo's link (duolink.h): its sounds by name, and each synth sound's ANCHOR and MOVE, for Anchor Arp's page.
extern "C" DuoLink dragonfly_duo_link OP1F_NAMED("dragonfly_duo_link");
DuoLink dragonfly_duo_link = {(unsigned)sizeof(DuoLink), (unsigned)DUO_LINK_VERSION, (unsigned)df::kDuoCount, &df::kDuoNames[0][0], 0,
                              {-1, -1, -1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1, -1, -1}, (unsigned)df::kDuoBass};

static volatile u32 match_asks;   // duo's sound knobs clicked: bit 0 MOVE to ANCHOR's sound, bit 1 ANCHOR to MOVE's (input's)

// ---------------------------------------------------------------- the knobs

static volatile u32 preset_turns;        // the blue knob's steps, a running total (input's)
static volatile u32 preset_turned;       // a count of turns, so the frame sees a new one
static volatile u32 genre_turns, genre_turned;   // shift + the blue knob: a genre at a time (input's)
static volatile u32 shift_down, shift_used, shift_latched;   // shift_latched: the old lock, now always 0 (input's)
static volatile u32 row_turns[8], row_turned;                // the knobs' steps while latched (input's)
static u32 seen_row_turns[8], seen_row_turned;               // the frame's
static volatile u32 fx_turns[8], fx_turned;                  // dragonfly fx's knobs turned, both rows (input's)
static u32 seen_fx_turns[8], seen_fx_turned;                 // the frame's
enum { KEY_SHIFT = 38, KEY_BLUE_CLICK = 54, KEY_HELP = 0 };   // 0: the unit's help key
static volatile u32 help_on;              // the help box shown (input's)   // 54: the blue knob pressed and let go without a turn
static volatile u32 fav_clicks;          // the blue knob's clicks on Dragonfly's page (input's)
static volatile u32 duo_morph_turns;      // dragonfly duo's page: MORPH's knob turns (input's)
static volatile u32 duo_bal_turns;        // dragonfly duo's page: BALANCE's knob turns (shift + ochre, input's)
static volatile u32 duo_slide_turns;      // dragonfly duo's page: SLIDE's knob turns (shift + grey, input's; v3)
// (19 Dec 2026, John, v2) the first row is the two sounds and MORPH on the orange knob (grey has none); the shift row
// SPLIT, BALANCE, SLIDE (v3: a more value, PUNCH now in MORPH), PAN. The unit turns the params by slot (k, or 4 + k with shift), so the knobs whose slot is
// not theirs are turned here: orange unshifted (MORPH, a more value), grey unshifted (nothing), ochre with shift
// (BALANCE, param 3, not TIME's 5)
enum { DUO_MORPH_KEY = 3, DUO_BAL_KEY = 1, DUO_NONE_KEY = 2 };
static volatile u32 duo_reset_asks;       // dragonfly duo's page: the other knobs' clicks, a bit for each slot to put back as made (input's)
static volatile u32 reset_asks;          // the other knobs' clicks: a bit for each value to put back as made (input's)
static volatile u32 fx_reset_asks;       // dragonfly fx's page: every knob's click, a bit for each slot (input's)

extern "C" int dragonfly_input(const Op1fInput* e) OP1F_NAMED("dragonfly_input");
extern "C" int dragonfly_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    // Shift is momentary (13 Dec 2026, John: no more shift lock): held, the knobs work the shift row; let go, the first
    // row. shift_latched stays 0 (the lock's code paths are kept, unused). Shift's key may come on the audio thread.
    if (e->key == (u32)KEY_SHIFT && e->what != (u32)OP1F_TURN) {
        if (e->what == (u32)OP1F_DOWN) { shift_down = 1; shift_used = 0; return e->mine ? OP1F_SEEN : 0; }
        if (e->what == (u32)OP1F_UP) shift_down = 0;
        return 0;
    }
    // The help key on any of Dragonfly's pages (15 Dec 2026, John: a help as Anchor Arp's): a box of what the page's
    // knobs and clicks do, and the version; the help key again shuts it.
    if (e->key == (u32)KEY_HELP && e->mine && ((shown_how | fx_how | duo_how) & (u32)OP1F_SHOWN_UP)) {
        if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) { help_on = help_on ? 0u : 1u; shift_used = 1; return 1; }
        if (e->what == (u32)OP1F_UP) return 1;
    }
    // dragonfly duo's page: its knobs are the unit's to turn (each its value, as heard). The clicks of the two sound
    // knobs (15 Dec 2026, John): ANCHOR's click gives MOVE the anchor's sound, MOVE's click gives ANCHOR the movement's
    // (blue and ochre, no shift). The frame function sets them.
    if ((duo_how & (u32)OP1F_SHOWN_UP) && !(fx_how & (u32)OP1F_SHOWN_UP)) {
        const u32 first = (u32)KEY_BLUE_CLICK;   // ANCHOR's click
        if (e->mine && e->key >= first && e->key <= first + 3u) {
            const bool shifted = e->what == (u32)OP1F_DOWN_SHIFT || e->shift != 0;
            const u32 k = e->key - first;
            if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
                if (!shifted && k < 2u) match_asks = match_asks | (1u << k);   // the sound knobs' clicks
                else duo_reset_asks = duo_reset_asks | (1u << ((shifted ? 4u : 0u) + k));   // (18 Dec 2026, John) every other knob's click: its value back as made
                shift_used = 1; return 1;
            }
            if (e->what == (u32)OP1F_UP) return 1;
        }
        if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) shift_used = 1;
        if (e->mine && e->what == (u32)OP1F_TURN) {
            const bool sh = (e->shift != 0) != (shift_latched != 0);
            const i32 st8 = e->turn >> 10;
            const u32 step = (u32)(st8 ? st8 : (e->turn > 0 ? 1 : -1));
            if (!sh && e->key == (u32)DUO_MORPH_KEY) { duo_morph_turns = duo_morph_turns + step; return 1; }
            if (!sh && e->key == (u32)DUO_NONE_KEY) return 1;
            if (sh && e->key == (u32)DUO_BAL_KEY) { shift_used = 1; duo_bal_turns = duo_bal_turns + step; return 1; }
            if (sh && e->key == (u32)DUO_NONE_KEY) { shift_used = 1; duo_slide_turns = duo_slide_turns + step; return 1; }   // (v3) SLIDE, a more value
        }
        return 0;
    }
    // The blue knob's click on Dragonfly's own page (not dragonfly fx's): the preset in or out of the
    // favourites. The frame function toggles it and writes the file; the up goes where the down went.
    if (e->key == (u32)KEY_BLUE_CLICK && e->mine && (shown_how & (u32)OP1F_SHOWN_UP) && !(fx_how & (u32)OP1F_SHOWN_UP)
       ) {
        if (e->what == (u32)OP1F_DOWN) { fav_clicks = fav_clicks + 1u; shift_used = 1; return 1; }
        if (e->what == (u32)OP1F_UP) return 1;
    }
    // The ochre, grey and orange knobs' clicks on Dragonfly's own page: that knob's value back to the middle, the preset as
    // made (on the row the knobs are on: cutoff, resonance, morph; or sweep, accent, pan). The frame function sets it.
    if (e->key >= (u32)KEY_BLUE_CLICK + 1u && e->key <= (u32)KEY_BLUE_CLICK + 3u && e->mine && (shown_how & (u32)OP1F_SHOWN_UP)
        && !(fx_how & (u32)OP1F_SHOWN_UP)) {
        if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
            const bool row2 = (e->what == (u32)OP1F_DOWN_SHIFT || e->shift != 0) != (shift_latched != 0);
            reset_asks = reset_asks | (1u << ((row2 ? 4u : 0u) + (e->key - (u32)KEY_BLUE_CLICK)));
            shift_used = 1;
            return 1;
        }
        if (e->what == (u32)OP1F_UP) return 1;
    }
    // Every knob's click on dragonfly fx's page (14 Dec 2026, John: the clicks used to put a value back, and stopped
    // when Dragonfly took the T3 knobs over): that knob's value, on the row it is on, back to the preset's (MIX and TONE
    // to the middle). The frame function sets it.
    if (e->key >= (u32)KEY_BLUE_CLICK && e->key <= (u32)KEY_BLUE_CLICK + 3u && e->mine && (fx_how & (u32)OP1F_SHOWN_UP)) {
        if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) {
            const bool row2 = (e->what == (u32)OP1F_DOWN_SHIFT || e->shift != 0 || shift_down != 0) != (shift_latched != 0);   // (19 Dec 2026) shift_down too: see below
            fx_reset_asks = fx_reset_asks | (1u << ((row2 ? 4u : 0u) + (e->key - (u32)KEY_BLUE_CLICK)));
            shift_used = 1;
            return 1;
        }
        if (e->what == (u32)OP1F_UP) return 1;
    }
    if (e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) { shift_used = 1; return 0; }   // a key: not a tap
    if (!e->mine || e->what != (u32)OP1F_TURN || e->key > 3u) return 0;
    if (e->shift) shift_used = 1;
    // the row the knobs work on now: the shift row while shift is held or latched, not both
    const bool row2 = (e->shift != 0) != (shift_latched != 0);
    const i32 fsteps = e->turn >> 10, fstep = fsteps ? fsteps : (e->turn > 0 ? 1 : -1);
    if (fx_how & (u32)OP1F_SHOWN_UP) {
        // (19 Dec 2026, John, on an fx train wagon: "tone not at all and speed only showed 2 bars") the shift row by
        // shift's own key as well as the turn's flag: the page draws the shift row by the frame's flag, so a turn
        // whose flag came 0 worked the first row under the shift row's picture.
        const bool frow2 = (e->shift != 0 || shift_down != 0) != (shift_latched != 0);   // dragonfly fx's page: Dragonfly turns every knob itself, in the frame function
        // (14 Dec 2026, John: CHORUS DELAY REVERB SPACE, and with shift DRIVE SPEED TIME SIZE; the four amounts stay
        // the effect's params 0..3 in their old order, so saved sounds open as they were)
        const u32 slot = (frow2 ? 4u : 0u) + e->key;
        fx_turns[slot] = fx_turns[slot] + (u32)fstep;
        fx_turned = fx_turned + 1u;
        return 1;
    }
    const i32 steps = e->turn >> 10, step = steps ? steps : (e->turn > 0 ? 1 : -1);
    if (row2 && e->key == 0u) {    // shift + the blue knob: a genre at a time (held or latched)
        genre_turns = genre_turns + (u32)step;
        genre_turned = genre_turned + 1u;
        return 1;
    }
    if (!row2 && e->key == 0u) {   // the blue knob: a preset at a time, within the preset's genre
        preset_turns = preset_turns + (u32)step;
        preset_turned = preset_turned + 1u;
        return 1;
    }
    if (!shift_latched) return 0;  // not latched: every other knob moves its value as the unit moves it
    const u32 slot = (row2 ? 4u : 0u) + e->key;   // latched: Dragonfly moves the value itself, in the frame function
    row_turns[slot] = row_turns[slot] + (u32)step;
    row_turned = row_turned + 1u;
    return 1;
}

// ---------------------------------------------------------------- the frame function's own

#define C(hex) OP1F_COLOUR(((hex) >> 16) & 0xff, ((hex) >> 8) & 0xff, (hex) & 0xff)
static const unsigned BLACK = C(0x000000), WHITE = C(0xffffff), GREY = C(0x8c8c8c), DIM = C(0x2a2a2a), MID = C(0x4a4a4a),
                      WATER = C(0x0b1a26), BLUE = C(0x72a2cc), SEL = C(0x1d4c7a), ORANGE = C(0xff6a2a), RED = C(0xe8203c),
                      REED = C(0x4f7a3a), REED_HI = C(0xb8e070), WING = C(0x8c74d8),
                      BULRUSH = C(0x8a5a2b), BULRUSH_DARK = C(0x6b4220), WARM = C(0xff9a3a);
static const unsigned KNOB[4] = {C(0x72a2cc), C(0xcaa87e), C(0xa8aaac), C(0xff8c1a)};
static const char* const TITLES[8] = {"PRESET", "BRIGHTNESS", "TIMBRE", "MORPH", "GENRE", "TIME", "MOVEMENT", "WIDTH"};
// an arp's knobs (synth.h arp_controls: the anchor arp genre keeps cutoff, resonance, sweep and accent)
static const char* const ARP_TITLES[8] = {"PRESET", "CUTOFF", "RESONANCE", "MORPH", "GENRE", "SWEEP", "ACCENT", "PAN"};
static const char* const GROUPS[df::GGroups] = {"classic", "pioneers", "modern"};
static const char* const CATS[df::CCats] = {"bass", "lead", "pluck", "arp", "pad", "keys", "bell", "fx"};
#define DF_VERSION "1.0"   // the pack's version as the unit shows it (recipe version 11: the first published release, 1.0)
enum { HEAD_H = 62, WATER_TOP = 192, SCREEN_W = 480, SCREEN_H = 224 };

static struct {
    u32 stood, refusal_said, twice, said_link;
    u32 seen_turns, seen_turned, seen_genre_turns, seen_genre_turned;
    u32 seen_notes, fly_x, fly_y, fly_tx, fly_ty, fly_rate, note_at;
    u32 rip_x[4], rip_at[4], rip_next;
    u32 ff_glow[16];   // each firefly's glow from the notes (0..255), fading a little each new scene
    u32 fx_stood, fx_here;
    u32 duo_stood, duo_twice, duo_asks_seen;   // dragonfly duo: its page taken, its extra sounds, Anchor Arp's asks applied
} st;

// The preset a place plays: the knob's value, or the more value "more preset" for presets 129 and on (synth.h preset_of).
// What the unit answers for the knob right after Dragonfly sets it need not be the number set: the knob keeps a word
// scaled to its range, and that way and back may land one off; and an answer may lag a frame. So Dragonfly keeps, for
// each place, the preset it set and what the unit answered for it then: while the unit answers the same, that preset is
// the one (13 Dec 2026: on the unit, shift + blue kept falling back a genre).
static i32 set_k[16], set_m[16]; static u32 set_p[16];   // set_p: the preset + 1, 0 for none
static u32 preset_at(u32 where, bool heard) {
    (void)heard;
    int k = 0, m = 0;
    op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &k);
    op1f_more_get(&op1f_card_dragonfly, ASK, where, 0, &m);
    if (where < 16u && set_p[where] && k == set_k[where] && m == set_m[where]) return set_p[where] - 1u;
    return df::preset_index(df::preset_of(k, m));
}
// (19 Dec 2026, John: the browser's "jove pluck" opened "chorus pwm pad") a sound from the browser holds the knob alone, no
// more values: the slot kept the more preset of the sound before, which wins over the knob. A preset knob that moved
// while more preset stayed put is such a load (Dragonfly's own picks set both): more preset goes to 511, the knob's.
static int knob_seen[8], more_seen[8];
static u8 slot_seen[8];
static void knob_loads() {
    for (u32 n = 0; n < 8u; ++n) {
        int k = 0, m = 0;
        if (op1f_param_get(&op1f_card_dragonfly, ASK, n, df::PPreset, &k) != 0
            || op1f_more_get(&op1f_card_dragonfly, ASK, n, 0, &m) != 0) { slot_seen[n] = 0; continue; }
        if (slot_seen[n] && k != knob_seen[n] && m == more_seen[n] && m != (int)df::kMoreDefault
            && op1f_more_set(&op1f_card_dragonfly, ASK, n, 0, (int)df::kMoreDefault) == 0) m = (int)df::kMoreDefault;
        knob_seen[n] = k; more_seen[n] = m; slot_seen[n] = 1;
    }
}
static void set_preset_at(u32 where, u32 preset) {
    const bool old = preset < (u32)df::kOldPresets;
    op1f_param_set(&op1f_card_dragonfly, ASK, where, df::PPreset, old ? (i32)preset : (i32)df::kOldPresets - 1);
    op1f_more_set(&op1f_card_dragonfly, ASK, where, 0, (i32)df::kMoreExact + (i32)preset);   // exact, whatever the knob answers
    if (where < 16u) {
        int k = 0, m = 0;
        op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &k);
        op1f_more_get(&op1f_card_dragonfly, ASK, where, 0, &m);
        set_k[where] = k; set_m[where] = m; set_p[where] = preset + 1u;
        if (where < 8u) { knob_seen[where] = old ? (int)preset : (int)df::kOldPresets - 1; more_seen[where] = (int)df::kMoreExact + (int)preset; slot_seen[where] = 1; }   // our own pick: no load
    }
}
// Where a preset stands in its genre's list (kGenreList), from kGenreStart[genre].
static i32 genre_place(u32 preset) {
    const u32 g = df::kGenreOf[preset];
    for (u32 i = df::kGenreStart[g]; i < df::kGenreStart[g + 1]; ++i)
        if (df::kGenreList[i] == preset) return (i32)i;
    return (i32)df::kGenreStart[g];
}
// ---- favourites
// A preset is marked by its number (numbers are never moved or reused, so a mark always means the same sound), one bit
// each in favs.bin in Dragonfly's own folder (user/pf/dragonfly/, not shown to the computer): a magic word and 16 words
// of bits, 68 bytes. Read once at the first frame and again whenever the disk mode closes; written from the frame
// function after each click (again a second later if the write was refused). The genre "favourites" comes before
// flagship on shift + blue: the marked presets in the order the genres list them.
enum { FAV_MAGIC = 0x32564644u, FAV_MAGIC_V1 = 0x31564644u, FAV_WORDS = 16, FAV_FOLDER = 0 };   // "DFV2"; "DFV1" before
// (19 Dec 2026, John) a new install starts with no favourites; a file from before (DFV1) keeps its marks, written back as DFV2
struct FavFile { u32 magic; u32 bits[FAV_WORDS]; };
static FavFile favs;
static u32 fav_loaded, fav_dirty, fav_retry_at, fav_tries, fav_disk_was, seen_fav_clicks;
static u32 fav_in[16];   // the preset + 1 shown while browsing the favourites at that place (0: browsing its genre)
static bool is_fav(u32 p) { return p < (u32)(FAV_WORDS * 32) && ((favs.bits[p >> 5] >> (p & 31u)) & 1u); }
static u32 fav_count() {
    u32 n = 0;
    for (u32 i = 0; i < (u32)df::kPresetCount; ++i) n += is_fav(i) ? 1u : 0u;
    return n;
}
// The list's place of a preset: where kGenreList holds it (every browsable preset is in it once).
static i32 list_place(u32 preset) {
    for (u32 i = 0; i < (u32)df::kPresetCount; ++i) if (df::kGenreList[i] == preset) return (i32)i;
    return 0;
}
// The favourite d marked presets on from `preset` in the list's order (it stops at the first and last); -1 for none.
static i32 fav_step(u32 preset, i32 d) {
    const i32 n = (i32)df::kGenreStart[df::kGenreCount];
    i32 at = list_place(preset), found = -1;
    const i32 dir = d > 0 ? 1 : -1;
    for (i32 left = d > 0 ? d : -d; left > 0; ) {   // (John 14 Dec: no wrapping) it stops at the first and last marked
        at += dir;
        if (at < 0 || at >= n) break;
        if (is_fav(df::kGenreList[at])) { found = (i32)df::kGenreList[at]; --left; }
    }
    return found;
}
static i32 fav_first() {
    for (u32 i = 0; i < (u32)df::kGenreStart[df::kGenreCount]; ++i) if (is_fav(df::kGenreList[i])) return (i32)df::kGenreList[i];
    return -1;
}
static i32 fav_last() {
    for (u32 i = (u32)df::kGenreStart[df::kGenreCount]; i-- > 0u; ) if (is_fav(df::kGenreList[i])) return (i32)df::kGenreList[i];
    return -1;
}
static bool fav_browsing(u32 where, u32 preset) { return where < 16u && fav_in[where] == preset + 1u; }
static void favs_read() {
    FavFile f;
    const int n = op1f_read(&op1f_card_dragonfly, FAV_FOLDER, "favs.bin", &f, sizeof f);
    if (n == OP1F_NOT_NOW) return;                       // try again next frame
    fav_loaded = 1;
    if (n == (int)sizeof f && f.magic == FAV_MAGIC) { favs = f; return; }
    if (n == (int)sizeof f && f.magic == FAV_MAGIC_V1) favs = f;
    else if (n != OP1F_NO_FILE) { op1f_log(2, LOG_FILE, 4, "dragonfly: favs.bin not read (%d): no favourites", n); return; }
    else { for (u32 i = 0; i < (u32)FAV_WORDS; ++i) favs.bits[i] = 0; return; }   // no file: none marked, nothing to write
    fav_dirty = 1; fav_retry_at = 0; fav_tries = 0;
}
static void favs_keep(const Op1fFrame* now) {
    if (now->disk) { fav_disk_was = 1; return; }         // the computer owns the folder now
    if (fav_disk_was) { fav_disk_was = 0; if (!fav_dirty) fav_loaded = 0; }   // it may have brought a new file
    if (!fav_loaded) favs_read();
    if (fav_dirty && (i32)(now->ms - fav_retry_at) >= 0) {
        favs.magic = FAV_MAGIC;
        const int w = op1f_write(&op1f_card_dragonfly, FAV_FOLDER, "favs.bin", &favs, sizeof favs);
        if (w == (int)sizeof favs) { fav_dirty = 0; fav_tries = 0; return; }
        fav_retry_at = now->ms + 1000u;
        if (++fav_tries == 5u) op1f_log(2, LOG_FILE, 5, "dragonfly: favs.bin not written (%d); trying each second", w);
    }
}
// The blue knob's clicks since the last frame: each one marks the preset shown, or takes its mark off.
static void apply_fav_clicks(u32 where, u32 ms) {
    if (!fav_loaded) return;                             // the clicks wait until the file is read
    const u32 now = fav_clicks;
    if (now == seen_fav_clicks) return;
    const u32 n = now - seen_fav_clicks;
    seen_fav_clicks = now;
    if (!(n & 1u)) return;
    int k = 0;
    if (op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &k) != 0) return;
    const u32 p = preset_at(where, false);
    if (p >= (u32)(FAV_WORDS * 32)) return;
    favs.bits[p >> 5] ^= 1u << (p & 31u);
    fav_dirty = 1; fav_retry_at = ms; fav_tries = 0;
}

static void pmem_keep(u32 where, u32 preset);   // below: the preset's own tweaks
// The knobs' clicks since the last frame: each value asked for back to the middle (the preset as made).
static void apply_resets(u32 where) {
    const u32 asks = reset_asks;
    if (!asks) return;
    reset_asks = reset_asks & ~asks;
    for (u32 i = 1; i < (u32)df::PCount; ++i)
        if ((asks >> i) & 1u) op1f_param_set(&op1f_card_dragonfly, ASK, where, i, 50);
    pmem_keep(where, preset_at(where, false));
}

// Each preset keeps its own tweaks (15 Dec 2026, John): every knob but the preset and
// split, as last turned or clicked on the page, or as they stood when the preset was left. presetmem.bin beside
// favs.bin, one memory for every sound on Dragonfly; read at the first frame and after the disk mode, written a moment after the last change.
enum { PMEM_MAGIC = 0x314d5044u /* "DPM1" */, PMEM_PRESETS = 512, PMEM_KNOBS = 6 };
static const u8 PMEM_PARAM[PMEM_KNOBS] = {df::PCutoff, df::PRes, df::PMorph, df::PSweep, df::PAccent, df::PPan};
struct PresetMem { u32 magic; u8 kept[PMEM_PRESETS]; u8 v[PMEM_PRESETS][PMEM_KNOBS]; };
static PresetMem pmem;
static u32 pmem_loaded, pmem_dirty, pmem_write_at, pmem_tries, pmem_disk_was, pmem_now;
static void pmem_keep(u32 where, u32 preset) {
    if (!pmem_loaded || preset >= (u32)PMEM_PRESETS) return;
    int v[PMEM_KNOBS];
    for (u32 k = 0; k < (u32)PMEM_KNOBS; ++k)
        if (op1f_param_get(&op1f_card_dragonfly, ASK, where, PMEM_PARAM[k], &v[k]) != 0) return;
    bool changed = false, plain = true;
    for (u32 k = 0; k < (u32)PMEM_KNOBS; ++k) {
        const u8 x = (u8)df::clampi(v[k], 0, 100);
        plain = plain && x == 50;
        if (pmem.v[preset][k] != x) { pmem.v[preset][k] = x; changed = true; }
    }
    const u8 kept = plain ? 0 : 1;   // all in the middle: the preset as made
    if (pmem.kept[preset] != kept) pmem.kept[preset] = kept;
    else if (!changed || !kept) return;
    pmem_dirty = 1; pmem_tries = 0; pmem_write_at = pmem_now + 1500u;
}
static void preset_memory(const Op1fFrame* now) {
    pmem_now = now->ms;
    if (now->disk) { pmem_disk_was = 1; return; }
    if (pmem_disk_was) { pmem_disk_was = 0; if (!pmem_dirty) pmem_loaded = 0; }
    if (!pmem_loaded) {
        const int n = op1f_read(&op1f_card_dragonfly, FAV_FOLDER, "presetmem.bin", &pmem, sizeof pmem);
        if (n == OP1F_NOT_NOW) return;
        pmem_loaded = 1;
        if (n != (int)sizeof pmem || pmem.magic != (u32)PMEM_MAGIC) {
            for (u32 p = 0; p < (u32)PMEM_PRESETS; ++p) pmem.kept[p] = 0;
            if (n != OP1F_NO_FILE) op1f_log(2, LOG_FILE, 10, "dragonfly: presetmem.bin not read (%d): every preset as made", n);
        }
    }
    if (pmem_dirty && (i32)(now->ms - pmem_write_at) >= 0) {
        pmem.magic = PMEM_MAGIC;
        const int w = op1f_write(&op1f_card_dragonfly, FAV_FOLDER, "presetmem.bin", &pmem, sizeof pmem);
        if (w == (int)sizeof pmem) pmem_dirty = 0;
        else {
            pmem_write_at = now->ms + 1000u;
            if (++pmem_tries == 5u) op1f_log(2, LOG_FILE, 11, "dragonfly: presetmem.bin not written (%d); trying each second", w);
        }
    }
}
static void put_preset(u32 where, i32 cur, i32 next) {
    if (next == cur) return;
    pmem_keep(where, (u32)cur);
    set_preset_at(where, (u32)next);
    for (u32 i = 1; i < (u32)df::PCount; ++i) op1f_param_set(&op1f_card_dragonfly, ASK, where, i, 50);   // split too:
    // it has no knob now (shift + blue is the genre), so it stays the preset's own
    if (pmem_loaded && (u32)next < (u32)PMEM_PRESETS && pmem.kept[next])
        for (u32 k = 0; k < (u32)PMEM_KNOBS; ++k) op1f_param_set(&op1f_card_dragonfly, ASK, where, PMEM_PARAM[k], df::clampi(pmem.v[next][k], 0, 100));
}
// The blue knob's steps since the last frame: the next preset of the same genre (it stops at the genre's ends), and
// every other knob back to the middle. With shift: the first preset of the next genre (it stops at the first and last).
static void apply_preset_turns(u32 where) {
    const u32 now = preset_turns, turned = preset_turned, gnow = genre_turns, gturned = genre_turned;
    const i32 d = (i32)(now - st.seen_turns), gd = (i32)(gnow - st.seen_genre_turns);
    const bool moved = turned != st.seen_turned, gmoved = gturned != st.seen_genre_turned;
    st.seen_turns = now; st.seen_turned = turned; st.seen_genre_turns = gnow; st.seen_genre_turned = gturned;
    if (!moved && !gmoved) return;
    int k = 0;
    if (op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &k) != 0) return;
    const u32 pi = preset_at(where, false);
    const i32 cur = (i32)pi;
    const bool infav = fav_browsing(where, pi);
    if (gmoved && gd) {   // the genres in turn, favourites (-1) first
        const i32 g = df::clampi((infav ? -1 : (i32)df::kGenreOf[pi]) + gd, -1, (i32)df::kGenreCount - 1);
        if (g < 0) {
            if (infav) return;
            const i32 first = fav_first();
            if (first < 0) return;   // (19 Dec 2026) none marked: no favourites genre, the preset and its genre stay
            put_preset(where, cur, first);
            if (where < 16u) fav_in[where] = (u32)first + 1u;
            return;
        }
        if (where < 16u) fav_in[where] = 0;
        put_preset(where, cur, (i32)df::kGenreList[df::kGenreStart[g]]);
        return;
    }
    if (!moved || !d) return;
    if (infav) {          // within the favourites: the next marked one
        const i32 next = fav_step(pi, d);
        if (next >= 0) { put_preset(where, cur, next); fav_in[where] = (u32)next + 1u; }
        else if (d > 0) {   // past the last favourite: on into the first genre's first preset
            if (where < 16u) fav_in[where] = 0;
            put_preset(where, cur, (i32)df::kGenreList[0]);
        }
        return;
    }
    // fluid (John 13 Dec 2026): past a genre's last preset the knob runs on into the next genre's first (and back into
    // the one before's last); the pond's genre follows. (John 14 Dec: no wrapping) it stops at the very first preset and
    // the very last, so the list has a start and an end.
    // (John 14 Dec: "on 1st preset of flagship I cannot scroll one back to favourites") the favourites come first in
    // the list too: back from the very first preset goes to the last favourite (none marked: it stops there).
    const i32 n = (i32)df::kGenreStart[df::kGenreCount];
    if (genre_place(pi) + d < 0) {
        const i32 last = fav_last();
        if (last >= 0 && where < 16u) { put_preset(where, cur, last); fav_in[where] = (u32)last + 1u; return; }
    }
    const i32 at = df::clampi(genre_place(pi) + d, 0, n - 1);
    put_preset(where, cur, (i32)df::kGenreList[at]);
}

// The knobs' steps while shift is latched: Dragonfly moves the values itself (the unit would move the other row).
static void apply_row_turns(u32 where) {
    const u32 turned = row_turned;
    if (turned == seen_row_turned) return;
    seen_row_turned = turned;
    for (u32 i = 1; i < (u32)df::PCount; ++i) {
        const u32 now = row_turns[i];
        const i32 d = (i32)(now - seen_row_turns[i]);
        seen_row_turns[i] = now;
        if (!d) continue;
        int cur = 50;
        if (op1f_param_get(&op1f_card_dragonfly, ASK, where, i, &cur) != 0) continue;
        op1f_param_set(&op1f_card_dragonfly, ASK, where, i, df::clampi(cur + d, 0, 100));
        pmem_keep(where, preset_at(where, false));
    }
}

// ---- dragonfly fx and the preset knob
// Each synth sound that plays Dragonfly with dragonfly fx gets the preset's effect settings when its preset changes. The
// effect keeps, as a more value, the preset its settings were set for: a sound saved with tweaked settings keeps them
// when loaded (the numbers agree), and dragonfly fx picked on a Dragonfly sound takes the preset's at once (its value
// starts at -1).
static void put_fx(u32 place, i32 preset) {
    const df::FxSet& x = df::kFx[df::preset_index(preset)];
    const u8 knobs[4] = {x.drive, x.chorus, x.delay, x.reverb};
    const u8 more[dfx::MFor] = {x.tone, x.speed, x.repeats, x.size, x.time};
    for (u32 i = 0; i < 4u; ++i) op1f_param_set(&op1f_card_dragonfly, FX_ASK, place, i, knobs[i]);
    for (u32 i = 0; i < (u32)dfx::MFor; ++i) op1f_more_set(&op1f_card_dragonfly, FX_ASK, place, i, more[i]);
    op1f_more_set(&op1f_card_dragonfly, FX_ASK, place, dfx::MFor, preset);
    op1f_more_set(&op1f_card_dragonfly, FX_ASK, place, dfx::MMorph, 50);   // MIX back to the middle, the train as made
    op1f_more_set(&op1f_card_dragonfly, FX_ASK, place, dfx::MTilt, 50);    // and TONE
}
static void follow_presets() {
    const u32 both = op1f_riding(&op1f_card_dragonfly, ASK) & op1f_riding(&op1f_card_dragonfly, FX_ASK) & 0xffu;
    for (u32 n = 0; n < 8u; ++n) {
        if (!((both >> n) & 1u)) continue;
        int k = 0, f = -1, pan = 50, fw = 50;
        if (op1f_param_get(&op1f_card_dragonfly, ASK, n, df::PPreset, &k) != 0) continue;
        const int preset = (int)preset_at(n, false);
        // WIDTH (14 Dec 2026): the shift row's fourth knob, on every preset but the arps (theirs is PAN), handed to the
        // effect so its own stereo follows it (fx.h, MWidth)
        op1f_param_get(&op1f_card_dragonfly, ASK, n, df::PPan, &pan);
        const int width = df::arp_controls((u32)preset) ? 50 : df::clampi(pan, 0, 100);
        if (op1f_more_get(&op1f_card_dragonfly, FX_ASK, n, dfx::MWidth, &fw) == 0 && fw != width)
            op1f_more_set(&op1f_card_dragonfly, FX_ASK, n, dfx::MWidth, width);
        if (op1f_more_get(&op1f_card_dragonfly, FX_ASK, n, dfx::MFor, &f) != 0 || f == preset) continue;
        put_fx(n, preset);
    }
}
// The knobs turned on dragonfly fx's page, at the place it shows. Each knob's slot (the first row, then shift's): an
// amount (the effect's param, 0..3: drive, chorus, delay, reverb) or a more value. The echo's time a note length a click.
static const u8 FX_PARAM[8] = {1, 2, 3, 255, 255, 255, 0, 255};   // 255: a more value
static const u8 FX_MORE[8] = {0, 0, 0, dfx::MMorph, dfx::MSpeed, dfx::MTime, 0, dfx::MTilt};   // (John 14 Dec: shift row SPEED TIME DRIVE TONE, each under its own)
// (14 Dec 2026, John: "turning the delay knob, down went fast but up went slow") the unit keeps an effect's knob as a
// word scaled to its range, and reading it back can give one less than the value set: each step up was then partly
// lost while each step down landed. The value last set here is remembered for each knob and used while the unit's
// reading is within one of it, so a click moves one step either way, anywhere on the knob.
static int fx_set_last[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
static u32 fx_set_where = 0xffffffffu;
static void apply_fx_turns(u32 where) {
    const u32 turned = fx_turned;
    if (turned == seen_fx_turned) return;
    seen_fx_turned = turned;
    if (where != fx_set_where) { for (u32 i = 0; i < 8u; ++i) fx_set_last[i] = -1; fx_set_where = where; }
    for (u32 i = 0; i < 8u; ++i) {
        const u32 now = fx_turns[i];
        const i32 d = (i32)(now - seen_fx_turns[i]);
        seen_fx_turns[i] = now;
        if (!d) continue;
        int cur = 50;
        const bool param = FX_PARAM[i] != 255u;
        const u32 idx = FX_MORE[i];
        if (param ? op1f_param_get(&op1f_card_dragonfly, FX_ASK, where, FX_PARAM[i], &cur) != 0
                  : fx_more_get(where, idx, &cur) != 0) continue;
        if (fx_set_last[i] >= 0 && cur - fx_set_last[i] <= 1 && fx_set_last[i] - cur <= 1) cur = fx_set_last[i];
        const int next = df::clampi(cur + d, 0, !param && idx == (u32)dfx::MTime ? 7 : 100);
        if (param) op1f_param_set(&op1f_card_dragonfly, FX_ASK, where, FX_PARAM[i], next);
        else fx_more_set(where, idx, next);
        fx_set_last[i] = next;
    }
}

// The knobs clicked on dragonfly fx's page since the last frame: each back to the preset's value (the one Dragonfly's
// preset knob set), MIX and TONE to the middle; on another sound (no preset of Dragonfly's) to the effect's own start.
static void apply_fx_resets(u32 where) {
    const u32 asks = fx_reset_asks;
    if (!asks) return;
    fx_reset_asks = fx_reset_asks & ~asks;
    int pre = -1;
    fx_more_get(where, dfx::MFor, &pre);
    u8 knobs[4] = {0, 20, 20, 25}, more[dfx::MFor] = {50, 30, 40, 50, 4};   // recipe.json's starts
    if (pre >= 0) {
        const df::FxSet& x = df::kFx[df::preset_index(pre)];
        knobs[0] = x.drive; knobs[1] = x.chorus; knobs[2] = x.delay; knobs[3] = x.reverb;
        more[0] = x.tone; more[1] = x.speed; more[2] = x.repeats; more[3] = x.size; more[4] = x.time;
    }
    for (u32 i = 0; i < 8u; ++i) {
        if (!((asks >> i) & 1u)) continue;
        fx_set_last[i] = -1;
        if (FX_PARAM[i] != 255u) { op1f_param_set(&op1f_card_dragonfly, FX_ASK, where, FX_PARAM[i], knobs[FX_PARAM[i]]); continue; }
        const u32 idx = FX_MORE[i];
        fx_more_set(where, idx, idx < (u32)dfx::MFor ? (int)more[idx] : 50);
    }
}

// The sweep: from Anchor Arp's loop when it plays (a triangle over eight passes: four up, four down), else from an
// eight-bar clock of the frame's milliseconds at the last tempo the engine was handed.
static void work_out_sweep(u32 ms) {
    const AaLink* l = link();
    u32 frac = 0;   // 0..65535 through the eight
    if (l && l->running && l->steps && l->len) {
        const u32 loop = l->steps * l->len, total = loop * 8u;
        const u32 at = (l->loops & 7u) * loop + l->pos * l->len + (l->sub < l->len ? l->sub : 0u);
        frac = df::udiv(at, (total >> 16) + 1u);
    } else {
        u32 bf = beat_frames; if (bf < 2000u) bf = 44100u;
        const u32 bar_ms = df::udiv(bf * 4u, 88u) + 1u;              // frames of 88,200 to milliseconds, near enough
        const u32 cycle = bar_ms * 8u;
        u32 r; df::udivmod(ms, cycle, &r);
        frac = df::udiv(r, (cycle >> 16) + 1u);
    }
    if (frac > 65535u) frac = 65535u;
    sweep_word = frac < 32768u ? frac : 65535u - frac;
}

// ---------------------------------------------------------------- painting

static void reeds(void* c, i32 x0, i32 h, i32 sway, unsigned colour) {
    for (i32 i = 0; i < 9; ++i) {
        const i32 x = x0 + i * 7 + ((i * 7) & 3), hh = (h * (60 + ((i * 37) & 31))) >> 7;
        op1f_paint_line(c, x, WATER_TOP + 3, x + (sway >> 1), WATER_TOP + 3 - (hh >> 1), 2, colour);
        op1f_paint_line(c, x + (sway >> 1), WATER_TOP + 3 - (hh >> 1), x + sway, WATER_TOP + 3 - hh, 2, colour);
        if (!((0x92u >> i) & 1u)) op1f_paint_box(c, x + sway - 2, WATER_TOP + 3 - hh - 2, 5, 11, (i & 1) ? BULRUSH : BULRUSH_DARK);   // a brown head on two stalks in three
    }
}

// ---- fireflies (14 Dec 2026, John: "fireflies that glow with notes", "in background behind the values and labels"):
// sixteen small lights wander behind the scene, drawn first so every label, bar and the dial paint over them. Each
// is always lit dimly and glows brighter and dimmer by itself; a note lights the one nearest its pitch brightly (more with velocity) and the
// rest a little, and the glow fades by half in about 1.5 s. Behind the side columns' labels and bars they stay at three quarters.
// Each is a 3x3 core and a small cross of halo: a few dozen pixels a scene, on the scene the page redraws anyway.
static const unsigned short FF[16][4] = {   // home x, home y, wander speed, phase (tenths of a degree)
    {171, 151, 50, 2793}, {148, 103, 27, 2382}, {356, 153, 44, 769}, {390, 127, 27, 2243}, {431, 171, 26, 2311},
    {297, 87, 43, 843}, {227, 143, 45, 2177}, {98, 134, 48, 1286}, {243, 139, 42, 1856}, {323, 126, 33, 1017},
    {113, 103, 46, 3194}, {39, 111, 26, 2352}, {191, 118, 40, 2027}, {403, 123, 47, 1838}, {278, 116, 43, 299}, {62, 95, 40, 1712}};
static void ff_at(u32 i, u32 t, i32& x, i32& y) {
    const i32 a = (i32)(((t * FF[i][2]) >> 8) & 0x3fffffu) + (i32)FF[i][3];   // one wander in about 18..35 s
    x = (i32)FF[i][0] + ((gfx::sine(a) * 34) >> 10) + ((gfx::sine(a * 7) * 3) >> 10);
    y = (i32)FF[i][1] + ((gfx::cosine(a + (a >> 1)) * 14) >> 10) + ((gfx::sine(a * 5) * 2) >> 10);
}
static void ff_note(u32 t, i32 nx, u32 vel) {
    u32 best = 0; i32 bd = 1 << 30;
    for (u32 i = 0; i < 16u; ++i) { i32 x, y; ff_at(i, t, x, y); const i32 d = x > nx ? x - nx : nx - x; if (d < bd) { bd = d; best = i; } }
    for (u32 i = 0; i < 16u; ++i) {
        const u32 add = i == best ? 150u + vel : (vel >> 2) + 10u;
        st.ff_glow[i] = st.ff_glow[i] + add > 255u ? 255u : st.ff_glow[i] + add;
    }
}
static unsigned ff_colour(u32 hex, u32 l) {   // hex scaled by l (0..255)
    return C(((((hex >> 16) & 0xffu) * l) >> 8) << 16 | ((((hex >> 8) & 0xffu) * l) >> 8) << 8 | (((hex & 0xffu) * l) >> 8));
}
static void fireflies(void* c, u32 t, bool duo = false) {   // (duo: not behind the two names)
    for (u32 i = 0; i < 16u; ++i) {
        i32 x, y; ff_at(i, t, x, y);
        const i32 own = gfx::sine((i32)(((t * (FF[i][2] + 20u)) >> 7) & 0x3fffffu) + (i32)FF[i][3] * 3);   // its own slow blink, 5..8 s
        u32 l = 100u + (own > 0 ? (u32)((own * 80) >> 10) : 0u) + st.ff_glow[i];   // (unit test 14 Dec: seen at idle too) 100..180 idle
        if (l > 255u) l = 255u;
        if ((x < 134 || x > 346) && y > 70) l = (l * 3u) >> 2;   // behind the side columns' labels and bars: three quarters
        if (l < 10u || y < HEAD_H + 4 || y > WATER_TOP - 5) continue;
        if (duo && y > 78 && y < 130 && (x < 206 || x > 262)) continue;
        const unsigned halo = ff_colour(0xb8e070u, (l * 85u) >> 8), core = ff_colour(0xe6f5a0u, l);
        op1f_paint_box(c, x - 3, y - 1, 7, 3, halo); op1f_paint_box(c, x - 1, y - 3, 3, 7, halo);
        op1f_paint_box(c, x - 1, y - 1, 3, 3, core);
    }
}

// How long since a moment marked "at | 1" (so that 0 can mean never). (14 Dec 2026, John: the MORPH labels still
// flickered white and grey as it turned) the scene's clock is the frame's time rounded down to 66 ms, always even, so a
// mark made this frame (t | 1) lay one ahead of it: t - at wrapped to 4 billion, and the frame MORPH moved on drew as
// "not turning" (grey), the frames between as turning (white). A mark ahead of the clock now counts as just now.
static inline u32 since(u32 now, u32 at) { const u32 d = now - at; return d >= 0x80000000u ? 0u : d; }
// (19 Dec 2026, John: "anchor arp" stayed after Anchor Arp's first off) the link plays only while its pulses go on: a running
// flag left set when its clock stopped (no tick came to clear it) counts as stopped half a second after its last pulse
static bool link_live(const AaLink* l, u32 ms) {
    static u32 seen, at;
    if (!l || !l->running) return false;
    if (l->pulses != seen || !at) { seen = l->pulses; at = ms | 1u; }
    return since(ms, at) < 500u;
}

// ---- the night (14 Dec 2026, John: "a crescent moon, and the background a bit lighter closer to the moon"; "a silhouetted
// bird like an owl, or a bat, flying from one side of the screen to the other occasionally"; he picked the moon at the
// right of the dial and the bat). The sky: five flat steps of a cool grey-blue, each a disc about the moon painted as
// row spans (one box per band per row, only the largest disc's area), a little lighter while notes glow. The moon: a
// thin crescent, a lit disc less one shifted towards the dial. The bat: a black silhouette with a faint moonlit rim, three
// wing frames, crossing the scene in about 5 s once every 40 s, only while notes have played in the last 30 s.
enum { MOON_X = 320, MOON_Y = 88, MOON_R = 11 };
static i32 moon_cx = MOON_X;   // (18 Dec 2026) the duo page hangs it mid-screen, clear of the two names; Dragonfly's own page keeps MOON_X
static i32 isqrt(i32 v) {   // the whole square root (no division: bit by bit)
    if (v <= 0) return 0;
    u32 x = (u32)v, r = 0, b = 1u << 30;
    while (b > x) b >>= 2;
    while (b) { if (x >= r + b) { x -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return (i32)r;
}
static const unsigned short SKY_R[5] = {110, 85, 62, 42, 27};
static const unsigned char SKY_L[5] = {9, 14, 19, 25, 31};
static void night_sky(void* c, i32 top = HEAD_H) {   // (top 0: the glow reaches up behind the header)
    u32 glow = 0; for (u32 i = 0; i < 16u; ++i) glow += st.ff_glow[i];
    const u32 lift = glow * 73u > 65535u ? 256u : (glow * 73u) >> 8;   // the notes' glow, 0..256 (all 16 at 255 or so)
    unsigned col[5];
    for (u32 k = 0; k < 5u; ++k) {
        const u32 l = SKY_L[k] + ((SKY_L[k] * lift * 77u) >> 16);   // up to 1.3x
        col[k] = C(((l * 204u) >> 8) << 16 | ((l * 225u) >> 8) << 8 | l);
    }
    for (i32 y = top; y < WATER_TOP; ++y) {
        const i32 dy = y - MOON_Y;
        i32 w[6]; w[5] = -1;
        for (u32 k = 0; k < 5u; ++k) { const i32 r = SKY_R[k]; w[k] = dy * dy <= r * r ? isqrt(r * r - dy * dy) : -1; }
        for (u32 k = 0; k < 5u; ++k) {
            if (w[k] < 0) continue;
            const i32 in = w[k + 1];   // the next disc's half width (-1: none on this row)
            if (in < 0) { op1f_paint_box(c, moon_cx - w[k], y, 2 * w[k] + 1, 1, col[k]); break; }
            op1f_paint_box(c, moon_cx - w[k], y, w[k] - in, 1, col[k]);
            op1f_paint_box(c, moon_cx + in + 1, y, w[k] - in, 1, col[k]);
        }
    }
}
static void moon(void* c) {
    const unsigned lit = C(0xe8e4cf);
    const i32 ix = moon_cx - 6, iy = MOON_Y - 2, ir2 = 127;   // the shadow disc, a hair larger than the moon (radius ~11.3)
    for (i32 dy = -MOON_R; dy <= MOON_R; ++dy) {
        const i32 w = isqrt(MOON_R * MOON_R - dy * dy), y = MOON_Y + dy, ey = y - iy;
        const i32 iw = ey * ey <= ir2 ? isqrt(ir2 - ey * ey) : -1;
        if (iw < 0) { op1f_paint_box(c, moon_cx - w, y, 2 * w + 1, 1, lit); continue; }
        const i32 a = moon_cx - w, b = moon_cx + w, sa = ix - iw, sb = ix + iw;   // lit [a, b] less shadow [sa, sb]
        if (sa > a) op1f_paint_box(c, a, y, (sa < b + 1 ? sa : b + 1) - a, 1, lit);
        if (sb < b) { const i32 from = sb + 1 > a ? sb + 1 : a; op1f_paint_box(c, from, y, b - from + 1, 1, lit); }
    }
}
static void ripple(void* c, i32 x, i32 age) {
    const i32 rx = 10 + ((age * 5) >> 6), ry = 2 + (age >> 7);   // grows to about 120 by 4 wide
    const unsigned col = age < 400 ? BLUE : age < 900 ? SEL : MID;
    i32 px = x + rx, py = WATER_TOP + 14;
    for (i32 k = 1; k <= 16; ++k) {
        const i32 t = k * 225;   // tenths of a degree
        const i32 nx = x + ((rx * gfx::cosine(t)) >> 10), ny = WATER_TOP + 14 + ((ry * gfx::sine(t)) >> 10);
        op1f_paint_line(c, px, py, nx, ny, 1, col);
        px = nx; py = ny;
    }
}

// the bat's wings: up, level, down; 17 pixels wide (bit 16 the left), 8 rows
static const unsigned BAT[3][8] = {
    {0x10001, 0x18003, 0x0e28e, 0x077dc, 0x03ff8, 0x00fe0, 0x007c0, 0x00100},
    {0x00280, 0x00380, 0x1cfe7, 0x1ffff, 0x0fffe, 0x057d4, 0x00100, 0x00000},
    {0x00280, 0x00380, 0x007c0, 0x01ff0, 0x07ffc, 0x0f7de, 0x18383, 0x10101}};
static u32 bat_at, bat_n;
static void bat_rows(void* c, const unsigned* rows, i32 x0, i32 y0, unsigned col) {
    for (i32 r = 0; r < 8; ++r) {
        const i32 y = y0 + r;
        if (y < HEAD_H || y >= WATER_TOP) continue;
        for (i32 b = 0; b < 17; ) {
            if (!((rows[r] >> (16 - b)) & 1u)) { ++b; continue; }
            i32 e = b; while (e < 17 && ((rows[r] >> (16 - e)) & 1u)) ++e;
            op1f_paint_box(c, x0 + b, y, e - b, 1, col);
            b = e;
        }
    }
}
static void bat(void* c, u32 t) {
    if (since(t, bat_at) > 40000u && st.note_at && since(t, st.note_at) < 30000u) { bat_at = t | 1u; ++bat_n; }
    const u32 p = since(t, bat_at);
    if (!bat_at || p >= 5200u) return;
    const i32 run = (i32)((p * 104u) >> 10);   // 0..528 over the flight
    const i32 x = (bat_n & 1u) ? -24 + run : 504 - run;
    const i32 y = 78 + ((10 * gfx::sine((i32)((p * 709u) >> 10))) >> 10) + ((3 * gfx::sine((i32)((t * 4189u) >> 10) & 0x3fffffff)) >> 10) - (i32)((p * 8u * 202u) >> 18);
    static const unsigned char SEQ[4] = {0, 1, 2, 1};
    const unsigned* f = BAT[SEQ[((p * 771u) >> 16) & 3u]];
    const unsigned rim = C(0x3e4450);
    bat_rows(c, f, x, y - 1, rim); bat_rows(c, f, x - 1, y, rim); bat_rows(c, f, x + 1, y, rim);
    bat_rows(c, f, x, y, BLACK);
}


// ---- the frog and the fish (14 Dec 2026, John: "a frog jumping from behind the right hand reeds and landing with a
// splash in the water before disappearing. Also a fish poking its head out of the water. With water ripples"): like
// the bat, only while notes have played in the last 30 s; the frog every 47 s, the fish every 29 s. Each draws its own
// ripples from its own clock, so nothing is stored per picture.
static const unsigned FROG_SIT[7] = {0x18c, 0x3fe, 0x7ff, 0x7ff, 0x3fe, 0x6fb, 0x401};                 // 11 wide
static const unsigned FROG_LEAP[7] = {0x3000, 0x7c00, 0x3fc0, 0x1ff0, 0x0fee, 0x041f, 0x0801};          // 15 wide, head left
static const unsigned FISH_HEAD[12] = {0x0800, 0x1c00, 0x1e00, 0x3f00, 0x3f80, 0x1fe0, 0x1ff0, 0x0ffc, 0x0ffe, 0x07ff, 0x07ff, 0x03ff};   // 14 wide: a tapered snout, up-left
static u32 frog_at, fish_at, fish_n;
static void sprite(void* c, const unsigned* rows, i32 w, i32 n, i32 x0, i32 y0, i32 y_end, unsigned col, i32 sc = 1) {
    for (i32 r = 0; r < n; ++r) {
        for (i32 b = 0; b < w; ) {
            if (!((rows[r] >> (w - 1 - b)) & 1u)) { ++b; continue; }
            i32 e = b; while (e < w && ((rows[r] >> (w - 1 - e)) & 1u)) ++e;
            for (i32 k = 0; k < sc; ++k) {
                const i32 y = y0 + r * sc + k;
                if (y >= HEAD_H && y < y_end) op1f_paint_box(c, x0 + b * sc, y, (e - b) * sc, 1, col);
            }
            b = e;
        }
    }
}
static bool lively(u32 t) { return st.note_at && since(t, st.note_at) < 30000u; }
// drawn after the water and before the right-hand reeds, so the frog starts behind them
static void frog(void* c, u32 t) {
    if (since(t, frog_at) > 47000u && lively(t) && since(t, fish_at) > 4000u) frog_at = t | 1u;
    const u32 p = since(t, frog_at);
    if (!frog_at || p >= 2800u) return;
    const unsigned body = C(0x6aa83e), eye = C(0xf0f0a0);
    enum { X0 = 414, LAND = 340, LEAP_AT = 700, LEAP_MS = 1000 };
    if (p < (u32)LEAP_AT) {   // peeking out from the reeds' edge, then a crouch
        const i32 dip = p > 500u ? 1 : 0;
        sprite(c, FROG_SIT, 11, 7, X0, WATER_TOP - 13 + dip * 2, WATER_TOP + 1, body, 2);
        op1f_paint_box(c, X0 + 4, WATER_TOP - 13 + dip * 2, 2, 2, eye);
        return;
    }
    const i32 q = (i32)p - LEAP_AT;
    if (q < LEAP_MS) {        // the leap: up and out to the left, and down into the water
        const i32 u = (i32)df::udiv((u32)q * 1024u, (u32)LEAP_MS);          // 0..1024 along the leap
        const i32 x = X0 - (((X0 - LAND) * u) >> 10);
        const i32 y = WATER_TOP - 13 + ((u * 16) >> 10) - ((168 * u * (1024 - u)) >> 20);   // 42 px high at the top
        sprite(c, FROG_LEAP, 15, 7, x, y, WATER_TOP + 1, body, 2);
        op1f_paint_box(c, x + 2, y, 2, 2, eye);
        return;
    }
    const i32 a = q - LEAP_MS;   // in: the splash, then the rings
    if (a < 1400) ripple(c, LAND + 8, a);
    if (a > 300 && a < 1700) ripple(c, LAND + 8, a - 300);
    if (a < 480) {
        static const signed char DROP[7][2] = {{-11, 10}, {-7, 15}, {-3, 18}, {0, 20}, {4, 17}, {8, 14}, {12, 9}};   // across, up (px)
        const i32 v = 480 - a;
        for (u32 d = 0; d < 7u; ++d) {
            const i32 dx = LAND + 8 + ((DROP[d][0] * a) >> 8), dy = WATER_TOP + 1 - ((DROP[d][1] * a * v) >> 16);
            op1f_paint_box(c, dx, dy, 2, 2, a < 240 ? WHITE : BLUE);
        }
    }
}
static void fish(void* c, u32 t) {
    if (since(t, fish_at) > 29000u && lively(t) && since(t, frog_at) > 4000u) { fish_at = t | 1u; ++fish_n; }
    const u32 p = since(t, fish_at);
    if (!fish_at || p >= 2900u) return;
    const i32 x = (fish_n & 1u) ? 318 : 374;   // clear of the MORPH dial's pointer
    // up for half a second, a look round for nearly a second, a bubble, then down; small rings as it breaks the water and leaves
    const i32 up = p < 500u ? (i32)df::udiv(p * 18u, 500u) : p < 1400u ? 18 : p < 1800u ? 18 - (i32)df::udiv((p - 1400u) * 18u, 400u) : -1;
    if (up > 0) {   // (John 15 Dec: "more like a classic fish head") a profile: snout and mouth, a round eye, the gill's curve
        const i32 y0 = WATER_TOP + 2 - up;
        sprite(c, FISH_HEAD, 14, 12, x, y0, WATER_TOP + 1, C(0x8fb0c4), 2);
        const unsigned back = C(0x5f7f94), belly = C(0xc8dce6), gill = C(0x3e5566);
        const i32 wl = WATER_TOP - 1;   // the marks stop at the water line, as the head does
        if (y0 + 4 < wl) op1f_paint_line(c, x + 7, y0 + 1, x + 7 + (((df::clampi(y0 + 18, 0, wl) - y0 - 1) * 19) >> 4), df::clampi(y0 + 18, 0, wl), 2, back);   // the darker back
        if (y0 + 14 < wl) op1f_paint_line(c, x + 3, y0 + 12, x + 3 + (((df::clampi(y0 + 20, 0, wl) - y0 - 12) * 3) >> 2), df::clampi(y0 + 20, 0, wl), 2, belly);   // the pale throat
        if (y0 + 9 < wl) op1f_paint_line(c, x + 0, y0 + 8, x + 5, y0 + 10, 1, gill);                    // the mouth
        if (y0 + 10 < wl) { op1f_paint_box(c, x + 8, y0 + 6, 4, 4, WHITE); op1f_paint_box(c, x + 9, y0 + 7, 2, 2, BLACK); }   // the eye
        if (y0 + 14 < wl) { op1f_paint_line(c, x + 18, y0 + 9, x + 15, y0 + 14, 2, gill); op1f_paint_line(c, x + 15, y0 + 14, x + 15, df::clampi(y0 + 20, 0, wl), 2, gill); }
    }
    if (p < 2400u) ripple(c, x + 14, (i32)(p >> 1));
    if (p >= 1500u) ripple(c, x + 14, (i32)((p - 1500u) >> 1));
    if (p >= 900u && p < 1700u) {   // a bubble from its mouth, rising
        const i32 b = (i32)p - 900;
        const i32 by = WATER_TOP - 22 - (b >> 4), bx = x + 1;
        op1f_paint_line(c, bx, by, bx + 2, by, 1, BLUE); op1f_paint_line(c, bx, by - 4, bx + 2, by - 4, 1, BLUE);
        op1f_paint_line(c, bx - 1, by - 3, bx - 1, by - 1, 1, BLUE); op1f_paint_line(c, bx + 3, by - 3, bx + 3, by - 1, 1, BLUE);
    }
}


// ---- the duo's night (18 Dec 2026, John: "liven up the dd swamp view, it's mainly black and static"): twinkling stars and,
// while notes play, a shooting star now and then; a far bank with a few pines; the moon's shimmer on the water; lily pads,
// one in flower, rocking on the ripples; and the full page's fireflies, bat, fish and frog. Stars stay clear of the names.
static unsigned blend(unsigned a, unsigned b, i32 part);
static const unsigned short STAR[26][3] = {   // x, y, phase (tenths of a degree)
    {22, 70, 100}, {58, 66, 900}, {96, 72, 1700}, {140, 66, 2500}, {176, 76, 300}, {214, 68, 1300}, {252, 74, 2100},
    {286, 66, 2900}, {330, 70, 500}, {372, 66, 1500}, {408, 74, 2300}, {446, 68, 3100}, {40, 150, 700}, {84, 166, 1900},
    {128, 158, 2700}, {170, 170, 1100}, {208, 150, 3300}, {250, 164, 200}, {362, 172, 1000}, {398, 156, 2200},
    {440, 166, 2800}, {464, 128, 600}, {12, 112, 1400}, {300, 134, 3000}, {236, 112, 2400}, {188, 92, 1800}};
static void stars(void* c, u32 t) {
    for (u32 i = 0; i < 26u; ++i) {
        const i32 x = (i32)STAR[i][0], y = (i32)STAR[i][1];
        if (y > 78 && y < 130 && (x < 206 || x > 262)) continue;
        const u32 l = 40u + (u32)(((gfx::sine((i32)(((t * (46u + (i & 7u) * 7u)) >> 6) & 0x3fffffu) + (i32)STAR[i][2]) + 1024) * 200) >> 11);   // 40..240, a twinkle every 2 to 5 s (18 Dec 2026, John)
        op1f_paint_box(c, x, y, 2, 2, ff_colour(0xcfe0ffu, l));
        if (l > 170u) {
            const unsigned arm = ff_colour(0xcfe0ffu, l >> 2);
            op1f_paint_box(c, x - 2, y, 6, 1, arm); op1f_paint_box(c, x, y - 2, 1, 6, arm);
        }
    }
}
// (19 Dec 2026) the old duo page's shooting star, far bank, moon shimmer and lily pads went with it: the swamp (swamp.h) has its own.

// ---- two dragonflies for the duo (18 Dec 2026, John: "maybe two dragonflies interacting for duo?"): the bass one, blue,
// and the melody one, ochre, chase each other round a loop in the middle of the page. A note of a part sends its
// dragonfly darting in towards the other (back out over about a third of a second), brighter and quicker winged; when
// both have played just now, a spark where they meet.
static u32 duo_bass_at, duo_mel_at;
static void duo_fly(void* c, i32 cx, i32 cy, i32 a, i32 flap, unsigned wing, unsigned body, unsigned head) {
    const i32 sn = gfx::sine(a), cs = gfx::cosine(a);
    auto px = [&](i32 x, i32 y) { x = (x * 11) >> 4; y = (y * 11) >> 4; return cx + ((x * cs - y * sn) >> 10); };
    auto py = [&](i32 x, i32 y) { x = (x * 11) >> 4; y = (y * 11) >> 4; return cy + ((x * sn + y * cs) >> 10); };
    auto seg = [&](i32 x0, i32 y0, i32 x1, i32 y1, i32 w, unsigned col) { op1f_paint_line(c, px(x0, y0), py(x0, y0), px(x1, y1), py(x1, y1), w, col); };
    seg(-2, -18, -23, -21 - flap, 4, wing); seg(2, -18, 23, -21 - flap, 4, wing);
    seg(-2, -12, -18, -11 + (flap >> 1), 3, wing); seg(2, -12, 18, -11 + (flap >> 1), 3, wing);
    seg(0, -10, 0, 12, 3, body); seg(0, -21, 0, -10, 5, body); seg(0, -28, 0, -22, 6, head);
}
static void duo_flies(void* c, u32 t) {
    const i32 cx = 232, cy = 144, rx = 72, ry = 20;
    const i32 th = (i32)(((t * 410u) >> 10) & 0x3fffffu);   // one lap in about 9 s
    i32 fx[2], fy[2];
    for (i32 k = 0; k < 2; ++k) {
        const u32 at = k ? duo_mel_at : duo_bass_at, since_note = since(t, at);
        const i32 dart = at && since_note < 360u ? 1024 - (i32)((since_note * 2913u) >> 10) : 0;   // 1024 at the note, 0 after about 0.35 s
        const i32 d = dart > 0 ? dart : 0;
        const i32 ang = th + k * 1800;   // opposite sides of the loop
        const i32 sc = 1024 - ((d * 380) >> 10);   // darts inwards by up to 40 per cent
        fx[k] = cx + ((((rx * gfx::cosine(ang)) >> 10) * sc) >> 10);
        fy[k] = cy + ((((ry * gfx::sine(ang)) >> 10) * sc) >> 10) + (k ? -14 : 12) + (gfx::sine((i32)(((t * 3u) + (u32)k * 700u) & 0x3fffffu)) >> 8);
        const bool lit = d > 0;
        const i32 flap = ((gfx::sine((i32)((t * (k ? 72u : 52u)) & 0x3fffffffu)) + 1024) >> 9) + (lit ? 1 : 0);
        const unsigned role = k ? KNOB[1] : KNOB[0];
        duo_fly(c, fx[k], fy[k], ang + 1800, flap, lit ? blend(role, WHITE, 5) : role, blend(BLACK, role, 12), lit ? WHITE : ORANGE);
    }
    if (duo_bass_at && duo_mel_at && since(t, duo_bass_at) < 420u && since(t, duo_mel_at) < 420u) {   // both just played: a spark between them
        const i32 mx = (fx[0] + fx[1]) >> 1, my = (fy[0] + fy[1]) >> 1;
        op1f_paint_line(c, mx - 7, my, mx + 7, my, 2, WHITE); op1f_paint_line(c, mx, my - 7, mx, my + 7, 2, WHITE);
        op1f_paint_line(c, mx - 5, my - 5, mx + 5, my + 5, 1, WHITE); op1f_paint_line(c, mx - 5, my + 5, mx + 5, my - 5, 1, WHITE);
    }
}

// ---- the knobs, drawn like hardware: a filter scope for cutoff and resonance, an LED ring for morph, a marker on a line
// for pan; each column is 120 wide with its name above, its value below.

// The filter scope's kind for a preset's filter response (fmode 0..100): low-pass, band-pass, high-pass.
static u32 curve_kind(u32 fmode) { return fmode < 34u ? 0u : fmode < 67u ? 1u : 2u; }

// Eleven LEDs in an arc from lower left to lower right: the top one is the middle; to the right they light for more,
// to the left for less.
// Eleven LEDs in an arc from lower left to lower right: the top one is the middle; to the right they light for more,
// to the left for less. Each stands for 10 steps, and the one being reached glows part way, so every step shows.
static unsigned shade(unsigned colour, i32 part) {   // colour at part/16 over DIM
    const i32 r0 = (DIM >> 11) & 31, g0 = (DIM >> 5) & 63, b0 = DIM & 31;
    const i32 r1 = (colour >> 11) & 31, g1 = (colour >> 5) & 63, b1 = colour & 31;
    return ((unsigned)(r0 + (((r1 - r0) * part) >> 4)) << 11) | ((unsigned)(g0 + (((g1 - g0) * part) >> 4)) << 5) | (unsigned)(b0 + (((b1 - b0) * part) >> 4));
}

// ---- MORPH as a super knob: a big lit dial in the middle of the page (the Yamaha Montage's Super Knob was the model).
// Its ring of 27 lights spans 270 degrees, cool blue to the left, violet at the top, warm orange to the right, lit from
// the top towards the side it is turned; the pointer and the number inside follow the knob (and the LFO's moves, as
// heard). Left and right of it, what it moves for this preset: each setting's name with a bar from its middle, how far
// and which way MORPH has taken it now, full length at the knob's end.

enum { DIAL_X = 240, DIAL_Y = 128, DIAL_R = 54, DIAL_LEDS = 13 };   // 13 lights a side and one at the top

static unsigned blend(unsigned a, unsigned b, i32 part) {   // a to b, part/16
    const i32 r0 = (a >> 11) & 31, g0 = (a >> 5) & 63, b0 = a & 31;
    const i32 r1 = (b >> 11) & 31, g1 = (b >> 5) & 63, b1 = b & 31;
    return ((unsigned)(r0 + (((r1 - r0) * part) >> 4)) << 11) | ((unsigned)(g0 + (((g1 - g0) * part) >> 4)) << 5) | (unsigned)(b0 + (((b1 - b0) * part) >> 4));
}
// The colour of the light j (-13..13): blue at the far left, violet at the top, orange at the far right.
static unsigned dial_colour(i32 j) {
    const i32 k = j < 0 ? -j : j, part = (k * 16 * 79) >> 10;   // k * 16 / 13
    return blend(WING, j < 0 ? BLUE : WARM, part > 16 ? 16 : part);
}
// pulse: 0..16, how bright the beat's glow is now (16 on the beat, fading through it)
static void big_dial(void* c, i32 off, i32 pulse, unsigned knob = KNOB[3], bool disc = true, const char* name = "MORPH") {
    const i32 a = off < 0 ? -off : off;
    // the position markers outside the lights: long at the ends and the middle, short at the quarters
    for (i32 q = -4; q <= 4; ++q) {
        const i32 t = q * 338;   // 135 degrees in four steps a side
        const i32 r0 = DIAL_R + 8, r1 = DIAL_R + ((q & 1) ? 12 : 16);
        op1f_paint_line(c, DIAL_X + ((r0 * gfx::sine(t)) >> 10), DIAL_Y - ((r0 * gfx::cosine(t)) >> 10),
                        DIAL_X + ((r1 * gfx::sine(t)) >> 10), DIAL_Y - ((r1 * gfx::cosine(t)) >> 10), 2, q == 0 ? GREY : MID);
    }
    for (i32 j = -DIAL_LEDS; j <= DIAL_LEDS; ++j) {
        const i32 t = j * 104;   // tenths of a degree from the top: 13 lights to 135 degrees
        const i32 x = DIAL_X + ((DIAL_R * gfx::sine(t)) >> 10), y = DIAL_Y - ((DIAL_R * gfx::cosine(t)) >> 10);
        unsigned col = DIM;
        if (j == 0) col = off == 0 ? WHITE : dial_colour(0);
        else if (off != 0 && (j > 0) == (off > 0)) {
            const i32 k = j < 0 ? -j : j;
            const i32 fill = a * 13 - (k - 1) * 50;   // how far into this light (50 is all of it)
            if (fill >= 50) col = blend(blend(DIM, dial_colour(j), 11), dial_colour(j), 5 + (pulse * 11 >> 4));   // lit lights breathe with the beat
            else if (fill > 0) col = blend(DIM, dial_colour(j), 3 + ((fill * 13 * 41) >> 11));
        }
        op1f_paint_box(c, x - 4, y - 4, 8, 8, col);
    }
    // the knob's body: a ring of strokes that glows on the beat in the colour MORPH has reached, and the pointer
    const unsigned body = blend(MID, off ? dial_colour((off * 13 * 41) >> 11) : WING, pulse);
    // the knob's face behind the dragonfly: a dark disc tinted with MORPH's colour and a grille of dots, like a
    // speaker's, lighter towards the middle
    const unsigned tint = off ? dial_colour((off * 13 * 41) >> 11) : WING;
    gfx::ellipse(c, DIAL_X * 16, DIAL_Y * 16, 36 * 16, 36 * 16, 0, blend(BLACK, tint, 3));   // (14 Dec, John: a bit brighter, and pulsing with the ring; was 2, dots 6/5/4, now 6..9 on the beat)
    for (i32 gy = -30; gy <= 30; gy += 6)
        for (i32 gx = -30; gx <= 30; gx += 6) {
            const i32 r2 = gx * gx + gy * gy;
            if (r2 > 33 * 33) continue;
            op1f_paint_box(c, DIAL_X + gx - 1, DIAL_Y + gy - 1, 2, 2, blend(BLACK, tint, (r2 < 15 * 15 ? 8 : r2 < 25 * 25 ? 7 : 6) + ((pulse * 3) >> 4)));   // (John) the grille glows with the ring's beat
        }
    i32 px = DIAL_X, py = DIAL_Y - 38;
    for (i32 k = 1; k <= 24; ++k) {
        const i32 t = k * 150;
        const i32 nx = DIAL_X + ((38 * gfx::sine(t)) >> 10), ny = DIAL_Y - ((38 * gfx::cosine(t)) >> 10);
        op1f_paint_line(c, px, py, nx, ny, 3, body);
        px = nx; py = ny;
    }
    // no pointer of its own: the dragonfly in the middle turns with the knob (perch)
    if (disc) {   // (19 Dec 2026, John: "orange disc should come before the morph word") the knob's disc, then the word, centred together
        const i32 w = gfx::width(aa::kInter10, name), left = DIAL_X - ((w + 16) >> 1);   // disc 10 + gap 6 + word
        gfx::ellipse(c, (left + 5) * 16, (DIAL_Y + 48) * 16, 5 * 16, 5 * 16, 0, knob);
        gfx::text(c, aa::kInter10, left + 16, DIAL_Y + 52, name, knob);
    } else gfx::text_centre(c, aa::kInter10, DIAL_X, DIAL_Y + 52, name, knob);
}
#ifdef OP1F_HOST
static void host_label(u32 i, bool white);
#endif
// What MORPH moves: a name, where it stands now and how far it goes at the right end (for the bar's scale).
struct Assign { const char* name; i32 now, full; };
static void assigns(void* c, const Assign* as, u32 n, bool turning) {
    const u32 split = n > 4u ? 4u : (n + 1u) >> 1;   // up to four a side; a short list shared out
    for (u32 i = 0; i < n && i < 8u; ++i) {
        const bool right = i >= split;
        const i32 x0 = right ? 352 : 18, y = 84 + (i32)(right ? i - split : i) * 26;
        // (14 Dec 2026, John: the labels flickered white and grey as MORPH turned) white while MORPH turns for every
        // setting it moves at all, not by where it stands this frame (a small move rounds to 0 now and then)
        const bool moves = as[i].full != 0;
        gfx::text(c, aa::kInter10, x0, y, as[i].name, turning && moves ? WHITE : GREY);
#ifdef OP1F_HOST
        host_label(i, turning && moves);   // (tests/page_shot.cpp: each label's colour, frame by frame)
#endif
        const i32 mid = x0 + 55;
        op1f_paint_line(c, x0, y + 8, x0 + 110, y + 8, 2, DIM);
        op1f_paint_box(c, mid - 1, y + 3, 2, 11, MID);
        const i32 full = as[i].full < 0 ? -as[i].full : as[i].full;
        const i32 w = full ? df::clampi(gfx::sdiv(as[i].now * 54, full), -54, 54) : 0;
        const unsigned col = turning ? (w > 0 ? WARM : BLUE) : blend(DIM, w > 0 ? WARM : BLUE, 11);   // bright while MORPH turns
        if (w > 0) op1f_paint_box(c, mid + 1, y + 5, w, 7, col);
        else if (w < 0) op1f_paint_box(c, mid + w - 1, y + 5, -w, 7, col);
    }
}
// The preset's own: its morph's eight biggest moves, biggest first.
static u32 synth_assigns(u32 cur, i32 mm, Assign* out) {
    const df::Morph& m = df::kMorphs[cur];
    static const char* const NAMES[12] = {"cutoff", "filter env", "env time", "length", "detune", "width", "fm",
                                          "sync", "fold", "drive", "wobble", "sub"};
    const i32 amt[12] = {m.cut, m.env, m.fdec, m.adec, m.det, m.pw, m.fmi, m.sync, m.fold, m.drive, m.wob, m.sub};
    u32 n = 0; u32 used = 0;
    for (u32 k = 0; k < 8u; ++k) {
        i32 best = -1, bv = 0;
        for (u32 i = 0; i < 12u; ++i) {
            const i32 v = amt[i] < 0 ? -amt[i] : amt[i];
            if (!((used >> i) & 1u) && v > bv) { bv = v; best = (i32)i; }
        }
        if (best < 0) break;
        used |= 1u << best;
        out[n].name = NAMES[best]; out[n].full = amt[best]; out[n].now = df::morphed_at(m, (u32)best, amt[best], mm);
        ++n;
    }
    return n;
}

// The filter scope, under CUTOFF and RESONANCE: the filter's response as a row of LED columns, 24 to 130 semitones
// left to right. CUTOFF slides the corner (an ochre mark under the floor shows where the knob sets it); RESONANCE
// raises the peak, lit in the resonance knob's colour. Each note kicks the corner up by the preset's filter envelope and
// it falls back at the envelope's own rate, so the scope moves with the sound. Columns of 4-pixel segments, no smoothed
// shapes: a few hundred boxes, and only while something moves.
static const unsigned short kHalfLife[11] = {2, 4, 9, 20, 43, 93, 198, 423, 905, 1932, 4140};   // ms, fdec 0, 10 .. 100
static i32 env_level(u32 ms, i32 fdec) {   // 256 at a note, halving each half-life
    if (!st.note_at) return 0;
    const u32 dt = since(ms, st.note_at);
    const i32 f = df::clampi(fdec, 0, 100), k = (f * 205) >> 11, part = f - k * 10;
    const u32 hl = (u32)(kHalfLife[k] + (((i32)kHalfLife[k < 10 ? k + 1 : 10] - (i32)kHalfLife[k]) * part * 205 >> 11)) + 1u;
    if (dt > hl * 9u) return 0;
    const u32 n = df::udiv(dt * 16u, hl), whole = n >> 4, frac = n & 15u;
    const i32 a = 256 >> whole;
    return a - ((a * (i32)frac) >> 5);
}
static const unsigned UNLIT = C(0x161616), LABEL = C(0x6c7680);   // an LED that is off; the pond's small words
enum { SC_L = 114, SC_COLS = 51, SC_STEP = 5, SC_FLOOR = 44, SC_TOP = 0, SC_FLAT = 20 };   // 11 rows: the pass band (5) and the whole resonance peak (up to 23 px more) fit
static i32 scope_live(const df::Shape& sh, u32 ms) {   // the corner as heard now, in semitones
    return (sh.cut8 + ((sh.env8 * env_level(ms, sh.fdec)) >> 8)) >> 8;
}
static void scope(void* c, const df::Shape& sh, u32 ms, u32 pi) {
    const u32 kind = curve_kind(sh.p->fmode);
    const i32 corner = scope_live(sh, ms), set = sh.cut8 >> 8;
    // the axis is the preset's own: the CUTOFF knob's whole travel (36 semitones either way of the preset's cutoff) runs
    // the scope's width but seven columns at each end (room for the peak and the start of the roll-off), and the scope
    // stands evenly over the MORPH dial: in the middle the corner is over the dial, at the top the pass band fills it. Each note's filter envelope throws the corner right of where the knob sets it
    // (14 Dec 2026, John: BRIGHTNESS's far left should touch the left edge, with two columns still lit) the axis starts
    // two semitones (one column) under where BRIGHTNESS's far left puts the corner: 36 semitones under the preset's
    // cutoff, or MIDI 28 when that is nearer (synth.h). An arp's CUTOFF keeps the old axis (50 under).
    const i32 travel = df::clampi((i32)sh.p->cut - 28, 0, 36);
    const i32 base = sh.arp ? (i32)sh.p->cut - 50 : (i32)sh.p->cut - travel - 2;
    // (14 Dec 2026, John: "timbre turned right up, is the white indicator getting cut off again?") the top row is under
    // the screen's edge on the unit: the scope stops a row short of it, and the peak is scaled to the room left over the
    // flat (a band-pass's hill too), so the whole peak shows at full resonance
    const i32 room = SC_FLOOR - SC_TOP - 4, span = room - SC_FLAT - (kind == 1u ? 4 : 0);   // 20 (16) pixels for the whole peak
    // (14 Dec 2026, John: "timbre is only 2 white pixels tall, but it can go to three") an arp's RESONANCE reaches 100; a
    // macro preset's TIMBRE reaches its own top (the preset's resonance + 3/5 of TIMBRE's reach), so the peak is drawn
    // against that top: TIMBRE's far right fills the room as RESONANCE's does
    const i32 top = sh.arp ? 100 : df::clampi((i32)sh.p->res + df::sdiv((i32)((50u * (u32)df::kTimbre[pi < (u32)df::kPresetCount ? pi : 0u]) >> 4) * 3, 5u), 1, 100);
    const i32 peak = df::clampi(df::sdiv(sh.res * span, (u32)top), 0, span);
    const i32 fall = sh.p->poles == 4 ? 3 : 2;                   // pixels a semitone past the corner (x 2 / 4)
    for (i32 i = 0; i < SC_COLS; ++i) {
        const i32 semi = base + (i << 1);                         // 2 semitones a column
        const i32 d = semi - corner, ad = d < 0 ? -d : d;
        i32 h;
        if (kind == 1u) h = SC_FLAT + 4 - ((ad * fall) >> 1);                          // band: a hill at the corner
        else if ((kind == 2u ? -d : d) <= 0) h = SC_FLAT;                              // the pass band
        else h = SC_FLAT - ((ad * fall) >> 1);                                         // the slope past it
        const i32 bump = ad < 6 ? (peak * (6 - ad) * 43) >> 8 : 0;                    // the resonance, six semitones wide
        h = df::clampi(h + bump, 0, room);
        const i32 x = SC_L + i * SC_STEP;
        const unsigned col = bump > 3 ? KNOB[2] : (h >= SC_FLAT - 1 ? KNOB[1] : (h > 6 ? shade(KNOB[1], 9) : MID));
        op1f_paint_box(c, x, SC_FLOOR + 1, 3, 1, DIM);           // the floor, a dot a column
        for (i32 y = 0; y + 3 <= room; y += 4)                    // lit to the response, the rest unlit: the scope's
            op1f_paint_box(c, x, SC_FLOOR - y - 3, 3, 3, y + 3 <= h ? col : UNLIT);   // whole span shows, either side of the dial
    }
    // where the knob sets the corner: an ochre mark under the floor
    const i32 mx = SC_L + df::clampi((((set - base) * SC_STEP) >> 1), 0, (SC_COLS - 1) * SC_STEP) + 1;
    op1f_paint_box(c, mx - 3, SC_FLOOR + 3, 7, 2, KNOB[1]);
}
static void header(void* c, u32 where, bool shift, u32 ms) {
    i32 v[df::PCount];
    for (u32 i = 0; i < (u32)df::PCount; ++i) { int t = 50; op1f_param_heard(&op1f_card_dragonfly, ASK, where, i, &t); v[i] = t; }
    v[df::PPreset] = (i32)preset_at(where, true);
    df::Shape sh; df::shape_of(v, sh);
    if (!shift) {   // the first row: CUTOFF left of the scope and RESONANCE right of it, their discs at the screen's
        // edges, level with the scope's middle; under CUTOFF the hint for dragonfly fx, under RESONANCE
        // Anchor Arp's loop
        const i32 ly = ((SC_FLOOR - SC_FLAT + 1 + SC_FLOOR) >> 1) + 5;   // the labels centred on the scope's ochre pass band (y 19..38), the discs level with their letters
        gfx::ellipse(c, 11 * 16, (ly - 5) * 16, 5 * 16, 5 * 16, 0, KNOB[1]);
        gfx::text(c, aa::kInter13, 22, ly, sh.arp ? "CUTOFF" : "BRIGHTNESS", KNOB[1]);
        gfx::ellipse(c, (SCREEN_W - 11) * 16, (ly - 5) * 16, 5 * 16, 5 * 16, 0, KNOB[2]);
        gfx::text_right(c, aa::kInter13, SCREEN_W - 22, ly, sh.arp ? "RESONANCE" : "TIMBRE", KNOB[2]);
        scope(c, sh, ms, (u32)v[df::PPreset]);
        const AaLink* l = link();
        if (link_live(l, ms)) {
            const u32 steps = l->steps > 32u ? 32u : l->steps;
            for (u32 i = 0; i < steps; ++i)
                op1f_paint_box(c, SCREEN_W - 101 + (i32)(i & 15u) * 6, 44 + (i32)(i >> 4) * 6, 4, 4, i == l->pos ? ORANGE : ((i & 3u) ? DIM : MID));
            gfx::text_right(c, aa::kInter10, SCREEN_W - 6, 59, "anchor arp", REED_HI);
        }
        if (!st.fx_here) gfx::text(c, aa::kInter13, 6, 60, "load dfly fx", WHITE);   // (John 14 Dec: plainer, larger, lower)
        return;
    }
    for (u32 k = 0; k < 4; ++k) {
        const u32 slot = (shift ? 4u : 0u) + k;
        const i32 mid = 240 + 100 * ((i32)k - 2);   // the shift row centred on the screen, ACCENT in the middle
        const unsigned col = KNOB[k];
        const i32 off = v[slot] - 50;
        if (slot == (u32)df::PSplit) {   // the genre is on the pond now: here Anchor Arp's loop (at the right)
            const AaLink* l = link();
            if (link_live(l, ms)) {
                const u32 steps = l->steps > 32u ? 32u : l->steps;
                for (u32 i = 0; i < steps; ++i)
                    op1f_paint_box(c, SCREEN_W - 85 + (i32)(i & 15u) * 5, 44 + (i32)(i >> 4) * 6, 3, 3, i == l->pos ? ORANGE : ((i & 3u) ? DIM : MID));
                gfx::text_right(c, aa::kInter10, SCREEN_W - 6, 59, "anchor arp", REED_HI);
            }
            continue;
        }
        gfx::text_centre(c, aa::kInter13, mid, 15, (sh.arp ? ARP_TITLES : TITLES)[slot], col);
        switch (slot + (sh.arp && (slot == (u32)df::PSweep || slot == (u32)df::PAccent) ? 100u : 0u)
                     + (!sh.arp && slot == (u32)df::PPan ? 200u : 0u)) {
            case df::PPan + 200: {      // WIDTH: the stereo image as LED columns, one in the middle (mono) to the whole row
                // (twice the preset's own); the lowest LEDs only in the middle three, where the bass stays
                const i32 half = 1 + (((off + 50) * 328 + 2048) >> 12);   // columns either side of the middle, 1..9 (5 as made)
                for (i32 i = 0; i < 17; ++i) {
                    const i32 d = i < 8 ? 8 - i : i - 8, x = mid - 42 + i * 5;
                    for (i32 y = 0; y + 3 <= 20; y += 4) {
                        const bool lit = d < half && (y > 0 || d <= 1);
                        op1f_paint_box(c, x, 44 - y - 3, 3, 3, lit ? (off == 0 ? GREY : col) : UNLIT);
                    }
                }
                break;
            }
            case df::PSweep + 100: {    // LED columns rising and falling, like the scope: the taller, the further the filter travels
                const i32 hmax = 3 + ((sh.sweep * 5) >> 5);       // 3 .. 18 pixels
                for (i32 i = 0; i < 17; ++i) {
                    const i32 tri = 8 - (i < 8 ? 8 - i : i - 8), h = (hmax * tri) >> 3, x = mid - 42 + i * 5;
                    for (i32 y = 0; y + 3 <= 20; y += 4)
                        op1f_paint_box(c, x, 44 - y - 3, 3, 3, y + 3 <= h ? (h - y > 3 ? col : shade(col, 10)) : UNLIT);
                }
                break;
            }
            case df::PAccent + 100: {   // three hits as LED columns that grow with the accent, the last (a ratchet or jump) most
                const i32 h1 = 3 + ((sh.accent * 7) >> 7), h3 = 3 + ((sh.accent * 5) >> 5);   // to 8 and 18 pixels of 20
                const i32 hs[3] = {h1, h1, h3};
                for (i32 k2 = 0; k2 < 3; ++k2)
                    for (i32 cc = 0; cc < 3; ++cc) {
                        const i32 x = mid - 28 + k2 * 22 + cc * 5;
                        for (i32 y = 0; y + 3 <= 20; y += 4)
                            op1f_paint_box(c, x, 44 - y - 3, 3, 3, y + 3 <= hs[k2] ? (k2 == 2 ? col : (sh.accent ? MID : DIM)) : UNLIT);
                    }
                break;
            }
            case df::PSweep: {    // TIME: the note's shape as LED columns, its rise and fall, longer to the right
                const i32 len = 5 + df::sdiv((off + 50) * 12, 100);        // 5 .. 17 columns
                const i32 at = sh.aatk ? 1 + (sh.aatk >> 4) : 0;      // the rise
                for (i32 i = 0; i < 17; ++i) {
                    const i32 x = mid - 42 + i * 5;
                    i32 h = i < at ? df::sdiv(18 * (i + 1), (u32)(at + 1)) : i < len ? 18 - df::sdiv(18 * (i - at), (u32)(len - at + 1)) : 0;
                    for (i32 y = 0; y + 3 <= 20; y += 4)
                        op1f_paint_box(c, x, 44 - y - 3, 3, 3, h > 0 && y + 3 <= h ? (h - y > 3 ? col : shade(col, 10)) : UNLIT);
                }
                break;
            }
            case df::PAccent: {   // MOVEMENT: a slow wave as LED columns, deeper to the right, flat at the left
                const i32 amp = df::sdiv((off + 50) * 8, 100);               // 0 .. 8 pixels either way
                for (i32 i = 0; i < 17; ++i) {
                    const i32 x = mid - 42 + i * 5, h = 10 + ((amp * gfx::sine(i * 424)) >> 10);
                    for (i32 y = 0; y + 3 <= 20; y += 4)
                        op1f_paint_box(c, x, 44 - y - 3, 3, 3, y + 3 <= h ? (h - y > 3 ? col : shade(col, 10)) : UNLIT);
                }
                break;
            }
            default: {            // pan: a line with a marker, in the middle for mono, right for ping-pong, left for random
                op1f_paint_line(c, mid - 44, 30, mid + 44, 30, 2, MID);
                op1f_paint_box(c, mid - 1, 24, 3, 12, DIM);
                op1f_paint_box(c, mid + ((off * 901) >> 10) - 4, 22, 8, 16, off == 0 ? GREY : col);
                if (off > 0) {        // ping-pong: a zigzag under the right half
                    op1f_paint_line(c, mid + 8, 46, mid + 18, 40, 2, col); op1f_paint_line(c, mid + 18, 40, mid + 28, 46, 2, col);
                    op1f_paint_line(c, mid + 28, 46, mid + 38, 40, 2, col);
                } else if (off < 0) { // random: scattered dots under the left half
                    op1f_paint_box(c, mid - 38, 42, 3, 3, col); op1f_paint_box(c, mid - 27, 46, 3, 3, col);
                    op1f_paint_box(c, mid - 19, 40, 3, 3, col); op1f_paint_box(c, mid - 10, 45, 3, 3, col);
                }
                break;
            }
        }
        // no number: the drawing shows the value
    }
}

// The pond at the foot: the preset, a star when it is a favourite, the genre (shift + blue) in the middle and how many
// it holds at the right.
static void star(void* c, i32 x, i32 y, i32 r, unsigned colour) {
    static gfx::Shape sh;
    gfx::begin(sh);
    for (i32 k = 0; k < 10; ++k) {
        const i32 t = k * 360, rr = (k & 1) ? (r * 6) >> 4 : r;   // five points, the inner ones at 0.38 of the outer
        gfx::point(sh, (x << 4) + ((rr * 16 * gfx::sine(t)) >> 10), (y << 4) - ((rr * 16 * gfx::cosine(t)) >> 10));
    }
    gfx::end(sh);
    gfx::fill(c, sh, colour);
}
static void count_text(char* tag, u32 of) {
    u32 n = 0;
    if (of >= 100u) { tag[n++] = (char)('0' + df::udiv(of, 100u)); of -= 100u * df::udiv(of, 100u); tag[n++] = (char)('0' + df::udiv(of, 10u)); }
    else if (of >= 10u) tag[n++] = (char)('0' + df::udiv(of, 10u));
    tag[n++] = (char)('0' + (of - 10u * df::udiv(of, 10u)));
    for (const char* t = of == 1u && n == 1u ? " preset" : " presets"; *t; ++t) tag[n++] = *t;
    tag[n] = 0;
}
// Everything on the pond stands at a fixed place, whatever the name's or genre's length (13 Dec 2026, John): the name
// from NAME_X (the longest, "chorus pwm pad", is 142 pixels in Inter 18), the favourite's star after the longest name,
// the genre from GENRE_X (14 Dec 2026, John: in the middle, where the kind and era were; the longest, "synthwave", is 96
// pixels, so it ends by x 314), and the genre's count at the right, ending as far from the edge as the left disc
// stands from it. The blue disc marks what the blue knob turns: before the name, or with shift before the genre.
enum { POND_MID = WATER_TOP + ((SCREEN_H - WATER_TOP) >> 1), POND_BASE = POND_MID + 5, NAME_X = 30, NAME_ROOM = 144,
       STAR_X = 182, GDISC_X = 206, GENRE_X = 218, GENRE_ROOM = 150, COUNT_R = SCREEN_W - 9 };
// What the blue knob turns now is in blue, with the disc before it: the preset's name, or with shift held the genre's
// (John 13 and 14 Dec 2026).
static void pond(void* c, u32 where, u32 cur, const df::Preset& p, bool shift) {
    gfx::ellipse(c, (shift ? GDISC_X : 15) * 16, POND_MID * 16, 6 * 16, 6 * 16, 0, BLUE);
    const bool infav = fav_browsing(where, cur);
    const u32 g = df::kGenreOf[cur];
    char tag[24];
    const u32 favs_n = fav_count();
    count_text(tag, infav ? favs_n : (u32)(df::kGenreStart[g + 1] - df::kGenreStart[g]));
    const char* const count = infav && !favs_n ? "none yet" : tag;
    char gname[24]; u32 n = 0;
    for (const char* t = infav ? "favourites" : df::kGenreNames[g]; *t && n < 23u; ++t) gname[n++] = *t;
    gname[n] = 0;
    gfx::fit(aa::kInter18, gname, GENRE_ROOM);
    gfx::text(c, aa::kInter18, GENRE_X, POND_BASE, gname, shift ? BLUE : infav ? WARM : WHITE);
    gfx::text_right(c, aa::kInter13, COUNT_R, POND_BASE, count, GREY);
    if (shift) return;   // (14 Dec 2026, John) with shift held only the genre shows: the preset's name and star come back on letting go
    char name[24]; n = 0;
    for (const char* t = p.name; *t && n < 23u; ++t) name[n++] = *t;
    name[n] = 0;
    gfx::fit(aa::kInter18, name, NAME_ROOM);
    gfx::text(c, aa::kInter18, NAME_X, POND_BASE, name, BLUE);
    if (is_fav(cur)) star(c, STAR_X, POND_MID, 7, WARM);
}

// The dragonfly hovers in the middle of the dial, its wings the colour of the light MORPH has reached; for a moment
// after a note it hops.
static u32 hop_until;
// The dragonfly is MORPH's pointer (John, 13 Dec 2026): it turns with the knob about the dial's middle, its head
// towards the light the knob has reached; it bobs along its own length and hops forward on a note.
static void perch(void* c, i32 off, u32 t, u32 rate) {
    const i32 bob = gfx::sine((i32)((t * 3u) & 0x3fffffffu)) >> 8;
    const i32 hop = t < hop_until ? -4 : 0;
    const i32 j = (off * 13 * 41) >> 11;
    const unsigned wing = off ? dial_colour(j) : WING;
    const i32 a = off * 27, sn = gfx::sine(a), cs = gfx::cosine(a);   // 50 is 135 degrees, as the lights
    const i32 dy = bob + hop;
    // a point of the upright dragonfly (x across, y down from the dial's middle), turned by the knob
    auto px = [&](i32 x, i32 y) { return DIAL_X + ((x * cs - (y + dy) * sn) >> 10); };
    auto py = [&](i32 x, i32 y) { return DIAL_Y + ((x * sn + (y + dy) * cs) >> 10); };
    auto seg = [&](i32 x0, i32 y0, i32 x1, i32 y1, i32 w, unsigned col) { op1f_paint_line(c, px(x0, y0), py(x0, y0), px(x1, y1), py(x1, y1), w, col); };
    const i32 flap = ((gfx::sine((i32)((t * rate) & 0x3fffffffu)) + 1024) >> 9);   // 0..4, faster for brighter sounds
    seg(-2, -18, -23, -21 - flap, 4, wing);   // the front wings, swept back a little
    seg(2, -18, 23, -21 - flap, 4, wing);
    seg(-2, -12, -18, -11 + (flap >> 1), 3, wing);   // the back wings
    seg(2, -12, 18, -11 + (flap >> 1), 3, wing);
    seg(0, -10, 0, 12, 3, RED);             // the tail
    seg(0, -21, 0, -10, 5, RED);            // the thorax
    seg(0, -28, 0, -22, 6, ORANGE);         // the head, the pointer's tip
}
static i32 morph_seen = -1; static u32 morph_moved_at;   // when MORPH last moved (as heard), for the bright readout
// The beat's glow, 0..16: full on each beat of the unit's tempo (one a second before any note has told it), fading.
static i32 beat_pulse(u32 t) {
    u32 beat_ms = (beat_frames * 743u) >> 16;   // frames of 88,200 to ms
    if (beat_ms < 150u || beat_ms > 3000u) beat_ms = 1000u;
    u32 r = 0; df::udivmod(t, beat_ms, &r);
    const i32 left = 16 - (i32)df::udiv(r * 16u, beat_ms);
    return left > 0 ? (left * left) >> 4 : 0;
}

// The page, held: the base keeps the picture from frame to frame, and each band is painted again only when what it
// shows has changed since that picture (the display alternates two, so a band is compared with two frames before):
// the header when a value it shows changes, the swamp about fifteen times a second.
enum { SCENE_TOP = HEAD_H, SCENE_MS = 66 };
static struct { u32 valid[2], head[2], scene[2]; } pg;
static u32 mix(u32 h, u32 v) { h ^= v + 0x9e3779b9u + (h << 6) + (h >> 2); return h; }

static void paint(void* c, u32 where, u32 how, bool shift, u32 ms, u32 pic, bool held) {
    if (!held) pg.valid[pic] = 0;
    const bool all = !pg.valid[pic];
    int pv = 0;
    const u32 cur = op1f_param_get(&op1f_card_dragonfly, ASK, where, df::PPreset, &pv) == 0 ? preset_at(where, false) : 0u;
    const df::Preset& p = df::kPresets[cur];
    u32 head = mix(cur, shift ? 7u : 3u);
    int morph = 50;
    {   // the wings beat faster for a brighter sound: the preset's cutoff and the knob's, 25 to 75 a second or so
        int cv = 50; op1f_param_heard(&op1f_card_dragonfly, ASK, where, df::PCutoff, &cv);
        const i32 semis = (i32)p.cut + (((cv - 50) * 184) >> 8);
        st.fly_rate = (u32)(25 + (df::clampi(semis - 40, 0, 100) >> 1));
    }
    for (u32 i = 0; i < (u32)df::PCount; ++i) {
        int v = 0;
        op1f_param_heard(&op1f_card_dragonfly, ASK, where, i, &v);
        if (i == (u32)df::PMorph) morph = v;
        head = mix(head, (u32)v);
    }
    const AaLink* l = link();
    st.fx_here = where < 32u ? (op1f_riding(&op1f_card_dragonfly, FX_ASK) >> where) & 1u : 0u;   // this sound's effect is dragonfly fx
    head = mix(head, link_live(l, ms) ? (l->pos + 1u) | (l->steps << 8) : 0u);   // the corner's loop
    head = mix(head, shift_latched | (st.fx_here << 1));
    if (!shift) {   // the filter scope moves while the filter envelope falls
        head = mix(head, (u32)env_level(ms, (i32)p.fdec) >> 2);
    }
    bool head_again = false;
    if (all || pg.head[pic] != head) {
        op1f_paint_box(c, 0, 0, SCREEN_W, HEAD_H, BLACK);
        header(c, where, shift, ms);
        pg.head[pic] = head;
        head_again = true;   // (18 Dec 2026, John) the moon's glow reaches up behind the header: painted again with it
    }
    // the swamp: water, reeds swaying, ripples for anchor notes, the dragonfly for movement notes
    const u32 tick = df::udiv(ms, (u32)SCENE_MS);
    u32 scene = mix(tick, st.seen_notes);
    scene = mix(scene, link_live(l, ms) ? l->pos + 1u : 0u);
    scene = mix(scene, how & (u32)OP1F_SHOWN_OFF);
    scene = mix(scene, (u32)morph);
    scene = mix(scene, shift ? 1u : 0u);   // the pond's blue: preset or genre
    scene = mix(scene, cur | (is_fav(cur) ? 0x1000u : 0u) | (fav_browsing(where, cur) ? 0x2000u : 0u) | (fav_count() << 16));
    if (all || head_again || pg.scene[pic] != scene) {
        if (pg.scene[pic ^ 1u] != scene) {   // the dragonfly glides a step each new scene (not again for the other picture)
            st.fly_x += (u32)(((i32)st.fly_tx - (i32)st.fly_x + 1) >> 1);
            st.fly_y += (u32)(((i32)st.fly_ty - (i32)st.fly_y + 1) >> 1);
            for (u32 i = 0; i < 16u; ++i) st.ff_glow[i] = (st.ff_glow[i] * 31u) >> 5;   // the fireflies' glow fades (half in about 1.5 s)
        }
        const u32 t = tick * (u32)SCENE_MS;
        op1f_paint_box(c, 0, 0, SCREEN_W, WATER_TOP, BLACK);   // the header's rows too: the glow behind it, its words over
        moon_cx = MOON_X;
        night_sky(c, 0);   // the moon's light on the dark, behind everything
        header(c, where, shift, ms);
        fireflies(c, t);   // then the fireflies: everything else paints over them
        moon(c);
        bat(c, t);
        op1f_paint_box(c, 0, WATER_TOP, SCREEN_W, SCREEN_H - WATER_TOP, WATER);
        for (u32 i = 0; i < 4; ++i) if (st.rip_at[i] && since(t, st.rip_at[i]) < 1400u) ripple(c, (i32)st.rip_x[i], (i32)since(t, st.rip_at[i]));
        fish(c, t);
        frog(c, t);        // before the reeds: it sits behind the right-hand ones
        const i32 sway = gfx::sine((i32)((t >> 2) & 0x3fffffffu)) >> 7;   // one sway in 14 s
        reeds(c, 4, 36, sway, REED);   // shorter on the left, clear of the lowest slider's label
        reeds(c, 412, 50, (sway * 5) >> 2, REED);
        reeds(c, 430, 34, sway, REED_HI);
        // MORPH, large: the dial, and what it moves for this preset
        const i32 mm = df::clampi(morph, 0, 100) - 50;
        if (mm != morph_seen) { morph_seen = mm; morph_moved_at = t | 1u; }
        big_dial(c, mm, beat_pulse(t));
        Assign as[8];
        assigns(c, as, synth_assigns(cur, mm, as), morph_moved_at && since(t, morph_moved_at) < 1500u);
        // the dragonfly hovers by the dial's light, its wings the light's colour; a note makes it hop
        perch(c, mm, t, st.fly_rate);
        pond(c, where, cur, p, shift);
        if (how & (u32)OP1F_SHOWN_OFF) gfx::text_centre(c, aa::kInter13, SCREEN_W / 2, 130, "switched off", RED);
        pg.scene[pic] = scene;
    }
    pg.valid[pic] = 1;
}

// ---- dragonfly fx's page (T3): four rings like the engine's header, how much of each wagon (the shift row: each
// one's character), and under them the train: drive's sparks, chorus's wave, delay's echoes, reverb's rings, with the
// dragonfly flying along above it.
static const char* const FX_TITLES[8] = {"CHORUS", "DELAY", "REVERB", "MIX", "SPEED", "TIME", "DRIVE", "TONE"};
// (14 Dec 2026) MORPH's dial takes the middle, as on the synth's page, and the train runs small along the foot
enum { TRAIN_TOP = 194, TRAIN_H = 22, WAGON_W = 100 };

// Eleven LEDs in an arc, lit from the lower left as the value grows (0..100), the one being reached glowing part way.
static void led_fill(void* c, i32 cx, i32 cy, i32 v, unsigned colour) {
    for (i32 j = 0; j <= 10; ++j) {
        const i32 t = (j - 5) * 300;
        const i32 x = cx + ((19 * gfx::sine(t)) >> 10), y = cy - ((19 * gfx::cosine(t)) >> 10);
        const i32 fill = v - (j - 1) * 10;
        unsigned col = j == 0 ? (v == 0 ? MID : colour) : fill >= 10 ? colour : fill > 0 ? shade(colour, 3 + ((fill * 13 * 205) >> 11)) : DIM;
        op1f_paint_box(c, x - 3, y - 3, 6, 6, col);
    }
}

static void wagon(void* c, i32 x, unsigned col, bool lit) {
    const unsigned edge = lit ? col : MID;
    op1f_paint_line(c, x, TRAIN_TOP, x + WAGON_W, TRAIN_TOP, 2, edge);
    op1f_paint_line(c, x, TRAIN_TOP + TRAIN_H, x + WAGON_W, TRAIN_TOP + TRAIN_H, 2, edge);
    op1f_paint_line(c, x, TRAIN_TOP, x, TRAIN_TOP + TRAIN_H, 2, edge);
    op1f_paint_line(c, x + WAGON_W, TRAIN_TOP, x + WAGON_W, TRAIN_TOP + TRAIN_H, 2, edge);
    op1f_paint_box(c, x + 14, TRAIN_TOP + TRAIN_H + 3, 10, 5, MID);   // the wheels
    op1f_paint_box(c, x + WAGON_W - 24, TRAIN_TOP + TRAIN_H + 3, 10, 5, MID);
}

static struct { u32 valid[2], head[2], scene[2]; } pgx;
static u32 last_kind;   // 1 the engine's page, 2 the effect's: the held pictures are another page's when it changes

static void paint_fx(void* c, u32 where, u32 how, bool shift, u32 ms, u32 pic, bool held) {
    if (!held) pgx.valid[pic] = 0;
    const bool all = !pgx.valid[pic];
    i32 amt[4], chr[dfx::MCount];
    for (u32 i = 0; i < 4u; ++i) { int v = 0; op1f_param_heard(&op1f_card_dragonfly, FX_ASK, where, i, &v); amt[i] = df::clampi(v, 0, 100); }
    for (u32 i = 0; i < (u32)dfx::MCount; ++i) { int v = 0; if (is_wagon(where)) fx_more_get(where, i, &v); else op1f_more_heard(&op1f_card_dragonfly, FX_ASK, where, i, &v); chr[i] = v; }
    u32 head = mix(shift ? 7u : 3u, how & (u32)OP1F_SHOWN_OFF);
    for (u32 i = 0; i < 4u; ++i) head = mix(mix(head, (u32)amt[i]), (u32)chr[i]);
    head = mix(mix(mix(head, (u32)chr[dfx::MTime]), (u32)chr[dfx::MMorph]), (u32)chr[dfx::MTilt]);   // (19 Dec 2026, John: "tone does not move at all") TONE too: its ring was redrawn only when another value moved
    if (all || pgx.head[pic] != head) {
        op1f_paint_box(c, 0, 0, SCREEN_W, HEAD_H, BLACK);
        for (u32 k = 0; k < 4u; ++k) {
            const i32 mid = 60 + 120 * (i32)k;
            gfx::text_centre(c, aa::kInter10, mid, 13, FX_TITLES[(shift ? 4u : 0u) + k], KNOB[k]);
            if (shift && k == 1u) {   // the echo's time: a ring like the others (one light a step), its note length inside
                const i32 tm = df::clampi(chr[dfx::MTime], 0, 7);
                led_fill(c, mid, 40, (tm * 14629) >> 10, WHITE);   // (19 Dec 2026, John: "time stops at 2 clicks") 0..100 as the ring takes it: 7 steps fill it
                gfx::text_centre(c, aa::kInter10, mid, 45, dfx::kDivName[tm], WHITE);
            } else {   // the knob's value: an amount or a more value (FX_PARAM / FX_MORE)
                const u32 sl = (shift ? 4u : 0u) + k;
                const i32 val = FX_PARAM[sl] != 255u ? amt[FX_PARAM[sl]] : df::clampi(chr[FX_MORE[sl]], 0, 100);
                led_fill(c, mid, 40, val, shift ? WHITE : KNOB[k]);
            }
        }
        pgx.head[pic] = head;
    }
    const u32 tick = df::udiv(ms, (u32)SCENE_MS);
    u32 scene = mix(mix(head, tick), shift_latched);
    if (all || pgx.scene[pic] != scene) {
        const u32 t = tick * (u32)SCENE_MS;
        op1f_paint_box(c, 0, HEAD_H, SCREEN_W, SCREEN_H - HEAD_H, BLACK);
        // MORPH (14 Dec 2026): what the train plays, its four amounts and the echo's and room's, as MORPH has them, and
        // the same at each end of its turn (for the bars' scale)
        const u32 path = chr[dfx::MFor] >= 0 ? (u32)df::kPresets[df::preset_index(chr[dfx::MFor])].cat : (u32)dfx::PATH_NONE;
        i32 ek[4], em[dfx::MCount], lk[4], lm[dfx::MCount], rk[4], rm[dfx::MCount];
        for (u32 i = 0; i < 4u; ++i) ek[i] = lk[i] = rk[i] = amt[i];
        for (u32 i = 0; i < (u32)dfx::MCount; ++i) em[i] = lm[i] = rm[i] = chr[i];
        lm[dfx::MMorph] = 0; rm[dfx::MMorph] = 100;
        dfx::morphed(ek, em, path); dfx::morphed(lk, lm, path); dfx::morphed(rk, rm, path);
        const i32 mo = df::clampi(chr[dfx::MMorph], 0, 100) - 50;
        if (mo != morph_seen) { morph_seen = mo; morph_moved_at = t | 1u; }
        big_dial(c, mo, beat_pulse(t), KNOB[3], !shift, "MIX");   // the orange knob, as MORPH on the synth's page; its disc while it turns it
        static const char* const NAMES[6] = {"drive", "chorus", "echo", "reverb", "repeats", "room"};
        Assign as[6]; u32 n = 0;
        static const u8 ORDER[6] = {0, 1, 2, 4, 3, 5};   // the drive, chorus and echo's on the left, the room's on the right
        for (u32 o = 0; o < 6u; ++o) {
            const u32 i = ORDER[o];
            const i32 now = i < 4u ? ek[i] - amt[i] : em[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize] - chr[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize];
            const i32 r = i < 4u ? rk[i] - amt[i] : rm[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize] - chr[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize];
            const i32 l = i < 4u ? amt[i] - lk[i] : chr[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize] - lm[i == 4u ? (u32)dfx::MRepeats : (u32)dfx::MSize];
            if (!r && !l) continue;   // nothing of it to move (a wagon out of the train and no way in)
            if (i >= 4u && !rk[i - 2u]) continue;   // the echo's repeats or the room's size, their wagon out of the train all along
            as[n].name = NAMES[i]; as[n].now = now; as[n].full = r > l ? r : l; ++n;
        }
        assigns(c, as, n, morph_moved_at && since(t, morph_moved_at) < 1500u);
        perch(c, mo, t, 40);
        // the train along the foot: each wagon shows what it plays now (MORPH's amounts)
        for (u32 k = 0; k < 4u; ++k) {
            const i32 x = 22 + (i32)k * 112, cx = x + WAGON_W / 2, cy = TRAIN_TOP + TRAIN_H / 2;
            const i32 am = df::clampi(ek[k], 0, 100);
            const bool lit = am != 0 && !(how & (u32)OP1F_SHOWN_OFF);
            const unsigned WAGON[4] = {ORANGE, KNOB[0], KNOB[1], KNOB[2]};   // each in its knob's colour (drive: shift's)
            const unsigned col = WAGON[k], dim = shade(col, 4 + ((am * 12 * 41) >> 12));
            wagon(c, x, col, lit);
            if (k < 3u) op1f_paint_line(c, x + WAGON_W, TRAIN_TOP + TRAIN_H - 4, x + 112, TRAIN_TOP + TRAIN_H - 4, 2, MID);
            if (!lit) continue;
            switch (k) {
                case 0: {   // drive: sparks, more for more, brighter for a brighter tone
                    const i32 n2 = 2 + (am >> 4);   // 2..8, ten pixels apart
                    for (i32 j = 0; j < n2; ++j) {
                        const u32 r = mix(t >> 6, (u32)j) & 31u;
                        const i32 h = 4 + (i32)((r * (u32)(4 + (am >> 3))) >> 5);
                        op1f_paint_box(c, x + 12 + j * 10, cy + 9 - h, 5, h, chr[dfx::MTone] > 50 ? ORANGE : dim);
                    }
                    break;
                }
                case 1: {   // chorus: a wave that drifts at the chorus's speed
                    const i32 amp = 2 + (am >> 4), rate = 2 + (chr[dfx::MSpeed] >> 2);
                    i32 px = x + 8, py = cy;
                    for (i32 j = 1; j <= 14; ++j) {
                        const i32 nx = x + 8 + j * 6, ny = cy + ((amp * gfx::sine(j * 520 + (i32)(t * (u32)rate))) >> 10);
                        op1f_paint_line(c, px, py, nx, ny, 2, col);
                        px = nx; py = ny;
                    }
                    break;
                }
                case 2: {   // delay: an echo and its repeats, each fainter, spaced by its time
                    const i32 n2 = 1 + (df::clampi(em[dfx::MRepeats], 0, 100) * 7 >> 7), gap = 8 + df::clampi(chr[dfx::MTime], 0, 7);
                    for (i32 j = 0; j < n2 && j < 7 && 10 + j * gap + 8 < WAGON_W; ++j)
                        op1f_paint_box(c, x + 10 + j * gap, cy - 3 + ((j & 1) ? 4 : -3), 6, 6, shade(col, 15 - j * 2));
                    (void)cx;
                    break;
                }
                default: {  // reverb: rings that spread wider for a bigger room
                    const i32 rings = 1 + (df::clampi(em[dfx::MSize], 0, 100) >> 5), grow = (i32)((t >> 5) & 15u);
                    for (i32 j = 0; j < rings; ++j) {
                        const i32 rx = 8 + j * 10 + grow, ry = 3 + j * 2 + (grow >> 2);
                        if (rx >= WAGON_W / 2 - 3 || ry >= TRAIN_H / 2 - 3) continue;
                        const unsigned rc = shade(col, 14 - j * 3);
                        i32 px = cx + rx, py = cy;
                        for (i32 q = 1; q <= 16; ++q) {   // an oval of sixteen lines
                            const i32 nx = cx + ((rx * gfx::cosine(q * 225)) >> 10), ny = cy + ((ry * gfx::sine(q * 225)) >> 10);
                            op1f_paint_line(c, px, py, nx, ny, 2, rc);
                            px = nx; py = ny;
                        }
                    }
                    break;
                }
            }
        }
        if (how & (u32)OP1F_SHOWN_OFF) gfx::text_centre(c, aa::kInter13, SCREEN_W / 2, 92, "off", RED);
        pgx.scene[pic] = scene;
    }
    pgx.valid[pic] = 1;
}

// Notes since the last frame: an anchor note ripples the water under its pitch, a movement note (or a played one
// above middle C) sends the dragonfly there.
static void follow_notes(u32 ms) {
    const u32 n = notes_begun;
    if (n == st.seen_notes) return;
    st.seen_notes = n;
    const i32 pitch = (i32)last_pitch, role = (i32)last_role;
    const i32 x = df::clampi(26 + (pitch - 24) * 6, 26, SCREEN_W - 26);   // the whole width: C1 at the left, C7 at the right
    const bool moving = (role & df::RLinked) ? (role & df::RMove) != 0 : pitch >= 60;
    // the dragonfly's height follows the pitch (high notes fly high) whichever note it is; a movement note sends it there
    const i32 y = df::clampi(166 - (((pitch - 24) * 1294) >> 10), HEAD_H + 12, 166);   // the whole height under the knobs
    // the dragonfly goes to every note, left and right as well as up and down; an anchor note also ripples the water
    st.fly_tx = (u32)x; st.fly_ty = (u32)y;
    hop_until = ms + 160u;
    st.note_at = ms | 1u;   // the filter scope's envelope starts again
    if (moving) duo_mel_at = ms | 1u; else duo_bass_at = ms | 1u;   // the duo page's two dragonflies
    ff_note(ms, x, (u32)last_vel);   // a firefly lights near the note
    if (!moving) { st.rip_x[st.rip_next] = (u32)x; st.rip_at[st.rip_next] = ms | 1u; st.rip_next = (st.rip_next + 1u) & 3u; }
}


// ---- the help box (the help key on any of Dragonfly's pages), as Anchor Arp's: the page's name and version, what its
// knobs and clicks do.
struct HelpBox { const char* title; const char* line[5]; };
static const HelpBox kHelp[5] = {
    {"", {"", "", "", "", ""}},
    {"Dragonfly " DF_VERSION, {"Knobs: preset, brightness, timbre, morph.", "Shift: genre, time, movement, width.",
        "Click blue: the preset in or out of", "favourites. Click another knob: it goes", "back to the middle (the preset as made)."}},
    {"dfly fx " DF_VERSION, {"Knobs: chorus, delay, reverb, mix.", "Shift: chorus speed, echo time, drive, tone.",
        "Click a knob: back to the preset's value.", "Dragonfly's preset sets it all on a sound", "that has picked one."}},
    {"", {"", "", "", "", ""}},   // (the drum mode's, until 19 Dec 2026)
    {"dragonfly duo " DF_VERSION, {"Knobs: bass, melody, dice (click), morph.", "Shift: split, balance, slide, pan.",
        "Bass notes play BASS's sound, melody", "notes MELODY's. Click: one sound on both,", "turns walk linked; click: back."}}};



static void paint_help(void* c, u32 kind) {
    const HelpBox& h = kHelp[kind <= 4u ? kind : 1u];
    const i32 bx = 40, by = 34, w = 400, hh = 156;
    op1f_paint_box(c, bx, by, w, hh, BLACK);
    op1f_paint_box(c, bx, by, w, 2, ORANGE); op1f_paint_box(c, bx, by + hh - 2, w, 2, ORANGE);
    op1f_paint_box(c, bx, by, 2, hh, ORANGE); op1f_paint_box(c, bx + w - 2, by, 2, hh, ORANGE);
    gfx::text(c, aa::kInter14, bx + 14, by + 22, h.title, ORANGE);
    for (u32 l = 0; l < 5u; ++l) if (h.line[l][0]) gfx::text(c, aa::kInter13, bx + 14, by + 48 + 18 * (i32)l, h.line[l], WHITE);
    gfx::text_right(c, aa::kInter10, bx + w - 12, by + hh - 9, "help key: close", GREY);
}

// ---- dragonfly duo's page (T1 on a synth sound riding it): its eight knobs in the header (ANCHOR and MOVE by number,
// the others as bars from the middle), the two sounds by name over the pond (ANCHOR left in blue, MOVE right in
// ochre), the dragonfly in the middle hopping at each note, anchor notes rippling the water.

static struct { u32 valid[2], head[2], scene[2]; } pgu;

// (19 Dec 2026) the header's sliders are gone: the swamp's vines show the values (swamp.h titles and scene).

static void duo_name(void* c, u32 sound, bool right, unsigned col, const char* role, bool disc = false, const char* same = 0) {
    const df::Preset& p = df::kPresets[df::kDuoPreset[sound]];
    char name[24]; u32 n = 0;
    for (const char* t = df::kDuoNames[sound]; *t && n < 23u; ++t) name[n++] = *t;
    name[n] = 0;
    gfx::fit(aa::kInter18, name, 170);
    (void)role; (void)same; (void)p;   // (18 Dec 2026, John: the grey label under a name told nothing, so it is gone)
    if (disc) {   // the knob that picks it, by its colour (arp: shift + blue, shift + ochre)
        const i32 dx = right ? SCREEN_W - 24 : 24;
        gfx::ellipse(c, dx * 16, 71 * 16, 6 * 16, 6 * 16, 0, col);   // (18 Dec 2026: more room above its label)
    }
    // (19 Dec 2026, John: "hard to read because of new graphics") a dark plate behind the name, so the swamp (vines,
    // trees, stars) never runs into its letters, with the name a shade lighter than its knob's colour; same size and place
    const i32 w = gfx::width(aa::kInter18, name), x = right ? SCREEN_W - 18 - w : 18;
    op1f_paint_box(c, x - 5, 84, w + 10, 23, C(0x03070b));
    op1f_paint_box(c, x - 4, 83, w + 8, 1, C(0x03070b)); op1f_paint_box(c, x - 4, 107, w + 8, 1, C(0x03070b));   // its corners rounded
    gfx::text(c, aa::kInter18, x, 101, name, blend(col, C(0xffffff), 4));   // (18 Dec 2026, John: the name above the grey label, by its disc)
}

#include "swamp.h"
// (19 Dec 2026) the swamp (swamp.h): its still parts kept in working memory, the rest painted each scene. A knob's value
// that changes lights its vine (or MORPH's arch) for 1.5 s; the scene is painted again every SCENE_MS while anything glows.
static i32 duo_seen_v[df::DCount + 1];
static u32 duo_moved_at[df::DCount + 1], duo_seen_where = 0xffu;
static void paint_duo(void* c, u32 where, u32 how, bool shift, u32 ms, u32 pic, bool held) {
    if (!held) pgu.valid[pic] = 0;
    const bool all = !pgu.valid[pic];
    if (!sw::g_back) sw::g_back = (unsigned short*)op1f_memory(&op1f_card_dragonfly, (u32)SWAMP_ASK);
    i32 v[df::DCount + 1];
    for (u32 i = 0; i < (u32)df::DCount; ++i) {
        int t = i < 2u ? 0 : 50;
        op1f_param_heard(&op1f_card_dragonfly, DUO_ASK, where, i, &t);
        v[i] = t;
    }
    { int m = 50; op1f_more_heard(&op1f_card_dragonfly, DUO_ASK, where, df::DMMorph, &m); v[df::DCount] = m; }
    { int g = 0; op1f_more_heard(&op1f_card_dragonfly, DUO_ASK, where, df::DMSlide, &g); v[df::DAccent] = g; }   // (v3) PUNCH's slot shows SLIDE
    if (where != duo_seen_where) { for (u32 i = 0; i <= (u32)df::DCount; ++i) { duo_seen_v[i] = v[i]; duo_moved_at[i] = 0; } duo_seen_where = where; }
    i32 glow[df::DCount + 1];
    bool glowing = false;
    for (u32 i = 0; i <= (u32)df::DCount; ++i) {
        if (v[i] != duo_seen_v[i]) { duo_seen_v[i] = v[i]; duo_moved_at[i] = ms | 1u; }
        glow[i] = duo_moved_at[i] ? sw::glow_of(since(ms, duo_moved_at[i])) : 0;
        if (duo_moved_at[i] && since(ms, duo_moved_at[i]) < 1600u) glowing = true;
        else duo_moved_at[i] = 0;
    }
    {   // (v4) the dice: tumbling for half a second after a roll
        const u32 dt = dice_at ? since(ms, dice_at) : 600u;
        sw::g_dice_t = dt < 600u ? dt : 600u; sw::g_dice_face = dice_face;
        if (dt < 600u) glowing = true;
    }
    u32 ia, im; df::duo_ids(v[df::DAnchor], v[df::DMove], &ia, &im);
    const bool one = where < 8u && duo_one[where] != 0;   // (a click gave both parts the one sound)
    if (one) { ia = (u32)duo_one[where] - 1u; im = ia; }
    // (19 Dec 2026, John: bass notes in the melody's sound with Anchor Arp) the link's sign, in the sky at the top: "anchor arp" dim
    // while Anchor Arp is here, lit while it plays, and a dot that flashes for each note matched to one of its own
    static u32 hits_seen, hit_at;
    const u32 hits = duo_link_hits;
    if (hits != hits_seen) { hits_seen = hits; hit_at = ms | 1u; }
    const AaLink* al = link();
    const u32 link_state = !al ? 0u : !link_live(al, ms) ? 1u : hit_at && since(ms, hit_at) < 160u ? 3u : 2u;
    const u32 tick = df::udiv(ms, (u32)SCENE_MS);
    u32 scene = mix(tick, st.seen_notes);
    scene = mix(scene, link_state);
    sw::g_aa_on = where < 8u && duo_aa_on[where] && al;
    scene = mix(scene, sw::g_aa_on ? 7u : 0u);
    {   // (19 Dec 2026, John: "a message that actually fits") BALANCE turned while Anchor Arp sets the levels: an orange "!"
        // message at the foot for 2.5 s after the last turn, gone at once when another knob moves
        static u32 blocked_seen, blocked_at, others_seen;
        u32 others = 0;
        for (u32 i = 0; i <= (u32)df::DCount; ++i) if (i != (u32)df::DBalance) others += duo_moved_at[i];
        if (duo_bal_blocked != blocked_seen) { blocked_seen = duo_bal_blocked; blocked_at = ms | 1u; others_seen = others; }
        if (others != others_seen) blocked_at = 0;
        sw::g_bal_msg = sw::g_aa_on && blocked_at && since(ms, blocked_at) < 2500u;
        scene = mix(scene, sw::g_bal_msg ? 9u : 0u);
    }
    scene = mix(scene, how & (u32)OP1F_SHOWN_OFF);
    scene = mix(scene, ia | (im << 8) | (shift ? 65536u : 0u) | (one ? 131072u : 0u));
    for (u32 i = 2; i <= (u32)df::DCount; ++i) scene = mix(scene, (u32)v[i]);
    scene = mix(scene, glowing ? 1u : 0u);
    scene = mix(scene, sw::g_dice_t < 600u ? 0x1000u + sw::g_dice_t : sw::g_dice_face);
    if (all || pgu.scene[pic] != scene) {
        const u32 t = tick * (u32)SCENE_MS;
        sw::scene(c, shift, v, v[df::DCount], glow, t, ia, im, one, how);
        if (link_state && !shift) {
            const unsigned ink = link_state == 1u ? C(0x3c4a3a) : REED_HI;
            // in the sky between DUO's box and the dice, the dot before the words (John's rule for discs and names)
            const i32 w = gfx::width(aa::kInter10, "anchor arp"), left = 196 - ((w + 9) >> 1);
            gfx::ellipse(c, (left + 3) * 16, 21 * 16, 3 * 16, 3 * 16, 0, link_state == 3u ? C(0xffffff) : link_state == 2u ? C(0x2c3a2a) : C(0x1a221a));
            gfx::text(c, aa::kInter10, left + 9, 25, "anchor arp", ink);
        }
        pgu.scene[pic] = scene;
    }
    pgu.valid[pic] = 1;
}

// Every frame: the duo's link told which sounds play it and their two sounds; and Anchor Arp's ask, when it made a new
// one (Anchor Arp 15, aalink.h), applied to the sound it names when that sound plays dragonfly duo.
// (18 Dec 2026, John: "simply switching preset lists") a click on either sound knob gives both parts the sound clicked (duo_one, above) and
// the knobs then walk the linked sounds, both parts together; a click again gives the knobs back as they were. A knob's declared range is
// 0 to 105 (the knob has about 106 clicks end to end: 127 skipped one sound in six), so a click of the knob is a sound (the unit spreads a knob's turn over its range): in duo mode each is held to its list; in the
// one-sound mode its turns are the change from where it was last seen, and it is put back to the middle when it nears an end.
static u8 duo_seen[DUO_LINK_SOUNDS][2];   // the two knobs as last seen, one more than the value (0: not yet)
static u8 duo_back[DUO_LINK_SOUNDS][2];   // the two knobs as they were before the click, one more than the value
static u8 duo_tmp[DUO_LINK_SOUNDS];   // the sound a click took when it is not a linked one, plus one: a temporary first place on the linked list (turn back to it)
static u8 duo_tgt[DUO_LINK_SOUNDS][2], duo_ex[DUO_LINK_SOUNDS], duo_rec[DUO_LINK_SOUNDS];   // leaving: the values to read back and the frames left to wait; settling: frames left
static void duo_take(u32 n, u32 id, int a, int m, u32 settle) {   // both parts play sound id; the knobs as they are give back what a click gives back
    duo_back[n][0] = (u8)(df::clampi(a, 0, (int)df::kDuoBass - 1) + 1);
    duo_back[n][1] = (u8)(df::clampi(m, 0, (int)df::kDuoMelody - 1) + 1);
    duo_seen[n][0] = (u8)(a + 1); duo_seen[n][1] = (u8)(m + 1);
    duo_rec[n] = (u8)settle; duo_ex[n] = 0; duo_one[n] = (u8)(id + 1);
    duo_tmp[n] = id < (u32)df::kDuoNight ? (u8)(id + 1) : 0;
}
static void duo_leave(u32 n) {   // the knobs back as they were; the one sound stays until they read back so
    const int ta = (int)duo_back[n][0] - 1, tm = (int)duo_back[n][1] - 1;
    if (ta < 0 || tm < 0 || op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, ta) != 0 || op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, tm) != 0) {
        duo_one[n] = 0; duo_ex[n] = 0; return;
    }
    duo_tgt[n][0] = (u8)ta; duo_tgt[n][1] = (u8)tm; duo_ex[n] = 12;
}
static void duo_walk(u32 n, int* a, int* m) {
    if (duo_one[n] && duo_ex[n]) {   // leaving
        if ((*a == (int)duo_tgt[n][0] && *m == (int)duo_tgt[n][1]) || --duo_ex[n] == 0) { duo_ex[n] = 0; duo_one[n] = 0; }
        return;
    }
    if (duo_one[n]) {
        if (duo_rec[n]) {   // settling: what the knobs read is not turns
            if (--duo_rec[n] == 0) { duo_seen[n][0] = (u8)(*a + 1); duo_seen[n][1] = (u8)(*m + 1); }
            return;
        }
        const int sa = (int)duo_seen[n][0] - 1, sm = (int)duo_seen[n][1] - 1;
        if (sa >= 0 && sm >= 0) {
            const int d = (*a - sa) + (*m - sm);
            if (d != 0) {   // a turn: the next sound that way on the linked list, whose first place (position 0) is the sound the click took, if not linked
                const int id = (int)duo_one[n] - 1, first = (int)df::kDuoNight, last = (int)df::kDuoLinked - 1;
                const int tmp = duo_tmp[n] ? (int)duo_tmp[n] - 1 : -1, off = tmp >= 0 ? 1 : 0;
                int pos = id >= first ? id - first + off : 0;
                pos = df::clampi(pos + d, 0, last + off);
                duo_one[n] = (u8)(pos < off ? tmp + 1 : first + (pos - off) + 1);
            }
        }
        duo_seen[n][0] = (u8)(*a + 1); duo_seen[n][1] = (u8)(*m + 1);
        if (*a < 12 || *a > 93 || *m < 12 || *m > 93) {   // near an end: back to the middle
            if (op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, 52) == 0 && op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, 52) == 0) duo_rec[n] = 12;
        }
        return;
    }
    // duo mode: each knob held to its list: a turn past the last sound stays on it
    const int topa = (int)df::kDuoBass - 1, topm = (int)df::kDuoMelody - 1;
    if (*a > topa && op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, topa) == 0) *a = topa;
    if (*m > topm && op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, topm) == 0) *m = topm;
}
static void duo_click(u32 w, u32 asks, int a, int m) {   // a sound knob's click on part w, the knobs reading a and m
    if (duo_one[w]) { if (!duo_ex[w]) { if ((u32)duo_one[w] - 1u >= (u32)df::kDuoNight) duo_last[w] = duo_one[w]; duo_leave(w); } }
    else {
        const u32 pk = (asks & 1u) ? 0u : 1u;
        const int ca = df::clampi(a, 0, (int)df::kDuoBass - 1), cm = df::clampi(m, 0, (int)df::kDuoMelody - 1);
        duo_take(w, duo_last[w] ? (u32)duo_last[w] - 1u : pk ? (u32)df::kDuoBass + (u32)cm : (u32)ca, a, m, 0u);   // linking again: the linked sound it was on (else the one clicked)
    }
}
// MORPH's turns on dragonfly duo's page (shift + the ochre knob): the duo's more value, 0..100, a click a step
static u32 seen_duo_morph_turns;
static u32 seen_duo_bal_turns;
// (19 Dec 2026, John: "if balance was not 0 when aa is loaded it hides with a setting of 0") when Anchor Arp takes a duo
// sound, its BALANCE goes to the middle (0 on the slider: both parts as they are), so that it is level when Anchor Arp
// goes again. Every frame, for all eight sounds: once, as Anchor Arp takes each.
static u8 duo_aa_seen[8];
static void centre_duo_bal() {
    for (u32 n = 0; n < 8u; ++n) {
        const u8 on = duo_aa_on[n] && link() ? 1u : 0u;
        if (on && !duo_aa_seen[n]) {
            int cur = 50;
            if (op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DBalance, &cur) == 0 && cur != 50
                && op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DBalance, 50) != 0) continue;   // not set: try again
        }
        duo_aa_seen[n] = on;
    }
}
static void apply_duo_bal(u32 how, u32 where) {
    const u32 now = duo_bal_turns;
    const i32 d = (i32)(now - seen_duo_bal_turns);
    seen_duo_bal_turns = now;
    if (!d || !(how & (u32)OP1F_SHOWN_UP)) return;
    if (where < 8u && duo_aa_on[where] && link()) { duo_bal_blocked = duo_bal_blocked + 1u; return; }   // (19 Dec 2026) Anchor Arp's mixer sets the levels
    int cur = 50;
    if (op1f_param_get(&op1f_card_dragonfly, DUO_ASK, where, df::DBalance, &cur) != 0) return;
    op1f_param_set(&op1f_card_dragonfly, DUO_ASK, where, df::DBalance, df::clampi(cur + d, 0, 100));
}
static u32 seen_duo_slide_turns;
static unsigned short duo_pair_seen[8];   // (v4) each sound's pair as last seen (bass << 7 | melody, + 1), for SLIDE's opening value
static void apply_duo_slide(u32 how, u32 where) {   // (v3) SLIDE on shift + grey: the duo's second more value, 0..100
    const u32 now = duo_slide_turns;
    const i32 d = (i32)(now - seen_duo_slide_turns);
    seen_duo_slide_turns = now;
    if (!d || !(how & (u32)OP1F_SHOWN_UP)) return;
    int cur = 0;
    if (op1f_more_get(&op1f_card_dragonfly, DUO_ASK, where, df::DMSlide, &cur) != 0) return;
    op1f_more_set(&op1f_card_dragonfly, DUO_ASK, where, df::DMSlide, df::clampi(cur + d, 0, 100));
}
static void apply_duo_morph(u32 how, u32 where) {
    const u32 now = duo_morph_turns;
    const i32 d = (i32)(now - seen_duo_morph_turns);
    seen_duo_morph_turns = now;
    if (!d || !(how & (u32)OP1F_SHOWN_UP)) return;
    int cur = 50;
    if (op1f_more_get(&op1f_card_dragonfly, DUO_ASK, where, df::DMMorph, &cur) != 0) return;
    op1f_more_set(&op1f_card_dragonfly, DUO_ASK, where, df::DMMorph, df::clampi(cur + d, 0, 100));
}
// sound a for BASS (one of the basses, or -1: as it is) and m for MELODY (one of the melodies, or from kDuoNight a linked
// sound, played by both parts); Anchor Arp's page and the dice ask so
static void duo_choose(u32 n, i32 a, i32 m) {
    int ca = 0, cm = 0;
    if (op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, &ca) != 0 || op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, &cm) != 0) return;
    const bool linked = m >= (int)df::kDuoNight && m < (int)df::kDuoCount;
    if (duo_one[n] && !linked) {   // asked a separate sound: the knobs back first
        ca = (int)duo_back[n][0] - 1; cm = (int)duo_back[n][1] - 1;
        if (ca >= 0 && cm >= 0) { op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, ca); op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, cm); }
        duo_one[n] = 0; duo_tmp[n] = 0; duo_ex[n] = 0; duo_rec[n] = 0;
    }
    if (a >= 0 && (u32)a < (u32)df::kDuoBass) op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, a);
    if (m >= (int)df::kDuoBass && !linked) op1f_param_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, m - (int)df::kDuoBass);
    if (linked) { if (duo_one[n]) duo_one[n] = (u8)(m + 1); else duo_take(n, (u32)m, ca, cm, 6u); }
}
// ---- the dice (19 Dec 2026, John: "dice click"): a click on the grey knob rolls a fresh pair, a bass and one of its
// good melodies (duo_dice.h, tests/dice_gen.cpp), now and then (1 in 6) a linked sound instead; nothing else changes
#include "duo_dice.h"
static u32 dice_seed = 0x2545f491u;
static u32 dice_next(u32 ms) {
    u32 x = dice_seed ^ (ms * 0x9e3779b9u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    dice_seed = x;
    return x;
}
static u32 dice_pick(u32 r, u32 n) { return (u32)(((r >> 16) * n) >> 16); }   // 0 .. n - 1 (no division)
static void duo_dice(u32 n, u32 ms) {
    int ca = 0, cm = 0;
    op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, &ca);
    op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, &cm);
    const u32 was = duo_one[n] ? (u32)duo_one[n] - 1u : 0xffffu;
    for (u32 tries = 0; tries < 6u; ++tries) {
        const u32 r = dice_next(ms + tries);
        if (dice_pick(r, 6u) == 0u) {   // a linked sound
            const u32 id = (u32)df::kDuoNight + dice_pick(r << 8, (u32)df::kDuoLinked);
            if (id == was) continue;
            duo_choose(n, -1, (i32)id);
        } else {
            const u32 b = dice_pick(r << 8, (u32)df::kDuoBass);
            const unsigned long long mask = kDuoDice[b];
            u32 count = 0;
            for (u32 i = 0; i < (u32)df::kDuoMelody; ++i) count += (u32)((mask >> i) & 1ull);
            if (!count) continue;
            u32 k = dice_pick(r << 16 | (r >> 16), count), m = 0;
            for (; m < (u32)df::kDuoMelody; ++m) if ((mask >> m) & 1ull) { if (!k) break; --k; }
            if (!duo_one[n] && (int)b == ca && (int)m == cm) continue;
            duo_choose(n, (i32)b, (i32)((u32)df::kDuoBass + m));
        }
        break;
    }
    u32 f = 1u + dice_pick(dice_next(ms ^ 0x1234567u), 6u);
    if (f == dice_face) f = f == 6u ? 1u : f + 1u;
    dice_face = f; dice_at = ms | 1u;
}
static void follow_duo() {
    const u32 riding = op1f_riding(&op1f_card_dragonfly, DUO_ASK) & 0xffu;
    for (u32 n = 0; n < (u32)DUO_LINK_SOUNDS; ++n) {
        int a = -1, m = -1;
        if (!((riding >> n) & 1u)) { duo_last[n] = 0; duo_one[n] = 0; duo_tmp[n] = 0; duo_ex[n] = 0; duo_rec[n] = 0; duo_seen[n][0] = duo_seen[n][1] = 0; }
        if ((riding >> n) & 1u) {
            if (op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DAnchor, &a) != 0) a = -1;
            if (op1f_param_get(&op1f_card_dragonfly, DUO_ASK, n, df::DMove, &m) != 0) m = -1;
            if (a >= 0 && m >= 0) duo_walk(n, &a, &m);
            if (a >= 0 && m >= 0) {   // (the link speaks in sounds: each part's)
                if (duo_one[n]) { a = (int)duo_one[n] - 1; m = a; }
                else { u32 ia, im; df::duo_ids(a, m, &ia, &im); a = (int)ia; m = (int)im; }
            } else a = m = -1;
        }
        dragonfly_duo_link.anchor[n] = a; dragonfly_duo_link.move[n] = m;
        {   // (v4) a pair newly picked (a knob, Anchor Arp or the dice; not opening a saved sound) opens SLIDE at its sounds' own
            const unsigned short pair = a >= 0 && m >= 0 ? (unsigned short)((((u32)a << 7) | (u32)m) + 1u) : 0;
            if (pair && duo_pair_seen[n] && pair != duo_pair_seen[n]) {
                const u32 sa = df::duo_slide_of((u32)a), sm = df::duo_slide_of((u32)m);
                op1f_more_set(&op1f_card_dragonfly, DUO_ASK, n, df::DMSlide, (int)(sa > sm ? sa : sm));
            }
            if (pair) duo_pair_seen[n] = pair;
            if (!((riding >> n) & 1u)) duo_pair_seen[n] = 0;
        }
    }
    dragonfly_duo_link.riding = riding;
    const AaLink* l = link();
    {   // (19 Dec 2026, John) Anchor Arp's mixer: each layer's level is the duo's volume too (unity without it)
        const bool has = l && l->bytes >= (u32)AA_LINK_BYTES_19;
        const u32 lb = has ? l->level_bass : 0u, lm = has ? l->level_melody : 0u;
        df::duo_gain()[0] = lb ? df::level_gain(lb - 1u) : 32768;
        df::duo_gain()[1] = lm ? df::level_gain(lm - 1u) : 32768;
    }
    if (!l || l->bytes < (u32)AA_LINK_BYTES_15) return;
    const u32 asks = l->duo_asks;
    if (asks == st.duo_asks_seen) return;
    st.duo_asks_seen = asks;
    const u32 n = l->duo_sound;
    if (n >= 8u || !((riding >> n) & 1u)) return;
    duo_choose(n, l->duo_anchor, l->duo_move);
}

extern "C" void dragonfly_frame(const Op1fFrame* now) OP1F_NAMED("dragonfly_frame");
extern "C" void dragonfly_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!st.stood) {
        if (op1f_page_stand_in(&op1f_card_dragonfly, ASK, 0)) {
            st.stood = 1;
            st.fly_x = st.fly_tx = 240; st.fly_y = st.fly_ty = 140; st.fly_rate = 40;
        } else if (!st.refusal_said) {
            st.refusal_said = 1;
            op1f_log(2, LOG_FILE, 1, "dragonfly: the base did not take its page; T1 shows the base's blank page with its name");
        }
    }
    if (!st.said_link) {
        st.said_link = 1;
        op1f_log(3, LOG_FILE, 2, link() ? "dragonfly: anchor arp's link found: split, accent and sweep follow its notes"
                                        : "dragonfly: no link of anchor arp 8 on this unit: sweep follows its own clock");
        op1f_log(3, LOG_FILE, 3, "dragonfly: held pages offered: %u", op1f_hold_1);   // names the base's mark for op1f_page_hold
    }
    // Everything of a note lives in the voice memory render is handed: so Dragonfly may sound on several sounds at once.
    if (&op1f_sound_free_1 != 0) {
        const u32 room = op1f_sound_free();
        if (room < (u32)LEAN_ON_UNDER) df::lean_now = 1;
        else if (room > (u32)LEAN_OFF_OVER) df::lean_now = 0;
    }
    if (!st.twice && &op1f_extra_engine_twice != 0) st.twice = op1f_extra_engine_twice(&op1f_card_dragonfly, "dragonfly") ? 1u : 0u;
    if (!st.duo_twice && &op1f_extra_engine_twice != 0) st.duo_twice = op1f_extra_engine_twice(&op1f_card_dragonfly, "dragonfly duo") ? 1u : 0u;
    if (!st.duo_stood && op1f_page_stand_in(&op1f_card_dragonfly, DUO_ASK, 0)) st.duo_stood = 1;
    if (!st.fx_stood && op1f_page_stand_in(&op1f_card_dragonfly, FX_ASK, 0)) st.fx_stood = 1;
    work_out_sweep(now->ms);
    knob_loads();
    const u32 how = shown_how, where = shown_where, fhow = fx_how, fwhere = fx_where;
    favs_keep(now);
    preset_memory(now);
    if (how & (u32)OP1F_SHOWN_UP) { apply_fav_clicks(where, now->ms); apply_resets(where); apply_preset_turns(where); apply_row_turns(where); }
    follow_presets();
    wagons_keep();
    if (fhow & (u32)OP1F_SHOWN_UP) { apply_fx_resets(fwhere); apply_fx_turns(fwhere); }
    follow_duo();
    follow_notes(now->ms);
    const bool shift = (now->shift != 0) != (shift_latched != 0);
    const u32 uhow = duo_how, uwhere = duo_where;
    if (duo_reset_asks) {   // the other knobs' clicks: each value back to the middle, as made
        const u32 asks = duo_reset_asks;
        duo_reset_asks = duo_reset_asks & ~asks;
        if (uhow & (u32)OP1F_SHOWN_UP)
            for (u32 i = 2; i < 8u; ++i)   // bit k: the knob k's click, 4 + k with shift
                if ((asks >> i) & 1u) {
                    if (i == 2u) duo_dice(uwhere, now->ms);   // (v4) grey: the dice
                    else if (i == 3u) op1f_more_set(&op1f_card_dragonfly, (u32)DUO_ASK, uwhere, df::DMMorph, 50);   // orange: MORPH at 50, the presets as made
                    else if (i == 6u) op1f_more_set(&op1f_card_dragonfly, (u32)DUO_ASK, uwhere, df::DMSlide, 0);   // (v3) shift + grey: SLIDE off
                    else op1f_param_set(&op1f_card_dragonfly, (u32)DUO_ASK, uwhere, i == 5u ? (u32)df::DBalance : i, 50);   // grey's has nothing
                }
    }
    apply_duo_morph(uhow, uwhere);
    if (!link_live(link(), now->ms)) for (u32 n = 0; n < 8u; ++n) duo_aa_on[n] = 0;   // (19 Dec 2026, John: "anchor arp off, duo still shows use mixer") the mark goes when Anchor Arp stops, not at the next note
    apply_duo_bal(uhow, uwhere);
    centre_duo_bal();
    apply_duo_slide(uhow, uwhere);
    if (match_asks) {   // the sound knobs' clicks: (18 Dec 2026, John) both parts take the sound clicked, then the linked list; a click again, back
        const u32 asks = match_asks;
        match_asks = match_asks & ~asks;
        const u32 ask = (u32)DUO_ASK, w = uwhere;
        int a = 0, m = 0;
        if (w < (u32)DUO_LINK_SOUNDS && (uhow & (u32)OP1F_SHOWN_UP) && op1f_param_get(&op1f_card_dragonfly, ask, w, (u32)df::DAnchor, &a) == 0 && op1f_param_get(&op1f_card_dragonfly, ask, w, (u32)df::DMove, &m) == 0) {
            duo_click(w, asks, a, m);
        }
    }
    if (now->page == &op1f_card_dragonfly && now->canvas != 0 && ((how | fhow | uhow) & (u32)OP1F_SHOWN_UP)) {
        const u32 kind = (fhow & (u32)OP1F_SHOWN_UP) ? 2u
                       : (uhow & (u32)OP1F_SHOWN_UP) ? 4u : 1u;
        if (kind != last_kind) { pg.valid[0] = pg.valid[1] = pgx.valid[0] = pgx.valid[1] = pgu.valid[0] = pgu.valid[1] = 0; last_kind = kind; }
        op1f_page_hold(&op1f_card_dragonfly, 0);   // keep the picture: only what changed is painted
        static u32 help_was;
        const u32 helping = help_on;
        if (helping != help_was) { pg.valid[0] = pg.valid[1] = pgx.valid[0] = pgx.valid[1] = pgu.valid[0] = pgu.valid[1] = 0; help_was = helping; }
        if (kind == 4u) paint_duo(now->canvas, uwhere, uhow, shift, now->ms, op1f_frame_picture(now) & 1u, op1f_frame_held(now) != 0);
        else if (kind == 2u) paint_fx(now->canvas, fwhere, fhow, shift, now->ms, op1f_frame_picture(now) & 1u, op1f_frame_held(now) != 0);
        else paint(now->canvas, where, how, shift, now->ms, op1f_frame_picture(now) & 1u, op1f_frame_held(now) != 0);
        if (helping) paint_help(now->canvas, kind);
    }
}
