<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M48 owner review · Slip Angle

Approved score, revised before implementation on M48a (`e5741b0`). The estimates below preserve the design targets. See the [report](../reports/TF-M48-REPORT.md) for the final mix, render checks and pending listening decisions.

**The hook** is a low A answering the kick, a short C above it and a high E that hangs just long enough to hear its echo cross the stereo field. Keep bringing that rhythm back. In the first break the listener finally hears the chord behind those three notes. After the tape slows down, leave only the high, almost beatless version of that chord. The last drop puts the original bass under it again.

**Review priorities.** The current loader rejects a literal `caption` line. Use the existing comment convention in §4. Three requests need separate demonstrations under current playback rules (Room alongside Hall, Tracker TEMPO, held Fill). §2 specifies exactly what the master would play and how to verify each exception. No proposed change to the sound of existing songs.

## 1. Score and template

**Slip Angle** · 128 BPM, 4/4, A natural minor (root A3, MIDI 57, MINOR), 440 Hz. E rises to 130 over four bars. F returns to 128 over two. **92 bars, 2:52.182 of music, 2:56.182 whole WAV** including the four-second release. One pass, End Stop. The two eight-bar ends stay at 128 for mixing.

Times use 96 ticks per bar, integer BPM at each tick and carried frame remainder, starting at 128. Predicted music length 8,264,739 frames at 48 kHz. Check against `src/engine/arrangement.c:69-107` and `src/engine/wav.c:141-149,245-257` during implementation. Fade occupies the incoming bar. Fill brakes the last quarter of the outgoing one. Neither adds bars.

Each active cell gives the musical part and **sound kind / tool**. **Tr** means Tracker (PHRASE_SOURCE). **K** means the same four kicks, DRUM/Tr. **Hats** means shut sixteenths and offbeat open hat, both DRUM/Tr. **Acid** means the same rolling ANALOG/Tr figure. Root and Drone are TOOL roles on Tracker with no ordinary phrase attacks. Dash means disabled. A muted part is explicitly marked and earns no coverage. Energy runs from 1 (suspension) to 10 (peak).

| Scene | Bars (count) | Start | Energy | T1 kick | T2 hats / percussion | T3 bass | T4 stabs | T5 lead / arp | T6 moving texture | T7 atmosphere | T8 sample / FX | Exit | What changes for the ear |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A · Count in | 1–8 (8) | 0:00.000 | 3 | K | Hats, dry | — | — | — | — | — | — | Cut | The open hat answers each kick. Later passes add a ghost rim on step 05. |
| B · Slip | 9–12 (4) | 0:15.000 | 4 | K | open DRUM/Rings | — | — | — | wood PLUCK/Tumbler | — | falling knocks MEMBRANE/Bouncing Ball | Cut | Two moving accents slip against a fixed quarter. |
| C · Acid | 13–20 (8) | 0:22.500 | 6 | K | Hats, swung | Acid | short ORGAN/Tr | — | glass MALLET/Orrery | — | — | Cut | First low answer, then the filter opens around it. |
| D · Offset | 21–24 (4) | 0:37.500 | 6 | K | ticks NOISE/Life | Acid | — | two-level SAW/Logistic Map | pings SINE/Pendulums | — | chopped snap SAMPLE/Loop | Cut | A cropped snare repeats every half bar in place of the stabs. |
| E · Wind up | 25–36 (12) | 0:45.000 | 6→9 | K | Hats into snare DRUM/Tr | Acid | — | — | wire PLUCK/Spring Chain | — | snaps SAMPLE/Tr then lift NOISE/Tr | Fill | Tempo edges up. Four bars of rising noise and tighter rolls collapse into a brake. |
| F · Open air | 37–44 (8) | 1:07.211 | 2→4 | — | — | — | chords ORGAN/Tr | breath PIPE/Butterfly | droplets TRIANGLE/Rain | sung roots VOICE/Tr Root | mist GRANULAR/Tr | Cut | No kick. The snare becomes a cloud behind a moving chord. |
| G · Return | 45–52 (8) | 1:22.182 | 8 | K | Hats | Acid | ORGAN/Tr | climbing PULSE/Tr + arp | flickers FM/Swarm | bowed fifth ENSEMBLE/Tr Drone | — | Cut | Full kick and bass from beat one. The pad ducks and the lead keeps playing after release. |
| H · Answer | 53–68 (16) | 1:37.182 | 8→9→1 | K | Hats into rim roll DRUM/Tr | Acid, brighter | clipped ORGAN/Tr | learnt CHIP/Markov Learner | bell MALLET/Magnet Pendulum | — | — | Cut | A recognisable answer varies its ending. Echo, a repeated slice, then the deck winds down. |
| I · Still | 69–72 (4) | 2:07.182 | 1 | — | — | — | high triad ORGAN/Tr | — | sparks FM/Fireflies | pure fifth SINE/Tr Drone | — | Fade 1 | Lift +12 and Just Minor expose a quiet, sustained fifth and a pure minor third. |
| J · Sparks | 73–76 (4) | 2:14.682 | 4→7 | — | metallic DRUM/1D Automaton | — | — | falling TRIANGLE/Double Pendulum | clicks MEMBRANE/Sandpile | — | — | Cut | Dry rattles take over the decaying chord without giving away the bass downbeat. |
| K · Lock | 77–84 (8) | 2:22.182 | 10 | K | Hats, bright | Acid | wide SUPERSAW/Tr | falling CHIP/Tr + arp | chase WAVETABLE/Predator-Prey | bowed fifth ENSEMBLE/Tr Drone | — | Cut | The same low riff returns under a faster descending figure and wider stabs. |
| L · Mix out | 85–92 (8) | 2:37.182 | 3 | K | Hats, dry sends | Acid muted | — | — | — | — | — | Stop | Harmony drops away. Eight straight bars let a second record come in. |

### Building blocks the owner can reuse

