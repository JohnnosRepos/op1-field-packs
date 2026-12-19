// dragonfly fx: Dragonfly's own effect, a train of four wagons in the unit's effect list. It runs once a sound (after
// the voices are mixed), at 44,100 frames a second, 64 a block:
//   drive    a soft clip (1x to 12x) and a tone after it: dark and warm (lows only) to bright and crunchy (highs up)
//   chorus   two taps on a short line swept by a triangle in opposite directions, one to each side (Juno-like): slow
//            and lush (0.12 Hz, 4 ms deep) to a fast warble (7.2 Hz, 0.8 ms)
//   delay    a ping-pong echo in time with the tempo (1/16 to 1/2), darkened each time round: from one echo to a trail
//   reverb   two diffusers, then four lines mixed by a Hadamard matrix with damping in the loop: small room to big hall
// The four knobs are how much of each (0 leaves the sound bit for bit as it came, with WIDTH at 50); a character for each, and the echo's
// time, are kept as more values (base 65), which Dragonfly's preset knob sets to suit the preset.
// Switched off, the echoes and the reverb ring out and take nothing new; once their lines are silent nothing runs.
// The audio thread: no division but by powers of two, no 64-bit product, no float, a few words of stack. Every product
// that feeds a loop rounds toward 0, so a tail dies to exact silence.
#pragma once
#include "fx_tables.h"

