// The browser preview's way into the same voice the unit runs (synth.h), built for WebAssembly:
//   clang --target=wasm32 -O2 -nostdlib -fno-exceptions -fno-rtti -Wl,--no-entry -Wl,--export-dynamic -o dragonfly.wasm wasm_glue.cpp
#include "../synth.h"
using namespace df;
extern "C" {
void* memset(void* d, int c, unsigned long n) { unsigned char* p = (unsigned char*)d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, unsigned long n) { unsigned char* p = (unsigned char*)d; const unsigned char* q = (const unsigned char*)s; while (n--) *p++ = *q++; return d; }
}
static Voice g_voices[8];
static i32 g_values[PCount];
static i32 g_out[FRAMES];
static i32 g_stereo[2 * FRAMES];
extern "C" __attribute__((visibility("default"))) i32* df_values() { return g_values; }
extern "C" __attribute__((visibility("default"))) i32* df_out() { return g_out; }
extern "C" __attribute__((visibility("default"))) void df_render(u32 voice, u32 step, u32 vel, u32 events, u32 period, u32 role, i32 sweep) {
    render(g_voices[voice & 7u], g_values, step, vel, events, period, role, sweep, voice, 0, g_stereo);
    for (u32 k = 0; k < (u32)FRAMES; ++k) g_out[k] = g_stereo[2u * k];   // the preview plays the left side, mono
}
extern "C" __attribute__((visibility("default"))) u32 df_note_step(u32 n) { return kNoteStep[n > 127u ? 127u : n]; }
extern "C" __attribute__((visibility("default"))) u32 df_preset_count() { return kPresetCount; }
extern "C" __attribute__((visibility("default"))) const char* df_preset_name(u32 i) { return kPresets[preset_index((i32)i)].name; }
extern "C" __attribute__((visibility("default"))) u32 df_preset_group(u32 i) { return kPresets[preset_index((i32)i)].group; }
extern "C" __attribute__((visibility("default"))) u32 df_preset_colour(u32 i) { return kPresets[preset_index((i32)i)].colour; }
extern "C" __attribute__((visibility("default"))) u32 df_preset_field(u32 i, u32 f) {
    const Preset& p = kPresets[preset_index((i32)i)];
    switch (f) { case 0: return p.split; case 1: return p.sweep; case 2: return p.accent; case 3: return p.level; default: return 0; }
}
