# quickclick (source)

| File | What it is |
| --- | --- |
| `quickclick.cpp` | The pack: the two shortcuts, the switch through the unit's tempo settings, the notice. |
| `font.h`, `Inter-OFL.txt` | Inter at 24 pixels for the notice (SIL Open Font Licence). |
| `quickclick_hook.s`, `quickclick_table.s`, `profile.json` | The two routines at the unit's click, the patch table made from the profile, and the profile's two places (addresses and checksums only). |
| `recipe.json`, `quickclick_card.s` | The pack's recipe and the card `pack_build.py card` writes from it. |

## Build

```bash
cd ~/open-field && python3 -I tools/pack_build.py build3 --recipe mine/quickclick/recipe.json --profile mine/quickclick/profile.json --out out/quickclick.pack
```

It changes two places of the firmware: the first instructions of the two routines that make the metronome's click (addresses and checksums in `profile.json`, none of the firmware itself). On a first beat it takes the click out of the sound and mixes a faster copy of it in. It reads the unit's tempo settings and calls their own setter on the key thread (OS 1.7.3); the addresses and what each is are at the top of `quickclick.cpp`. Before every call it checks them and does nothing when they differ.
