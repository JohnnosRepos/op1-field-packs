# Dragonfly: source

The source of `dragonfly.pack`, an open-field card pack (base level 10: a synth engine, with its values as heard).

> **Works best with dragonfly fx.** Dragonfly, dragonfly duo and Anchor Arp sound their best with dragonfly fx as the sound's effect: on the sound, hold shift, press T3, pick dragonfly fx, then save the sound. A later update may load it for you (see [open-field issue #365](https://github.com/LaP0573/open-field/issues/365)). After installing, restart the unit twice before the sound browser shows the dragonfly and dragonfly duo sounds (they need 20 free sound slots).

| File | What it is |
| --- | --- |
| `synth.h` | The voice: oscillators, filter, envelopes, the knobs' meaning, Anchor Arp's roles. No unit code, so the host tests and the browser preview build it as it is. |
| `fx.h`, `fx_tables.h`, `tools/gen_fx_tables.py`, `tests/fx_test.cpp` | dragonfly fx, the effect train: its sound work, its tables and its host test. |
| `presets.h`, `tools/gen_presets.py` | The 277 presets in 29 genres (359 entries, retired ones playing their twins), written by the script (edit the script, then run it). |
| `wavetables.h`, `tools/gen_wavetables.py` | Wave mode's 8 banks of 8 frames at three band widths, written by the script. |
| `tables.h`, `tools/gen_tables.py` | Note steps, filter words, sine, decays, the drive's curve. |
| `duo.h`, `duo_list.h`, `tools/gen_duo.cpp`, `tools/duo_trims.txt`, `tests/duo_test.cpp` | dragonfly duo, the lean two-sound engine for Anchor Arp: its voice, its sounds (written by gen_duo from the presets; level trims from the test) and its host test. |
| `arp.h` | Anchor Arp's `arp.h`, copied unchanged; `dfaa.h` includes it for the bit `gfx.h` uses. (dragonfly arp, the arpeggiator in an engine, was removed on 17 Dec 2026: Anchor Arp's simple mode does its job.) |
| `duolink.h` | The link Dragonfly exports as `dragonfly_duo_link`: the duo's sounds by name and each sound's ANCHOR and MOVE, for Anchor Arp 15's page. Anchor Arp keeps the same file. |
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

Then check that the build calls no division helper. The unit offers none, so a pack that needs one is "left out" at start (the loader's log says `nobody offers the name it needs, ___divsi3`). This Blackfin compiler calls `___divsi3` even for a signed `/` by a constant, so divide signed values with `df::sdiv` and unsigned ones with `df::udiv`, never with `/` or `%` (except `>>` and `&` by powers of two on values that can't be negative):

```bash
! grep -E 'call ___(u?div|u?mod)si3' ~/open-field/build/dragonfly.cpp.s
```

Host tests:

```bash
c++ -std=gnu++11 -O2 -Wall -Wextra -Werror -o /tmp/df_test tests/render_test.cpp && /tmp/df_test
```

## Notes

- Nothing divides by a variable with `/` or `%` (the pack links no runtime): `df::udiv` does it, and a division by 12 is a multiply. A loop of subtractions can compile to a division, so there are none.
- `render` keeps everything of a note in its voice's 128 bytes, so Dragonfly may sound on extra sounds too.
- The cost declared is 40,000 cycles a voice, the most the base allows. The unit's log (`engine: 'dragonfly' this period: ...`) of 2026-12-12 gave 21,800 on average and a peak of 38,242 (0.1% of renders over 32,000), so peak and a tenth would be 42,000: the cap is what is declared.

- Anchor Arp's mixer (19 Dec 2026, John): with Anchor Arp V2.0's link (112 bytes) each layer's mixer level is also dragonfly duo's volume for it, on top of BALANCE (5 as played: unchanged; 0 a quarter; 10 a quarter louder). Without Anchor Arp, or an older one, the duo's volume is as it was.