Base and A are the plain Tracker mix, all eight tracks enabled. Only drums are linked at 00. On a copy, clear ARRANGE from A to play this 92-bar grid directly. A–K capture sounds. L inherits K, enables T1–3 and mutes T3. Each letter starts at the first row shown. Numbers are hex except bars. A dot is an empty cell. The table supersedes the earlier single-row references throughout.

| Row | Scene | Bars | Kick | Hats | Bass | Stabs | Lead | Texture | Pad | FX |
|---|---|---:|---|---|---|---|---|---|---|---|
| 00 | A | 8 | 00 | 10 | . | . | . | . | . | . |
| 01 | B | 4 | 01 | 11 | . | . | . | 50 | . | 70 |
| 02 | C | 8 | 00 | 10 | 20 | 30 | . | 51 | . | . |
| 03 | D | 4 | 01 | 11 | 21 | . | 40 | 50 | . | 70 |
| 04 | E | 8 | 00 | 10 | 20 | . | . | 51 | . | 71 |
| 05 | E continued | 4 | 01 | 12 | 21 | . | . | 50 | . | 72 |
| 06 | F | 8 | . | . | . | 31 | 41 | 51 | 60 | 71 |
| 07 | G | 8 | 00 | 13 | 22 | 32 | 42 | 51 | 60 | . |
| 08 | H | 8 | 00 | 13 | 22 | 30 | 41 | 51 | . | . |
| 09 | H continued | 8 | 00 | 14 | 20 | 33 | 41 | 51 | . | . |
| 0A | I | 4 | . | . | . | 34 | . | 50 | 61 | . |
| 0B | J | 4 | . | 15 | . | . | 40 | 50 | . | . |
| 0C | K | 8 | 00 | 16 | 23 | 32 | 41 | 51 | 60 | . |
| 0D | L | 8 | 00 | 10 | 24 | . | . | . | . | . |

**Chain → phrase key.** Repeat to row length unless specified. 00/01 use kick 00. 10/11 use hat 10, 12 uses rolls 11–14, 13 alternates 15 and 10, 14 follows the rolls with four bars of 15, 15 plays 16 and 16 alternates 16 and 15. 20/21 repeat bass 20. 22/23 alternate 20 and octave 21 in opposite phases and end with 22. 24 leaves space via a sparse 23. 30 uses 30, 31 uses sustained 32, 32 uses displaced 33, 33 puts 31 in bar two among 30s, 34 holds 32. 40/41 repeat answer 41, 42 feeds arp 40. 50/51 use pluck 50, 60/61 use pad 60. 70/71 use snap 70, 72 uses 71 then three blank 72 links. Generators bypass these plain parts. T1–8 own 16 chain/phrase IDs each starting at 00/10/…/70 and eight instruments each starting at 00/08/…/38.

Store optional nonzero `#tf-row <scene> <row>` after order. Seek master and independent clocks on first play and every cue, preserve outgoing clock, and restart moves on entry as at row 00 (§2). Absolute offsets are ambiguous because the enabled mask changes earlier row lengths. Keep harmony on scene time. ARRANGE Start row edits hex 00–FF. Recapture preserves it and the cues. Test actual advancement across E and H, Fill and Fade and plain playback. TF-M49 owns Vary. Keep this one handmade reference and avoid note-specific captions.

- The bass figure repeats every bar. T4 attacks at hex 03 and 0A, A3 then E4. In F and G use Am (2 bars), F (2), Dm (2), Em (2), degrees 0/8/5/7 with qualities MIN/MAJ/MIN/MIN. T4 Follow Chord + Triad creates inversions from each single note in C/F/G/I/K. Use tonic Am in C/I/K and for D3. H plays single notes with Follow Scale, Harmony off and one fast broken chord. I uses A4/C5/E5 on the first stab via Lift and Triad. Stay in 4/4 throughout. An odd bar would break the mix grid just when the beat disappears. Restrict Just Minor to I, then return to 12-TET in J under a percussion-led entrance. The minor triad is 10:12:15 (`src/engine/tuning.c:8-16`).
- Instrument storage has no user name (`src/engine/engine.h:191`). Use the Tut names below in the generator, plain descriptive comments in the distributed file and the walkthrough's slot key. A normal resave drops ordinary comments. The UI can show an engine or matched preset (`src/ui/simple.c:6-15`). Persistent custom labels would require separate scope. Do not use the sample folder field as a label.

## 2. Audible coverage contract

In coverage references C3 means scene C, track 3. In the script index below C5 means scene C, bar 5. Bar numbers below are local and one-based. Step positions and patch IDs use grid hex. In the saved text all numbers are decimal. Each entry is a target for the event and stem tests.

### Sounds, tools and filters

| Kind | Instance | Kind | Instance |
|---|---|---|---|
| SINE | D6 pings, I7 fifth | PULSE | G5 arp |
| SAW | D5 two pitches | TRIANGLE | F6 droplets, J5 reply |
| NOISE | D2 ticks, E8 rise | FM | G6 sparks, I6 glints |
| SAMPLE | E8 snare hit, D8 clip | PLUCK | B6 wood, E6 wire |
| DRUM | A1 kick, A2 hats, E2 snare | WAVETABLE | K6 chase |
| SUPERSAW | K4 stab | ORGAN | C4, F4 chord |
| MALLET | C6 glass, H6 bell | GRANULAR | F8 snap cloud |
| ENSEMBLE | G7, K7 bowed fifth | VOICE | F7 sung roots |
| PIPE | F5 breath | MEMBRANE | B8 knocks, J6 ticks |
| ANALOG | C3 acid | CHIP | H5 answer, K5 arp |

All 19 tools beyond Tracker have a sounding job. Start at default source settings except for the following choices. Trim density by ear before changing the notes.

