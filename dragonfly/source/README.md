# Dragonfly: source

The source of `dragonfly.pack`, an open-field card pack (base level 10: a synth engine, with its values as heard).

| File | What it is |
| --- | --- |
| `synth.h` | The voice: oscillators, filter, envelopes, the knobs' meaning, Anchor Arp's roles. No unit code, so the host tests and the browser preview build it as it is. |
| `presets.h`, `tools/gen_presets.py` | The 72 presets, written by the script (edit the script, then run it). |
| `tables.h`, `tools/gen_tables.py` | Note steps, filter words, sine, decays, the drive's curve. |
| `aalink.h` | The link Anchor Arp 9 exports as `anchorarp_link`: each note's role and where the loop stands. Anchor Arp keeps the same file. |
| `dragonfly.cpp` | The engine's calls, the knobs, the page. |
| `gfx.h`, `font.h`, `dfaa.h` | Drawing and Inter, from Anchor Arp (`dfaa.h` stands in for the bit of `arp.h` that `gfx.h` uses). |
| `recipe.json`, `dragonfly_card.s` | The pack's recipe and the card `pack_build.py card` writes from it. |
| `jove_pluck.json`, `acid_line.json`, `midnight_disco.json`, `supersaw.json` | The four sounds the base writes into the sound list. |
| `tests/render_test.cpp` | Host checks: every preset plays an Anchor Arp-like pattern; levels, clipping, the helpers. |
| `tests/page_shot.cpp`, `tests/page_shot.js` | The page painted by `dragonfly.cpp` on a stand-in canvas: the manual's pictures. |
| `preview/` | The browser preview: the same voice built for WebAssembly. |

## Build

You need a checkout of [open-field](https://github.com/LaP0573/open-field) and its toolchain (see its `docs/build.md`).
The recipe names its sources under `mine/dragonfly/` in that checkout:

```bash
mkdir -p ~/open-field/mine/dragonfly && cp -R . ~/open-field/mine/dragonfly/
cd ~/open-field && python3 -I tools/pack_build.py build3 --recipe mine/dragonfly/recipe.json --profile profiles/op1f-1.7.3.json --out out/dragonfly.pack
```

Host tests:

```bash
c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/df_test tests/render_test.cpp && /tmp/df_test
```

## Notes

- Nothing divides by a variable with `/` or `%` (the pack links no runtime): `df::udiv` does it, and a division by 12 is a multiply. A loop of subtractions can compile to a division, so there are none.
- `render` keeps everything of a note in its voice's 128 bytes, so Dragonfly may sound on extra sounds too.
- The cost declared is 32,000 cycles a voice, an estimate: the unit's log (`engine: 'dragonfly' this period: ...`) gives the real peak, and the recipe's `cycles` should be that and a tenth more.
