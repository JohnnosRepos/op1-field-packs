// Host pictures of Anchor Arp's page (16 Dec 2026, for the light show): the pack's own frame function painting onto a
// stand-in for the unit's canvas (480 x 224, RGB565), after a chord held and a few beats of ticks. The base's helpers
// are stood in for here; nothing of the unit's. Built for WebAssembly (four-byte addresses, as the unit's):
//   clang --target=wasm32 -O1 -nostdlib -DOP1F_HOST -I<open-field>/module -Wl,--no-entry -Wl,--export-dynamic \
//     -o /tmp/aa_shot.wasm tests/page_shot.cpp && node tests/page_shot.js /tmp/aa_shot.wasm <folder>
#include "../anchorarp.cpp"
// (14:39) a stand-in for dragonfly duo's link, so the preview has names: sounds 2 and 3 ride it
static const char kDuoNames[8][16] = {"dark minimal", "night drive", "pro bass", "ratchet acid", "midnight disco", "trance arp", "berlin school", "twin layer"};
extern "C" DuoLink dragonfly_duo_link OP1F_NAMED("dragonfly_duo_link");
DuoLink dragonfly_duo_link = {(unsigned)sizeof(DuoLink), 1u, 8u, &kDuoNames[0][0], 6u, {0, 4, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 0, 0, 0, 0, 0}};
extern "C" {
void* memset(void* d, int c, unsigned long n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
unsigned long strlen(const char* s) { unsigned long n = 0; while (s[n]) ++n; return n; }
void* memcpy(void* d, const void* s, unsigned long n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
}
static int iabs(int v) { return v < 0 ? -v : v; }
static unsigned short g_px[224][480];
extern "C" {
const Op1fCard op1f_card_anchorarp = {};
const unsigned op1f_hold_1 = 1;
const char op1f_tape_capture_1 = 1;   // (version 17's shots) a base with the tape's place, so the foot line says what it would
int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
void op1f_log(int, const char*, int, const char*, ...) {}
int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
unsigned op1f_mask() { return 0; }
void op1f_unmask(unsigned) {}
int op1f_note_on(const Op1fCard*, unsigned, unsigned, unsigned) { return 0; }
int op1f_note_off(const Op1fCard*, unsigned, unsigned) { return 0; }
static unsigned g_rd[64]; static int g_rd_n = -1;   // (19 Dec 2026) a file to be read (v10's saves), -1: none
int op1f_read(const Op1fCard*, unsigned, const char*, void* to, unsigned cap) { if (g_rd_n < 0) return -1; unsigned n = (unsigned)g_rd_n < cap ? (unsigned)g_rd_n : cap; for (unsigned i = 0; i < n; ++i) ((unsigned char*)to)[i] = ((unsigned char*)g_rd)[i]; return (int)n; }
int op1f_write(const Op1fCard*, unsigned, const char*, const void*, unsigned n) { return (int)n; }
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
static void frame(unsigned ms) { fr.ms += ms; anchorarp_frame(&fr); }
static void ticks(unsigned n) {
    Op1fTick t = {}; t.bytes = sizeof t; t.tempo = 12000; t.clock = OP1F_CLOCK_OWN;
    for (unsigned i = 0; i < n; ++i) { anchorarp_tick(&t); ++t.count; if ((i & 7u) == 7u) frame(33); }
}
// stage 0: the light show after a chord held a beat and a half (nitecity); 1: acid, longer; 2: the lanes; 3: page 4
// with hold journey (the tape not playing: its foot line says so); 4, 5: the city, as 0 and 1; 6, 7: the blocks;
// (version 17) 8: page 4 with shift held (PACE); 9: a print done (the green message); 10..14: page 4 at each EVOLVE stage;
// (18) 15, 16: EVOLVE home, the journey playing bar 5 (lifted) and bar 8 (home)

extern "C" __attribute__((visibility("default"))) unsigned short* shot(int stage) {
    static bool started = false;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    if (!started) { frame(33); started = true; }
    simple_mode = stage >= 102 && stage != 103 ? 1u : 0u;
    guide_on = 0u; st.guide = 0;   // (11) the shots before the guide's: none   // (31) the shots before simple: advanced
    view = stage == 2 ? (u32)VIEW_LANES : stage >= 4 ? (u32)VIEW_CITY : (u32)VIEW_LIGHTS;
    const u32 idx = stage >= 17 && stage <= 26 ? (u32)stage - 17u : 0u;   // (19) 17..26: each page, then with shift; 27: extras trouble
    const bool p4 = stage == 3 || (stage >= 36 && stage <= 41) || stage == 47 || (stage >= 8 && stage < 17) || (stage >= 17 && stage <= 26 && idx / 2u == 4u);
    if (stage >= 8) view = (u32)VIEW_LIGHTS;
    page = p4 ? 4u : stage >= 17 && stage <= 26 ? idx / 2u : 0u;
    fr.shift = stage == 8 || (stage >= 17 && stage <= 26 && (idx & 1u)) ? 1u : 0u;
    { const u32 was = op1f_mask(); aa::preset_into(st.s, stage == 1 || stage == 5 || stage == 7 || (stage >= 191 && stage <= 194) ? 8u : 45u); st.s.v[aa::FHold] = p4 ? (u8)aa::HoldJourney : (u8)0;
      st.s.v[aa::FPlay] = stage == 9 || (stage >= 36 && stage <= 39) ? (u8)aa::PlayPrint : (u8)aa::PlayTape; st.s.v[aa::FJChord] = 1;
      st.s.v[aa::FJKey] = stage == 9 ? 8u : 9u;
      st.s.v[aa::FJAmount] = stage >= 15 ? (u8)20 : stage >= 10 ? aa::kStageAmount[stage - 10] : (u8)10; st.s.v[aa::FASound] = 0; st.lost_shown = 0;
      if (stage == 27) { st.s.v[aa::FASound] = 1; st.lost_shown = 3; }
      if (stage >= 191 && stage <= 194) { st.s.v[aa::FMorph] = 40; st.s.v[aa::FMute] = stage == 191 ? (aa::u8)aa::MuteMelody : stage == 193 ? (aa::u8)aa::MuteBass : (aa::u8)aa::MuteNone; st.s.v[aa::FASound] = 2; st.s.v[aa::FMSound] = 3; }   // (18 Dec) the lights view, acid at +10, melody muted
      set_live(st.s); solo = stage == 9 ? 2u : 0u; op1f_unmask(was); }
    static const unsigned notes[4] = {45, 52, 60, 64};
    for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_DOWN; k.key = (int)i + 1; k.note = notes[i]; k.velocity = 100; anchorarp_key(&k); }
    ticks(stage == 1 || stage == 5 || stage == 7 || (stage >= 191 && stage <= 194) ? 760 : 150);
    if (stage >= 191 && stage <= 194) view = stage == 191 ? (u32)VIEW_LIGHTS : stage == 192 ? (u32)VIEW_CITY : stage == 193 ? (u32)VIEW_FIREWORKS : (u32)VIEW_LANES;
    if (stage == 27) st.lost_shown = 3;
    if (stage >= 29 && stage <= 33) { page = 3u; fr.shift = 0u; turned[aa::slot_of(3u, 3u, false)] += 1u; }   // (23) VARY: ROLL turned a step right
    if (stage == 34) { page = 3u; turned[aa::slot_of(3u, 3u, false)] -= 1u; }   // back one
    help_on = stage == 35 ? 1u : 0u;   // (23) help, as opened
    if (stage == 28) { page = 2u; fr.shift = 1u; }
    if (stage == 40) { page = (unsigned)aa::kPageJourney; fr.shift = 1u; const u32 was = op1f_mask(); st.s.v[aa::FJRoll] = 37u; set_live(st.s); op1f_unmask(was); }   // (25) the chords rolled
    if (stage == 41) { page = (unsigned)aa::kPageJourney; fr.shift = 1u; }
    if (stage >= 59 && stage <= 98) {   // (29) SHAPE drawn, each of the 40 (MELODY's page)
        page = 2u; fr.shift = 1u; st.s.v[aa::FShape] = (aa::u8)(stage - 59); st.tip_on = 0; tips_off = 1u; help_on = 0;
    }
    if (stage == 109 || stage == 110) {   // (11) a chord held, stopped: its key offered (109); KEY clicked: taken (110)
        st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; page = (unsigned)aa::kPageJourney; fr.shift = 0u; tips_off = 1u; help_on = 0; st.held_sig = 0;
        st.s.v[aa::FJKey] = 0; st.s.v[aa::FJStyle] = 0; st.s.v[aa::FJMinor] = 0; st.key_offer = 0;
        frame(33); frame(33);
        if (stage == 110) { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = 54; in.mine = 1; anchorarp_input(&in); frame(33); frame(33); }
    }
    if (stage == 118 || stage == 119) {   // (11) DRUM: BASS (118) and MELODY (119, turned: its tip) on drum 1, shift
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; fr.shift = 0u; help_on = 0; st.tip_on = 0; tips_off = stage == 118 ? 1u : 0u;
        page = stage == 118 ? 1u : 2u;
        { const u32 was = op1f_mask(); st.s.v[aa::FASound] = 9; st.s.v[aa::FMSound] = 9; if (stage == 119) st.s.v[aa::FMDrum] = 0; set_live(st.s); op1f_unmask(was); }
        st.s.v[aa::FBassLow] = 0;
        for (int i = 0; i < 120; ++i) frame(33);
        if (stage == 119) { last_slot = aa::slot_of(2u, 2u, false); ++slot_turns; }
        frame(33); frame(33);
    }
    if (stage >= 129 && stage <= 132) {   // (11) magic in the picker: on (129) and off (130) with shift; magic off, its page (131); MAIN, magic on, HOLD grey (132)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = stage == 132 ? 0u : 1u; fr.shift = stage <= 130 ? 1u : 0u;
        page = stage == 132 ? 0u : (u32)aa::kPageJourney;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = 0; st.s.v[aa::FHoldKeys] = (aa::u8)aa::Latch;
          st.s.v[aa::FHold] = stage == 129 || stage == 132 ? (aa::u8)aa::HoldJourney : (aa::u8)aa::Latch; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
        if (stage == 132) { last_slot = aa::slot_of(0u, 1u, false); ++slot_turns; }
        frame(33); frame(33);
    }
    if (stage == 133 || stage == 134) {   // (11) magic page, shift, blue click (off): MAIN once shift goes (133); then ochre (on) from the picker on magic: magic page (134)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; page = (u32)aa::kPageJourney; fr.shift = 1u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FHoldKeys] = (aa::u8)aa::Latch; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 5; ++i) frame(33);
        magic_want = 0u; ++magic_clicks;
        for (int i = 0; i < 5; ++i) frame(33);
        fr.shift = 0u;
        for (int i = 0; i < 5; ++i) frame(33);
        if (stage == 134) { fr.shift = 1u; page = (u32)aa::kPageJourney; frame(33); frame(33); magic_want = 1u; ++magic_clicks; frame(33); frame(33); fr.shift = 0u; }
        for (int i = 0; i < 120; ++i) frame(33);
    }
    if (stage >= 139 && stage <= 141) {   // (11) the VARIATION mock-up: row 1 active, row 3 active, shift held
        { const u32 was = op1f_mask(); st.s.v[aa::FRatchet] = 5; st.s.v[aa::FAccent] = 6; st.s.v[aa::FWander] = 4; st.s.v[aa::FGroove] = 3; st.s.v[aa::FStack] = 1; set_live(st.s); op1f_unmask(was); }
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; st.s.v[aa::FMute] = 0;
        page = 3u; var_row = stage == 139 ? 0u : 2u; fr.shift = stage == 141 ? 1u : 0u;
        for (int i = 0; i < 120; ++i) frame(33);
    }
    if (stage == 142) {   // (11) VARIATION on vary, then a plain click of the white knob: feel
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; st.s.v[aa::FMute] = 0; page = 3u; var_row = 0u; fr.shift = 0u;
        for (int i = 0; i < 30; ++i) frame(33);
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)CLICK_FIRST + 2u; in.mine = 1; anchorarp_input(&in);
        for (int i = 0; i < 30; ++i) frame(33);
    }
    if (stage >= 143 && stage <= 146) {   // (11) the values redrawn: MAIN swung; BASS pattern; MELODY nudge row; VARIATION jump and climb
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u;
        page = stage == 143 ? 0u : stage == 144 ? 1u : stage == 145 ? 2u : 3u; var_row = 1u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = 0; st.s.v[aa::FHold] = 0; st.s.v[aa::FRate] = 19; st.s.v[aa::FAnchor] = 41; st.s.v[aa::FALen] = 6;
          st.s.v[aa::FMLen] = 9; st.s.v[aa::FDensity] = 12; st.s.v[aa::FASound] = 0; st.s.v[aa::FMSound] = 0; st.s.v[aa::FJType] = 5; st.s.v[aa::FClimb] = 2;
          st.s.v[aa::FRatchet] = 5; st.s.v[aa::FJump] = 3; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
    }
    if (stage == 147) {   // (11) MELODY, shift: NUDGE in words
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 1u; page = 2u;
        { const u32 was = op1f_mask(); st.s.v[aa::FShift] = 19; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 5; ++i) frame(33);
    }
    if (stage == 148 || stage == 149) {   // (11) a swung RATE: its swing (148), 1.5 s on its rate (149)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FRate] = stage == 148 ? 18 : 19; set_live(st.s); op1f_unmask(was); }
        ++knob_touches; frame(33);   // (V2.0) RATE turned
        if (stage == 149) { { const u32 was = op1f_mask(); st.s.v[aa::FRate] = 19; set_live(st.s); op1f_unmask(was); } for (int i = 0; i < 50; ++i) frame(33); }
        else { { const u32 was = op1f_mask(); st.s.v[aa::FRate] = 19; set_live(st.s); op1f_unmask(was); } for (int i = 0; i < 6; ++i) frame(33); }
    }
    if (stage >= 150 && stage <= 155) {   // (V2.0, John) two-part values: first part just after a turn (even), 1.5 s on its second (odd)
        // 150..153: VARIATION's vary and feel rows (one part each now); 154, 155: MAIN, magic on, HOLD
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u;
        page = stage >= 154 ? 0u : 3u; var_row = stage >= 152 ? 2u : 0u;
        { const u32 was = op1f_mask();
          st.s.v[aa::FRatchet] = 5; st.s.v[aa::FRType] = 1; st.s.v[aa::FJump] = 5; st.s.v[aa::FJType] = 0;
          st.s.v[aa::FAccent] = 8; st.s.v[aa::FAType] = 0; st.s.v[aa::FWander] = 4; st.s.v[aa::FWRange] = 1; st.s.v[aa::FGroove] = 6; st.s.v[aa::FGLong] = 1;
          if (stage >= 154) { st.s.v[aa::FHoldKeys] = (aa::u8)aa::Latch; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; }
          set_live(st.s); op1f_unmask(was); }
        ++knob_touches;
        for (int i = 0; i < ((stage & 1) ? 50 : 6); ++i) frame(33);
    }
    if (stage == 156 || stage == 157) {   // (V2.0) names: MAIN on basildon, changed (156); AUTOMAGIC on neo soul, changed (157)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = stage == 156 ? 0u : (u32)aa::kPageJourney;
        { const u32 was = op1f_mask(); aa::preset_into(st.s, 37); st.s.v[aa::FRate] = 5;
          if (stage == 157) { st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJStyle] = 8; }
          set_live(st.s); op1f_unmask(was); }
        ++knob_touches;
        for (int i = 0; i < 6; ++i) frame(33);
    }
    if (stage == 158 || stage == 159) {   // (V2.0) METER: VARIATION's feel more row, 3/4 (158); the feel row, METER small beside LONGEST (159)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 3u; var_row = stage == 158 ? 3u : 2u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMeter] = 1; set_live(st.s); op1f_unmask(was); }
        ++knob_touches;
        for (int i = 0; i < 6; ++i) frame(33);
    }
    if (stage == 160 || stage == 161) {   // (V2.0) MAIN: TIME SIG in the foot, 3/4 with a chord held (160); 4/4 (161)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); aa::preset_into(st.s, 45); st.s.v[aa::FMeter] = stage == 160 ? 1 : 0; st.s.v[aa::FSteps] = stage == 160 ? 8 : 12; set_live(st.s); op1f_unmask(was); }
        ++knob_touches;
        for (int i = 0; i < 6; ++i) frame(33);
    }
    if (stage == 162 || stage == 163) {   // (V2.0) MAIN: TIME SIG's picker open, turned to 3/4 (162), then 7/8 (163)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); aa::preset_into(st.s, 45); st.s.v[aa::FMeter] = 0; set_live(st.s); op1f_unmask(was); }
        frame(33);
        sig_open = 1u; sig_turns -= 1u; frame(33);
        if (stage == 163) { sig_turns += 4u; frame(33); }
        frame(33);
    }
    if (stage == 164 || stage == 165) {   // (V2.0) the magic page: TIMING's picker open, turned to push (164); closed, the cell (165)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = (u32)aa::kPageJourney;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJChange] = 0; st.s.v[aa::FMute] = 0; set_live(st.s); op1f_unmask(was); }
        frame(33);
        sig_open = PICK_TIMING; sig_turns += 1u; frame(33); frame(33);
        if (stage == 165) { sig_open = 0u; frame(33); frame(33); }
    }
    if (stage >= 166 && stage <= 168) {   // (V2.0) TIMING's picker on bar, push, split: what each does
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = (u32)aa::kPageJourney;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJChange] = (aa::u8)(stage - 166); set_live(st.s); op1f_unmask(was); }
        sig_open = PICK_TIMING; frame(33); frame(33);
    }
    if (stage >= 169 && stage <= 171) {   // (V2.0) VARIATION's vary more row: BASS VEL fixed 80 (169); feel more: MELODY VEL -20 (170); MAIN, shift: RESET on chord (171)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u;
        fr.shift = stage == 171 ? 1u : 0u; page = stage == 171 ? 0u : 3u; var_row = stage == 169 ? 1u : 3u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FAVel] = 13; st.s.v[aa::FMVel] = 3; st.s.v[aa::FRestart] = 4; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 5; ++i) frame(33);
    }
    if (stage >= 172 && stage <= 174) {   // (V2.0) RATCHET TYPE mixed and melody-only, JUMP WAY melody-only (VARIATION's vary more row)
        static const aa::u8 kR[3] = {7, 17, 9}, kJ[3] = {13, 15, 17};
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = 3u; var_row = 1u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FRatchet] = 6; st.s.v[aa::FJump] = 6; st.s.v[aa::FRType] = kR[stage - 172]; st.s.v[aa::FJType] = kJ[stage - 172]; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 5; ++i) frame(33);
    }
    if (stage == 175 || stage == 176) {   // (V2.0) PRESET's click: RANDOM, its tip (175), then random* (176)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 0u; sig_open = 0u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; set_live(st.s); op1f_unmask(was); }
        random_clicks = random_clicks + 1u;
        engine.running = 0; st.running = 0;
        for (int i = 0; i < 3; ++i) frame(33);
        if (stage == 176) { st.tip_on = 0; tips_off = 1u; frame(33); }
    }
    if (stage >= 177 && stage <= 179) {   // (V2.0) MAIN, shift: MORPH at calm (177), 0 (178) and wild (179)
        simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 1u; page = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FMorph] = stage == 177 ? 4 : stage == 178 ? 20 : 36; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if ((stage >= 180 && stage <= 183) || stage == 186 || stage == 187) {   // (V2.0) the MORPH view, simple mode: 0, calm -8, wild +8, wild +10, wild +3, calm -3
        simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FMorph] = stage == 180 ? 20 : stage == 181 ? 4 : stage == 182 ? 36 : stage == 186 ? 26 : stage == 187 ? 14 : 40; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 196 || stage == 197) {   // (13, 18 Dec) MAIN with shift: the MUTE knob (196: none; 197: melody muted, its caption)
        page = 0u; fr.shift = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = stage == 197 ? (aa::u8)aa::MuteMelody : (aa::u8)aa::MuteNone; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage >= 230 && stage <= 233) {   // (18 Dec) the save box: 230 empty slot 1; 231 slot 2 in use; 232 slot 4 empty, all else used; 233 the caption of a user slot on
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u; view = (u32)VIEW_LIGHTS;
        user_file[2] = stage == 230 ? 0u : stage == 232 ? 7u : 3u;
        st.save_at = stage == 231 ? 1u : stage == 232 ? 3u : 0u;
        sig_open = stage == 233 ? 0u : (u32)PICK_SAVE;
        st.user = stage == 233 ? 2u : 0u;
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 239) { simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = (u32)aa::kPageJourney; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (u8)aa::HoldJourney; set_live(st.s); op1f_unmask(was); } for (int i = 0; i < 4; ++i) frame(33); }
    if (stage == 243) { simple_mode = 0u; help_on = 0; tips_off = 0u; sig_open = 0u; fr.shift = 0u; page = 3u; var_row = 2u; { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); op1f_unmask(was); } frame(33); frame(33); { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)CLICK_FIRST + 1u; in.mine = 1; anchorarp_input(&in); } for (int i = 0; i < 4; ++i) frame(33); }
    if (stage == 244) { simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = (u32)aa::kPageMorph; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (u8)aa::HoldJourney; st.s.v[aa::FJChange] = 1; set_live(st.s); op1f_unmask(was); } for (int i = 0; i < 4; ++i) frame(33); }
    if (stage == 245 || stage == 246 || stage == 247) { simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; page = (u32)aa::kPageJourney; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FHold] = stage == 247 ? (u8)aa::HoldJourney : (u8)aa::Latch; st.s.v[aa::FQuant] = 1; st.s.v[aa::FJChange] = 1; set_live(st.s); op1f_unmask(was); } fr.shift = stage == 245 ? 1u : 0u; timing_hover = stage == 245 ? 1u : 0u; if (stage != 245) sig_open = (u32)PICK_TIMING; for (int i = 0; i < 4; ++i) frame(33); }
    if (stage >= 248 && stage <= 250) { simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; page = 0u; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FChordHit] = (u8)((stage - 248u) * 10u); st.s.v[aa::FMute] = 0; set_live(st.s); op1f_unmask(was); } fr.shift = 1u; for (int i = 0; i < 4; ++i) frame(33); }
    if (stage >= 251 && stage <= 253) { simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; page = 0u; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = stage == 252 ? 7 : 5; st.s.v[aa::FMVel] = stage == 252 ? 3 : 5; st.s.v[aa::FMute] = stage == 252 ? (u8)aa::MuteMelody : 0; set_live(st.s); op1f_unmask(was); } fr.shift = stage == 251 ? 1u : 0u; timing_hover = stage == 251 ? 1u : 0u; if (stage != 251) sig_open = (u32)PICK_MIXER; for (int i = 0; i < 4; ++i) frame(33); }
    if (stage >= 254 && stage <= 258) { simple_mode = stage == 258 ? 1u : 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FChordHit] = 10; st.s.v[aa::FMute] = 0; set_live(st.s); op1f_unmask(was); } page = stage == 255 ? (u32)PAGE_VAR : 0u; var_row = 1u; fr.shift = stage == 254 || stage == 256 || stage == 257 || stage == 258 ? 1u : 0u; timing_hover = stage == 254 ? 3u : stage == 257 ? 3u : stage == 258 ? 1u : 0u; for (int i = 0; i < 4; ++i) frame(33); }
    if (stage == 240) { simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u; view = (u32)VIEW_LIGHTS; sig_open = (u32)PICK_SIG; for (int i = 0; i < 4; ++i) frame(33); }
    if (stage == 238) { simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = (u32)aa::kPageJourney; view = (u32)VIEW_LIGHTS; { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (u8)aa::Latch; set_live(st.s); op1f_unmask(was); } for (int i = 0; i < 3; ++i) frame(33); fr.shift = 1u; for (int i = 0; i < 3; ++i) frame(33); page = (u32)aa::kPageMorph; for (int i = 0; i < 3; ++i) frame(33); }
    if (stage == 236 || stage == 237) {   // (18 Dec) QUANTISE's knob: the MORPH page, shift held (236: latch, 237: hold off, dim)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = (u32)aa::kPageMorph; view = (u32)VIEW_LIGHTS;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = stage == 236 ? (u8)aa::Latch : (u8)0; st.s.v[aa::FQuant] = 1; set_live(st.s); op1f_unmask(was); }
                for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 234 || stage == 235) {   // (18 Dec) the magic page, shift held: the toggle cell, magic on (234) or off (235)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 1u; page = (u32)aa::kPageJourney; view = (u32)VIEW_LIGHTS;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = stage == 234 ? (u8)aa::HoldJourney : (u8)0; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 199 || stage == 200) {   // (18 Dec) the fireworks view: bass notes (C2 to C3) and melody notes (C5 to C6) a moment apart; 200: a little later
        view = (u32)VIEW_FIREWORKS; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 0u;
        for (int i = 0; i < 3; ++i) frame(33);
        const unsigned ps[8] = {36, 43, 55, 72, 79, 84, 60, 48}, fl[8] = {0, 16, 0, 2, 6, 2, 18, 0};
        for (unsigned i = 0; i < 8; ++i) { fire_hit(ps[i], fl[i]); for (int k = 0; k < 8; ++k) frame(33); }
        for (int i = 0; i < (stage == 200 ? 22 : 14); ++i) frame(33);
    }
    if (stage == 198) {   // (14:36) the MORPH view with shift held: the strip gives the foot to shift's cells
        view = (u32)VIEW_MORPH; page = 0u; fr.shift = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u;
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 188 || stage == 189) {   // (V2.0, 18 Dec) the MORPH view at +3 as a note flashes the bands: the bass (188), the bass and melody together (189)
        simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FMorph] = 26; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
        morph_hit(45, 0); mflash.bass = 230; if (stage == 189) { morph_hit(64, 1); mflash.mel = 255; }
        st.morph_at = st.t + 300000u;   // no turn's flash
        frame(1);
    }
    if (stage == 184 || stage == 185) {   // (V2.0) MAIN with MORPH on the red knob: wild +6 (184), calm -5 (185)
        simple_mode = 1u; help_on = 0; st.tip_on = 0; tips_off = 1u; sig_open = 0u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; st.s.v[aa::FMorph] = stage == 184 ? 32 : 10; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 3; ++i) frame(33);
    }
    if (stage == 190) {   // (V2.0) wiring check: MORPH turned right down to -10 at MAIN's orange knob: what the engine's copy holds, as a colour (red: density x12, green: morph x12)
        simple_mode = 1u; page = 0u; fr.shift = 0u;
        { const u32 was = op1f_mask(); aa::preset_into(st.s, 45u); st.s.v[aa::FMorph] = 20; set_live(st.s); op1f_unmask(was); }
        frame(33);
        turned[3] = turned[3] + 10u; frame(33);
        const unsigned col = ((live.v[aa::FDensity] * 12u) << 11) | ((live.v[aa::FMorph] * 12u) << 5);
        for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) g_px[y][x] = (unsigned short)col;
        return &g_px[0][0];
    }
    if (stage == 137) {   // (11) magic page, SOLO melody: timing moves left of "bass muted"
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; page = (u32)aa::kPageJourney; fr.shift = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = (aa::u8)aa::MuteBass; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
    }
    if (stage == 138) {   // (11) the same, a second on: TIMING's turn
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; page = (u32)aa::kPageJourney; fr.shift = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = (aa::u8)aa::MuteBass; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 50; ++i) frame(33);
    }
    if (stage == 135 || stage == 136) {   // (11) magic on, its page: TIMING beside the tab (135), shift adds the click (136)
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; page = (u32)aa::kPageJourney; fr.shift = stage == 136 ? 1u : 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = 0; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
    }
    if (stage == 128) {   // (11) MELODY page, SOLO melody: "bass muted" beside the tab, in magic with its chords
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u; fr.shift = 0u; page = 2u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = (aa::u8)aa::MuteBass; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJBars] = 6; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 60; ++i) frame(33);
    }
    if (stage == 127) {   // (11) BASS, SOLO melody: LENGTH turned, its tip says why
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 0u; fr.shift = 0u; page = 1u;
        { const u32 was = op1f_mask(); st.s.v[aa::FMute] = (aa::u8)aa::MuteBass; st.s.v[aa::FASound] = 0; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
        last_slot = aa::slot_of(1u, 1u, false); ++slot_turns;
        frame(33); frame(33);
    }
    if (stage == 125 || stage == 126) {   // (11) grey: VARY shift, ratchet 0% (125); FEEL shift, wander and groove 0, REACH turned (126)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = stage == 125 ? 1u : 0u; fr.shift = 1u; page = stage == 125 ? 3u : (u32)aa::kPageFeel;
        { const u32 was = op1f_mask(); st.s.v[aa::FRatchet] = 0; st.s.v[aa::FJump] = 4; st.s.v[aa::FWander] = 0; st.s.v[aa::FGroove] = 0; st.s.v[aa::FAccent] = 8; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
        if (stage == 126) { last_slot = aa::slot_of((u32)aa::kPageFeel, 1u, true); ++slot_turns; }
        frame(33); frame(33);
    }
    if (stage == 124) {   // (11) MAIN: HOLD on latch, its tip
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 0u; fr.shift = 0u; page = 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::Latch; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
        last_slot = aa::slot_of(0u, 1u, false); ++slot_turns;
        frame(33); frame(33);
    }
    if (stage == 123) {   // (11) VARY, shift: CLIMB turned, its tip
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = 0u; fr.shift = 1u; page = 3u;
        { const u32 was = op1f_mask(); st.s.v[aa::FClimb] = 2; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 120; ++i) frame(33);
        last_slot = aa::slot_of(3u, 2u, true); ++slot_turns;
        frame(33); frame(33);
    }
    if (stage >= 120 && stage <= 122) {   // (11) FEEL: its knobs (120), shift and the picker (121), WANDER's tip (122)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40);
        simple_mode = 0u; help_on = 0; st.tip_on = 0; tips_off = stage == 122 ? 0u : 1u; fr.shift = stage == 121 ? 1u : 0u;
        { const u32 was = op1f_mask(); st.s.v[aa::FASound] = 0; st.s.v[aa::FMSound] = 0; st.s.v[aa::FAccent] = 8; st.s.v[aa::FWander] = 6; st.s.v[aa::FGroove] = 4; st.s.v[aa::FStack] = 1; set_live(st.s); op1f_unmask(was); }
        page = (u32)aa::kPageFeel;
        for (int i = 0; i < 120; ++i) frame(33);
        if (stage == 122) { last_slot = aa::slot_of((u32)aa::kPageFeel, 1u, false); ++slot_turns; }
        frame(33); frame(33);
    }
    if (stage >= 113 && stage <= 117) {   // (11) the guide's five boxes (simple mode, MAIN)
        if (stage == 113) { for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); } ticks(200); }
        page = 0u; fr.shift = 0u; help_on = 0; st.tip_on = 0; tips_off = 1u;
        st.guide = (u32)stage - 112u; guide_on = stage < 117 ? 1u : 0u; st.guide_at = fr.ms; st.guide_preset = st.s.v[aa::FPreset];
        frame(33);
    }
    if (stage == 111 || stage == 112) {   // (11) BASS, shift: BASS NOTE (111 lowest, the header; 112 turned: its tip)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33);
        simple_mode = 0u; page = 1u; fr.shift = 1u; tips_off = stage == 111 ? 1u : 0u; help_on = 0; st.tip_on = 0;
        { const u32 was = op1f_mask(); st.s.v[aa::FBassLow] = 1; set_live(st.s); op1f_unmask(was); }
        if (stage == 112) { last_slot = aa::slot_of(1u, 0u, true); ++slot_turns; }
        frame(33); frame(33);
    }
    if (stage == 108) {   // (11) KEY turned on AUTOMAGIC, stopped: its tip
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33);
        st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; page = (unsigned)aa::kPageJourney; fr.shift = 0u; tips_off = 0u; help_on = 0;
        last_slot = aa::slot_of(page, 0u, false); ++slot_turns; frame(33); frame(33);
    }
    if (stage >= 105 && stage <= 107) {   // (11) AUTOMAGIC: 105 playing bar 3, Am held; 106 the same, keys up; 107 stopped, 2 bars
        tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = (unsigned)aa::kPageJourney;
        if (stage != 105) { for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); } }
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJMinor] = 1; st.s.v[aa::FJBars] = stage == 107 ? 2 : 6; set_live(st.s); op1f_unmask(was); }
        ticks(20);
        journey_state = stage == 107 ? 0u : 1u; journey_bar_now = 2u;
        frame(33);
    }
    if (stage >= 102 && stage <= 104) {   // (31) MAIN, shift: simple / advanced at the foot; 104: simple's picker on AUTOMAGIC
        tips_off = 0u; help_on = 0; st.tip_on = 0; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney;
        page = stage == 104 ? (unsigned)aa::kPageJourney : 0u; fr.shift = 1u; frame(33); frame(33);
    }
    if (stage == 101) {   // (31) KEY clicked on AUTOMAGIC: minor
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
        st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; page = (unsigned)aa::kPageJourney; fr.shift = 0u; tips_off = 0u; help_on = 0;
        st.s.v[aa::FJKey] = 9; st.s.v[aa::FJMinor] = 0; frame(33);
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = 54; in.mine = 1; anchorarp_input(&in);
        frame(33); frame(33);
    }
    if (stage == 100) {   // (30) AUTOMAGIC, the tape stopped, the chord held: the key set from it
        st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; page = (unsigned)aa::kPageJourney; fr.shift = 0u; tips_off = 0u; help_on = 0; st.held_sig = 0; st.s.v[aa::FJKey] = 0; st.s.v[aa::FJStyle] = 0; st.s.v[aa::FJMinor] = 0;
        frame(33); frame(33);
    }
    if (stage == 99) {   // (29) tips missed while it played: the reminder once it stops
        page = 0u; fr.shift = 0u; tips_off = 0u; help_on = 0; st.tip_on = 0; st.tip_reminded = 0; st.tip_missed = 0;
        frame(33);
        last_slot = aa::slot_of(0u, 3u, false); ++slot_turns; frame(33);
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
    }
    if (stage == 57) {   // (28) JOURNEY's shift row: CLICK: CHANGE, set to push
        page = (unsigned)aa::kPageJourney; fr.shift = 1u; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; st.s.v[aa::FJChange] = (aa::u8)aa::JChangePush; st.tip_on = 0; tips_off = 1u;
    }
    if (stage == 58) {   // (28) CHANGE clicked: its tip over the picker
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
        page = (unsigned)aa::kPageJourney; fr.shift = 1u; st.s.v[aa::FHold] = (aa::u8)aa::HoldJourney; tips_off = 0u;
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN_SHIFT; in.key = 57; in.mine = 1; in.shift = 1; anchorarp_input(&in);
    }
    if (stage >= 51 && stage <= 56) {   // (25) RATCHET TYPE drawn, each of the six (VARY's shift row)
        page = 3u; fr.shift = 1u; st.s.v[aa::FRType] = (aa::u8)(stage - 51); st.tip_on = 0; tips_off = 1u;
    }
    if (stage == 50) {   // (25) a shift row's knob turned, shift held: the tip over the picker (VARY shift 1, ratchet type)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
        page = 3u; fr.shift = 1u;
        last_slot = aa::slot_of(page, 0, true); ++slot_turns;
    }
    if (stage == 48 || stage == 49) {   // (25) shift + help: tips off, then on
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33); page = 0u; fr.shift = 0u;
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN_SHIFT; in.key = 57; in.mine = 1; in.shift = 1; anchorarp_input(&in);
        if (stage == 49) fr.shift = 1u;   // shift still held: the picker on MAIN says the tips' state
    }
    if (stage >= 44 && stage <= 47) {   // (25) more tips: RATE, HOLD, STUTTER (VARY shift 1), PROGRESSION (JOURNEY shift 2)
        static const unsigned pg[4] = {0, 0, 3, 4}, kn[4] = {3, 1, 0, 1}, sh[4] = {0, 0, 1, 1};
        const unsigned t = (unsigned)stage - 44u;
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
        page = pg[t]; fr.shift = 0u;
        last_slot = aa::slot_of(page, kn[t], sh[t] != 0u); ++slot_turns;
    }
    if (stage == 42 || stage == 43) {   // (25) the arp standing, a knob turned: its tip (MOVE knob 1; VARY's ROLL)
        for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
        ticks(40); frame(33); frame(33);
        page = stage == 42 ? 2u : 3u; fr.shift = 0u;
        turned[aa::slot_of(page, stage == 42 ? 0u : 3u, false)] += 1u;
        last_slot = aa::slot_of(page, stage == 42 ? 0u : 3u, false); ++slot_turns;
    }   // (25) shift on JOURNEY: the picker, its words   // (21) shift held on MOVE: the picker over the scene
    if (stage == 9) solo = 2u;   // printed (the stopped host tape would end it at the next tick)
    if (stage == 15 || stage == 16) { journey_state = 1u; journey_bar_now = stage == 15 ? 4u : 7u; }   // (18) playing: bar 5 lifted, bar 8 home
    frame(33);
    if (stage == 36 || stage == 37) { fr.ms = stage == 36 ? 1500u - 33u : 1000u - 33u; frame(33); }   // (23) the record key's dot on, then off
    if (stage == 38 || stage == 39) {   // (23) over the tape's screen: printing bar 3, then printed
        solo = stage == 38 ? 1u : 2u; journey_state = 1u; journey_bar_now = 2u;
        for (int y = 0; y < 224; ++y) for (int x = 0; x < 480; ++x) g_px[y][x] = (unsigned short)(((y / 28) & 1) ? 0x2104 : 0x18c3);
        fr.page = 0; fr.mode = 2; fr.ms = 1500u - 33u; frame(33); fr.page = &op1f_card_anchorarp; fr.mode = 0; solo = 0;
    }
    return &g_px[0][0];
}
// The page a tenth of a second on (24 pulses at 120 bpm, three frames), for a film of it.
extern "C" __attribute__((visibility("default"))) unsigned short* step() { ticks(24); frame(33); return &g_px[0][0]; }
// (version 23) RESTART: 13 steps of 1/16 against the bar. Answers the step playing just after bar 2's line, the keys held
// from the start: 0 with restart every bar, else where the 13 steps have got to.
extern "C" __attribute__((visibility("default"))) unsigned restart_check(unsigned every) {
    { const u32 was = op1f_mask(); aa::preset_into(st.s, 0); st.s.v[aa::FHold] = 0; st.s.v[aa::FRate] = 7; st.s.v[aa::FSteps] = 9;
      st.s.v[aa::FRestart] = (u8)every; set_live(st.s); op1f_unmask(was); }
    frame(33);
    for (unsigned i = 0; i < 4; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_UP; k.key = (int)i + 1; anchorarp_key(&k); }
    ticks(400);
    static const unsigned notes[3] = {48, 52, 55};
    for (unsigned i = 0; i < 3; ++i) { Op1fKey k = {}; k.bytes = sizeof k; k.what = OP1F_DOWN; k.key = (int)i + 1; k.note = notes[i]; k.velocity = 100; anchorarp_key(&k); }
    ticks(384 + 30);
    return engine.pos | (aa::steps_of(live) << 8);
}

