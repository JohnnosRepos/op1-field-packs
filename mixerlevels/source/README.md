# mixerlevels (source)

New tapes start with tracks 1 to 4 at 70 on the mixer instead of 99; a copy of a tape (shift + T3) keeps the original's levels. Card pack, level 7, no firmware patch sites, nothing on screen. Details and the OS 1.7.3 addresses it uses are at the top of `mixerlevels.cpp`.

| File | What it is |
| --- | --- |
| `mixerlevels.cpp` | The pack. |
| `recipe.json`, `mixerlevels_card.s` | The recipe and the card `pack_build.py card` writes from it. |
| `tests/flow_test.cpp` | A pretend unit: new tape, copies, loads, knob turns, not now, disk mode, other firmware. |

```bash
python -I tools/pack_build.py card --recipe mine/mixerlevels/recipe.json --out mine/mixerlevels/mixerlevels_card.s
```

```bash
python -I tools/pack_build.py build3 --recipe mine/mixerlevels/recipe.json --profile profiles/op1f-1.7.3.json --out <new file>.pack
```

```bash
cd mine/mixerlevels && c++ -std=gnu++11 -O1 -w -I. -I../../module -o /tmp/mlflow tests/flow_test.cpp && /tmp/mlflow
```
