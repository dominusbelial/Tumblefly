<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M11 · Five new note sources

Implemented on `tf-m11` from `f5ad3f3`. The eight-track Motion stress
case ran at **30.52× real time** with 32 Granular voices, REC and monitoring.
The five animated tiles peaked at **475 SDL draw calls per frame**.
All four legacy whole-song renders matched the starting revision byte for
byte. All requested workstation checks passed. Changes remain uncommitted.
Git could not create the worktree index lock on the read-only filesystem.

[Listen to Motion](../../build/sources/motion.wav) ·
[See PLAY](../../build/motion-play.png) ·
[Open the song](../../app/songs/motion.tfly) ·
[See its six routes](../../build/motion-mods.png)

## Play and edit

From **Menu → Load Song** with Demo selected, press **Left three times**
for **Motion**, then **A twice** and **Start**. One Left still selects
Sounds and two select Tools. Motion is load-only. Save edits in slots 01–16.

| Where | Controls |
| --- | --- |
| PLAY | D-pad selects a track. A toggles mute. Y opens SOUND. X cycles Tracker → Tumbler → Butterfly → Orrery → Fireflies → Life → Pendulums → Double → Rain → Swarm → Rings → Tracker. I kept the cycle without adding a picker. |
| Simple SOUND | Up/down selects a row. Left/right changes the value. B returns to PLAY. The table below lists the three extra fields for each source. |
| Advanced SOURCE | From Song use Select + Left. Left/right chooses the track. Up/down selects a row. Hold A with left/right for fine edits or up/down for coarse changes. B resets the field. Track On/Off follows Source. |
| Double | X during playback on SOURCE or SOUND kicks the outer bob of each active pair. |
| Rain | X on SOURCE enters stone editing. The D-pad wraps the pink cursor. A places or removes a numbered stone. X or B returns to settings. Changing Layout restores a preset. |
| Rings | Choose Edit Ring with A + left/right. Ring 1 is outside. Move down and use A + D-pad on each field. X on SOURCE or SOUND selects the next pattern and resets rotation. |
| Mods | Select + Left from SOURCE. Coarse From edits move by 6, 22 or 17 inputs within the respective version groups. |
| Record | Set Rec Steps to 1–256. During song playback use Select + Down on SOURCE. Switch to Phrases to play the inserted take. |

All five sources play the assigned patch in the song scale, independently
of Phrase Lock. They use six-tick gates, six lanes per track and the shared
32-voice budget. Dense chords can steal voices. Capture keeps the last note,
instrument, level and gate per lane per sixteenth bin. It does not encode
continuous control movement, twin pan or exact off-grid times.

Mute and solo leave simulations running. Removing a track clears voices,
signals and runtime state. Re-enabling during playback waits for the next
sixteenth. Randomise skips disabled tracks, varies rhythm and melodic
patches, and preserves custom stone positions. All runtime storage is bounded.
No new callback allocations, locks or file access were introduced.

## Models and parameters

### Pendulums

For an 8, 16 or 32 bar cycle of length B, bob i makes B + i swings,
starting at the bottom. Lengths scale as the square of B / (B + i).
The 4–16 bobs sound on both bottom crossings or at both extremes.
Integer quarter-turn deadlines share the Orrery scheduler. Each crossing
rounds up once from the origin using integrated tempo. Scale degree is
i times Spread (1–4). Amplitude (10–100%) controls swing and velocity.
Damping (0–100%) removes up to 90% of the amplitude across each cycle.
It resets on realignment. The mean unit vector magnitude measures
alignment, and the mean signed swing gives the angle signal.

### Double Pendulum

The two point masses use absolute angles measured from downward vertical.
Length and mass ratios are outer over inner, each 0.50–2.00. The inner
angle starts at 30–175 degrees and the outer at three quarters of that.
A fixed 750 Hz RK4 step solves the coupled accelerations. Gravity is 18
in units of the first arm length per second squared. Damping applies
0–0.4 per second of angular drag. Changing a ratio, start angle or Twin
restarts the swing. The twin begins 0.00001 radians away, panned +70
against −70. The editor fades the last 384 outer positions per trail.

A 30-degree crossing selects one of twelve scale degrees. Absolute outer
angular speed sets velocity. Each pair allows 1–20 notes per second.
Kick adds 3 radians/s along the outer angular momentum, with a guard
at 275 energy units against repeated kicks. The primary pair publishes
both angle sines, both compressed angular velocities and mechanical
energy relative to the fully inverted potential, capped at one.