| Source | Where | Intended pattern or constraint |
|---|---|---|
| PHRASE_SOURCE (Tracker) | A1, A2 through L as scored | One quarter per kick, one shared kit grid. |
| TUMBLER | B6 | One ball, six sides, gravity 900, sixteenth quantisation, short muted wood. |
| BUTTERFLY | F5 | Speed 6, one octave, density 24%, wing bass and twin off, Follow Chord. |
| ORRERY | C6 | Two planets, 2:3, one pickup, spread 2, clipped glass. |
| FIREFLIES | I6 | Four flies, coupling 18, eighth quantisation, chord follow. |
| LIFE | D2 | Draw two separated blinkers centred on columns 2 and 10, Conway, evolve each bar, cap 1. |
| PENDULUMS | D6 | Four bobs, 8-bar cycle, spread 2, damping 65. Cut halfway through the cycle. |
| DOUBLE_PENDULUM | J5 | One pair, 145 degrees, arm ratio 83, cap 3 notes/s. |
| RAIN | F6 | Three stones, 3 drops/s, eighth grid, ripple speed 90, short tails. |
| SWARM | G6 | Eight boids, four zones, one hit/s/zone, eighth grid. |
| RINGS | B2 | One 16-step ring, 4 hits, rotation 2, velocity 72, probability 100, accent 12. |
| LOOP | D8 | Slot 01, Start 0 End 760 per thousand, Trim, half bar, Every Loop, 4 ms edge, 100% chance. The short hit leaves a gap. Count nonzero player output. |
| BOUNCING_BALL | B8 | One ball, synced height 4, restitution 66, re-drop on bar. |
| LOGISTIC | D5 | R 3.200, melody, eighths, one octave. Let the two levels settle. |
| AUTOMATON | J2 | Rule 90, width 15, single seed, wrap, sixteenths, cap 1, metallic hat. |
| SPRING_CHAIN | E6 | Six masses, tension 22, damping 86, pluck every bar at 25%, probe 75%. |
| MAGNET_PENDULUM | H6 | Three magnets, pull 65, friction 53, release every 2 bars, Follow Chord. |
| SANDPILE | J6 | 6×6, centre drops each sixteenth, columns, cap 1. Listen for clusters. |
| PREDATOR_PREY | K6 | Cycle 4 bars, balance 55, noise 8, half speed to stretch the chase over the drop. |
| MARKOV | H5 | Play (IMPROVISE), order 2, temperature 38, window 32, density 82%. Seed as below. |

Seed H5 with four eight-note calls. Each starts with offsets 12, 15, 19, 15, 12, 15 relative to A3. Alternate endings 19, 22 and 17, 15. Repeat gaps 3, 1, 2, 2, 3, 1, 2, 2 sixteenths and velocities 96, 64, 80, 64. Use learn_note and verify 32 observations survive in H's #tf-duet / #tf-memory records (`tools/dialogue.c:27-37`, `src/engine/duet.c:95-105`, `src/engine/song.c:773-793`). No learning during the export.

**Filters** — LP A1 body, HP A2 hats, BP E8 noise, NOTCH G7 strings, LADDER C3 acid. Check the sounding patch at attack and the active filter during its nonzero samples. D8 uses the clip player. E8 supplies independent evidence for SAMPLE. The only PCM dependency is the bundled generated stereo snap `app/samples/01.wav` (150 ms at 24 kHz, `tools/demo.py:9-23`). Use it unchanged, no optional pack or user slot.

### Tracker effects, rules and musical feel

Here lanes are numbered from 1. The first three kit lanes carry closed hat, open hat and rim. Snare uses lane 4. Values in parentheses are decimal file values. Use a separate step for each effect. See `src/engine/engine.c:624-638,666-699,739-759,798-830,897-906` and `src/engine/song.c:484-492`.

| Feature | Sounding example and edit |
|---|---|
| NONE / ALWAYS | A1 phrase 00, steps 00/04/08/0C, no rules. |
| ARP | H4 bar 10 phrase 31 step 03, A3, 37 hex (55), root/+3/+7 across ticks, OFF at 05. No track arp or harmony there. |
| PITCH | C3 phrase 20 step 0E, G2 +40 cents per nonzero tick to A2, OFF at 0F. |
| VOLUME | A2 phrase 10 lane 2 step 0A, subtract 6 per nonzero tick (250), thinning the third open hat. |
| RETRIG | A2 phrase 10 lane 3 step 0D, soft rim every 3 ticks on every fourth pass, no ratchet. |
| CUT | A2 phrase 10 lane 2 step 0E, tick 4, choke the last opening. |
| TEMPO | E2 phrase 14, offset zero, 128 at 00 and 130 at 08 on real hat attacks. Effective in isolated phrase playback only, as explained below. |
| GATE | C3 phrase 20, 4–7 ticks. F8 phrase 70 step 04, gate 54 ticks. |
| CHANCE | A2 phrase 10 lane 3 step 07, 40% rim. Seed 4801 gives expected draws 45, 25, 13, 60, 18, 44, 79, 47 over eight visits (zero-based track 1, phrase 16, lane 2, `src/engine/tools.h:6-10`). |
| EVERY | A2 lane 3 step 0D, A:B = 4:4. Two real RETRIG turns in eight bars. |
| FIRST_PASS / LATER_PASS | A2 lane 3 step 00, one bright rim on entry. Step 05 gets a ghost from pass 2 onward. |
| NO_FILL / ON_FILL | A2 step 0F, lane 1 shut hat normally, lane 4 X4 snare Up when holding Menu + A. Same swap in C/G/K. |
| Ratchets | E2 bars 9–12, phrases 11–14. Snare on 04/0C, then quarters, then eighths, then sixteenths through 0B. X2 Flat at bar 10 step 0C, X3 Down at bar 11 step 0E, X4 Up at bar 12 steps 08–0B. Leave beat four to the brake. H2 repeats the contour on a quieter rim. |

