// dragonfly duo's page as a flooded swamp at night (19 Dec 2026, John: "a nighttime flooded swamp with many trees,
// darkened trees at front, silhouetted at rear. Stars and frogs or crocodiles in swamp. The main vine creeper arch
// should be large ... can dip in and out of tree branches. Still an eerie luminous green. Other controls can be a mix
// of vines climbing trees or hanging vines. When controls are moved they glow and settle to their value.")
//
// MORPH is the big creeper arch through the trees: where along it a green glow sits is its value (0 the left foot, 50
// the crown, the presets as made, 100 the right foot). The other knobs are vines: climbing the two front trunks
// (height = value) or hanging from their branches (length = value). A control just moved glows white-green for a
// quarter of a second, then settles to a dim green over the next 1.25 s.
//
// What never moves (the sky, the far trees, the water, the trunks and branches, the pads, the frog, the crocodile's back)
// is painted once and kept in working memory (ask SWAMP_ASK): the back, and the right-hand tree in front of the arch
// as a keyed block. Each scene puts those back and paints only the vines, the glows, the stars' twinkle, the
// crocodile's eyes, the dragonflies, the titles and the names. Included by dragonfly.cpp, before paint_duo.
// No division but by powers of two (tools/div_check.py): the fractions below are multiplies and shifts.

