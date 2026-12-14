<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M38 · Bouncing Ball, Logistic Map, 1D Automaton and source paging

2026-12-14 · `tf-m38` · baseline `81d650b`

The picker now has 15 sources on two pages. **Menu → Load Song → Models**
plays all three new sources. From Demo press left four times, then A twice
and Start. The example runs for 12 bars at 112 BPM in A minor pentatonic.
It uses Marimba, Soft Keys and Oak Pluck, with height moving pan, x moving
room send and row changes moving cutoff.

[Listen to the whole example](../../build/tumblefly-models.wav) or its dry stems
[T1](../../build/tumblefly-models-T1.wav), [T2](../../build/tumblefly-models-T2.wav)
and [T3](../../build/tumblefly-models-T3.wav). The release render has 1,234,286
stereo frames at 48 kHz, 16-bit. The master peak is 0.519 of full scale.
The renders, screenshots and logs below are local artifacts in `build/`.

## Playing and editing

- Press **X** on PLAY or tap **A** on the first Advanced SOURCE row.
  The picker opens at **NOW**. **L/R** switch pages and retain position
  where possible. Left/right walk through the rows. Up/down keep the
  column. Both cross page boundaries, wrap and skip empty slots.
  **Y** toggles the saved preview preference, **Start** toggles transport,
  **A** accepts and **B/Menu** cancels. Preview uses the track sound while
  the original keeps time. REC includes the preview.
- Page 1 contains Write, Chaos and Physics. Bouncing Ball belongs with
  the mechanical sources. Logistic Map belongs with Butterfly and Double
  because its main control moves between periodic and chaotic behaviour.
  Page 2 contains Texture and Rhythm. The automaton sits alongside the
  clocked rhythms because it can drive four drum lanes from the same row.
  Remove Track occupies the last slot when another track can stay on.
- **Y** on PLAY opens SOUND. Advanced SOURCE adds the remaining controls.
  Use **A + left/right** for small changes, **A + up/down** for large ones,
  **B** for defaults and **Menu + left/right** for undo/redo.
- **Menu + X** on PLAY enables Steer. Either stick works, with priority
  given to an active right stick. With an arpeggiator, the right stick
  retains rate and gate and the left steers. For buttons use **Menu + R**
  or **Menu + L**, release Menu and hold the shoulder while using the
  D-pad. **A** latches the pad. **Menu + Y** opens Moves for recording.
- **Select + down** on SOURCE records Rec Steps into phrases.
  **Menu → Record Notes** records model hits before harmony and
  arpeggiation, including patch, velocity and a nominal six-local-tick
  gate. Use Generator input with an active arpeggiator. The existing
  note grid, lane limits and Undo Note Take apply. Switch to Tracker
  (Phrases) to hear the captured part.

| Source | Simple SOUND | Steering |
| --- | --- | --- |
| Bouncing Ball | Balls, Restitution, Drop Height | Aim horizontally, push down once to throw, release to rearm |
| Logistic Map | R, Rate, Octaves | Sweep toward 2.8 or 4.0, release to return to saved R |
| 1D Automaton | Rule, Rate, Max Notes | Flip the cell at the horizontal position each generation. Vertical movement can select the centre |

## Engine and display

Each track uses its existing seeded generator, control callback (64 frames
at 48 kHz), local clock, scale and shared note path. The sources inherit
instrument selection, tuning, chord follow, roles, harmony, arpeggiation,
MIDI Out, voice allocation, mute, solo, scenes and dry stems. Muted
simulations keep time. Disabling clears the generator and signals and
skips simulation. The state uses fixed arrays and unions. No allocation,
locking, drawing or file I/O was added to audio rendering.

**Bouncing Ball.** In units of the first fall time the height is
`v² − a²`, where `a` is signed time from the apex. The first ball starts
at full height. The others have seeded shorter falls. One height unit
is a sixteenth or 100 ms at normal track speed. Each contact carries
fractional time into the next arc, scales velocity by 0.50–0.95 and
plays a softer attack. The roll ends before the next flight would take
31.25 ms or less. Each ball has a 32 Hz attack ceiling. Resting balls
drop immediately or at a local beat or bar. A throw can wake one.
Tilt causes horizontal travel with reflecting walls. Two to four zones
add successive scale steps when tilted. Each ball has a starting degree.
Drift adds −4 to +4 per bounce, with the result clamped to degrees 0–48.

