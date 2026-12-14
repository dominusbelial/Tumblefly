<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M41 · Stick pass

2026-12-14 · Worktree and branch `tf-m41` · Baseline `4928929`

Both sticks changed dry audio independently on **all 20 sources**.
Recorded performances matched playback across different render block
sizes. **23 whole masters and 63 stems** from the old and new desktop
releases matched byte for byte. Handheld performance and subjective
audibility still need a device test.

## Playing

On PLAY select a track. The header shows its mode and the tile badges
show each track's mode, including recorded and latched gestures. Blue
means FX, gold means STEER. **Menu + X** switches mode. Press **Start**
if prompted to play. For button control, press **Menu + L** or
**Menu + R**. Release Menu and keep the shoulder held. The D-pad now
moves the corresponding pad. **A** latches or releases it. The stick
clicks are **L3** and **R3**.

**Menu + Y** opens Moves. **Y** shows the selected source's mappings.
**X** records a replacement from the top. Stop with **Start** or finish
the order cycle. Save the song to keep the take. The
[playing guide](../../README.md#sticks-and-the-same-with-buttons)
lists both pads on every source. No Tune Knob or new setup screen was added.

- FX remains the initial mode. Left controls cutoff and resonance, right
  echo and reverb sends. A positive gesture ramps a temporary floor on
  that shared return to 35%. It lasts through the first echo plus 250 ms
  or 500 ms for reverb, then ramps away. This makes a short tap audible
  when the saved mix is dry. **Other tracks already sending to that
  return can become audible too.** Feedback and saved settings stay intact.
- An enabled arpeggiator owns the right pad for rate and gate in both
  modes. LOOP is an audio player and has no note arpeggiator.
- Steer keeps the original ten left gestures. Right X/Y add spin and
  gravity to Tumbler, register and velocity to Butterfly, Orrery and
  Fireflies, and a paint/erase brush to Life. Pendulums changes interval
  and the number of sounding bobs. Double changes drag and level. Rain
  changes ripple speed and drop rate. Swarm changes cohesion and speed.
  Rings changes hits and probability. Continuous simulations keep running
  after release. Notes and pickups can take time to reflect a gesture.
- On the eight newer generators either pad drives the same action, with
  right priority. Bouncing Ball, Spring Chain, Magnet Pendulum,
  Predator-Prey and Markov fire once. A full centre and a settled slew
  rearm the gesture. The audio thread publishes the fired state so the
  display can say **CENTRE TO REARM**. Holding an aim or reversing
  direction without a neutral sample cannot retrigger it.
- Tracker reads the gesture on the local step edge, including the first
  note. Left X moves up to seven scale steps in either direction. Left Y
  thins attacks or fills empty rows with a one-step note from the same
  phrase. A position-based draw uses seed, pass, track, phrase, step and
  lane independently of other random streams. Right X shifts by up to
  two tuning periods. Right Y moves velocity toward 1 or 100.
- LOOP uses a second read head for a ±half-region offset, beat divisions
  from 1/4 to 1/32, and jumps to slice starts inside the region or eight
  equal subdivisions. A 96-frame transition softens jumps. Stretch keeps
  its ordinary grain search running underneath while the performance
  head reads at the tuned sample rate. Release rejoins the timeline.
  Right Y uses the existing filter ramp so the repeat grid and pass
  timing stay fixed.

## Files and format

| Files | Change |
| --- | --- |
| `src/engine/engine.h`, `pads.c` | Fixed state, independent pair routing, smoothed right axes, Tracker edge lookup, tuning and level helpers, common flick latch |
| `src/engine/generators.c`, `tools.c`, `motion.c` | Polygon rotation, Life brush, bob, rain, flock and ring actions |
| `src/engine/engine.c`, `arpeggiator.c` | Generated register and velocity, Tracker transpose, fill, thinning and arpeggiator input |
| `src/engine/loop.c` | Performance head, region-safe slice selection, repeat clock, transitions and shared stereo interpolation |
| `src/engine/models.c`, `forces.c`, `duet.c` | Five flick tools share the rearm rule |
| `src/engine/bus.c`, `arrangement.c`, `song.c` | Return floors, outgoing lane semantics, load and save |
| `src/platform/queue.h` | Snapshot of the fired state and per-track replacement of old lanes |
| `src/ui/sticks.c`, `ui.h`, `editor.c` | Axis descriptors, modes, physical and virtual input, latch routing, readouts and clearing lanes |
| `src/ui/draw.c`, `small.h` | PLAY badges, selected mode, action feedback, hints, Moves labels and contextual help |
| `tests/sticks.c`, `ui.c`, `screens.py` | Audio, recording, compatibility, UI captures, badge pixels and README consistency |
| `README.md`, this report | Controls, persistence, validation and device checks |

No version bump. The optional v7/v8 comment
`#tf-pad2 track tick lx ly rx ry flags` uses the same limits, flag bits
and timing as `#tf-pad`. A per-lane mask distinguishes old playback,
including through scene fades. Older lanes retain send routing, zero
returns, Tracker and LOOP behaviour and the original model-specific
flick thresholds. Point edits and resaving preserve the tag. Recording
a track replaces only its lane with the new semantics. Mixed tags within
one lane are rejected. Old builds skip the new lanes and lose them on
resave. The baseline executable opened and rendered the
[mixed-format take](../../build/mixed-pads.tfly).

The four-axis `StickMap` table describes action names, ranges, units and
hold/flick behaviour. Percentages describe signed control travel.
The UI test exports its labels and checks the README rows in source ID
order. The render path uses fixed storage and the existing atomic pad
mailbox. No allocations, locks, file access or additional libraries
were added to rendering.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed. The targets used engine objects compiled once per flag set
  via `ENGINE`. The first sanitizer wrapper returned 143 after writing
  a complete log. A repeat in `build/asan` exited 0 with no ASan or
  UBSan diagnostics. Existing PCM hashes are `c29d9a0b`, `d8ff59a9`,
  `63078316` and `8f244947`.
- The 40 single-pad tests recorded through the live mailbox. Each
  four-point lane matched the expected take, including the latch and
  release. Masters and dry stem samples matched at 317 versus 113 + 204
  frames per call for 600 blocks. Between 206 and 600 dry blocks differed
  from neutral per case. Other checks cover both signs of scale shift,
  seed-dependent fill, full thinning, all four LOOP axes, real and
  fallback cuts, both returns, old/new lanes, malformed tags, arpeggiator
  priority on all 19 eligible sources and both pads on the five flicks.
- [make ui-test](../../build/ui.log) passed with dummy SDL and fake
  audio and MIDI endpoints. NORMAL and SMALL verify badge borders,
  action labels, mode switching, release, stopped feedback, flick
  state and Moves. The original RGB golden values remain unchanged.
  The PLAY check first verifies a new hash of the complete composite,
  then checks the original hash after restoring the five flat background
  patches beneath the added labels.
- [Whole-song comparison](../../build/compare.log) used the same two
  samples and `--whole --stems` on both desktop builds. All seven
  shipped songs, both fixtures, generated one-note BRICKSYNTH v1–6 files
  and eight generated v7 songs with old moves matched by `cmp` and
  [SHA-256](../../build/base.sha). Old moves covered Tracker, LOOP in
  Trim, Stretch and Repitch, Motion, Models, Forces and Dialogue.
  Demo remained 102,857 frames with SHA-256
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
- [./build.sh](../../build/arm.log) and
  [./build.sh desktop](../../build/desktop.log) passed without warnings.
  [ELF inspection](../../build/elf.log) shows 1,050,192 bytes on AArch64
  and 1,117,496 on x86-64. Both require at most glibc 2.29 and only
  SDL2, libm and libc directly.

## Desktop budget

Intel Core Ultra 9 285HX, native GCC 15.2 with `-O3`,
`-fno-math-errno` and `-ffp-contract=off`. [Medians and samples](../../build/medians.log) from
three alternating runs of `tests/budget.c` on CPUs 2 and 4. Higher
multiples of real time are faster. Each case covers 20 seconds of audio.

| Workload | 4928929 | TF-M41 |
| --- | ---: | ---: |
| Owner, four tools | 115.11× | 117.34× |
| Demo | 135.16× | 135.58× |
| Eight heavy tracks, REC and monitor | 45.57× | 45.69× |
| Same with eight live layers | 44.66× | 44.74× |
| Eight heavy tracks with 32 granular voices | 28.55× | 28.86× |
| Full FX, Motion and Granular | 26.20× | 27.05× |
| Eight arpeggiators, Ladder, FX, Motion and Voice | 29.30× | 29.59× |
| Full FX, Tracker, Ladder ×4 and Saw | 38.04× | 38.32× |
| Full FX, Models and Granular | 27.34× | 27.70× |
| Full FX, Forces and Granular | 27.41× | 27.27× |
| Full FX, Dialogue and Granular | 27.72× | 27.80× |
| Eight stereo LOOP tracks in Stretch with sends | 152.51× | 152.80× |
| Owner arrangement fade, FX and ramp | 53.87× | 54.14× |

The first pair overlapped other verification work. Small differences
are within the spread of these runs. The [before](../../build/old-3.log)
and [after](../../build/new-3.log) eight-track cases each produced
3,650 full blocks and 5,263 attacks over 960,000 frames. All recording
runs reported zero drops, including paced 2× recording with preview
on and off. [make budget-aarch64](../../build/cross-budget.log) also
cross-compiled successfully.

For a separate stress check on CPUs 8 and 10, a local variant of the
benchmark moved each axis by one unit every four 256-frame callbacks,
cycling from −63 to +63 with different phases on all eight tracks. On TF-M41, [neutral](../../build/neutral.log)
and [moving](../../build/active.log) measured 35.65× and 35.34× with
REC and monitor. The gestures raised attacks from 5,263 to 5,666
with zero drops. Eight stereo Stretch loops measured 139.75× and
133.91×. These are single runs with a different CPU affinity.

SDL software drawing used three runs on CPU 6, sampling 257 playing
frames per case. The [old](../../build/draw-base1.log) and
[new](../../build/draw-new1.log) eight-tile views peaked at 344 and
361 calls. The median cost increased by 14.8 µs per frame.

| PLAY view | Before, µs/frame | After, µs/frame |
| --- | ---: | ---: |
| NORMAL Tools | 673.6 | 684.4 |
| NORMAL Motion | 858.1 | 872.7 |
| NORMAL Owner, eight tiles | 1,108.5 | 1,123.3 |
| SMALL Owner, page 1 | 287.9 | 301.4 |
| SMALL Owner, page 2 | 258.9 | 247.0 |

## Screenshots

These links point to local, ignored build artifacts. Run `make ui-test`
to regenerate the PNGs in both layouts.

| State | NORMAL | SMALL |
| --- | --- | --- |
| PLAY badges and header | [NORMAL](../../build/play.png) | [SMALL](../../build/small-play.png) |
| Stopped gesture | [NORMAL](../../build/stick-stopped.png) | [SMALL](../../build/small-stick-stopped.png) |
| FX filter | [NORMAL](../../build/stick-filter.png) | [SMALL](../../build/small-stick-filter.png) |
| Tracker | [NORMAL](../../build/stick-tracker.png) | [SMALL](../../build/small-stick-tracker.png) |
| LOOP | [NORMAL](../../build/stick-loop.png) | [SMALL](../../build/small-stick-loop.png) |
| Bouncing Ball | [NORMAL](../../build/stick-throw.png) | [SMALL](../../build/small-stick-throw.png) |
| Spring Chain | [NORMAL](../../build/stick-pluck.png) | [SMALL](../../build/small-stick-pluck.png) |
| Steer | [NORMAL](../../build/stick-steer.png) | [SMALL](../../build/small-stick-steer.png) |
| Two pads | [NORMAL](../../build/stick-xy.png) | [SMALL](../../build/small-stick-xy.png) |
| Button controls | [NORMAL](../../build/stick-buttons.png) | [SMALL](../../build/small-stick-buttons.png) |
| Arpeggiator | [NORMAL](../../build/arpeg-play.png) | [SMALL](../../build/small-arpeg-play.png) |
| Moves help | [NORMAL](../../build/stick-help.png) | [SMALL](../../build/small-stick-help.png) |
| Moves editor | [NORMAL](../../build/stick-editor.png) | [SMALL](../../build/small-stick-editor.png) |

## Device checks still open

- Neither AArch64 binary was run. On the Brick Pro, measure eight heavy
  tracks with REC while moving both sticks and changing pages. Compare
  with the prior audio load of about 33% of one core, 2.55 ms maximum
  callback, zero overruns and 7–16% UI load.
- Verify physical centre drift, flick rearming, click latches and
  shoulder combinations. Check badge contrast and readout duration
  at handheld size, particularly on SMALL.
- Listen for the first echo on a dry mix, any unwanted spill from other
  sends, LOOP jump and release clicks, and the response time of Orrery
  and Fireflies. The render tests measure signal changes. Perceived
  loudness and feel still need a listening test.
- No physical audio or MIDI devices, private songs or optional sound
  packs were used. Legacy BRICKSYNTH coverage used generated examples.
