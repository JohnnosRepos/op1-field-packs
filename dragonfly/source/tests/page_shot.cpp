// Host pictures of Dragonfly's page: the pack's own frame function painting onto a stand-in for the unit's canvas
// (480 x 224, RGB565), written out as PPM files. The base's helpers are stood in for here; nothing of the unit's.
// Built for WebAssembly (four-byte addresses, as the unit's) and run by tests/page_shot.js:
//   clang --target=wasm32 -O1 -nostdlib -DOP1F_HOST -I<open-field>/module -Wl,--no-entry -Wl,--export-dynamic \
//     -o /tmp/page_shot.wasm tests/page_shot.cpp && node tests/page_shot.js /tmp/page_shot.wasm <folder>
#include "../dragonfly.cpp"
static void dragonfly_drums_shown(unsigned, unsigned) {}   // (19 Dec 2026) the drum mode left out: its page shots draw the engine's page
namespace dd { enum { MMorph = 3 }; }
static int g_label[8];
static void host_label(u32 i, bool white) { if (i < 8u) g_label[i] = white ? 1 : 0; }
#ifdef SHOT_T
static unsigned g_shot_t = SHOT_T;   // (set_t: a film of the swamp, one frame at a time)
extern "C" __attribute__((visibility("default"))) void set_t(unsigned t) { g_shot_t = t; }
#endif
extern "C" {
void* memset(void* d, int c, unsigned long n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
unsigned long strlen(const char* s) { unsigned long n = 0; while (s[n]) ++n; return n; }   // (clang 23 makes name loops calls of it)
void* memcpy(void* d, const void* s, unsigned long n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
}
static int iabs(int v) { return v < 0 ? -v : v; }

static unsigned short g_px[224][480];
static unsigned g_paint_calls, g_paint_px;   // what the page painted (stage 17 reads them)

#ifndef SHOT_PRESET
#define SHOT_PRESET 0   // (-DSHOT_PRESET=66: an arp, its own knobs)
#endif
#ifndef SHOT_TIMBRE
#define SHOT_TIMBRE 50   // (-DSHOT_TIMBRE=100: TIMBRE at its right end, the scope's full peak)
#endif
#ifndef SHOT_BRIGHT
#define SHOT_BRIGHT 50
#endif
#ifndef SHOT_MORPH
#define SHOT_MORPH 50
#endif
static int g_values[8] = {SHOT_PRESET, SHOT_BRIGHT, SHOT_TIMBRE, SHOT_MORPH, 50, 50, 50, 50};

extern "C" {
const Op1fCard op1f_card_dragonfly = {};
AaLink anchorarp_link = {(unsigned)sizeof(AaLink), 1u, 0, 0, 1, 5, 16, 0, 24, 2, {0}, {0}, {0}};
int op1f_extra_engine_twice(const Op1fCard*, const char*) { return 1; }
const unsigned op1f_hold_1 = 1;
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
void op1f_log(int, const char*, int, const char*, ...) {}
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
static unsigned char g_file[128]; static int g_file_n = -1, g_writes;   // favs.bin, as the disk would keep it
int op1f_read(const Op1fCard*, unsigned, const char*, void* b, unsigned room) {
    if (g_file_n < 0) return OP1F_NO_FILE;
    if ((unsigned)g_file_n > room) return OP1F_TOO_LARGE;
    memcpy(b, g_file, g_file_n); return g_file_n;
}
int op1f_write(const Op1fCard*, unsigned, const char*, const void* d, unsigned n) { memcpy(g_file, d, n); g_file_n = (int)n; ++g_writes; return (int)n; }
static int g_fx[4] = {0, 20, 20, 25}, g_more[9] = {50, 30, 40, 50, 4, -1, 50, 50, 50};
static unsigned g_fx_riding = 1;
#ifndef SHOT_DUO_PAN
#define SHOT_DUO_PAN 80
#endif
#ifndef SHOT_DUO_B
#define SHOT_DUO_B 1
#endif
#ifndef SHOT_DUO_M
#define SHOT_DUO_M 7
#endif
static int g_duo[8] = {SHOT_DUO_B, SHOT_DUO_M, 50, 50, 50, 50, 50, 50};   // dragonfly duo's knobs (ask 3), on synth 1
static int& param_of(unsigned ask, unsigned i) { return ask == 3 ? g_duo[i] : ask ? g_fx[i] : g_values[i]; }
int op1f_param_get(const Op1fCard*, unsigned ask, unsigned, unsigned i, int* out) { *out = param_of(ask, i); return 0; }
int op1f_param_heard(const Op1fCard*, unsigned ask, unsigned, unsigned i, int* out) { *out = param_of(ask, i); return 0; }
int op1f_param_set(const Op1fCard*, unsigned ask, unsigned, unsigned i, int v) { param_of(ask, i) = v; return 0; }
unsigned op1f_riding(const Op1fCard*, unsigned ask) { return ask >= 3 ? 1u : ask ? g_fx_riding : 1u; }
static int g_drum[8] = {0, 50, 50, 50, 50, 50, 50, 50};   // dragonfly drums' more values (ask 2)
static int g_smore[1] = {0};   // Dragonfly's own more value (ask 0): "more preset"
#ifndef SHOT_DUO_MORPH
#define SHOT_DUO_MORPH 50
#endif
#ifndef SHOT_SLIDE
#define SHOT_SLIDE 40
#endif
static int g_dmore[2] = {SHOT_DUO_MORPH, SHOT_SLIDE};   // dragonfly duo's more values (ask 3): MORPH, SLIDE (v3)
static int& more_of(unsigned ask, unsigned i) { return ask == 3 ? g_dmore[i < 2 ? i : 0] : ask == 2 ? g_drum[i] : ask == 0 ? g_smore[0] : g_more[i]; }
int op1f_more_get(const Op1fCard*, unsigned ask, unsigned, unsigned i, int* out) { *out = more_of(ask, i); return 0; }
int op1f_more_heard(const Op1fCard*, unsigned ask, unsigned, unsigned i, int* out) { *out = more_of(ask, i); return 0; }
int op1f_more_set(const Op1fCard*, unsigned ask, unsigned, unsigned i, int v) { more_of(ask, i) = v; return 0; }
// (19 Dec 2026) a wagon's kept text (OP1F_KEEP_HOSTED), one member "m" a wagon, as the base keeps it for the host
static char g_kept[64][48]; static int g_kept_sets;
static unsigned slen(const char* t) { unsigned n = 0; while (t[n]) ++n; return n; }
int op1f_value_get(const Op1fCard*, unsigned where, unsigned which, const char*, char* out, unsigned room) {
    if (where != 16u || which >= 64u || !g_kept[which][0]) return -2;
    const unsigned n = slen(g_kept[which]); if (n + 1u > room) return -3;
    for (unsigned i = 0; i <= n; ++i) out[i] = g_kept[which][i];
    return (int)n;
}
int op1f_value_set(const Op1fCard*, unsigned where, unsigned which, const char*, const char* text) {
    if (where != 16u || which >= 64u) return -1;
    const unsigned n = text ? slen(text) : 0u; if (n + 7u > 44u) return -3;   // {"m":...} within OP1F_HOSTED_KEPT_MOST
    for (unsigned i = 0; i <= n; ++i) g_kept[which][i] = text ? text[i] : 0;
    ++g_kept_sets; return 0;
}
static void put(int x, int y, unsigned c, int w = 256) {
    if (x < 0 || y < 0 || x >= 480 || y >= 224) return;
    if (w >= 256) { g_px[y][x] = (unsigned short)c; return; }
    const unsigned o = g_px[y][x];
    auto mix = [&](unsigned a, unsigned b) { return a + (((int)b - (int)a) * w >> 8); };
    const unsigned r = mix(o >> 11, c >> 11), gg = mix((o >> 5) & 63, (c >> 5) & 63), b = mix(o & 31, c & 31);
    g_px[y][x] = (unsigned short)((r << 11) | (gg << 5) | b);
}
void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) { ++g_paint_calls; if (w > 0 && h > 0) g_paint_px += (unsigned)(w * h); for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, c); }
void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned c) { ++g_paint_calls;
    const int n = iabs(x1 - x0) > iabs(y1 - y0) ? iabs(x1 - x0) : iabs(y1 - y0);
    for (int k = 0; k <= n; ++k) {
        const int x = n ? x0 + (x1 - x0) * k / n : x0, y = n ? y0 + (y1 - y0) * k / n : y0;
        for (int j = 0; j < width; ++j) for (int i = 0; i < width; ++i) put(x - width / 2 + i, y - width / 2 + j, c);
    }
}
static unsigned short g_mem[(480 * 224 + 212 * 224)];   // the swamp's working memory (ask 4)
void* op1f_memory(const Op1fCard*, unsigned ask) { return ask == 4 ? g_mem : 0; }
int op1f_paint_copy(void*, int x, int y, int w, int h, unsigned short* px, int stride) {
    ++g_paint_calls;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) if (x + i >= 0 && x + i < 480 && y + j >= 0 && y + j < 224) px[j * stride + i] = g_px[y + j][x + i];
    return 1;
}
void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* px, int stride, int key) {
    ++g_paint_calls; g_paint_px += (unsigned)(w * h);
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const unsigned p = px[j * stride + i]; if (key < 0 || p != (unsigned)key) put(x + i, y + j, p); }
}
void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned c) { ++g_paint_calls;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const int v = cover[j * stride + i]; if (v) put(x + i, y + j, c, v + (v >> 7)); }
}
}