**Logistic Map.** At each chosen local quarter, eighth or sixteenth,
iterate `x = r × x × (1 − x)` once. R uses thousandths. SOUND steps by
0.010 and Advanced by 0.001 or 0.100. The control update smooths the
live R toward its target. Melody plays every value across one to four
octaves. Rhythm plays the root on rising threshold crossings. Both plays
mapped pitches on the same crossings. Period Quantise ranks levels over
the pitch range after three matching cycles of length 1–8 within 0.000001.
It leaves the recurrence intact. The tile combines a sampled bifurcation
diagram, live R marker and cobweb of the latest 25 values.

**1D Automaton.** Play the seed first, then form the next 8–32 bits
from left, centre and right using rule 0–255. Edges wrap or read zero.
**X** cycles 30, 90, 110, 184, 54 and 150. Seed can be Single, seeded
Random or Previous. **X on Seed** in Advanced saves the displayed row
and selects Previous. An explicit capture keeps restarts and exports
repeatable. Before capture the stored row has bit 8 set. Width masks
the row, so an empty seed is possible. Priority rotates through columns
and Max Notes caps attacks at 1–6 per generation. Drum Lanes triggers
each occupied quarter once, using the first four pad assignments where
present and the track patch otherwise. The display scrolls 24 rows.

PLAY and SOURCE use the live state and light up on hits. The picker caches
one background texture per page and redraws only the selected miniature
as animated content. Batched discs, rectangles and lines keep submission
counts bounded. The bifurcation samples are prepared once on the UI side.

## Persistence and compatibility

The existing v7/v8 format and source IDs 0–11 remain intact. Two optional
comment records carry the new state. A version bump would have prevented
older readers from opening otherwise playable arrangements.

- `#tf-model scene track type` precedes 27 integers in the order documented
  in [README](../../README.md). Scene −1 is the song. Other numbers refer to
  zero-based scenes and follow `#tf-order`. Types 12, 13 and 14 activate
  the models. Type 0 preserves edited settings while another source plays.
  Inactive defaults need no record. Ordinary source lines retain Tracker
  as the fallback for active models. LOOP keeps its original eleven fields.
- `#tf-model-mod slot input target destination amount` carries routes for
  inputs 362–409. For track `t` starting at zero, add offsets 0–5 to
  `362 + 6*t` for impact envelope, maximum height, x, normalized R, live
  density and changed fraction. All are unipolar and inactive inputs are
  zero. The impact envelope decays from full scale in 125 ms.
- Old readers ignore the extensions and play linked phrases if present.
  Resaving with an older build drops these settings. The baseline desktop
  binary opened Models and rendered the expected silent master and three
  silent stems because its fallback phrases contain no notes. Both builds
  also loaded and rendered the scene round-trip fixture.
- Compared `--whole --stems` with desktop binaries built before and after
  the changes for Demo, Sounds, Tools, Motion, both repository fixtures
  and generated one-note BRICKSYNTH v1–6 files. All **12 masters and
  38 stems** matched byte for byte. The [SHA-256 list](../../build/compare.log)
  includes Demo at `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  No existing song or golden was changed.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `tools.h`, `models.c` | Appended types, settings, signals, bounded state, exact arcs, maps and row rules |
| `src/engine/tools.c`, `generators.c` | Seeded reset, live edits, control updates, local steps and modulation clearing |
| `src/engine/engine.c`, `pads.c` | Note takes, disabled-track cleanup and right-pad steering |
| `src/engine/song.c` | Defaults, limits, validation, optional model and modulation records, fixed LOOP record size |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Paging, load-only file, SOURCE and SOUND controls, presets, capture, Randomise and undoable edits |
| `src/ui/draw.c`, `models_draw.h`, `small.h` | Both layouts, visualizations, MODS names, hints and help |
| `src/ui/record.c`, `sticks.c` | Take eligibility, arpeggiator input checks and steering with latches |
| `tools/models.c`, `app/songs/models.tfly` | Reproducible factory example |
| `Makefile`, `build.sh`, `tools/package.py` | Include Models in UI fixtures, both builds and all three archives |
| `tests/sources.c`, `sticks.c`, `test.c` | Model behaviour, recording, replay, stems, persistence and preview coverage |
| `tests/ui.c`, `screens.py`, `draw_calls.c`, `budget.c` | Controller paths, captures, submission counts and eight-track load |
| `README.md`, `docs/reports/TF-M38-REPORT.md` | Playing guide, settings, format and evidence |

## Tests and builds

- [`make test`](../../build/test-final.log) and
  [`make sanitize`](../../build/sanitize-final.log) both exited 0. GCC
  15.2 compiled the engine once per flag set and the Make targets received
  those objects through `ENGINE`. The ASan/UBSan run used a separate copy
  under `build/` to isolate generated fixtures. No sanitizer diagnostics.
  PCM goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`.
