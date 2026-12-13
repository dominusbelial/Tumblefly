<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M18 rhythm and feel

2026-12-13 · `tf-m18` · baseline `b4881b3`

The desktop suites passed. Whole-song WAVs matched the baseline byte for byte for all four shipped songs, both fixtures and six generated BRICKSYNTH files. The sanitized UI passed 40 consecutive launches across two batches after the fixes. The eight-track recording benchmark moved from 44.15× to 44.25× real time with zero drops. The Brick build passed ELF checks. Device timing, listening and legibility remain open.

## Controls and screenshots

Press **A** on the last row of [SONG](../../build/rhythm-song.png) to edit the meter or on [SOUND](../../build/rhythm-sound.png) or Advanced [Source](../../build/rhythm-source.png) to start on the selected track’s speed. Inside [Rhythm](../../build/rhythm.png), use up/down for rows, left/right to change a value, **X** to reset it, **L/R** to switch tracks and **Start** to play or stop. **B** or **Menu** returns with edits applied. Save to keep them.

Press **A** on Meter to open the [picker](../../build/meter.png), move with the D-pad and press **A** to select or **B** or **Menu** to cancel. Groups changes the pattern in 5/4 and 7/8. The bar strip marks the downbeat in mint, group starts in gold and playback in white. [Phrase](../../build/rhythm-phrase.png) shows the track’s position, speed and where the next bar begins. [LOOP](../../build/rhythm-loop.png) exposes only Speed on the track side. See also [help](../../build/help.png) and [LOOP help](../../build/loop-help.png).

The PNGs are local outputs of `make ui-test`. The ignored `build/` directory also holds a [7/8 variation of demo](../../build/demo-78.tfly) and [four-bar WAV](../../build/demo-78.wav). It uses 45% swing, T1 at 3/2× with 10 ms and 15% humanize, and T2 straight. Two independent renders of the mix and three stems compared equal, each 360,000 frames at 48 kHz. The shipped demo is unchanged.

## Musical timing

BPM counts quarter notes in every meter. The master clock accumulates BPM once per 48 kHz frame. One sixteenth is 720,000 units. Each local event deadline comes from its absolute position, with rates expressed in quarter multiples. This avoids accumulating rounded sample intervals. Neutral tracks share the master tick. Rendering splits at local ticks, delayed attacks and fitted loop seams as needed.

| Meter | Sixteenths | Groups | Backbeat positions, counting beats from 1 |
| --- | ---: | --- | --- |
| 4/4 | 16 | 1+1+1+1 | 2, 4 |
| 3/4 | 12 | 1+1+1 | 2, 3 |
| 6/8 | 12 | 3+3 | 4 |
| 5/4 | 20 | 3+2 or 2+3 | 4 or 3 |
| 7/8 | 14 | 2+2+3, 2+3+2 or 3+2+2 | 3 and 5, 3 and 6, or 4 and 6 |
| 12/8 | 24 | 3+3+3+3 | 4, 7, 10 |

- **Swing** delays the second sixteenth or eighth in a pair by 0–75% of that subdivision. Internal ticks stretch and compress proportionally. Pair boundaries stay fixed and the last unpaired eighth in 7/8 stays straight. Tracks inherit the song setting, override it or switch it off. At 120 BPM and 50% sixteenth swing the second step moves from frame 6,000 to 9,000.
- **Accents** add 0–100% independently to the first beat, the table’s backbeats and the intervening eighths. In /4 the offbeats fall between quarters. In /8 they fall between group starts. Emphasis follows the unswung song position. Velocity is capped at 100.
- **Humanize** uses a repeatable random stream per track derived from the song seed, independent of source randomness. Timing adds 0 to the chosen delay of up to 20 ms, so live playback needs no lookahead. Tracker lanes share a step delay and ticks stay ordered. Generated attacks vary individually. Velocity varies by up to ±30%. Tempo commands follow swing without human delay. Live keys and MIDI remain immediate.
- **Speed** offers 1/4×, 1/2×, 1×, 3/2×, 2× and 4×. A tracker advances its own chains. Phrases retain all 16 steps and can cross bar lines. Whole Song spans one order cycle at master speed. Bars and Score use musical bars. Chord changes and role attacks follow the master. Starting on a chosen row uses the number of complete preceding bars for the progression and starts on a fresh downbeat.
- **Sources** use local ticks for clocked and quantized notes. A 16-step ring makes one turn per local bar. Other ring lengths keep their ratios. Tempo-locked Orrery applies its own crossing swing first. Free collisions and Golden orbits ignore song swing. Rain can quantize launches while the ripples travel freely. Speed scales free simulation time, with existing real-time hit limits.
- **LOOP** estimates Auto bars at the native track rate. Stretch and Repitch divide fitted duration by speed. Trim ignores speed and cuts or pads at the selected length. Free repeats at native speed. Every N and Next Bar use master bars. LOOP ignores swing, accents and humanize.
- **Recording** uses song bars for note takes and resampling. Long stereo resamples stop at the 8 MiB sample limit, about 43.7 seconds. Selecting Count In sets one bar, adjustable to 0–12 denominator beats. The live metronome distinguishes downbeats, group starts and other beats. Jam REC includes it. Tape, offline exports and stems omit it.