// (18 Dec) the width, in pixels, of a preset's name and its "*" in the header's font: they must stay within 100
extern "C" __attribute__((visibility("default"))) unsigned name_width(unsigned i) {
    char t[40]; unsigned n = 0;
    for (const char* c = aa::kPresetCap[i < (unsigned)aa::kPresets ? i : 0u]; *c && n < 36u; ++c) t[n++] = *c;
    t[n++] = '*'; t[n] = 0;
    return (unsigned)gfx::width(aa::kInter24, t);
}

// (18 Dec) the user slots: save, change, turn away and back, and the slot comes back. Returns a bit for each check that failed (0: all good).
extern "C" __attribute__((visibility("default"))) int probe_user() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    user_file[2] = 0; st.user = 0;
    st.s.v[aa::FDensity] = 7; st.seed = 0x1111u;
    st.save_at = 1u; ++save_confirms;
    frame(33);
    if (st.user != 2u) bad |= 1u;
    if (!(user_file[2] & 2u)) bad |= 2u;
    st.s.v[aa::FDensity] = 2; st.seed = 0x2222u;
    preset_turn(-1);                                  // user 1: empty, the sound stays
    if (st.user != 1u || st.s.v[aa::FDensity] != 2) bad |= 128u;
    preset_turn(-1);                                  // off the slots: the last preset
    if (st.user != 0u) bad |= 4u;
    preset_turn(1);                                   // user 1: empty, the sound stays
    if (st.user != 1u) bad |= 8u;
    preset_turn(1);                                   // user 2: recalled
    if (st.user != 2u || st.s.v[aa::FDensity] != 7 || st.seed != 0x1111u) bad |= 16u;
    preset_turn(5);                                   // past the end: stays on user 4
    if (st.user != 4u) bad |= 32u;
    preset_turn(-2);
    if (st.user != 2u) bad |= 64u;
    return (int)bad;
}

