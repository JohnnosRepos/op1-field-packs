# copy+paste

Copy and paste on the OP-1 Field's tape screen, using the unit's own lift and drop.

## Copy

`tape` + `lift`

Hold the `tape` key and press `lift`. The clip under the playhead on the selected track (the one the tape shows red) is copied. Nothing on the tape changes. A **copied** box shows its length for a moment.

`tape` + `shift` + `lift`

Copies the loop, from its in to its out, on every track that has audio there.

## Paste

`tape` + `drop`

1. Hold the `tape` key and hold `drop`. A box in the middle of the screen shows how many copies you will paste.
2. Turn the `red` knob to choose: 1 to 8, 12, 16, 24 or 32 copies. Right after the original on its own track the steps are 1 to 7, 11, 15, 23 or 31, so with the original you get 2 to 8, 12, 16, 24 or 32.
3. Let go of `drop` to paste.

The copies go in at the playhead. If the playhead is inside the original, on its own track, they go in right after it. Later audio on the tracks you paste onto moves along to make room. Other tracks stay where they are.

A copy of one track goes onto the selected track. A copy of the loop on every track goes back onto each of its own tracks.

The playhead ends at the end of the paste, as after the unit's own drop.

## Mix

`tape` + `shift` + `drop`

Works like paste, but the copies are mixed onto what is already there, as the unit's own `shift` + `drop`. Nothing moves. The box shows **+** before the count. You can't mix a copy onto itself.

## Undo

Each paste is one step of the unit's undo (`tape` + left arrow), however many copies it made. Undo also puts the playhead back where it was before the paste.

With [8 tracks](https://github.com/LaP0573/open-field-packs), pastes on tracks 1 to 4 always undo in one step. Pastes on tracks 5 to 8 need 8 tracks 22 for that; with an older 8 tracks, each copy there is its own undo step.

## When it says no

A message with an orange or red dot at the foot of the tape screen says why, for example no clip at the playhead, no loop set, the tape still moving, or the paste running past the end of the tape. Nothing on the tape changes.

## Good to know

- With tape automation, its level view steps aside while the count or copied box is up.

- Each copy is the unit's own drop with its red bar, so a copy keeps the original's clips and gaps.
- Copying the loop splits a clip that runs across the loop's in or out, as the unit's own lift does.
- The copy is the audio as it lies on the tape: no mixer, no master effect.
- To write over instead of inserting, use the unit's own lift and drop.

Copy+Paste changes three places of OS 1.7.3, where the unit's lift and drop begin an undo step, and checks the firmware functions it calls before using them. On any other firmware it does nothing.

> **At your own risk.** open-field changes your unit's firmware. Not made, endorsed or supported by Teenage Engineering.
