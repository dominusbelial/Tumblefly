<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M26 · Instruments

2026-12-13 · `tf-m26` · baseline `e7215c2` (TF-M25)

The factory bank now has **120 presets in 16 categories**, with **20 engines** and **five patch filters**. The 68 additions include four five-part drum kits. The mixer keeps eight tracks, six lanes per track and the shared 32-voice limit.

## Try the sounds

[Listen to all 68 additions](../../build/TF-M26-listening.zip) or open [the individual WAVs](../../build/presets/). IDs 52–119 are new. `make test` regenerates the individual files, including the original 52 for comparison. Each file is four seconds of stereo 48 kHz PCM16. The test starts a fresh engine for each patch, plays four notes, then leaves room for the release. Analog bass plays an octave lower and kit hits repeat at C4. All 120 WAVs passed header, length, nonzero and peak checks. The highest preset peak was 0.5101. I checked the archive contents and CRCs. I have not auditioned the sounds by ear.

* **Simple** — Press **Y** on PLAY, then **A** on Preset or Category. Left/right changes group, up/down highlights a sound, **A** loads it and **B** cancels. Each entry shows its engine and filter. Left/right on SOUND still cycles through sounds, including recordings when present. LOOP retains the sample picker.
* **Tone** — Left/right adjusts cutoff. Press **A** to open filter type, resonance and the current new engine's controls. Move between rows with up/down and change values with left/right. **A** or **B** returns with edits applied. The help overlay covers these controls on page 3.
* **Advanced** — Tap **A** on Patch → TYPE for a four-column engine grid. Choose with the D-pad and **A**, or press **X** in the grid to browse presets. Existing **A** + direction edits and **X** preview on Patch still work. Editing a shared patch here affects its other uses.
* **Kits** — Kit 808, Kit Room, Kit Lo-fi and Kit Glitch are consistent preset groups. Kick, snare, hat, tom and accent occupy matching rows. Switching between kits preserves the highlighted part. Loading one part leaves other drum steps alone. Use separate instrument slots in Advanced to build a kit pattern.

## Implementation by file

`src/engine/engine.h` appends types 14–19 and 19 patch fields starting at index 58. `FILTER_TYPE` distinguishes the patch selection from the existing master `FILTER`. The voice union and fixed per-track pitch history keep memory bounded. Rendering adds no allocation or locking. `src/engine/sound.c` implements the following sources. Values run from 0 to 100 unless specified.

| ID and engine | Controls and synthesis | Earlier reader |
| --- | --- | --- |
| 14 Ensemble | Spread detunes two saws around a central pulse. Chorus moves their phases in opposite directions at about 0.77 Hz. Bite opens cutoff by up to 3.6 octaves through the attack, then decays. | Supersaw |
| 15 Voice | Two detuned sources and seeded breath noise excite three parallel resonators. Vowel interpolates A/E/I/O/U at 0/25/50/75/100. Size sets the pitch spread. | Organ |
| 16 Pipe | A driven fractional delay models the air column. Breath adds turbulence. Overblow blends in the second harmonic. Long pipes run at quarter rate with interpolation and reuse Pluck's delay storage. | Triangle |
| 17 Membrane | Four damped modes use circular membrane frequency ratios. Tension sets pitch, Damping shortens decay and Strike changes the upper modes. This model shares Mallet's resonator code. | Mallet |
| 18 Analog | Sine, detuned saw and octave Sub feed soft Drive. Glide approaches the new pitch exponentially over 0–500 ms from the previous note on this track and patch. Pitch Drop adds a short downward sweep. | Saw |
| 19 Chip | Wave selects pulse, triangle or noise. Duty selects 12.5%, 25%, 50% or 75%. Crush 0–15 holds the quantized output for 1–16 samples. | Pulse |

`src/engine/engine.c` keeps the original LP calculation and cache. HP, BP and Notch use the same state-variable filter. Ladder uses four trapezoidal one-poles, soft input saturation and a current-sample feedback solution with gain capped at 3.69. Tiny Ladder states are cleared at control boundaries. LP skips the extra coefficient ramps. A held note leaves the LP cache when switching. The old and new responses crossfade over 64 frames (1.33 ms at 48 kHz), with one ramp for both channels, including LOOP. Other synth edits apply on the next trigger. LFO, modulation and XY still target cutoff and resonance. Optional MIDI output retains CC74 and CC71.

`src/engine/arrangement.c` transfers the appropriate voice state and glide history during scene fades. `src/engine/presets.c` and `presets.h` preserve IDs 0–51 and add sounds using both original and new engines. Strings, Choir, Brass, Texture and the four kits join the existing eight groups.