// (18 Dec) RANDOM resets the knobs it does not roll: MORPH off its place, RATE off init's, then a click. Bit for each failed check.
extern "C" __attribute__((visibility("default"))) int probe_random() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    st.s.v[aa::FMorph] = (aa::u8)(aa::kMorphMid + 10); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FRate] = 2;
    const aa::u8 preset = st.s.v[aa::FPreset];
    ++random_clicks; frame(33);
    if (st.s.v[aa::FMorph] != (aa::u8)aa::kMorphMid) bad |= 1u;
    if (st.s.v[aa::FHold] != (aa::u8)aa::Latch) bad |= 2u;
    if (st.s.v[aa::FPreset] != preset) bad |= 4u;
    if (!st.random_on) bad |= 8u;
    return (int)bad;
}

// (18 Dec) QUANTISE: on latch with a chord playing, a key waits for the next step: the chord is as it was until the step starts, then
// the change lands. A chord of three keys is in whole at its first step. Bit for each failed check.
static Op1fTick qt;
static void qtick(unsigned n) { qt.bytes = sizeof qt; qt.tempo = 12000; qt.clock = OP1F_CLOCK_OWN; for (unsigned i = 0; i < n; ++i) { anchorarp_tick(&qt); ++qt.count; } }
static void qkey(int key, unsigned note, bool down) { Op1fKey k = {}; k.bytes = sizeof k; k.what = down ? OP1F_DOWN : OP1F_UP; k.key = key; k.note = note; k.velocity = 100; k.from = OP1F_FROM_KEYS; anchorarp_key(&k); }
extern "C" __attribute__((visibility("default"))) int probe_quant() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FRestart] = 0; st.s.v[aa::FQuant] = 0; set_live(st.s); op1f_unmask(was); }
    qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
    qtick(40);
    qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
    qtick(3);
    if (engine.chord_n != 3u || engine.chord[0] != 60) bad |= 1u;
    // a new chord F A C, three keys, a few pulses into a step
    while (engine.sub < 5u) qtick(1);
    qkey(4, 65, true); qkey(5, 69, true); qkey(6, 72, true);
    if (qn != 3u) bad |= 2u;
    if (engine.chord_n != 3u || engine.chord[0] != 60) bad |= 4u;   // not yet
    u32 waited = 0;
    while (qn && waited < 200u) { qtick(1); ++waited; }
    if (qn) bad |= 8u;
    if (waited > (u32)engine.len + 2u) bad |= 16u;                  // within the step
    if (engine.chord_n != 3u || engine.chord[0] != 65 || engine.chord[1] != 69 || engine.chord[2] != 72) bad |= 32u;   // whole, first step
    if (engine.wait) bad |= 64u;
    qkey(4, 65, false); qkey(5, 69, false); qkey(6, 72, false);
    qtick(4);
    // one key alone, mid-step: still the latched chord's transpose (G B D), taken at the step
    while (engine.sub < 5u) qtick(1);
    qkey(7, 67, true); qkey(7, 67, false);
    if (qn != 2u || engine.chord[0] != 65) bad |= 128u;
    waited = 0; while (qn && waited < 200u) { qtick(1); ++waited; }
    qtick(20);
    if (engine.chord_n != 3u || engine.chord[0] != 67 || engine.chord[1] != 71 || engine.chord[2] != 74) bad |= 256u;
    return (int)bad;
}

