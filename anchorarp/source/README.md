# Anchor Arp: source

The source of `anchorarp.pack`, an open-field card pack (base level 5, a held page from base 33).

| File | What it is |
| --- | --- |
| `arp.h` | The arpeggiator: anchor rhythms, movement shapes, modifiers, presets. No unit code, so the host tests build it as it is. |
| `captions.h` | The words the page shows: values, titles, help. |
| `gfx.h` | Soft-edged shapes and text on the frame's canvas. |
| `font.h` | Inter Regular at four sizes, written by `tools/gen_font.py` (see `Inter-OFL.txt`). |
| `anchorarp.cpp` | The sequencer's calls, the knobs and keys, the saved settings and the page. |
| `recipe.json`, `anchorarp_card.s` | The pack's recipe and the card `pack_build.py card` writes from it. |
| `tests/arp_test.cpp` | Host checks of the arpeggiator. |

## Build

You need a checkout of [open-field](https://github.com/LaP0573/open-field) and its toolchain (see its `docs/build.md`).
The recipe names its sources under `mine/anchorarp/` in that checkout:

```bash
mkdir -p ~/open-field/mine/anchorarp && cp -R . ~/open-field/mine/anchorarp/
cd ~/open-field && python3 -I tools/pack_build.py build3 --recipe mine/anchorarp/recipe.json --profile profiles/op1f-1.7.3.json --out out/anchorarp.pack
```

Host tests:

```bash
c++ -std=gnu++11 -O2 -Wall -Werror -o /tmp/arp_test tests/arp_test.cpp && /tmp/arp_test
```

## Notes

- Nothing divides by a variable with `/` or `%` (the pack links no runtime): `aa::udiv`, `gfx::sdiv` do it.
- Nothing copies a struct whole, which could compile to a call of `memcpy` that the base does not offer.
- The page holds its picture (`op1f_page_hold`) and paints only what changed since the same buffer was last painted.
