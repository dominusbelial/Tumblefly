<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M20 · Master effects

2026-12-13 · `tf-m20` · baseline `095fee6`

**One bus processes both sides of a scene fade.** Delay, reverb and output processing run once on the combined sends and mix. The duck detector also runs once. The original PCM goldens and all 50 master and stem comparisons passed. Desktop timing is below. The Brick has not been measured on this branch.

[Example song](../../build/showcase.tfly) · [Example WAV](../../build/showcase.wav) · [Player controls](../../README.md#master-effects) · [ARM benchmark](../../build/budget-aarch64)

The example uses the eight-track owner fixture, T1 as the key, a triplet ping-pong echo, Hall, Glue, Warmth, EQ and Limiter. Eight one-bar blocks alternate between two keys and ramp between 112 and 132 BPM. Each exit is a one-bar Fade. The whole-song WAV has 957,306 stereo frames including the existing four-second tail. All links under `build/` point to local ignored artifacts.

## Controls and screenshots

From Advanced Song, **Select + down** opens FX. Move **up/down** through the three sections, **left/right** to change track, hold **A** and use directions to edit, **B** to reset. Tap **A** on a list, use the D-pad and confirm with **A** or cancel with **B / Menu**. **Start** works inside the lists. **X** still holds performance controls. Simple mode remains unchanged.

- [Mix](../../build/fx-mix.png) has the [Delay Time list](../../build/fx-delay.png), Feedback, Tone, Delay Out, Decay, Reverb Out, Filter, track sends and tape length. The picker shows note times at the current BPM.
- [Space](../../build/fx-space.png) has Free Time, Ping-Pong, the [Reverb list](../../build/fx-reverb.png), Hall Size, Pre-Delay and Damping. Pick Free MS on Mix to use Free Time.
- [Dynamics](../../build/fx-dynamics.png) has the [Duck Trigger list](../../build/fx-key.png), Amount, Attack, Release and Duck Track. Choose a key or Pulse, raise Amount and use **A + right** on Duck Track to opt in the selected track. **A + left** opts out. Glue, Limiter, Warmth, Low, Mid and High follow.
- **Y** opens [Master FX help](../../build/fx-help.png). Left/right switches between this and [Performance](../../build/help-fx.png). Hints follow the current field.

## Signal path and tradeoffs

1. The incoming engine calls `outgoing_block` for the other scene's voices and clips. M19's separate clocks, per-scene levels, mute state and sends remain intact. With sidechain on, the selected key mixes first. One envelope follows its audible stereo peak after mute and scene blending. Each target applies the same gain to its incoming and outgoing contributions before summing and sending. This preserves the two send levels. Exported stems contain per-track ducking. The trigger cannot duck itself.
2. A peak of 0.25 or above reaches the full duck amount, with proportional response below it. Peak hold keeps short hits through the attack. Attack and release are one-pole times to within 1% of the target. Pulse fires from the incoming unswung quarter-note clock and produces no audio. It restarts on scene entry.
3. The previous delay already had eighth, dotted eighth and quarter sync. Their tap calculation, Dly Time modulation and stereo feedback path are preserved. The added sixteenth and three triplets round to the nearest frame. All sync divisions follow the engine BPM including M19 ramps, using the existing 64-frame control interval and 256-frame tap crossfade. Fixed 1–1500 ms and the new divisions ignore Dly Time modulation. Ping-Pong sums the stereo send to mono at half gain per channel, starts left and swaps filtered feedback on each return.
4. Room is the default four-line network and lighter fallback. Hall adds 0–200 ms pre-delay, two allpasses per channel and eight unequal delay lines with a normalized Hadamard feedback matrix. Per-line loss depends on length and Decay, for nominal low-frequency RT60 from 0.3 to 6 seconds. A low-pass pole damps each return. Tiny state is zeroed and the network sleeps after buffers drain. A live type switch discards the old network. A 256-frame correction smooths changes of type, size or pre-delay without processing two reverbs.
5. After the combined sends, performance layer and filter, the master runs complementary EQ splits near 200 Hz and 3.5 kHz, stereo-linked Glue, Warmth, then Limiter. Glue blends in 2:1 compression above about −12 dBFS with 10 ms attack and 150 ms release. Warmth is symmetric soft saturation. The linked limiter reduces gain immediately and recovers over 80 ms. Its 0.95 ceiling applies to sample peaks, including the live metronome and the 44.1 kHz master after resampling. It makes no intersample peak guarantee. With Limiter off, the original 0.75-knee soft clipper remains. Sample library audition and monitor audio join downstream. Stems bypass the master effects.
6. **Scene decision.** The settings cost only 72 bytes, but switching reverb algorithms at each scene would discard ringing tails or require a second tank. Changing limiter or sidechain settings at a boundary could also change the level of the outgoing scene. The new controls, including the duck mask, stay song-wide like the existing bus. Snapshots retain sends and BPM. FX edits survive scene changes and Stop. Save to keep them. Long echoes and Hall tails can extend past the existing four-second arranged export tail.

State is fixed-size with no new render allocation, lock, worker or file access. On x86-64, Song grew from 741,884 to 741,956 bytes and Engine from 6,314,776 to 6,531,192 bytes. Scratch engines reserve the same structure, but the fade copy excludes the tank, envelopes and master history.

## Files and compatibility

| Files | Change |
| --- | --- |
| `src/engine/engine.h`, `song.c` | Song and DSP state, ranges, defaults, transactional parsing and optional serialization |
| `src/engine/bus.c`, `master.c`, `master.h` | Delay, key and pulse routing, shared Hall, EQ and dynamics, live transitions |
| `src/engine/engine.c`, `wav.c` | Drain EQ and gain envelopes during stopped previews, preserve the sample ceiling on click and sample-rate conversion |
| `src/ui/ui.h`, `editor.c`, `draw.c` | Advanced FX rows, pickers, gamepad edits, help and hints |
| `tests/master.c`, `budget.c`, `ui.c`, `screens.py`, `Makefile` | Audio, format and input regression tests, stress cases, timing and screenshots |
| `README.md` | Controls, signal path, stems, scene scope, file fields and benchmark |

No version bump. The seven-field `bus` record retains the last original division as a fallback. An optional [18-integer `#tf-fx` comment](../../README.md#songs) extends v7/v8 only. Neutral settings write no extra record. Older readers ignore the comment and discard it on resave. The new reader rejects duplicates, incorrect widths and invalid ranges before committing a load.

[Whole-song comparisons](../../build/compare.log) used the before and after Bullseye desktop executables with the same sample directory. The four shipped files, both fixtures and generated BRICKSYNTH 1–6 songs matched with `cmp` on 12 masters and 38 stems. Startup remained 102,857 frames with SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. The baseline executable rendered the new tagged FADE test song identically to the new build with the tag removed. Private songs and ARM PCM identity were not tested.

## Desktop budget

**The heaviest case used 4.38% more time with all FX enabled**, calculated as 29.78 / 28.53 − 1, under the 10% target. The same workload without new effects used 0.30% more time. Both runs retained 3,735 full blocks, 7,067 notes and zero REC drops. The existing eight-track REC and monitor workload moved from 45.20× to 45.04×.

[Three-run medians](../../build/medians.log) use alternating original and final native binaries on an Intel Core Ultra 9 285HX with affinity to CPUs 2 and 4, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`. These runs followed the test and build jobs. Each row plays 20 seconds in 256-frame calls at 48 kHz. Higher is faster. The stopped run measures a very short zero-fill loop. Maxima include scheduling noise and the scene state copy.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner as saved, eight tracks | 121.85 | 120.90 |
| Stopped | 455,280 | 421,248 |
| Owner + REC | 123.48 | 122.66 |
| Owner + REC + T2 preview | 114.87 | 113.97 |
| Prism Drift | 131.67 | 129.67 |
| Worst | 61.94 | 61.20 |
| Worst + REC and monitor | 61.17 | 60.66 |
| Eight tracks + REC and monitor | 45.20 | 45.04 |
| Three tracks + REC and monitor | 78.92 | 79.06 |
| Eight tracks + REC and monitor, 32 granular voices | 30.48 | 30.44 |
| Same with new sources | 30.36 | 30.26 |
| Same with motion | 29.78 | 29.69 |
| Same with motion and full FX | — | 28.53 |
| Eight stereo LOOP Stretch tracks with sends | 165.43 | 163.26 |
| Owner CUT | 133.51 | 132.59 |
| Owner FADE | 61.94 | 61.55 |

The matched comparison below adds both sends at 70% on every track and one-bar 112–132 BPM ramps. The full chain uses eighth triplet ping-pong, maximum-size Hall, T1 ducking the other seven tracks, Glue, Warmth, boosted lows and highs, a mid cut and Limiter. **FADE used 8.97% more time than the matching Room run.** Relative to M19's original dry FADE benchmark, adding sends, tempo ramps and full FX together cost 15.32% more time. The largest full-FX FADE engine block was 0.241 ms against 5.33 ms on this workstation.

| Owner arrangement | CUT × | CUT max ms | FADE × | FADE max ms |
| --- | ---: | ---: | ---: | ---: |
| Original build, as saved | 133.51 | 0.406 | 61.94 | 0.152 |
| New build, as saved | 132.59 | 0.419 | 61.55 | 0.152 |
| Active sends and ramp, Room | 120.51 | 0.384 | 58.53 | 0.449 |
| Active sends and ramp, full FX | 100.93 | 0.429 | 53.71 | 0.241 |

[Run 1](../../build/after-1.log) · [Run 2](../../build/after-2.log) · [Run 3](../../build/after-3.log) · [Earlier measurements under build load](../../build/loaded/medians.log)

### Effect costs

The new `tests/budget.c` microbenchmark refills eight stereo stems, mixes 64 frames per call and subtracts the same dry bus from each case. One sample here means one stereo frame. The table gives medians of totals and of paired differences, so columns round independently. The dry bus includes the old soft clipper. Limiter replaces it. Its input here peaks at 0.72. A [separate run](../../build/hot.log) with 1.28 peaks and active limiting measured +0.88 ns/frame.

| Effect | Bus ns/frame | Added ns/frame |
| --- | ---: | ---: |
| Dry | 18.48 | 0.00 |
| Synced delay | 25.54 | 7.06 |
| Synced ping-pong | 25.56 | 7.06 |
| Room | 28.05 | 9.58 |
| Hall | 45.27 | 26.52 |
| Duck seven tracks | 26.72 | 8.20 |
| Glue | 22.27 | 3.74 |
| Limiter | 19.25 | 0.74 |
| Warmth | 20.33 | 1.82 |
| Three-band EQ | 23.03 | 4.55 |
| Full chain | 63.61 | 45.13 |

The [22-second SDL run](../../build/live.log) played the example with dummy audio and video and a local MIDI glob. It processed 1,072,384 frames, peak 0.9440, worst window P95 0.203 ms, maximum callback 0.539 ms, zero missed deadlines and zero skipped measurements. These are desktop callback times. Room is the lower-cost choice if device playback runs short on headroom.

## Verification

| Check | Evidence |
| --- | --- |
| [make test](../../build/test.log) | Passed. Unchanged phrase, Prism Drift, startup and owner hashes `c29d9a0b`, `d8ff59a9`, `63078316`, `8f244947`. |
| [make sanitize](../../build/sanitize-final.log) | Passed with ASan and UBSan on a copy of the final sources under `build/final/` to isolate generated test files. |
| [make ui-test](../../build/ui.log) and [make sanitize-ui](../../build/sanitize-ui.log) | Passed with dummy SDL and virtual controls. Lists, cancel, hold edits, reset, opt-in, live sync and PNGs covered. Owner four-tile PLAY averaged 714.7 µs per frame in the optimized draw test. |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 572,256 bytes |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 614,192 bytes |
| [make budget-aarch64](../../build/arm-budget.log) | AArch64 benchmark, 253,416 bytes |

Zero compiler warnings. [ELF inspection](../../build/elf.log) found highest glibc 2.29 in all three. Both apps depend directly on SDL2, libm and libc. The benchmark uses libm, libpthread and libc. No added shared libraries.

[The master tests](../../tests/master.c) measured 48 exact first returns at six tempos including both free-time bounds, six alternating echoes and a 120–180 BPM fade. Single-frame and 256-frame renders matched. The Hall write position advanced once per frame during overlap and the outgoing engine processed zero bus frames. The [key stem](../../build/master-T1.wav) stayed byte-identical to its dry reference. The [target stem](../../build/master-T2.wav) lost over 10% of summed absolute level.

Hall tests checked finite, non-subnormal output and feedback lines, stereo spread, size, damping, 9,600 frames of added pre-delay and decay. Worst final-second absolute peak at maximum decay was 8.79 × 10⁻⁹ after 11 seconds, well below −90 dBFS. The short setting reached exact silence. Switching algorithms left no old tail on re-entry. Other tests exercised right-channel detection, attack, release, key exemption, four silent pulses, linked compression, saturation, each EQ band, stopped recovery and a [32-voice render](../../build/limited.wav) bounded at 0.95 at both 48 and 44.1 kHz.

## Device follow-up

No device, real sound endpoint or external storage was accessed. No ARM binary was run. Setup, launcher, controls mapping, realtime request, capture device code, shipped songs and `proto/` remain unchanged.

- On the two online cores, does the ARM benchmark sustain the matched full-chain FADE case without deadline misses? Compare against the supplied M19 device FADE result of 3.41× and 3.77 ms maximum, CUT 2.79 ms, with 5.33 ms available. Record P95, maximum, overruns, CPU, REC drops and free memory. The desktop figures cannot establish Brick headroom.
- Listen to the Hall tail, type changes, fast tempo ramps, duck timing and limiter recovery on headphones. Check the quarter-note Pulse against an audible kick. Do the dynamics controls and list text read clearly on the Brick?
- Compare the four-second arranged export ending to live playback at maximum Decay and high Feedback. Long tails can be cut short. Subjective audio quality and physical controls remain unverified.