// QUANTISE beat, bar, off: the keys wait for the beat or bar line (at a step start), and off takes them at once.
extern "C" __attribute__((visibility("default"))) int probe_quant2() {
    unsigned bad = 0;
    for (unsigned mode = 1; mode <= 3; ++mode) {
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FQuant] = (aa::u8)mode; set_live(st.s); op1f_unmask(was); }
        qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
        qtick(40);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qtick(3);
        while (engine.sub < 5u) qtick(1);
        qkey(4, 65, true); qkey(5, 69, true); qkey(6, 72, true);
        u32 waited = 0;
        if (mode == 3u) { if (qn) bad |= 1u << mode; if (engine.chord[0] != 65 && engine.chord[0] != 60) bad |= 1u << mode; }
        else {
            if (qn != 3u) bad |= 1u << mode;
            while (qn && waited < 1000u) { qtick(1); ++waited; }
            const u32 limit = mode == 1u ? 96u + 40u : 384u + 40u;
            if (qn || waited > limit) bad |= 1u << (mode + 4u);
            if (mode == 2u && waited < 20u) { /* a bar can land soon after a press only by luck of the phase */ }
        }
        qtick(20);
        if (engine.chord_n != 3u || engine.chord[0] != 65) bad |= 1u << (mode + 8u);
        qkey(4, 65, false); qkey(5, 69, false); qkey(6, 72, false);
        qtick(10);
        // back to 60 for the next mode: a fresh chord (stop first)
        { const u32 was = op1f_mask(); aa::stop(engine); op1f_unmask(was); }
        qtick(2);
    }
    return (int)bad;
}

