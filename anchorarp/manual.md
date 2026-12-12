# anchorarp

An arpeggiator in two layers, for synth sounds. Hold a chord: the **anchor**, a sparse pattern on the chord's low notes, keeps the pulse, and the **movement**, an arpeggio, fills the steps the anchor leaves free. Ratchets, mutes and octave jumps vary some steps, picked by a seed, so the variation repeats every loop. 47 presets, from trance and house to synth-pop and the electronic pioneers.

![Anchor Arp's page: the four knobs in the header, the reeds below with a firefly for the playhead](manual/reeds.png)

## Turn it on

`shift` + `sequencer`

1. On a synth sound, hold `shift` and press the `sequencer` key: the unit's list of sequencers.
2. Pick **anchorarp**. It comes after the unit's own seven.
3. Press the `sequencer` key: Anchor Arp's page comes up.
4. Hold two or three keys: the chord arpeggiates.

> With hold off, the arp stops when you let go. Turn **HOLD** to latch to keep a chord going.

## The knobs

Each knob's title shows in its colour, its value large under it. Hold `shift` for the shift row. Press any knob to change page; the squares at the top right show which page is up.

| Knob | Page 1 | `shift` | Page 2 | `shift` |
| --- | --- | --- | --- | --- |
| `blue` | **PRESET** | **HOLD** | **OCT JUMP** | **JMP TYPE** |
| `ochre` | **RATE** | **STEPS** | **SHIFT** | **HUMANIZE** |
| `grey` | **ANCHOR** | **A LENGTH** | **RATCHET** | **RT TYPE** |
| `orange` | **MOVE** | **M LENGTH** | **M SHAPE** | **OCT A M** |

- **RATE**: the step, 1/1 to 1/64, triplets and 3/16, then swung eighths, sixteenths and thirty-seconds (54 to 75%).
- **ANCHOR**: the pulse pattern, off or 1 to 63. 1 to 16 play the root alone, sparse to busy; 17 to 32 add the chord's second note, 33 and up more of the chord.
- **MOVE**: how many free steps get a movement note, every other step first.
- **M SHAPE**: how the movement walks the chord: up, down, up-down, inward, pinky, thumb, skips, two octaves, random, walks, alberti, trills and more, 40 in all.
- **SHIFT**: slides the movement's rhythm in time, its notes staying in order.
- **RATCHET** and **RT TYPE**: how many steps, and what they do: a mute, two to four quick repeats, or repeats that climb the chord.
- **OCT JUMP** and **JMP TYPE**: how many steps jump, and which way: up or down one or two octaves, either way, or any.
- **STEPS**: the loop, 4 to 64 steps.
- **A LENGTH**, **M LENGTH**: how long the anchor's and the movement's notes last, 10% to 400% of a step, or held until the next one.
- **OCT A M**: the anchor's octave, then the movement's, -2 to +2 each.
- **HUMANIZE**: loosens timing and velocity.

## Presets

turn `blue`

A preset sets every knob but **HOLD**. Any other knob then changes just its own setting, and a `*` beside a value marks one you've changed from the preset.

| Group | Presets |
| --- | --- |
| Start | init |
| EDM | trance, uplift, pump, rolling, house, garage, techno, acid, bigrm, pluck, stutter, hard, psy, deep |
| Synth-pop | octave, pedal, gallop, neon, chime, robot, poly 12, offbeat, dream, hop |
| Electronic pioneers | kling, europa, eins, pocket, o2, solstic, fields, laser |
| Classic synth | munich, railway, catwalk, dataluv, basildn, factory, upstair |
| Modern electronic | kids, crystal, rainbow, apple, flicker, nitecity, sadbot |

> The names only hint at the records that inspired them.

## Hold

`shift` + turn `blue`

- **off**: plays while keys are held.
- **hold**: every key adds to the chord, until you clear it.
- **latch**: the chord keeps playing after you let go; the next chord you hold replaces it.
- **chord**: plays while any key is down, then lets go of the whole chord.
- **toggle**: a key adds its note; press it again to take it out.

## The keys

| Press | What it does |
| --- | --- |
| any key but the last | A chord note. The anchor takes the low notes, the movement walks them all. |
| the last key (top E) | Clear: lets go of held and latched notes. |
| `shift` + the last key | The other view: reeds or lanes. |
| `shift` + the key before last | A new seed: new ratchets, mutes and jumps. |
| `shift` + the lowest F, or `help` | Help on or off. |
| the octave arrows | The playing chord moves with them. |

Stopping the tape lets go of a held or latched chord too, when no key is down.

## The reeds

The page shows the sixteen steps on show as a reed bed in a swamp.

- An anchor note is a cattail, a movement note grass blades, a rest a stub.
- Higher notes grow taller. A cattail's head is as big as the note is long.
- A ratchet grows a head or a blade for each hit, in orange; an octave jump grows a bud on top.
- A reed bends and ripples the water as it plays. The firefly is the playhead.
- A loop longer than 16 steps shows a mark for each 16 at the bottom right, the one on show lit.

With no chord held, a C major chord stands in, so the pattern shows before you play.

## The lanes

`shift` + the last key

The same steps as two rows: the anchor (**A**) above the movement (**M**). A bar's height is the note, its width the length; orange dots under a cell are ratchet hits. The white line under the rows is the playhead.

![The lanes view: the anchor row in blue above the movement row in lilac](manual/lanes.png)

## Help

`shift` + the lowest F

Keys stop playing while help is up: press one, or turn a knob, to see what it does. For a knob, the last line says where it is now and whether that is the preset's value. `shift` + any key leaves help.

![Help for RATE](manual/help.png)

## With Dragonfly

Play Anchor Arp on a [Dragonfly](../dragonfly/manual.md) sound and Dragonfly hears which note is which: its **SPLIT** voices the anchor and the movement apart, **ACCENT** squelches ratchets and octave jumps, and **SWEEP** opens the filter over four of Anchor Arp's loops and closes it over the next four. Any other engine plays Anchor Arp as before.

## Saved

Anchor Arp keeps its settings, seed and view in its own folder, which disk mode doesn't show. They are the same for every tape.