namespace sw {
enum { HORIZON = 150, POND = 176, LT = 60, RT = 420, TRUNK_W = 26 };
enum { FG_X = 268, FG_W = SCREEN_W - FG_X };          // the keyed front layer: the right-hand tree and its branch
enum { BG_PIXELS = SCREEN_W * SCREEN_H, FG_PIXELS = FG_W * SCREEN_H, SWAMP_BYTES = (BG_PIXELS + FG_PIXELS) * 2 };
static const unsigned KEY = 0x0001u;                   // the front layer's see-through pixel (a blue nobody paints)
static const unsigned SKY_TOP = C(0x02040a), SKY_LOW = C(0x0a1524), REAR = C(0x132433), REAR_HI = C(0x1c3346), RIM = C(0x1e2e38),
    TRUNK = C(0x030506), BARK = C(0x0e1416), POOL = C(0x050d16), MOSS = C(0x233a33),
    VINE = C(0x0f2a18), VINE_HI = C(0x1d4d2c), LEAF = C(0x16402a), DIM = C(0x2f9a55), LIT = C(0x5fe08a), HOT = C(0xb4ffd0), CORE = C(0xeefff4),
    MORPH_TITLE = C(0x4fb878);

// the branches (each crosses the arch: the left one under it, the right one over it)
enum { LBX = LT + 10, LBY = 120, LEX = 196, LEY = 26, RBX = RT - 10, RBY = 60, REX = 276, REY = 106 };

// 0..256: how bright a control is, from just moved (256 for 0.25 s) to settled (0) 1.5 s after
static i32 glow_of(u32 age) {
    if (age < 250u) return 256;
    if (age >= 1500u) return 0;
    const i32 r = 256 - (((i32)age - 250) * 839 >> 12);   // x 256 / 1250
    return (r * r) >> 8;   // eases out
}
static unsigned lit_col(i32 f, i32 glow) {   // f 0..16 along a lit stretch; glow 0..256 lifts it towards white-green
    const unsigned base = blend(VINE, DIM, f);
    return blend(base, f > 8 ? HOT : LIT, (glow * f) >> 8);
}
// the far tree line: cypress spires and rounded crowns, overlapping (x, height, spire, crown radius)
static const short REAR_T[22][4] = {
    {-8, 26, 0, 14}, {18, 33, 1, 21}, {44, 40, 0, 20}, {70, 47, 0, 19}, {96, 31, 1, 18}, {122, 38, 0, 17}, {131, 45, 0, 16},
    {157, 29, 1, 15}, {183, 36, 0, 14}, {209, 43, 0, 21}, {235, 27, 1, 20}, {261, 34, 0, 19}, {270, 41, 0, 18}, {296, 48, 1, 17},
    {322, 32, 0, 16}, {348, 39, 0, 15}, {374, 46, 1, 14}, {383, 30, 0, 21}, {409, 37, 0, 20}, {435, 44, 1, 19}, {461, 28, 0, 18},
    {487, 35, 0, 17}};
static i32 rear_h(i32 x) {
    i32 best = 10 + (gfx::sine(x * 19) >> 8);
    for (u32 k = 0; k < 22u; ++k) {
        const i32 tx = REAR_T[k][0], dx = x > tx ? x - tx : tx - x, h = REAR_T[k][1];
        i32 v;
        if (REAR_T[k][2]) v = h + 8 - dx * 3;
        else { const i32 r = REAR_T[k][3]; v = dx < r ? h - 6 + (isqrt((r * r - dx * dx) << 4) >> 2) - r : 0; }
        if (v > best) best = v;
    }
    return best;
}
static void sky_and_rear(void* c) {
    for (i32 y = 0; y < POND; ++y) {   // dithered: two steps of the gradient on alternate rows, no bands
        const i32 q = (y * 2979) >> 14, lo = q >> 1;   // y x 32 / 176
        op1f_paint_box(c, 0, y, SCREEN_W, 1, blend(SKY_TOP, SKY_LOW, lo));
        if ((q & 1) && lo < 16 && (y & 1)) op1f_paint_box(c, 0, y, SCREEN_W, 1, blend(SKY_TOP, SKY_LOW, lo + 1));
    }
    u32 n = 0;
    for (i32 x = 0; x < SCREEN_W; x += 2, ++n) {   // the far trees: flat, a shade lighter than the sky behind them
        const i32 top = HORIZON - rear_h(x);
        op1f_paint_box(c, x, top, 2, POND - top, REAR);
        if (n == 7u) n = 0;
        if (n == 0u) op1f_paint_box(c, x, top, 1, 3, REAR_HI);
    }
}
static void water(void* c) {
    op1f_paint_box(c, 0, POND, SCREEN_W, SCREEN_H - POND, POOL);
    op1f_paint_box(c, 0, POND, SCREEN_W, 1, C(0x1b2e3e));
    for (i32 x = 0; x < SCREEN_W; x += 6) {   // the far trees again, upside down and broken by ripples
        const i32 h = rear_h(x) >> 1;
        for (i32 y = 0; y < h; y += 3) if (((x * 7 + y * 13) & 7) < 5) op1f_paint_box(c, x, POND + 2 + y, 4, 1, C(0x0c1a26));
    }
    for (u32 i = 0; i < 26u; i += 2u) {   // a few stars in it
        const i32 x = (i32)STAR[i][0], y = (i32)STAR[i][1];
        if (y <= 46) op1f_paint_box(c, x, POND + 6 + (y >> 1), 2, 1, C(0x41546a));
    }
}
// (19 Dec 2026, John: "add some mid depth background trees that are more defined") a middle row of cypresses between
// the far line and the two front trees: a tapering trunk flared into the water, a fork or two, flat-topped crowns of
// clumps, moss hanging from the boughs, a faint moonlit edge on the side towards the moon, and a broken reflection.
// A shade lighter than the front trees and darker than the far line, so the depth reads. Part of the kept back layer.
static const unsigned MID_T = C(0x08121a), MID_HI = C(0x2c4a5c), MID_LEAF = C(0x0c1c24), MID_LEAF_HI = C(0x21404c), MID_MOSS = C(0x1f3833);
struct MidTree { short x, top, w, lean; };
static const MidTree MID_TREES[4] = {{112, 92, 9, -3}, {152, 62, 13, 4}, {326, 70, 12, -5}, {374, 94, 9, 3}};
static void mid_clump(void* c, i32 x, i32 y, i32 rx, i32 ry, bool lit_right) {
    gfx::ellipse(c, x << 4, y << 4, rx << 4, ry << 4, 0, MID_LEAF);
    gfx::ellipse(c, (x + (lit_right ? (rx * 85) >> 8 : -((rx * 85) >> 8))) << 4, (y - (ry >> 1)) << 4, (rx >> 1) << 4, (ry >> 1) << 4, 0, MID_LEAF_HI);
    for (i32 k = -rx + 2; k < rx - 1; k += 3)   // moss hanging from the clump's underside
        op1f_paint_box(c, x + k, y + (ry >> 1), 1, 3 + (((k * 7 + x) & 7) >> 1), MID_MOSS);
}
static void mid_tree(void* c, const MidTree& t) {
    const bool lit_right = t.x < SCREEN_W / 2;   // the moon is in the middle
    const i32 base = POND + 3, hgt = base - t.top;
    const i32 kstep = gfx::sdiv(256, hgt - 10 > 0 ? hgt - 10 : 1);   // (once a tree, as the back is made)
    for (i32 y = t.top + 10; y < base; ++y) {
        const i32 d = y - (t.top + 10);
        const i32 k = d * kstep;   // 0 .. 256 down the trunk
        i32 w = 3 + (((t.w - 3) * k) >> 8);
        if (y > POND - 14) { const i32 e = y - (POND - 14); w += (e * e) >> 4; }   // the flare
        const i32 x0 = t.x + ((t.lean * (256 - k)) >> 8) - (w >> 1);
        op1f_paint_box(c, x0, y, w, 1, MID_T);
        op1f_paint_box(c, lit_right ? x0 + w - 1 : x0, y, 1, 1, MID_HI);
        if ((((y * 3 + t.x) * 52) & 255) < 52 && w > 5) op1f_paint_box(c, x0 + 2 + ((y * 7) & 3), y, 1, 2, C(0x152430));   // bark
    }
    const i32 tx = t.x + t.lean, ty = t.top + 10;
    const i32 s = lit_right ? 1 : -1;
    // the forks: two boughs, one each way, and the crown's clumps on them and the top
    const i32 fy = ty + (hgt >> 2);
    op1f_paint_line(c, t.x + ((t.lean * 3) >> 2), fy, t.x + ((t.lean * 3) >> 2) - s * (hgt >> 2), fy - (hgt >> 3), 3, MID_T);
    op1f_paint_line(c, t.x + (t.lean >> 1), fy + 6, t.x + (t.lean >> 1) + s * (hgt >> 2) + s * 4, fy - 2, 3, MID_T);
    mid_clump(c, tx, ty, 11 + (t.w >> 1), 6, lit_right);
    mid_clump(c, tx - s * 6, ty + 7, 8 + (t.w >> 2), 4, lit_right);
    mid_clump(c, t.x + ((t.lean * 3) >> 2) - s * (hgt >> 2), fy - (hgt >> 3) - 2, 7 + (t.w >> 2), 4, lit_right);
    mid_clump(c, t.x + (t.lean >> 1) + s * (hgt >> 2) + s * 4, fy - 4, 8 + (t.w >> 2), 4, lit_right);
    for (i32 y = 0; y < (hgt >> 2); y += 2) {   // its reflection, broken by ripples
        const i32 w = t.w + 4 - (y >> 2), sh = (y >> 1) & 1 ? 1 : -1;
        if (((y * 5 + t.x) & 7) < 6) op1f_paint_box(c, t.x - (w >> 1) + sh, POND + 3 + y, w, 1, C(0x07111a));
    }
}
static void trunk(void* c, i32 cx, bool left) {   // a dark front tree, buttressed into the water, with bark and a moonlit edge
    for (i32 y = 0; y < POND + 14; ++y) {
        i32 w = TRUNK_W + (gfx::sine(y * 37 + cx * 11) >> 8);
        if (y > POND - 26) { const i32 d = y - (POND - 26); w += (d * d * 2979) >> 16; }   // the cypress flare (/ 22)
        const i32 x0 = cx - (w >> 1) + (gfx::sine(y * 13) >> 9);
        op1f_paint_box(c, x0, y, w, 1, TRUNK);
        if (y < POND) op1f_paint_box(c, left ? x0 + w - 2 : x0, y, 2, 1, RIM);   // the side towards the moon
    }
    for (i32 k = -2; k <= 2; ++k)   // bark: wavy grooves
        for (i32 y = 4; y < POND - 6; y += 3) op1f_paint_box(c, cx + k * 5 + (gfx::sine(y * 29 + k * 300) >> 9), y, 1, 2, BARK);
    const i32 kx = cx + (left ? 3 : -4);   // a knot (square edges: it lies inside the trunk)
    op1f_paint_box(c, kx - 2, 125, 5, 7, BARK); op1f_paint_box(c, kx - 1, 127, 3, 3, TRUNK);
    for (i32 y = 0; y < 30; ++y) {   // its reflection, broken by ripples
        const i32 w = TRUNK_W + 16 - (y >> 1), sh = (y >> 1) & 1 ? 2 : -2;
        op1f_paint_box(c, cx - (w >> 1) + sh, POND + 14 + y, w, 1, C(0x030a10));
    }
}
// the branch's y at step k of 24 along it, as drawn
static i32 branch_at(i32 y0, i32 y1, i32 k) { return y0 + (((y1 - y0) * k * 2731) >> 16) - ((k * (24 - k)) >> 4); }
static i32 branch_xk(i32 x0, i32 x1, i32 k) { return x0 + (((x1 - x0) * k * 2731) >> 16); }   // (x 1/24)
static void branch(void* c, i32 x0, i32 y0, i32 x1, i32 y1, i32 w0) {   // tapering from the trunk, with hanging moss
    for (i32 k = 0; k < 24; ++k) {
        const i32 xa = branch_xk(x0, x1, k), ya = branch_at(y0, y1, k), xb = branch_xk(x0, x1, k + 1), yb = branch_at(y0, y1, k + 1);
        const i32 w = w0 - (((w0 - 2) * k * 2731) >> 16);
        op1f_paint_line(c, xa, ya - 1, xb, yb - 1, w, RIM); op1f_paint_line(c, xa, ya, xb, yb, w, TRUNK);
        if (k == 3 || k == 8 || k == 13 || k == 18 || k == 23) {
            const i32 len = 8 + ((k * 5) & 7);
            for (i32 j = 0; j < len; j += 2) op1f_paint_box(c, xa - 1, ya + (w >> 1) + j, 1, 2, blend(MOSS, POOL, gfx::sdiv(j * 10, len)));
        }
    }
    const i32 xm = x0 + (((x1 - x0) * 3) >> 2), ym = y0 + (((y1 - y0) * 3) >> 2) - 9, tx = xm + (x1 > x0 ? 10 : -10);   // a twig
    op1f_paint_line(c, xm, ym - 1, tx, ym - 15, 2, RIM); op1f_paint_line(c, xm, ym, tx, ym - 14, 2, TRUNK);
}
static i32 branch_y(i32 x0, i32 y0, i32 x1, i32 y1, i32 x) { return branch_at(y0, y1, gfx::sdiv((x - x0) * 24, x1 - x0)); }

// MORPH's arch: x and y at a (0..1800, 0 the right foot); fuller than an ellipse, its crown at y 42 under the titles
static void arch_at(i32 a, i32* x, i32* y) {
    const i32 s = gfx::sine(a);
    *x = 240 + ((200 * gfx::cosine(a)) >> 10);
    *y = POND + 8 - ((127 * isqrt(s > 0 ? s << 10 : 0)) >> 10);   // (19 Dec 2026, v2) the crown at y 57, under the header's sliders
}
static void arch(void* c, i32 value, i32 glow) {
    const i32 th = 1800 - value * 18;
    const i32 reach = 70 + ((glow * 160) >> 8);   // the lit stretch: 7 degrees each way settled, up to 23 just moved
    const u32 per = df::udiv(16u << 16, (u32)reach);   // 16 / reach, in 65536ths
    i32 px = 0, py = 0;
    u32 leaf = 0, side = 0;
    for (i32 a = 0; a <= 1800; a += 6) {
        i32 x, y; arch_at(a, &x, &y);
        if (a) {
            const i32 d = a > th ? a - th : th - a, f = d < reach ? 16 - (i32)(((u32)d * per) >> 16) : 0;
            op1f_paint_line(c, px, py, x, y, 4, f ? lit_col(f, glow) : VINE);
            const i32 tw = gfx::sine(a * 9) >> 8;   // the twining second strand, crossing the first
            op1f_paint_line(c, px + tw, py - tw, x + tw, y - tw, 1, f ? lit_col(f, glow) : VINE_HI);
            if (++leaf == 9u) {   // a leaf every 5.4 degrees, on alternate sides
                leaf = 0; side ^= 1u;
                const i32 sd = side ? 4 : -4;
                gfx::ellipse(c, (x + sd) << 4, (y - 3) << 4, 3 << 4, 2 << 4, 0, f ? blend(LEAF, DIM, f >> 1) : LEAF);
            }
        }
        px = x; py = y;
    }
}
static void arch_glow(void* c, i32 value, i32 glow) {   // over the right-hand branch too: the value never hides
    const i32 th = 1800 - value * 18;
    i32 gx, gy; arch_at(th, &gx, &gy);   // the glow: small and dim settled, big and white-green just moved
    const i32 big = 3 + ((glow * 10) >> 8);
    static const unsigned G[4] = {C(0x082414), C(0x0e4a26), C(0x167a3e), C(0x2bb35e)};
    for (i32 k = 0; k < 4; ++k) {
        const i32 r = big + (4 - k) * 2;
        gfx::ellipse(c, gx << 4, gy << 4, r << 4, r << 4, 0, k == 3 ? blend(G[3], C(0x8affb2), glow >> 4) : G[k]);
    }
    const i32 core = 2 + (glow >> 7);
    gfx::ellipse(c, gx << 4, gy << 4, core << 4, core << 4, 0, glow > 64 ? CORE : LIT);
}
static void tip(void* c, i32 x, i32 y, i32 glow) {   // a vine's end, where its value is
    const i32 r = 3 + ((glow * 5) >> 8);
    gfx::ellipse(c, x << 4, y << 4, (r + 3) << 4, (r + 3) << 4, 0, blend(C(0x0a3018), C(0x2bb35e), glow >> 4));
    gfx::ellipse(c, x << 4, y << 4, r << 4, r << 4, 0, glow > 64 ? CORE : LIT);
}
static void climber(void* c, i32 cx, i32 value, i32 glow) {   // a vine up a trunk, its top at the value
    const i32 bottom = POND + 4, top = bottom - 8 - ((value * 1085) >> 10);   // 0: just out of the water; 100: up to y 66
    u32 n = 0;
    for (i32 y = bottom; y > top; y -= 2, ++n) {
        const i32 sw = gfx::sine(y * 70) >> 7;   // -8..8: it winds round the trunk
        const i32 f = y - top < 30 ? 16 - (((y - top) * 546) >> 10) : 0;   // the newest growth lit (x 16 / 30)
        op1f_paint_box(c, cx + sw - 1, y, 3, 2, f ? lit_col(f, glow) : VINE);
        if (n == 6u) { n = 0; gfx::ellipse(c, (cx + sw + (sw > 0 ? 4 : -4)) << 4, y << 4, 3 << 4, 2 << 4, 0, f ? blend(LEAF, DIM, f >> 1) : LEAF); }
    }
    op1f_paint_box(c, cx + (TRUNK_W >> 1) - 2, bottom - 61, 4, 1, C(0x2a3a40));   // a notch at the trunk's middle (the value 50)
    tip(c, cx, top, glow);
}
static void hanger(void* c, i32 x, i32 y0, i32 value, i32 glow) {   // a vine hanging from a branch, its tip at the value
    const i32 len = 6 + ((value * 758) >> 10);   // (x 74 / 100)
    u32 n = 0, side = 0;
    for (i32 j = 0; j < len; j += 2, ++n) {
        const i32 sw = gfx::sine(j * 55) >> 8;
        const i32 f = len - j < 24 ? 16 - (((len - j) * 683) >> 10) : 0;   // (x 16 / 24)
        op1f_paint_box(c, x + sw, y0 + j, 2, 2, f ? lit_col(f, glow) : VINE);
        if (n == 2u) {
            gfx::ellipse(c, (x + sw + (side ? 3 : -3)) << 4, (y0 + j) << 4, 2 << 4, 3 << 4, 0, f ? blend(LEAF, DIM, f >> 1) : LEAF);
        }
        if (n == 4u) { n = (u32)-1; side ^= 1u; }
    }
    tip(c, x, y0 + len, glow);
}
static void pad(void* c, i32 x, i32 y, i32 r) {
    gfx::ellipse(c, x << 4, y << 4, r << 4, ((r * 410) >> 10) << 4, 0, C(0x1f4a2a));
    op1f_paint_line(c, x, y, x + r - 2, y - 1, 1, POOL);   // the notch
}
static void sat_frog(void* c, i32 x, i32 y) {   // a frog sitting on a pad, facing left
    gfx::ellipse(c, x << 4, (y - 4) << 4, 7 << 4, 4 << 4, 0, C(0x4f7f30));
    gfx::ellipse(c, (x - 5) << 4, (y - 7) << 4, 3 << 4, 3 << 4, 0, C(0x5e9238));
    op1f_paint_box(c, x - 6, y - 9, 2, 2, C(0xe8e070)); op1f_paint_box(c, x - 6, y - 8, 1, 1, BLACK);
    op1f_paint_box(c, x + 3, y - 2, 5, 2, C(0x3d6626));   // a back leg
}
// ---- the water moving and the crocodile (19 Dec 2026, John: "make some movement in water. Crocodile should move or
// sink"). All drawn each scene over the kept back layer (none of it is in the layer), a few boxes and rings a frame.
// up: 0 under the water .. 8 all of it above. The tail end goes under first and comes up last; the eyes are the last
// to sink and the first up.
static void croc_back(void* c, i32 x, i32 y, i32 up, u32 t) {
    const unsigned hide = C(0x2b3d2e);
    if (up >= 8) op1f_paint_box(c, x - 36, y + 2, 74, 1, C(0x0e1c26));   // the line it makes in the water
    for (i32 k = 0; k < 7; ++k)   // the scutes, tail first under
        if (up >= 8 - (k >> 1)) op1f_paint_box(c, x - 34 + k * 5, y - (k == 3 ? 2 : 1), 3, k == 3 ? 3 : 2, hide);
    if (up >= 4) { op1f_paint_box(c, x + 12, y - 1, 22, 2, hide); op1f_paint_box(c, x + 31, y - 2, 3, 2, hide); }   // snout, nostrils
    if (up >= 2) {   // the eye bumps
        gfx::ellipse(c, (x + 7) << 4, (y - 2) << 4, 4 << 4, 3 << 4, 0, hide);
        gfx::ellipse(c, (x + 2) << 4, (y - 2) << 4, 4 << 4, 3 << 4, 0, hide);
    }
    if (up >= 1 && ((t >> 9) & 15u) != 0u) {   // yellow, blinking now and then (half a second in eight)
        const unsigned eye = C(0xe0f05a);
        op1f_paint_box(c, x + 6, y - 3, 2, 1, eye); op1f_paint_box(c, x + 1, y - 3, 2, 1, eye);
    }
}
// a ripple ring spreading and fading over life ms (per: 65536 / life, given so as not to divide)
static void ring(void* c, i32 x, i32 y, u32 age, u32 life, u32 per, i32 grow) {
    if (age >= life) return;
    const i32 r = 3 + (i32)((age * (u32)grow) >> 10), fade = 16 - (i32)((age * per) >> 12);
    if (fade <= 0) return;
    gfx::ellipse(c, x << 4, y << 4, r << 4, (r * 360) >> 6, 16, blend(POOL, C(0x7c9cb8), fade));
}
// The crocodile's round, 32.8 s (19 Dec 2026, John: "I can't see any croc movement": the first drift, 2 px a second,
// was too slow to see). Up for 24 s, swaying 14 px each way and back every 8 s (up to 11 px a second) with a slow bob;
// then it sinks (1.5 s: tail first, eyes last, a ring where it went), stays under 5.5 s, and comes up somewhere else
// (1.8 s, eyes first, a ring). Kept between the lily pads (x 192 .. 256, its body 36 behind and 38 ahead of that) on
// one of two lines of water, clear of the names, the vines and the trees.
enum { CROC_UP = 24000, CROC_SINK = 1500, CROC_GONE = 5500 };
static void croc_place(u32 n, i32* x, i32* y) {
    u32 h = n * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    *x = 220 + (i32)(h & 15u); *y = (h >> 9) & 1u ? 209 : 198;
}
static i32 croc_sway(u32 t) { return (gfx::sine((i32)(((t & 0xffffffu) * 461u) >> 10)) * 14) >> 10; }   // 8 s a sway
static void croc(void* c, u32 t) {
    const u32 n = t >> 15, ph = t & 32767u;
    i32 x, y; croc_place(n, &x, &y);
    const u32 sink_at = CROC_UP, gone_at = sink_at + CROC_SINK, rise_at = gone_at + CROC_GONE;
    if (ph < sink_at) {   // up, swaying; it rose at the end of the last round where this one places it
        const i32 bob = ((t >> 10) & 3u) == 1u ? 1 : 0;
        croc_back(c, x + croc_sway(t), y + bob, 8, t);
        if (ph < 1200u) ring(c, x + 4 + croc_sway(t), y + 1, ph + 1300u, 2500u, 26u, 18);   // the end of its rising ring
        return;
    }
    const i32 xs = x + croc_sway(n * 32768u + sink_at);   // where the sway left it
    if (ph < gone_at) {   // sinking
        const u32 s = ph - sink_at;
        croc_back(c, xs, y, 8 - (i32)((s * 11u) >> 11), t);
        ring(c, xs - 2, y + 1, s, 3000u, 22u, 22);
        return;
    }
    if (ph < rise_at) { ring(c, xs - 2, y + 1, ph - sink_at, 3000u, 22u, 22); return; }   // the ring dying away
    i32 nx, ny; croc_place(n + 1u, &nx, &ny);   // coming up where the next round places it
    const u32 r = ph - rise_at;
    croc_back(c, nx + croc_sway(t), ny, (i32)(((r * 41u) >> 13) > 8u ? 8u : (r * 41u) >> 13), t);
    ring(c, nx + 4 + croc_sway(t), ny + 1, r, 2500u, 26u, 18);
}
// Glints on the water: short moonlit dashes drifting slowly, each fading in and out on its own; none on the pads.
static const short GLINT[14][3] = {{20, 182, 0}, {70, 190, 700}, {104, 184, 1400}, {176, 186, 300}, {212, 181, 1900},
    {246, 189, 1100}, {290, 184, 2600}, {318, 192, 500}, {362, 183, 1700}, {398, 196, 2200}, {440, 187, 900},
    {30, 214, 1300}, {270, 220, 2900}, {456, 216, 400}};
static void glints(void* c, u32 t) {
    for (u32 i = 0; i < 14u; ++i) {
        const i32 l = (gfx::sine((i32)(((t >> 3) * (9u + (i & 3u) * 2u)) & 0x3fffffu) + GLINT[i][2]) * 15) >> 10;   // -15 .. 15: in and out every 2 to 4 s
        if (l < 3) continue;
        const i32 len = 3 + (l >> 1);
        const i32 x = GLINT[i][0] + (i32)((((t >> 6) * (3u + (i & 1u))) >> 5) & 31u) - 16;   // drifting about 2 px a second, round again every 16 s
        const i32 y = GLINT[i][1];
        if ((x > 130 && x < 168 && y > 190) || (x > 112 && x < 138 && y > 205) || (x > 320 && x < 352 && y > 196)) continue;   // the pads
        op1f_paint_box(c, x, y, len, 1, blend(POOL, C(0x9ec0dc), l));
    }
}
static void ripples(void* c, u32 t) {   // now and then a ring off the frog's pad
    const u32 f = t & 4095u;
    if (f < 2400u) ring(c, 178, 206, f, 2400u, 27u, 9);   // every 4 s
}
static void back(void* c) {   // everything behind MORPH's arch
    sky_and_rear(c);
    stars(c, 0);
    moon_cx = SCREEN_W / 2; moon(c);
    water(c);
    for (u32 i = 0; i < 4u; ++i) mid_tree(c, MID_TREES[i]);
    pad(c, 150, 200, 14); pad(c, 126, 212, 9); pad(c, 336, 205, 12);
    sat_frog(c, 150, 199);
    trunk(c, LT, true);
    branch(c, LBX, LBY, LEX, LEY, 11);
}
static void front(void* c) {   // the right-hand tree and its branch, over the arch
    trunk(c, RT, false);
    branch(c, RBX, RBY, REX, REY, 11);
}
static unsigned short* g_back;   // working memory: the back (480 x 224), then the front layer (FG_W x 224, KEY where clear)
static u32 g_made;               // 1 once both are kept
static u32 g_star_seen;          // a bit for each of the 26 stars the trees leave in the open
static u32 star_l(u32 i, u32 t) { return 40u + (u32)(((gfx::sine((i32)(((t * (46u + (i & 7u) * 7u)) >> 6) & 0x3fffffu) + (i32)STAR[i][2]) + 1024) * 200) >> 11); }
static bool star_drawn(u32 i) {   // stars() draws it (it leaves out the middle band beside the moon)
    const i32 x = (i32)STAR[i][0], y = (i32)STAR[i][1];
    return !(y > 78 && y < 130 && (x < 206 || x > 262));
}
// Paints the swamp's back and front layers, keeps them, and leaves the back on the canvas. Without working memory (or
// before the base has cleared it), the scene is painted in full each time instead (keep false).
static void make(void* c, unsigned short* mem) {
    op1f_paint_box(c, FG_X, 0, FG_W, SCREEN_H, KEY);
    front(c);
    if (!op1f_paint_copy(c, FG_X, 0, FG_W, SCREEN_H, mem + BG_PIXELS, FG_W)) return;
    back(c);
    if (!op1f_paint_copy(c, 0, 0, SCREEN_W, SCREEN_H, mem, SCREEN_W)) return;
    g_star_seen = 0;
    for (u32 i = 0; i < 26u; ++i) {   // a star the trees cover keeps its place unpainted
        const i32 x = (i32)STAR[i][0], y = (i32)STAR[i][1];
        if (star_drawn(i) && mem[y * SCREEN_W + x] == (unsigned short)ff_colour(0xcfe0ffu, star_l(i, 0))) g_star_seen |= 1u << i;
    }
    g_made = 1;
}
static void twinkle(void* c, u32 t) {
    for (u32 i = 0; i < 26u; ++i) {
        if (!((g_star_seen >> i) & 1u)) continue;
        const i32 x = (i32)STAR[i][0], y = (i32)STAR[i][1];
        const u32 l = star_l(i, t);
        op1f_paint_box(c, x, y, 2, 2, ff_colour(0xcfe0ffu, l));
        if (l > 170u) {
            const unsigned arm = ff_colour(0xcfe0ffu, l >> 2);
            op1f_paint_box(c, x - 2, y, 6, 1, arm); op1f_paint_box(c, x, y - 2, 1, 6, arm);
        }
    }
}
// (19 Dec 2026, John: "put stars and shooting stars in top gap between duo and morph. make sure they sit behind the
// shift controls and are not clipped") a few twinkling stars in the header's gap between the DUO and MORPH boxes, and
// a shooting star every 4 s or so, its whole streak and tail inside the gap (x 206 .. 356, y 3 .. 38: right of the
// left branch's tip, above the arch's crown). Painted before the arch and the header, so the shift row's titles and
// sliders sit over them.
static const unsigned short GAP_STAR[7][3] = {{132, 8, 0}, {158, 20, 90}, {214, 30, 40}, {236, 7, 140}, {262, 3, 200}, {238, 38, 60}, {342, 31, 170}};
static void header_sky(void* c, u32 t) {
    for (u32 i = 0; i < 7u; ++i) {
        const i32 x = GAP_STAR[i][0], y = GAP_STAR[i][1];
        const u32 l = 40u + (u32)(((gfx::sine((i32)(((t * (39u + i * 9u)) >> 6) & 0x3fffffu) + (i32)GAP_STAR[i][2] * 64) + 1024) * 200) >> 11);
        op1f_paint_box(c, x, y, 2, 2, ff_colour(0xcfe0ffu, l));
        if (l > 190u) {
            const unsigned arm = ff_colour(0xcfe0ffu, l >> 2);
            op1f_paint_box(c, x - 2, y, 6, 1, arm); op1f_paint_box(c, x, y - 2, 1, 6, arm);
        }
    }
    const u32 period = t >> 12, at = t & 4095u;   // one in each 4.1 s, for its first 0.6 s
    if (at >= 600u) return;
    u32 h = period * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    if ((h & 3u) == 0u) return;   // now and then a gap of 8 s
    const bool left = (h >> 4) & 1u;   // falling to the left or the right
    // the head starts 26 px in from the side it leaves and travels 72 px across, 16 down; the tail 24 px behind it
    const i32 sx = left ? 330 - (i32)((h >> 8) & 31u) : 232 + (i32)((h >> 8) & 31u), sy = 5 + (i32)((h >> 16) & 7u);
    const i32 dx = left ? -1 : 1;
    const i32 p = (i32)((at * 109u) >> 8);   // 0 .. 255 over 0.6 s
    const i32 hx = sx + dx * ((p * 72) >> 8), hy = sy + ((p * 16) >> 8);
    const u32 lv = p < 200 ? 255u : (u32)((255 - p) * 4);   // fading out over its last quarter
    for (i32 k = 0; k < 4; ++k) {   // the tail: four pieces, each dimmer, the first at the head
        const i32 a0 = k * 6, a1 = a0 + 6;
        if (((p * 72) >> 8) < a1) break;   // no tail behind where it started
        const i32 x0 = hx - dx * ((a0 * 9) >> 3), y0 = hy - ((a0 * 2) >> 3), x1 = hx - dx * ((a1 * 9) >> 3), y1 = hy - ((a1 * 2) >> 3);
        op1f_paint_line(c, x0, y0, x1, y1, k == 0 ? 2 : 1, ff_colour(0xe8f0ffu, (lv * (u32)(4 - k)) >> 2));
    }
    op1f_paint_box(c, hx - 1, hy - 1, 2, 2, ff_colour(0xffffffu, lv));
}
static void hdr_slider(void* c, i32 mid, i32 off, unsigned lc, unsigned rc) {
    const i32 half = 50, x0 = mid - half, top = 37, h = 10;
    for (i32 i = 0; i < 2 * half; i += 2) {
        const unsigned base = blend(lc, rc, (i * 164) >> 10);
        op1f_paint_box(c, x0 + i, top, 2, h, blend(BLACK, base, 5));
    }
    const unsigned ec = off > 0 ? rc : lc;
    const i32 n = off < 0 ? -off : off;
    for (i32 j = 0; j < n; ++j) {
        const i32 part = 7 + ((j * 9 * 41) >> 11);   // 7 to 16 sixteenths over 50 pixels: the colour soon, saturated at the end
        const unsigned fill = blend(C(0x484848), ec, part > 16 ? 16 : part);
        const i32 x = off > 0 ? mid + 1 + j : mid - 1 - j;
        op1f_paint_box(c, x, top + 1, 1, h - 2, fill);
        op1f_paint_box(c, x, top + 1, 1, 2, blend(fill, WHITE, 4));   // a light top edge, as glass
    }
    op1f_paint_box(c, mid, top - 2, 1, h + 4, MID);
    const i32 hx = mid + off;
    if (off) op1f_paint_box(c, hx - 3, top - 1, 7, h + 2, blend(BLACK, ec, 9));
    op1f_paint_box(c, hx - 1, top - 3, 3, h + 6, WHITE);
}
static const unsigned kSliderL[8] = {0, 0, C(0x3a4a8a), C(0x72a2cc), C(0x5a6a7a), C(0xff8a3a), C(0x6a6a6a), 0};   // each slider's left end and
static const unsigned kSliderR[8] = {0, 0, C(0xffe9b0), C(0xcaa87e), C(0xc07ad8), C(0x4ad0c0), C(0xff4a2a), 0};   // right end (BALANCE: the bass's blue, the melody's ochre)


// (19 Dec 2026, John, v2) the main row: the two sounds (named by their discs) and MORPH on orange; grey the dice (v4).
// The shift row: SPLIT, BALANCE, SLIDE (PUNCH's place, v3) and PAN, each title with its old header graphic under it (the sliders from the
// middle, PAN's ping-pong or random), as before the swamp; the vines below show the same values.
// The DUO badge's border: a vine round the box, a thick strand with a thin one twining across it, a leaf now and then
// on alternate sides, and a curl at the top-left and bottom-right corners.
// fill: the inside, right up to the stem wherever it wanders out (no dark gaps when linked)
static void vine_at(i32 x, i32 y, i32 w, i32 h, i32 d, i32* qx, i32* qy, i32* nx, i32* ny) {
    if (d <= w) { *qx = x + d; *qy = y; *nx = 0; *ny = -1; }
    else if (d <= w + h) { *qx = x + w; *qy = y + d - w; *nx = 1; *ny = 0; }
    else if (d <= 2 * w + h) { *qx = x + w - (d - w - h); *qy = y + h; *nx = 0; *ny = 1; }
    else { *qx = x; *qy = y + h - (d - 2 * w - h); *nx = -1; *ny = 0; }
}
static void vine_frame(void* c, i32 x, i32 y, i32 w, i32 h, unsigned fill) {
    const i32 per = 2 * (w + h);
    // (19 Dec 2026, John: "orange seeps out of vine border") the box inset by the stem's furthest wander inward, then
    // out to the stem wherever it is, so the fill stops under the stem and never shows past it
    op1f_paint_box(c, x + 2, y + 2, w - 3, h - 3, fill);
    for (i32 d = 1; d <= per; ++d) {
        i32 qx, qy, nx, ny; vine_at(x, y, w, h, d, &qx, &qy, &nx, &ny);
        const i32 wv = gfx::sine((d & ~1) * 23) >> 9;
        if (wv > -2) op1f_paint_line(c, qx - nx * 2, qy - ny * 2, qx + nx * wv, qy + ny * wv, 1, fill);
    }
    u32 side = 0;
    i32 px = x, py = y;
    for (i32 d = 2; d <= per; d += 2) {
        i32 qx, qy, nx, ny; vine_at(x, y, w, h, d, &qx, &qy, &nx, &ny);   // the point at d along the edge, and which way is outward
        const i32 wv = gfx::sine(d * 23) >> 9;   // -2..2: the stem wanders a little, as a vine does
        qx += nx * wv; qy += ny * wv;
        op1f_paint_line(c, px, py, qx, qy, 3, VINE_HI);
        const i32 tw = gfx::sine(d * 90) >> 9;   // -2..2: the thin strand winding over and under
        op1f_paint_line(c, px - nx * tw, py - ny * tw, qx - nx * tw, qy - ny * tw, 1, DIM);
        if ((d & 15) == 0) {
            side ^= 1u;
            const i32 o = side ? 3 : -3;
            gfx::ellipse(c, (qx + nx * o) << 4, (qy + ny * o) << 4, (nx ? 2 : 3) << 4, (nx ? 3 : 2) << 4, 0, side ? LEAF : C(0x24603a));
        }
        px = qx; py = qy;
    }
    op1f_paint_line(c, x - 2, y + 6, x - 5, y + 2, 2, VINE_HI); op1f_paint_line(c, x - 5, y + 2, x - 3, y - 1, 2, VINE_HI);   // curls
    op1f_paint_line(c, x + w + 2, y + h - 6, x + w + 5, y + h - 2, 2, VINE_HI); op1f_paint_line(c, x + w + 5, y + h - 2, x + w + 3, y + h + 1, 2, VINE_HI);
}
// (v4, 19 Dec 2026, John: "dice should just be a grey disc and dice rolls next to it") the grey slot of the main row: the
// knob's disc and a die beside it. A click rolls it: for half a second it tumbles (turning, hopping, its face flicking),
// then lands on a new face. g_dice_t: ms since the roll (from 600, settled); g_dice_face 1..6.
static u32 g_dice_t = 600, g_dice_face = 5;
static bool g_aa_on;   // (19 Dec 2026) Anchor Arp plays this sound: no BALANCE (its mixer sets the levels)
static bool g_bal_msg;  // and BALANCE was just turned: the foot says where the levels are

static void die_face(void* c, i32 cx, i32 cy, i32 ca, i32 sa, u32 face) {   // ca, sa: the turn's cosine and sine (Q10)
    static const signed char PIP[6][6][2] = {{{0, 0}}, {{-1, -1}, {1, 1}}, {{-1, -1}, {0, 0}, {1, 1}},
        {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}, {{-1, -1}, {1, -1}, {0, 0}, {-1, 1}, {1, 1}},
        {{-1, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {1, 1}}};
    if (sa == 0 && ca == 1024) {   // (John, 19 Dec 2026: "the dots ... more placed on the left of the face") at rest: exact boxes,
        // so the unit's own line drawing (whose width 2 need not grow the way the Mac's does) cannot shift the face
        op1f_paint_box(c, cx - 9, cy - 9, 18, 18, KNOB[2]);   // 18 x 18, centred on cx - 0.5, cy - 0.5
        for (u32 i = 0; i < face; ++i)   // 2 x 2 pips, 3 px in from each edge, centred the same
            op1f_paint_box(c, cx - 1 + PIP[face - 1][i][0] * 5, cy - 1 + PIP[face - 1][i][1] * 5, 2, 2, BLACK);
        return;
    }
    const i32 h = 8;
    for (i32 s = -h; s <= h; ++s) {   // the body: lines across it, turned (every pixel row, no gaps at 45 degrees)
        const i32 x0 = cx + ((s * ca + h * sa) >> 10), y0 = cy + ((s * sa - h * ca) >> 10);
        const i32 x1 = cx + ((s * ca - h * sa) >> 10), y1 = cy + ((s * sa + h * ca) >> 10);
        op1f_paint_line(c, x0, y0, x1, y1, 2, KNOB[2]);
    }
    for (u32 i = 0; i < face; ++i) {
        const i32 px = PIP[face - 1][i][0] * 5, py = PIP[face - 1][i][1] * 5;
        const i32 x = cx + ((px * ca - py * sa) >> 10), y = cy + ((px * sa + py * ca) >> 10);
        gfx::ellipse(c, x << 4, y << 4, 3 << 3, 3 << 3, 0, BLACK);
    }
}
static void dice(void* c, i32 mid) {
    {   // (John: "disk should be a click disc") the knob's disc with a ring of ticks, a knob to click, as Anchor Arp's
        const i32 cx = mid - 14, cy = 21;   // (the disc and the die together centred in the slot)
        gfx::ellipse(c, cx << 4, cy << 4, 5 << 4, 5 << 4, 0, KNOB[2]);
        static const signed char kTick[8][2] = {{0, -8}, {6, -6}, {8, 0}, {6, 6}, {0, 8}, {-6, 6}, {-8, 0}, {-6, -6}};
        for (u32 i = 0; i < 8u; ++i) op1f_paint_box(c, cx + kTick[i][0] - 1, cy + kTick[i][1] - 1, 2, 2, GREY);
    }
    const u32 t = g_dice_t;
    if (t >= 500u) { die_face(c, mid + 14, 21, 1024, 0, g_dice_face); return; }
    const i32 left = 500 - (i32)t;                    // 500 .. 1
    const i32 ang = (left * left) >> 7;               // tenths of a degree: about 5 turns, slowing to rest
    const i32 hop = (gfx::sine((i32)t * 18) * 6) >> 10;   // up and down, about five hops
    const i32 lift = hop < 0 ? -hop : hop;
    u32 face = ((t >> 6) * 5u + g_dice_face) & 7u;   // flicking faces
    if (face >= 6u) face -= 6u;
    ++face;
    die_face(c, mid + 14, 21 - ((lift * left) >> 9), gfx::sine(ang + 900), gfx::sine(ang), face);
}
static const unsigned char SHIFT_SLOT[4] = {(unsigned char)df::DSplit, (unsigned char)df::DBalance, (unsigned char)df::DAccent, (unsigned char)df::DPan};
static const char* const SHIFT_TITLE[4] = {"SPLIT", "BALANCE", "SLIDE", "PAN"};   // (v3) SLIDE in PUNCH's place (its value in that slot, dragonfly.cpp)
static void titles(void* c, bool shift, const i32* v, i32 morph_glow) {
    for (u32 k = 0; k < 4; ++k) {
        const i32 mid = 60 + 120 * (i32)k;
        if (!shift) {
            if (k == 0) {
                const bool one = duo_where < 8u && duo_one[duo_where] != 0;
                vine_frame(c, mid - 52, 6, 104, 30, one ? C(0x9ccb55) : BLACK);   // (John, 19 Dec 2026) a border like a vine
                gfx::text_centre(c, aa::kInter13, mid, 25, one ? "LINKED" : "DUO", one ? BLACK : GREY);
            } else if (k == 2) {
                dice(c, mid);
            } else if (k == 3) {   // (John, 19 Dec 2026) MORPH in a vine-bordered box like DUO's; turned, it fills orange
                const i32 part = (morph_glow * 16 + 128) >> 8;   // 0 .. 16, settling with the arch's glow
                vine_frame(c, mid - 52, 6, 104, 30, part ? blend(BLACK, KNOB[3], part) : BLACK);
                gfx::text_centre(c, aa::kInter13, mid, 25, "MORPH", part >= 9 ? BLACK : KNOB[3]);
            }
            continue;
        }
        const u32 slot = SHIFT_SLOT[k];
        if (slot == (u32)df::DBalance && g_aa_on) {   // (19 Dec 2026, John) Anchor Arp's mixer sets the two levels
            gfx::text_centre(c, aa::kInter13, mid, 17, SHIFT_TITLE[k], blend(BLACK, KNOB[k], 9));
            gfx::text_centre(c, aa::kInter10, mid, 37, "levels set in", GREY);
            gfx::text_centre(c, aa::kInter10, mid, 50, "anchor arp mixer", GREY);
            continue;
        }
        gfx::text_centre(c, aa::kInter13, mid, 17, SHIFT_TITLE[k], KNOB[k]);
        if (k == 2) {   // (v3) SLIDE: from nothing at the left, a bar out to the right as far as it goes, a block at its end
            const i32 g = df::clampi(v[slot], 0, 100), w = (g * 901) >> 10;   // 0 .. 88
            op1f_paint_line(c, mid - 44, 42, mid + 44, 42, 2, MID);
            op1f_paint_box(c, mid - 45, 34, 3, 16, GREY);
            if (w) {
                op1f_paint_line(c, mid - 44, 42, mid - 44 + w, 42, 2, blend(BLACK, KNOB[k], 8));
                op1f_paint_box(c, mid - 44 + w - 3, 36, 6, 12, KNOB[k]);
            }
        } else if (slot == (u32)df::DPan) {
            const i32 off = df::clampi(v[slot], 0, 100) - 50;
            op1f_paint_line(c, mid - 44, 42, mid + 44, 42, 2, MID);
            op1f_paint_box(c, mid - 1, 34, 3, 16, GREY);
            i32 w = ((off < 0 ? -off : off) * 901) >> 10;
            if (off && w < 6) w = 6;
            if (w && off > 0) {
                op1f_paint_line(c, mid - w, 42, mid + w, 42, 2, blend(BLACK, KNOB[k], 8));
                op1f_paint_box(c, mid - w - 3, 36, 6, 12, KNOB[k]); op1f_paint_box(c, mid + w - 3, 36, 6, 12, KNOB[k]);
            } else if (w) {
                static const i32 hop[6] = {37, 46, 40, 44, 36, 47};
                for (i32 i = 0; i < 6; ++i) op1f_paint_box(c, mid - w + ((2 * w * i * 51) >> 8) - 2, hop[i], 4, 4, KNOB[k]);
            }
        } else hdr_slider(c, mid, df::clampi(v[slot], 0, 100) - 50, kSliderL[slot], kSliderR[slot]);
    }
}
// The whole scene. v: the eight knob values; morph: the more value; glow[9]: each knob's glow (0..256), [8] MORPH's.
static void scene(void* c, bool shift, const i32* v, i32 morph, const i32* glow, u32 t, u32 ia, u32 im, bool one, u32 how) {
    unsigned short* mem = g_back;
    if (mem && !g_made) make(c, mem);
    if (mem && g_made) op1f_paint_block(c, 0, 0, SCREEN_W, SCREEN_H, mem, SCREEN_W, -1);
    else back(c);
    twinkle(c, t);
    header_sky(c, t);
    glints(c, t);
    ripples(c, t);
    croc(c, t);
    arch(c, df::clampi(morph, 0, 100), glow[8]);
    if (mem && g_made) op1f_paint_block(c, FG_X, 0, FG_W, SCREEN_H, mem + BG_PIXELS, FG_W, (int)KEY);
    else front(c);
    arch_glow(c, df::clampi(morph, 0, 100), glow[8]);
    const i32 rhy = branch_y(RBX, RBY, REX, REY, 300) + 3;
    // (v2) the shift row's four, always shown: SPLIT climbs the left tree, BALANCE hangs from the left branch, SLIDE from the
    // right one, PAN climbs the right tree
    climber(c, LT, df::clampi(v[df::DSplit], 0, 100), glow[df::DSplit]);
    if (!g_aa_on) hanger(c, 180, branch_y(LBX, LBY, LEX, LEY, 180) + 3, df::clampi(v[df::DBalance], 0, 100), glow[df::DBalance]);
    hanger(c, 300, rhy, df::clampi(v[df::DAccent], 0, 100), glow[df::DAccent]);
    climber(c, RT, df::clampi(v[df::DPan], 0, 100), glow[df::DPan]);
    titles(c, shift, v, glow[8]);
    duo_name(c, ia, false, KNOB[0], "bass part", !shift, one && ia < (u32)df::kDuoNight ? "one sound" : 0);
    duo_name(c, im, true, KNOB[1], "melody part", !shift, one && im < (u32)df::kDuoNight ? "one sound" : 0);
    duo_flies(c, t);
    if (g_bal_msg) {   // John's message: size 16, an orange disc with "!" (do this first) centred on the lowercase's middle
        const i32 base = SCREEN_H - 8, x = 6;
        static const char kMsg[] = "set the levels in anchor arp's mixer";
        op1f_paint_box(c, 0, base - 20, x + 29 + gfx::width(aa::kInter16, kMsg) + 8, SCREEN_H - base + 20, C(0x03070b));   // a dark plate, as the names'
        gfx::ellipse(c, (x * 16) + 168, base * 16 - 72, 168, 168, 0, KNOB[3]);
        op1f_paint_box(c, x + 9, base - 11, 3, 9, BLACK);   // the "!": its stroke and dot, centred both ways on the disc
        op1f_paint_box(c, x + 9, base, 3, 2, BLACK);
        gfx::text(c, aa::kInter16, x + 29, base, kMsg, KNOB[3]);
    }
    if (how & (u32)OP1F_SHOWN_OFF) gfx::text_centre(c, aa::kInter13, SCREEN_W / 2, 170, "switched off", RED);
}
}   // namespace sw