// VARIATION's columns: a plain T key (no shift) is taken and picks its column; elsewhere a plain T key is left to the unit.
extern "C" __attribute__((visibility("default"))) int probe_tkeys() {
    unsigned bad = 0;
    simple_mode = 0u; sig_open = 0u; fr.shift = 0u; help_on = 0u;
    page = 3u; var_row = 0u;
    for (unsigned k = 0; k < 4u; ++k) {
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)KEY_T1 + k; in.mine = 1;
        if (!anchorarp_input(&in)) bad |= 1u << k;
        frame(33);
        if (var_row != k) bad |= 16u << k;
        Op1fInput up = in; up.what = OP1F_UP;
        if (!anchorarp_input(&up)) bad |= 256u << k;
    }
    page = 1u;
    { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)KEY_T1; in.mine = 1; if (anchorarp_input(&in)) bad |= 4096u; }
    page = 3u;
    return (int)bad;
}

// VARIATION: a knob's click asks for its tip (the column's knob), a T key only picks the column, a turn shows no tip.
extern "C" __attribute__((visibility("default"))) int probe_tips() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 0u; sig_open = 0u; fr.shift = 0u; help_on = 0u; tips_off = 0u; page = 3u; var_row = 2u; st.tip_on = 0;
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); op1f_unmask(was); }
    frame(33); frame(33);
    { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)CLICK_FIRST + 1u; in.mine = 1; if (!anchorarp_input(&in)) bad |= 1u; }
    frame(33); frame(33);
    if (!st.tip_on || st.tip_slot != aa::slot_of((u32)aa::kPageFeel, 1u, false)) bad |= 2u;   // feel second knob
    if (!st.tip_on) bad |= 32u;   // feel's second knob: WANDER
    if (var_row != 2u) bad |= 4u;
    { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)CLICK_FIRST + 3u; in.mine = 1; anchorarp_input(&in); }   // another click: gone
    frame(33);
    if (st.tip_on) bad |= 64u;
    st.tip_on = 0;
    { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)KEY_T1; in.mine = 1; anchorarp_input(&in); }
    frame(33);
    if (st.tip_on || var_row != 0u) bad |= 8u;
    { Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_TURN; in.key = 1u; in.turn = 1 << 10; in.mine = 1; anchorarp_input(&in); }
    frame(33);
    if (st.tip_on) bad |= 16u;
    return (int)bad;
}

// Every tip goes at once on a knob's click (each of the four, on MAIN too), and a click that follows acts.
extern "C" __attribute__((visibility("default"))) int probe_tipaway() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    simple_mode = 0u; sig_open = 0u; fr.shift = 0u; help_on = 0u; tips_off = 0u; page = 0u;
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); op1f_unmask(was); }
    for (int i = 0; i < 3; ++i) frame(33);
    for (unsigned k = 0; k < 4u; ++k) {
        st.tip_on = 1; st.tip_slot = 2u; st.tip_at = fr.ms; st.tip_keys = key_downs;
        frame(33);
        if (!st.tip_on) bad |= 1u << k;   // (it must be showing to start)
        Op1fInput in = {}; in.bytes = sizeof in; in.what = OP1F_DOWN; in.key = (unsigned)CLICK_FIRST + k; in.mine = 1; anchorarp_input(&in);
        frame(33);
        if (st.tip_on) bad |= 16u << k;
    }
    return (int)bad;
}

// The page picker's last tab, TIMING: red past the last page stands on it, the orange click (shift held) opens its box, blue turns
// QUANTISE (latch) in it, shift may go, a click closes it; back with red returns to the last page; simple mode has the tab too (MIXER).
static int dbg[2];
static void pin(unsigned what, unsigned key, int turn, unsigned shift) { Op1fInput in = {}; in.bytes = sizeof in; in.what = what; in.key = key; in.turn = turn; in.shift = shift; in.mine = 1; anchorarp_input(&in); }
extern "C" __attribute__((visibility("default"))) int probe_timing() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    simple_mode = 0u; sig_open = 0u; help_on = 0u; page = 0u;
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FQuant] = 0; set_live(st.s); op1f_unmask(was); }
    fr.shift = 1u; for (int i = 0; i < 3; ++i) frame(33);
    for (int i = 0; i < 6; ++i) { pin(OP1F_TURN, 3u, 1 << 10, 1u); frame(33); }   // past the last page, onto TIME SIG, then TIMING
    if (page != (u32)aa::kPageJourney) bad |= 1u;
    if (!timing_hover) bad |= 2u;
    fr.shift = 0u; frame(33); frame(33);          // let go of shift on the tab: its box opens
    if (sig_open != (u32)PICK_TIMING || timing_hover) bad |= 4u;
    pin(OP1F_TURN, 3u, 1 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FQuant] != 1u) bad |= 8u;   // step -> beat
    pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FQuant] != 1u) bad |= 256u;   // blue does nothing in it
    pin(OP1F_TURN, 3u, 1 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FQuant] != 2u) bad |= 16u;  // beat -> bar
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33);
    if (sig_open) bad |= 32u;
    fr.shift = 1u; frame(33);
    for (int i = 0; i < 8; ++i) { pin(OP1F_TURN, 3u, 1 << 10, 1u); frame(33); }   // red past the pages onto TIME SIG, TIMING and MIXER (advanced's three extra tabs), then back
    if (timing_hover != 3u) bad |= 1024u;          // the third extra tab is SAVE
    pin(OP1F_TURN, 3u, -(1 << 10), 1u); frame(33);
    if (timing_hover != 2u) bad |= 2048u;
    pin(OP1F_TURN, 3u, -(1 << 10), 1u); frame(33);
    pin(OP1F_TURN, 3u, -(1 << 10), 1u); frame(33);   // back: stands on the last page, not on a tab
    if (timing_hover) bad |= 64u;
    fr.shift = 0u; simple_mode = 1u; frame(33); fr.shift = 1u; page = 0u; frame(33);
    for (int i = 0; i < 4; ++i) { pin(OP1F_TURN, 3u, 1 << 10, 1u); frame(33); }
    if (!timing_hover) bad |= 128u;   // simple has the last tab too (its MIXER)
    simple_mode = 0u; fr.shift = 0u; frame(33);
    return (int)bad;
}

// Simple mode always quantises to the beat, whatever advanced left in QUANTISE.
extern "C" __attribute__((visibility("default"))) int probe_simplequant() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 1u;
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FQuant] = 2; set_live(st.s); op1f_unmask(was); }
    qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
    for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
    qtick(40);
    qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
    qtick(3);
    while (engine.sub < 5u) qtick(1);
    qkey(4, 65, true); qkey(5, 69, true); qkey(6, 72, true);
    u32 waited = 0;
    while (qn && waited < 1000u) { qtick(1); ++waited; }
    if (waited > 96u + 40u) bad |= 1u;   // within a beat, not a bar
    simple_mode = 0u;
    return (int)bad;
}

// QUANTISE on every time sig: the beat lines per bar (4/4 four, 3/4 three, 5/4 five, 6/8 two dotted quarters, 7/8 2+2+3), and
// a chord change on beat or bar waits no longer than the longest gap between the lines (plus a step).
extern "C" __attribute__((visibility("default"))) int probe_meters() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    static const u32 beats[5] = {4, 3, 5, 2, 3}, maxgap[5] = {96, 96, 96, 144, 144};
    for (u32 m = 0; m < 5; ++m) {
        u32 n = 0;
        for (u32 p = 0; p < aa::meter_pulses(m); ++p) if (beat_start(m, p)) ++n;
        if (n != beats[m]) bad |= 1u << m;
    }
    simple_mode = 0u;
    for (u32 m = 0; m < 5; ++m) for (u32 q = 1; q <= 2; ++q) {
        { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FQuant] = (aa::u8)q; st.s.v[aa::FMeter] = (aa::u8)m; set_live(st.s); op1f_unmask(was); }
        qn = 0;
        qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
        qtick(40);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qtick(3);
        while (engine.sub < 5u) qtick(1);
        qkey(4, 65, true); qkey(5, 69, true); qkey(6, 72, true);
        u32 waited = 0;
        while (qn && waited < 2000u) { qtick(1); ++waited; }
        const u32 limit = (q == 1u ? maxgap[m] : aa::meter_pulses(m)) + 40u;
        if (qn || waited > limit) bad |= 32u << (m * 2 + q - 1);
        qkey(4, 65, false); qkey(5, 69, false); qkey(6, 72, false);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qtick(5);
    }
    { const u32 was = op1f_mask(); st.s.v[aa::FMeter] = 0; set_live(st.s); aa::stop(engine); op1f_unmask(was); }
    return (int)bad;
}

