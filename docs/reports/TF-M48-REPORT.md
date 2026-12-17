<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M48 · Slip Angle

[Listen to the whole master](../../build/tutorial.wav) · [Walkthrough](../TUTORIAL.md) · [Song](../../app/songs/tutorial.tfly) · [Revised plan](../plans/TF-M48-PLAN.md)

**2:56.182, −9.01 LUFS integrated, −1.43 dBTP.** The 92 bars of music
last 2:52.182. The WAV includes the four-second release. Choose
**Menu → Load Song → TUTORIAL**, A twice, Start. Demo remains the
startup song. Save to a numbered slot to keep edits.

I updated the approved plan with the row and chain map before implementation
on M48a (`e5741b0`). I treated the direct post-merge instruction to
implement as the go-ahead. I could not confirm the prior Brick audition
of the new preset levels. This report covers offline measurements and
desktop tests. The owner listening pass and device measurements remain open.

## What to listen for

A minor, 4/4, 128 BPM at both ends. E ramps to 130 over four bars and
F returns to 128 over two. The bass answers the kick instead of doubling
every downbeat. The repeated pattern makes the opening filter, altered
octaves and change in hat placement easier to hear. The two breaks
remove the low end for different lengths. The second leaves only four
bars for the Just Minor chord before the percussion comes back.

| Scene | Start | Bars | Row(s) | LUFS-I | Peak dBFS | dBTP | Listening cue |
|---|---|---:|---|---:|---:|---:|---|
| A Count in | 0:00.000 | 8 | 00 | −9.45 | −1.90 | −1.71 | Steady kick, short closed hats and offbeat open hat. Check the ghost rim on later passes. |
| B Slip | 0:15.000 | 4 | 01 | −9.53 | −2.23 | −2.23 | Listen for the wood and falling knocks crossing the regular ring. |
| C Acid | 0:22.500 | 8 | 02 | −8.18 | −2.69 | −1.85 | The late bass should leave a hole around each kick. Check the Ladder crest against the organ and glass. |
| D Offset | 0:37.500 | 4 | 03 | −8.28 | −2.72 | −2.72 | The cropped stereo snare takes the place of the stabs. Check the extra Bass role attack on entry. |
| E Wind up | 0:45.000 | 12 | 04→05 | −8.28 | −2.38 | −1.90 | Spring plucks pan, the roll accelerates, a single filtered noise note rises, then the throw and Fill brake leave space. |
| F Open air | 1:07.211 | 8 | 06 | −12.94 | −3.71 | −3.68 | Exposed roots, organ, airy pipe, rain and grains from the same snare. Check that the vocal survives the Hall. |
| G Return | 1:22.182 | 8 | 07 | −7.95 | −2.65 | −2.09 | Octave jumps, displaced stabs, held strings and a latched climbing pulse. Listen for the breathing pad. |
| H Answer | 1:37.182 | 16 | 08→09 | −8.34 | −2.40 | −2.03 | Chip answers vary over magnet bells. A rim takes the roll, then a brief mute, solo, crush, repeated beat and stop. |
| I Still | 2:07.182 | 4 | 0A | −12.01 | −3.93 | −3.93 | Lift +12, no rotary, pure fifth and exposed third. Decide whether the tuning shift draws attention away from the return. |
| J Sparks | 2:14.682 | 4 | 0B | −13.75 | −3.23 | −1.43 | One bar of crossfade under dry rattles, then a short build with no kick. This has the highest intersample peak. |
| K Lock | 2:22.182 | 8 | 0C | −7.95 | −2.38 | −1.98 | Opposite bass octave pattern, wider saw stabs, faster descending lead and slower texture. Compare the impact with G. |
| L Mix out | 2:37.182 | 8 | 0D | −9.45 | −2.43 | −1.71 | Previous sounds, no fresh sends, T3 muted. Eight straight drum bars to mix out. |
| Release | 2:52.182 | | | −37.28 | −21.24 | −21.24 | Four seconds with the export fade at the very end. |
| Whole | 0:00.000 | 92 | 00–0D | −9.01 | −1.90 | −1.43 | One pass, End Stop. |

### Mix checks