- At 300 BPM and 4× speed, 600 seconds per source gave **62,988**
  Bouncing Ball, **48,000** Logistic and **287,992** Automaton attacks.
  Finite PCM, bounded state, signal ranges, inactive signals and rate
  ceilings passed. Separate tests checked geometric spacing, decreasing
  velocities, re-drop, free time, tilt and drift, exact map iterations,
  cycles 1/2/4/8/3, rising crossings, every rule and neighbourhood,
  fixed and wrap edges, 32-bit seeds, note caps and drum patches.
- Six-second PCM and trigger frames matched with 1- and 509-frame
  calls. Rec Steps captured 30, 32 and 48 notes respectively. Each
  five-second example master and dry stem matched on repeat and changed
  with the seed. Song and scene reload preserved inactive settings.
  Out-of-range parameters and malformed extensions failed transactionally.
  Both pads changed each source's dry stem and matched across 317 versus
  113 + 204 frames. The 22-scale sweep, chord follow, all 220 instrument
  combinations, arpeggiator, queued MIDI attacks, note take and undo passed.
- [`make ui-test`](../../build/ui-final.log) exited 0 with dummy SDL and
  fake audio/MIDI endpoints. Both layouts opened on each of the 15 sources
  and traversed the full grid from every starting tile. The suite checked
  page changes during preview, preview-off PCM, cancellation, REC, removal,
  containment of animation, model edits, undo, presets, Previous, MODS,
  Steer, note recording and Randomise. Existing screenshot hashes passed.
- [`./build.sh`](../../build/arm.log) and
  [`./build.sh desktop`](../../build/desktop.log) passed with zero warnings.
  The Cortex-A53 AArch64 executable is 978,400 bytes and x86-64 is
  1,042,144 bytes. [ELF inspection](../../build/elf.log) found GLIBC_2.29
  as the highest requirement on each and only `libSDL2-2.0.so.0`,
  `libm.so.6` and `libc.so.6` as direct dependencies.
  [`make budget-aarch64`](../../build/release-final.log) also passed.
  Regenerating Models reproduced the factory file byte for byte.
  `python3 tools/package.py` and [`python3 tests/packages.py`](../../build/packages.log)
  verified all three archives and the simulated launcher upgrades.

## Screenshots

Run `make ui-test` to regenerate the PNGs. The PLAY pair shows all three
animated tiles together.

| View | NORMAL · 1024×768 | SMALL · 640×480 |
| --- | --- | --- |
| Models on PLAY | [models-play](../../build/models-play.png) | [small-models-play](../../build/small-models-play.png) |
| Picker 1/2 | [models-picker-1](../../build/models-picker-1.png) | [small-models-picker-1](../../build/small-models-picker-1.png) |
| Picker 2/2 | [models-picker-2](../../build/models-picker-2.png) | [small-models-picker-2](../../build/small-models-picker-2.png) |
| Picker during REC | [picker](../../build/picker.png) | [small-picker](../../build/small-picker.png) |
| Preview off | [picker-off](../../build/picker-off.png) | [small-picker-off](../../build/small-picker-off.png) |
| Remove Track | [picker-remove](../../build/picker-remove.png) | [small-picker-remove](../../build/small-picker-remove.png) |
| Bouncing Ball SOUND | [sound-bounce](../../build/sound-bounce.png) | [small-sound-bounce](../../build/small-sound-bounce.png) |
| Logistic Map SOUND | [sound-logistic](../../build/sound-logistic.png) | [small-sound-logistic](../../build/small-sound-logistic.png) |
| 1D Automaton SOUND | [sound-automaton](../../build/sound-automaton.png) | [small-sound-automaton](../../build/small-sound-automaton.png) |
| Bouncing Ball SOURCE | [bounce](../../build/bounce.png) | [small-bounce](../../build/small-bounce.png) |
| Logistic Map SOURCE | [logistic](../../build/logistic.png) | [small-logistic](../../build/small-logistic.png) |
| 1D Automaton SOURCE | [automaton](../../build/automaton.png) | [small-automaton](../../build/small-automaton.png) |
| Modulation | [models-mods](../../build/models-mods.png) | [small-models-mods](../../build/small-models-mods.png) |
| Simple help | [simple-help](../../build/simple-help.png) | [small-simple-help](../../build/small-simple-help.png) |
| Models help | [models-help](../../build/models-help.png) | [small-models-help](../../build/small-models-help.png) |