// A quantised chord change in latch carries the pattern on from where it is; the pattern reset setting (chord) still restarts it.
extern "C" __attribute__((visibility("default"))) int probe_dbg(int i) { return dbg[i]; }
extern "C" __attribute__((visibility("default"))) int probe_keepspot() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    for (u32 pass = 0; pass < 2; ++pass) {
        simple_mode = 1u;
        { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FRestart] = pass ? 4 : 0; set_live(st.s); op1f_unmask(was); }
        qn = 0;
        qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
        for (u32 g = 0; qn && g < 1000u; ++g) qtick(1);
        qtick(40);
        qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
        qtick(300 + 24u * pass);
        qkey(4, 65, true); qkey(5, 69, true); qkey(6, 72, true);
        u32 before = 0, before_loops = 0, g2 = 0;
        while (qn && g2 < 2000u) { before = engine.pos; before_loops = engine.loops + engine.moves; qtick(1); ++g2; }
        const u32 after = engine.pos, after_loops = engine.loops + engine.moves;
        dbg[pass] = (int)(before * 10000u + after * 100u + after_loops);
        const bool reset = after == 0u && before > 1u;
        const bool counters_reset = after_loops == 0u && before_loops > 0u;
        if (pass == 0 && (reset || counters_reset)) bad |= 1u;
        if (pass == 1 && !(reset || counters_reset)) bad |= 2u;
        qkey(4, 65, false); qkey(5, 69, false); qkey(6, 72, false);
        qtick(5);
    }
    { const u32 was = op1f_mask(); st.s.v[aa::FRestart] = 0; set_live(st.s); aa::stop(engine); op1f_unmask(was); }
    simple_mode = 0u;
    return (int)bad;
}

// TIME SIG is a picker tab in advanced mode: red onto it (the first extra tab), let go of shift, the orange knob turns it.
extern "C" __attribute__((visibility("default"))) int probe_sigtab() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 0u; sig_open = 0u; page = 0u; timing_hover = 0u; st.s.v[aa::FMeter] = 0;
    fr.shift = 1u; frame(33);
    for (int i = 0; i < 5; ++i) { pin(OP1F_TURN, 3u, 1 << 10, 1u); frame(33); }
    if (timing_hover != 1u) bad |= 1u;
    fr.shift = 0u; frame(33); frame(33);
    if (sig_open != (u32)PICK_SIG) bad |= 2u;
    pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FMeter] != 0u) bad |= 4u;             // blue does nothing in it
    pin(OP1F_TURN, 3u, 1 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FMeter] == 0u) bad |= 8u;             // orange turns it
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33);
    if (sig_open) bad |= 16u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 2u, 0, 0u); frame(33);   // the grey click no longer opens it
    if (sig_open) bad |= 32u;
    st.s.v[aa::FMeter] = 0; set_live(st.s);
    return (int)bad;
}

// SAVE is the picker's last tab in both modes: let go of shift on it and the box opens on any page; blue turns the slot, blue clicks save.
extern "C" __attribute__((visibility("default"))) int probe_savetab() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    for (int mode = 0; mode < 2; ++mode) {
        simple_mode = (u32)mode; sig_open = 0u; page = 0u; timing_hover = 0u;
        fr.shift = 1u; frame(33);
        for (int i = 0; i < 12; ++i) { pin(OP1F_TURN, 3u, 1 << 10, 1u); frame(33); }
        if (timing_hover != (mode ? 1u : 3u)) bad |= 1u << (mode * 8);
        fr.shift = 0u; frame(33); frame(33);
        if (sig_open != (u32)PICK_SAVE) bad |= 2u << (mode * 8);
        const u32 at0 = st.save_at;
        pin(OP1F_TURN, 3u, 1 << 10, 0u); frame(33); frame(33);
        if (st.save_at != at0) bad |= 4u << (mode * 8);                 // orange does nothing in it
        pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33);
        if (st.save_at == at0) bad |= 8u << (mode * 8);                 // blue picks the slot
        const u32 saves = save_confirms;
        pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33);
        if (save_confirms != saves + 1u || sig_open) bad |= 16u << (mode * 8);
    }
    simple_mode = 1u; fr.shift = 0u; frame(33);
    return (int)bad;
}

// Every box closes on the orange knob's click (the cancel bar says so), and SAVE keeps nothing then.
extern "C" __attribute__((visibility("default"))) int probe_cancel() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    for (int mode = 0; mode < 2; ++mode) for (u32 box = 1; box <= 4; ++box) {
        if (mode && (box == (u32)PICK_SIG || box == (u32)PICK_TIMING)) continue;
        simple_mode = (u32)mode; fr.shift = 0u; page = 0u; timing_hover = 0u; sig_open = box; frame(33); frame(33);
        const u32 saves = save_confirms;
        pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 3u, 0, 0u); frame(33); frame(33);
        if (sig_open || save_confirms != saves) bad |= box << (mode * 4);
    }
    simple_mode = 1u; frame(33);
    return (int)bad;
}

// Simple mode's HOLD stops at latch: off, hold, latch (advanced goes on to chord, toggle and song).
extern "C" __attribute__((visibility("default"))) int probe_hold() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    sig_open = 0u; page = 0u; timing_hover = 0u; fr.shift = 0u;
    for (int mode = 0; mode < 2; ++mode) {
        simple_mode = (u32)mode ^ 1u;   // advanced first, then simple
        { const u32 was = op1f_mask(); st.s.v[aa::FHold] = 0; set_live(st.s); op1f_unmask(was); }
        for (int i = 0; i < 8; ++i) { pin(OP1F_TURN, 1u, 1 << 10, 0u); frame(33); frame(33); }
        const u32 top = st.s.v[aa::FHold];
        if (simple_mode ? top != (u32)aa::Latch : top <= (u32)aa::Latch) bad |= 1u << (mode * 4);
        for (int i = 0; i < 8; ++i) { pin(OP1F_TURN, 1u, -(1 << 10), 0u); frame(33); frame(33); }
        if (st.s.v[aa::FHold] != 0u) bad |= 2u << (mode * 4);
    }
    simple_mode = 1u; frame(33);
    return (int)bad;
}

// The mixer's levels go out on the link (+1; dragonfly duo's volume follows them).
extern "C" __attribute__((visibility("default"))) int probe_linklevel() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = 7; st.s.v[aa::FMVel] = 2; set_live(st.s); op1f_unmask(was); }
    qtick(3); for (int i = 0; i < 2; ++i) frame(33);
    if (anchorarp_link.level_bass != 8u) bad |= 1u;
    if (anchorarp_link.level_melody != 3u) bad |= 2u;
    if (anchorarp_link.bytes != 112u) bad |= 4u;
    { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = 5; st.s.v[aa::FMVel] = 5; set_live(st.s); op1f_unmask(was); }
    return (int)bad;
}

// A user slot keeps the octave shift: recall puts the playing chord back in the octave it was saved in.
extern "C" __attribute__((visibility("default"))) int probe_slotoct() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 0u;
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; set_live(st.s); op1f_unmask(was); }
    oct_net = 0; oct_extra = 0; user_file[2] = 0;
    qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true);
    qtick(40);
    qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
    qtick(4);
    const u32 base = engine.chord[0];
    anchorarp_octave(0, 2);
    if (engine.chord[0] != base + 24u) bad |= 1u;
    user_save(0);                                    // saved at +2
    if (user_file[3 + SETTING_WORDS + 3] != 34u) bad |= 2u;
    anchorarp_octave(0, -2);                         // buttons back to 0: the chord drops
    if (engine.chord[0] != base) bad |= 4u;
    user_recall(0);                                  // the chord goes back up two octaves
    if (engine.chord[0] != base + 24u) bad |= 8u;
    user_recall(0);                                  // and again: already there, no further move
    if (engine.chord[0] != base + 24u) bad |= 16u;
    anchorarp_octave(0, -2);                         // a button press moves from where it is
    if (engine.chord[0] != base) bad |= 32u;
    user_recall(0);
    if (engine.chord[0] != base + 24u) bad |= 64u;
    return (int)bad;
}

// CHORD HITS: simple mode's knob turns in five stops (0, 25, 50, 75, 100%) and is where MUTE is in advanced; the engine plays the
// chord's next notes with a share of the melody's steps, more at a higher amount, none at 0.
static unsigned chord_hit_count(unsigned v) {
    { const u32 was = op1f_mask(); aa::forget(engine); aa::stop(engine); st.s.v[aa::FHold] = (aa::u8)aa::Latch; st.s.v[aa::FStack] = 0; st.s.v[aa::FDensity] = 20; st.s.v[aa::FChordHit] = (aa::u8)v; set_live(st.s); op1f_unmask(was); }
    qn = 0;
    qkey(1, 60, true); qkey(2, 64, true); qkey(3, 67, true); qtick(40);
    qkey(1, 60, false); qkey(2, 64, false); qkey(3, 67, false);
    unsigned n = 0;
    for (unsigned t = 0; t < 1500u; ++t) { qtick(1); if (engine.sub == 0) for (unsigned i = 0; i < engine.hit_n; ++i) if (engine.hits[i].voice == 1 && engine.hits[i].stack_n) ++n; }
    return n;
}
extern "C" __attribute__((visibility("default"))) int probe_chordhits() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 1u; page = 0u; st.s.v[aa::FChordHit] = 0;
    if (aa::kSlot[aa::slot_of(0u, 1u, true)] != (u32)aa::FChordHit) bad |= 1u;      // simple: where MUTE is
    simple_mode = 0u;
    if (aa::kSlot[aa::slot_of(0u, 1u, true)] != (u32)aa::FChordHit) bad |= 2u;   // advanced: the same knob, in 5% steps
    fr.shift = 1u; st.s.v[aa::FChordHit] = 3; frame(33);
    pin(OP1F_TURN, 1u, 1 << 10, 1u); frame(33); frame(33);
    if (st.s.v[aa::FChordHit] != 4u) bad |= 512u;
    fr.shift = 0u; frame(33);
    simple_mode = 1u; st.s.v[aa::FChordHit] = 0;
    fr.shift = 1u; frame(33);
    for (unsigned want = 5; want <= 20; want += 5) { pin(OP1F_TURN, 1u, 1 << 10, 1u); frame(33); frame(33); if (st.s.v[aa::FChordHit] != want) bad |= 4u; }
    pin(OP1F_TURN, 1u, 1 << 10, 1u); frame(33); frame(33);
    if (st.s.v[aa::FChordHit] != 20u) bad |= 8u;                              // stops at all
    pin(OP1F_TURN, 1u, -(1 << 10), 1u); frame(33); frame(33);
    if (st.s.v[aa::FChordHit] != 15u) bad |= 16u;
    st.s.v[aa::FChordHit] = 7;                                                // an advanced value: the next turn snaps to a stop
    pin(OP1F_TURN, 1u, 1 << 10, 1u); frame(33); frame(33);
    if (st.s.v[aa::FChordHit] != 10u) bad |= 32u;
    fr.shift = 0u; frame(33);
    simple_mode = 0u;
    const unsigned n0 = chord_hit_count(0), n10 = chord_hit_count(10), n20 = chord_hit_count(20);
    if (n0 != 0u) bad |= 64u;
    if (!(n10 > 0u && n20 > n10)) bad |= 128u;
    { const u32 was = op1f_mask(); st.s.v[aa::FChordHit] = 0; set_live(st.s); aa::stop(engine); op1f_unmask(was); }
    return (int)bad;
}

