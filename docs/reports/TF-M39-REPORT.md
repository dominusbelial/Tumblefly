<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M39 · Spring Chain, Magnet Pendulum and Sandpile

2026-12-14 · Worktree and branch `tf-m39` · Starting revision `625bdef`

**Menu → Load Song → Forces** plays all three sources. From Demo press
Left five times, A twice and Start. The [load-only song](../../app/songs/forces.tfly)
runs for 12 bars at 104 BPM in D minor pentatonic. Save edits in slots 01–16.

[Listen to Forces](../../build/tumblefly-forces.wav) ·
[Spring Chain](../../build/tumblefly-forces-T1.wav) ·
[Magnet Pendulum](../../build/tumblefly-forces-T2.wav) ·
[Sandpile](../../build/tumblefly-forces-T3.wav)

The 48 kHz stereo PCM16 export has 1,329,231 frames. Peak amplitudes are
0.472 for the master and 0.166, 0.241 and 0.364 for the dry stems.
Oak Pluck moves in stereo with the string. A four-magnet Sun Bell follows
Dm, Gm and Am, with speed increasing the room send. A 7 × 7 Marimba
grid plays columns, with avalanche size opening its filter.
[Audio measurements](../../build/audio-check.log) and other build links
refer to ignored local artifacts in this worktree.

## Playing and editing

- Press **X** on PLAY or tap **A** on Advanced SOURCE's first row.
  **L/R** change pages, **Y** toggles preview, **A** chooses and **B**
  cancels. Sandpile joins Rhythm on page 2 because drops and drum bursts
  follow the local grid. Spring Chain and Magnet Pendulum share Physics
  on page 3 because continuous motion drives their timing. The previous
  fifteen sources keep their tile positions. Remove Track moves to page 3
  when available.
- **Y** on PLAY opens SOUND. Advanced SOURCE adds the other parameters,
  including Probe Position and Play By. Use **A + left/right** for fine
  changes, **A + up/down** for coarse changes, **B** to reset and
  **Menu + left/right** for undo and redo. **Y** on SOURCE opens help.
- **Menu + X** on PLAY switches to Steer. Either stick works. The right
  stick wins when both move, except with arpeggiation when it keeps rate
  and gate. For buttons, press **Menu + R** or **Menu + L**, release
  Menu and hold the shoulder while moving the D-pad. **A** latches.
  **Menu + Y** opens Moves for automation.
- During playback use **Select + down** on SOURCE for Rec Steps, or
  **Menu → Record Notes** for a note take. Use Generator input for an
  active arpeggiator. The take captures the input pitches, patch and
  levels before arpeggiation and harmony layers. Each gate is six local
  ticks. Rec Steps keeps the last attack per lane in a grid bin. Tracker
  plays the stored result. Normal voice, grid and take limits apply.

| Source | Simple SOUND | Steer |
| --- | --- | --- |
| Spring Chain | Masses, Tension, Pluck Rate | Aim horizontally, push up or down, release vertically to rearm |
| Magnet Pendulum | Magnets, Strength, Friction | Nudge in any direction, return to centre before nudging again |
| Sandpile | Grid, Drop Rate, Max Notes | Hold over a cell to add four grains per local sixteenth, or per scheduled drop in Stick mode |

## Design

Each generator starts with the song seed mixed with its track number.
The existing 64-frame control callback runs at 750 Hz at 48 kHz. Track
speed scales simulation time. The local step clock schedules plucks,
bar limits and grain drops, including swing and tempo changes. Fixed
arrays and the existing generator and scene unions hold all state.
No heap allocation, locking, file access or rendering of graphics was
added to the audio path.

**Spring Chain.** Velocity Verlet advances 6–24 unit masses using the
discrete second difference and fixed zero endpoints. Wave speed is
9 + 0.45 × Tension in mass spacings per second. The largest dimensionless
step is 0.288 at 4× speed, below the stability limit of one. Drag scales
velocity each tick. Pulls displace one mass by a seeded 0.65–1.0 and
release it from rest. Automatic timing ranges from a bar to sixteenths,
or Manual leaves it to the player. Returning waves continue through each
pluck. The fastest crossing in a control interval above 0.16 in wave
units wins, with a 24 attacks/s ceiling. Pitch ascends by scale degree.
The whole range shifts together at high roots. Kinetic plus spring
energy is compressed to 0–1. The separate probe reads signed displacement
clipped to ±1. The drawing batches the spring wire and mass and hit discs.