static Op1fFrame fr;
static int g_took, g_seen[8];
extern "C" __attribute__((visibility("default"))) int fav_info(int i) { return i == 0 ? g_took : i == 1 ? g_writes : i == 2 ? g_file_n : i == 3 ? (int)fav_count() : g_seen[i - 4]; }
// stage 0: the page after a few notes; 1: with shift held; 2: shift + blue three genres on, blue two presets on (shown
// with shift held: the genre and where the preset stands in it).
extern "C" __attribute__((visibility("default"))) unsigned short* shot(int stage) {
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px;
    dragonfly_shown(0, OP1F_SHOWN_UP);
    if (stage == 0) {
        for (unsigned t = 0; t < 40; ++t) {
            fr.ms = 1000 + t * 33;
            if (t == 5) { last_pitch = 36; last_role = df::RLinked; last_vel = 100; notes_begun = notes_begun + 1; }
            if (t == 12) { last_pitch = 67; last_role = df::RLinked | df::RMove; last_vel = 120; notes_begun = notes_begun + 1; }
            dragonfly_frame(&fr);
        }
    } else if (stage == 1) {
        fr.shift = 1; g_values[4] = 70; g_values[7] = 80; g_values[6] = 70; g_values[5] = 64; g_values[3] = 73; dragonfly_frame(&fr); fr.shift = 0;
    } else if (stage == 3 || stage == 4) {   // dragonfly fx's page: the preset's settings put on it, then (4) the shift row
        dragonfly_shown(0, 0); dragonfly_fx_shown(0, OP1F_SHOWN_UP);
        if (stage == 3) { g_values[0] = 66; g_smore[0] = 0; }
        if (stage == 4) { fr.shift = 1; g_more[7] = 85; }   // (14 Dec) MORPH turned well right
        if (stage == 4) {   // (14 Dec, the T3 re-layout) the blue knob turns chorus, and the third with shift drive: +3 and +7
            Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.mine = 1; in.key = 0; in.turn = 3 * 1024;
            dragonfly_input(&in); in.shift = 1; in.key = 2; in.turn = 7 * 1024; dragonfly_input(&in);
        }
        for (unsigned t = 0; t < 12; ++t) { fr.ms += 33; dragonfly_frame(&fr); }
        fr.shift = 0;
        dragonfly_fx_shown(0, 0); dragonfly_shown(0, OP1F_SHOWN_UP);
    } else if (stage == 5) {   // the engine's page on a sound without dragonfly fx: the hint
        g_fx_riding = 0;
        for (unsigned t = 0; t < 4; ++t) { fr.ms += 33; dragonfly_frame(&fr); }
        g_fx_riding = 1;
    } else if (stage == 8) {   // the blue knob clicked: the preset marked (written), with notes rippling the pond
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_DOWN; in.key = 54; in.mine = 1; in.thread = 1;
        const int took = dragonfly_input(&in); in.what = OP1F_UP; dragonfly_input(&in);
        for (unsigned t = 0; t < 30; ++t) {
            fr.ms += 33;
            if (t == 2 || t == 14) { last_pitch = t == 2 ? 40 : 50; last_role = df::RLinked; notes_begun = notes_begun + 1; }
            dragonfly_frame(&fr);
        }
        g_took = took;
    } else if (stage == 12 || stage == 13) {   // dragonfly duo's page on synth 1: notes played, then (13) with shift
        dragonfly_shown(0, 0); dragonfly_duo_shown(0, OP1F_SHOWN_UP);
#ifdef SHOT_ONE
        duo_one[0] = (unsigned char)(SHOT_ONE + 1);   // (-DSHOT_ONE=n: a click gave both parts sound n)
#endif
        g_duo[2] = 78; g_duo[3] = 22; g_duo[4] = 85; g_duo[5] = 66; g_duo[6] = 18; g_duo[7] = SHOT_DUO_PAN;
        for (unsigned t = 0; t < 30; ++t) {
            if (t % 4 == 0) { last_pitch = t % 8 ? 67 : 43; last_role = df::RLinked | (t % 8 ? df::RMove : 0); last_vel = 90; notes_begun = notes_begun + 1; }
            fr.ms += 33; dragonfly_frame(&fr);
        }
#ifdef SHOT_SKY
        {   // (-DSHOT_SKY=n: n ms into the next shooting star in the header's gap)
            unsigned p = (fr.ms >> 12) + 1;
            for (;; ++p) { unsigned h = p * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; if (h & 3u) break; }
            fr.ms = (p << 12) + SHOT_SKY - 66; dragonfly_frame(&fr); fr.ms += 33;
            if (stage != 13) dragonfly_frame(&fr);
            fr.ms += 33; if (stage != 13) dragonfly_frame(&fr);
        }
#endif
#ifdef SHOT_AA_ON
        for (u32 i = 0; i < 8u; ++i) duo_aa_on[i] = 1;   // (Anchor Arp plays every duo sound: no BALANCE)
#endif
#ifdef SHOT_BAL_MSG
        duo_bal_blocked = duo_bal_blocked + 1u;   // (BALANCE just turned while Anchor Arp sets the levels)
#endif
#ifdef SHOT_T
        fr.ms = g_shot_t; dragonfly_frame(&fr); fr.ms += 33; dragonfly_frame(&fr);   // (-DSHOT_T=ms: the swamp at that time, for the water and the crocodile)
#endif
#ifdef SHOT_DICE
        {   // (-DSHOT_DICE=t: the dice rolled t ms ago; 600 settled)
            duo_dice(0, fr.ms);
#ifdef SHOT_FACE
            dice_face = SHOT_FACE;   // (-DSHOT_FACE=n: the face it lands on)
#endif
            const unsigned start = fr.ms;
            while (fr.ms - start + 33 <= (unsigned)SHOT_DICE) { fr.ms += 33; dragonfly_frame(&fr); }
            fr.ms = start + SHOT_DICE; dragonfly_frame(&fr);
        }
#endif
        if (stage == 13) { fr.shift = 1; fr.ms += 33; dragonfly_frame(&fr); fr.shift = 0; }
        dragonfly_duo_shown(0, 0); dragonfly_shown(0, OP1F_SHOWN_UP);
    } else if (stage >= 14 && stage <= 18) {   // (19 Dec 2026) the swamp: 14 MORPH just turned (orange), 18 half settled, 15 the same
        // settled 1.7 s later, 16 BRIGHTNESS just turned, 17 four seconds of the idle page for its cost (cost(0/1))
        dragonfly_shown(0, 0); dragonfly_duo_shown(0, OP1F_SHOWN_UP);
        g_duo[2] = 78; g_duo[3] = 22; g_duo[4] = 85; g_duo[5] = 66; g_duo[6] = 18; g_duo[7] = SHOT_DUO_PAN;
        for (unsigned t = 0; t < 30; ++t) {
            if (t % 4 == 0) { last_pitch = t % 8 ? 67 : 43; last_role = df::RLinked | (t % 8 ? df::RMove : 0); last_vel = 90; notes_begun = notes_begun + 1; }
            fr.ms += 33; dragonfly_frame(&fr);
        }
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.mine = 1;
        if (stage == 14 || stage == 15 || stage == 18) {
            in.shift = 0; in.key = 3;
            for (int k = 0; k < 6; ++k) { in.turn = 4 * 1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); }
            if (stage == 15 || stage == 18) for (int k = 0; k < (stage == 15 ? 55 : 22); ++k) { fr.ms += 33; dragonfly_frame(&fr); }   // 18: half settled
            else { fr.ms += 33; dragonfly_frame(&fr); }
            fr.shift = 0;
        } else if (stage == 16) {
            g_duo[2] = 96; fr.ms += 33; dragonfly_frame(&fr); fr.ms += 33; dragonfly_frame(&fr);
        } else {
            g_paint_calls = 0; g_paint_px = 0;
            for (int k = 0; k < 120; ++k) { fr.ms += 33; dragonfly_frame(&fr); }
        }
        dragonfly_duo_shown(0, 0); dragonfly_shown(0, OP1F_SHOWN_UP);
    } else if (stage == 11) {   // 11 (John 14 Dec): shift + blue on to flagship's first, then blue back: the last favourite
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.key = 0; in.mine = 1;
        in.shift = 1; in.turn = -40 * 1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr);
        in.turn = 1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); g_seen[4] = (int)preset_at(0, false);
        in.shift = 0; in.turn = -1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); g_seen[5] = (int)preset_at(0, false);
        g_seen[6] = fav_browsing(0, preset_at(0, false)) ? 1 : 0; g_seen[7] = fav_last();
        for (unsigned t = 0; t < 4; ++t) { fr.ms += 33; dragonfly_frame(&fr); }
    } else if (stage == 9 || stage == 10) {   // 9: shift + blue far left: favourites; 10: blue on within it, then back out
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.key = 0; in.mine = 1;
        if (stage == 9) {
            // mark two more presets first: step on twice in the genre, clicking each
            for (int i = 0; i < 2; ++i) {
                in.what = OP1F_TURN; in.turn = 1024; in.shift = 0; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr);
                in.what = OP1F_DOWN; in.key = 54; dragonfly_input(&in); in.key = 0; fr.ms += 33; dragonfly_frame(&fr);
            }
            in.what = OP1F_TURN; in.shift = 1; in.turn = -40 * 1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr);
            g_seen[0] = (int)preset_at(0, false);
        } else {
            in.turn = 1024; dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); g_seen[1] = (int)preset_at(0, false);
            dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); g_seen[2] = (int)preset_at(0, false);
            dragonfly_input(&in); fr.ms += 33; dragonfly_frame(&fr); g_seen[3] = (int)preset_at(0, false);   // stops at the last
        }
        for (unsigned t = 0; t < 4; ++t) { fr.ms += 33; dragonfly_frame(&fr); }
    } else {
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.key = 0; in.mine = 1; in.turn = 1024;
        in.shift = 1; in.turn = 3 * 1024; dragonfly_input(&in);   // shift + blue: three genres on (vintage to 90s)
        fr.ms += 33; dragonfly_frame(&fr);
        in.shift = 0; in.turn = 1024;
        for (int i = 0; i < 2; ++i) dragonfly_input(&in);         // blue: two presets on, within 90s
        fr.ms += 33; dragonfly_frame(&fr);
        fr.shift = 1; fr.ms += 33; dragonfly_frame(&fr); fr.shift = 0;
    }
    return &g_px[0][0];
}
// (14 Dec 2026) knob clicks on dragonfly fx's page: chorus, MIX and (with shift) speed turned away, then clicked; answers
// the three values after the clicks, and the shift row's speed, packed: chorus | mix << 8 | speed << 16
extern "C" __attribute__((visibility("default"))) int fx_clicks() {
    dragonfly_shown(0, 0); dragonfly_drums_shown(8, 0); fr.mode = 0; dragonfly_fx_shown(0, OP1F_SHOWN_UP);
    g_more[dfx::MFor] = g_values[0];
    g_fx[1] = 77; g_more[dfx::MMorph] = 90; g_more[dfx::MSpeed] = 99;
    Op1fInput in = {}; in.bytes = 40; in.mine = 1;
    in.what = OP1F_DOWN; in.key = 54; dragonfly_input(&in); in.what = OP1F_UP; dragonfly_input(&in);
    in.what = OP1F_DOWN; in.key = 57; dragonfly_input(&in); in.what = OP1F_UP; dragonfly_input(&in);
    in.what = OP1F_DOWN_SHIFT; in.shift = 1; in.key = 54; dragonfly_input(&in); in.what = OP1F_UP; dragonfly_input(&in);
    fr.ms += 33; dragonfly_frame(&fr);
    return g_fx[1] | (g_more[dfx::MMorph] << 8) | (g_more[dfx::MSpeed] << 16);
}
// (14 Dec 2026, John: "Morph knob still makes settings left right flicker between white and grey when it's turned")
// MORPH swept a step every `every` frames (33 ms apart) across and back on page 0 (the engine's, preset p), 1 (dragonfly
// fx's) or 2 (the drums'); each side label's brightest pixel is read every frame while it turns, and the answer is how
// many times any label changed between lit and unlit in that time (0: steady).
static int g_lit_frames, g_log[16], g_nlog;
extern "C" __attribute__((visibility("default"))) int change_log(int i) { return i < 0 ? g_nlog : g_log[i]; }
extern "C" __attribute__((visibility("default"))) int lit_frames() { return g_lit_frames; }
static int label_lit(int i, int) { return g_label[i]; }   // as the page last painted it
extern "C" __attribute__((visibility("default"))) int morph_sweep(int page, int p, int every, int n) {
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px;
    dragonfly_shown(0, 0); dragonfly_fx_shown(0, 0); dragonfly_drums_shown(8, 0); fr.mode = 0; fr.shift = 0;
    if (page == 0) dragonfly_shown(0, OP1F_SHOWN_UP);
    else if (page == 1) dragonfly_fx_shown(0, OP1F_SHOWN_UP);
    else { dragonfly_drums_shown(8, OP1F_SHOWN_UP); fr.mode = 1; }
    g_values[0] = p; g_more[dfx::MFor] = p;
    int* knob = page == 0 ? &g_values[3] : page == 1 ? &g_more[dfx::MMorph] : &g_drum[dd::MMorph];
    *knob = 50; for (int t = 0; t < 70; ++t) { fr.ms += 33; dragonfly_frame(&fr); }   // settled, not turning
    int changes = 0, last[8], first = 1; g_lit_frames = 0; g_nlog = 0;
    int stop = every >= 1000 ? every - 1000 : -1; if (stop >= 0) every = 1;
    for (int k = 0; k < 400; ++k) {
        if (k == stop) return -1;
        if (k % every == 0) { const int s = k / every; *knob = s <= 100 ? s : 200 - s; if (s > 200) break; }
        fr.ms += 33; dragonfly_frame(&fr);
        for (int i = 0; i < n; ++i) { const int l = label_lit(i, n); g_lit_frames += l; if (!first && l != last[i]) { ++changes; if (g_nlog < 16) g_log[g_nlog++] = k * 100 + i * 10 + l; } last[i] = l; }
        first = 0;
    }
    *knob = 50; fr.mode = 0;
    dragonfly_fx_shown(0, 0); dragonfly_drums_shown(8, 0); dragonfly_shown(0, OP1F_SHOWN_UP);
    return changes;
}
extern "C" __attribute__((visibility("default"))) unsigned short* pixels() { return &g_px[0][0]; }
extern "C" __attribute__((visibility("default"))) int assign_count(int p) { Assign as[8]; return (int)synth_assigns(df::preset_index(p), 0, as); }
// (14 Dec 2026) the night: the page dt ms on (with a note now and then, so the bat may fly; the first call moves the
// clock past the first 40 s), and the bat's flights so far and its start
extern "C" __attribute__((visibility("default"))) void night_step(int dt) {
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px;
    if (fr.ms < 41000u) fr.ms = 41000u;
    last_pitch = 60; last_role = df::RLinked; last_vel = 90; notes_begun = notes_begun + 1;
    for (int k = 0; k < dt; k += 33) { fr.ms += 33; dragonfly_frame(&fr); }
}
extern "C" __attribute__((visibility("default"))) int bat_info(int i) { return i == 0 ? (int)bat_n : i == 1 ? (int)bat_at : i == 2 ? (int)frog_at : i == 3 ? (int)fish_at : (int)fr.ms; }
// Dragonfly's per-preset tweaks (15 Dec 2026): 0 when they all behave, else the number of the check that failed
extern "C" __attribute__((visibility("default"))) int preset_mem_check() {
    pmem_loaded = 1;
    for (unsigned p = 0; p < PMEM_PRESETS; ++p) pmem.kept[p] = 0;
    const unsigned a = df::kGenreList[0], b = df::kGenreList[1];
    set_preset_at(0, a);
    for (int i = 1; i < 8; ++i) g_values[i] = 50;
    g_values[1] = 80; g_values[3] = 20; g_values[7] = 65;
    put_preset(0, (int)a, (int)b);
    for (int i = 1; i < 8; ++i) if (g_values[i] != 50) return 1;   // an untouched preset: as made
    g_values[2] = 33; g_values[5] = 71; g_values[6] = 12;
    put_preset(0, (int)b, (int)a);
    if (g_values[1] != 80 || g_values[3] != 20 || g_values[7] != 65 || g_values[2] != 50) return 2;   // the first's own
    put_preset(0, (int)a, (int)b);
    if (g_values[2] != 33 || g_values[5] != 71 || g_values[6] != 12 || g_values[1] != 50) return 3;   // the second's own
    reset_asks = (1u << 2) | (1u << 5) | (1u << 6);
    apply_resets(0);
    if (pmem.kept[b]) return 4;   // clicked back to the middle: as made again
    pmem_dirty = 0;
    for (int i = 1; i < 8; ++i) g_values[i] = 50;
    return 0;
}
extern "C" __attribute__((visibility("default"))) int value(int i) { return i == 8 ? g_smore[0] : g_values[i]; }
extern "C" __attribute__((visibility("default"))) int drum_value(int i) { return g_drum[i]; }
extern "C" __attribute__((visibility("default"))) int fx_value(int i) { return i < 4 ? g_fx[i] : g_more[i - 4]; }
// pan: of n movement notes at a pan knob value, how many leave the middle (and how many anchor notes do: none)
extern "C" __attribute__((visibility("default"))) int pan_out(int pan, int n, int anchor) {
    int out = 0;
    for (int i = 0; i < n; ++i) if (place_of(pan, anchor ? df::RLinked : (df::RLinked | df::RMove)) != 0) ++out;
    return out;
}

