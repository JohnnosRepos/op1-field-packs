# OP-1 Field packs

Packs for [open-field](https://github.com/LaP0573/open-field), for an OP-1 Field on OS 1.7.3.

Install them from the open-field install page: [lap0573.github.io/open-field](https://lap0573.github.io/open-field/).

| Pack | What it does |
| --- | --- |
| [anchorarp](anchorarp/manual.md) | An anchor and movement arpeggiator in the synth's list of sequencers: 52 presets, MORPH from calm to wild, AUTOMAGIC chords, a mixer and user slots. |
| [dragonfly](dragonfly/manual.md) | Dragonfly suite: a synth engine with 277 presets, its effect dfly fx, and dragonfly duo, a lean two-sound engine for Anchor Arp. |
| [copy+paste](copypaste/manual.md) | Tape + lift copies a clip, tape + drop pastes 1 to 32 copies at the playhead, inserted or mixed, as one undo step. |
| [mixerlevels](mixerlevels/manual.md) | New tapes start tracks 1 to 4 at 70 on the mixer instead of 99; copies of a tape keep its levels. |
| [quickclick](quickclick/manual.md) | Shift + metronome switches the stock metronome off and back on from any screen, keeping your level. |

> **Dragonfly, dragonfly duo and Anchor Arp work best with dfly fx loaded.** On the sound, hold shift, press T3, pick **dfly fx**, then save the sound. A later update may load it for you (see [open-field issue #365](https://github.com/LaP0573/open-field/issues/365)). After installing Dragonfly, restart the unit twice before the sound browser shows its sounds.

Each pack's folder holds the `.pack`, its manual, its notes (`changes.json`), its picture and its source.

> **At your own risk.** open-field changes your unit's firmware. Not made, endorsed or supported by Teenage Engineering.

The OP-XY version of Anchor Arp lives in [opxy-machines](https://github.com/JohnnosRepos/opxy-machines).

MIT licence (see `LICENSE`); the Inter typeface in `font.h` is under the SIL Open Font License (`anchorarp/source/Inter-OFL.txt`, `dragonfly/source/Inter-OFL.txt`).