- The duo's swamp and MORPH (19 Dec 2026, John: "build it with morph controls working"): dragonfly duo's page is a flooded swamp at night (`swamp.h`). MORPH is a creeper arch through the trees, and a green glow on it shows the value: the left foot is 0, the crown 50, the right foot 100. BRIGHTNESS and PUNCH hang as vines from the right-hand branch, BALANCE and PAN climb the right-hand tree, and SPLIT climbs the left one. A control that moves glows, then settles back over 1.5 s. The parts that never move are painted once into working memory (ask 4, `swamp`, 310,016 bytes) and put back each scene. MORPH is the duo's more value 0 (start 50), so saved sounds open at 50. It is turned by shift + the ochre knob, in TIME's place (John's choice); a click sets MORPH and TIME back to 50. It applies Dragonfly's own morph of each preset to both parts. Where that morph moves the lean voice too little, `duo_morph.h` adds a duo-only axis (brighter and snappier to the right), plus a level trim at each end. Both are measured by `tests/duo_morph_test.cpp` (`DF_DUO_MORPH=1` writes `duo_morph.h`).
- The duo's v2 layout (19 Dec 2026, John: "morph need to be on non shift page", then "build"). The first row is BASS (blue) and MELODY (ochre), grey has nothing, and MORPH is on orange. The shift row is SPLIT, BALANCE, PUNCH and PAN, each with its slider (or PAN's display) back in the header. The unit turns the params by slot, so `dragonfly_input` turns the knobs whose slot is not theirs: orange unshifted (MORPH), grey unshifted (nothing), and ochre with shift (BALANCE, param 3). BRIGHTNESS and TIME have no knob. MORPH carries brightness at half its reach (0 as BRIGHTNESS 25, 100 as 75), and saved BRIGHTNESS and TIME values are not heard. The re-tune (`DF_DUO_MORPH=1`, which now also pulls a clipping end under 0.95) leaves a duo axis on 5 sounds (upright bass, silk pluck, music box, chip square, home computer) and 0 on the rest. DUO and MORPH sit in vine-bordered boxes: linked fills DUO light green, and a turn fills MORPH orange until it settles. The arch's crown is 15 px lower, at y 57.
- Swamp touches (19 Dec 2026, John). The vine boxes' fill now stops under the stem, so no orange or green shows outside it. Seven stars twinkle in the header gap between DUO and MORPH, and a shooting star crosses it about every 4 s (`header_sky`), drawn before the header so the shift row sits over it. Its whole streak stays inside x 206..356, y 3..38. A middle row of four cypresses (`mid_tree`) stands in the kept back layer. The swamp's memory stays at 310,016 bytes.
- Linked basses (19 Dec 2026, John: night drive linked was "too low, I had to shift up 2 octaves"). A linked sound plays both parts, so the -2 of a bass on the linked list (night drive, one o one) is left off there. On the bass list a bass keeps its -2. The tuner re-trimmed those two sounds' MORPH ends, and `duo_test` compares them with Dragonfly at the same pitch.
- The duo's v3 (19 Dec 2026, John: "glide sounds messy ... only a few notes should glide", then "I don't want glide on main page only on shift", "do it", "build"). The shift row is SPLIT, BALANCE, SLIDE and PAN. SLIDE is the duo's more value 1 (start 0, off), turned by shift + grey (`dragonfly_input` takes it, and the param in that slot, PUNCH, is no longer heard). Its header shows a bar from the left, and the right-hand hanging vine shows it. SLIDE is acid-style: it sets how many notes slide (up to about half at 100), picked from the notes by a hash, so a loop slides the same way each time. Small steps slide most; a leap over an octave, a ratchet, a repeat or a jump never slides. A slide lasts 25 to 50 ms and does not pluck the filter again. Only the melody slides (`duo_slide_both()` is 0). The last note of each part is one static pair shared by every duo track (two duo tracks at once could slide across each other). PUNCH has no knob: MORPH carries it (every note's attack sharper and brighter to the right, softer to the left by half as much), and SPLIT reaches twice as far, spreading the linked parts' levels too. Ten new linked sounds come after string pluck (`DUO_NEW` in `tools/gen_presets.py`, the anchor arp genre, presets 349 to 358): glass marimba, acid pluck, choir mist, brass sync, hollow pipe, tape keys, sub sparkle, chip grit, detune stab and bell bass. Each one's loudness, morph trims (with no level fall on MORPH for glass marimba, acid pluck and bell bass, whose steps jumped) and duo trims are matched, and `duo_morph.h` is re-tuned for all 78 sounds.
- The duo's dice and sliding sounds (19 Dec 2026, John: "dice click", "dice should just be a grey disc and dice rolls next to it", "drop double click. disk should be a click disc. then build"). A click on grey (main row) rolls a fresh pair: a bass and one of its good melodies, or 1 time in 6 a linked sound; nothing else changes. Good pairs are in `duo_dice.h`, written by `tests/dice_gen.cpp`: the melody clearly brighter than the bass, not both long held sounds, and not the same preset (430 of 612). The header's grey slot shows the knob's click disc (a disc with a ring of ticks, as Anchor Arp's) and a die that tumbles for half a second on a roll. Six sounds open SLIDE at their own amount when picked (`duo_slide_of()` in `duo.h`: acid line 30, ratchet acid 25, night drive 20, one o one 35, acid pluck 30, sub sparkle 20), and on them the bass part slides too. A saved sound keeps its own SLIDE, since only a newly picked pair sets it.
- The die at rest (19 Dec 2026, John: "the dots on the die do not seem centred"): drawn as exact boxes (18 x 18, 2 x 2 pips 3 px from each edge), since the unit's 2-pixel lines do not grow the way the Mac's do; the click disc and the die moved 2 px right, centred together in the grey slot.
- Named Dragonfly suite (19 Dec 2026, John: "should it be renamed dragonfly suite?", then "build"): only the about text says so. The pack's name (`dragonfly`), its file, its folder and the engine names stay as they are, so the unit sees the same pack and saved sounds keep their engines.