`src/ui/ui.h`, `editor.c`, `draw.c` and `simple.c` add picker state, navigation, editing, layout, hints and help. Randomise preserves percussion on Membrane and kit patches. `README.md` describes browsing, engines, filters, controls, on-disk values and benchmarking.

## Storage and compatibility

`src/engine/song.c` defines names, ranges, defaults and the optional `#tf-sound` record. Versions 1–4 keep their 13 patch fields and versions 5–8 keep 58. No version bump was needed. The writer emits a v7/v8 comment after the instrument and any slices when a new type or non-default extension is present.

```text
#tf-sound scene instrument type filter [18 engine controls in enum order]
```

Scene −1 denotes the song. A scene uses its zero-based index and the same standalone comment inside its block. The reader validates the associated instrument, scope, width, ranges, duplicate tags and slice compatibility before committing the song. Missing extensions default to LP and the documented control defaults. Earlier readers ignore the tag and use LP with the fallback in the table. **Re-saving with an earlier build discards the extensions.**

I compared the baseline and final desktop CLIs using the same samples and `--render ... --whole --stems`. All **12 masters and 38 stems matched byte for byte** by SHA-256. Coverage included demo, motion, sounds, tools, owner-4tools, prism-drift and a generated one-note file for each BRICKSYNTH version 1–6. The startup master SHA-256 was `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. Both readers also loaded and rendered the two new preset banks and the scene fixture. [Comparison log](../../build/compare.log)

## Desktop performance

`tests/budget.c` retains the original stress passes and adds per-filter costs, all six engines with Ladder, and a full-load pass using the most expensive measured new engine with Ladder. Native x86-64, Core Ultra 9 285HX, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, affinity CPUs 2 and 4 for both binaries. Times use the existing wall clock. [Baseline](../../build/pinned-before.log) and [TF-M26](../../build/after.log) are one paired run.

The per-voice test subtracts an idle render and divides four seconds by 32 voices at 48 kHz. Notes retrigger every 64 ms. Units are ns per voice per sample. The filter comparison holds the uncached Saw source constant. The original Saw + LP measured 4.49 before the change.

| New engine | LP | Ladder |
| --- | ---: | ---: |
| Ensemble | 12.86 | 16.40 |
| Voice | 12.87 | 16.87 |
| Pipe | 9.92 | 15.90 |
| Membrane | 8.14 | 15.58 |
| Analog | 11.66 | 15.95 |
| Chip | 8.39 | 15.34 |

| Filter | Saw including filter | Increment over LP |
| --- | ---: | ---: |
| LP | 4.72 | 0.00 |
| HP | 4.79 | +0.07 |
| BP | 4.72 | 0.00 |
| Notch | 4.78 | +0.05 |
| Ladder | 14.30 | +9.58 |

Differences are calculated before rounding. The following results are multiples of realtime over 20 seconds each. Higher is faster. All stress rows include recording and monitoring.

| Workload | TF-M25 | TF-M26 |
| --- | ---: | ---: |
| Owner four tools | 115.31× | 120.12× |
| Eight-track stress | 43.76× | 46.06× |
| Eight tracks, 32 Granular | 30.31× | 29.32× |
| Motion, 32 Granular, full FX | 28.28× | 27.62× |
| Motion, 32 Voice, Ladder, full FX | — | 30.17× |

Voice + Ladder took 0.6629 s for 20 s of audio, with 7,067 triggers, 3,735 of 3,750 blocks at full polyphony and zero drops. Both paced owner recording passes also had zero drops.

I repeated the measurements in reverse order with the suites finished. [TF-M26](../../build/repeat-after.log) reached 46.65× on eight tracks and 30.32× with Voice + Ladder. The [baseline](../../build/repeat-before.log) reached 44.46× on eight tracks. **Granular with Motion and full FX lost 2.3–3.3% throughput** across the two comparisons (28.52× to 27.58× on repeat). The M13 eight-track workload improved in both runs. The new worst case also ran faster than the earlier Granular stress case in both runs. These desktop ratios do not establish the A133 callback margin.

A separate [12-second desktop run](../../build/live.log) used SDL dummy output and recording with eight tracks of four Voice lanes, Ladder at resonance 85, cutoff modulation and full FX. At 48 kHz and 256 frames the first ten seconds had p50 0.217 ms and p95 0.260 ms. The maximum over the run was 0.517 ms, with zero deadline misses and zero recording drops.

## Verification and builds

| Check | Result |
| --- | --- |
| [`make test`](../../build/test-final.log) | Passed. Existing golden hashes stayed `c29d9a0b`, `d8ff59a9`, `63078316`. |
| [`make sanitize`](../../build/san-final.log) | Passed under ASan and UBSan with a separate build directory in this worktree. |
| [`make ui-test`](../../build/ui-rerun.log) | Passed in the desktop image with SDL dummy drivers, wrapped device opens and fake MIDI/PTY. Existing NORMAL image hashes passed. |
| [`./build.sh`](../../build/arm.log) | Passed, no warnings. AArch64 Cortex-A53 PIE, 747,368 bytes. |
| [`./build.sh desktop`](../../build/desktop.log) | Passed, no warnings. x86-64 PIE, 788,232 bytes. |
| [`make budget-aarch64`](../../build/arm-budget.log) | Passed, no warnings. AArch64 PIE, 308,360 bytes. |

[`file` and `readelf` results](../../build/elf.log) show GLIBC_2.29 as the highest required symbol version for all three binaries. Both apps have the same direct dependencies as before, SDL2, libm and libc. The ARM benchmark links libm, libpthread and libc.

* `tests/sounds.c` checks all 100 engine/filter pairs, independent LFO and XY stem changes, each new control, octave glide, preset identity, two banks across the 64-slot boundary, scene round trips and invalid-field rejection. The 7,680 new-engine cases cover 128 keys, five filters and two sets of control endpoints with maximum resonance. Master peaks ranged from 0.0000805 to 0.8782. Tests check finite, non-subnormal output and bounded stems. Twelve-second extreme renders matched across 256 versus 127+129 frames.
* At maximum resonance Ladder passed all integer cutoffs from 30 through 20,000 Hz and a 40-second decay at 30 Hz. Switching a sustained cached sine across responses produced a largest adjacent stem step of 0.005314. Single-frame and 257-frame outputs matched exactly.
* `tests/loop.c` covers stereo filter transitions, `tests/sticks.c` checks opt-in CC74/71 across all responses and `tests/sources.c` covers 160 generator/instrument pairs. `tests/test.c` moves two large song fixtures off the stack.
* `tests/ui.c` exercises both layouts, picker selection and cancellation, kit navigation, Tone and Patch edits. `tests/screens.py` converts the new views below to PNG. The software renderer's four-tile PLAY test peaked at 248 draw calls and averaged 700.2 µs/frame.

## Screenshots

These links point to local build outputs. Run `make ui-test` to regenerate them.

| View | NORMAL | SMALL |
| --- | --- | --- |
| Factory presets | [1024×768](../../build/preset-picker.png) | [640×480](../../build/small-preset-picker.png) |
| Kit parts | [1024×768](../../build/kit-picker.png) | [640×480](../../build/small-kit-picker.png) |
| SOUND → Tone | [1024×768](../../build/sound-tone.png) | [640×480](../../build/small-sound-tone.png) |
| Tone controls | [1024×768](../../build/tone-editor.png) | [640×480](../../build/small-tone-editor.png) |
| Engine grid | [1024×768](../../build/engine-picker.png) | [640×480](../../build/small-engine-picker.png) |
| Sound help | [1024×768](../../build/sound-help.png) | [640×480](../../build/small-sound-help.png) |
| Patch · Ensemble | [1024×768](../../build/patch-ensemble.png) | [640×480](../../build/small-patch-ensemble.png) |
| Patch · Voice | [1024×768](../../build/patch-voice.png) | [640×480](../../build/small-patch-voice.png) |
| Patch · Pipe | [1024×768](../../build/patch-pipe.png) | [640×480](../../build/small-patch-pipe.png) |
| Patch · Membrane | [1024×768](../../build/patch-membrane.png) | [640×480](../../build/small-patch-membrane.png) |
| Patch · Analog | [1024×768](../../build/patch-analog.png) | [640×480](../../build/small-patch-analog.png) |
| Patch · Chip | [1024×768](../../build/patch-chip.png) | [640×480](../../build/small-patch-chip.png) |

## Device and listening checks still open

No handheld, real audio device or hardware MIDI port was used. The ARM binaries were cross-built only.

1. On the Brick's two-core configuration, repeat the M13 eight-track recording run and the 32-voice Ladder and Granular passes. Check the original targets of about 33% of one core for audio, 2.55 ms maximum callback time, zero overruns and about 7–16% UI CPU. Check whether the Granular difference carries over to ARM.
2. Listen for level jumps, audible switching and low-end headroom on held notes, resonant sweeps and kit hits, especially 808 bloom, Room snare and simultaneous bass and kick. Compare the pipe register change and choir vowels through headphones and the handheld speaker.
3. Check both picker layouts, switching parts between kits and editing Tone during playback using the physical controls. Verify XY and optional CC74/71 with the intended controller and receiver.