// Simple mode's MIXER: the picker's last tab, an orange click opens it, blue and ochre turn the layers' levels and click-mute them.
extern "C" __attribute__((visibility("default"))) int probe_mixer() {
    unsigned bad = 0;
    fr.bytes = sizeof fr; fr.page = &op1f_card_anchorarp; fr.canvas = (void*)1;
    for (int i = 0; i < 3; ++i) frame(33);
    simple_mode = 1u; sig_open = 0u; page = 0u; timing_hover = 0u;
    { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = 5; st.s.v[aa::FMVel] = 5; st.s.v[aa::FMute] = 0; set_live(st.s); op1f_unmask(was); }
    fr.shift = 1u; for (int i = 0; i < 3; ++i) frame(33);
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 1u); frame(33); frame(33);   // shift + blue's click, the foot's mixer cell
    if (sig_open != (u32)PICK_MIXER) bad |= 2u;
    fr.shift = 0u; frame(33); frame(33);
    if (sig_open != (u32)PICK_MIXER) bad |= 1u;
    pin(OP1F_TURN, 0u, 2 << 10, 0u); frame(33); frame(33);
    if (st.s.v[aa::FAVel] != 7u) bad |= 4u;
    pin(OP1F_TURN, 1u, -(2 << 10), 1u); frame(33); frame(33);
    if (st.s.v[aa::FMVel] != 3u) bad |= 8u;
    pin(OP1F_TURN, 0u, 20 << 10, 1u); frame(33); frame(33);
    if (st.s.v[aa::FAVel] != 10u) bad |= 16u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 1u); frame(33); frame(33);
    if (st.s.v[aa::FMute] != (u8)aa::MuteBass || sig_open != (u32)PICK_MIXER) bad |= 32u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 1u, 0, 1u); frame(33); frame(33);
    if (st.s.v[aa::FMute] != (u8)aa::MuteMelody) bad |= 64u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 1u, 0, 1u); frame(33); frame(33);
    if (st.s.v[aa::FMute] != 0u) bad |= 128u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 3u, 0, 0u); frame(33);
    if (sig_open) bad |= 256u;
    // advanced: the same box, the picker's second extra tab
    simple_mode = 0u; fr.shift = 1u; frame(33); frame(33);
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 1u); frame(33); frame(33);
    if (sig_open != (u32)PICK_MIXER) bad |= 512u;
    fr.shift = 0u; frame(33); frame(33);
    if (sig_open != (u32)PICK_MIXER) bad |= 1024u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 3u, 0, 0u); frame(33);
    simple_mode = 1u; fr.shift = 0u; frame(33);
    { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = 5; st.s.v[aa::FMVel] = 5; set_live(st.s); op1f_unmask(was); }
    return (int)bad;
}
// (19 Dec 2026, John) simple mode: hop with its bass PATTERN changed (hidden): "hop*" (phase 0); PRESET clicked: back as made,
// "hop as made" (1); a while on, the message gone (2)
extern "C" __attribute__((visibility("default"))) unsigned short* asmade_shot(int phase) {
    shot(102);
    {
        sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_LIGHTS;
        const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u); st.s.v[aa::FAnchor] = 3u; set_live(st.s); op1f_unmask(was);
    }
    frame(33); frame(33);
    if (phase == 1) { pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33); }
    return &g_px[0][0];
}
// (19 Dec 2026) after hop's hidden settings are changed (each of them, and TIME SIG), PRESET clicked in simple mode: what still differs (0: nothing)
extern "C" __attribute__((visibility("default"))) int asmade_check(int which) {
    shot(102);
    sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
    { const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u);
      if (which >= 0) st.s.v[kHidden[which]] = (u8)(st.s.v[kHidden[which]] + 1u); else { st.s.v[aa::FMeter] = 2; }
      set_live(st.s); op1f_unmask(was); }
    frame(33); frame(33);
    const int before = hidden_changed() ? 1 : 0;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33);
    int left = 0; aa::Settings p; if (hidden_base(p)) for (u32 i = 0; i < sizeof kHidden; ++i) if (st.s.v[kHidden[i]] != p.v[kHidden[i]]) left |= 1 << i;
    return before | (left << 1) | ((int)asmade_on << 30);
}
extern "C" __attribute__((visibility("default"))) int hidden_n() { return (int)sizeof kHidden; }
extern "C" __attribute__((visibility("default"))) int quant_probe(int stage) {
    shot(102);
    sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u;
    { const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u); st.s.v[aa::FQuant] = 2; set_live(st.s); op1f_unmask(was); }
    if (stage == 0) return st.s.v[aa::FQuant];
    frame(33);
    if (stage == 1) return st.s.v[aa::FQuant] | (hidden_changed() << 8);
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33);
    aa::Settings p; hidden_base(p);
    return st.s.v[aa::FQuant] | (p.v[aa::FQuant] << 8) | (hidden_changed() << 16) | (st.random_on << 20);
}
extern "C" __attribute__((visibility("default"))) int asmade_all(int tips) {
    shot(102); frame(33); frame(33);
    sig_open = 0u; tips_off = tips ? 0u : 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
    { const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u);
      for (u32 i = 0; i < sizeof kHidden; ++i) st.s.v[kHidden[i]] = (u8)(st.s.v[kHidden[i]] ? st.s.v[kHidden[i]] - 1u : 1u);
      st.s.v[aa::FRate] = 5; st.s.v[aa::FHold] = 2; set_live(st.s); op1f_unmask(was); }
    for (int i = 0; i < 5; ++i) frame(33);
    const int before = hidden_changed();
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST, 0, 0u); for (int i = 0; i < 40; ++i) frame(33);
    return before | (hidden_changed() << 1) | (st.random_on << 2) | (asmade_on << 3) | (st.tip_on << 4);
}
// (19 Dec 2026, John: the message clipped under bass and melody) asmade_shot's two, on the MORPH view
extern "C" __attribute__((visibility("default"))) unsigned short* asmade_morph(int phase) {
    shot(102); frame(33); frame(33);
    sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
    { const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u); st.s.v[aa::FAnchor] = 3u; st.s.v[aa::FRate] = 5u; st.s.v[aa::FHold] = 2u; set_live(st.s); op1f_unmask(was); }
    for (int i = 0; i < 4; ++i) frame(33);
    if (phase >= 1) { pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33); }
    if (phase == 2) for (int i = 0; i < 90; ++i) frame(33);   // 3 s on: the message gone
    return &g_px[0][0];
}
extern "C" __attribute__((visibility("default"))) int asmade_diff() {
    asmade_morph(2);
    int left = 0; aa::Settings p; const bool b = hidden_base(p);
    if (b) for (u32 i = 0; i < sizeof kHidden; ++i) if (st.s.v[kHidden[i]] != p.v[kHidden[i]]) left |= 1 << i;
    return left | (b ? 1 << 28 : 0) | (st.random_on << 29);
}
extern "C" __attribute__((visibility("default"))) int hid(int i) { return kHidden[i] * 1000 + st.s.v[kHidden[i]]; }
extern "C" __attribute__((visibility("default"))) unsigned short* asmade_force() {
    asmade_morph(2);
    st.head_sig[0] = st.head_sig[1] = 1u; st.scene_sig[0] = st.scene_sig[1] = 1u; frame(33); frame(33);
    return &g_px[0][0];
}
extern "C" __attribute__((visibility("default"))) int asmade_hc() { asmade_morph(2); return hidden_changed() | (simple_mode << 1) | ((int)st.s.v[aa::FPreset] << 4); }
extern "C" __attribute__((visibility("default"))) int asmade_terms() {
    asmade_morph(2);
    return (st.random_on ? 1 : 0) | (hidden_changed() ? 2 : 0) | (aa::tweaked(st.s, aa::FPreset) ? 4 : 0) | ((int)rate_flip << 3) | ((int)st.user << 4) | ((int)view << 8);
}
// (19 Dec 2026) the manual's mixer: the box open, BASS at 7, the melody muted
extern "C" __attribute__((visibility("default"))) unsigned short* mixer_shot() {
    shot(102); frame(33); frame(33);
    sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_LIGHTS;
    { const u32 was = op1f_mask(); st.s.v[aa::FAVel] = 7; st.s.v[aa::FMVel] = 5; st.s.v[aa::FMute] = (aa::u8)aa::MuteMelody; set_live(st.s); op1f_unmask(was); }
    sig_open = (u32)PICK_MIXER; for (int i = 0; i < 4; ++i) frame(33);
    return &g_px[0][0];
}