- Keep T1 straight with zero jitter. Set song sixteenth swing 10% in C–E and G–H, T2 override 18%, Timing 4 ms, Velocity 9%, T3 override 6% and zero jitter. T4 inherits swing with 3 ms and 5% variation. K uses T2 12%, 2 ms, 6%. Offbeat accent 8% in C/G/K. A/L stay straight. Avoid depending on swing for free collisions.
- **Follow** Scale C3, Chord F4/F5 and Chord+Scale K6. **Harmony** Triad F4/G4. **Role** Bass D3 octave 2 adds a quarter on chord entry, Root F7 octave 3 retriggers each chord, Drone G7/K7 octave 3 and I7 octave 4 sustains tonic and fifth. Check D3 for overlap at the first kick and use Pump. Roles and arps stay on separate tracks (`src/engine/engine.c:762-796,883-919`).
- **Arpeggiator** G5 Keys / MIDI input. Phrase 40 feeds A4, C5, E5 simultaneously on 00 for 6 ticks. Up-Down, 1/8, one octave, gate 58%, Latch on, New Chord and Accent on. Listen for seven more eighths after release in bar 1. K5 switches to Harmony input on Am, octave 4, Down 1/16, two octaves, gate 42%, Latch off, Accent on. H5 is free of the arp. See `src/engine/arpeggiator.c:33-54,107-140,263-282`.

### Shared modulation and effects

The eight MODS slots apply to all letters, as do both LFOs. LFO 1 is a 64-step triangle and LFO 2 a 12-step sine. Both read musical time (`src/engine/generators.c:254-274,290-319`). The points below identify where to listen most closely. Check every route for changing output and a nonzero target signal.

| Slot | Source → destination | Depth | Listen for |
|---|---|---:|---|
| 1 | LFO 1 → T3 Cutoff | +24 | C3 opens over two bars, then closes. |
| 2 | LFO 2 → T4 Pan | +14 | F4 drifts across the centred vocal. |
| 3 | T6 Spring displacement (Probe) → T6 Pan | +45 | E6 pluck reflections alternate sides. |
| 4 | T6 Magnet bob speed → T6 Room Send | +22 | H6 fast passes leave longer audible tails. |
| 5 | T6 Swarm compactness → T6 Cutoff | −20 | G6 tight clusters darken. |
| 6 | T5 Markov novelty → T5 Delay Send | +25 | H5 unexpected answers echo. |
| 7 | LFO 2 → T8 Grain Pos | +9 | F8 wanders within the snap. |
| 8 | T6 prey population → T6 Wave Pos | +33 | K6 brightens as the high voice grows. |

| Effect | Starting setting and audible location |
|---|---|
| Synced ping-pong delay | BUS_TIME 1/8 Dot (time index 1), Feedback 34, Tone 58, Delay Out 30, Ping-Pong on. C4 sends 23, E8 sends 14, H5 sends 18 before modulation. Listen left then right on E8 and H5. |
| Hall and sends | Hall Size 57, Pre-Delay 18 ms, Damping 58, Decay 29, Reverb Out 27. A1/A2 dry. F4/F5/F7/F8 send 24/28/38/31. G7 and K7 send 15. D8 sends 14 delay and 12 reverb. Room comparison below. |
| Bus Filter | Centre 0. E/H bars 9–12 move positive for high-pass thinning and reset before the downbeat. This is separate from E8 BP (`src/engine/bus.c:109-141`). |
| Pump | T1 Note trigger, mask 68 (T3 + T7), Depth 46%, 1/8 Linear. C3 and G3/G7 recover between kicks. |
| Dynamics ducking | T1 audio key, T6 only (mask 32), amount 20%, attack 4 ms, release 145 ms. B6, H6, K6 clear space independently of Pump. |
| Stereo master | All active letters, judge on G/K. Low −1, Mid +1, High +1 dB, Glue 14, Warmth 12, Compressor on, amount 13 (−13 dBFS), 2:1, attack 12 ms, release 130 ms, manual makeup 4 dB, limiter on. Confirm actual compression above threshold and leave the limiter idle in the delivery mix. |

### Performance pass and arrangement

Moves use zero-based sixteenths from each entrance. Stick points use six ticks per sixteenth. Shared automation restarts at each entrance, position 0, step 0 (`src/engine/bus.c:27-64`, `src/engine/pads.c:32-44`). No scene-specific move addresses. Write complete states at each change, starting neutral at 0. Ranges for held moves end just before the last position shown. The sweep and riser rows give individual control points.

| Local position | Scene / track | Gesture and purpose |
|---|---|---|
| Bar 5–6, ticks 384–576 | C/E/G/H/K T3, also muted L3 | Left FX pad from (−8,0) to (+12,+4), then centre. A small extra cutoff/resonance crest. |
| Bar 7, ticks 576–624 | G/K T5, also F/H T5 | Right pad (+18,+12) then zero. Faster/longer arp in G/K, more echo and space on the pipe and answer in F/H. |
| Bars 9–12, ticks 768–1122 | E8 | Left FX pad steps from (−18,0) to (+32,+5) in small increments every six ticks, then returns at tick 1128. Only E enables T8 this long. |
| Steps 128, 144, 160, 176, 184, 188 | E/H master | Sweep 0, +9, +18, +30, +42, 0. Hold THROW at 184–188 on the kick and roll. Release into E Fill or H's continuing groove. |
| 196–204 | H4 | Mute bit 8 removes a stab at 0A of bar 13. Restore immediately. |
| 208–212 | H master | Solo T1 + T3 (mask 5) for the first beat of bar 14. Restore the upper voices. |
| 220–224 | H master | CRUSH the last beat of bar 14. |
| 232–240 | H master | Repeat 1/16 (3) for two beats. Capture at 232 and verify actual repeated output from 233. |
| 248–250 | H6 | STEER flick (+46,0), then centre to nudge the magnet before the stop. |
| 252–256 | H master | TAPE_STOP during bar 16 beat four, cleared by the next entry. H exit remains Cut. |

The H6 flick uses **step** coordinates (ticks 1488–1500). Save the signed stick axes on #tf-pad2 lanes with the STEER flag only on that flick. Use move for the master states (`src/engine/song.c:648-661`). Only H reaches steps 192–255. No solo or mute move touches L. Arrangement evidence is A→B Cut, E→F Fill, I→J one-bar Fade, E/F incoming ramps, I Lift +12, K captured bank into L Previous and L's scene mute. The format has one whole-order Loop flag and no arrangement in/out markers (`src/engine/engine.h:226-233`, `src/engine/song.c:390-398`). Use the actual D8 sample region and document End Loop for practice.