### Rain

A seeded exponential waiting process produces 0.1–6 drops/s in a 2 × 1
pond. Free drops start on control ticks. Quantise places **drops** on
sixteenths or eighths. The rings advance at 0.40–1.80 pond heights/s,
including the fractional interval to a grid line. A stone plays when
the radius first reaches its center. Velocity is the integer part of
`96 / (1 + (0.25 + 0.03 × damping) × distance)`. Damping spans 0–100.
The pool holds 48 active ripples. Excess arrivals are discarded at capacity.

Pool, Zigzag and Cluster supply three layouts. The first 3–8 numbered
cells play degrees 5 upward in number order. Removing a stone assigns
its number to the last active stone. The 16 × 8 cursor works stopped
and live. The two signals measure recent drops with a one-second decay
and normalized distance-attenuated ripple energy.

### Swarm

At 50 Hz, 8–48 boids steer toward a wandering target. Each unordered pair
contributes short-range repulsion. Alignment uses mean velocity and
cohesion uses the centroid, with strength 0–100%. Speed 10–100% sets
0.06–0.60 tile units/s. Walls reflect. Crossing into one of 4–8 horizontal
zones triggers its scale degree, lowest at the bottom. Multiple arrivals
in one zone coalesce. The limit of 1–12 notes/s per zone applies at
delivery, including on sixteenth and eighth grids. Spread is twice RMS
distance from the centroid, clamped to one. Density is its complement.
Heading is the mean velocity direction divided by π.

### Rings

Each of 1–4 rings advances one step per sixteenth, continuing through
bar and order wraps. Steps n range from 1–32, hits k from 0–n, rotation
from 0 to n−1. At zero rotation step j sounds if `(j × k) mod n < k`.
Positive rotation delays the pattern. Each ring has a scale degree (0–24),
velocity (1–100), seeded probability (0–100%) and accent (0–100) added
on its rotated first hit, capped at 100. The presets cycle through 3 in 8,
5 in 8, 4 in 16, 5 in 16, 7 in 16, 5 in 12, 7 in 12 and 2 in 5.
Modulation provides each normalized phase and the average of k/n times
probability across active rings.

## Song format

