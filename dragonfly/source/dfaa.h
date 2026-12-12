// Dragonfly: the few words of Anchor Arp's arp.h that gfx.h (taken from Anchor Arp) uses: its types and its division.
#pragma once
#include "synth.h"
namespace aa {
typedef unsigned u32;
typedef int i32;
typedef unsigned char u8;
inline u32 udiv(u32 n, u32 d) { return d ? df::udiv(n, d) : 0u; }
inline u32 umod(u32 n, u32 d) { u32 r = 0; if (d) df::udivmod(n, d, &r); return r; }
}  // namespace aa