### Three exceptions to single-pass coverage

1. **Room and Hall** share one song-wide selector. SceneState has sends but no FX bank. The bus runs one tank and a switch clears the old tail (`src/engine/engine.h:213-252`, `src/engine/bus.c:276-285`, `src/engine/master.c:15-30`). Recommend Hall for the master. Audition Room on F4/F7 in a separate in-memory pass with the same sends, verify a wet difference and teach FX → Space → Reverb. Count Room only in that comparison. A switch in the shipped pass would require an additional format/playback feature.
2. **TEMPO** is gated by !arranged and !tempo_lock (`src/engine/engine.c:567-577,902-906`). E's audible acceleration comes from BPM Ramp. In a second test recall E and loop phrase 14 on T2 with A + Start. Assert 128→130→128 and changed hit spacing. Keep that Tracker command out of the master count.
3. **ON_FILL** reads the held flag. Offline WAV sets it false. Arrangement Fill activates tape stop only (`src/engine/engine.c:632-636`, `src/engine/wav.c:235-237`, `src/engine/bus.c:78-87`). Render an additional live-style pass holding Fill from A bar 6 step 0E through 0F. Verify the four attacks replace NO_FILL and restore on release. Do not simulate a button in the distributed WAV.

## 3. Complete caption script

Each line below matches the final file. The prefix and decimal scene ID are hidden. The vertical bar separates the two reading lines. Select the named track on PLAY before visiting SOUND or TOOL. The walkthrough explains that convention and how to change tabs. Short scenes get one card, longer scenes two. The two lines of the last caption join with a space to give the requested closing sentence.

```text
#tf-caption 0 1 Welcome to Slip Angle! Count the kicks|On PLAY tap L for VIEW to see each hit
#tf-caption 0 5 T2 hats tick between the kicks|Hold Menu + A for a snare fill
#tf-caption 1 1 Rings spaces out the T2 hats|Try T2 on TOOL > Hits with A + Right
#tf-caption 2 1 T3 acid bass opens and closes|SOUND > Tone > A > Resonance
#tf-caption 2 5 Hear the bass dip on every kick|Try SONG > Pump > A twice to compare
#tf-caption 3 1 T8 loops a short snare sample|Try a live loop in Menu > Looper
#tf-caption 4 1 T6 plucks bounce from side to side|MODS > T6 Probe moves Pan
#tf-caption 4 9 New row! The snare roll speeds up|SEQUENCE row 05 > T2 > CHAIN 12
#tf-caption 5 1 The kick rests. T7 sings each root|SONG > Chords > A shows the changes
#tf-caption 5 5 T8 scatters a sample into grains|SAMPLE > Record > Auto-Sample for keys
#tf-caption 6 1 T5 keeps climbing after key release|TOOL > Arpeggiator > A > Latch
#tf-caption 6 5 The T5 arpeggio picks up speed|Try the right stick on PLAY with T5
#tf-caption 7 1 T5 answers with a learned tune|For MIDI In select T5 on PLAY
#tf-caption 7 13 A beat repeats then slows to a stop|Try tape stop on FX with X + A
#tf-caption 8 1 A pure fifth rings out in Just Minor|SONG > Scale > A then X for Tuning
#tf-caption 9 1 T2 rattles as the last chord fades|ARRANGE > I > Exit shows Fade
#tf-caption 10 1 The kick locks in with a faster arp|Sync MIDI: SONG > MIDI OUT > Clock Out
#tf-caption 10 5 T2 hats race over the kick|Try Menu > Keys on T2 to play the pads
#tf-caption 11 1 Drums alone. Room for your own part|Menu + Start REC. Menu > Transfer Wi-Fi
#tf-caption 11 5 Make it yours: copy this song,|change T3 and T5 first
```

### Label and action checks at the review revision

All tabs come from `src/ui/draw.c:1605`. Menu headings and entries come from `src/ui/draw.c:2688-2698,2708-2722`. Descriptive words such as “mist” are listening cues. Arrows in the script indicate the next row or button.

| Card | Code checked |
|---|---|
| A1 | PLAY → tap L wraps to VIEW, `src/ui/editor.c:913-915,2793-2805` and `src/ui/draw.c:4164-4169`. |
| A5 | Menu + A holds Fill, `src/ui/editor.c:2602-2606`. PHRASE Select + A and Condition, `src/ui/draw.c:3945-3955,3989-3991,4145-4149`. |
| B1 | Rings, Hits, TOOL A + direction, `src/ui/draw.c:1014,1036,4106-4109`. |
| C1 | Ladder in `src/engine/song.c:9-12`. Tone, A, Resonance, `src/ui/draw.c:23-24,2139,2198-2200,4100-4102`. |
| C5 | SONG Pump, `src/ui/draw.c:2207-2214,4122` and `src/ui/editor.c:2383-2391`. Allow a few kicks between presses. |
| D1 | LOOP Start and End rows, `src/ui/draw.c:696-697,1109-1116`. Looper opens the live deck, `src/ui/editor.c:1050`. |
| E1 | MODS labels Pan and T6 Probe, `src/ui/draw.c:1141-1145,1153-1167`. |
| E9 | SEQUENCE row 05 links T2 to CHAIN 12 and phrases 11–14 in `tools/tutorial.c`. |
| F1 | Chords, A, `src/ui/draw.c:2207,4122` and `src/ui/editor.c:2392-2397`. Role, `src/ui/draw.c:882`. |
| F5 | Record panel and Auto-Sample, `src/ui/small.h:184-193`, `src/ui/draw.c:2297-2298,4113-4118` and `src/ui/sampler.c:155-164`. It opens setup for sampling a keyboard. No hardware is needed to hear F. |
| G1 | TOOL Arpeggiator, A and Latch, `src/ui/draw.c:1092,3876-3885,3893`. |
| G5 | Right stick and Menu + R virtual pad, `src/ui/draw.c:3681-3685,3886-3887,4097`. Keep R held after releasing Menu. |
| H1 | Markov Learner Temperature, `src/ui/draw.c:1019,1045`. Select T5 on PLAY, `src/ui/draw.c:4092-4095`. MIDI input follows selection unless recording notes, `src/ui/record.c:145-150`, `src/platform/queue.h:197-202,219-225,476`. Input channel is under SAMPLE Record, `src/ui/draw.c:2297-2298`. |
| H13 | FX performance hold and tape stop, `src/ui/draw.c:3178-3180,4157-4161`. |
| I1 | Just Minor in `src/engine/tuning.c:8-10`. Scale A then X, Tuning, `src/ui/draw.c:1886,2207,4121` and `src/ui/editor.c:2393`. |
| J1 | On ARRANGE select block I with Left/Right, then Exit, `src/ui/draw.c:3408,3499-3505,3525-3528,4127-4130`. Fade belongs to I. |
| K1 | MIDI OUT and Clock Out, `src/ui/draw.c:1331-1336,2207,4124` and `src/ui/editor.c:1742,2394`. This points to outgoing clock. Routing requires a device. Leave output Internal and clock off on disk. |
| K5 | Keys and pads, `src/ui/editor.c:1060-1071`, `src/ui/record.c:153-160`. Menu + Start jam toggle, `src/ui/editor.c:2691-2694` and `src/ui/draw.c:2685`. |
| L1 | Save Song, slot choice and Transfer, `src/ui/editor.c:1031-1047,1078-1082` and `src/ui/draw.c:2774-2779`. Transfer needs a separate A to start (`src/ui/editor.c:2575`). |
| L5 | Owner's closing text. Track numbers follow the PLAY tile convention, `src/ui/draw.c:3283-3285`. |

