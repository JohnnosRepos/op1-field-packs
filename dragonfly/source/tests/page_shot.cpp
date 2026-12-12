// Host pictures of Dragonfly's page: the pack's own frame function painting onto a stand-in for the unit's canvas
// (480 x 224, RGB565), written out as PPM files. The base's helpers are stood in for here; nothing of the unit's.
// Built for WebAssembly (four-byte addresses, as the unit's) and run by tests/page_shot.js:
//   clang --target=wasm32 -O1 -nostdlib -DOP1F_HOST -I<open-field>/module -Wl,--no-entry -Wl,--export-dynamic \
//     -o /tmp/page_shot.wasm tests/page_shot.cpp && node tests/page_shot.js /tmp/page_shot.wasm <folder>
#include "../dragonfly.cpp"
extern "C" {
void* memset(void* d, int c, unsigned long n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, unsigned long n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
}
static int iabs(int v) { return v < 0 ? -v : v; }

static unsigned short g_px[224][480];
static int g_values[8] = {0, 50, 50, 50, 50, 50, 50, 50};

extern "C" {
const Op1fCard op1f_card_dragonfly = {};
AaLink anchorarp_link = {(unsigned)sizeof(AaLink), 1u, 0, 0, 1, 5, 16, 0, 24, 2, {0}, {0}, {0}};
int op1f_extra_engine_twice(const Op1fCard*, const char*) { return 1; }
const unsigned op1f_hold_1 = 1;
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
void op1f_log(int, const char*, int, const char*, ...) {}
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
int op1f_param_get(const Op1fCard*, unsigned, unsigned, unsigned i, int* out) { *out = g_values[i]; return 0; }
int op1f_param_heard(const Op1fCard*, unsigned, unsigned, unsigned i, int* out) { *out = g_values[i]; return 0; }
int op1f_param_set(const Op1fCard*, unsigned, unsigned, unsigned i, int v) { g_values[i] = v; return 0; }
static void put(int x, int y, unsigned c, int w = 256) {
    if (x < 0 || y < 0 || x >= 480 || y >= 224) return;
    if (w >= 256) { g_px[y][x] = (unsigned short)c; return; }
    const unsigned o = g_px[y][x];
    auto mix = [&](unsigned a, unsigned b) { return a + (((int)b - (int)a) * w >> 8); };
    const unsigned r = mix(o >> 11, c >> 11), gg = mix((o >> 5) & 63, (c >> 5) & 63), b = mix(o & 31, c & 31);
    g_px[y][x] = (unsigned short)((r << 11) | (gg << 5) | b);
}
void op1f_paint_box(void*, int x, int y, int w, int h, unsigned c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) put(x + i, y + j, c); }
void op1f_paint_line(void*, int x0, int y0, int x1, int y1, int width, unsigned c) {
    const int n = iabs(x1 - x0) > iabs(y1 - y0) ? iabs(x1 - x0) : iabs(y1 - y0);
    for (int k = 0; k <= n; ++k) {
        const int x = n ? x0 + (x1 - x0) * k / n : x0, y = n ? y0 + (y1 - y0) * k / n : y0;
        for (int j = 0; j < width; ++j) for (int i = 0; i < width; ++i) put(x - width / 2 + i, y - width / 2 + j, c);
    }
}
void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned c) {
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) { const int v = cover[j * stride + i]; if (v) put(x + i, y + j, c, v + (v >> 7)); }
}
}

static Op1fFrame fr;
// stage 0: the page after a few notes; 1: with shift held; 2: the blue knob turned 18 steps on.
extern "C" __attribute__((visibility("default"))) unsigned short* shot(int stage) {
    fr.bytes = 40; fr.page = &op1f_card_dragonfly; fr.canvas = g_px;
    dragonfly_shown(0, OP1F_SHOWN_UP);
    if (stage == 0) {
        for (unsigned t = 0; t < 40; ++t) {
            fr.ms = 1000 + t * 33;
            if (t == 5) { last_pitch = 36; last_role = df::RLinked; notes_begun = notes_begun + 1; }
            if (t == 12) { last_pitch = 67; last_role = df::RLinked | df::RMove; notes_begun = notes_begun + 1; }
            dragonfly_frame(&fr);
        }
    } else if (stage == 1) {
        fr.shift = 1; g_values[4] = 70; g_values[7] = 80; g_values[6] = 70; g_values[3] = 73; dragonfly_frame(&fr); fr.shift = 0;
    } else {
        Op1fInput in = {}; in.bytes = 40; in.what = OP1F_TURN; in.key = 0; in.mine = 1; in.turn = 1024;
        for (int i = 0; i < 18; ++i) dragonfly_input(&in);
        fr.ms += 33; dragonfly_frame(&fr);
    }
    return &g_px[0][0];
}
extern "C" __attribute__((visibility("default"))) int value(int i) { return g_values[i]; }
// pan: of n movement notes at a pan knob value, how many leave the middle (and how many anchor notes do: none)
extern "C" __attribute__((visibility("default"))) int pan_out(int pan, int n, int anchor) {
    int out = 0;
    for (int i = 0; i < n; ++i) if (place_of(pan, anchor ? df::RLinked : (df::RLinked | df::RMove)) != 0) ++out;
    return out;
}