namespace dfx {
typedef unsigned u32;
typedef int i32;
typedef short i16;

enum { FRAMES = 64 };
enum { KDrive = 0, KChorus, KDelay, KReverb, KCount };                 // the knobs, 0..100
enum { MTone = 0, MSpeed, MRepeats, MSize, MTime, MFor, MWidth, MMorph, MTilt, MCount };   // the more values (MTime 0..7,
          // MFor -1..511, MWidth 0..100: Dragonfly's WIDTH, MMorph 0..100: MIX, MTilt 0..100: TONE; all 50 as made)

// MORPH (14 Dec 2026, John: a morph knob on the fx page): one knob over the whole train, on top of the four knobs (which
// it never moves). In the middle the train plays as the knobs say. Left, every wagon fades out together, the echo's
// repeats and the room shrinking with it: dry at the end. Right, each wagon grows toward full by the path's share
// (eighths), the repeats and the room by half that: a path for each kind of preset (a bass gains grit and no room, a
// pad a big room and chorus, a pluck echoes), and one for a sound that isn't Dragonfly's.
enum { PATHS = 9, PATH_NONE = 8 };   // 0..7 Dragonfly's kinds (synth.h Category), 8 any other sound
//                                       drive chorus delay reverb, eighths of the way to full at the right end
const unsigned char kMorphPath[PATHS][4] = {{5, 2, 2, 0},    // bass
                                            {3, 3, 5, 5},    // lead
                                            {0, 3, 7, 6},    // pluck
                                            {3, 2, 7, 4},    // arp
                                            {0, 5, 4, 8},    // pad
                                            {1, 4, 5, 6},    // keys
                                            {0, 3, 6, 8},    // bell
                                            {2, 5, 6, 7},    // fx
                                            {1, 4, 5, 6}};   // another sound
// The knobs and the more values as MORPH has them: k the four amounts, m the more values (both changed in place).
inline void morphed(int* k, int* m, unsigned path) {
    int mo = m[MMorph] - 50;
    mo = mo < -50 ? -50 : mo > 50 ? 50 : mo;
    if (!mo) return;
    const unsigned char* w = kMorphPath[path < (unsigned)PATHS ? path : (unsigned)PATH_NONE];
    for (int i = 0; i < 4; ++i) {
        const int a = k[i] < 0 ? 0 : k[i] > 100 ? 100 : k[i];
        // left: a x (50 + mo) / 50; right: a + (100 - a) x mo x w / 400 (x 1311 >> 16 is / 50, x 164 >> 16 is / 400)
        k[i] = mo < 0 ? (a * (50 + mo) * 1311) >> 16 : a + (((100 - a) * mo * w[i] * 164) >> 16);
    }
    static const int kOf[2] = {MRepeats, MSize}, kWagon[2] = {2, 3};   // the echo's repeats, the room's size
    for (int j = 0; j < 2; ++j) {
        const int v = m[kOf[j]] < 0 ? 0 : m[kOf[j]] > 100 ? 100 : m[kOf[j]];
        m[kOf[j]] = mo < 0 ? v + ((v * mo * 655) >> 16) : v + (((100 - v) * mo * w[kWagon[j]] * 82) >> 16);
    }
}
enum { DL = 65536, CL = 1024, RL = 4096, AL = 512 };                   // the lines' lengths (powers of two)
// The reverb runs at half rate (14 Dec 2026, CPU: on the unit dragonfly fx took 72,000 to 107,000 cycles a block and
// tipped the sound over with a busy synth; John chose a lighter train): 32 frames a block at 22,050 a second, each the
// mean of two, and its wet sound back up to 44,100 by straight lines between them. Every line keeps its length in
// milliseconds (the frames below are halved), so the rooms' sizes and decay times stay; the tail has nothing above
// 11 kHz and a little less shimmer at the top, and costs about half.
enum { AP1 = 71, AP2 = 190, AP3 = 49, AP4 = 121 };                     // the diffusers, 2.2 to 8.6 ms (half-rate frames)
enum { RDEPTH = 7 << 8 };                                              // the reverb lines' drift, 7 half-rate frames (0.3 ms) either way (frames x 256)
enum { CHORUS_BASE = 265 << 8 };                                       // the chorus's middle, 6 ms (frames x 256)
enum { CH_LOWS = 922 };     // (14 Dec) the chorus taps' high-pass, about 200 Hz (Q15: 1 - e^(-2 pi 200 / 44100))
enum { CH_CROSS = 9830 };
enum { TILT_C = 4352 };     // (14 Dec) TONE's split, about 1 kHz (Q15: 1 - e^(-2 pi 1000 / 44100))   // (14 Dec) how much of the other side's tap each side takes away, 0.3 (Q15)

struct State {
    u32 dw, dfilled, dquiet, rw, rquiet, rclear, cw, lfo, ch_used, aw, aw2, rph[4];
    i32 tone_l, tone_r, echo_l, echo_r, rlp[4];
    i32 chl_a, chl_b;       // the chorus taps' lows (x16), taken out so the low end stays mono (14 Dec)
    u32 chq, rin;           // (14 Dec) frames since the chorus line, the reverb's diffusers last took a sound (up to a cap)
    i32 wlo;                // (14 Dec) WIDTH's low end of the side (x16), kept in the middle
    i32 tlo_l, tlo_r;       // (14 Dec) TONE's tilt: each side's lows (x4)
    i32 rpl, rpr;           // (14 Dec) the reverb's last half-rate wet frame, each side: the line up to the next starts there
    i16 dl[DL][2];          // the echo: the left's and the right's frame side by side
    i16 rv[4][RL];          // the reverb's lines
    i16 ap[4][AL];          // its diffusers
    i16 tap[4][FRAMES >> 1]; // the four lines' reads for a block (drifting, so each is between two frames), half rate
    i16 cl[CL];             // the chorus's line
};
enum { STATE_BYTES = 327680 };
static_assert(sizeof(State) <= (unsigned)STATE_BYTES, "the state fits the memory asked");

#if defined(__bfin__)
#define DFX_LOOP __attribute__((noinline))
#else
#define DFX_LOOP inline
#endif

inline i32 clamp16(i32 x) { return x > 32767 ? 32767 : x < -32767 ? -32767 : x; }
inline i32 held(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }
// x (up to 17 bits) times g (Q15, up to 32768), rounded toward 0
inline i32 mulz(i32 x, i32 g) { return (x * g + ((x >> 31) & 32767)) >> 15; }
// a one-pole smoother toward x, keeping `keep` (Q15) of its distance each frame: the distance rounds toward 0, so it
// settles on x exactly (lp += (x - lp) * c would stick a step or two away and feed a loop forever)
inline i32 toward(i32 lp, i32 x, i32 keep) { return x + mulz(lp - x, keep); }

// ---- drive: one side at a time
DFX_LOOP void drive_side(i32* buf, u32 frames, i32& lp_, i32 g, i32 comp, i32 t, i32 m) {
    i32 lp = lp_;
    for (u32 i = 0; i < frames; ++i) {
        const i32 x = buf[i] >> 16;
        const i32 u = clamp16((x * g) >> 8);
        const i32 cube = (((u * u) >> 15) * u) >> 15;
        const i32 y = (clamp16((3 * u - cube) >> 1) * comp) >> 15;
        lp = toward(lp, y, 32768 - LP_1K);
        const i32 w = clamp16(lp + (((y - lp) * t) >> 12));
        buf[i] = clamp16(x + mulz(w - x, m)) << 16;
    }
    lp_ = lp;
}
inline void drive_loop(i32* left, i32* right, u32 frames, State& s, i32 amount, i32 tone) {
    const i32 g = kDriveGain[amount], comp = kDriveComp[amount], t = kTilt[tone], m = amount * 327;   // m: Q15, 100 just under 1
    drive_side(left, frames, s.tone_l, g, comp, t, m);
    drive_side(right, frames, s.tone_r, g, comp, t, m);
}

// ---- chorus: the mean of the sides into the line; tap A to the left, tap B to the right, beside the dry sound
inline i32 tap(const i16* line, u32 w, i32 d) {   // d frames x 256 behind w
    const u32 back = (u32)d >> 8, frac = (u32)d & 255u;
    const i32 a = line[(w - back) & (u32)(CL - 1)], b = line[(w - back - 1u) & (u32)(CL - 1)];
    return a + (((b - a) * (i32)frac) >> 8);
}
DFX_LOOP void chorus_loop(i32* left, i32* right, u32 frames, State& s, i32 amount, i32 speed, i32 lows) {
    const u32 step = kChStep[speed];
    const i32 depth = kChDepth[speed], wet = amount * 197;   // 100: 0.6
    u32 w = s.cw, ph = s.lfo;
    i32 la = s.chl_a, lb = s.chl_b;
    i16* line = s.cl;
    for (u32 i = 0; i < frames; ++i) {
        const i32 l = left[i] >> 16, r = right[i] >> 16;
        line[w & (u32)(CL - 1)] = (i16)((l + r) >> 1);
        const i32 sp = (i32)ph;
        const i32 tri = ((sp ^ (sp >> 31)) >> 15) - 32768;   // -32768..32767, a triangle
        const i32 off = (i32)(((tri >> 1) * (depth >> 1)) >> 13);   // tri x depth / 32768, without overflow
        i32 a = tap(line, w, CHORUS_BASE + off), b = tap(line, w, CHORUS_BASE - off);
        // the taps lose what is under about 200 Hz (a one-pole high-pass): the low end stays in the middle, as in
        // the sounds John loves (Analog Lab: width that grows with pitch, a mono bass), and the lows don't smear
        // (lows 0: the full-range chorus of the june genre, the taps whole; their lows stay at 0)
        la += mulz((a << 4) - la, lows); lb += mulz((b << 4) - lb, lows);
        a -= la >> 4; b -= lb >> 4;
        // each side takes a little of the other tap away (CH_CROSS): wider, as the taps differ, and nothing cancels in mono
        left[i] = clamp16(l + mulz(a - mulz(b, CH_CROSS), wet)) << 16;
        right[i] = clamp16(r + mulz(b - mulz(a, CH_CROSS), wet)) << 16;
        ++w; ph += step;
    }
    s.cw = w & (u32)(CL - 1); s.lfo = ph; s.chl_a = la; s.chl_b = lb;
}

// ---- delay: ping-pong (the left's echo goes over to the right and back), darkened each time round
DFX_LOOP void delay_loop(i32* left, i32* right, u32 frames, State& s, i32 amount, i32 repeats, u32 delay, bool on) {
    const i32 fb = kFeedback[repeats], wet = amount * 180;   // 100: 0.55
    const u32 in_mask = on ? 0xffffffffu : 0u;
    u32 w = s.dw, written = 0;
    const u32 filled = s.dfilled;
    i32 el = s.echo_l, er = s.echo_r;
    for (u32 i = 0; i < frames; ++i) {
        i32 a = 0, b = 0;
        if (delay <= filled + i) {
            const i16* f = s.dl[(w - delay) & (u32)(DL - 1)];
            a = f[0]; b = f[1];
        }
        const i32 l = left[i] >> 16, r = right[i] >> 16;
        const i32 in = (i32)((u32)((l + r) >> 1) & in_mask);
        el = toward(el, a, 32768 - LP_ECHO); er = toward(er, b, 32768 - LP_ECHO);
        const i32 to_l = clamp16(in + mulz(er, fb)), to_r = clamp16(mulz(el, fb));
        s.dl[w][0] = (i16)to_l; s.dl[w][1] = (i16)to_r;
        written |= (u32)to_l | (u32)to_r;
        w = (w + 1u) & (u32)(DL - 1);
        // each side takes a little of the other tap away (CH_CROSS): wider, as the taps differ, and nothing cancels in mono
        left[i] = clamp16(l + mulz(a - mulz(b, CH_CROSS), wet)) << 16;
        right[i] = clamp16(r + mulz(b - mulz(a, CH_CROSS), wet)) << 16;
    }
    s.dw = w; s.echo_l = el; s.echo_r = er;
    s.dfilled = filled + frames > (u32)DL ? (u32)DL : filled + frames;
    const u32 q = s.dquiet + frames;
    s.dquiet = written ? 0u : q > (u32)DL ? (u32)DL : q;
}

// ---- reverb, in two passes (the Blackfin has eight data registers: one loop for all of it spills)
// the input (the mean of the sides, halved) through two allpasses, into d
DFX_LOOP void diffuse_loop(const i32* left, const i32* right, i16* d, u32 half, State& s, bool on) {
    const i32 ga = 19661;   // 0.6
    const u32 in_mask = on ? 0xffffffffu : 0u;
    i16* ap0 = s.ap[0]; i16* ap1 = s.ap[1];
    u32 aw = s.aw;
    for (u32 i = 0; i < half; ++i) {   // a half-rate frame: the mean of two, halved as before
        const i32 x = (i32)((u32)(((left[2 * i] >> 16) + (left[2 * i + 1] >> 16) + (right[2 * i] >> 16) + (right[2 * i + 1] >> 16)) >> 3) & in_mask);
        const i32 y1 = clamp16(ap0[(aw - (u32)AP1) & (u32)(AL - 1)] - mulz(x, ga));
        ap0[aw] = (i16)clamp16(x + mulz(y1, ga));
        const i32 y2 = clamp16(ap1[(aw - (u32)AP2) & (u32)(AL - 1)] - mulz(y1, ga));
        ap1[aw] = (i16)clamp16(y1 + mulz(y2, ga));
        d[i] = (i16)y2;
        aw = (aw + 1u) & (u32)(AL - 1);
    }
    s.aw = aw;
}
// two more diffusers, in place: the tail thickens at once
DFX_LOOP void diffuse2_loop(i16* d, u32 half, State& s) {
    const i32 ga = 16384;   // 0.5
    i16* ap2 = s.ap[2]; i16* ap3 = s.ap[3];
    u32 aw = s.aw2;
    for (u32 i = 0; i < half; ++i) {
        const i32 x = d[i];
        const i32 y1 = clamp16(ap2[(aw - (u32)AP3) & (u32)(AL - 1)] - mulz(x, ga));
        ap2[aw] = (i16)clamp16(x + mulz(y1, ga));
        const i32 y2 = clamp16(ap3[(aw - (u32)AP4) & (u32)(AL - 1)] - mulz(y1, ga));
        ap3[aw] = (i16)clamp16(y1 + mulz(y2, ga));
        d[i] = (i16)y2;
        aw = (aw + 1u) & (u32)(AL - 1);
    }
    s.aw2 = aw;
}
// a triangle of a 32-bit phase, -16384..16384
inline i32 tri16(u32 ph) { const i32 a = (i32)((ph >> 17) & 0x7fffu); return a < 16384 ? a * 2 - 16384 : (32767 - a) * 2 - 16384; }
const u32 kRevStep[4] = {1930000u, 2680000u, 3680000u, 4800000u};   // the drifts' phase steps a block (32-bit phase)
// the four lines' reads for the block, each drifting slowly (0.3 to 0.8 Hz, 0.3 ms): the tail loses its ring
DFX_LOOP void tap_loop(u32 half, State& s, i32 size) {
    const i32 depth = (i32)RDEPTH + ((size * 2130) >> 6);   // 13 Dec: bigger rooms swim more (0.3 ms to 0.9 ms), a lusher tail
    const u32 w = s.rw;
    for (u32 k = 0; k < 4u; ++k) {
        const u32 p0 = s.rph[k], p1 = p0 + kRevStep[k];
        s.rph[k] = p1;
        const i32 len = (i32)(kRevLen[k] >> 1) << 8;   // the line's length in half-rate frames
        i32 pos = len + ((tri16(p0) * depth) >> 14);
        const i32 end = len + ((tri16(p1) * depth) >> 14);
        const i32 inc = (end - pos) >> 5;   // 32 half-rate frames a block
        const i16* line = s.rv[k];
        i16* out = s.tap[k];
        for (u32 i = 0; i < half; ++i) {
            const u32 at = w + i - (u32)(pos >> 8);
            const i32 a = line[at & (u32)(RL - 1)], b = line[(at - 1u) & (u32)(RL - 1)];
            out[i] = (i16)(a + (((b - a) * (pos & 255)) >> 8));
            pos += inc;
        }
    }
}
// the four lines, mixed by the Hadamard matrix, damped, fed back; their sums added to the sides
DFX_LOOP void fdn_loop(i32* left, i32* right, const i16* d, u32 half, State& s, i32 amount, i32 size) {
    // the damping's one-pole kept to the same corner at half rate: keep squared
    const i32 g = kRevGain[size], keep1 = 32768 - kRevDamp[size], keep = (keep1 * keep1) >> 15, wet = amount * 197;
    i32 pl = s.rpl, pr = s.rpr;
    u32 w = s.rw, written = 0;
    i32 lp0 = s.rlp[0], lp1 = s.rlp[1], lp2 = s.rlp[2], lp3 = s.rlp[3];
    i16* r0 = s.rv[0];   // the four lines are RL apart: r0 + k * RL
    for (u32 i = 0; i < half; ++i) {
        const i32 x0 = s.tap[0][i], x1 = s.tap[1][i], x2 = s.tap[2][i], x3 = s.tap[3][i];
        const i32 yl = mulz(x0 + x2, wet), yr = mulz(x1 + x3, wet);   // the wet frame; the one between, halfway
        left[2 * i] = clamp16((left[2 * i] >> 16) + ((pl + yl) >> 1)) << 16;
        right[2 * i] = clamp16((right[2 * i] >> 16) + ((pr + yr) >> 1)) << 16;
        left[2 * i + 1] = clamp16((left[2 * i + 1] >> 16) + yl) << 16;
        right[2 * i + 1] = clamp16((right[2 * i + 1] >> 16) + yr) << 16;
        pl = yl; pr = yr;
        const i32 s01 = x0 + x1, d01 = x0 - x1, s23 = x2 + x3, d23 = x2 - x3, x = d[i];
        // halves, toward 0: the matrix keeps the energy; held so that no product overflows
        lp0 = toward(lp0, clamp16((s01 + s23) / 2), keep); lp1 = toward(lp1, clamp16((d01 + d23) / 2), keep);
        lp2 = toward(lp2, clamp16((s01 - s23) / 2), keep); lp3 = toward(lp3, clamp16((d01 - d23) / 2), keep);
        const i32 w0 = clamp16(x + mulz(lp0, g)), w1 = clamp16(x + mulz(lp1, g));
        const i32 w2 = clamp16(x + mulz(lp2, g)), w3 = clamp16(x + mulz(lp3, g));
        r0[w] = (i16)w0; r0[RL + w] = (i16)w1; r0[2 * RL + w] = (i16)w2; r0[3 * RL + w] = (i16)w3;
        written |= (u32)w0 | (u32)w1 | (u32)w2 | (u32)w3;
        w = (w + 1u) & (u32)(RL - 1);
    }
    s.rw = w;
    s.rpl = pl; s.rpr = pr;
    s.rlp[0] = lp0; s.rlp[1] = lp1; s.rlp[2] = lp2; s.rlp[3] = lp3;
    const u32 q = s.rquiet + half;
    s.rquiet = written ? 0u : q > (u32)RL ? (u32)RL : q;
}
inline void reverb_loop(i32* left, i32* right, u32 frames, State& s, i32 amount, i32 size, bool on) {
    i16 d[FRAMES >> 1];
    const u32 half = frames >> 1;
    diffuse_loop(left, right, d, half, s, on);
    diffuse2_loop(d, half, s);
    tap_loop(half, s, size);
    fdn_loop(left, right, d, half, s, amount, size);
}

// The reverb's lines cleared a quarter at a time (the audio thread may not clear them in one block), when the reverb
// comes back after being away: 0 when done.
inline u32 clear_some(State& s) {
    const u32 k = s.rclear - 1u;   // 4..1 -> line 3..0
    u32* p = (u32*)s.rv[k];
    for (u32 i = 0; i < (u32)(RL >> 1); ++i) p[i] = 0;
    if (k == 0) {
        u32* a = (u32*)s.ap;
        for (u32 i = 0; i < (u32)(2 * AL); ++i) a[i] = 0;
        s.aw = s.aw2 = 0;
        s.rlp[0] = s.rlp[1] = s.rlp[2] = s.rlp[3] = 0;
    }
    return k;
}

// The echo's length in frames for a time of kDiv96[time] 96ths at the block's period (a 96th in frames x 2^18).
inline u32 delay_of(u32 period, u32 time) {
    const u32 p = period >> 6;                          // a 96th, in frames x 2^12
    const u32 n = kDiv96[time & 7u];
    if (p > 0xffffffffu / 192u) return (u32)DL - 1u;   // slower than the line holds anyway
    u32 d = (p * n) >> 12;
    while (d > (u32)(DL - 1)) d >>= 1;                  // too long for the line at a slow tempo: half the time, still in time
    return d < 1u ? 1u : d;
}

// Silence (14 Dec 2026): a block that comes in all 0 while a wagon's lines and smoothers are at rest would come out
// all 0 again (every product rounds toward 0), with nothing in its lines changed but their places; so the wagon only
// moves its places on (and its LFO) and does no work. An idle sound costs a scan of its input.
//   chorus  its line took nothing but 0 for a whole line (chq), its lows at rest (|lows| <= 35, where the high-pass's
//           step rounds to 0). The one change to the sound: before, the lows' leftover stayed on as a DC of a word or
//           two (-90 dB) after every sound, for ever; now it is let go once the line is silent
//   delay   the line filled and all 0 (dquiet), its darkening at 0
//   reverb  the four lines all 0 (rquiet), their dampers at 0, and the diffusers' lines 0: nothing went in for
//           RIN_REST frames, longer than any 0.6 or 0.5 allpass of these lengths takes to round its last word to 0
//           (at most 22 x 142 + 22 x 379 + 17 x 97 + 17 x 241 = 17,208 frames from full scale)
enum { RIN_REST = 32768 };
inline bool silent_block(const i32* left, const i32* right, u32 frames) {
    u32 any = 0;
    for (u32 i = 0; i < frames; ++i) any |= (u32)left[i] | (u32)right[i];
    return any == 0;
}
inline bool lows_at_rest(i32 v) { return v >= -35 && v <= 35; }   // mulz(-v, CH_LOWS) == 0: the high-pass holds still

// A block. knobs: the four amounts; more: the more values (MCount). on: 0 while switched off (tails only).
// full_lows: the chorus spreads the lows too (the june genre, synth.h chorus_full); otherwise they stay in the middle.
inline void process(State& s, i32* left, i32* right, u32 frames, const i32* knobs, const i32* more, bool on, bool fresh,
                    u32 period, bool full_lows = false) {
    if (frames > (u32)FRAMES) frames = FRAMES;
    if (fresh) {   // started anew: forget the lines without clearing them (a host may say fresh with no reset)
        s.dfilled = 0; s.dquiet = DL; s.rquiet = RL; s.rclear = 4; s.ch_used = 0;
        s.tone_l = s.tone_r = s.echo_l = s.echo_r = 0;
        s.chq = 0; s.rin = 0; s.wlo = 0; s.tlo_l = s.tlo_r = 0; s.rpl = s.rpr = 0;
    }
    const i32 dr = held(knobs[KDrive], 0, 100), ch = held(knobs[KChorus], 0, 100);
    const i32 de = held(knobs[KDelay], 0, 100), rv = held(knobs[KReverb], 0, 100);
    bool quiet = on && silent_block(left, right, frames);   // what the next wagon takes: all 0 (checked again after one that ran)
    if (on && dr && !(quiet && s.tone_l == 0 && s.tone_r == 0)) {
        drive_loop(left, right, frames, s, dr, held(more[MTone], 0, 100));
        quiet = quiet && silent_block(left, right, frames);
    }
    if (on && ch) {
        if (!s.ch_used) {   // back after being away: the short line forgotten
            u32* p = (u32*)s.cl;
            for (u32 i = 0; i < (u32)(CL >> 1); ++i) p[i] = 0;
            s.chl_a = s.chl_b = 0;
            s.ch_used = 1;
            s.chq = CL;
        }
        const i32 speed = held(more[MSpeed], 0, 100);
        if (quiet && s.chq >= (u32)CL && lows_at_rest(s.chl_a) && lows_at_rest(s.chl_b)) {
            // the taps read 0; their lows' leftover (a word or two of DC the high-pass's rounding would hold for ever,
            // and which kept the echo and the reverb from resting) is let go: from here the chorus gives exactly 0
            s.chl_a = s.chl_b = 0;
            s.cw = (s.cw + frames) & (u32)(CL - 1); s.lfo += kChStep[speed] * frames;
        } else {
            if (full_lows) s.chl_a = s.chl_b = 0;
            chorus_loop(left, right, frames, s, ch, speed, full_lows ? 0 : (i32)CH_LOWS);
            s.chq = quiet ? (s.chq + frames > (u32)CL ? (u32)CL : s.chq + frames) : 0u;   // 0 in, 0 into the line
            quiet = quiet && silent_block(left, right, frames);
        }
    } else s.ch_used = 0;
    // the echo and the reverb: while on and turned up, and while switched off until their tails are silent; turned
    // down to 0 while on, they are forgotten (nothing of them could be heard), and start anew when turned up
    if (on ? de != 0 : (de != 0 && s.dquiet < (u32)DL)) {
        if (quiet && s.dfilled >= (u32)DL && s.dquiet >= (u32)DL && s.echo_l == 0 && s.echo_r == 0) s.dw = (s.dw + frames) & (u32)(DL - 1);
        else {
            delay_loop(left, right, frames, s, de, held(more[MRepeats], 0, 100), delay_of(period, (u32)held(more[MTime], 0, 7)), on);
            quiet = quiet && silent_block(left, right, frames);
        }
    } else if (on) { s.dfilled = 0; s.dquiet = DL; }
    if (on ? rv != 0 : (rv != 0 && s.rquiet < (u32)RL)) {
        if (s.rclear) s.rclear = clear_some(s);   // lines of before: cleared first, a quarter a block
        else if (quiet && s.rin >= (u32)RIN_REST && s.rquiet >= (u32)RL && !(s.rlp[0] | s.rlp[1] | s.rlp[2] | s.rlp[3])) {
            s.rw = (s.rw + (frames >> 1)) & (u32)(RL - 1);   // (half-rate frames)
            s.aw = (s.aw + (frames >> 1)) & (u32)(AL - 1); s.aw2 = (s.aw2 + (frames >> 1)) & (u32)(AL - 1);
            s.rpl = s.rpr = 0;
            for (u32 k = 0; k < 4u; ++k) s.rph[k] += kRevStep[k];
        } else {
            reverb_loop(left, right, frames, s, rv, held(more[MSize], 0, 100), on);
            s.rin = quiet || !on ? (s.rin + frames > (u32)RIN_REST ? (u32)RIN_REST : s.rin + frames) : 0u;   // nothing went in
        }
    } else if (on && s.rquiet < (u32)RL) { s.rquiet = RL; s.rclear = 4; }
    // WIDTH (14 Dec 2026): Dragonfly's shift-row knob, handed on by its page (50: as made, nothing done). Left of the
    // middle the side (left minus right) narrows to none: mono at 0, the voices' spread, the chorus, the echoes and the
    // reverb all in the middle. Right of it the side above about 200 Hz grows, to twice at 100: the low end stays in
    // the middle, as the chorus keeps it.
    if (quiet) quiet = silent_block(left, right, frames);   // (the echo's and the reverb's tails count)
    const i32 wd = held(more[MWidth], 0, 100) - 50;
    if (on && wd && !(quiet && s.wlo == 0)) {
        const i32 k = wd < 0 ? (50 + wd) * 655 : wd * 655;   // Q15: the side kept, or the high side added
        i32 lo = s.wlo;
        for (u32 i = 0; i < frames; ++i) {
            const i32 l = left[i] >> 16, r = right[i] >> 16, m = (l + r) >> 1, sd = l - m;   // sd: half the difference
            i32 ns;
            if (wd < 0) ns = mulz(sd, k);
            else { lo += mulz((sd << 4) - lo, CH_LOWS); ns = sd + mulz(sd - (lo >> 4), k); }
            left[i] = clamp16(m + ns) << 16;
            right[i] = clamp16(m - ns) << 16;
        }
        s.wlo = lo;
    }
    // TONE (14 Dec 2026, John: like Analog Lab's brightness): a tilt over the whole train's output about 1 kHz (50:
    // nothing done). Right, the highs up and the lows down (+3.5 / -6 dB at 100); left the other way.
    const i32 tl = held(more[MTilt], 0, 100) - 50;
    if (on && tl && !(quiet && s.tlo_l == 0 && s.tlo_r == 0)) {
        const i32 g = tl * 328;   // Q15: +-0.5 at the ends
        i32 ll = s.tlo_l, lr = s.tlo_r;
        for (u32 i = 0; i < frames; ++i) {
            const i32 l = left[i] >> 16, r = right[i] >> 16;
            ll += mulz((l << 2) - ll, TILT_C); lr += mulz((r << 2) - lr, TILT_C);   // (x4 keeps the product in 31 bits)
            const i32 hl = l - (ll >> 2), hr = r - (lr >> 2);   // the highs: what is above the lows
            left[i] = clamp16(l + mulz(hl - (ll >> 2), g)) << 16;
            right[i] = clamp16(r + mulz(hr - (lr >> 2), g)) << 16;
        }
        s.tlo_l = ll; s.tlo_r = lr;
    }
}

// The display thread, before the first block at a place: the whole memory cleared.
inline void reset(State& s) {
    u32* p = (u32*)&s;
    for (u32 i = 0; i < (u32)(sizeof(State) >> 2); ++i) p[i] = 0;
    s.dquiet = DL; s.rquiet = RL;
}

}  // namespace dfx