The render path adds no heap allocation or locks. Fixed queues hold 128 delayed events per track, 57,408 bytes total on x86-64. A saturated queue drops additional events. The desktop Engine is 5,908,920 bytes and Song is 359,920 bytes.

## Song format and compatibility

No version bump. Saves keep TUMBLEFLY 7 or 8 and omit neutral records. Missing tags mean 4/4, first grouping, straight sixteenths, click and accents off, 1× tracks, inherited swing and zero humanize.

| Optional record | Fields in order |
| --- | --- |
| `#tf-rhythm` | Meter 0–5 in table order, group from 0 in listed order, swing 0–75, grid 0 sixteenth or 1 eighth, downbeat, backbeat and offbeat each 0–100, click 0/1 |
| `#tf-feel` | Track 0–7, speed ID 0–5 for 1×, 1/4×, 1/2×, 3/2×, 2×, 4×, swing −1 inherit or 0–75, timing 0–20 ms, velocity 0–30% |

The reader validates ranges before replacing a song. Earlier readers skip these comments and lose the settings on resave. The baseline rendered a tagged song identically to the new reader with those tags removed.

`build/compare.sh` ran each desktop binary with `--whole` and the same sample bank, then compared entire files with `cmp`. All comparisons passed for demo, motion, sounds, tools, owner-4tools, prism-drift and generated examples of BRICKSYNTH 1 through 6. The startup demo produced 102,857 frames with WAV SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. See `build/compare.log`. The legacy examples cover each version, with no claim about private songs outside the worktree.

## Sanitized UI startup

I ran the full sanitized UI binary repeatedly in the Bullseye desktop image with GCC 10.2.1, ASan and UBSan, the default 8 MiB stack, dummy SDL video and audio, a local MIDI glob and `ASAN_OPTIONS=verbosity=1`. Each run started a new process. The baseline had two distinct failures.

| Batch | Passed | Startup SIGSEGV | LOOP assertion |
| --- | ---: | ---: | ---: |
| Baseline, 20 launches | 14 | 4 | 2 |
| After fixes, 20 launches | 20 | 0 | 0 |
| Second batch, 20 launches | 20 | 0 | 0 |

1. Runs 1, 6, 14 and 19 exited 139 after ASan installed its signal handlers, before its initialization completed or the test entered main. A program containing only a call to `puts` reproduced the failure with the same sanitizer toolchain. The PIE executable failed 22 of 100 launches. Linking the probe with `-no-pie` passed 100 of 100. This isolates the startup failure to ASan initialization with a randomized PIE image in this environment. The exact internal memory mapping conflict was not traced. The Makefile uses `-fno-pie -no-pie` for sanitizer tests only. Both release binaries remain PIE.
2. Runs 3 and 8 reached `tests/ui.c:960` and aborted in `loop_test`. The UI test had randomized the seed, exercised Chance and left it at 95%, then required audible output on the first pass. The test now uses the controls to restore 100% before checking PCM and the playhead. Production probability behavior is unchanged.

The local records are `build/repeat.sh`, `build/launch-{before,after,final}.log`, per-launch logs such as `build/before-1.log` and `build/before-3.log`, and `build/probe.log`. Both 20-run batches preceded a final Advanced LOOP label correction. The full UI and sanitized UI targets passed again after that correction.

## Verification and builds

| Command | Result | Local log |
| --- | --- | --- |
| `make test` | Passed including rhythm, compatibility, recording and budget | `build/test.log` |
| `make sanitize` | Passed with ASan and UBSan | `build/sanitize.log` |
| `make ui-test` | Passed with dummy SDL, fake capture, screenshots and draw checks | `build/ui.log` |
| `make sanitize-ui` | Passed with ASan and UBSan through the Docker target | `build/sanitized-ui.log` |
| `./build.sh` | AArch64 Cortex-A53 PIE, 517,280 bytes, zero warnings | `build/arm.log` |
| `./build.sh desktop` | x86-64 PIE, 551,416 bytes, zero warnings | `build/desktop.log` |

`file` and `readelf` showed a maximum required GLIBC version of 2.29 for both executables. Direct dependencies remain `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` only. See `build/elf.log`. An earlier development sanitizer build overlapped a change to the Engine layout and failed with mismatched compilation units. A full rebuild with the headers held fixed passed.