## 4. Caption format, compatibility and display

**Write `#tf-caption <scene> <bar> <text>`** as a top-level extension after #tf-order and before end, sorted by scene then bar. This is the proposed compatible spelling of the requested caption record. Scene is a zero-based decimal letter index (A=0), independent of block order. Bar is one-based within that letter. Keep the existing v7/v8 selection (`src/engine/song.c:731-734,757-772,806-810`). No slices are needed for this score, so expect v7.

- **M47 loader finding.** `src/engine/song.c:325-342` rejects NUL and lines over 255 bytes, then skips unknown # keys before numeric parsing. #tf-caption is absent from its recognised list. A bare caption with words fails strtol at lines 357–363. Even an all-numeric unknown falls through lines 569–574 to parse_record's rejection at line 291. Nesting it under #tf-s fails at 369–370. A compatible old build can play the song and loses captions on resave. This is source inspection. Verify with an unchanged M47 reader during implementation.
- **Validation.** Recognise the exact tag before the skip and parse its two decimal fields separately before the generic numeric loop. Consume the text as data, including internal spaces and percent signs. Strip only line ending, accept printable ASCII 32–126, at most one separator, 1–40 bytes per present line, no blank lines, maximum four unique bars per letter. Reject invalid numbers, unknown letters, zero bars, duplicates and excess with the existing line error. Allow bar 1–64 even if a scene has since been shortened. Keep later cues dormant until lengthened, including Hold beyond its first offline bar. No implicit truncation. Use the same parser for Transfer validation with null destination (`src/engine/song.c:308-315,582-601`).
- **Storage.** Four fixed slots on SongScene, each one byte for bar plus two 41-byte terminated strings, zero bar unused. About 5.2 KiB per full arrangement. Keep out of SceneState, voice copies and the snapshot queue. Repeat blocks share cues. Preserve on recapture, move with a compacted letter, clear on deletion and include in undo. Check positional initializers and memory footprint. Missing records produce zero entries and no extra output. Mention text editing of a saved copy over Wi-Fi Transfer in README. No in-app text editor.
- **Timing.** Use the UI's existing transport, revision, slot, letter and bar snapshot (`src/platform/queue.h:125-144`, `src/ui/editor.c:274-295`, `src/ui/draw.c:3300-3308`). On reaching a cue start a 7.2 s reading window, 3.6 s per line or the full window for one line. Skip stale snapshots and reset at a new cue, cue jump, scene entry including repeats, song change or stop. Suppress during count-in and phrase audition. No audio callback work. Pause the visible timer while higher-priority text occupies the band, discard superseded cues. All authored windows have at least four bars.
- **Message line.** Leave the REC → NOTES REC → FILL → LOOP → count-in badge and transport alone (`src/ui/draw.c:3217-3258`). Add the caption as the last fallback in toast after progress, tap tempo, messages including errors and saved notices (`src/ui/draw.c:3340-3359`). One line at a time in blue at y=682 NORMAL or 422 SMALL. Keep both hint rows. At 3×/2×, 40 characters span 717/478 pixels in available widths 980/620 (`src/ui/draw.c:105-139`). Use a literal string format. The font uppercases and reserves some punctuation for music symbols (`src/ui/font.h:25-33`). Preserve original bytes on save, provide caption-only glyphs for printable punctuation missing or repurposed in the atlas.
- **VIEW.** In windowed mode show both lines together below the info row. Move the plot top down 40 logical pixels at 2× and reduce its height by the same amount, preserving the bottom labels, header and hints. Suppress duplicate generic caption text there, allow ordinary toasts. Check the stored fullscreen flag even during a temporary controls reveal (`src/ui/view_draw.h:235-245,263-284`).
- **ARRANGE.** Show the selected block's letter and local cue bar alongside both lines in a 2× panel. On the timeline replace the bottom contextual tip with that panel for captioned letters (SMALL lines at y=384 and 402, NORMAL 618 and 640). Preserve Clear Arrangement and the settings tips when moving off the timeline. Cycle all selected-letter cues in bar order every 7.2 s, restarting on selection. Distinguish this preview from the timed playing letter in the footer. See `src/ui/draw.c:3470-3483,3511-3533`.
- **Preference.** Menu → System → Captions ON/OFF, A toggles. Store a default-on setting via `src/ui/record.c:7-40,54-77`. OFF clears all three displays immediately. Keep existing menu geometry by scrolling the System list to reveal the new entry after existing rows. Check the adjacent Tools group, focus, help and hints on both sizes. Test 1024×768 NORMAL, 640×480 SMALL and 720×720 AUTO centred SMALL including worst-case four cues, two full lines, badges, errors, cue jumps, fullscreen and OFF. Extend overlap, PNG and RGB tests without replacing prior goldens.