// (19 Dec 2026, John's unit check 17 on the host) Anchor Arp 10's anchorarp.bin (version 2: magic, version, 16 bytes of
// settings, seed, view) read by V2.0: each of v10's 47 presets with each hold. Returns the count of fields that differ;
// probe_v10_field(i) says how many times field i did.
#include "v10_presets.h"
static int g_v10_bad[20];
extern "C" __attribute__((visibility("default"))) int probe_v10() {
    int bad = 0;
    for (int i = 0; i < 20; ++i) g_v10_bad[i] = 0;
    for (unsigned p = 0; p < 47; ++p) for (unsigned h = 0; h < 3; ++h) {
        unsigned char b[16];
        for (unsigned f = 0; f < 14; ++f) b[f] = kV10Preset[p][f];
        b[14] = (unsigned char)p; b[15] = (unsigned char)h;
        g_rd[0] = 0x50524141u; g_rd[1] = 2u;
        for (unsigned w = 0; w < 4; ++w) g_rd[2 + w] = b[4 * w] | (b[4 * w + 1] << 8) | (b[4 * w + 2] << 16) | ((unsigned)b[4 * w + 3] << 24);
        g_rd[6] = 0x1234u + p; g_rd[7] = 1u; g_rd_n = 32;   // v10: 0 reeds, 1 lanes
        st.s.v[aa::FPreset] = 99;
        load();
        if (st.s.v[aa::FPreset] != p) { ++bad; ++g_v10_bad[16]; continue; }   // not read at all
        for (unsigned f = 0; f < 16; ++f) {
            unsigned want = b[f];
            if (f == aa::FRType) want = b[f] < 13u ? aa::kRTypeOld[b[f]] : 0u;
            if (f == aa::FRatchet && want >= aa::kRatchetN) want = aa::kRatchetN - 1u;
            if (st.s.v[f] != want) { ++bad; ++g_v10_bad[f]; }
        }
        if (view != (u32)VIEW_LANES) { ++bad; ++g_v10_bad[17]; }
    }
    g_rd_n = -1;
    return bad;
}
extern "C" __attribute__((visibility("default"))) int probe_v10_field(int i) { return g_v10_bad[i]; }
// (19 Dec 2026, John: on the magic page's MORPH view, text and an orange disc under bass and melody) the MORPH view with
// each kind of foot: 0 none (latch), 1 magic stopped (play the tape: chords), 2 magic playing (bar 1 / 2), 3 a done line,
// 4 a trouble line, 5 song hold (no song pack), 6 magic page, 7 shift held on MAIN, 8 the key box (shift + a chord)
extern "C" __attribute__((visibility("default"))) unsigned short* morph_foot(int kind) {
    shot(102); frame(33); frame(33);
    sig_open = 0u; tips_off = 1u; help_on = 0; st.tip_on = 0; fr.shift = 0u; page = 0u; view = (u32)VIEW_MORPH;
    { const u32 was = op1f_mask(); st.user = 0; st.random_on = 0; aa::preset_into(st.s, 24u); st.s.v[aa::FHold] = 2u;
      if (kind == 1 || kind == 2 || kind == 6 || kind == 8 || kind == 9 || kind == 10 || kind == 11 || kind == 12 || kind == 13) st.s.v[aa::FHold] = (u8)aa::HoldJourney;
      if (kind == 5) st.s.v[aa::FHold] = (u8)aa::HoldSong;
      if (kind == 4) { st.s.v[aa::FASound] = 1; st.lost_shown = 3; }
      set_live(st.s); op1f_unmask(was); }
    if (kind == 6 || kind == 8 || kind == 9 || kind == 10 || kind == 11 || kind == 12 || kind == 13) page = (u32)aa::kPageJourney;
    for (int i = 0; i < 4; ++i) frame(33);
    if (kind == 2) { journey_state = 1u; for (int i = 0; i < 4; ++i) { ticks(24); frame(33); } }
    if (kind == 3) { pin(OP1F_DOWN, (unsigned)CLICK_FIRST, 0, 0u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST, 0, 0u); frame(33); frame(33); }
    if (kind == 7) { fr.shift = 1u; frame(33); }
    if (kind == 11) { simple_mode = 0u; view = (u32)VIEW_LIGHTS; st.s.v[aa::FJBars] = 2u; st.s.v[aa::FJChord] = 1u; fr.shift = 1u; frame(33); frame(33); }   // magic page, shift: BARS 4, 2 bars a chord
    if (kind == 12) { simple_mode = 0u; view = (u32)VIEW_LIGHTS; st.s.v[aa::FJBars] = 2u; st.s.v[aa::FJChord] = 1u; frame(33); frame(33); }   // the same, no shift
    if (kind == 13) { view = (u32)VIEW_LIGHTS; journey_state = 1u; for (int i = 0; i < 6; ++i) { ticks(24); frame(33); } pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33); }   // the manual: magic playing on the lights, KEY turned
    if (kind == 9) { pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33); }   // KEY turned: the key box
    if (kind == 10) { pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); for (int i = 0; i < 150; ++i) frame(33); }   // 5 s on: gone
    if (kind == 8) {   // the key box up (KEY turned), then D F A played: D minor
        pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33);
        static const unsigned kC[3] = {62, 65, 69};
        for (int i = 0; i < 3; ++i) { Op1fKey e = {}; e.bytes = sizeof e; e.what = OP1F_DOWN; e.from = OP1F_FROM_KEYS; e.key = i + 3; e.note = kC[i]; e.velocity = 100; anchorarp_key(&e); }
        frame(33); frame(33);
    }
    return &g_px[0][0];
}
extern "C" __attribute__((visibility("default"))) int morph_dbg(int i) { const int v[8] = {(int)engine.down_n, (int)box_n, (int)box_downs, (int)st.tip_on, (int)st.tip_slot, (int)journey_state, (int)solo, (int)page}; return v[i]; }
// (19 Dec 2026, John) the key box: a plain chord never shows it nor changes the key; shift + a chord sets it; orange closes it
extern "C" __attribute__((visibility("default"))) int probe_keybox() {   // a plain chord: nothing; the key box up: a chord sets the key, plays nothing; orange closes it
    int bad = 0;
    morph_foot(6);
    { const u32 was = op1f_mask(); engine.down_n = 0; op1f_unmask(was); } frame(33);
    const u32 key0 = st.s.v[aa::FJKey], min0 = st.s.v[aa::FJMinor];
    static const unsigned kD[3] = {62, 65, 69};
    auto keys = [](bool dn) { for (int i = 0; i < 3; ++i) { Op1fKey e = {}; e.bytes = sizeof e; e.what = dn ? OP1F_DOWN : OP1F_UP; e.from = OP1F_FROM_KEYS; e.key = i + 3; e.note = kD[i]; e.velocity = 100; anchorarp_key(&e); } };
    keys(true); frame(33); frame(33);
    if (st.tip_on || st.s.v[aa::FJKey] != key0 || st.s.v[aa::FJMinor] != min0 || engine.down_n != 3u) bad |= 1;   // a plain chord: plays, names nothing
    keys(false); frame(33);
    if (engine.down_n != 0u) bad |= 8;
    pin(OP1F_TURN, 0u, 1 << 10, 0u); frame(33); frame(33);
    if (!st.tip_on || st.tip_slot != (u32)TIP_KEY) bad |= 16;   // KEY turned: the box
    keys(true); frame(33); frame(33);
    if (!st.tip_on || st.s.v[aa::FJKey] != 2u || !st.s.v[aa::FJMinor] || engine.down_n != 0u) bad |= 2;   // D F A in the box: D minor, nothing played
    keys(false); frame(33);
    if (box_n != 0u || engine.down_n != 0u) bad |= 32;   // the ups taken too
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 3u, 0, 0u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST + 3u, 0, 0u); frame(33);
    if (st.tip_on) bad |= 4;   // orange: closed
    keys(true); frame(33);
    if (engine.down_n != 3u) bad |= 64;   // the box gone: the keys play again
    keys(false); frame(33);
    return bad;
}
// (19 Dec 2026, John: "I forget what dice does, since a turn or click does nothing") CHORDS on the magic page's shift row:
// a turn right rolls (FJRoll changes, and so do the loop's chords); returns 1 if the roll moved, 2 if the chords moved
extern "C" __attribute__((visibility("default"))) int probe_jroll() {   // (19 Dec 2026) shift + grey's click rolls; a PROGRESSION turn leaves the roll, where it was; grey's turn: nothing
    int bad = 0;
    morph_foot(11);   // magic page, advanced, shift held
    { const u32 was = op1f_mask(); st.s.v[aa::FJProg] = 3; st.s.v[aa::FJRoll] = 0; set_live(st.s); op1f_unmask(was); } frame(33);
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33);
    const u32 r1 = st.s.v[aa::FJRoll];
    if (!r1 || st.s.v[aa::FJProg] != 3u) bad |= 1;   // a roll, the list's place kept
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33);
    if (!st.s.v[aa::FJRoll] || st.s.v[aa::FJRoll] == r1) bad |= 2;   // another click: a new roll
    pin(OP1F_TURN, 0u, 1 << 10, 1u); frame(33);
    if (st.s.v[aa::FJRoll] || st.s.v[aa::FJProg] != 3u) bad |= 4;   // PROGRESSION turned: the list, where it was
    pin(OP1F_TURN, 0u, 1 << 10, 1u); frame(33);
    if (st.s.v[aa::FJProg] != 4u) bad |= 8;   // and on through it
    pin(OP1F_TURN, 2u, 1 << 10, 1u); frame(33);
    if (st.s.v[aa::FJRoll] || st.s.v[aa::FJProg] != 4u) bad |= 16;   // grey's turn: nothing (the dice is there, its click rolls)
    simple_mode = 1u;
    pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33);
    if (st.s.v[aa::FJRoll]) bad |= 32;   // simple: no roll (nothing would show it)
    simple_mode = 0u;
    return bad;
}
extern "C" __attribute__((visibility("default"))) unsigned short* prog_shot(int phase) {   // 0: a list value; 1: shift + grey clicked
    morph_foot(11);
    { const u32 was = op1f_mask(); st.s.v[aa::FJProg] = 1u; st.s.v[aa::FJRoll] = 0; set_live(st.s); op1f_unmask(was); } frame(33);
    if (phase) { pin(OP1F_DOWN, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33); pin(OP1F_UP, (unsigned)CLICK_FIRST + 2u, 0, 1u); frame(33); frame(33); }
    return &g_px[0][0];
}
extern "C" __attribute__((visibility("default"))) unsigned short* jroll_shot(int phase) {   // 0: before; 1: shift + grey turned, shift held; 2: let go
    morph_foot(12);
    if (phase >= 1) { fr.shift = 1u; frame(33); pin(OP1F_TURN, 2u, 1 << 10, 1u); frame(33); frame(33); }
    if (phase == 2) { fr.shift = 0u; frame(33); frame(33); }
    return &g_px[0][0];
}

// (19 Dec 2026, John: "ensure a new install always starts in simple mode") no file: simple; Anchor Arp 10's file: simple too
extern "C" __attribute__((visibility("default"))) int probe_fresh() {
    int bad = 0;
    simple_mode = 0u; g_rd_n = -1; load();
    if (simple_mode != 1u) bad |= 1;   // fresh: the initial value stands
    simple_mode = 0u;
    g_rd[0] = 0x50524141u; g_rd[1] = 2u;
    for (unsigned w = 0; w < 4; ++w) { unsigned char b[4]; for (unsigned i = 0; i < 4; ++i) b[i] = (w * 4u + i) < 14u ? kV10Preset[0][w * 4u + i] : 0u; g_rd[2 + w] = b[0] | (b[1] << 8) | (b[2] << 16) | ((unsigned)b[3] << 24); }
    g_rd[6] = 0x1234u; g_rd[7] = 0u; g_rd_n = 32;
    load(); g_rd_n = -1;
    if (simple_mode != 1u) bad |= 2;   // Anchor Arp 10's file: simple
    return bad;
}