// (19 Dec 2026, John) a click to link, a walk to a linked sound, a click to unlock, a click to link again: back on that linked sound.
// 0 when it is; a click that took an unlinked sound is not remembered (linking again takes the sound clicked).
extern "C" __attribute__((visibility("default"))) int probe_duolast() {
    int bad = 0;
    duo_last[0] = 0; duo_one[0] = 0; duo_ex[0] = 0;
    duo_click(0, 1u, 5, 5);                              // link: the sound clicked
    if (!duo_one[0]) bad |= 1;
    duo_one[0] = (unsigned char)(df::kDuoNight + 3 + 1);   // walked to a linked sound
    duo_click(0, 1u, 5, 5);                              // unlock
    for (int i = 0; i < 20 && duo_one[0]; ++i) { int a = 0, m = 0; duo_walk(0, &a, &m); }
    if (duo_one[0]) bad |= 2;
    duo_click(0, 1u, 9, 9);                              // link again
    if ((int)duo_one[0] != df::kDuoNight + 3 + 1) bad |= 4;
    duo_one[0] = 0; duo_ex[0] = 0; duo_last[0] = 0;
    duo_click(0, 1u, 5, 5);                              // link, but walk nowhere linked: unlock, link again takes the sound clicked
    const int first = duo_one[0];
    duo_one[0] = 0; duo_ex[0] = 0;
    duo_click(0, 1u, 5, 5);
    if (duo_one[0] != first) bad |= 8;
    duo_one[0] = 0; duo_ex[0] = 0; duo_last[0] = 0;
    return bad;
}

