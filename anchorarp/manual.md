# anchorarp

An arpeggiator in two layers, for synth sounds. Hold a chord and Anchor Arp plays it as a band would: the **bass** (the *anchor*) keeps the pulse with a sparse pattern on the chord's low notes, and the **melody** (the *movement*) is an arpeggio that fills the steps the bass leaves free. Ratchets, mutes and octave jumps vary some steps, picked by a roll, so the variation repeats every loop. **MORPH** takes the whole pattern from calm to wild with one knob, and **AUTOMAGIC** plays chords by itself while the tape runs. 52 presets, from trance and house to synth-pop and the electronic pioneers.

![Anchor Arp's MAIN page in the MORPH view](manual/main.png)

> **Works best with dragonfly fx.** Dragonfly, dragonfly duo and Anchor Arp (on either of them) sound their best with dragonfly fx as the sound's effect: on the sound, hold `shift`, press `T3`, pick **dragonfly fx**, then save the sound so it stays. A future update will, we hope, load it for you.

## New in V2.0

What changed since Anchor Arp V1.0. Settings saved by V1.0 load as they were, and open in simple mode.

> **Prefer V1.0?** It's still available: download [anchorarp.pack V1.0](https://raw.githubusercontent.com/JohnnosRepos/op1-field-packs/595546397acf6efa0d0481509a2c97f13f196f07/anchorarp/anchorarp.pack) and read [its manual](https://github.com/JohnnosRepos/op1-field-packs/blob/595546397acf6efa0d0481509a2c97f13f196f07/anchorarp/manual.md). In disk mode, copy it into the unit's `packs` folder in place of `anchorarp.pack`, then restart. It replaces V2.0, since both have the same name, and starts from its own defaults, not your V2.0 settings. The install page always offers the latest version, so updating there brings V2.0 back.

- MORPH on MAIN's orange knob: calm to wild in one turn, tuned per preset, with its own view that flashes each note on a stave.
- Simple and advanced modes (MAIN, shift + click ochre). Simple keeps hidden settings; a * on PRESET shows them, and its click puts them back.
- Pages renamed MAIN, BASS, MELODY, VARIATION and AUTOMAGIC; VARIATION adds roll, climb, accent, wander, groove and stack; CHORD HITS on MAIN.
- AUTOMAGIC: chords that play themselves while the tape runs, a loop of 2 to 16 bars in a key and style that evolves as it plays.
- AUTOMAGIC's key box: turn or click KEY, then play a chord to set the key from it. Shift + click grey rolls random chords; CHORD LENGTH sets 1, 2 or 4 bars.
- RANDOM on a click of PRESET, four user slots that keep Dragonfly duo's sounds too, and a mixer for each layer's level and mute.
- Each layer can play on its own synth or drum sound; on Dragonfly duo the bass and melody play its BASS and MELODY sounds.
- Time signatures 3/4, 5/4, 6/8 and 7/8, QUANTISE for live chord changes, and ratchets that thin out at faster tempos.
- 52 presets (five new), new views (morph, lights, city, fireworks) in place of the reeds, a layers strip, tips and a first-run guide.
- Works best on Dragonfly or Dragonfly duo with dragonfly fx as the effect: shift + T3, pick dragonfly fx, save the sound. Hopefully automatic later.

## Install it and turn it on

Anchor Arp is a *pack*: a custom firmware extension for open-field on the OP-1 Field. It needs the *base*, the pack that every other pack builds on, which the open-field install page puts on for you.

1. Open the install page, connect the unit, click **add** on **anchorarp** in the packs section and send the change. Press `T1` on the unit to confirm.
2. On a synth sound, hold `shift` and press the `sequencer` key: the unit's list of sequencers.
3. Pick **anchorarp**. It comes after the unit's own seven.
4. Press the `sequencer` key: Anchor Arp's page comes up.
5. Hold two or three keys: the chord arpeggiates.

A new install starts in simple mode, in the MORPH view, on the **init** preset, with a short guide (see [The first-run guide](#the-first-run-guide)).

> With **HOLD** off, the arp stops when you let go. Turn **HOLD** to **latch** to keep a chord going.

## Simple and advanced

MAIN, `shift` + click `ochre`

- **Simple** shows only the MAIN and AUTOMAGIC pages, MAIN's shift row, the [MIXER](#the-mixer) and the save box. **HOLD** turns through off, hold and latch only. A new chord always waits for the next beat.
- **Advanced** opens every page, every shift row, the time sig and timing tabs, and all five holds.

With `shift` held on MAIN, the foot shows the four clicks of the row in their knobs' colours: `blue` **mixer**, `ochre` the other mode (**advanced** or **simple**), `grey` the view, `orange` tips on or off. `shift` + `T1` to `T4` do the same as the four clicks.

![MAIN with shift held: the shift row and the foot's four clicks](manual/main-shift.png)

### Hidden settings in simple mode

Simple mode keeps every setting it doesn't show; it only hides them. Anything you changed in advanced mode (or that a [user slot](#user-slots) brought back) keeps playing.

- While any setting differs from the preset, the preset's name shows a `*`, for example "hop*". That covers the settings simple mode doesn't show, plus RATE, STEPS and CHORD HITS.
- Click **PRESET** while it shows the `*` to put the preset back fully as made. The foot says "hop as made" with a green tick. HOLD, MORPH, the sounds and the mixer stay as you set them.
- With a user slot loaded, the `*` compares with the slot as saved, and the click puts the slot back: "user 2 as saved".
- Click **PRESET** with no `*` for [RANDOM](#random).

![hop with a hidden change: hop*](manual/hidden.png)
![PRESET clicked: hop as made](manual/asmade.png)

Settings simple mode shows (PRESET, HOLD, RATE, MORPH, PLAY, CHORD HITS, STEPS, the AUTOMAGIC page and the mixer) and the sounds never count towards the `*`.

## The page

The header shows the page's four knobs, `blue`, `ochre`, `grey` and `orange` from the left: each title in its knob's colour, its value large under it. Hold `shift` for the shift row.

- A `*` after a value marks a setting you've changed from the preset. Click the knob (press and let go without turning) to put it back to the preset's own value. A setting no preset holds (the sounds, the AUTOMAGIC settings and so on) goes back to its default.
- A setting that does nothing for what the others are set to is drawn grey. It keeps its place and still turns, and its tip says why (for example "RATCHET is at 0%.").
- Some values take turns, 1.5 seconds each: a swung **RATE** shows "swing 62", then "1/16"; **HOLD** with AUTOMAGIC on shows the keys' hold, then "magic".
- The foot shows the page's name at the right, and a line at the left: an orange "!" is something to do, a green tick something done, a red "!" trouble.
- While a layer is muted, a cell beside the page name says "bass muted" or "melody muted".

Below the header, the scene shows what plays (see [The views](#the-views)). A small strip at its corner names the two layers, each with a dot that lights on its notes: "bass" and "melody", followed by the sound's name when the layer plays on another sound or on Dragonfly duo. A muted layer reads "muted" in grey.

### Changing page

`shift` + turn `orange`

Hold `shift`: the page picker stands over the scene, with the page's name, a few words on what it does, and the pages in a row. Turn `orange` to change page; let go of `shift` to stay there. The knobs' clicks never change page.

Turn `orange` past the last page to reach the second row of tabs. These are not pages: let go of `shift` on one and it opens a box.

| Tab | Mode | Opens |
| --- | --- | --- |
| **time sig** | advanced | [TIME SIG](#time-signature) |
| **timing** | advanced | [QUANTISE](#quantise), or AUTOMAGIC's [TIMING](#timing) while magic is on |
| **save** | both | [The save box](#user-slots) |

![The page picker](manual/picker.png)

Every box closes with a click of `orange`, shown in a bar under it.

## MAIN

| Knob | MAIN | `shift` | `shift` + click |
| --- | --- | --- | --- |
| `blue` | **PRESET** | **PLAY** | the [MIXER](#the-mixer) |
| `ochre` | **HOLD** | **CHORD HITS** | simple or advanced |
| `grey` | **RATE** | **STEPS** | the next [view](#the-views) |
| `orange` | **MORPH** | page | tips on or off |

- **PRESET**: loads a ready-made pattern ([The presets](#the-presets)). Past the last preset come the four user slots. A click is RANDOM (or, in simple mode with a `*`, puts the hidden settings back).
- **HOLD**: what the keys do ([Hold](#hold)). Grey while AUTOMAGIC is on: it then turns the hold the keys will use when magic goes off.
- **RATE**: the step: 1/1, 1/2, 1/4, 3/16, 1/4t, 1/8, 1/8t, 1/16, 1/16t, 1/32, 1/64, then swung eighths, sixteenths and thirty-seconds at swing 54 to 75.
- **MORPH**: calm to wild in one turn ([MORPH](#morph)). In the MORPH view, the view's big knob shows it and the header leaves it out.
- **PLAY**: what starts the arp:
  - **tape+arp** (the default): the tape's play starts the arp on the last chord played (or AUTOMAGIC, by the tape's place); the tape's stop ends it.
  - **arp**: `play` on Anchor Arp's page starts the arp alone on its own clock, the tape standing; `play` again or `stop` ends it.
  - **print**: the arp plays for the tape's recording. A box says "waiting to record" until you hold `record` and press `play`; AUTOMAGIC then plays once through from its first bar. On the tape screen a box shows "printing, bar 3 of 8", then "printed: press STOP" (a pack can't stop the tape itself).
  - In every option, `stop` on any screen stops the arp, latched chords too.
- **CHORD HITS**: how many of the melody's notes play as a chord (the note and the chord's next two up) rather than one note. Simple mode has five stops (none, a quarter, half, most, all), drawn as four cells; advanced turns 0 to 100% in 5% steps. The roll picks which notes.
- **STEPS**: the loop, 4 to 64 steps.

## BASS

The bass, or anchor: a pattern on the chord's low notes that keeps the pulse. Advanced mode.

| Knob | BASS | `shift` |
| --- | --- | --- |
| `blue` | **PATTERN** | **BASS NOTE** |
| `ochre` | **LENGTH** | **PATTERN RESET** |
| `grey` | **OCTAVE** (**DRUM** on a drum) | **VOICE** (on Dragonfly duo) |
| `orange` | **SOUND** | page |

- **PATTERN**: the bass rhythm, off or 1 to 63, drawn as its sixteen steps beside the number. 1 to 16 play the root alone, sparse to busy; 17 to 32 add the chord's second note; 33 and up more of the chord. Off: no bass.
- **LENGTH**: how long each bass note lasts: 10% to 90% of a step, 1 to 4 steps, or hold (until the next note).
- **OCTAVE**: the bass up or down, -2 to +2.
- **SOUND**: which sound plays the bass: this one (the sound you're on), synth 1 to 8 or drum 1 to 8 ([Extra sounds and drums](#extra-sounds-and-drums)).
- **BASS NOTE**: root (the chord's own root, so C F A plays F under it) or lowest (your lowest key, C).
- **PATTERN RESET**: takes the pattern back to step 1 every 1, 2 or 4 bars, on every new chord (chord), or never (the default).
- **VOICE**: shows only while the bass plays on Dragonfly duo: which of the duo's BASS sounds plays it ([With Dragonfly](#with-dragonfly)).

![The BASS page](manual/bass.png)

## MELODY

The melody, or movement: an arpeggio in the steps the bass leaves free. Advanced mode.

| Knob | MELODY | `shift` |
| --- | --- | --- |
| `blue` | **NOTES** | **SHAPE** |
| `ochre` | **LENGTH** | **NUDGE** |
| `grey` | **OCTAVE** (**DRUM** on a drum) | **VOICE** (on Dragonfly duo) |
| `orange` | **SOUND** | page |

- **NOTES**: how many free steps get a melody note, 0% (none) to 100% (as many as fit).
- **LENGTH**, **OCTAVE**, **SOUND**: as on BASS, for the melody.
- **SHAPE**: the order the melody plays the chord's notes, drawn as a little contour of its first twelve notes: up, down, up-dn, inward, outward, pinky, thumb, skips, 3s and 4s, two octaves, rand, walk, zigzag, alberti, roll, boing, wave, echo, jump, fifths, trill, pulse, drift, rise, fall and more, 40 in all.
- **NUDGE**: slides the melody's rhythm earlier or later ("2 early", "3 late"), its notes staying in order.
- **VOICE**: shows only while the melody plays on Dragonfly duo: which of the duo's MELODY sounds plays it.

## VARIATION

Ratchets, jumps and feel: four columns of four settings. Advanced mode.

`T1` to `T4` pick the column the knobs turn, which is lit; the knobs turn its settings from the top, `blue` to `orange`. On this page a turn shows no tip: click a knob to see its tip (even with tips off).

| Knob | `T1` vary | `T2` vary more | `T3` feel | `T4` feel more |
| --- | --- | --- | --- | --- |
| `blue` | **RATCHET** | **RATCHET TYPE** | **ACCENT** | **ACCENT ON** |
| `ochre` | **OCT JUMP** | **JUMP WAY** | **WANDER** | **REACH** |
| `grey` | **HUMANISE** | **CLIMB** | **GROOVE** | **LONGEST** |
| `orange` | **ROLL** | | **STACK** | |

- **RATCHET**: how often a note gets a ratchet, 0% to 50%.
- **RATCHET TYPE**: what a ratchet does, drawn as note bars: mute note, x2, x3, x4 (quick repeats), x2 arp, x3 arp (repeats that climb the chord), or a mix (mute or x2, x2 or x3, x3 or x4: each step picks one). Turn on for the same nine on the melody only, marked with a lilac M. A ratchet's hits never come closer than 60 ms, so at faster tempos a step plays fewer of them rather than a blur.
- **OCT JUMP**: how often a note jumps an octave or two, 0% to 100%.
- **JUMP WAY**: which way, drawn as an arrow: up or down one or two octaves, either way, one or two up or down, or any. Turn on for the same on the melody only.
- **HUMANISE**: loosens timing and loudness, like a person playing. 0%: exact.
- **ROLL**: a dice. Turn right for a new roll of which steps ratchet, mute and jump (and which notes CHORD HITS, ACCENT and GROOVE pick); turn left to go back through the last 16 rolls. The pattern repeats the same way until you roll again.
- **CLIMB**: off, up 2, 3 or 4, down 2, 3 or 4. Each time round, the bass and melody move a note up (or down) the scale, for that many rounds, then back.
- **ACCENT**: makes some notes louder and the rest softer, 0% (all even) to 100%.
- **ACCENT ON**: which notes are loud: beats, offbeats, every 3, every 2 or random. Beats and offbeats follow the [time signature](#time-signature).
- **WANDER**: how often a melody note steps off the chord to a nearby note in the key, 0% to 100%.
- **REACH**: how far a wandering note can step: up to 1 to 4 notes of the scale.
- **GROOVE**: how often a melody note lasts longer, 0% to 100%, the melody resting under it.
- **LONGEST**: how long a grooved note lasts: 2, 4 or 8 steps.
- **STACK**: how many chord notes the melody plays at once: 1, 2 or 3.

![The VARIATION page, the vary column lit](manual/variation.png)

## AUTOMAGIC

Chords that play themselves. With magic on, Anchor Arp makes its own chord loop of 2 to 16 bars, in a key and style, while the tape plays (or on its own clock with PLAY on arp). It needs no other pack.

**Turn magic on**: hold `shift`, turn `orange` to the **magic** tab (grey while magic is off), and, still holding `shift`, click `blue` (or press `T1`). The foot shows **magic on** lit. Do the same to turn it off. It works in simple mode too.

| Knob | AUTOMAGIC | `shift` |
| --- | --- | --- |
| `blue` | **KEY** | **PROGRESSION** |
| `ochre` | **BARS** | **CHORD LENGTH** |
| `grey` | **STYLE** | **CHORDS** (click: random chords) |
| `orange` | **EVOLVE** | page |

- **KEY**: the key of the chords, shown as A or Am. Turn it to change key; click it to switch between major and minor. Either opens the key box, which closes with orange's click or after 4 seconds.
- **BARS**: the loop, 2 to 16 bars, counted from the tape's start.
- **STYLE**: the chords' flavour, their progression and colour: pop, anthem, dreamy, synth, trance, dark, epic, house, neo soul, indie, lofi, drone, blues, gospel. Each plays in major or minor.
- **EVOLVE**: how much the loop changes as it plays, drawn as a small knob of five stages, each adding to the one before: off; open (the chord opens up through the loop); build (density, ratchets and jumps build toward the last bar); lift (the key lifts a tone from the halfway bar); home (the last bar turns back to the start).
- **PROGRESSION**: the loop's four chords as numerals ("I V vi IV"): the style's own first, then 16 common progressions. For random chords in your key, hold shift and click grey: a small dice shows before the numerals, and each click rolls new ones. Turning PROGRESSION goes back to the list, where you left it.
- **CHORD LENGTH** (shift + BARS): how long each chord plays: 1 bar, 2 bars or 4 bars. BARS 4 at 2 bars each gives two chords in the loop. A loop always keeps two chords or more.

While it plays, the foot shows the loop's chords as discs (the one playing lit), a dot for each bar, and an arrow on a lifted bar or the turn home. Before the tape plays it says "play the tape:" with the chords it will play.

- **A chord held while magic plays** swaps that bar's chord only, lit orange at the foot; the loop counts on underneath.
- **A chord in the key box** sets the key: with the box open, play a chord of three notes or more and KEY takes its key (the box says so in green). While the box is open the keys set the key and play nothing; a chord played at any other time never changes the key.
- Magic reads the tape's place from the base: an older base says "needs base 71 or later".

![AUTOMAGIC playing, with the key box open after a turn of KEY](manual/automagic.png)

### TIMING

Advanced, magic on: `shift`, turn `orange` to the **timing** tab, let go

When the chord changes: **bar** (on the bar line), **push** (an eighth early, into the next bar's chord) or **split** (the loop's last bar played as two chords, half each, leading home). Turn `orange` to set it; click `orange` to close.

## MORPH

MAIN, turn `orange`

One knob from calm (-10) to wild (+10), in half steps; 0 plays the settings as they stand. Turn left for thinner, softer, longer notes, and right for busier, harder, shorter notes.

- MORPH moves the melody's notes, accent, ratchets, octave jumps, wander, groove and humanise together. To the left each falls towards nothing (the melody never quite goes silent); to the right each rises part of the way to its top.
- How far each one rises depends on the preset's kind: driving, glitchy, groovy or dreamy. The twelve presets at the top of the list have a MORPH of their own, and some change their bass pattern near the ends (gallop's wild end opens the bass so the melody fills the gaps).
- Wild caps ratchets and octave jumps at 60% (more only if you set them higher), shortens notes by one length at most and never below 50%, and from +5 now and then plays the bass's fifth or octave instead of its root.
- MORPH changes what plays, not the settings: the pages still show the values as you set them.
- A preset doesn't change MORPH. Click it to go back to 0.

## The mixer

MAIN, `shift` + click `blue` (simple and advanced)

Two columns, **bass** and **melody**, each with a level and a mute.

- Turn `blue` for the bass's level and `ochre` for the melody's: 0 to 10, with the middle (5) as played. The value reads "played", or the change in velocity, -50 to +50.
- Click `blue` or `ochre` to mute that layer or bring it back. One layer can be muted at a time.
- Click `orange` to close.

On Dragonfly duo the level is also the duo's volume for that layer, so the mixer is a real level there: 0 is a quarter, 5 unchanged, 10 a quarter louder. On any other synth it sets the velocity only.

A muted layer sends no notes and lights nothing in the views.

![The mixer](manual/mixer.png)

## Hold

MAIN, turn `ochre`

- **off**: plays while keys are held.
- **hold**: every key adds to the chord, until you clear it.
- **latch**: the chord keeps playing after you let go; the next chord you hold replaces it. One key pressed alone moves the latched chord so that its root is on that key (transpose). Let go of some keys while others stay down, and the chord follows your hand when the next key goes down.
- **chord** (advanced): plays while any key is down, then lets go of the whole chord.
- **toggle** (advanced): a key adds its note; press it again to take it out.

Simple mode turns through off, hold and latch only. A setting already on chord or toggle keeps it until HOLD is turned.

### Quantise

Advanced: `shift`, turn `orange` to the **timing** tab (magic off), let go

On hold and latch, with a chord playing, the keys you press wait for the next **step** (the default), **beat** or **bar** and are taken together, so a live chord change lands in time and the pattern carries on rather than restarting (unless PATTERN RESET is on chord). **off** takes them at once. Turn `orange` to set it; click `orange` to close. Simple mode always waits for the next beat.

## Time signature

Advanced: `shift`, turn `orange` to the **time sig** tab, let go

Anchor Arp's own bar: 4/4 (the default), 3/4, 5/4, 6/8 or 7/8. Turn `orange` to set it; click `orange` to close.

- AUTOMAGIC's chord changes and bar count, TIMING's push and split, QUANTISE's beat and bar, PATTERN RESET's bars and ACCENT ON's beats follow it.
- When STEPS makes exactly one bar, it goes along: 16 steps at 1/16 in 4/4 become 12 in 3/4 or 6/8, 20 in 5/4 and 14 in 7/8. Any other STEPS stays.
- Presets don't set it.

![The time sig box](manual/timesig.png)

## RANDOM

MAIN, click `blue`

A click of **PRESET** rolls a new pattern within musical bounds: the bass pattern and length; the melody's shape, notes, length, nudge, wander, reach, climb and stack; ratchets, jumps, humanise and their types; accent and groove; and a new roll. PRESET shows "random*" until you turn it. Click again for another.

RANDOM keeps HOLD, the sounds, the mute, CHORD HITS, the time signature and AUTOMAGIC. Everything else it doesn't roll goes back to the init preset's (eighths, 8 steps), with MORPH at 0 and both levels as played. A muted layer keeps its own settings.

In simple mode, a click while PRESET shows a `*` puts the hidden settings back instead ([Hidden settings in simple mode](#hidden-settings-in-simple-mode)).

## User slots

Four slots, **user 1** to **user 4**, after the last preset on **PRESET**'s turn.

**Save**: hold `shift`, turn `orange` to the **save** tab, and let go. The box opens on the first empty slot. Turn `blue` to pick the slot and click `blue` to save; any other click cancels. A slot in use says "slot in use: saving replaces it".

**Recall**: turn **PRESET** past the last preset to the slot. An empty one reads "user 2 empty" and changes nothing.

A slot keeps every setting, the roll, the octave the chord was played in, and which of Dragonfly duo's BASS and MELODY sounds the two layers played. Recalling it asks Dragonfly for those sounds again. Dragonfly's own knobs (its brightness, balance and so on) aren't kept.

![The save box](manual/save.png)

## Extra sounds and drums

BASS or MELODY, turn `orange`

Each layer can play on its own sound: **this** (the sound you're on), **synth 1** to **synth 8**, or **drum 1** to **drum 8**. Record the bass and the melody on separate tracks by muting one layer in the [mixer](#the-mixer).

- **On a drum sound**, the `grey` knob is **DRUM** in OCTAVE's place: the drum key the layer plays, F to E over two octaves. The bass defaults to the kick (low F), the melody to the hat (low C#); the melody's far left, "as played", folds its notes onto the drum keys. Click `grey` to go back to the default.
- An older base can't play extra sounds: the foot says "extra sounds need a newer base".
- A drum sound whose engine comes from a pack can't play as an extra sound: the foot says "this drum engine can't play here". Use a stock kit, or play that drum sound itself.
- If the unit drops notes, the foot says how many were lost ("3 lost: the unit is busy").

## With Dragonfly

Play Anchor Arp on a synth sound that runs **Dragonfly duo** (Dragonfly's two-sound engine) and the two layers play two sounds: bass notes play the duo's **BASS** sound, melody notes its **MELODY** sound.

- On BASS and MELODY, `shift` + `grey` is **VOICE**: which duo sound plays that layer, by name. It shows only while the layer plays on Dragonfly duo. The bass's VOICE steps through the duo's bass sounds, the melody's through the others.
- The [mixer](#the-mixer)'s levels are Dragonfly duo's volumes for the two layers.
- A muted layer's notes don't reach Dragonfly.
- [User slots](#user-slots) keep and restore the duo's sounds for both layers.

On any other Dragonfly preset, Dragonfly still hears which note is bass and which is melody, and which are ratchets and jumps. Any other engine plays Anchor Arp as usual.

## The views

MAIN, `shift` + click `grey`

The scene under the header. Each click steps to the next: morph, lights, city, fireworks, lanes. The bass always lights warm (amber, orange, red) and the melody cool (cyan, violet, blue).

- **morph**: the MORPH knob, big in the middle, pulsing on the beat. Rings of dots either side light outward as far as MORPH has taken each thing it moves, blue to the calm side, orange to the wild. A stave either side flashes each note on the line for its height: the bass on the left, the melody on the right.
- **lights**: three strings of fairy lights between trees on a starry night. The bass lights the far string; the melody lights the middle string inside the chord and the near one above it. A ratchet sparkles its neighbours; an octave jump flashes the whole string.
- **city**: a skyline over a river, with a Ferris wheel and boats. A note lights a window at the height of its pitch; a ratchet lights the windows beside it; a jump flashes the boats and the wheel.
- **fireworks**: each note sends up a rocket at the place of its pitch: a slow, heavy peony for the bass, a quick starburst for the melody. Ratchets crackle, jumps make willows, and a dense run ends in a finale. MORPH sets how fast they fly.
- **lanes**: the steps as two rows, the bass (**B**, amber) above the melody (**M**, lilac). A bar's height is the note, its width the length; ratchets and jumps are green, mutes dark red. A line under the rows is the playhead.

With no chord held, a C major chord stands in, so the pattern shows before you play.

![The morph view](manual/morph.png)
![The lights view](manual/lights.png)
![The city view](manual/city.png)
![The fireworks view](manual/fireworks.png)
![The lanes view](manual/lanes.png)

## The keys

| Press | What it does |
| --- | --- |
| any key but the last | A chord note. The bass takes the low notes, the melody walks them all. |
| the last key (top E) | Clear: lets go of held and latched notes. |
| the octave arrows | The playing chord moves with them. |
| `stop` | Stops the arp, on any screen. |
| `help` | Help on or off. |
| `shift` + `help` | The first-run guide again. |
| `shift` + `T1` to `T4` | On MAIN and AUTOMAGIC: the foot's four clicks. |
| `T1` to `T4` | On VARIATION: the column the knobs turn. |

Stopping the tape lets go of a held or latched chord too, when no key is down.

## Tips and help

**Tips**: with the arp stopped, turning a knob shows a box with what it does, for 2.5 seconds. It goes when you press a key or click a knob. Tips don't show while the arp plays; the first time you miss one, a reminder says so when it stops. MORPH's tip shows once per power-on. Turn tips on or off on MAIN with `shift` + click `orange`.

**Help**: press `help`. Keys stop playing while help is up: press one, or turn a knob, to see what it does. For a knob, the last line says where it is now and whether that is the preset's value. Press `help` again to leave.

![Help for RATE](manual/help.png)

### The first-run guide

A new install shows four steps, each waiting until you've done it: hold a chord; turn `blue` to another preset; turn HOLD to latch and let go; turn magic on and play the tape. Then it suggests advanced mode. Press `help` to skip it, and `shift` + `help` to see it again.

## The presets

MAIN, turn `blue`

A preset sets the pattern, the shape, the variation and the feel. It doesn't change HOLD, MORPH, the mixer, the sounds, CHORD HITS, the time signature or AUTOMAGIC. Each preset has its own roll, so it always plays the same way until you roll.

The knob turns through ten strong, different presets first (init, nitecity, acid, house, munich, bloom, ladder, stutter, gallop, orchard), then the rest, then the four user slots.

| Group | Presets |
| --- | --- |
| Start | init |
| EDM | trance, uplift, pump, rolling, house, garage, techno, acid, bigroom, pluck, stutter, hard, psy, deep |
| Synth-pop | octave, pedal, gallop, neon, chime, robot, poly 12, offbeat, dream, hop |
| Electronic pioneers | kling, europa, eins, pocket, oxygen, solstice, fields, laser |
| Classic synth | munich, railway, catwalk, dataluv, basildon, factory, upstairs |
| Modern electronic | kids, crystal, rainbow, orchard, flicker, nitecity, sadbot |
| Feel | ladder (climbs the scale), shuffle (swung, held notes), bloom (two-note chords that wander), bounce (punched offbeats), drift (strays and sinks) |

> The names only hint at the records that inspired them.

## Saved

Anchor Arp keeps its settings, roll, view, mode and tips in its own folder, which disk mode doesn't show; the user slots are kept beside them. They are the same for every tape. Settings from earlier versions load as they were.