I used `make levels` and `build/levels --check --kits` with the 123
built-ins ([measurements](../../build/levels.tsv)). Clay kick measured
−15.99 LUFS momentary at gain 89, Trim 0. Hot wire measured −16.00 at
gain 93, Trim +6. The finished patches retain those gains and use
**+2 and +7 dB Trim**, respectively, with track levels 94 and 70.
The hat pair inherits the M48a gains and trims. F pulls down the organ
and brings forward the quieter textures. Scenes I and J pull down the drone
and percussion ahead of the last drop. The final master uses EQ +7/+8/+5 dB, Glue 14, Warmth 100 and
manual compressor makeup +2 dB. Listen especially for flattened attacks
or excess brightness on the hats. The plan's initial values were estimates.

Master and eight dry track outputs match sample for sample across two
engine runs. All samples tested finite, every stem stayed below full
scale, compressor reduction peaked at 2.64 dB and the limiter registered
zero reduction throughout the music. Loudness uses stereo K weighting,
400 ms windows at 100 ms intervals and absolute and relative gating.
Each scene resets the meter at the actual entrance. J includes the
overlap. True peak is a 4× estimate with a 32-tap windowed sinc.
[FFmpeg ebur128](../../build/ebur.log) independently measured the
export at −9.0 LUFS, −1.4 dBTP and 4.7 LU range. I kept that headroom
at the lower edge of the loudness target.

**Small speaker check.** T1 settles near 55 Hz with drive for upper
harmonics. The bass tonic is 110 Hz. Numbers below are RMS dBFS for
35–90 Hz / 100–300 Hz, mono average of the stereo channels over each
15-second drop or groove, using two-pole high- and low-pass filters.
The bands overlap at the filter skirts. The second band carries more
bass-track power than the first in all three excerpts.

| Section | Kick | Bass | Mix |
|---|---|---|---|
| C | −15.30 / −20.40 | −26.19 / −23.16 | −11.43 / −14.91 |
| G | −15.30 / −20.40 | −26.57 / −22.75 | −11.61 / −14.69 |
| K | −15.30 / −20.40 | −27.01 / −23.35 | −11.60 / −14.96 |

[Mono 150 Hz high-pass audition](../../build/mono.wav) ·
[Kick](../../build/tutorial-T1.wav) · [Bass](../../build/tutorial-T3.wav).
These measurements cannot establish the balance on the actual speaker.

## SEQUENCE and reuse

The first row of each letter is Start row. Cells are hexadecimal chain
IDs and dots are empty. T1 through T8 own one hexadecimal range each,
00–0F through 70–7F, for both chains and phrases.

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