## 5. Sound design for the first bounce

These are starting values. Gain is patch gain, level is the scene fader. ADSR uses ms / ms / % / ms. Filters give Hz then resonance 0–100. Start from the indicated preset or default_instrument and leave unspecified fields at those defaults. Parameter order and ranges are in `src/engine/engine.h:20-32` and `src/engine/song.c:13-26`. Keep T1 and T3 centred and free of sends.

| Name · slot | Engine and starting point | Gain / level / pan | ADSR | Filter | Engine controls |
|---|---|---|---|---|---|
| Tut Kick · 00 | DRUM, Clay kick | 94 / 94 / 0 | 0 / 0 / 100 / 300 | LP 6500 / 6 | KICK, sweep 74, click 29, drive 62, body 94, length 58 |
| Tut Shut · 08 | DRUM, Shut hat | 55 / 63 / −10 | 0 / 0 / 100 / 60 | HP 5800 / 12 | CLOSED_HAT, sweep 0, click 22, drive 12, body 55, length 37 |
| Tut Open · 09 | DRUM, Open hat | 53 / 63 / +12 | 0 / 0 / 100 / 160 | HP 4600 / 16 | OPEN_HAT, sweep 0, click 17, drive 16, body 74, length 40 |
| Tut Roll · 0B | DRUM, Ash snare | 69 / 63 / 0 | 0 / 0 / 100 / 110 | HP 170 / 12 | SNARE, sweep 39, click 29, drive 34, body 42, length 42 |
| Tut Acid · 10 | ANALOG, Hot wire | 90 / 85 / 0 | 2 / 126 / 46 / 34 | LADDER 660 / 79 | sub 26, glide 34 ms, saturation 73, drop 0. H cutoff 860, K 980 |
| Tut Stab · 18 | ORGAN, Porch keys | 64 / 60 / 0 | 2 / 109 / 10 / 82 | LP 2450 / 26 | bars 1/2/3/4/6 at 91/57/30/12/5, key click 47, rotary 18 |
| Tut Wide · 18 in K | SUPERSAW | 59 / 55 / 0 | 4 / 121 / 12 / 85 | LP 2650 / 23 | unison 3, detune 21, saw mix 67, stereo 55 |
| Tut Bow · 30 in G/K | ENSEMBLE, Rosin | 68 / 48 / 0 | 270 / 480 / 64 / 690 | NOTCH 930 / 32 | spread 28, chorus 37, bite 8 |
| Tut Air · 30 in F | VOICE, Round oh | 69 / 57 / 0 | 170 / 440 / 71 / 590 | LP 2520 / 13 | vowel 75, air 13, choir size 35 |
| Tut Rise · 39 | NOISE | 54 / 55 / 0 | 4200 / 240 / 85 / 75 | BP 1350 / 53 | Left pad raises centre from about 500 Hz to 7.9 kHz |
| Tut Mist · 38 in F | GRANULAR, Frost dust | 78 / 52 / +8 | 55 / 380 / 62 / 340 | HP 410 / 12 | slot 01, root 60, grain 47 ms, density 38, position 20, spray 11, transpose −7 |

Preset anchors are in `src/engine/presets.c:41,54-57,65,73,79-83,96`. Sound controls are applied by `src/engine/sound.c:153-204,286-297,321-352,376-380,409-439`.

- **Kick.** Trigger MIDI 60 at velocity 98. The drum ratio settles to 0.21 × 261.63 ≈ 54.94 Hz (A1). The initial bend starts near 287 Hz. Listen for drive bringing out the third harmonic near 165 Hz. Check the transient and the sustained part separately in mono. Shorten length before reducing body if the next bass note disappears.
- **Hats.** Trigger C4. Repeat closed levels 38/51/32/57 per beat with open 74 at 02/06/0A/0E. The quiet double on each offbeat keeps the stick attack. Use Stick rim on 0A at level 42, and 0B for the build at 48→88. B2 points at 09. Map the T2 live pads to 08/09/0A/0B. Retain the grid accents while reducing velocity jitter if the walking pulse blurs.
- **Bass.** Single lane steps 02/03/06/09/0A/0E play A2/C3/A2/E3/A2/G2, velocities 92/61/86/62/96/74. Gates 4/4/7/4/7 ticks, then the slide. The 110 Hz tonic stays above the kick and a modest octave-down component fills out headphones. LFO 1 alone moves 660 Hz over about 287–1516 Hz (`src/engine/engine.c:64-78`). Lower resonance first if the upper crest whistles.
- **Stabs and pad.** Gate T4 for 7 and 10 ticks. In F extend the patch release to 230 ms if the chord is too short. G/K hold the A3/E4 drone without additional chord layers. Give I7 a plain SINE at gain 61, level 44, 120/300/76/420, LP 2600/5. The Just Minor third comes from I4. Keep its rotary at zero in I.
- **Riser.** E8 phrase 70 uses the normal Snare sample at step 04, C4, velocity 70, slot 01, gain 82. F uses that same gate with Tut Mist. E phrase 71 triggers Tut Rise once at 00, level 88, gate 360 ticks ending at bar 12 beat four. Let the throw catch the crest. Avoid continuously retriggering noise. Check that the brake gives a clean breath before F.

## 6. Device budget, mix checks and acceptance

At 48 kHz a 256-frame callback has 5.333 ms. Compare each scene and boundary with the Brick reference **about 33% of one audio core (1.76 ms mean equivalent), 2.55 ms maximum, zero overruns and recording drops, UI about 7–16%**. The full deadline alone is too generous. These are risk estimates against the same ceiling, with enabled track counts for context. Keep six lanes per track and the 32-voice sequencer pool in mind (`src/engine/engine.h:12-14`). Measure voice steals too.