Saves and autosaves use **TUMBLEFLY 7**. Versions 1–6 retain their own
bounds and record widths. Older apps cannot open v7. Keep earlier copies
for downgrade. See the [song reference](../../README.md#songs) for the
complete field order, defaults and ranges.

- IDs 6–10 follow the order above. The v6 `source` and `cells` widths stay
  unchanged. The optional `motion` record holds the track index, 27 settings
  including the kick revision, then eight distinct stone indices, 0–127
  from bottom left. A kick changes live energy. Loading starts from the
  saved angles and does not replay kick history.
- `rings` stores the track index and four groups of steps, hits, rotation,
  degree, velocity, probability and accent. Inactive settings round-trip.
  The loader checks dependent ranges before replacing the song.
- Inputs 0–225 retain their meanings. For zero-based track t, inputs
  starting at `226 + 17 × t` hold the two wave signals, five double
  pendulum signals, two rain signals, three flock signals and five ring
  signals. Inactive sources are zero.

## Motion and artifacts

Motion lasts 16 bars in E minor pentatonic at 128 BPM. Six Fir guitar
pendulums fade together over one cycle. Stereo Warm bars answer with
uneven attacks. Glass drop ripples start on eighths. Fifteen boids
play Rose keys. Tide bass anchors the half-bar, with a syncopated 3 in 16
and a 2 in 12 figure that shifts against the bar. The six routes move
guitar and glass pan, mallet hardness, key cutoff, bass wavetable
position and guitar room send.

Rebuilding with [tools/motion.c](../../tools/motion.c) reproduced the
song byte for byte. Whole-song and 30-second WAVs matched. Solos set
the other levels to zero in build-local song copies so cross-track
modulation and effects stay active. The [render log](../../build/render.log)
covers stereo 48 kHz PCM16. All PNGs are 1024 × 768.

| Audio | Seconds | Frames | Absolute peak | RMS |
| --- | ---: | ---: | ---: | ---: |
| [Motion](../../build/sources/motion.wav) | 30 | 1,440,000 | 0.64902 | 0.13328 |
| [Pendulums](../../build/sources/pendulums.wav) | 15 | 720,000 | 0.42844 | 0.05517 |
| [Double Pendulum](../../build/sources/double.wav) | 15 | 720,000 | 0.23767 | 0.03425 |
| [Rain](../../build/sources/rain.wav) | 15 | 720,000 | 0.33185 | 0.04884 |
| [Swarm](../../build/sources/swarm.wav) | 15 | 720,000 | 0.27090 | 0.03757 |
| [Rings](../../build/sources/rings.wav) | 15 | 720,000 | 0.37766 | 0.09774 |

| Advanced SOURCE | Simple SOUND | Editing |
| --- | --- | --- |
| [Pendulums](../../build/pendulums.png) | [Count, Cycle, Spread](../../build/sound-pendulums.png) | |
| [Double Pendulum](../../build/double.png) | [Start Degrees, Arm Ratio, Notes / Sec](../../build/sound-double.png) | |
| [Rain](../../build/rain.png) | [Drops / Sec, Ripple Speed, Stones](../../build/sound-rain.png) | [Stone cursor](../../build/rain-edit.png) |
| [Swarm](../../build/swarm.png) | [Boids, Cohesion, Speed](../../build/sound-swarm.png) | |
| [Rings](../../build/rings.png) | [Edit Ring, Hits, Probability](../../build/sound-rings.png) | [Editing ring 2](../../build/rings-edit.png) |

## Verification

[make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
passed on GCC 15.2.0, including ASan and UBSan with recovery disabled.
Six-second runs at 137 BPM matched event times, note fields and float
PCM for block sizes 1 and 509. Each source captured a 32-step take,
inserted the notes and replayed the phrase. Tests checked the assigned
instrument, gate, scale, all 17 signals, track isolation, mute, solo,
disabled tracks, round-trip and transactional rejection of malformed
records. All 70 new combinations with the 14 instruments produced finite
nonzero audio, alongside the 42 previous combinations.

| Model | Measured result |
| --- | --- |
| Pendulums | All 16 realigned at 8, 16 and 32 bars with unity alignment and zero swing. Every extreme crossing matched the expected frame across a 137 to 91 BPM change. |
| Double | Peak relative energy drift **2.6531 × 10⁻⁷** over 120 undamped seconds, below 10⁻⁴. Twin outer direction vectors separated by **1.589963** at 20 seconds, above 0.1. Kick, damping, stereo and rate caps passed. |
| Rain | Seed 739 produced **785** drops in 400 seconds at 2/s. One-second counts had mean **1.9625** and variance **2.0811**. Three isolated hits matched the geometric control frame and expected velocity. Eighth-grid arrivals passed. |
| Swarm | All 48 positions stayed in bounds and velocities finite over 60 seconds across three grid and cohesion settings. Every zone respected the 5/s test limit. |
| Rings | Every k from 0 through n and every rotation through n = 32 matched independent placement at ceil(j × n/k) for each onset j. A 13-step pattern kept exact frames across a tempo change. Accents and zero probability passed. |

[make ui-test](../../build/ui.log) and a separate
[sanitized UI run](../../build/ui-sanitize.log) passed with virtual
controls, dummy SDL audio/video and a local MIDI glob. Tests exercised
the eleven-source cycle, Motion menu load, SOUND and SOURCE edits,
kick, placement and removal, ring selection and presets, matrix navigation
and Randomise. A [16-second live run](../../build/live.log) used Motion
as the timed fixture in a separate build directory. All **789,504**
jam frames matched offline PCM. No recording drops or missed deadlines.
Maximum callback **0.289 ms** against 5.33 ms.

### Legacy audio

The [starting desktop build](../../build/baseline.log) and the final
desktop build rendered each entire song. Both `cmp` and
[SHA-256](../../build/compare.log) agreed. PCM goldens remained
`c29d9a0b` for the phrase, `d8ff59a9` for Prism Drift and `63078316`
for the startup demo.

| Song | Frames | SHA-256 before and after |
| --- | ---: | --- |
| Demo | 102,857 | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` |
| Sounds | 869,434 | `64eb17c3309b3baf5cda21ac7b4b8fad4f6dd1702512bdf6a9f399d908d1c2fa` |
| Tools | 1,440,000 | `d2907ccab65c684321247700754ce85840733257acd73ba267c7cf140639eaf6` |
| Prism Drift | 822,857 | `d6cfeaf0dcac4104b8695a8aa7e015f46358aba05f500f2ffed542acb0e7e401` |

### CPU and drawing

Each case rendered 20 seconds in 3,750 blocks of 256 frames. Every
monitored run recorded 960,000 frames with zero drops. Both builds
selected Granular as the most expensive measured M9 engine. The last
case uses three 48-boid flocks, two 16-bob waves over eight bars,
eight stones with six drops/s at minimum ripple speed, an undamped
twin at 175 degrees and four fully populated 32-step rings. It keeps
240 BPM, eight modulation routes, heavy bus effects, recording and
monitoring. The optimized result cleared the 23× target.

| Workload | Seconds | Optimized | Sanitized | Full blocks | Triggers |
| --- | ---: | ---: | ---: | ---: | ---: |
| Prism Drift | 0.1574 | 127.07× | 24.73× | 0 | 486 |
| Worst | 0.3710 | 53.90× | 13.06× | 3,638 | 2,602 |
| Worst + REC + monitor | 0.3727 | 53.66× | 12.99× | 3,638 | 2,602 |
| Eight-track worst + REC + monitor | 0.5010 | 39.92× | 9.40× | 3,650 | 5,263 |
| Three-track worst + REC + monitor | 0.2899 | 68.98× | 16.82× | 3,638 | 2,024 |
| Granular + eight-track worst + REC + monitor | 0.6412 | 31.19× | 7.26× | 3,650 | 5,263 |
| M10 sources + Granular + REC + monitor | 0.6447 | 31.02× | 7.24× | 3,747 | 20,090 |
| Motion + Granular + REC + monitor | 0.6552 | 30.52× | 7.06× | 3,735 | 7,067 |

The [software renderer counter](../../tests/draw_calls.c) counts clear,
copy, line, polyline and rectangle submissions. It excludes state changes
and presentation. Motion used **445** stopped, **473** after 1,024
snapshots of 256 frames and **475** at peak across 257 consecutive
draws. Tools stayed at 453 / 532 / 533 and Demo at 542 / 842 stopped
and playing. Draw calls measure submission volume. Device UI CPU remains
open.

### Builds

Both Docker builds produced zero warnings. [ELF inspection](../../build/elf.log)
found only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` as direct
dependencies. Both packages contain exact copies of all four songs.
A standalone [ARM benchmark](../../build/budget-aarch64) also cross-compiled.

| Command | Architecture | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 276,392 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 287,712 | 2.29 |

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | IDs, settings, signals, bounded state, twin pan without Lorenz modulation, disabled-track cleanup. |
| `src/engine/motion.c` | Five simulations, note scheduling, seeded arrivals and probability, signal calculations and live edits. |
| `src/engine/generators.c`, `tools.c`, `tools.h` | Control and step dispatch, shared deadline scheduling, reset and edit hooks. |
| `src/engine/song.c` | Defaults, layouts, validation and v7 serialization with version-specific limits. |
| `src/ui/ui.h`, `editor.c` | File choice and save guards, trail collection, source fields, cursor, kick, ring limits and matrix steps. |
| `src/ui/simple.c`, `draw.c` | Randomise, presets, SOUND rows, tile and full drawings, modulation labels, menu and hints. |
| `tools/motion.c`, `app/songs/motion.tfly`, `build.sh` | Original score, reproducible generation and staging. |
| `tests/sources.c`, `tests/budget.c` | Determinism, capture, physical and rhythmic invariants, integration and eight-track stress case. |
| `Makefile`, `tests/ui.c`, `tests/screens.py`, `tests/draw_calls.c` | Motion fixture, controller tests, 14 new PNGs and repeatable drawing measurement. |
| `README.md`, `docs/reports/TF-M11-REPORT.md` | Controls, format, results and listening artifacts. |

## Open device checks

No requested workstation checks were skipped. I did not access hardware,
run the ARM binaries, listen through speakers, open real sound devices
or verify cross-architecture PCM identity. The main checkout, setup code,
button mappings, prior songs, fixtures and `proto/` were left untouched.
Build artifacts and logs are local to the ignored `build/` directory.

1. Does the warmed A53 maintain audio headroom with maximum polyphony,
   REC, monitoring and eight active tiles? Check thermals, storage drops,
   callback peaks and UI CPU.
2. Can the player distinguish the pendulum crossings, twin trails, stone
   numbers and inner-ring dots outdoors? Try rapid edits on the D-pad.
3. How do bass balance, stereo kicks, voice stealing at realignment and
   the quietest distant ripples sound on speaker and headphones?
4. Do v7 save, restart and recall retain custom layouts, inactive rings
   and modulation assignments on device storage?
