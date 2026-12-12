# dragonfly

A synth engine for arpeggios, made to pair with [Anchor Arp](../anchorarp/manual.md). Two oscillators (or three detuned saws, an FM pair, a synced pair, a ring modulator, or a pair of wavetable oscillators), a sub, noise, a pitch envelope, sample and hold, a wavefolder, a resonant low-pass filter with its own envelope, and drive. There are 129 presets: classic analogue plucks, acid, 2600-style zaps and rings, Jupiter-style sweeps and brass, Berlin-school sequences, and modern growls, folds, supersaws, FM bells and true wavetable sounds. The blue knob picks the preset, and the other knobs tweak it from where it was made.

![Dragonfly's page: the four knobs drawn in the header (a filter curve, an LED ring), and a swamp where anchor notes ripple the water and movement notes send the dragonfly flitting](manual/page.png)

## Turn it on

`shift` + `T1`

1. On a synth sound, hold `shift` and press `T1`: the unit's list of engines.
2. Pick **dragonfly**. The list is alphabetical, so it sits between the unit's own engines.
3. Press `T1`: Dragonfly's page.
4. Play, or start Anchor Arp on the same sound.

After the next restart, the sound list has a **dragonfly** folder with four sounds: jove pluck, acid line, midnight disco and supersaw.

## The knobs

| Knob | | `shift` |
| --- | --- | --- |
| `blue` | **PRESET** | **SPLIT** |
| `green` | **CUTOFF** | **SWEEP** |
| `white` | **RESONANCE** | **ACCENT** |
| `orange` | **MORPH** | **PAN** |

- **PRESET**: steps through the presets one at a time. The header shows its name and group. Picking a preset puts every other knob back in the middle. In the middle, a knob plays the preset as it was made.
- **CUTOFF**: the filter's cutoff, up to three octaves either way. The curve on the page shows where it sits.
- **RESONANCE**: the filter's resonance, the peak in the curve. In the middle it is the preset's own; turn left for less and right for more.
- **MORPH**: one knob that moves several settings at once, set differently for each preset (like a Super Knob). In the middle it plays the preset as made; right goes towards brighter, harder, wider or longer, left towards darker, softer, tighter or shorter. For a pluck it is tight to ringing; for a supersaw, a short pluck to a big lead; for an FM bell, a soft mallet to a glassy bell; for an acid line, the envelope, drive and cutoff climbing together; for a growl, the fold, wobble and drive building. Cutoff and resonance stay with their own knobs, and morph adds to them. The ring of lights shows which way it is turned, and the dragonfly's wings change colour with it: cool to the left, warm to the right.
- The page shows each knob as a drawing, not a number. **SPLIT** draws two bars that move apart, **SWEEP** a ramp that grows taller, and **ACCENT** three hits that grow, the last one most. Each starts at the preset's own amount, moved by the knob.
- **PAN**: Dragonfly is stereo. In the middle it plays in mono: the marker sits on the centre line. How far you turn from the middle sets how many notes leave the centre, from none to all of them (the marker shows how far). Turn right for ping-pong (a zigzag shows under the line): that share of notes, spread evenly, step half right, right, half right, half left, left, half left and round again; the rest stay in the middle. Turn left for random (scattered dots show under the line): each note has that chance of landing anywhere across the field.

**Shift lock:** tap `shift` (press and let go without turning a knob) to keep the knobs on the shift row: **SPLIT**, **SWEEP**, **ACCENT** and **PAN** stay on the knobs and **shift lock** shows at the bottom right, so both hands are free to play. The dragonfly flies across the whole screen under the knobs: left to right with the note's pitch, and higher for higher notes. Tap `shift` again to go back. While locked, holding `shift` shows the first row.

![The shift row](manual/shift.png)

The unit's own envelope, play mode, glide, effects and LFOs all work on Dragonfly as on any engine. An LFO aimed at a knob moves its drawing on the page as you hear it.

## With Anchor Arp

Anchor Arp 9 tells Dragonfly which of its notes is which and where its loop stands. When it plays, the page says **anchor arp** at the bottom left, with the loop's steps beside it.

- **SPLIT** voices the two layers apart. Anchor notes come out rounder, longer and with more sub. Movement notes come out brighter and shorter. At 0 both play the same.
- **ACCENT** puts a squelch on ratchets, their repeats and octave jumps: more resonance, a bigger filter snap and a brighter sound.
- **SWEEP** opens the filter over four passes of Anchor Arp's loop, then closes it over the next four.
- **PAN** sends only movement notes out across the field; anchor notes stay in the middle.

Without Anchor Arp 9 (or with notes you play yourself), split does nothing, hard notes take half the accent, sweep follows an eight-bar clock of its own at the unit's tempo, and pan places every note.

## Presets

The presets are grouped by kind, and the page shows the kind and the era under the name (for example "pluck - classic"). The blue knob walks through one kind after another; within a kind it goes classic, then pioneers, then modern.

| Kind | Presets, in the order the blue knob steps through them |
| --- | --- |
| Bass | june bass, one o one, acid line, fat mini, patch cord bass, jove sweep, pro bass, moog sub, rubber bass, night drive, techno rumble, tempo wobble, dark minimal, reese drift, pump saw, fold bass, acid fold, fold scan bass, wobble table, sub pulse, grind bass, fm bass |
| Lead | prophecy sync, obie brass, hollow fifth, jove eight sync, ms twenty, mono lead, sine lead, pocket calc, lemon magic, home computer, sweet dreamer, wave two, supersaw, synthwave, chip square, chip twelve, sync lead, screamer, wave lead, hoover |
| Pluck | jove pluck, chorus pluck, harp pluck, pizzicato, string pluck, euphoria pluck, future pluck, deep stab, serene pluck, hyper pluck, metal stab, sync table, basic scan, kalimba, pop square, silk pluck |
| Arp | retro arp, tick arp, autobahnish, equinox arp, mandarin seq, berlin school, midnight disco, trans europe, kosmische, italo arp, pulse arp, vapor arp, vowel arp, trance arp, bubble arp, gate arp, wave seq |
| Pad | poly glass, cs dream, stringer, jove brass, sem swell, warm pad, string machine, oxygenic, blade brass, sweep pad, afterglow, table scan, pigment bloom, glass pad, vowel pad, evolve pad, dark drone |
| Keys | tine piano, clav, wurly, harpsichord, farfisa, vibes, glass keys, morph keys, nineties organ, organ table, pipe organ, synth piano |
| Bell | tubular, music box, fm bell, wood mallet, future bell, harmonic drift, crystal shimmer, trap bell, glass scan, gamelan, chime table |
| Fx | two six zap, sample hold, ring modular, jove cross mod, laser zap, bubbles, alien, noise sweep, radio waves, serene growl, rising zip, digital rain, riser, robot voice |

The names only hint at the instruments and artists they nod to.

### Wavetable layers

24 of the older presets now carry a quiet wavetable under their usual sound to thicken them: cs dream, stringer, sem swell, oxygenic, blade brass, afterglow, poly glass, warm pad, string machine, sweep pad, jove brass, pocket calc, chorus pluck, euphoria pluck, harp pluck, wurly, farfisa, glass keys, nineties organ, synth piano, sweet dreamer, obie brass, lemon magic, midnight disco. The layer adds harmonics the plain waves lack (vowels for the pads and strings, organ drawbars for the keys, glass and resonant tables for the plucks and brass), and each preset keeps its character and its loudness. Morph still works as before.

### Wavetable presets

Wave two, vowel arp, glass scan, sync table, fold scan bass, organ table, wobble table, basic scan, wave seq, wave lead, glass pad, vowel pad, evolve pad, pipe organ, chime table and robot voice play wavetables. Each one is a row of eight single-cycle waves, and the sound moves smoothly along the row. Each preset reads one of eight rows:

| Row | What it sweeps through |
| --- | --- |
| basic | sine, triangle, saw, square, then narrower pulses |
| vowel | sung vowels: oo, oh, ah, er, ae, eh, ih, ee |
| reso | a resonant peak climbing through the harmonics, the PPG Wave's sound |
| organ | drawbar settings, from one pipe to full organ |
| digital | sparse, gappy harmonic sets: hard-edged digital tones |
| sync | a hard-synced saw, from plain to screaming |
| fold | a sine folding over on itself, west-coast style |
| glass | bright, bell-like harmonic clusters |

MORPH moves where on the row a preset sits. The filter envelope also pushes the sound along the row at each note's start, and some presets wander slowly or scan in time with the tempo wobble. High notes use smoother copies of the waves, so they stay clean.

## Without the pack

Sounds saved with Dragonfly keep their settings. With open-field but without this pack, they are silent and `T1` says `'dragonfly' is not on this unit`. On the unit's own firmware they play the built-in `dsynth` engine. Put the pack back and they play Dragonfly again.

> **At your own risk.** open-field changes your unit's firmware. Not made, endorsed or supported by Teenage Engineering.