- PCM hashes stayed at `c29d9a0b`, `d8ff59a9`, `63078316` for startup and `8f244947` for the 20-second owner fixture. The owner render matched under 256 and 107+149 frame splits.
- Exact swing onsets passed at 53, 120, 137 and 299 BPM on both grids for 0, 25, 50 and 75%, including separate inherit, off and override cases. Tests also exercise quantized source events, free Tumbler PCM isolation and double-speed simulation state.
- Tests cover the six bar lengths, accent positions, alternate group starts, chord boundaries, metronome pitches, click exclusion, count-in, note take, tape, Bars and Score. Tracker, Rings and Orrery aligned at all six speeds over eight 7/8 bars at 231 BPM. A swung 3/2× tracker tempo change yielded the expected 66,000 frames.
- Half-bar 7/8 LOOP passes at 233 BPM covered all 18 fit/speed combinations, including 4× seams. PCM with swing, accents and humanize enabled matched the plain reference across 256 and 91+165 frame splits.
- Same-seed tracker and Rings PCM repeated across different render block sizes. Changing the seed changed the audio. Tests check delay and level bounds and read back the delayed and straight stems in `build/rhythm-T1.wav` and `build/rhythm-T2.wav`. Tags round-trip on disabled tracks and malformed ranges leave the destination intact.

## Desktop budget

These are medians of three alternating runs per build of `tests/budget.c`, using GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, CPU affinity 2 and 4, 20 seconds of audio and 256-frame blocks. Higher multiples of real time mean more throughput. All recording cases had zero drops. Other verification work ran on the host, so small differences should be treated as measurement variation. Logs are in `build/measure/` and `build/medians.log`.

| Case | Baseline × | TF-M18 × |
| --- | ---: | ---: |
| Owner four tools | 119.44 | 121.52 |
| Stopped | 468208.82 | 470521.82 |
| Owner + REC, preview off | 122.05 | 120.88 |
| Owner + REC, preview T2 | 113.85 | 113.27 |
| Demo | 130.30 | 129.57 |
| Worst | 60.20 | 60.36 |
| Worst + REC + monitor | 59.39 | 59.76 |
| Eight tracks + REC + monitor | 44.15 | 44.25 |
| Three tracks + REC + monitor | 76.47 | 76.98 |
| Eight tracks + REC + monitor + 32 granular voices | 29.75 | 30.15 |
| Same with new sources | 30.10 | 30.01 |
| Same with motion | 29.41 | 29.37 |
| Eight stereo LOOP Stretch tracks with sends | 163.65 | 164.24 |

A separate three-run diagnostic on the owner fixture measured 119.84× with neutral settings and 111.24× with 7/8, 50% swing, accents of 25/18/10%, 12 ms timing and 20% velocity at 1×. Cycling through the six speeds gave 141.70×. The workloads differ, with 1,326, 1,357 and 2,181 notes respectively. See `build/active.log`. The optimized software renderer measured 715.7 µs per playing owner PLAY frame and a peak of 248 draw calls across 257 frames.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `src/engine/rhythm.c` | Meter and feel data, group masks, swing mapping, track deadlines, order traversal and queue storage |
| `src/engine/engine.c` | Local tracker ticks, tempo commands, delayed events, velocity, live metronome and render boundaries |
| `src/engine/generators.c`, `tools.c`, `motion.c` | Source clocks, quantizers, bar cycles, simulated time and free hits |
| `src/engine/harmony.c`, `loop.c` | Progression, group following, fitted loop lengths and pass boundaries |
| `src/engine/bus.c`, `notes.c`, `wav.c` | Bar capture, rate-aware note placement and export duration with local tempo commands |
| `src/engine/song.c` | Defaults, reader validation and optional save tags |
| `src/platform/queue.h` | Live edits, metronome routing and per-track position snapshots |
| `src/ui/ui.h`, `editor.c`, `simple.c`, `draw.c` | Entry points, editor, picker, phrase markers, hint bars, help and LOOP Chords label |
| `src/ui/jobs.c`, `record.c`, `sampler.c` | Tape capacity and count-in preferences, selection and duration. Capture device selection is unchanged |
| `tests/rhythm.c`, `loop.c` | Timing, PCM, format and meter-aware LOOP assertions |
| `tests/ui.c`, `screens.py` | Gamepad paths, live sync, count-in, stable LOOP playback check and PNG output |
| `Makefile`, `README.md` | Rhythm suite, reproducible sanitizer targets, controls, musical behavior and file format |

## Device checks still open

No handheld, real sound device or physical controller was used. The AArch64 binary was cross-built and inspected only.

- Does the eight-track REC workload still fit the device budget of about 33% of a core, 2.55 ms maximum callback, zero overruns and 7–16% UI? Repeat with mixed speeds, dense 4× physics and maximum timing variation.
- Are the group colors, moving phrase markers and meter picker readable on the Brick? Can a player distinguish the three click pitches and hear the 5/4 and 7/8 group choices clearly?
- On physical input, does the first captured beat follow the count-in at both denominator values? Listen for seam clicks at short fitted LOOP lengths and for live changes to speed, grouping and tempo.
