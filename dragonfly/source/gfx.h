// Dragonfly (from Anchor Arp) for the OP-1 Field: drawing on the frame's canvas beyond the base's boxes and lines. Shapes are filled with
// soft edges by a small scanline filler into a cover buffer handed to op1f_paint_mask; text uses font.h (Inter).
// No runtime: no division by a variable but aa::udiv, no struct copies of any size, no 64-bit sums.
#pragma once
#include "dfaa.h"
#include "font.h"

namespace gfx {
using aa::u32;
using aa::i32;
using aa::u8;

// Signed division through aa::udiv.
inline i32 sdiv(i32 n, i32 d) {
    if (d == 0) return 0;
    const bool neg = (n < 0) != (d < 0);
    const u32 q = aa::udiv(static_cast<u32>(n < 0 ? -n : n), static_cast<u32>(d < 0 ? -d : d));
    return neg ? -static_cast<i32>(q) : static_cast<i32>(q);
}

// sin of an angle in tenths of a degree, Q10 (1024 = 1). A table of whole degrees, interpolated.
const short kSin90[91] = {
    0, 18, 36, 54, 71, 89, 107, 125, 143, 160, 178, 195, 213, 230, 248, 265, 282, 299, 316, 333, 350, 367, 384, 400,
    416, 433, 449, 465, 481, 496, 512, 527, 543, 558, 573, 587, 602, 616, 630, 644, 658, 672, 685, 698, 711, 724, 737,
    749, 761, 773, 784, 796, 807, 818, 828, 839, 849, 859, 868, 878, 887, 896, 904, 912, 920, 928, 935, 943, 949, 956,
    962, 968, 974, 979, 984, 989, 994, 998, 1002, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1022, 1023, 1023, 1024, 1024};
inline i32 sine(i32 t) {   // t in tenths of a degree, any sign
    i32 a = t;
    if (a < 0 || a >= 3600) { a = static_cast<i32>(aa::umod(static_cast<u32>(a < 0 ? -a : a), 3600u)); if (t < 0 && a) a = 3600 - a; }
    i32 sign = 1;
    if (a >= 1800) { a -= 1800; sign = -1; }
    if (a > 900) a = 1800 - a;
    const i32 deg = (a * 6554) >> 16, frac = a - deg * 10;   // a / 10 by a multiply: exact for 0..900
    const i32 lo = kSin90[deg], hi = kSin90[deg < 90 ? deg + 1 : 90];
    return sign * (lo + (((hi - lo) * frac * 6554) >> 16));
}
inline i32 cosine(i32 t) { return sine(t + 900); }

// ---- the filler: polygons in sixteenths of a pixel, filled by the nonzero rule with 4 x 4 samples a pixel.
enum { MAXW = 120, MAXH = 140, MAXPTS = 96, MAXSUB = 4, MAXCROSS = 32 };
struct Shape {
    i32 x[MAXPTS], y[MAXPTS];   // Q4
    u32 n;                      // points
    u32 start[MAXSUB + 1];      // each sub-path's first point; start[subs] = n
    u32 subs;
};
inline void begin(Shape& s) { s.n = 0; s.subs = 0; s.start[0] = 0; }
inline void move(Shape& s) { if (s.subs < MAXSUB && s.n > s.start[s.subs]) s.start[++s.subs] = s.n; }
inline void point(Shape& s, i32 x, i32 y) { if (s.n < MAXPTS) { s.x[s.n] = x; s.y[s.n] = y; ++s.n; } }
inline void end(Shape& s) { if (s.n > s.start[s.subs] && s.subs < MAXSUB) s.start[++s.subs] = s.n; }

// A point of an authored shape (in sixteenths, about its origin), scaled (Q10), turned (cos/sin Q10) and put at (ox, oy) Q4.
struct Place { i32 ox, oy, scale, c, s; };
inline void set_place(Place& p, i32 ox, i32 oy, i32 scale, i32 tenths) { p.ox = ox; p.oy = oy; p.scale = scale; p.c = cosine(tenths); p.s = sine(tenths); }
inline void put(Shape& sh, const Place& p, i32 ax, i32 ay) {
    const i32 x = (ax * p.scale) >> 10, y = (ay * p.scale) >> 10;
    point(sh, p.ox + ((x * p.c - y * p.s) >> 10), p.oy + ((x * p.s + y * p.c) >> 10));
}
// A quadratic curve from the last point through control (cx, cy) to (x, y), authored units, in six pieces.
// (a^2 P0 + 2ab C + b^2 P1) / 36, the division a multiply by 1820.44 / 65536.
inline void quad(Shape& sh, const Place& p, i32 x0, i32 y0, i32 cx, i32 cy, i32 x, i32 y) {
    for (i32 k = 1; k <= 6; ++k) {
        const i32 a = 6 - k, b = k;
        put(sh, p, ((a * a * x0 + 2 * a * b * cx + b * b * x) * 1820) >> 16, ((a * a * y0 + 2 * a * b * cy + b * b * y) * 1820) >> 16);
    }
}

static u8 g_cover[MAXW * MAXH];
static u8 g_count[MAXW * 4];
enum { MAXSUB_ROWS = MAXH * 4, MAXX = 8 };
static i32 g_x[MAXSUB_ROWS][MAXX];       // each sample row's crossings: x (Q4), sorted later
static signed char g_w[MAXSUB_ROWS][MAXX];
static u8 g_n[MAXSUB_ROWS];

// The box everything filled since box_reset covers, in pixels (x1, y1 past the last): a held page restores just that.
static i32 g_bx0, g_by0, g_bx1, g_by1;
inline void box_reset() { g_bx0 = 100000; g_by0 = 100000; g_bx1 = -100000; g_by1 = -100000; }
inline void box_add(i32 x0, i32 y0, i32 x1, i32 y1) {
    if (x0 < g_bx0) g_bx0 = x0;
    if (y0 < g_by0) g_by0 = y0;
    if (x1 > g_bx1) g_bx1 = x1;
    if (y1 > g_by1) g_by1 = y1;
}

// Fills the shape in colour. Each edge puts its crossings into the sample rows it spans (4 a pixel row), so the work
// follows the edges' lengths, not edges times rows.
inline void fill(void* canvas, const Shape& sh, unsigned colour) {
    if (sh.n < 3 || sh.subs == 0) return;
    i32 x0 = sh.x[0], x1 = sh.x[0], y0 = sh.y[0], y1 = sh.y[0];
    for (u32 i = 1; i < sh.n; ++i) {
        if (sh.x[i] < x0) x0 = sh.x[i];
        if (sh.x[i] > x1) x1 = sh.x[i];
        if (sh.y[i] < y0) y0 = sh.y[i];
        if (sh.y[i] > y1) y1 = sh.y[i];
    }
    const i32 px0 = x0 >> 4, py0 = y0 >> 4;
    i32 w = (x1 >> 4) - px0 + 1, h = (y1 >> 4) - py0 + 1;
    if (w > MAXW) w = MAXW;
    if (h > MAXH) h = MAXH;
    if (w <= 0 || h <= 0) return;
    const i32 rows = h * 4, base = (py0 << 4) + 2;   // sample row k lies at base + 4k (Q4)
    for (i32 k = 0; k < rows; ++k) g_n[k] = 0;
    for (u32 sp = 0; sp < sh.subs; ++sp) {
        const u32 a = sh.start[sp], b = sh.start[sp + 1];
        for (u32 i = a; i < b; ++i) {
            const u32 j = i + 1 < b ? i + 1 : a;
            const i32 ya = sh.y[i], yb = sh.y[j];
            if (ya == yb) continue;
            const bool up = yb < ya;
            const i32 lo = up ? yb : ya, hi = up ? ya : yb;
            i32 k0 = (lo - base + 3) >> 2, k1 = (hi - base + 3) >> 2;   // rows with lo <= y < hi
            if (k0 < 0) k0 = 0;
            if (k1 > rows) k1 = rows;
            if (k0 >= k1) continue;
            const i32 slope = sdiv((sh.x[j] - sh.x[i]) * 65536, yb - ya);   // Q16 x a Q4 row
            i32 xq = (sh.x[i] << 16) + (base + 4 * k0 - ya) * slope;
            const i32 step = slope * 4;
            const signed char wv = up ? 1 : -1;
            for (i32 k = k0; k < k1; ++k, xq += step) {
                const u32 n = g_n[k];
                if (n >= MAXX) continue;
                g_x[k][n] = xq >> 16; g_w[k][n] = wv; g_n[k] = static_cast<u8>(n + 1);
            }
        }
    }
    const i32 left = px0 << 4;
    for (i32 row = 0; row < h; ++row) {
        for (i32 i = 0; i < w * 4; ++i) g_count[i] = 0;
        for (i32 s = 0; s < 4; ++s) {
            const i32 k = row * 4 + s;
            const u32 nc = g_n[k];
            i32* cx = g_x[k];
            signed char* cw = g_w[k];
            for (u32 m = 1; m < nc; ++m) {   // sort the few crossings
                const i32 xv = cx[m]; const signed char wv = cw[m];
                u32 at = m;
                while (at > 0 && cx[at - 1] > xv) { cx[at] = cx[at - 1]; cw[at] = cw[at - 1]; --at; }
                cx[at] = xv; cw[at] = wv;
            }
            i32 wind = 0;
            for (u32 c = 0; c + 1 < nc; ++c) {
                wind += cw[c];
                if (!wind) continue;
                i32 qa = (cx[c] - left + 1) >> 2, qb = (cx[c + 1] - left + 1) >> 2;   // quarter-pixel samples at q*4 + 2
                if (qa < 0) qa = 0;
                if (qb > w * 4) qb = w * 4;
                for (i32 q = qa; q < qb; ++q) ++g_count[q];
            }
        }
        u8* out = &g_cover[row * w];
        for (i32 i = 0; i < w; ++i) {
            const u32 c = static_cast<u32>(g_count[4 * i]) + g_count[4 * i + 1] + g_count[4 * i + 2] + g_count[4 * i + 3];
            out[i] = static_cast<u8>(c >= 16 ? 255 : c * 16);
        }
    }
    op1f_paint_mask(canvas, px0, py0, w, h, g_cover, w, colour);
    box_add(px0, py0, px0 + w, py0 + h);
}

// An ellipse about (cx, cy), radii in sixteenths; `ring` > 0 leaves a hole that much smaller (an outline).
static i32 g_round[20][2];
static u32 g_round_made;
inline void ellipse(void* canvas, i32 cx, i32 cy, i32 rx, i32 ry, i32 ring, unsigned colour) {
    if (!g_round_made) { for (i32 k = 0; k < 20; ++k) { g_round[k][0] = cosine(k * 180); g_round[k][1] = sine(k * 180); } g_round_made = 1; }
    static Shape sh;
    begin(sh);
    for (i32 k = 0; k < 20; ++k) point(sh, cx + ((rx * g_round[k][0]) >> 10), cy + ((ry * g_round[k][1]) >> 10));
    end(sh);
    if (ring > 0 && rx > ring && ry > ring)
        for (i32 k = 19; k >= 0; --k) point(sh, cx + (((rx - ring) * g_round[k][0]) >> 10), cy + (((ry - ring) * g_round[k][1]) >> 10));
    if (ring > 0) end(sh);
    fill(canvas, sh, colour);
}

// ---- text
inline const aa::Glyph& glyph(const aa::Font& f, char ch) {
    const u32 c = static_cast<u32>(static_cast<unsigned char>(ch));
    return f.glyphs[c >= 32u && c < 127u ? c - 32u : '?' - 32u];
}
// The width of a text, in pixels.
inline i32 width(const aa::Font& f, const char* t) {
    i32 w16 = 0;
    for (; *t; ++t) w16 += glyph(f, *t).adv16;
    return (w16 + 8) >> 4;
}
// A text with its baseline at y, starting at x. Answers its width.
inline i32 text(void* canvas, const aa::Font& f, i32 x, i32 y, const char* t, unsigned colour) {
    i32 at16 = x << 4;
    for (; *t; ++t) {
        const aa::Glyph& g = glyph(f, *t);
        if (g.w && g.h) op1f_paint_mask(canvas, ((at16 + 8) >> 4) + g.x, y + g.y, g.w, g.h, f.data + g.at, g.w, colour);
        at16 += g.adv16;
    }
    return ((at16 + 8) >> 4) - x;
}
inline i32 text_right(void* canvas, const aa::Font& f, i32 right, i32 y, const char* t, unsigned colour) {
    return text(canvas, f, right - width(f, t), y, t, colour);
}
inline i32 text_centre(void* canvas, const aa::Font& f, i32 middle, i32 y, const char* t, unsigned colour) {
    return text(canvas, f, middle - (width(f, t) >> 1), y, t, colour);
}
// Cuts a text in place until it fits `room` pixels.
inline void fit(const aa::Font& f, char* t, i32 room) {
    u32 n = 0;
    while (t[n]) ++n;
    while (n > 1 && width(f, t) > room) t[--n] = 0;
}
}  // namespace gfx
