# quickclick (source)

| File | What it is |
| --- | --- |
| `quickclick.cpp` | The pack: the two shortcuts, the switch through the unit's tempo settings, the notice. |
| `font.h`, `Inter-OFL.txt` | Inter at 24 pixels for the notice (SIL Open Font Licence). |
| `recipe.json`, `quickclick_card.s` | The pack's recipe and the card `pack_build.py card` writes from it. |

## Build

```bash
cd ~/open-field && python3 -I tools/pack_build.py build3 --recipe mine/quickclick/recipe.json --profile profiles/op1f-1.7.3.json --out out/quickclick.pack
```

It changes no place of the firmware. It reads the unit's tempo settings and calls their own setter on the key thread (OS 1.7.3); the addresses and what each is are at the top of `quickclick.cpp`. Before every call it checks them and does nothing when they differ.