// (19 Dec 2026, John) Anchor Arp's mixer level as the duo's volume: unity as played (5) and for a fixed velocity, quieter below it, louder above, in steps.
extern "C" __attribute__((visibility("default"))) int probe_gain() {
    int bad = 0;
    if (df::level_gain(5) != 32768 || df::level_gain(11) != 32768 || df::level_gain(15) != 32768) bad |= 1;
    for (unsigned i = 1; i <= 10; ++i) if (df::level_gain(i) <= df::level_gain(i - 1)) bad |= 2;
    if (df::level_gain(0) > 9000 || df::level_gain(10) > 42000) bad |= 4;
    return bad;
}

extern "C" __attribute__((visibility("default"))) int cost(int i) { return i == 0 ? (int)g_paint_px : i == 1 ? (int)g_paint_calls : g_dmore[0]; }

// (19 Dec 2026, John: hop on upright bass + a melody, everything in the melody's sound) the link's matching on its own:
// an octave pattern whose two layers share note names, the sound's octave moving what the engine plays by `off`
// octaves, the melody muted or not (its notes told as unplayed). Each step Anchor Arp tells the bass and the melody,
// then dd's voices start in either order. Answers wrong << 16 | matched: notes given the other layer's role, notes
// matched at all (of the played ones). link_test_old: the matching as it was (exact pitch, else the newest of the same
// note name, muted notes not marked).
static u32 old_role_of(u32 step) {
    const AaLink* l = link();
    const i32 note = (df::note_of(step) + 128) >> 8;
    const u32 head = l->head, now = l->pulses;
    i32 best = -1; u32 best_exact = 0;
    for (u32 back = 1; back <= (u32)AA_LINK_PLACES && back <= head; ++back) {
        const u32 n = head - back, place = n & (u32)(AA_LINK_PLACES - 1);
        if (taken[place] == n + 1u) continue;
        if (now - l->at[place] > 48u) continue;
        const i32 pitch = (i32)l->pitch[place];
        if (pitch == note) { best = (i32)place; best_exact = n + 1u; break; }
        if (best < 0 && df::mod12(pitch - note) == 0) { best = (i32)place; best_exact = n + 1u; }
    }
    if (best < 0) return 0;
    taken[best] = best_exact;
    return (u32)l->role[best] | (u32)df::RLinked;
}
static int g_bend;   // semitones the engine hears off what was sent (glide, bend, a pitch LFO)
static u32 link_run(int off, int mute_melody, int melody_first, int old) {
    for (u32 i = 0; i < (u32)AA_LINK_PLACES; ++i) taken[i] = 0;
    for (u32 o = 0; o < 7u; ++o) oct_score[o] = 0;
    anchorarp_link.head = 0; anchorarp_link.pulses = 1000;
    static const unsigned char BASS[8] = {36, 36, 48, 36, 43, 43, 55, 43}, MEL[8] = {60, 72, 60, 72, 67, 79, 67, 79};
    u32 wrong = 0, matched = 0;
    for (u32 s = 0; s < 64u; ++s) {
        const unsigned char b = BASS[s & 7u], m = MEL[s & 7u];
        for (u32 k = 0; k < 2u; ++k) {   // told: the bass, then the melody
            const u32 n = anchorarp_link.head, place = n & (u32)(AA_LINK_PLACES - 1);
            const bool mel = k == 1u;
            anchorarp_link.pitch[place] = mel ? m : b;
            anchorarp_link.role[place] = (u8)((mel ? AA_ROLE_MOVE : AA_ROLE_ARP) | (mel && mute_melody && !old ? AA_ROLE_UNPLAYED : 0));
            anchorarp_link.at[place] = anchorarp_link.pulses;
            anchorarp_link.head = n + 1u;
        }
        for (u32 k = 0; k < 2u; ++k) {   // dd's voices begin
            const bool mel = melody_first ? k == 0u : k == 1u;
            if (mel && mute_melody) continue;
            const int p = (mel ? m : b) + off * 12 + g_bend;
            if (p < 0 || p > 127) continue;
            const u32 r = old ? old_role_of(df::kNoteStep[p]) : role_of(df::kNoteStep[p]);
            if (!r) continue;
            ++matched;
            if (((r & (u32)df::RMove) != 0) != mel) ++wrong;
        }
        anchorarp_link.pulses += 12u;
    }
    return wrong << 16 | matched;
}
extern "C" __attribute__((visibility("default"))) void link_bend(int b) { g_bend = b; }
extern "C" __attribute__((visibility("default"))) unsigned link_test(int off, int mute, int mfirst) { return link_run(off, mute, mfirst, 0); }
extern "C" __attribute__((visibility("default"))) unsigned link_test_old(int off, int mute, int mfirst) { return link_run(off, mute, mfirst, 1); }
// (19 Dec 2026, release) the help box on Dragonfly's page (0), dragonfly fx's (1) and dragonfly duo's (2): its title, with the version
extern "C" __attribute__((visibility("default"))) unsigned short* help_shot(int page) {
    shot(1);
    dragonfly_shown(0, 0); dragonfly_fx_shown(0, 0); dragonfly_duo_shown(0, 0);
    if (page == 0) dragonfly_shown(0, OP1F_SHOWN_UP); else if (page == 1) dragonfly_fx_shown(0, OP1F_SHOWN_UP); else dragonfly_duo_shown(0, OP1F_SHOWN_UP);
    help_on = 1; fr.ms += 33; dragonfly_frame(&fr); fr.ms += 33; dragonfly_frame(&fr);
    help_on = 0;
    return &g_px[0][0];
}
// (19 Dec 2026, John: the browser's "jove pluck" opened "chorus pwm pad") a browser sound holds the knob alone: after a sound
// on preset 201, the knob put at 42 with more preset left as it was plays 42; Dragonfly's own pick of 250 stays 250
extern "C" __attribute__((visibility("default"))) int probe_knob_load() {
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px; fr.ms = 5000;
    op1f_param_set(&op1f_card_dragonfly, ASK, 0, df::PPreset, 128); op1f_more_set(&op1f_card_dragonfly, ASK, 0, 0, 121 + 201);
    for (int i = 0; i < 3; ++i) { fr.ms += 33; dragonfly_frame(&fr); }
    int bad = (int)preset_at(0, false) != 201 ? 1 : 0;
    op1f_param_set(&op1f_card_dragonfly, ASK, 0, df::PPreset, 42);
    for (int i = 0; i < 3; ++i) { fr.ms += 33; dragonfly_frame(&fr); }
    if ((int)preset_at(0, false) != 42) bad |= 2;
    set_preset_at(0, 250);
    for (int i = 0; i < 3; ++i) { fr.ms += 33; dragonfly_frame(&fr); }
    if ((int)preset_at(0, false) != 250) bad |= 4;
    set_preset_at(0, 7);
    for (int i = 0; i < 3; ++i) { fr.ms += 33; dragonfly_frame(&fr); }
    if ((int)preset_at(0, false) != 7) bad |= 8;
    return bad;
}