## Desktop budget

GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, Intel Core Ultra 9
285HX, `taskset -c 2,4`. Each cell is median throughput across three
20-second passes, in multiples of real time. Higher is faster. The
comparison uses [before 1](../../build/before.log), [2](../../build/before2.log),
[3](../../build/before3.log) and [after 3](../../build/after3.log),
[4](../../build/after4.log), [5](../../build/after5.log). Two earlier
after runs overlapped the sanitizer suite and measured
[27.48×](../../build/after.log) and [27.33×](../../build/after2.log)
for Models. The final three ran separately.

| Workload | Before | TF-M38 |
| --- | ---: | ---: |
| Owner fixture | 120.07× | 118.73× |
| Benchmark demo | 136.43× | 135.81× |
| Eight heavy tracks + REC + monitor | 45.95× | 45.87× |
| Granular, 32 voices + REC + monitor | 29.37× | 29.01× |
| Motion + full FX + Granular + REC + monitor | 27.55× | 27.25× |
| Tracker 4× ratchets + Ladder + full FX + REC + monitor | 39.44× | 39.07× |
| Models + full FX + Granular + REC + monitor | — | 27.87× |

Median throughput on the existing eight-track REC workload fell by 0.17%.
Other existing workloads in the table measured 0.45–1.23% lower. These
small differences need checking on the target CPU. The new Models workload
ranged from 27.72× to 28.22× in the three separate runs.

The new 240 BPM pass alternates the models across all eight tracks.
Three use four balls each at 0.95 restitution with immediate re-drop.
Three use R = 3.983 and period quantisation. Two use 32 cells with
six simultaneous notes allowed at sixteenth rate. All send to both
effects and each has a model-to-pan route. The pass produced 8,724
attacks, occupied all 32 voices for 3,727 of 3,750 blocks and recorded
all 960,000 frames with zero drops. The benchmark subtracts waits for
the WAV writer. Separate paced runs at twice real time with preview
off and on also had zero drops.

The SDL software renderer timed 257 frames per PLAY view or selected
picker tile. The counts exclude presentation and state changes.

| View | Peak draw submissions | Mean CPU time per frame |
| --- | ---: | ---: |
| Models PLAY, NORMAL | 103 | 554.1 µs |
| Models PLAY, SMALL | 91 | 232.0 µs |
| Source picker playing, NORMAL | 88 | 332.9 µs |
| Source picker stopped, NORMAL | 88 | 324.8 µs |

The slowest playing picker tile averaged 410.9 µs. The one-time picker
cache preparation took 6.89 ms on this run.

## Device questions and limits

- On Brick Pro, how do the original eight-track workload and the Models
  pass compare with the previous callback budget, maximum time and zero
  overruns? Check REC, monitoring and continuous preview changes together.
- Does the extra cached picker page fit comfortably? Check frame pacing,
  the R marker, cell highlights and readability in both layouts while
  switching pages. Try short throws and centre-cell flips using buttons.
- Do repeated hits and dense rows sound balanced on handheld output,
  and do external MIDI notes and gates remain clean under load?

No device, physical controller, real audio endpoint or external MIDI
hardware was used. AArch64 was cross-built only. Cross-architecture PCM
identity and device CPU remain unverified. Compatibility comparisons
covered repository songs and generated legacy fixtures. Private songs
were unavailable. The optional CC0 audio pack was absent, so pack tests
covered metadata, routing and fallback. Actual pack audio was untested.