| Scene | Enabled | Risk relative to budget | First reduction if over |
|---|---:|---|---|
| A | 2 | Low. Dry kit, short attacks. | Shorten open-hat tails. |
| B | 4 | Low–medium. Simultaneous collisions and string attacks. | Increase wood damping and lower restitution. |
| C | 5 | Medium. Moving Ladder plus mallet crossings and triads. | Shorten mallet ring and T4 release. |
| D | 6 | Medium. Pendulum coincidences, Life and stereo clip. | Keep Trim, cut ping release, slow the map to quarters. |
| E | 5 | High near bar 12. Spring crossings, ratchets, moving BP, delay and brake. | Dampen springs, thin the early rolls and retain the final X4. |
| F | 5 | High. Stereo grains, pipe, vocal and Hall with many short rain hits. | Lower grain density to 24, then drops to 2/s. Keep one grain voice. |
| G | 7 | High. Boid crossings, moving FM, held strings, harmony and arp. | Shorten FM and reduce T4 to a fifth in G. |
| H | 6 | Medium–high. Markov decisions, magnet strikes, rolls and performance buffers. | Shorten bell, lower learner density, trim the rim roll. |
| I | 3 | Low alone. Watch the next boundary. | Shorten FM sparks before the crossfade. |
| J | 3 + 3 fading | High at entry. Two running engines and Sandpile bursts. | Halve the automaton rate, reduce Double to 2/s. Keep the one-bar fade. |
| K | 7 | High. Three-voice stabs with unison, arp, strings and both populations. | Cut unison to 2, shorten release and remove one stacked interval. |
| L | 3 | Low. Muted acid still computes. | Disable T3 and relocate the mute example to a lighter scene if needed. |

TF-M12's profile explains the sustained cost of moving filters and limited reuse of steady voices. TF-M47 measured 45.91× realtime for eight heavy tracks + REC + monitor and 26.22× for the full FX/Motion/Granular case on desktop. These are comparison workloads only. See [M12](../reports/TF-M12-REPORT.md#budget), [M47](../reports/TF-M47-REPORT.md#compatibility-and-desktop-cpu) and the outgoing-engine copy in `src/engine/arrangement.c:167-240`.

### Evidence required after approval

1. **Reproduction and distribution.** Build tools/tutorial.c against the engine, initialise from song_init, use scene_capture and song_save, then emit SPDX and the stable name key as in `tools/sounds.c:88-96`. Follow the source examples in tools/tools.c, motion.c, models.c, forces.c and dialogue.c. Regenerate in build/ and byte-compare with app/songs/tutorial.tfly in make test. Add a load-only choice preserving slots 01–16, demo startup and the existing showcase navigation (`src/ui/ui.h:59`, `src/ui/editor.c:372-382`, `src/ui/draw.c:204-210`). Include the asset in `build.sh:23`, `Makefile:92` and the package manifest `tools/package.py:10`.
2. **Real coverage.** Render the reloaded file twice with only the built-in bank. Compare complete masters and eight dry stems byte-for-byte. In a test-only observed render count accepted attacks by letter, track, source, instrument kind and filter, executed effect ticks, condition outcomes, roll intervals and levels, arp hits after release, nonzero mod excursions, changes to performance state and actual transition intervals. Check nonzero PCM for each active part within its window, including both E8 patches, and count LOOP by audible frames. Exclude muted notes, rejected lanes, outgoing tails attributed to the wrong scene and silent settings. Check that bypassing each return or move changes the intended audio. Report master and supplemental passes separately.
3. **Listen and measure.** Export build/tutorial.wav at 48 kHz, 24-bit. Verify 150–180 s, finite float samples before conversion, no clipped frames, sample peak ≤ −1 dBFS and oversampled true peak ≤ −1 dBTP (at least 4×). Log integrated LUFS, sample and true peaks per scene and for the complete file including the tail. Use contiguous frame boundaries, include the crossfade in J and show the tail separately. Target −9 to −8 LUFS integrated for the song, preserving the quieter breaks. Log limiter reduction and time engaged. Its 0.95 sample ceiling is about −0.45 dBFS (`src/engine/engine.h:157`, `src/engine/master.c:201-210`). Leave headroom by trimming makeup and peaks before the limiter. Prioritise clean transients if loudness falls short. Compare 100–300 Hz RMS to 35–90 Hz in mono T1/T3 stems and the mix in C/G/K. Listen through a bass-limited mono fold-down and have the owner check kick/bass separation on the Brick.
4. **Budget.** Record unchanged-suite before/after desktop numbers on the same host and flags. Extend `tests/budget.c:63-102,246-290` to cover full passes with the outgoing engine, REC and simulated monitor, VIEW off/on, draining queues outside the timer. Record mean, p95, maximum, overruns, drops and peak voices per scene plus whole pass. Flag both sides of each boundary. Separate coverage instrumentation from timing runs. Measure UI drawing and caption changes separately. The orchestrator verifies device CPU and speaker response.
5. **Compatibility and handoff.** Check legal and malformed captions, read-save-read, identical caption-free saves, M47 reading with and without extensions, settings persistence and display cases in §4. Compare all factory songs, fixtures and BRICKSYNTH v1–8 masters/stems against the baseline. Keep existing goldens. Run make test, make sanitize, make ui-test and both warning-free builds, verify ARM glibc ≤ 2.31 and no added dependencies. Use dummy I/O and pipes. Provide the README format and tutorial link, docs/TUTORIAL.md with timings, edits, Save Song to an unused slot and variants for house 124, minimal and hard techno 140+, and a report with the measured tables, captions, screenshots, WAV path, listening notes and outstanding device checks. No change to protected platform paths.

## 7. Owner decisions

Use #tf-caption only. Keep the separate Room, phrase TEMPO and held Fill demonstrations, temporary names, I in Just Minor and demo startup. The revised script in §3 pairs a listening cue with a control, including a row change and CHAIN. Rebalance §5 from the merged presets using tools/levels.c and TRIM. The generator and report carry the final script and measured mix.