**Magnet Pendulum.** A fixed RK4 step integrates a planar restoring force,
linear friction and three to five equally spaced attractive poles. A
vertical clearance squared of 0.024 softens the inverse-square force.
The bob starts from a seeded angle and radius. Entry within 0.18 of a
pole sounds its note, rearmed outside 0.24. Speed controls level and
attacks are capped at 24/s. With an active chord and Follow or Harmony,
the poles map to successive chord tones. Otherwise they use alternate
scale degrees. Within 0.08 and below speed 0.24 for 100 ms the bob gives
a level-100 accent. After 200 ms it releases again. A 1–8 local bar
timeout can start the next run sooner. Signals are nearest distance
and speed divided by seven, each capped at one. The UI fades a 64-point
trail in four batches. The optional basin map was omitted.

**Sandpile.** The initial stable board has 1–3 seeded grains per cell
and three at the centre. Centre and Random add one grain per scheduled
drop. Stick waits for steering. A fixed FIFO queues each cell as it
reaches four. A topple subtracts four, distributes to orthogonal
neighbours and discards grains outside the board. Each addition fully
stabilises before the next. The first 1–6 topples share a single note
budget across automatic and steered additions in the step. Rows ascend
from the bottom or columns from the left. Drum Lanes divides columns
into four groups and uses the matching pads with track-patch fallback.
Signals are last avalanche size divided by cell count, capped at one,
and total grains divided by three times cell count. The UI batches cells
by colour, marks the latest drop and flashes topples and hits.

All three use the shared note path for track instruments, sample and
preset selection, scale and chord handling, roles, arpeggiation and MIDI
Out. Mute and solo preserve the running simulation. Disabled tracks
clear state and signals and skip updates. Changing mass, magnet or grid
count resets the corresponding simulation. Randomise varies the controls
and melodic patches on enabled tracks. A repeat UI run caught an occasional
identical parameter roll. The count or grid side now always changes.

## Files and compatibility

| Files | Changes |
| --- | --- |
| `src/engine/forces.c`, `engine.h`, `tools.h` | Models, state, parameters, notes, clocks and signal IDs |
| `src/engine/models.c`, `generators.c`, `engine.c`, `pads.c` | Reset, live edits, updates, ascending pitch range, preview and disabled-track cleanup, steering comment |
| `src/engine/song.c` | Limits, defaults, validated song and scene extensions, routing |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Example loading, picker order, editable rows, modulation jumps and Randomise |
| `src/ui/draw.c`, `small.h`, `models_draw.h`, `forces_draw.h` | Both layouts, cached picker, tile and editor art, labels, hints and help. Completed the Advanced SONG abbreviation table for IDs 12–17 and added a compile-time size check |
| `tools/forces.c`, `app/songs/forces.tfly` | Reproducible factory song |
| `Makefile`, `build.sh`, `tools/package.py` | Include Forces in the UI fixture, both builds and all three packages |
| `tests/sources.c`, `budget.c`, `ui.c`, `screens.py`, `draw_calls.c` | Simulation and render coverage, stress case, controller tests, captures and drawing measurements |
| `README.md`, this report | Playing guide, stick table, format and verification |

