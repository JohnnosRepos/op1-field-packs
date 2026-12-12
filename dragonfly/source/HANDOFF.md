# Dragonfly: where the work stands (2026-12-12)

## Measured on the unit (logs of 2026-12-10)
- Sound: about 30,000 cycles a voice on average, peaks 47,000 to 61,000, 17 to 31% of renders over the 32,000 declared. Not switched off, but too close.
- Page: 5.4 ms a frame on average, up to 37 ms (Anchor Arp: about 0.01 ms).

## Done since (in this folder, not yet built or tried on the unit)
- Page: held (op1f_page_hold): the header is painted only when a value changes, the name only when the preset changes, the swamp about 15 times a second; the dragonfly is drawn with plain lines instead of smoothed shapes.
- Sound, first pass: the filter, drive, fold, noise and level work from locals, one loop for each combination of switches; the input scale is folded into the oscillator gains; level, declick, contour and pan are one gain ramped per 16 samples; one oscillator loop for each wave. Every preset's loudness is within 3% of before; all host tests pass.
- Measured on a Blackfin simulator (GCC 8 for bf707, the pack's own flags; it reads higher than the unit, so compare runs with each other): 39,047 → 30,930 cycles a render on average across the 72 presets, peak 54,988 → 45,651.

- Sound, second pass (2026-12-12): no division loops left in a block (a table reciprocal, recip31, in place of udiv:
  about 30 cycles in place of 900; note_of and the wobble's rate use it too); every inner loop is a function of its own
  (inlined into render they ran about a quarter slower: the Blackfin has eight data registers); one pass per
  oscillator (two or three in one pass spilled to the stack); the saw's edge smoothing found by one rarely-true test;
  the sub square carried with its sign; the fold and noise in a pass of their own, only for the presets that use them;
  the output by the Blackfin's saturating shift (full 32-bit, no clamp); a mono output path when pan is in the middle.
  Simulator: 22,230 average and 33,426 peak with pan in use (serene growl: fold, drive and 4 poles); 20,993 average with
  pan in the middle. From the start: 39,047 → 22,230 average (-43%), 54,988 → 33,426 peak (-39%).
  Same sound: every preset, mono and panned, within 68 dB of the earlier version sample by sample; host tests pass;
  Blackfin and ARM builds clean with no runtime calls; the Blackfin-only instructions checked against the portable code.
- The .pack now builds in this workspace (the Blackfin compiler built here is linked as open-field's toolchain), so
  packs can be built and checked here before going to the Mac.

## Measured on the unit after the speed work (logs of 2026-12-12, 471,519 renders)
- Sound: 21,800 cycles on average (was about 30,000), peak 38,242 (was 47,000 to 61,000), 472 renders over 32,000 (0.1%).
- Declared cost set to 40,000 (the cap; peak and a tenth would be 42,000). Page frame call: 1.5 to 4.2 ms on average, 3.5 ms
  at the least while the page is up, rare peaks of 12 to 34 ms (the page's first paint): still the next thing to trim.

## Step 2 done (2026-12-12): Cutoff, Resonance, Morph, knob graphics, page layout
- Tone is CUTOFF; Snap is RESONANCE (middle = the preset's own, 2x either way); Colour is MORPH: a table kMorphs (one row of
  twelve changes for each preset, written by tools/gen_presets.py: the lead axis its old colour knob, plus the preset's
  character (pluck, pad, bass, FM, acid), a few by hand: supersaw, acid line, fm bell, serene growl, wobbles, chips).
  Far right = the numbers in the table, far left the mirror; the middle is the preset as made (tested).
  To change one preset's morph: edit HAND in gen_presets.py (or its rules), run gen_presets.py, rebuild.
- Page: header 72 px high with the knobs drawn (preset number, group, name; filter curve for cutoff and resonance; LED ring for
  morph; split as two bars apart; sweep as a ramp; accent as hits; pan as a marker on a line); the swamp now takes the
  middle; the dragonfly flies at the height of the note's pitch, beats faster for a brighter sound, and its wings are cool,
  violet or warm with morph.
- Tests: every morph plays at both ends, no clipping, audible, level within bounds. The page code has no divisions.
- Retuned after listening (2026-12-12): poly glass, chorus pluck, ring modular, pro bass, autobahnish, radio waves and the
  short plucks had too little change. Plucks now also add fold and drive on the right (from 0, so the left stays clean);
  the left goes half as far as the right; each morph has level trims at both ends (lvr, lvl in kMorphs, kept in
  tools/morph_trims.txt; to measure again: DF_LEVELS=tools/morph_levels.txt /tmp/df_test, then DF_TRIM=1 python3
  tools/gen_presets.py > presets.h, a few times). Page: the preset's name in place of its number; the morph ring glows
  part way to the next light so every step shows; accent's three bars all grow.
- Earlier note: the morphs are by rule and have not all been heard: tune the ones that disappoint (list them after listening).
  The LED ring does not pulse (the header is repainted only when a value changes).

## Next (step 3 and on are below)
- (done 2026-12-12, see above) On the unit: play the heavy presets (serene growl, acid fold, prophecy sync, sync lead, serene pluck, hyper pluck,
  patch cord bass, future pluck), save the logs from the open-field page in Chrome, and send them. Then set the recipe's
  `cycles` from them (peak and a tenth, at most 40,000) and check the page's frame time.
- Left for later if needed: the filter is now most of the cost (about 100 cycles a sample with 4 poles, panned).

## After the speed work: MORPH (agreed 2026-12-10)
- Colour becomes MORPH, a Yamaha Super Knob-style macro: one knob moving several of the sound's settings together,
  each with its own amount and direction set by the preset (cutoff, resonance, filter envelope, detune/spread, pulse
  width, FM depth, fold, drive, wobble, decay...). Middle = the preset as made; right morphs one way, left another
  (e.g. darker and softer). Worked out once a block, so it costs next to nothing.
- 72 morphs to design, one for each preset (examples agreed in chat: supersaw tight pluck to big lead; acid line
  cutoff, resonance and drive climbing together; fm bell soft mallet to glassy bell; serene growl fold, wobble and drive
  building).
- With MORPH in, Snap (green, page 1) becomes RESONANCE (agreed 2026-12-10): middle = the preset's resonance, either side
  less or more. Split, Accent and Sweep stay (they follow Anchor Arp's notes and loop; MORPH can't).
- Tone is renamed CUTOFF (agreed 2026-12-10): page 1 becomes Preset | Cutoff | Resonance | Morph.
- Rule for the morphs (agreed): Cutoff and Resonance own the filter; MORPH mostly moves everything else (detune/spread,
  width, FM, fold, drive, wobble, envelope shape and decay, sub, noise) and touches the cutoff only a little, where a
  morph needs it. They add together, so they never fight.
- Reeds now have brown bulrush heads on two stalks in three (done, in dragonfly.cpp).

## Step 3 done (2026-12-12): wave mode (wavetables) [Opus]
- tools/gen_wavetables.py writes wavetables.h: 8 banks (basic, vowel, reso, organ, digital, sync, fold, glass) x 8
  frames x 256 points (+1 guard), at three band widths (96, 32, 8 harmonics; levels switch at 687 Hz and 2062 Hz, so
  every harmonic folds back above 22 kHz at 88.2 kHz). Each frame set to the same RMS, under full scale. ~100 KB of
  the pack (151 KB now; the loader allows 16 MB).
- synth.h: mode MWave. w1 = bank, pw = place (0..100; MORPH's pw moves it), fmi = the filter envelope's push along the
  bank (100: the whole bank), pwm = slow wander (+-30%), wob also scans it (+-50%) as well as the cutoff. Osc 2 reads
  the same bank at semi2/det2, mixed by mix2. wt_loop: 4 reads, blend frames then points, one pass an oscillator.
- 8 presets (72..79, appended so saved sounds keep their numbers): wave two (pioneers), vowel arp, glass scan,
  sync table, fold scan bass, organ table, wobble table, basic scan. Levels from the test, morph trims converged.
- Simulator: wave presets 21,700..28,400 a block; the peak (33,758) is still hyper pluck's, unchanged.
- Not heard on the unit yet. Weak morph: wave two (0.72); adjust its HAND entry if it sounds too subtle.

## Step 4 done (2026-12-12): kinds, eras and 49 more presets [Sonnet]
- Presets now 129, sorted by kind (bass, lead, pluck, arp, pad, keys, bell, fx) then era (classic, pioneers, modern);
  the page shows "pluck - classic" under the name. `Preset.cat` is new; `group` is the era. The order of the old
  presets changed (the user has no saves). tools/gen_presets.py holds the CAT table for the old ones; new ones say cat=.
- New: bass 5, pluck 6, arp 8, lead 5, pad 7, keys 8, bell 4, fx 6. Eight use wave mode (wave seq, wave lead, glass pad,
  vowel pad, evolve pad, pipe organ, chime table, robot voice). Wave two moved to place 22 (so MORPH has room below).
- Levels: the test prints a "level a-> b" suggestion for every preset; only the NEW presets take it (the old ones were
  tuned by ear and stay). Morph trims for old presets are as they were.
- Simulator peak 33,741 (serene growl; grind bass was cut to a 2-pole filter, no fold, to stay under it).
- Not heard on the unit yet. Weakest morphs: tempo wobble (0.63), kosmische (0.75), grind bass (0.79), pipe organ (0.80).

## Wavetable layers (2026-12-12) [Sonnet]
- Preset fields lb, lmix, lpos, lsemi: a wavetable layer (bank, share 0..100 with 0 = none, place, semitones above) added
  to the buffer after the oscillators in every mode except wave. Phase in Voice.pl (took a spare word). Place = lpos +
  slow wander (shared pwm phase) + the filter envelope's push (a quarter of the bank).
- 24 older presets use it (LAYER in tools/gen_presets.py): pads, strings, keys, plucks, brass. Levels were re-set so the
  middle is as loud as before (ratio 0.98..1.02); morph trims retuned for those only; chorus pluck's morph narrowed.
- Cost: about +7,000 cycles a block for a layered preset (more than the 3,000..4,000 guessed). Peak 33,816 still
  serene growl's; wurly 31,177 and lemon magic 30,848 are the heaviest layered ones. Unheard on the unit.

## Short plucks spread out (2026-12-12) [Sonnet]
- Measured every preset on one note (C4): 38 fell 20 dB in under 200 ms and about 20 of them in 10..25 ms, clicks with a pitch;
  several pairs matched within 0.5..3 dB across the spectrum (autobahnish ~ gate arp ~ tick arp, hyper pluck ~ pop square ~
  rising zip, future pluck ~ serene pluck, metal stab ~ harpsichord).
- TUNE in tools/gen_presets.py gives 23 of them new decays (tick arp 20 ms to silk pluck 165 ms at -20 dB) and, where they
  shared a wave and cutoff, a different character (pw, sub, a second oscillator, key follow). Levels re-matched by loudness;
  morph trims retuned for those only; hand morphs for hyper pluck, future pluck and harpsichord (the generic pluck morph had
  become weak). The closest pair now (euphoria vs future pluck) is clearly apart. CPU peak unchanged (33,816).

## The longer plan (agreed 2026-12-11)
The model to use is marked on each step: switch this chat's model (model picker) to it; stay in this chat, as its
workspace holds the Blackfin compiler and simulator built for the CPU measurements.
Grow Dragonfly as "the synth that plays Anchor Arp best, with a sound of its own", not a do-everything Serum/Pigments.
In order, a session each:
1. [Opus] Finish the CPU work (done 2026-12-12: 22,230 on the simulator), then read a new log from the unit, set `cycles` [Sonnet].
2. [Sonnet] MORPH (replaces Colour), Cutoff (renamed from Tone), Resonance (replaces Snap); page 1 Preset | Cutoff | Resonance |
   Morph, shift row Split | Sweep | Accent | Pan.
   Knob graphics in place of title + number (said 2026-12-11), like hardware: Preset stays number + name; Cutoff and
   Resonance as one filter curve (slope moves with cutoff, a peak with resonance); Morph a round knob with an LED ring
   that fills and pulses gently; Split two dots (anchor, movement) drifting apart; Sweep a rise-and-fall line over the
   eight loops with a dot at Anchor Arp's place; Accent a spike that grows; Pan a line with a centre mark (pong: dots
   stepping left and right; rand: scattered dots; middle off). The exact number shows for a moment while a knob turns,
   then fades back to the graphic. Drawn only when a value changes (held page), so cheap.
   The preset's name moves into the header, in the Preset slot (name, with its type and a tag small under it; the
   number shows for a moment while turning), freeing the middle (said 2026-12-11): water lower, reeds taller, the
   dragonfly flying over most of the screen, tied to the sound: height follows pitch; wingbeat the rate of notes;
   wings glow brighter as the filter opens; a ratchet or jump makes it dart (a hop and a flash); anchor notes still
   ripple the water, sized by level; it drifts left/right with pan; MORPH shifts its colour a little.
   PAN stays (said 2026-12-11): it places the notes themselves (anchors in the middle via the link); dragonfly fx's
   ping-pong delay only bounces the echoes. Together: notes spread, echoes bouncing, bass solid.
3. [Opus] A small wavetable oscillator (a handful of morphing tables MORPH can scan): the Pigments/Serum flavour, and cheaper
   on the processor than the analogue oscillators.
4. [Sonnet] Bass, lead, pad and pluck presets, with categories shown with the name on the page (e.g. "bass · dark") in place of
   a browser; better stereo inside a voice for supersaws and pads.
   The groups so far (classic, pioneers, modern) are not a fixed list (said 2026-12-11): design the types, genres and
   tags from what the engine does well, using the usual synth ones. Types e.g. bass (sub, acid, reese, FM, wobble),
   lead (sync, supersaw, mono, chip), pluck, keys, bell/mallet, pad, strings/brass, chord stab, arp/sequence, FX (risers,
   zaps, sweeps); genres e.g. synthwave, trance, house, techno, electro, synth-pop, disco, Berlin school, ambient, drum
   and bass, chiptune, lo-fi, hyperpop, trap; character tags e.g. dark, bright, soft, hard, wide, moving. Only what the
   engine does convincingly; no filler.
5. [Opus to design, Sonnet for its presets] dragonfly fx (agreed 2026-12-11), replacing "ready-made sounds with stock effects": an effect of the Dragonfly pack
   in the OP-1's effect list (level 8; it runs once a sound, not once a note, so reverb and delay are affordable),
   train-like with four slots of its own (e.g. chorus/ensemble, ping-pong delay synced to tempo, a light reverb,
   drive or lo-fi). Picked once on T3; from then on Dragonfly's Preset knob sets the four slots to suit each preset
   (op1f_param_set on the pack's own effect ask), and T3 shows the four slots with a knob each for tweaks. If the
   sound's effect is something else (a stock effect or none), Dragonfly plays as it is, dry or through that effect,
   and its page shows a small hint to pick dragonfly fx on T3; picking it later takes the current preset's settings
   at once. Ready-made sounds in the sound list stay part of this step, with dragonfly fx already picked if a sound
   file can name a pack's effect (to check). Check the effect's processing budget (four slots in series).
   Controls (agreed 2026-12-11): the four knobs are each slot's AMOUNT (how much of it: wet mix); shift + knob is its
   CHARACTER, one per effect: chorus/ensemble speed (slow lush .. fast warble), ping-pong delay repeats (one slap ..
   long trail), reverb size (small room .. big hall), drive/lo-fi tone (dark warm .. bright crunchy). The delay's time
   is the preset's, in tempo divisions (1/8, dotted 1/8, 1/16...). The page shows the four slots with their names in
   the knob colours, the character names under shift.
Not doing: reverb/delay inside the engine (it runs a voice at a time, so effects there would run once a note: too
costly; they go in dragonfly fx instead);
a preset pack (saving a sound on the OP-1 already keeps every Dragonfly knob, the preset, tweaks and MORPH, plus its
effects, through reboots); a full Serum-style engine (multiple filters, mod routings: beyond this processor).

## Next project in the Dragonfly suite (agreed 2026-12-11): a chord, bass and riff sequencer [Opus to design, Sonnet after]
After Dragonfly's steps (at least 1 and 2), a new sequencer pack for the OP-1 Field that complements Anchor Arp:
- the conductor: chord progressions (a library by genre, or built with a few keys), bass lines that follow the chord
  (root/fifth/octave, walking, off-beat house/disco) and riffs that fit the chord, all locked to a key and scale, with
  a little seeded variation each loop;
- shares its current chord over a link (as Anchor Arp's anchorarp_link): Anchor Arp gains a mode that follows it, and
  Dragonfly plays all three parts (pad/chord, arp, bass sounds);
- reuse the OP-XY Guitar Player's chord sets, suggested chords, riffs, licks and genres;
- first check in open-field's docs that sequencers on different OP-1 tracks can run at the same time (the conductor
  and follower idea depends on it), and keep it clearly apart from maestro (the link, bass lines, riffs, follow mode).

## Checked 2026-12-11: can two sequencers run at once? (from open-field docs, level 5 and base 59; not tried on the unit)
- No. Each instrument (synth, drum) has its own selected sequencer, and only the active instrument ticks. Sequencers are not per tape track.
- So the conductor (chords/bass/riffs) should be merged into Anchor Arp as a 2-in-1 sequencer, not a separate pack.
- One sequencer can play on up to four other sounds at once ("extra sounds", base 59: op1f_extra_join / op1f_extra_note_on). Plan: arp on the sound you are on, bass/chords on an extra Dragonfly sound. Dragonfly already calls op1f_extra_engine_twice. Extras lose first when the sound block is too costly, so the CPU work (step 1) matters more.
- Chord shared inside one pack: no link needed between conductor and arp.
