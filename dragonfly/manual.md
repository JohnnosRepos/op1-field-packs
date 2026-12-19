# Dragonfly suite

Dragonfly suite 1.0 is a pack for the OP-1 Field: three instruments in one file, made for arpeggios.

- **Dragonfly**: a synth engine with 277 presets in 29 genres.
- **dfly fx**: an effect, a train of four wagons (drive, chorus, delay, reverb) that Dragonfly sets to suit each preset.
- **dragonfly duo**: a lean engine for Anchor Arp that plays two of Dragonfly's sounds at once, one for the bass notes and one for the melody notes, at about half the processor's work.

> **Recommended: Anchor Arp.** Anchor Arp is a companion arpeggiator pack, installed from the same install page. It plays a chord you hold as a band would, a bass and a melody, and is deeply integrated with Dragonfly suite: it tells Dragonfly and dragonfly duo which notes are bass, melody, ratchets and jumps, and where its loop stands, so their sounds move with the pattern. Dragonfly suite plays fine without it, but we recommend both together. See [Anchor Arp's manual](../anchorarp/manual.md).

> **Recommended: dfly fx, loaded by hand.** dfly fx is integrated with the suite too: Dragonfly sets its four wagons to suit each preset. The unit doesn't load it for you yet, so add it to each sound yourself: on the sound, hold `shift`, press `T3`, pick **dfly fx**, then save the sound so it stays. We hope a future update will load it automatically.

A **pack** is a file of custom firmware extensions that open-field loads at start. The **base** (`base.pack`) is the shared pack every other pack needs. An **engine** is what a synth sound plays (the unit's own are FM, string and so on). Dragonfly suite changes no place of the firmware: all three parts appear in the unit's own lists, beside the stock engines and effects.

![Dragonfly's page](manual/page.png)

## What it needs

- OP-1 Field OS 1.7.3 with open-field.
- The base, version 65 or later. Install the current base from the install page.
- Anchor Arp, the companion arp pack, is optional but recommended. Dragonfly and dragonfly duo play on their own, and read Anchor Arp's notes when it is on the unit (below).

The pack's file is `dragonfly.pack`, and its engines keep the names `dragonfly` and `dragonfly duo`.

## Dragonfly, the synth

### Turn it on

1. On a synth sound, hold `shift` and press `T1`: the unit's list of engines.
2. Pick **dragonfly**.
3. Press `T1`: Dragonfly's page.
4. Play, or start Anchor Arp on the same sound.

After installing, restart the unit twice: the first start writes the sounds, and the sound browser shows them after the second. It then has a **dragonfly** folder with four sounds: **jove pluck**, **acid line**, **midnight disco** and **supersaw**. The sounds need room for themselves plus 20 free sound slots; with fewer free, none are written until there is room.

**The envelope (T2).** Each preset brings its own attack, fall and release, and the unit's envelope on T2 plays on top of it. Set T2 to attack all the way down, sustain all the way up and a long release, and save the sound: every preset then sounds and ends as it was made. The four sounds in the dragonfly folder are set up this way.

### The page

The header names the knobs in their colours and draws their values: a filter scope between **BRIGHTNESS** and **TIMBRE**, which shows the filter's response as LED columns and kicks up with each note. **MORPH** is the large dial in the middle, with the dragonfly as its pointer; either side of it, bars show what MORPH moves on this preset. At the foot, on the pond, are the preset's name (after a blue disc), a star if it is a favourite, its genre, and how many presets the genre holds.

Anchor notes ripple the water and movement notes send the dragonfly flitting. If the sound's effect is not dfly fx, the page says **load dfly fx** at the lower left. If the unit switches the engine off for its cost, the page says **switched off**.

### The knobs

| Knob | Turned | With `shift` |
| --- | --- | --- |
| blue | **PRESET** | **GENRE** |
| ochre | **BRIGHTNESS** | **TIME** |
| grey | **TIMBRE** | **MOVEMENT** |
| orange | **MORPH** | **WIDTH** |

`shift` works while held: let go and the knobs are back on the first row. Every knob but PRESET and GENRE plays the preset as made in the middle, and does the same thing on every preset.

- **PRESET** steps through the presets of a genre. Past a genre's last preset it runs on into the next genre's first, and back into the previous genre's last. It stops at the very last preset. Back from the very first preset it goes into your favourites.
- **GENRE** (`shift` + blue) jumps to the first preset of the next or previous genre. While `shift` is held, the pond shows only the genre, in blue.
- **BRIGHTNESS**: darker to the left, brighter to the right. It moves the cutoff (down three octaves at the left end, up two and a half at the right), the filter envelope's reach, and on FM presets the FM depth. The loudness stays close to the middle's.
- **TIMBRE**: the sound's character. Right adds resonance, detune, a narrower pulse, a later place in a wavetable, a little fold and a deeper FM pair. Left takes them away: rounder and plainer.
- **MORPH**: one knob that moves several settings at once, set differently for each preset. Right goes towards brighter, harder, wider or longer; left towards darker, softer, tighter or shorter. Its dial lights from the middle, and the dragonfly turns with it, its wings cool to the left and warm to the right.
- **TIME** (`shift` + ochre): the whole note shorter or longer (attack, fall and release together, about three times either way). The drawing shows the note's rise and fall.
- **MOVEMENT** (`shift` + grey): how much the sound moves on its own. Left of the middle the preset's vibrato, filter LFO, pulse-width wander and analogue drift fade to none. Right of it they grow to three times, and a slow filter sweep, a little vibrato and a gentle tremolo join in. The drawing is a slow wave that deepens.
- **WIDTH** (`shift` + orange): mono at the left end, the preset's own width in the middle, about twice as wide at the right. The bass stays in the middle at any width, and dfly fx follows it.

#### The anchor arp genre's knobs

On the presets of the **anchor arp** genre, the same knobs are arp controls, and the page names them so:

| Knob | Turned | With `shift` |
| --- | --- | --- |
| blue | **PRESET** | **GENRE** |
| ochre | **CUTOFF** | **SWEEP** |
| grey | **RESONANCE** | **ACCENT** |
| orange | **MORPH** | **PAN** |

- **CUTOFF**: the filter, three octaves either way.
- **RESONANCE**: the filter's peak, from none to full.
- **SWEEP**: how far the filter opens over four of Anchor Arp's loops and closes over the next four. Without Anchor Arp it follows an eight-bar clock of its own.
- **ACCENT**: a squelch on Anchor Arp's ratchets, their repeats and octave jumps. Without Anchor Arp, hard key presses take half of it.
- **PAN**: mono in the middle. Right of the middle a share of the notes ping-pong across the field in steps; left of it a share land at random places. How far you turn sets the share. Anchor Arp's anchor notes stay in the middle.

![The shift row](manual/shift.png)

### Clicks, favourites and each preset's tweaks

A click is a press and release of a knob without turning it.

- **Click blue**: the preset in or out of your favourites. A star shows by its name. Favourites are kept on the unit (in Dragonfly's own folder), not in the sound, so they are the same on every Dragonfly sound. Dragonfly starts with none marked. Once you mark one, a **favourites** genre comes first in the list (`shift` + `blue` all the way left, or back past the very first preset).
- **Click ochre, grey or orange**: that knob back to the middle, the preset as made. Hold `shift` while clicking for the shift row's knob.
- **Each preset keeps its tweaks.** When you leave a preset, Dragonfly remembers where its knobs stood, and they come back when you pick it again. A preset you never tweaked opens with every knob in the middle. The memory is kept on the unit for all Dragonfly sounds.

### Genres and presets

`shift` + blue walks the genres in this order:

- **favourites**: your marked presets, in the order of the genres. With none marked, the pond says **none yet**.
- **flagship**: the best of Dragonfly. A Dragonfly sound that has just picked the engine starts on its first preset.
- **anchor arp**: made for Anchor Arp, with the arp controls above.
- Styles of music: **synthwave**, **house**, **techno**, **trance**, **sidechain** (sounds that pump with the tempo), **bass music**, **hip hop**, **pop**, **kosmische**.
- Kinds of sound: **lush pads**, **strings**, **instruments**, **voices**, **ambient**.
- Classic synths, one genre each: **mini**, **two six**, **obie**, **cs eighty**, **ms twenty**, **prophecy**, **jove**, **poly six**, **june**, **one o one**, **fm seven**, **cz phase**, **vector**.

The names only hint at the instruments and artists they nod to. Inside, the voice has two or three oscillators (or three or five detuned saws, an FM pair, a synced pair, a ring modulator, or a pair of wavetable oscillators scanning eight banks), a sub, noise, a pitch envelope, sample and hold, a wavefolder, a warm saturation, and a resonant filter that blends low-pass, band-pass and high-pass. Each preset uses what it needs; there is no knob for these.

When the unit is busy, new notes play lean: without their heaviest extras (three saws for five, no wavetable layer) and with a release of at most about 0.6 seconds. Everything else is as made.

The unit's own envelope, play mode, glide, effects and LFOs all work on Dragonfly as on any engine. An LFO aimed at a knob moves its drawing on the page as you hear it.

### With Anchor Arp

Anchor Arp tells Dragonfly which of its notes is which (anchor, movement, ratchet, octave jump) and where its loop stands. While it plays, the page says **anchor arp** at the right of the header, with the loop's steps beside it.

- Each preset's **split** voices the two layers apart: anchor notes come out rounder, longer and with more sub, movement notes brighter and shorter. It is the preset's own; no knob turns it.
- On the anchor arp genre, **SWEEP**, **ACCENT** and **PAN** follow Anchor Arp's loop and notes, as above.

Notes you play yourself play the preset as usual.

## dfly fx, the effect

> **Renamed.** In the first 1.0 download this effect was called **dragonfly fx**. Sounds saved with it play dry until you pick **dfly fx** on `T3` again and save the sound.

dfly fx is in the unit's effect list: on a sound, hold `shift` and press `T3`, and pick it. It is a train of four wagons, in the order the sound passes through them: **drive**, **chorus**, a **ping-pong delay** in time with the tempo, and **reverb**. At its lowest a wagon is out of the train and the sound passes it untouched.

| Knob | Turned | With `shift` |
| --- | --- | --- |
| blue | **CHORUS**: a stereo chorus | **SPEED**: the chorus's speed, slow and lush to a fast warble |
| ochre | **DELAY**: the ping-pong echo | **TIME**: the echo's note length, from 1/16 to 1/2 (T triplet, D dotted), shown in its ring |
| grey | **REVERB**: the reverb | **DRIVE**: a soft clip |
| orange | **MIX**: the whole train drier or bigger | **TONE**: the whole train darker or brighter |

- **MIX** is the big dial in the middle of the page. In the middle the train plays as the knobs say. Left, every wagon fades out together, fully dry at the end. Right, the train gets wetter and bigger, shaped for the kind of preset: a pad gains a big room and more chorus, a pluck or an arp more echo, a bass more grit. MIX never moves the other knobs; the bars either side of the dial show what it does to each wagon.
- **TONE** tilts everything the train puts out: right brighter and thinner, left darker and warmer.
- The echo's repeats, the room's size and the drive's own tone have no knob: the preset sets them, and MIX moves the repeats and the size.
- **Click a knob**: back to the preset's value. MIX and TONE go back to the middle. Hold `shift` while clicking for the shift row's knob. On a sound that is not Dragonfly, a click puts the knob back to the effect's own start.

The wagons along the foot of the page show the train at work: sparks for drive, a moving wave for chorus, echoes for delay, spreading rings for reverb.

**Dragonfly's preset sets the train.** On a sound that plays Dragonfly with dfly fx, turning the preset knob sets all four wagons, their characters and the echo's time to suit the new preset (for example no reverb on the basses, a big room on the pads, a dotted echo on the plucks), and puts MIX and TONE back in the middle. Picking dfly fx on a Dragonfly sound takes the current preset's settings at once. Tweak the train as you like: saving the sound keeps your tweaks, and loading it again does not undo them. Only turning the preset again resets the train.

dfly fx also works on any other sound and on the master, as a plain effect train. It also works on an fx train wagon, each wagon with its own settings, saved with the train; there it follows no preset. Switched off, its echoes and reverb ring out rather than stopping dead.

![dfly fx's page](manual/fx.png)

## dragonfly duo, the lean engine for Anchor Arp

dragonfly duo plays two of Dragonfly's arp, pluck, bass and bell sounds in one engine: Anchor Arp's bass notes play **BASS**'s sound and its melody notes play **MELODY**'s. It skips Dragonfly's heaviest parts, so it takes about half the processor's work.

### Turn it on

1. On a synth sound, hold `shift` and press `T1`, and pick **dragonfly duo**.
2. Press `T1`: its page, a flooded swamp at night.
3. Start Anchor Arp on the same sound.

After the same two restarts, the sound browser has a **dragonfly duo** folder with four ready-made sounds:

| Sound | BASS | MELODY |
| --- | --- | --- |
| **acid berlin** | acid line | berlin school |
| **reese pluck** | jungle reese | hyper pluck |
| **dub minimal** | dark minimal | dub chord |
| **upright bells** | upright bass | jove bells |

![dragonfly duo's page](manual/duo.png)

### The page

The two sounds' names sit on dark plates under the header: BASS's at the left by a blue disc, MELODY's at the right by an ochre disc. The header holds a **DUO** box (it reads **LINKED** and fills light green when the two parts play one linked sound), the dice in the grey knob's place, and a **MORPH** box that fills orange while MORPH turns.

The swamp shows the values. MORPH is a creeper arch through the trees, with a green glow from its left foot (0) over its crown (the middle) to its right foot (100). The shift row's knobs are vines: SPLIT climbs the left-hand tree, BALANCE and SLIDE hang from the branches, and PAN climbs the right-hand tree. A vine glows while its value moves, then settles.

### The knobs

| Knob | Turned | Clicked | With `shift` | Clicked with `shift` |
| --- | --- | --- | --- | --- |
| blue | **BASS**: the bass part's sound | linked sounds on or off | **SPLIT** | SPLIT to the middle |
| ochre | **MELODY**: the melody part's sound | linked sounds on or off | **BALANCE** | BALANCE to the middle |
| grey | nothing | **the dice** | **SLIDE** | SLIDE off |
| orange | **MORPH** | MORPH to the middle | **PAN** | PAN to the middle |

- **BASS** picks one of 18 bass sounds, and **MELODY** one of 34 melody sounds (arps, plucks, keys and bells). Each stops at the end of its list.
- **MORPH**: Dragonfly's own morph, applied to both sounds at once. It carries brightness and punch too: left is darker and softer, right brighter, with a sharper, harder attack. In the middle both sounds play as made.
- **SPLIT** (`shift` + blue): voices Anchor Arp's two layers apart, as Dragonfly's split does. It also sets which part sits on top: right of the middle the bass, left the melody.
- **BALANCE** (`shift` + ochre): the two parts' levels. In the middle both play as made; left the melody is softer, right the bass, to silence at each end. While Anchor Arp plays the sound, its mixer sets the levels instead (below).
- **SLIDE** (`shift` + grey): acid-style glide. Off at the left. Turning it up makes more of the melody's notes glide from the note before, up to about half of them at the right end. Each slide is short (25 to 50 ms). Small steps slide most; a leap of more than an octave, a ratchet, a repeat or an octave jump never slides. The same notes slide on every pass of a loop. The header shows a bar from the left.
- **PAN** (`shift` + orange): as Dragonfly's PAN. Mono in the middle, ping-pong to the right, random places to the left. With Anchor Arp it moves only the melody's notes, and the bass stays in the middle.

`shift` works while held. Six sounds open SLIDE at their own amount when you pick them (acid line, ratchet acid, night drive, one o one, acid pluck and sub sparkle), and on those the bass part slides too. A saved sound keeps its own SLIDE.

### The dice

**Click grey** to roll the dice: the die beside the click disc tumbles, and the two parts get a fresh pair of sounds that suit each other: a bass and a melody clearly brighter than it, not both long held sounds, and not the same sound twice. About one roll in six gives a linked sound instead. Nothing else changes.

### Linked sounds

A **linked sound** is one sound made to play both parts. There are 26 of them, from **night drive** to **bell bass**.

1. **Click blue or ochre**: both parts take the sound of the knob you clicked, and the DUO box reads **LINKED**.
2. Turn either knob: both parts walk the linked sounds together. The sound you clicked stays as the first place on the list, so you can turn back to it.
3. **Click blue or ochre again**: the knobs go back to the pair they had before.

The next click on the same sound takes you back to the linked sound you were last on.

### With Anchor Arp

Anchor Arp tells dragonfly duo which of its notes are bass and which are melody, so its bass notes play BASS's sound and its melody notes play MELODY's. Notes from the keyboard or another sequencer play BASS's sound.

**The link sign.** At the top of the page, between the DUO box and the dice, the words **anchor arp** show the link:

- dim, with a dim dot, while Anchor Arp is on the unit but not playing;
- lit while it plays;
- the dot flashes white on each note matched to one of Anchor Arp's.

The sign hides while `shift` is held.

**The levels.** While Anchor Arp plays a duo sound, its mixer's bass and melody levels set the two parts' levels. On the shift row, **BALANCE** is dimmed and reads **levels set in** / **anchor arp mixer**, and its vine is hidden. Turning it shows the message **set the levels in anchor arp's mixer** at the foot of the page; it goes when you turn another knob. When Anchor Arp takes a sound, BALANCE is set to the middle, so the sound is level when you play it without Anchor Arp.

**Picking sounds from Anchor Arp.** Anchor Arp can also pick each layer's duo sound from its own page; dragonfly duo takes the sound it asks for at once.

## The help key

Press the unit's help key on any of the three pages for a box of what that page's knobs and clicks do, with the version (**Dragonfly 1.0**, **dfly fx 1.0** or **dragonfly duo 1.0**). Press it again to close the box.

## Without the pack

Sounds saved with Dragonfly, dfly fx or dragonfly duo keep their settings. With open-field but without this pack, the sounds are silent and `T1` says `'dragonfly' is not on this unit` (or `'dragonfly duo'`). Put the pack back and they play again.

> **At your own risk.** open-field changes your unit's firmware. Not made, endorsed or supported by Teenage Engineering.
