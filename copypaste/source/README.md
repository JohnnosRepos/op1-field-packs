# Copy+Paste (1)

Copy and paste on the OP-1 Field's tape screen, with the unit's own lift and drop.

1. Hold the tape key and press lift: the clip under the playhead on the selected track is copied (the one the tape
   shows red), wherever the loop is, as the unit's own lift picks it. Nothing on the tape changes. A "copied" box
   shows its length a moment in the middle of the screen.
2. Hold the tape key and shift and press lift: the loop's in to its out is copied on every track with audio there, as
   the unit's shift + lift picks it.
3. Hold the tape key and press drop: one copy is pasted at the playhead (at the loop's end when the playhead stands
   inside the copy, at the copy's end), inserted: what follows on the track pasted onto moves later by the
   copy's length (on every track for a copy of every track). Other tracks stay where they are.
4. To paste several copies end to end, keep drop held and turn the red knob: a box in the middle of the screen shows the
   count: 1 to 8, 12, 16, 24 or 32 copies; right after the original on its own track 1 to 7, 11, 15, 23 or 31, so with the original
   the total is 2 to 8, 12, 16, 24 or 32. Let go of drop to paste them, as one step of undo. The paste always happens when drop comes up.
5. Hold the tape key and shift and press drop: the copy is mixed onto what lies at the playhead instead, as the
   unit's shift + drop does. Nothing moves.

A copy of one track goes onto the selected track, as the unit's drop does; a copy of every track onto its own tracks.
Each clip of the copy is the unit's own drop, with its red bar, so the copy is split as the original is and a gap
stays a gap. What follows moves later clip by clip, and a clip that runs over the playhead is cut there. Each paste is
one step of the unit's undo (tape + left arrow). To write over instead of inserting, use the unit's own lift and drop.

How one step: the unit's lift-all, drop and one-track drop jobs begin an undo step just before their edit. The pack
changes those three places of OS 1.7.3 (profile.json, copypaste_table.s, copypaste_hook.s): outside Copy Paste's work
they begin the step as before; inside it, only the first job begins one and the others join it, making room in the
tape's storage as the unit would. With 8 tracks 22 or later, 8 tracks joins them itself, on tracks 5 to 8 too.

The copy is the audio as it lies on the tape: no mixer, no master effect.

It calls thirteen functions of OS 1.7.3, after checking a CRC-32 of each; on other code it does nothing. The loader
checks the three changed places by their sums and leaves the pack out on any other firmware.

Build and test on a computer:

```bash
python -I tools/pack_build.py card --recipe mine/copypaste/recipe.json --out mine/copypaste/copypaste_card.s
```

```bash
python -I tools/table_build.py --profile mine/copypaste/profile.json --all
```

```bash
python -I tools/pack_build.py build3 --recipe mine/copypaste/recipe.json --profile mine/copypaste/profile.json --out <new file>.pack
```

```bash
c++ -std=gnu++11 -O1 -w -I. -I../../module -o /tmp/cpflow tests/flow_test.cpp && /tmp/cpflow
```

Text in Inter (SIL Open Font Licence 1.1, Inter-OFL.txt).
