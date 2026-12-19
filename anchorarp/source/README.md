# Anchor Arp: source

The source of `anchorarp.pack`, an open-field card pack (base level 5, a held page from base 33).

> **Works best with dragonfly fx.** Anchor Arp on Dragonfly or dragonfly duo sounds its best with dragonfly fx as the sound's effect: on the sound, hold shift, press T3, pick dragonfly fx, then save the sound. A later update may load it for you (see [open-field issue #365](https://github.com/LaP0573/open-field/issues/365)).

| File | What it is |
| --- | --- |
| `arp.h` | The arpeggiator: anchor rhythms, movement shapes, modifiers, presets. No unit code, so the host tests build it as it is. |
| `captions.h` | The words the page shows: values, titles, help. |
| `gfx.h` | Soft-edged shapes and text on the frame's canvas. |
| `font.h` | Inter Regular at five sizes, written by `tools/gen_font.py` (size 16, from version 17, by Loop Repeat's `tools/gen_font_size.swift`; see `Inter-OFL.txt`). |
| `follow.h`, `swlink.h` | The song hold: the chord of a song pack's song by the tape's place (`swlink.h` is its link). No unit code. |
| `anchorarp.cpp` | The sequencer's calls, the knobs and keys, the saved settings and the page. |
| `recipe.json`, `anchorarp_card.s` | The pack's recipe and the card `pack_build.py card` writes from it. |
| `tests/arp_test.cpp` | Host checks of the arpeggiator. |

## Build

You need a checkout of [open-field](https://github.com/LaP0573/open-field) and its toolchain (see its `docs/build.md`).
The recipe names its sources under `mine/anchorarp/` in that checkout:

```bash
mkdir -p ~/open-field/mine/anchorarp && cp -R . ~/open-field/mine/anchorarp/
cd ~/open-field && python3 -I tools/pack_build.py build3 --recipe mine/anchorarp/recipe.json --profile profiles/op1f-1.7.3.json --out out/anchorarp.pack
```

Host tests:

```bash
c++ -std=gnu++11 -O2 -Wall -Werror -o /tmp/arp_test tests/arp_test.cpp && /tmp/arp_test
```

## Notes

- Nothing divides by a variable with `/` or `%` (the pack links no runtime): `aa::udiv`, `gfx::sdiv` do it.
- Nothing copies a struct whole, which could compile to a call of `memcpy` that the base does not offer, or (as MORPH's copies did, 18 Dec 2026) to a word loop that read the wrong values on the unit: `copy_settings` copies the settings a byte at a time.
- The page holds its picture (`op1f_page_hold`) and paints only what changed since the same buffer was last painted.

## The song hold (follows a song pack)

Shift + knob 1 (page 1) is hold; its last value is **song**. With hold on song, no key held and the tape playing, Anchor Arp plays the chord of the song the song pack holds, by where the tape is: the song pack's chosen range starts where the tape does, so the chord moves with the song, section by section, as the parts already recorded play. The anchor takes the chord's low notes (its root and notes); the movement arpeggio, the presets and every other knob work as with held keys.

- A key held leads: the player's chord plays while it is down, then the song's chord returns at the next pulse. With the tape stopped, or past a range that plays once, nothing plays (as with hold off).
- The song pack must have built a song since the unit started (open it once); Anchor Arp reads its link (`songwriter_link`, weakly: without the song pack the hold simply plays nothing), never its page or its files. `tests/arp_test.cpp` checks the tape's frames as pulses, the chord at each moment, the chord changing under a running loop, a key leading and the chord letting go.
- Build: its recipe lists it as a peer that is not needed. Version 12.

## Version 13

The song hold's line at the foot of the page, in both views, says where the song is: "SONG  verse - Am7" while the tape plays inside the range, "play the tape (from the verse)" while it stands, "past the range's end", or what is missing. It reads the sections from the song pack's link version 2, and names the chord from its notes (follow.h: `song_section`, `song_chord_name`; `tests/follow_test.cpp`). With an older the song pack it names the chord only.

## Version 14

When A Sound or M Sound is a drum sound (drum 1-8), the anchor plays the kick (the lowest F) on every note, whatever the chord; the movement's notes still fold onto the drum's 24 keys by octaves. A drum sound that rides a drum engine that sounds, such as dragonfly drums, cannot play as an extra sound (the base refuses it): page 3's EXTRAS column then says "use different drum engine". Pick a stock kit for that drum, or play Dragonfly drums on the drum sound itself.

## Version 16: the journey hold

Hold **journey** makes its own chords while the tape plays. No other pack is needed. You get a loop of 2 to 16 bars, counted from the tape's start, that changes as it goes. Page 4 (click any knob to step through the pages) holds its four settings: **KEY**, **BARS**, **STYLE** and **JOURNEY**. With shift, the first knob is **HOLD** instead of KEY, so you can switch to journey on the same page.

- **STYLE**: twelve progressions, major or minor, each voiced with one of Guitar Player's chord sets. They are pop, anthem, dreamy, synth, trance, dark, epic, house, neosoul, indie, lofi and drone.
- **JOURNEY** (0 to 100): how far the loop travels.
  - From 25 the chord opens up over the loop: root and fifth, then the triad, then the whole chord and its octave.
  - From 50 density, ratchets and jumps build toward the last bar and drop back at the top.
  - From 75, on loops of 8 bars or more, the key lifts a tone from the halfway bar.
  - From 90 the last bar plays a chord that leads back to the start.
- A key held leads, as with song. The page's foot says where the loop is, for example `JOURNEY  bar 3 / 8  -  Am7`, or "play the tape".
- It needs base 71 or later to read the tape's position.
- Settings file version 4 stores six words of settings. A version 3 file still loads, with the journey's settings at their defaults: A, 8 bars, pop, 70.
- With song or journey, a loop the chord starts no longer takes an extra pulse at its start, so its steps now line up with the bars.

Code: `journey.h` (pure, host-tested by `tests/journey_test.cpp`) and the tick in `anchorarp.cpp`.

### Version 16: the light show

The page's scene is now a light show in place of the swamp reeds: three strings of fairy lights at three depths,
hung between silhouetted trees on a starry night (version 17 lights them by layer: see below). Low notes (below 50) lit the far string, notes 50 to 63 the
middle one and 64 and up the near one; along each string there is a bulb for each semitone. Anchor notes light warm
(amber, orange, red, gold) and movement notes cool (cyan, violet, mint, pink, blue). Farther strings are smaller,
higher and dimmer. A hit's bulb blazes and fades over about a second, with a halo and, on the nearer strings, a
wash of colour on the ground. A ratchet's repeats make the neighbouring bulbs sparkle, an octave jump flashes the
whole string, and the held chord glows softly. Shift + the last key still switches to the lanes.

A second scene, the city, comes next with shift + the last key (then fireworks, then the lanes): a skyline at night over a river,
with a Ferris wheel turning once a minute and two boats drifting across. Windows flicker on and off by themselves. A
note lights a window at the height of its pitch (low notes on the low floors, high notes at the top), warm for the
anchor and cool for the movement, and lights the Ferris wheel's gondola for its pitch class. A ratchet lights the
windows beside it, an octave jump flashes the boats and the wheel, and lit windows shimmer in the river.

Pictures of the page are made on a computer with `tests/page_shot.cpp` and `tests/page_shot.js`, and films of a scene
as GIFs with `tests/page_film.js` (see the first lines of each).

### Play (page 4, shift + knob 2)

What the unit's play and stop keys do for the arp, as Simple Looper's play mode:

- **tape+arp** (the default): the tape's play starts the arp on the last chord played, or the journey by the tape's place. The tape's stop ends it.
- **arp**: PLAY on Anchor Arp's page starts the arp alone on its own clock with the tape standing (the last chord played, or the journey from its first bar). PLAY again or STOP ends it. In every option STOP, on any screen, stops the arp (latched chords too).
- **print**: when the tape starts recording, the arp plays for it: the journey once through from its first bar, then it stops while the tape records on. With another hold, the last chord plays until the tape stops.

### Oct Jump on any step

From version 16, Oct Jump can lift (or drop) any step played, not only a ratcheted one, so Ratchet can stay at 0. On journey, Oct Jump plays as set from the first bar; the busier bars add to it.

## Version 17

- **The root in the bass.** An inversion's root plays in the anchor, under the chord: C F A is an F chord, so the anchor plays F; E G C plays C. A chord with no clear root (two notes, a sixth) starts from its lowest note, and a bass note held more than an octave below the rest stays the bass. A new chord's first step waits for the last finger (4 pulses, about 20 ms at 120 BPM, up to 12 while the root is unclear), and the steps after it keep their places. The same chord code as Dragonfly's (`bass_of`, `rebass` in `arp.h`), without its octave move: the anchor stays where the keys are played. The song and journey holds take their chords' roots the same way.
- **No lost downbeat on journey.** When the journey's loop comes round to bar 1, the pattern starts again from its first step. With 5, 7, 9, 11, 13 or 15 steps it used to be mid-pattern there, and bar 1's anchor could be a rest (`journey_wrapped`; `tests/journey_test.cpp` checks every step count from 4 to 16).
- **EVOLVE** (page 4, knob 4, was JOURNEY): five stages, drawn as a small knob with five positions and named: off, open (the chord opens up through the loop), build (the energy builds toward the end), lift (the key lifts a tone from the halfway bar) and home (the last bar turns home). Each adds to the one before, and every stage now does something in loops of any length (lift needed 8 bars, home 4). It keeps the old amount underneath (0, 25, 50, 75, 100), so a saved 70 reads as build and plays as it did. The hold mode is still called journey.
- **CHORD LENGTH** (AUTOMAGIC, shift + ochre, under BARS): 1 bar, 2 bars or 4 bars a chord. Turning right makes chords longer. A loop always keeps two chords or more.
- **HOLD** no longer offers song. A saved song hold still loads and plays, and still shows as song (the values keep their places: song 5, journey 6).
- **Flat keys** read with flats: the key knob and the chord names say Ab, Bb, Eb and Db where the key is written with flats (Ab major: Ab Eb Fm Db), sharps elsewhere (E major: C#m, F# major).
- **A finished print** says `printed: press stop` in green with a ticked disc, size 16. A pack cannot take the tape out of record, so press stop.
- **The fairy lights**: the anchor lights the far string, the movement the middle one inside the chord held and the near one above it. Until 16 only notes below 50 lit the far string, and the keys at octave 0 start at 53.

## Version 18

- **Latch follows a moved chord.** With hold on latch, keys let go while others are still down leave the chord when the next key goes down: hold C E G, move E and G to F and A, and the chord is C F A (played as F, its root in the bass). Keys let go one by one with nothing pressed after them all stay latched, as before. `tests/arp_test.cpp` checks both.
- **EVOLVE shows the knob alone** (17 named the stage beside it), bigger and centred. While the journey plays, the page's foot says what EVOLVE does in the bar playing: `JOURNEY  bar 5 / 8  -  G#m  -  lifted`, or `-  home` on the turnaround.

## Version 19

- **Named pages** (John's tidy-up, 16 Dec 2026): ARP (preset, hold, rate, steps; shift: play, solo, humanize), ANCHOR and MOVE (the same knob for the same job: pattern or amount, length, octave, sound; shift on MOVE: shape, shift; shift + the red knob: the duo's voice), VARY (ratchet, oct jump; shift: their types) and JOURNEY (key, bars, style, evolve; shift: progression, chord length, chords), which is in the clicks' round only while hold is journey. A place with no knob stays empty.
- The page's name is at the foot's right, white, after a dot for each page. The journey's line at the foot drops its "JOURNEY" word.
- Oct A M is two OCTAVE knobs, one on each layer's page; both edit the same saved value as before, so settings and presets load unchanged.
- The extra sounds' state is no longer a column: trouble (an old base, notes lost, dragonfly drums) is a red message at the foot.

## Version 20

- **Shift + the red knob is PAGE on every page** (John, 16 Dec 2026): turning it opens a page picker over the page (the red knob and "page", the page picked large, every page in a row), and letting go of shift takes the page picked. Without turning it, shift shows the shift row as before. The duo's VOICE moved from shift + knob 4 to shift + knob 3 on ANCHOR and MOVE.

## Version 21

- **The page picker shows while shift is held** (John, 16 Dec 2026): a box over the scene, the page still seen round it, with 6 pixels round its contents: a red disc at a fixed place, the page's name after it, and the pages in a row under them (the page in hand white). Turning the red knob changes the page at once; knobs 1 to 3 stay the page's shift row. Shift + knob 4 shows nothing in the header now.

## Version 22

- The red knob's click no longer turns the page (knobs 1 to 3 still do; shift + the red knob picks it). The dots before the page's name at the foot are gone; the name stays.

## Version 23

- **The knobs' clicks turn no page** (John, 16 Dec 2026): shift + the red knob is the only way round. HOLD's click, while hold is journey, goes to the JOURNEY page.

- The first page is called MAIN (was ARP).
- VOICE (shift + knob 3 on ANCHOR and MOVE) shows only while that layer plays on dragonfly duo; otherwise its place is empty.
- VARY: knob 3 is HUMANIZE (moved from MAIN shift), knob 4 is ROLL, drawn as a dice: turn right for a new roll of which steps ratchet and jump (as shift + the key before last), left to go back through the last 16 rolls. The dice face follows the roll.
- The dice never shows the same face twice in a row, turning either way (each roll keeps its face for turning back).
- MAIN shift + knob 3 is PATTERN RESET: never (the default, and what older settings read as), or every 1, 2 or 4 bars, where the pattern starts again from step 1 on the bar line (the tape's bars while it plays, the arp's own count when it plays alone, else counted from when the arp started).
- MAIN: STEPS moved to knob 3 and RATE to knob 4, so PATTERN RESET (shift + knob 3) sits under STEPS.

## Version 24

- Help says the help key closes it (it did; the old "Shift + any key" sign is gone).
- The foot line is size 16 with a mark, as Loop Repeat: orange "!" do this, green tick done, red "!" trouble, white the journey playing. Too long for the room beside the page name: size 13.
- PLAY on print, nothing printed yet: an overlay like the page picker says "waiting to record" beside the record key, its orange dot flashing each half second.
- Printing, the tape screen (where REC and PLAY take the unit) shows a box over it: "printing, bar 3 of 8" with the record key, then "printed: press STOP" with the stop key. A pack cannot stop the tape itself.

## Version 25

- AUTOMAGIC shift + blue is PROGRESSION: the loop's four chords as numerals ("I V vi IV"), the style's own first, then 16 common progressions. While a roll is on, a small dice shows before the numerals; turning PROGRESSION leaves the roll and goes back to the list where it was.
- AUTOMAGIC shift + grey is CHORDS, a dice: its click rolls a new random four in the key (no face twice in a row; each roll replaces the last). Its turn does nothing. The dice is grey until a roll, then white.
- The foot names the loop's chords while it waits: "play the tape: A  E  F#m  D".
- The page picker says what each page does: main play, hold and timing; anchor the low pulse; move notes between the pulse; vary accents and surprises; journey the chords, bar by bar.
- ROLL's help says it rolls the ratchets and jumps, not the chords.
- The arp standing, a knob turned shows a box of what it does (its help, size 16), under the header. It goes 2.5 s after the last turn, at any key, or when the arp plays. Not for the page knob (the picker shows that).
- The layers are named BASS and MELODY on the page (pages, solo, help); the bass is still the anchor in the pattern help and the picker. The melody page's MOVE knob is NOTES. The picker box is as wide as its widest page needs, the same for every page.
- HUMANISE, the UK spelling (John is in the UK).
- Every tip and help text rewritten in plain words (what it does, what turning does, the ends of the range). RT TYPE is RATCHET TYPE, JMP TYPE is JUMP WAY.
- MAIN's shift row shows TIPS on or off in the red knob's place; its click turns them (on at first); kept in anchorarp.bin (bit 8 of the view word, so older files read on).

## Version 26

- Ratchet goes from 0 to 50% (was 100%), and Ratchet Type has six kinds: mute, x2, x3, x4, x2 arp, x3 arp (were 13, mostly mixes). Older settings files and the presets take the nearest plain kind; anchorarp.bin is version 6.
- A shift row's knob turned brings up its tip too; the tip stands in the page picker's place while it shows.
- RATCHET TYPE's value is drawn: note bars, level for x2, x3, x4, rising for the arp kinds; mute a grey bar crossed out.

## Version 27

- The mute ratchet type is called mute note, and RATCHET TYPE shows those words for it.
- Turning the page knob hides a showing tip at once, so the picker is there straight away.

## Version 28

- PATTERN RESET's tip: "Resets the pattern to step 1 every 1, 2 or 4 bars, or never."
- TIMING (JOURNEY's shift row, the red knob's click steps it): when the journey's chord changes. on bar: on the bar line; push: an eighth early, into the next bar's chord; split: the loop's last bar halved, its second half the fifth chord (the fourth if already on the fifth), leading home. A new setting: anchorarp.bin is version 7, 12 words; versions 5 and 6 read with TIMING on bar.
- Clicking TIMING shows its tip (over the picker), as a knob's turn does.

## Version 29

- SHAPE's value is drawn: its first 12 melody notes on a 4-note chord as a contour line (two octaves at most), a dot on the first note, with a clearer name beside it (rand, outward, pinky dn, up 2oct...; long names smaller). The random shapes show one fixed draw.
- Once a power-on: if a knob was turned (or TIMING clicked) while the arp played with tips on, a tip says "Reminder: tips only show when the arp is not playing." when it stops.

## Version 30

- The reminder tip shows for 6 seconds (other tips 2.5).
- Journey is now automagic: HOLD shows "magic", the page is AUTOMAGIC ("magic" on its tab, "chords that play themselves"), and the help says automagic chords / chord loop. Settings and saved files unchanged.

## Version 11 (after published version 10; dev builds 16 to 30 before it)

- KEY has a mode: major or minor (a new setting, FJMinor), shown as A or Am. KEY's click on AUTOMAGIC turns it. STYLE is the flavour only (progression and voicing) and plays in either mode (its degrees through jfix). Files before version 8 with a minor style read with KEY minor, so they sound the same; anchorarp.bin is version 8.
- AUTOMAGIC, the tape stopped: a chord held sets KEY and its mode (A minor from an Am); STYLE stays. A box says the key ("A minor, from the chord held"). While the tape plays a held chord leads, as before.
- Simple and advanced (John): simple shows only MAIN and AUTOMAGIC (with HOLD magic) and no shift row but MAIN's; the presets set the rest, kept as they are. On MAIN with shift held the foot shows both, each a disc in its knob's colour with a ring of ticks, the one in use in a white box: the blue knob's click picks simple, the ochre's advanced. Kept in anchorarp.bin (bit 9 of the view word): files from before read advanced; a new install starts simple.
- Keys (John): the shift + key-before-last seed shortcut is gone (VARY's ROLL does it, with a dice and undo); that key is just a chord note. Views moved from shift + last key to MAIN's shift row: the white knob's click steps lights, city, blocks, lanes, shown at the foot as "view: lights" beside simple and advanced. The last key only clears. Help for both keys updated.
- MAIN, shift: TIPS moved from header slot 4 to the foot, so all four clicks of the row sit there in their knobs' colours: simple, advanced, the view (just its name now), tips on/off. Header slot 4 on MAIN's shift row is empty again.
- AUTOMAGIC (John): a chord held while it plays swaps the bar's chord only; the loop counts on under it (bars, EVOLVE, pattern reset), and the foot's lit disc names the held chord in orange. The foot shows only the chords the loop plays (2 bars: two).
- The key box (19 Dec 2026, John): turning or clicking KEY opens it: the key in full, "Play a chord to set the key.", and a bar with blue's click (major / minor) and orange's (close). While it is up, a chord of three notes or more sets the key and the keys play nothing; it closes on orange's click or 4 s after the last turn or chord. A chord played at any other time never changes the key.
- BASS NOTE (John): BASS's shift row, the blue knob (a slot that was empty): root (as before: C F A plays F under it) or lowest (the bass from the lowest key held: C). A new setting, FBassLow; files from before read root. Advanced only (simple hides the shift rows).
- First-run guide (John): a new install shows four steps in a box, each waiting until it is done (hold a chord; turn the blue knob to another preset; HOLD to latch and let go; HOLD to magic and play the tape), then "Advanced mode opens up a whole new world..." for 10 s. The help key skips it; shift + help plays it again. Bit 10 of the view word: still to do (files from before: no guide).
- DRUM (John): on drum 1-8, BASS's and MELODY's shift row white knob (dragonfly duo's VOICE otherwise) picks the drum key the layer plays, F to E over two octaves: bass default the kick (low F), melody the closed hat (low C#). Until now the melody's notes were folded onto the drum keys. FILE_VERSION 9; older files: the melody on the hat.
- DRUM, MELODY: far left "as played" (the notes folded onto the drum keys, as before); FMDrum 0, keys from 1, default 9 (hat).
- FEEL page (John, after the audit and Futurephonic's Rhythmizer): a new page between VARY and AUTOMAGIC (advanced only). ACCENT (0-100%: the chosen steps louder, the rest softer; shift: ACCENT ON beats, offbeats, every 3, every 2, random), WANDER (0-100%: a melody note steps off the chord to a nearby note of the chord's major or minor scale; shift: REACH 1-4 notes), GROOVE (0-100%: a melody note lasts 2, 4 or 8 steps, shift: LONGEST, the melody resting under it), STACK (1-3 notes: the melody plays the chord's next notes up with it). All default off; presets leave them alone. The rolls (dice) fix which steps each picks, so a pattern repeats until rolled. FILE_VERSION 10 (14 words, 10 of settings); 7-9 files read as before.
- CLIMB (John, from the audit, after Ableton's Transpose): VARY, shift, white knob. off, up 2/3/4, down 2/3/4: each pass of the pattern the bass and melody move a scale note up or down, for that many passes, then back. FILE: 15 words, 11 of settings. Left out from the audit: repeats (no free knob, niche with the tape), transpose latch (too close to latch/chord/toggle to explain), Euclidean labels (cosmetic).
- Latch transpose (John): on HOLD latch, with a chord latched, one key pressed alone (no other key landing within the gather wait) moves the latched chord so its root (or its lowest note on BASS NOTE lowest) is on that key; two or more keys are a new chord, as before. The pattern restarts from step 1 on each, as a new chord does. HOLD's tip says so.
- DRUM's click (shift + white knob's click, on a drum): back to its default, the kick or the hat; the tip shows.
- DRUM moved (John): on a drum, BASS's and MELODY's white knob (no shift) is DRUM in OCTAVE's place (an octave means nothing on a fixed drum key, and "as played" folds the notes onto the drum keys anyway); its click sets the default. Off a drum it is OCTAVE again. The shift row's white knob is dragonfly duo's VOICE only.
- Grey when no effect (John): idle() in anchorarp.cpp: a setting that does nothing for what the others are set to is drawn grey, label and value, and its tip's title adds ": no effect now". Bass off (PATTERN off, or SOLO melody): its length, octave, sound, drum, BASS NOTE. Melody off (NOTES 0%, or SOLO bass): its length, octave, sound, drum, SHIFT, SHAPE, WANDER, REACH, GROOVE, LONGEST, STACK. On one drum key: BASS NOTE; SHAPE, WANDER, REACH, STACK. Kinds at 0: RATCHET TYPE, JUMP WAY, ACCENT ON, REACH, LONGEST. CLIMB when neither layer has a pitch. Grey, not hidden: the knob keeps its place and still turns.
- A grey setting's tip says why, in orange on its last line (idle_why): e.g. "SOLO (MAIN, shift) is melody." (John could not tell why BASS was grey.)
- Muted cell (John): while SOLO mutes a layer, a cell like the page tab, left of it, says "bass muted" or "melody muted" in orange, on every page; the foot's line stops short of it.
- Magic in the picker (John): magic is no longer a HOLD value. The AUTOMAGIC page is always in the picker (its tab grey while off); shift + the red knob's click on it turns magic on (FHold = magic, the keys' HOLD kept in FHoldKeys) or off (FHold back to it). The foot, shift held there, shows "magic on" or "magic off" (blue click). HOLD turns off..toggle; grey while magic is on (it turns the kept one). Magic's knobs grey while it is off. Guide step 4 says how. Old files on magic: magic on, HOLD off.
- VARIATION page (John): VARY and FEEL are one page (page 3; FEEL's page 4 is no longer in the round). Four rows: vary, vary more (VARY's shift row), feel, feel more (FEEL's shift row); the one the knobs turn is large on a faint band, the rest small and grey, a line between VARY's and FEEL's. A click, plain or with shift, picks the row (blue first .. red fourth); the foot shows the rows with shift, else the row's name beside the tab (taking turns with a muted cell). With shift, knobs 1-3 still turn the active row; red is the picker.

## Version 20 (V2.0)

Released as **V2.0**. Version numbers are reworked for clarity: the pack's version is ten times its release (20 is 2.0, 21 is 2.1), since the catalog takes whole numbers only. It is not a downgrade: 20 comes after the last release, 10, and after this README's dev builds 11 to 19, so units on any of those are offered it as an update. (Dev builds 21 to 30 above are older than it, despite their numbers.)
- Values redrawn (John, 17 Dec): a swung RATE shows the rate with "swing N" small under it; JUMP WAY an arrow and the octaves; bass PATTERN its sixteen steps beside its number; CLIMB a stair of its rounds; LENGTH from 100% in steps; NUDGE "3 late" / "2 early"; REACH "up to 2".
- A swung RATE takes turns (John, 17 Dec): "swing 62" then "1/16", 1.5 s each, a turn of the knob showing the swing first.
- **Values that take turns** (John, 17 Dec 2026): a swung RATE ("swing 62", then "1/16") and HOLD with magic on (the keys' hold, then "magic" in white), 1.5 s each. Any knob turn or click shows the first part at once, and the turns start again 1.5 s after the last touch; the magic page's TIMING and muted cells follow the same rule. The amounts' types do not take turns: VARIATION's rows show them already.
- **VARIATION's foot** shows the page's tab alone (the lit band says which row is in use); shift still shows the four rows' clicks.
- **Presets carry FEEL and CLIMB** (John, 17 Dec 2026): `kPresetFeel` in `arp.h` holds each preset's accent, wander, groove, stack and climb, so loading a preset sets them (until now one preset's feel stayed on into the next), and a changed one shows "*". Feel added to trance, uplift, house, garage, techno, acid, chime, poly 12, dream, railway and crystal. Five new presets built on it: ladder, shuffle, bloom, bounce, drift (52 in all).
- **Preset names written out**: bigroom, solstice, basildon, upstairs (were bigrm, solstic, basildn, upstair). The in-joke names stay (John).
- **Styles**: "neo soul" (was neosoul); house gets its own voicings (ninths, an eleventh on V), apart from lofi; two new styles, blues (I IV I V, sixths, a seventh on V) and gospel (IV iii vi ii, 7sus4 on V).
- **Preset order** (John, 17 Dec 2026): PRESET's knob turns through `kPresetOrder` (`arp.h`), ten strong and different ones first: init, nitecity, acid, house, munich, bloom, ladder, stutter, gallop, apple. Each preset keeps its number, so saved settings and each preset's roll are unchanged.
- **TIME SIG** (John, 17 Dec 2026; `FMeter` in the code): Anchor Arp's own bar, on its own (no other pack needed, no firmware change): it is the first extra tab of the page picker in advanced mode (19 Dec 2026, John: no longer the grey click): turn red past the last page, let go of shift, and its picker opens over the scene (an orange knob with the five round it), the orange knob turns it, any click closes it: 4/4 (the default, and every older file's), 3/4, 5/4, 6/8, 7/8 (`FMeter`, `meter_pulses` in `arp.h`). The automagic's chord changes and bar count, TIMING's push (an eighth early) and split (half the bar), and PATTERN RESET's bar lines follow it; steps, rate, accent and groove count steps, as before. Presets do not set it. Turning it takes STEPS along when STEPS made exactly one bar of the old time sig at the rate's step (16 at 1/16 in 4/4 becomes 12 in 3/4 and 6/8, 20 in 5/4, 14 in 7/8); any other STEPS stays (`meter_turn`). ACCENT's beats and offbeats follow it in 6/8 (every 6 steps) and 7/8 (4, 4 and 6 steps, 2+2+3 eighths), the offbeat halfway through each beat; x/4 as before. No code of hooligan333's meter (github.com/hooligan333/open-field-meter, MIT) is in Anchor Arp, but the meters offered follow its lead: thanks to hooligan333.
- **SAVE in the picker** (19 Dec 2026, John): the picker's last tab, SAVE (both modes, any page): turn red past the last page, let go of shift, and the save box opens (blue turns the slot, blue's click saves, any other click closes it); the foot no longer has a save cell; its blue cell is the mixer instead (shift + blue's click).
- **TIMING's picker** (John, 17 Dec 2026): on the magic page, the grey knob's click (plain or with shift) opens a picker like TIME SIG's on MAIN: the blue knob turns bar, push, split; any click closes it. Its foot cell shows the grey click's disc and lights while the picker is open. (Until now shift + the grey click stepped through them.)
- **VELOCITY per layer** (John, 17 Dec 2026, after Arpeggio Lab): BASS VEL (VARIATION's vary more row, the red knob) and MELODY VEL (its feel more row, the red knob): as played (the default), as played -50 to +50, or fixed at 40, 60, 80, 100 or 127 (`FAVel`, `FMVel`, `layer_velocity` in `arp.h`). As played, the melody stays a little under the bass, as before. Presets do not set them. anchorarp.bin is version 11 (16 words); a version 10 file loads with both as played. Shift + the red knob on VARIATION still turns the page.
- **PATTERN RESET on chord**: its new last value, "chord", takes the pattern back to step 1 on every key put down while it plays, as Arpeggio Lab's retrig.
- **RATCHET TYPE mixed and melody only** (John, 17 Dec 2026, after Arpeggio Lab): RATCHET TYPE adds mute or x2, x2 or x3 and x3 or x4 (each ratcheted step picks one), then all nine again on the melody only; JUMP WAY's nine ways come again on the melody only too (`kRTypeBase`, `kJTypeBase`). Melody-only is drawn with a lilac M.
- **RANDOM**: a plain click on PRESET (MAIN's blue knob) rolls the bass pattern and length, the melody's shape, density, length, nudge, wander, climb and stack, the variation and the feel, within musical bounds, and a new ROLL (`randomise` in `arp.h`). A layer SOLO leaves out keeps its settings. Rate, steps, hold, sounds, magic and velocity stay. PRESET shows "random*" until it is turned.
- **A colour per layer**: the bass amber, the melody lilac, in the lanes view (its rows now B and M; ratchets and jumps green, mutes dark red), the BASS and MELODY page names, and the melody-only M. The scenes already lit the bass warm and the melody cool.
- **MORPH** (John, 17 Dec 2026, after Dragonfly's MORPH): MAIN's red knob (as in Dragonfly) and its own page after magic (simple mode too; the knob big in the middle, three rings of dots each side clipped top and bottom like parentheses, cool left, warm right). One knob from calm (-10) to wild (+10), 0 as the settings stand: left, density, accent, ratchet, oct jump, wander, groove and humanise each fall in proportion to nothing; right, each rises a part of the way to its top, the part set by the preset's kind (driving, glitchy, groovy, dreamy: `kMorphKind`, `kMorphW`, `with_morph` in `arp.h`). Only the engine's copy moves (`set_live`); the pages keep showing the settings as set. Kept in anchorarp.bin; a preset does not change it. On MAIN, RATE moved to the grey knob (its click is still TIME SIG's picker) and STEPS to the shift row's grey knob; PATTERN RESET is on the BASS page's shift row.
- **MORPH view: the notes flash the bands** (John, 18 Dec 2026): six bands behind the knob, the bass the outer three in its warm colours, the melody the inner three in its cool ones, flashed by each note and fading in 0.4 s; the rings' dots no longer pulse with the beat (the knob still does). Not yet tested on the unit.
- **MORPH's wild end, gentler** (John, 18 Dec 2026: +10 played too many very short notes): wild cuts a layer's length by one step at most (was two) and never below 50% (a length already shorter stays as set), and raises ratchets to 60% at most (more only if set so). Calm is as before. Not yet tested on the unit.
- **MORPH heard as nothing, fixed** (18 Dec 2026): the unit's log showed the settings as the knobs set them were right, but the engine's copy of the seven settings MORPH moves read 0 or full whatever the knob. Its copy was made with a struct copy, which compiles to a word loop through an index register; MORPH's three copies (the engine's, the steps shown, the MORPH view's rings) now go a byte at a time with `copy_settings`, as every other copy of the settings. Not yet tested on the unit.
- **Diagnostic: the seven settings watched** (18 Dec 2026, not for release): the unit's log showed the engine's copy of the seven settings MORPH moves stuck at 0 after MORPH went to -10, at every MORPH value after, which host tests do not reproduce. A log line (tagged anchorarp, "set changed in ...") now names the part of the frame in which any of the seven settings as the knobs set them changes: between frames, the knobs, the clicks or the rest of the frame (at most 60 lines). Take it out before a release.
- **MORPH is a view** (John, 18 Dec 2026): its own page is gone from the picker; the knob big in the middle is now the first view (shift + the grey click steps morph, lights, city, blocks, lanes; a new install starts on it). The knob pulses on the beat of the clock (once a second when it is not running) and flashes for a quarter of a second as MORPH turns. Five rings of dots each side, one for each thing MORPH moves: notes, ratchet, oct jump, wander and feel (accent, groove and humanise); a ring lights from the middle line outwards, on the side the knob is turned (blue left, orange right), as far as that setting has gone of the way MORPH takes it at that end of the knob, so a setting MORPH leaves alone (a preset with none of it, or a value already at its floor) stays dark. Names stand at the ends of the lines, the lit side's in the knob's colour. Not tested on the unit.
- **MORPH, velocity and length** (John, 17 Dec 2026, after testing all 52 presets at five positions): for every preset, calm plays softer (up to 3 steps of the layer's VELOCITY, when it is as played; a fixed one stays) and longer (up to 2 lengths, never to hold; a hold stays), wild harder (up to 2 steps) and shorter (up to 2 lengths). The glitchy and dreamy presets' jump shares are lower (wild no longer sends three in four notes up or down an octave).
- **MORPH presets** (John, 17 Dec 2026): the twelve presets at the top of the list (init, nitecity, acid, house, munich, bloom, ladder, stutter, gallop, apple, trance, deep) have a MORPH of their own (`kMorphSets` in `arp.h`): their own shares for the seven settings, and for some a bass pattern for the calm end (-4 or below) and the wild end (+4 or above), e.g. gallop's wild end opens the bass so the melody fills the gaps. The rest use their kind's. Set from the five-position test (every preset at -10, -5, 0, +5, +10, counting melody and bass notes, ratchets and jumps in 64 steps) and not yet by ear.
- MORPH view, 18 Dec 2026 (John): no MORPH dial in the header while the MORPH view shows (the view's knob is the one);
  no number on the view's knob, but ticks at the middle and both ends; the pointer glides to the value (a third of the
  way each frame). MORPH now turns in half steps, 40 clicks from -10 to +10 (`aa::kMorphMid` 20, 41 values; captions
  read "+3.5"); the saved file is version 12, and a version 11 file's whole step is doubled on load.
- MORPH view, 18 Dec 2026 (John: still no sign of each note): a stave of five dim lines either side of the knob; each
  note flashes the line for its height (below C3, to D#5 and up): the bass on the left stave in warm colours, the melody on the right in cool ones,
  fading in 0.4 s, beside the bands' flash.
  Then (John: it lit at random): the line is the note's height within its own part's last 12 notes (lowest the
  bottom line, highest the top), not fixed octaves; a new note halves the rest of its stave at once.
- Ratchets by tempo, 18 Dec 2026 (John: ratchets sounded bad around 120 bpm): a ratchet's hits are never closer than
  60 ms (`kRatchetMinUs`); at the tempo now (the tick's microseconds a pulse, `Engine::pulse_us`) a step plays fewer
  hits, x4 to x3 to x2 or one note. A 1/16 at 120 bpm: x2 at most (62 ms), and none above 125 bpm; x3 at 83 bpm and below, x4 at 62 and below.
- MORPH's wild end moves the bass, 18 Dec 2026 (John: the bass barely changed on wild; wander stays off it): from +5,
  now and then an anchor note off the bar's first step plays the root's fifth (the octave where the chord's fifth is
  flat) or the octave above instead, 10% at +5 to 35% at +10; calm and the middle as before. Over all 52 presets with
  C-E-G held: G in the bass 1% of notes before, 11% at +5 and 21% at +10.
- MORPH view, 18 Dec 2026 (John): the rings lose their names (notes, ratchet, oct jump, wander, feel); calm and wild stay.
- MORPH view, 18 Dec 2026 (John: the lanes must read clearly): a stave lights only its newest note and blinks (gone in about 0.15 s), the lit line thicker; "anchor" and "movement" under the staves.
- MORPH view, 18 Dec 2026 (John: high notes at +10 never flashed the movement stave): the staves and bands fade before the frame's new notes are lit, not after, so a note is painted at full brightness (a slow frame had faded a new flash below its thick, bright form at once).
- Muted layers light nothing, 18 Dec 2026 (from John's video: bass solo, melody muted): a layer solo'd out makes no light in any view; before, the movement stave flashed 17 times in 7 s, and the lights' mid and near strings glowed, for melody notes that made no sound.
- Lights view, 18 Dec 2026 (John: not many bass lights): the bass's bulb is its pitch within its last 12 notes' range, along the whole far string (by pitch class, a root and its octaves shared two or three bulbs), also lighting its two neighbours a little; the far string, the bass's alone, has larger, brighter bulbs.
- Wild octave jumps, 18 Dec 2026 (John: the bass leapt from C1 to C4 at +10 on acid): from above 0, the anchor jumps one octave at most (was up to two, so C1 to C4), and the jump amount rises to 60% at most (more only if set so).
- Blocks view, 18 Dec 2026 (John: an octave up lit the same windows): a note's floor is now its absolute height, six octaves (C1 to C7) over the 11 floors the buildings have (a floor to about six semitones). Before, four semitones a floor from F#1 with a ceiling of floor 12: every note from about C4 up looked for the nearest to a floor no building has and lit the one tallest top. (page_shot stage 195.)
- MUTE, 18 Dec 2026 (John: "is solo better named mute? none, bass, melody"): SOLO is now MUTE, with none, bass, melody naming the layer left out. The stored values swap (old solo bass = mute melody), and the file is version 13; older files are converted on load. Help lines and the greyed-knob tips now say "muted". Presets never set it. (page_shot stages 196, 197.)
- Layers strip, 18 Dec 2026 (John: show muted and playing sounds on every view, not in the header): a small strip on lights, lanes, city, blocks (top left of the scene) and MORPH (bottom left): "bass synth 2", "melody this", each with a dot that lights on that layer's notes; a muted layer reads "muted" in grey. Lanes moved down 16 px to make room.
- Layers strip on MORPH: hidden while shift is held (the shift foot's cells use that row; John, 14:36).
- Layers strip names (14:39, John): a layer on dragonfly duo shows the duo sound's own name ("bass midnight disco"); otherwise "this", "synth n" or "drum n". page_shot has a stand-in duo link for the preview.
- MORPH view knob under RATE (John, 18 Dec 2026: "under the 1/16"): the big knob and its bands are centred under the RATE column (x 300), and 20 px lower so they clear its value; the right stave is shorter (to the screen's edge); the anchor and movement names sit 6 px higher.
- (18 Dec 2026, John: "should these be renamed bass and melody?") the duo page, its help, its knob names (recipe, card) and the MORPH view's two stave names say bass and melody, as MUTE and the layers strip do; the code names (anchor, move, DAnchor, DMove, the link fields) are unchanged.
- (18 Dec 2026, John) the footer's four clicks (MAIN shift: simple, advanced, view, tips; magic; VARIATION's rows) also work from T1 to T4 (keys 6 to 9) with shift held, taken only where a footer is up; the knob clicks still work. Untried on the unit.
- (18 Dec 2026, John) correction: the MORPH knob stays in the middle (not under RATE). The glow bands that reach up behind the header are no longer cut off by it: the view paints the whole screen, the bands, then the header's words over them.
- (18 Dec 2026, John) the MORPH view's pulse bands are drawn as four quarter discs (big_disc): gfx::fill holds a shape to 120 by 140 pixels and the bigger bands were cut off on the right and at the foot.
- (18 Dec 2026, John) A VOICE steps the duo's basses and M VOICE its other sounds (the duo link says where they split, duolink.h 88 bytes; an older Dragonfly steps all 58).
- (18 Dec 2026, John) with tips on, MAIN's MORPH knob's tip shows once a power-on (the first turn) and for 6 s, not 2.5; later turns show nothing.
- (18 Dec 2026, John) with a tip showing, the orange knob's click (unshifted) sends it away (not the key's offer, which asks).
- (18 Dec 2026, John) the layers strip drops the word "this" (it tells nothing, least of all in simple mode): the light and "bass" or "melody", and a name only for a duo sound or another sound.
- (18 Dec 2026, John) a new view, fireworks (VIEW_FIREWORKS, last in the view click's cycle): a note sends up a rocket at the x of its pitch; a bass note a slow heavy peony (two rings of fat warm sparks that droop, tails), a melody note a quick cool starburst (spokes and glitter), higher and smaller; skyline and water at the foot; a jump flashes the sky. Shell state is fire/fire_hit/fire_fade; the foot label shows "fireworks" without "view".
- (18 Dec 2026, John) the view click skips blocks: lights, city, fireworks, lanes, morph. The blocks view is gone (18 Dec 2026, John: unused); a saved one opens on the lights.
- (18 Dec 2026, John) the MORPH view's label sits below the knob (there is room), and is hidden while shift is held.
- (18 Dec 2026, John: MORPH -10 gave no sounds on pluck) with_morph: the calm end thins the density but never below a quarter of the preset's (at least 1), so a melody-only preset still plays; every other field still falls to nothing. arp_test updated.
- (18 Dec 2026, John) two presets that were company names renamed: o2 -> oxygen, apple -> orchard (index 29 and 43, so saved presets keep their numbers). Both fit the header (96 and 101 px with the "*"; the font width test is page_shot.cpp name_width).
- (18 Dec 2026) Views: lights and city glows are now added to the sky behind them (they were dark discs: a "black glow"); lights get fireflies and melody glow spreading to neighbours; city gets whole-floor light, fewer idle windows, quay cars and a plane; fireworks get willows (jump), crackles (ratchet), smoke haze and shimmering reflections.
- (18 Dec 2026) Fireworks: a finale (four shells across at once) after a dense run of notes, with a pause after; MORPH sets how fast they fly (shells 0.6x at -10 to 1.5x at +10) and how much smoke is left.
- User slots (18 Dec 2026, John: "save this combo so I can always recall it"): four, user 1 to 4, after the last preset on PRESET's turn, kept in their own file (aauser.bin). Shift + click PRESET (MAIN's blue shift click; simple and advanced are now one toggle on the ochre shift click) opens the save box (the look of copy+paste's count box): turn blue to pick the slot, click blue to save, any other click cancels. A slot keeps every setting, the roll's seed, the octave the chord was in (the unit's octave buttons counted from power-on: recall moves the playing chord by the difference, the buttons' own readout stays), and what Dragonfly duo plays on the two layers' sounds (BASS and MELODY choice, a linked sound too); turning PRESET to the slot gives them back and asks Dragonfly again. Dragonfly's own knobs (brightness, balance and so on) are not kept yet.

- QUANTISE (18 Dec 2026, John: a live chord change was hard to land exactly): on latch and hold, with a chord playing, keys pressed or let go wait for the next step, beat or bar and are taken together (a whole chord is in for its first step; a lone key is still latch's transpose). Simple mode always waits for the beat (a quarter note). Advanced mode: the page picker's TIMING tab (turn red past the last page, then let go of shift) opens a box, turned with the orange knob, to set QUANTISE (step, beat, bar, off), or magic's TIMING (bar, push, split) under magic.
- CHORD HITS (19 Dec 2026, John: "a knob for how many of the melody's hits are chords"): a share of the melody's steps, fixed by the roll as GROOVE's are, plays the chord's next two notes with it (up to three at once), whatever STACK says (`FChordHit`, `stack_k` in `arp.h`). It has MUTE's place on MAIN's shift row (second knob; MUTE is in the mixer now): in simple mode five stops (none, a quarter, half, most, all) drawn as four cells, a single note or a stacked chord, in advanced mode 0..100% in 5% steps (old files read 0). Presets leave it alone.
- **Simple mode's HOLD** (19 Dec 2026, John): turns through off, hold and latch only; chord, toggle and song stay in advanced mode (a setting that already holds one keeps it until HOLD is turned, then it reads latch).
- **The mixer on the link** (19 Dec 2026, John): `anchorarp_link` grows to 112 bytes with `level_bass` and `level_melody` (FAVel and FMVel plus one, 0 unwritten). Dragonfly duo follows them as its volume for each layer (5 as played is unity; 0 is a quarter, 10 is 125%; a fixed velocity is unity), so the mixer is a real level there and not only a velocity. Other synths get the velocity only.
- MIXER (19 Dec 2026, John: "simple mode could have a mixer ... for mute and levels"): both modes: on MAIN, shift + the blue knob's click (the foot's blue cell) opens a box with two columns, bass and melody. Blue turns the bass's level and ochre the melody's (velocity, 0 to 10 with 5 as played, a fixed velocity reads as 5); a click mutes that layer or brings it back (one layer muted at a time); the orange click closes it. It takes over BASS VEL, MELODY VEL and MUTE, which no longer have knobs.
- **A knob's click** (19 Dec 2026, John: on europa a click on RATE read "1/8*"): a click now puts the setting back to the loaded preset's own value. The preset's fields use `kPreset` and FEEL uses `kPresetFeel`, the same values the page's `*` compares with, so the `*` goes away. Settings that no preset holds (HOLD, the journey's, the sounds and so on) still go back to the general default.