The render reached all 14 rows (mask 3FFF), including E bar 9 and H bar 9
with no scene restart. T1–T8 reference **2, 7, 5, 5, 3, 2, 2, 3** distinct
chains. Counting each chain once gives 188 links to 23 phrase IDs,
21 used more than once, or 165 links beyond first use. This includes
the intentionally empty 72 that lets the riser sustain. Chain 22 uses
20 21 20 21 20 21 20 22. Chain 23 reverses the alternation and retains
the ending. On a copy, recalling A and clearing ARRANGE leaves all eight
Tracker parts available. Plain playback from 00 visited every row and
wrapped. The [plain WAV](../../build/plain.wav) runs 2:50.88 at −9.1 LUFS
and −1.2 dBTP ([meter](../../build/plain.log)). See the [diagram and controls](../TUTORIAL.md#how-a-note-becomes-a-section).

## Render coverage

Counts come from the reloaded song, with built-in samples only. The test
tracks new nonzero-level voices by serial on enabled, audible tracks in
the incoming engine. Outgoing tails receive no new attack credit. Each
expected part must also produce stem energy after the first sixteenth.
Loop streams PCM directly, so D8 is measured in nonzero frames. A zero
in the table means no counted voice attacks. It can include decay.

| Letter | T1 | T2 | T3 | T4 | T5 | T6 | T7 | T8 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| A | 32 | 175 | 0 | 0 | 0 | 0 | 0 | 0 |
| B | 16 | 16 | 0 | 0 | 0 | 10 | 0 | 18 |
| C | 32 | 175 | 48 | 48 | 0 | 40 | 0 | 0 |
| D | 16 | 16 | 25 | 0 | 32 | 38 | 0 | 38,514 frames |
| E | 48 | 246 | 72 | 0 | 0 | 256 | 0 | 9 |
| F | 0 | 0 | 0 | 24 | 23 | 18 | 4 | 8 |
| G | 32 | 148 | 49 | 48 | 66 | 20 | 2 | 0 |
| H | 64 | 276 | 97 | 30 | 106 | 37 | 0 | 0 |
| I | 0 | 0 | 0 | 12 | 0 | 11 | 2 | 0 |
| J | 0 | 64 | 0 | 0 | 20 | 28 | 0 | 0 |
| K | 32 | 136 | 49 | 48 | 132 | 32 | 2 | 0 |
| L | 32 | 175 | 0 | 0 | 0 | 0 | 0 | 0 |

The two halves of this table are independent totals. Locations use
letter then track, so F8 is scene F, track 8.

| Sound kind | Attacks | Example | Source | Attacks or PCM | Example |
|---|---:|---|---|---:|---|
| Sine | 40 | D6, I7 | Tracker | 2,410 | A1 |
| Pulse | 66 | G5 | Tumbler | 10 | B6 |
| Saw | 32 | D5 | Butterfly | 23 | F5 |
| Triangle | 38 | F6, J5 | Orrery | 40 | C6 |
| Noise | 17 | D2, E8 | Fireflies | 11 | I6 |
| FM | 31 | G6, I6 | Life | 16 | D2 |
| Sample | 8 | E8 | Pendulums | 38 | D6 |
| Pluck | 266 | B6, E6 | Double Pendulum | 20 | J5 |
| Drum | 1,715 | A1, A2 | Rain | 18 | F6 |
| Wavetable | 32 | K6 | Swarm | 20 | G6 |
| Supersaw | 48 | K4 | Rings | 16 | B2 |
| Organ | 162 | C4, F4 | Loop | 38,514 frames | D8 |
| Mallet | 77 | C6, H6 | Bouncing Ball | 18 | B8 |
| Granular | 8 | F8 | Logistic Map | 32 | D5 |
| Ensemble | 4 | G7, K7 | 1D Automaton | 64 | J2 |
| Voice | 4 | F7 | Spring Chain | 256 | E6 |
| Pipe | 23 | F5 | Magnet Pendulum | 37 | H6 |
| Membrane | 46 | B8, J6 | Sandpile | 28 | J6 |
| Analog | 340 | C3 | Predator-Prey | 32 | K6 |
| Chip | 238 | H5, K5 | Markov Learner | 106 | H5 |

| Other coverage | Evidence |
|---|---|
| Filters on sounding voices | LP 1,578 · HP 1,221 · BP 1 (E8 rise) · Notch 55 · Ladder 340 (T3, resonance 79). |
| Tracker FX on accepted attacks | None 1,531 · ARP 1 · PITCH 56 · VOLUME 40 · RETRIG 10 · CUT 40 · TEMPO 0 · GATE 389. Counts describe attack events, not individual effect ticks. |
| Conditions on accepted attacks | Always 1,965 · Chance 16 · Every 10 · First 6 · Later 34 · On Fill 0 · No Fill 40. |
| Additional ratchet attacks | Flat 2 · Up 24 · Down 24. Phrases 11–14 move from sparse snare to rolls. |
| Time and feel | Straight kick, song swing 10% in C–E, G–H and K. T2 uses 18%, 4 ms, 9% variation, reduced to 12%, 2 ms, 6% in K. T3 swing 6%. T4 inherits swing with 3 ms and 5% variation. |
| Harmony | Four chord positions in F/G, Am–F–Dm–Em. Follow Scale, Chord and both. T4 triads, D3 Bass, F7 Root, G7/I7/K7 Drone. All four role values reached. |
| Arps | G5 Keys, Up-Down eighths, seven attacks after the first chord releases. K5 Harmony, Down sixteenths, two octaves, latch off. H5 plays a 32-observation stored Markov memory. |
| MODS | All eight source and destination pairs active. Synced LFO 1 (64 steps) → bass cutoff. LFO 2 (12) → organ pan and grain position. Spring displacement → pan, magnet speed → reverb, swarm compactness → cutoff, novelty → delay, prey → wavetable position. |
| Sends and master | Synced dotted-eighth ping-pong delay, Hall, recorded bus filter sweep, ducking on T6, T1 note Pump on T3 and T7 at depth 46, three-band EQ, Glue, Warmth, compressor and limiter. |
| Moves | Playback lanes T3 filter, T5 right pad, T6 steer and T8 riser. H sweep, throw, mute, solo, crush, repeat and tape stop all ran. Removing each move separately changed audio, as did bypassing Pump, the delay return or T3's recorded pad. |
| Arrangement | Cut, E→F Fill, I→J one-bar Fade, two tempo ramps, I Lift +12, captured A–K, L Previous with T3 muted. D8 trims the supplied snare to a region. End Stop. |

**Three approved separate demonstrations.** The song-wide tank is Hall.
An isolated F comparison produced three different buffers for Hall, Room
and dry. Arranged tempo overrides Tracker BPM, so looping PHRASE 14
executed two TEMPO events (128 then 130). Arrangement Fill brakes the
outgoing beat. A separate held-Fill render triggered the four ON_FILL
snare attacks. The two zero entries above reflect hands-off playback.

## Full caption script

These are the literal records. The decimal scene number and local bar
are hidden. The vertical bar separates the two lines.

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

## Controls, design and files

| Files | Change |
|---|---|
| `src/engine/engine.h`, `song.c` | SongScene stores a start row and four fixed cues. The parser validates, sorts and preserves the literal lines. No new version or render allocation. |
| `src/engine/arrangement.c`, `engine.c`, `rhythm.c` | Latch the row at every entrance, including first play and jumps. Master and independent swing clocks address the same grid. The fade copy includes the outgoing row and clocks. The attack probe compiles only with TUTORIAL_TEST. |
| `src/engine/bus.c`, `pads.c` | Shared performance and stick lanes restart on scene entry or grid wrap. Only the pattern address is offset. Tool clocks and chords continue to use scene time. |
| `src/ui/ui.h`, `editor.c`, `record.c` | Load-only slot after 16, ARRANGE row control, caption timing from the existing snapshots, and local settings. |
| `src/ui/draw.c`, `font.h`, `view_draw.h` | Timed message, two-line VIEW, selected-block preview, literal punctuation, menu, context hints and Y help. |
| `tools/tutorial.c`, `app/songs/tutorial.tfly` | One hand-written score, seed 4801, generated through the regular scene and song writer. Uses the project's generated stereo snare `app/samples/01.wav` from `tools/demo.py`. No pack required. |
| `Makefile`, `build.sh`, `tools/package.py` | Test target, fixture, both build trees and release file list. |
| `tests/arrangement.c`, `tutorial.c`, `budget.c` | Format bounds, row playback, transitions, event and stem coverage, loudness, deterministic render and callback timings. |
| `tests/ui.c`, `screens.py`, `draw_calls.c` | Gamepad paths, suppression, preference, bounds, RGB fixtures and timing. Existing navigation tests step over the new row. |
| `README.md`, `docs/TUTORIAL.md`, `docs/plans/TF-M48-PLAN.md` | File format, controls, listening guide, plain and arranged playback, template, style variations and revised plan. |

**Start row.** From an existing ARRANGE block, Up twice, then Left/Right
to edit 00–FF. The ordinary summary cell shows Start row on focus or
when the scene has a row or captions. Editing the letter affects repeats.
Recapture keeps both fields. Undo, redo and scene compaction carry the
scene data together. Length still determines the exit. Tests start at
01, advance to 02, check the outgoing engine on 03 while the incoming
Fade plays 04, then verify the Fill brake and entry on 05.

**Captions.** Menu → System → Captions, A to toggle. Default on, with
`captions 0` in settings.cfg when disabled. Each cue has 7.2 seconds
of reading time, split equally for two lines. Progress, errors, tap tempo
and save messages take priority. REC has its own status band. Starting
immediately after loading clears the Loaded notice. Windowed VIEW shows
both lines together, fullscreen hides them. ARRANGE cycles the selected
block's cues every 7.2 seconds on the timeline. OFF hides all three
displays. Edit text in a numbered copy over Wi-Fi Transfer.

**Format.** After `#tf-order` and before `end` in v7/v8, use
`#tf-row <scene> <row>` at most once, omitted at zero, and
`#tf-caption <scene> <bar> <text>` at up to four distinct bars.
Decimal scene 0 means A. Row is 0–255. Bar is 1–64, local to that
letter. Later cues stay dormant when shortened. One or two printable
ASCII lines, 1–40 characters each, nonblank, joined by a single
`|`. Spaces after the field delimiter are data. Bare caption lines
are invalid. The tutorial uses v7. Existing songs need no migration.

## Desktop performance

Same host, release flags, M48a then TF-M48. The callback comparison
uses two VIEW-off and two VIEW-on passes per revision. Times shown for
those rows are the mean of the two means and the larger maximum.
Throughput is a multiple of real time. These short desktop runs include
scheduling noise. The heaviest FX/Motion case fell about 3.4% in this
pair, while the eight-track recording workload changed by about 0.1%.
[Before](../../build/baseline-pair.log) · [After](../../build/updated-pair.log)

| Workload | M48a | TF-M48 |
|---|---:|---:|
| Owner four tools | 113.53× | 112.46× |
| Demo | 132.11× | 134.72× |
| Eight heavy tracks + REC + monitor | 45.63× | 45.58× |
| Full FX + Motion + Granular + REC + monitor | 27.14× | 26.22× |
| Owner Fade + FX + ramp | 52.85× | 54.24× |
| Eight tracks REC + monitor, VIEW off, mean / max µs | 115.221 / 618 | 114.915 / 202 |
| Eight tracks REC + monitor, VIEW on, mean / max µs | 114.922 / 134 | 114.583 / 454 |

The new benchmark times `render_block` with a simulated input monitor,
jam REC and 256 frames at 48 kHz. Queues drain outside the timed section.
Each pass spans 32,285 callbacks through musical Stop, with **zero late
blocks and zero REC drops**. Deadline 5,333 µs. Times below are in µs.
The rightmost pair gives the block before each change and the block
containing the entry, with VIEW enabled. Voice counts sample both
engines at block ends and can miss peaks within a block. A separate
instrumented copy stopped execution if a voice reservation found the
32-voice pool full. [The full render test](../../build/voice-check.log)
completed with the same counts and no pool steals.

| Scene | VIEW off mean / p95 / max | VIEW on mean / p95 / max | Voices | Before / entry |
|---|---|---|---:|---|
| A | 24.761 / 28.584 / 79.943 | 24.264 / 27.836 / 39.963 | 4 | 0.000 / 39.963 |
| B | 28.397 / 38.287 / 51.229 | 28.235 / 38.182 / 55.606 | 10 | 19.324 / 55.606 |
| C | 39.629 / 50.960 / 63.779 | 39.556 / 50.975 / 72.390 | 11 | 27.341 / 43.190 |
| D | 29.309 / 35.118 / 82.863 | 29.313 / 34.792 / 69.554 | 10 | 28.204 / 69.554 |
| E | 47.484 / 53.168 / 66.051 | 47.720 / 53.502 / 386.800 | 12 | 24.669 / 60.100 |
| F | 35.364 / 40.857 / 59.130 | 35.719 / 40.789 / 61.580 | 10 | 36.255 / 61.580 |
| G | 48.563 / 60.392 / 96.643 | 48.661 / 60.788 / 89.317 | 15 | 23.658 / 73.953 |
| H | 39.421 / 47.184 / 73.970 | 39.620 / 47.641 / 68.219 | 11 | 42.112 / 53.893 |
| I | 29.578 / 38.387 / 68.572 | 29.547 / 38.293 / 56.494 | 9 | 29.441 / 56.494 |
| J | 29.199 / 43.445 / 279.870 | 29.038 / 43.510 / 58.437 | 11 | 18.218 / 58.437 |
| K | 46.805 / 56.499 / 82.768 | 46.379 / 56.024 / 66.943 | 14 | 23.211 / 66.943 |
| L | 28.686 / 35.336 / 72.137 | 28.573 / 35.029 / 50.723 | 5 | 43.812 / 50.723 |
| Whole | 37.559 / 52.564 / 279.870 | 37.551 / 52.692 / 386.800 | 15 | — |

Separate UI draw test on desktop with dummy SDL measured 256 peak
draw calls over 257 playing frames and 980 µs/frame on NORMAL. The
two SMALL PLAY pages peaked at 160 and 150 calls, 224 and 213 µs/frame.

## Verification and artifacts

- [make test](../../build/test-final.log), [make sanitize](../../build/sanitize-final.log)
  and [make ui-test](../../build/ui-final.log) passed. Native and sanitizer
  runs used local GCC wrappers to reuse identical engine objects within
  each build. Sanitizers ran in a separate copy under build, with ASan
  and UBSan. The instrumented engine was compiled separately. I also ran
  [make tutorial-test](../../build/stock-tutorial.log) with the standard
  compiler command. Regeneration matched all 87,770 bytes.
- [Compatibility check](../../build/final-compat.log) compared canonical
  resaves and whole WAVs for all seven prior factory songs, both fixtures
  and eight generated BRICKSYNTH v1–8 cases against M48a. All 17 masters
  and 48 stems matched. Demo WAV SHA-256
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  Removing only captions from Slip Angle also produced identical master
  and eight stems on the new build.
- Unmodified M47 (`662ac3a`) and M48a readers each rendered the tutorial
  identically to their own version stripped of both new records.
  They skip the unknown comment tags, start every scene at 00 and drop
  the new information on resave. M47 also predates Trim. Tests exercise
  read/save/read, null-destination validation, CRLF, percent signs, spaces,
  duplicates, invalid indices, limits and malformed text.
- [./build.sh](../../build/arm-final.log) and [./build.sh desktop](../../build/desktop-final.log)
  passed without warnings. Both copies of the song match. [ELF inspection](../../build/elf.log)
  found Cortex-A53 AArch64 1,080,616 bytes and x86-64 1,147,472 bytes,
  highest required GLIBC_2.29 on both, only SDL2, libm and libc.
  [make budget-aarch64](../../build/arm-budget.log) also cross-built
  `build/budget-aarch64`.
- The [master and stem hashes](../../build/listen.sha) cover the 48 kHz,
  24-bit stereo exports. Music is 8,264,739 frames, whole file 8,456,739.
  Reproduce the listening files from the repository root with

```sh
make tutorial-test
./build.sh desktop
build/desktop/tumblefly --render app/songs/tutorial.tfly build/tutorial.wav --whole --bits 24 --stems
```

### Screenshots

The bounds and overlap checks and existing goldens passed. The 24 new
RGB references include both help pages and a four-cue width test.
The links below point into this worktree's build directory.

| Screen | NORMAL 1024×768 | SMALL 640×480 | Square 720×720 |
|---|---|---|---|
| Timed PLAY line | [Normal](../../build/caption-play.png) | [Small](../../build/small-caption-play.png) | [Square](../../build/square-caption-play.png) |
| VIEW overlay | [Normal](../../build/caption-view.png) | [Small](../../build/small-caption-view.png) | [Square](../../build/square-caption-view.png) |
| ARRANGE preview | [Normal](../../build/caption-arrange.png) | [Small](../../build/small-caption-arrange.png) | [Square](../../build/square-caption-arrange.png) |
| Captions off | [Normal](../../build/caption-menu.png) | [Small](../../build/small-caption-menu.png) | [Square](../../build/square-caption-menu.png) |
| Captions help | [Normal](../../build/caption-menu-help.png) | [Small](../../build/small-caption-menu-help.png) | [Square](../../build/square-caption-menu-help.png) |
| Start row | [Normal](../../build/caption-row.png) | [Small](../../build/small-caption-row.png) | [Square](../../build/square-caption-row.png) |
| Start row help | [Normal](../../build/caption-row-help.png) | [Small](../../build/small-caption-row-help.png) | [Square](../../build/square-caption-row-help.png) |
| 40 characters | [Normal](../../build/caption-width.png) | [Small](../../build/small-caption-width.png) | [Square](../../build/square-caption-width.png) |

## Scope and device follow-up

- The meter stays 4/4 for a continuous DJ grid. Only I uses Just Minor.
  Compare I against 12-TET at the transition out of H. Keep the offset
  only if it helps the pause before J. The arrangement supports Stop or
  whole-order Loop, with no separate in/out range.
- No custom sound-name storage or in-app caption editor. The names live
  in generator comments, the song's comment key and the walkthrough.
  Vary belongs to TF-M49. No new randomizer was added.
- Sticks, pads, live looping, Auto-Sample, MIDI input/output and clock,
  Transfer, recording and VIEW have contextual pointers. No physical
  MIDI, live sample capture, network transfer to a handheld, device I/O,
  optional pack or release archive installation was tested.
- No human listening or Brick performance result is claimed. Check
  separation on the speaker in C/G/K, the peak of E, F's drop in level,
  H's tape stop, the I→J overlap, and reading time with REC active.
  Measure REC + monitor with VIEW off and on, especially G, K and the
  crossfade. Compare with the Brick target of about 33% of one audio
  core, 2.55 ms maximum, zero overruns and UI around 7–16%. The desktop
  results do not establish those device limits.