No version bump. The old v7/v8 records and ID ranges stay intact.
`#tf-force scene track type` carries 15 integers in the
[documented order](../../README.md#songs). Scene −1 is the main song.
Scene entries follow `#tf-order`. Type 15, 16 or 17 activates the
corresponding source. Type 0 preserves inactive edits, and inactive
defaults are omitted. `#tf-force-mod` carries routes for inputs 410–457.
Offsets 0–5 at `410 + 6*t` give Spring, Probe, Nearest, Speed, Topples
and Fill for zero-based track t. Only Probe is bipolar.

Earlier readers see Tracker and skip the new comments. They can play
linked phrases but lose the new settings on resave. The starting build
opened both Forces and the generated scene fixture. Its Forces master
and three stems were silent as expected for empty Tracker patterns.

Before editing I built the [original desktop binary](../../build/baseline.log).
With the same sample bank, complete `--whole --stems` exports for Demo,
Sounds, Tools, Motion, Models, owner-4tools, Prism Drift and generated
one-note BRICKSYNTH v1–6 songs matched by `cmp` and
[SHA-256](../../build/sha256.log). All [13 masters and 41 stems](../../build/compare.log)
matched byte for byte. Demo SHA-256 remained
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Existing shipped songs, fixtures, PCM and screenshot goldens are unchanged.

## Tests and build evidence

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  exited 0. GCC 15.2 compiled the engine once per flag set, supplied as
  `ENGINE` objects to Make. Sanitized fixtures ran in a separate copy
  under `build/`. No ASan or UBSan diagnostics. PCM hashes stayed
  `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`.
- Six-second PCM and attack records matched at 1 versus 509 frames per
  call. Five-second master and all three stem renders matched on repeat
  and changed with a different seed. Both Steer pads changed each dry
  stem with identical playback in 317 versus 113 + 204 frame blocks.
- Checks include all 22 scales, chord follow, 280 generator/instrument
  combinations including samples, queued MIDI attacks, generator
  arpeggiation, phrase insertion, note take and undo, mute/solo, disabled
  cleanup, scene recall, inactive settings and malformed record rejection.
  The focused tests checked reflection, decay, symmetric waves, high-root
  ordering, timed releases, settle accents, chord tones, edge losses and
  pad selection. A saturated 12 × 12 board produced 364 topples and
  matched an independent scan solver at each note cap from one to six.

| Source | Attacks in 6 s | Rec Steps notes | Attacks in 600 s at 300 BPM and 4× |
| --- | ---: | ---: | ---: |
| Spring Chain | 109 | 63 | 12,611 |
| Magnet Pendulum | 13 | 6 | 9,710 |
| Sandpile | 70 | 39 | 104,161 |

The long runs checked finite PCM, bounded model state, note ceilings and
active and inactive modulation ranges. They used 24 masses with maximum
tension and minimum damping, five magnets with maximum strength and
minimum friction, and a 12 × 12 pile with cap six.

- [make ui-test](../../build/ui-release.log) exited 0 using dummy SDL
  drivers and test endpoints. Both layouts traversed the picker from
  each of 18 sources. The tests exercised preview across pages,
  cancellation, removal, both example loads, SOUND, every new SOURCE
  row and undo, steering, recording, modulation and Randomise.
- [./build.sh](../../build/arm.log) and
  [./build.sh desktop](../../build/desktop.log) completed without warnings.
  The AArch64 Cortex-A53 executable is 1,015,984 bytes and the x86-64
  executable is 1,071,296 bytes. [ELF inspection](../../build/elf.log)
  found a maximum GLIBC_2.29 on both and only SDL2, libm and libc as direct
  dependencies. [make budget-aarch64](../../build/cross-budget.log) passed.
- Rebuilding the song reproduced the shipped file byte for byte.
  `python3 tools/package.py` and [python3 tests/packages.py](../../build/packages.log)
  passed for all three archives and simulated upgrades.

## Screenshots

Run `make ui-test` to regenerate the PNGs. PLAY shows all three tiles together.

| View | NORMAL · 1024 × 768 | SMALL · 640 × 480 |
| --- | --- | --- |
| PLAY | [forces-play](../../build/forces-play.png) | [small-forces-play](../../build/small-forces-play.png) |
| Spring Chain SOURCE | [spring](../../build/spring.png) | [small-spring](../../build/small-spring.png) |
| Magnet Pendulum SOURCE | [magnet](../../build/magnet.png) | [small-magnet](../../build/small-magnet.png) |
| Sandpile SOURCE | [sandpile](../../build/sandpile.png) | [small-sandpile](../../build/small-sandpile.png) |
| Spring Chain SOUND | [sound-spring](../../build/sound-spring.png) | [small-sound-spring](../../build/small-sound-spring.png) |
| Magnet Pendulum SOUND | [sound-magnet](../../build/sound-magnet.png) | [small-sound-magnet](../../build/small-sound-magnet.png) |
| Sandpile SOUND | [sound-sandpile](../../build/sound-sandpile.png) | [small-sound-sandpile](../../build/small-sound-sandpile.png) |
| Picker 2/3 | [forces-picker-2](../../build/forces-picker-2.png) | [small-forces-picker-2](../../build/small-forces-picker-2.png) |
| Picker 3/3 | [forces-picker-3](../../build/forces-picker-3.png) | [small-forces-picker-3](../../build/small-forces-picker-3.png) |
| SONG | [forces-song](../../build/forces-song.png) | [small-forces-song](../../build/small-forces-song.png) |
| MODS | [forces-mods](../../build/forces-mods.png) | [small-forces-mods](../../build/small-forces-mods.png) |
| Help | [forces-help](../../build/forces-help.png) | [small-forces-help](../../build/small-forces-help.png) |

## Desktop budget

Intel Core Ultra 9 285HX, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`,
`taskset -c 2,4`. [Medians](../../build/isolated.log) are multiples of
real time for 20 seconds in 3,750 blocks of 256 frames. Higher is faster.
The comparison uses [before 1](../../build/before1.log), [2](../../build/before2.log),
[3](../../build/before3.log) and [after 4](../../build/after4.log),
[5](../../build/after5.log), [6](../../build/after6.log). The
[first three after runs](../../build/medians.log) overlapped other
verification work and gave 27.43× for Forces. I repeated them after
those jobs finished.

| Workload | Before | TF-M39 |
| --- | ---: | ---: |
| Owner fixture as saved | 119.35× | 118.60× |
| Benchmark demo, Prism Drift | 136.17× | 135.98× |
| Eight heavy tracks + REC + monitor | 45.88× | 45.89× |
| Granular, 32 voices + REC + monitor | 28.85× | 29.12× |
| Motion + full FX + Granular + REC + monitor | 27.23× | 27.33× |
| Tracker 4× ratchets + Ladder + full FX + REC + monitor | 39.00× | 38.64× |
| Models + full FX + Granular + REC + monitor | 27.87× | 27.85× |
| Forces + full FX + Granular + REC + monitor | — | **27.64×** |

All listed existing medians changed by less than 1% in either direction.
The new 240 BPM stress song runs three 24-mass chains at full tension
with sixteenth plucks, three five-pole pendulums with strength 100
and friction 5, and two 12 × 12 piles at sixteenth rate with cap six.
All eight tracks route a signal to pan and send to both effects.
The run produced 2,894 attacks and filled all 32 voices for 3,704 blocks.
Each pass recorded all 960,000 frames with zero drops. Timing excludes
waits for the WAV writer. Paced owner runs at twice real time also
reported zero drops with preview off and on.

The [SDL software measurements](../../build/ui-release.log) cover
257 playing draws per view or picker selection. Counts exclude state
changes and presentation. The three-page picker cache took 8.35 ms to
prepare once before audio starts.

| View | Peak submissions | Mean CPU time per draw |
| --- | ---: | ---: |
| Forces PLAY, NORMAL | 98 | 534.0 µs |
| Forces PLAY, SMALL | 90 | 226.4 µs |
| Source picker playing, NORMAL | 88 | 298.8 µs |
| Source picker stopped, NORMAL | 88 | 290.3 µs |

## Device questions and limits

- Does the Brick Pro maintain its original callback budget and zero
  overruns with eight active simulations, monitoring and REC? Compare
  the existing heavy case, the Forces pass and worst simultaneous bursts.
- Check frame pacing and memory with three cached picker pages. Are the
  spring hits, trail and 12 × 12 flashes legible on both layouts?
- Check physical stick and shoulder rearming, rapid nudges, latches,
  external MIDI gates, voice stealing and balance on handheld speakers.

No hardware, real audio endpoint, physical controller or external MIDI
device was used. ARM execution, target CPU and cross-architecture PCM
identity remain unverified. The optional CC0 audio pack was absent.
Pack checks covered metadata, slot selection and missing-pack fallback.
Compatibility testing covered repository files and generated legacy
fixtures. The work is uncommitted in `tf-m39`.