// (19 Dec 2026) dragonfly fx on a wagon (base 44): its more values kept per wagon, in the wagon's kept text
extern "C" __attribute__((visibility("default"))) int probe_wagons() {
    int bad = 0;
    const u32 w = 3u, place = (u32)OP1F_PLACE_HOSTED + w;
    for (u32 i = 0; i < 8u; ++i) g_more[i] = 77;   // the sound's own (place 0) values: a wagon must not touch them
    wagon_ran[w] = 1; wagons_keep();
    if (!wagon_ok[w] || wagon_more[w][dfx::MMorph] != 50 || wagon_more[w][dfx::MTime] != 4) bad |= 1;   // no text: the starts
    int v = 0; fx_more_get(place, dfx::MFor, &v); if (v != -1) bad |= 2;   // no preset on a wagon
    fx_more_set(place, dfx::MMorph, 70);
    if (wagon_more[w][dfx::MMorph] != 70 || g_kept_sets != 1) bad |= 4;
    i32 back[dfx::MCount]; if (!wagon_parse(g_kept[w], back) || back[dfx::MMorph] != 70 || back[dfx::MTime] != 4) bad |= 8;
    if (slen(g_kept[w]) + 7u > 44u) bad |= 16;   // fits the wagon's 44 bytes
    i32 other[dfx::MCount] = {10, 20, 30, 40, 6, -1, 60, 90, 25};   // the host hands another wagon's text (a train loaded)
    wagon_write(other, g_kept[w]); wagons_keep();
    if (wagon_more[w][dfx::MMorph] != 90 || wagon_more[w][dfx::MTilt] != 25 || wagon_more[w][dfx::MTime] != 6) bad |= 32;
    dragonfly_fx_shown(place, OP1F_SHOWN_UP);   // its page on a wagon: a turn of MIX (slot 3) moves the wagon's own value
    fx_turns[3] += 2u; ++fx_turned; apply_fx_turns(place);
    if (wagon_more[w][dfx::MMorph] <= 90 || g_more[dfx::MMorph] != 77) bad |= 64;
    fx_reset_asks = 1u << 3; apply_fx_resets(place);   // its click: back to the start
    if (wagon_more[w][dfx::MMorph] != 50) bad |= 128;
    dragonfly_fx_reset(place, 0); g_kept[w][0] = 0; wagons_keep();   // a new instance there, its text gone: the starts
    if (wagon_more[w][dfx::MMorph] != 50 || wagon_more[w][dfx::MTilt] != 50) bad |= 256;
    for (u32 i = 0; i < 8u; ++i) if (g_more[i] != 77) bad |= 512;
    dragonfly_fx_shown(0, 0);
    return bad;
}
// (19 Dec 2026, John: on a wagon "tone not at all and speed only showed 2 bars") every shift-row knob on a wagon's page,
// turned all the way down and all the way up, with shift known by its key (the turn's own flag 0) and by the flag:
// each covers its whole range; the first row and the sound's own values stay put.
extern "C" __attribute__((visibility("default"))) int probe_wagon_shift() {
    int bad = 0;
    const u32 w = 5u, place = (u32)OP1F_PLACE_HOSTED + w;
    g_kept[w][0] = 0; wagon_ran[w] = 1; dragonfly_fx_reset(place, 0); wagons_keep();
    for (u32 i = 0; i < 8u; ++i) g_more[i] = 77;
    dragonfly_fx_shown(place, OP1F_SHOWN_UP);
    static const int idx[4] = {dfx::MSpeed, dfx::MTime, -1, dfx::MTilt};   // SPEED TIME DRIVE(param 0) TONE
    for (int how = 0; how < 2; ++how) {
        const int morph0 = wagon_more[w][dfx::MMorph];
        Op1fInput sh = {}; sh.bytes = 40; sh.key = KEY_SHIFT; sh.mine = 1;
        if (how == 0) { sh.what = OP1F_DOWN; dragonfly_input(&sh); }
        for (int k = 0; k < 4; ++k) for (int dir = -1; dir <= 1; dir += 2) {
            for (int t = 0; t < 60; ++t) {
                Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.mine = 1; in.key = (unsigned)k; in.turn = dir * 4 * 1024;
                in.shift = how == 1 ? 1u : 0u;
                dragonfly_input(&in); apply_fx_turns(place);
            }
            int v = 0;
            if (idx[k] < 0) op1f_param_get(&op1f_card_dragonfly, FX_ASK, place, 0, &v); else fx_more_get(place, (u32)idx[k], &v);
            const int want = dir < 0 ? 0 : (idx[k] == dfx::MTime ? 7 : 100);
            if (v != want) bad |= 1 << (how * 8 + k * 2 + (dir > 0));
        }
        if (wagon_more[w][dfx::MMorph] != morph0) bad |= 1 << 20;   // MIX, the first row's, untouched
        if (how == 0) { sh.what = OP1F_UP; dragonfly_input(&sh); }
    }
    i32 back[dfx::MCount]; if (!wagon_parse(g_kept[w], back) || back[dfx::MTilt] != 100 || back[dfx::MSpeed] != 100) bad |= 1 << 21;
    wagons_keep(); if (wagon_more[w][dfx::MTilt] != 100) bad |= 1 << 22;   // the next frame keeps it
    for (u32 i = 0; i < 8u; ++i) if (g_more[i] != 77) bad |= 1 << 23;
    dragonfly_fx_shown(0, 0);
    return bad;
}
// (19 Dec 2026, John: "tone does not move at all") the shift row's TONE ring redrawn when TONE alone moves: the
// header's pixels differ after a turn of TONE and nothing else.
extern "C" __attribute__((visibility("default"))) int probe_tone_redraw() {
    const u32 w = 3u, place = (u32)OP1F_PLACE_HOSTED + w;
    static Op1fFrameHeld fh;   // base 33's frame: the picture held from frame to frame, as on the unit
    fh.frame.bytes = 48; fh.frame.page = &op1f_card_dragonfly; fh.frame.canvas = g_px; fh.frame.shift = 1; fh.picture = 0; fh.held = 0;
    i32 v[dfx::MCount] = {60, 45, 40, 70, 5, -1, 50, 35, 20};
    wagon_write(v, g_kept[w]); wagon_ran[w] = 1; dragonfly_fx_reset(place, 0);
    dragonfly_shown(0, 0); dragonfly_duo_shown(0, 0); dragonfly_fx_shown(place, OP1F_SHOWN_UP);
    for (unsigned t = 0; t < 3; ++t) { fh.frame.ms = 9000 + t * 33; dragonfly_frame(&fh.frame); fh.held = 1; }
    static unsigned short before[64][480];
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 480; ++x) before[y][x] = g_px[y][x];
    fx_more_set(place, dfx::MTilt, 90);
    fh.frame.ms += 33; dragonfly_frame(&fh.frame);
    int diff = 0;
    for (int y = 0; y < 64; ++y) for (int x = 360; x < 480; ++x) if (before[y][x] != g_px[y][x]) ++diff;
    dragonfly_fx_shown(0, 0);
    return diff ? 0 : 1;
}
// (19 Dec 2026) dragonfly fx's page on fx train's wagon 3: (0) its own values, (1) the shift row
extern "C" __attribute__((visibility("default"))) unsigned short* wagon_shot(int shift) {
    const u32 w = 3u, place = (u32)OP1F_PLACE_HOSTED + w;
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px; fr.shift = shift ? 1 : 0;
    i32 v[dfx::MCount] = {60, 45, 40, 70, 5, -1, 50, 35, 65};
    wagon_write(v, g_kept[w]); wagon_ran[w] = 1;
    g_fx[0] = 10; g_fx[1] = 55; g_fx[2] = 30; g_fx[3] = 40;
    dragonfly_shown(0, 0); dragonfly_duo_shown(0, 0); dragonfly_fx_shown(place, OP1F_SHOWN_UP);
    for (unsigned t = 0; t < 3; ++t) { fr.ms = 5000 + t * 33; dragonfly_frame(&fr); }
    fr.shift = 0;
    return &g_px[0][0];
}
