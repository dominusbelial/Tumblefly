<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M55 · AMP optimization and guard

Branch `tf-m55`, base `cc3f1df`. **Desktop cost per insert at eight tracks fell 3.10× centred and 3.26× stereo.** All nine listening phrases and all 90 shipped song and fixture exports matched the baseline byte for byte. The edited 240 BPM scene B fade fell from 343.73 to 117.75 µs mean per callback. **Brick performance and listening remain open.** No device, mounted media, microphone or real audio endpoint was used.

[Owner listening pack](../../build/m55/listen.tar.gz) · [Brick benchmark pack](../../build/brick-bench.tar.gz) · [Desktop results](../../build/m55/summary.log)

## Playback and guard

- On **FX → AMP**, choose the track with left/right. Tap **A** on Preset to browse. **A + direction** edits, **Select + B** on Preset resets, **Y** opens help. No extra control or Simple-mode step.
- At **five or more enabled tracks with Drive above zero**, the existing 3.2 s message warns once on crossing the threshold. The gold count, Drive 0 hint and contextual help remain available on AMP. Returning to four clears the warning and rearms the message. Muted tracks count because their state still runs. Silent enabled tracks count conservatively. The warning changes no settings or audio.
- **Four is provisional.** In the supplied Brick log, three centred inserts passed the X2 mean and p95 gates at both tempi. Eight failed. The tighter of the two bypass p95 margins was 2550 − 2322.97 = 227.03 µs. The smaller measured desktop speedup from subtracting bypass in the centred X2 tests was 2.58×. For planning I allowed only 2× on the Brick and used the more expensive old stereo cost of about 110 µs per track. That allows four stereo inserts in 227 µs. This estimate assumes additive cost and leaves the Pluck savings out. It needs replacing with the measured sweep on the device. The older log recorded occasional late blocks even with one or two amps.
- On a **Fade**, each outgoing amplified track stops accepting new attacks at the boundary. Its sounding voices, LOOP and filter history continue under a cosine fade for 576 frames (12 ms). The incoming stem on that track rises with the matching sine, including when the new sound is dry. An absent incoming track gives a fade to zero. This avoids a bar-long hole or a sudden switch to a dry guitar. Other outgoing tracks continue on their own clock with the original bar fade. Sends and the Pump audio key see the short blend. Cut and Fill retain their existing transitions.

| Screen | Normal | Small | Square |
| --- | --- | --- | --- |
| Warning and message | [PNG](../../build/metal-amp-warning.png) | [PNG](../../build/small-metal-amp-warning.png) | [PNG](../../build/square-metal-amp-warning.png) |
| Warning help | [PNG](../../build/metal-amp-warning-help.png) | [PNG](../../build/small-metal-amp-warning-help.png) | [PNG](../../build/square-metal-amp-warning-help.png) |

## Listening and compatibility

Start quietly. The listening archive contains matched PCM16 takes rendered by the original and current listening tools. A is `cc3f1df`, B is M55. A separate **H → I** example demonstrates the intentional fade change from KIT DEMO with a one-bar Fade in an [edited copy](../../build/m55/fade.tfly). Listen at **4.36 s** for the handoff from Cold Tremolo to Tight Rhythm in [A](../../build/m55/listen/fade-A.wav) and [B](../../build/m55/listen/fade-B.wav). The stock song uses Cut.

The links in the table are the unattenuated regression renders from `make amp-test`. A uses the original scalar amp. B uses four copies of the same solo stem so that the SIMD code runs even for one guitar. Only the intended stem reaches the bus. Two independent B renders have to match A bitwise before PCM conversion. A zero sample difference means zero difference at every frequency, including phase. The last column compares native GCC 15.2 desktop and Bullseye AArch64 under QEMU across the whole synth and amp.

| Pair | A | B | Null dB | Max spectral magnitude difference | Desktop vs ARM null dB |
| --- | --- | --- | ---: | ---: | ---: |
| Cold Tremolo | [A](../../build/m55/amp-1-A.wav) | [B](../../build/m55/amp-1-B.wav) | −∞ | 0 | −∞ |
| Tight Rhythm | [A](../../build/m55/amp-2-A.wav) | [B](../../build/m55/amp-2-B.wav) | −∞ | 0 | −78.07 |
| Low A Chug | [A](../../build/m55/amp-3-A.wav) | [B](../../build/m55/amp-3-B.wav) | −∞ | 0 | −∞ |
| Glass Clean | [A](../../build/m55/amp-4-A.wav) | [B](../../build/m55/amp-4-B.wav) | −∞ | 0 | −∞ |
| Crunch | [A](../../build/m55/amp-5-A.wav) | [B](../../build/m55/amp-5-B.wav) | −∞ | 0 | −∞ |
| Classic Lead | [A](../../build/m55/amp-6-A.wav) | [B](../../build/m55/amp-6-B.wav) | −∞ | 0 | −80.28 |
| Clean Chime | [A](../../build/m55/amp-7-A.wav) | [B](../../build/m55/amp-7-B.wav) | −∞ | 0 | −∞ |
| Power Chord | [A](../../build/m55/amp-8-A.wav) | [B](../../build/m55/amp-8-B.wav) | −∞ | 0 | −∞ |
| Bass Grit | [A](../../build/m55/amp-9-A.wav) | [B](../../build/m55/amp-9-B.wav) | −∞ | 0 | −∞ |

- [Cross checks](../../build/m55/cross-release.log) enforce ≤ −70 dB relative RMS and ≤ 0.001 absolute peak difference across toolchains. The maximum was 0.00060207. The same differences occur with scalar processing because each local batch matched its scalar oracle. The precise source of the platform differences was not isolated. The [portable fallback](../../build/m55/fallback.log) also matched the native batch bitwise.
- [8× windowed-sinc comparison](../../build/m55/san-focused.log) on four hard-panned lanes gave **−73.83 dB** low fifth, **−50.44 dB** E6, **−41.01 dB** sweep. This includes phase and passband error. The test enforces the requested rounded M52a limits. No 1 dB allowance used.
- KIT DEMO A–N and Tutorial 3 A–L are the only bundled songs with AMP records. Every stereo master sample matched the scalar path, as did stem state at every 256-frame boundary. **Each scene has 0 LU loudness change and 0 dB peak change.** The independent old/new 24-bit exports cover all masters and individual stems. [Old](../../build/m55/old.sha) and [current](../../build/m55/held.sha) manifests over 13 songs and two fixtures, including DEMO and BRICKSYNTH 3, both hash to `52151aa3a120ddc7ca966177a78a3bdaba735de16b9c9c73fdd86965ff5c1e30`. [Legacy 1, 2 and 4 probes](../../build/m55/legacy.sha) matched too. No format, preset, default, startup song or golden changes beyond the six new warning images.
- The [guard test](../../build/m55/san-focused.log) measured peak 0.198287 and maximum adjacent step 0.032989 on the Glass Clean stem (limit 0.04). The last transition to zero must be under 0.001. It verifies the exact frame count, continued unamplified audio, modulation hold and silent endpoint. The KIT DEMO edited-fade test checks 256 versus 19 + 237 frame splits.

## Desktop measurements

Intel Core Ultra 9 285HX, GCC 15.2, C11, `-O3 -fno-math-errno -ffp-contract=off`, 48 kHz, 256-frame blocks. Three alternating runs pinned to CPU 6. Cells are medians of means and p95s in µs. VIEW, simulated capture, monitor and REC queue copies are included. [Stock 1](../../build/m55/stock-1.log) · [2](../../build/m55/stock-2.log) · [3](../../build/m55/stock-3.log) · [M55 1](../../build/m55/metal-1.log) · [2](../../build/m55/metal-2.log) · [3](../../build/m55/metal-3.log)

| Case | 220 before | 220 after | 240 before | 240 after |
| --- | ---: | ---: | ---: | ---: |
| X2 bypass | 86.83 / 128.71 | 75.90 / 114.05 | 87.36 / 129.03 | 76.87 / 114.48 |
| X2 one centred | 92.38 / 134.28 | 80.11 / 117.56 | 92.29 / 133.70 | 81.55 / 119.21 |
| X2 eight centred | 123.07 / 162.70 | 89.92 / 130.16 | 123.57 / 161.96 | 88.85 / 126.59 |
| X2 eight stereo | 157.54 / 196.16 | 99.25 / 137.21 | 157.60 / 193.49 | 99.32 / 136.87 |
| Eight moving controls + Keys | 176.41 / 242.73 | 120.45 / 233.39 | 177.06 / 243.01 | 119.87 / 231.06 |
| X4 eight stereo + Keys | 175.04 / 209.17 | 116.28 / 149.64 | 176.68 / 212.48 | 116.92 / 149.81 |
| Fade A | 285.02 / 407.67 | 115.53 / 149.28 | 292.43 / 411.06 | 115.76 / 148.53 |
| Fade B | 341.46 / 409.97 | 116.67 / 150.87 | 343.73 / 413.84 | 117.75 / 152.74 |

The worst M55 fade callback was 300.51 µs. No late blocks or REC drops in the three stress runs. KIT DEMO L mean / p95 went from 80.87 / 96.37 to 74.84 / 89.76 µs. M went from 60.85 / 71.38 to 43.65 / 52.22 µs.

**Cost per amp.** The isolated eight-track probe, including identical input copies, measured 4.221 → 1.361 µs centred and 8.467 → 2.600 µs stereo per 256 frames. For whole-callback X2, subtracting bypass and dividing by eight gives 4.53 → 1.75 µs centred at 220 and 4.53 → 1.50 at 240. The optimization relies on independent channels. A single centred guitar still runs scalar. Its marginal cost was 4.21 / 4.68 µs. Short spans and parameter ramps can also fall back to scalar.

### Existing budget

Two simultaneous stock/current pairs with CPU 2 and 4 swapped for the second pair. Other tests were running. Stock and M55 used the bundled bank, synthetic audio and no optional pack. Both M55 runs used the extracted fixture tree. [Before 1](../../build/m55/budget-before-1.log) · [2](../../build/m55/budget-before-2.log) · [After 1](../../build/m55/budget-after-1.log) · [2](../../build/m55/budget-after-2.log)

| Probe | Before | After |
| --- | ---: | ---: |
| DEMO realtime | 122.29× / 120.10× | 118.06× / 125.17× |
| Eight heavy + REC + monitor | 41.71× / 40.97× | 40.98× / 42.81× |
| VIEW off, average of four means | 125.00 µs | 123.59 µs |
| VIEW on, average of four means | 124.76 µs | 123.59 µs |
| Largest VIEW test callback | 0.465 ms | 0.496 ms |
| Tutorial 3 VIEW on, means | 61.42 / 63.16 µs | 58.01 / 55.47 µs |
| Tutorial 3 H → I edited fade VIEW on, means | 61.04 / 61.46 µs | 57.61 / 55.74 µs |
| Late / REC drops | 0 / 0 | 0 / 0 |

## File map and design

- `src/engine/amp.c`, `engine.h` and `engine.c` gather up to four independent channel histories per batch. SSE2 and NEON use the same arithmetic order. Identical L/R share one history until divergence. A silent hard-panned side stays idle until its first nonzero sample. Once histories diverge, equal input alone cannot justify discarding one side. The original 2× symmetric polyphase FIR, bias, two rational valves, DC filters, five-frame delay, filter coefficients, edit ramps and tail timing remain intact. Two EQ sections share each pass to overlap feedback work. Scratch storage is bounded to the control span. No heap or lock in rendering.
- In desktop experiments, one section per pass cost about 1.78 / 3.46 µs centred / stereo. Pairing sections reduced this to 1.34 / 2.60. A shorter four-tap odd phase gave 1.77 / 3.33 on the unpaired kernel and an exploratory saturation polynomial gave 1.87 / 3.61. Neither warranted changing the transfer function. The fixed cab and EQ already configure only when starting a path or changing settings. No fitted EQ, ADAA or table substitution was needed.
- `src/engine/sound.c` removes a remainder operation from pick excitation, uses bounded comparisons for the Pluck limiter and exploits the exact 1 or 4 interpolation divider. This also helps the expensive amp-free chord baseline. A separate Pluck block loop did not pay and was discarded.
- `src/engine/arrangement.c`, `engine.c` and `bus.c` implement the per-track handoff. Cloned tails hold current controls to avoid extrapolating the last 64-frame slope. The outgoing sequencer skips those tracks. When every outgoing track has AMP it can skip the remaining transport work.
- `src/ui/editor.c`, `ui.h`, `draw.c` and `README.md` provide the warning, controls and measurement guidance. `tests/ui.c` and `tests/screens.py` test threshold transitions, message lifetime, unchanged song hash and screenshots.
- `tools/amp_phrases.h` shares both listening sequences with `tools/metal_listen.c` and `tests/amp.c`. `tests/metal.c` tightens the alias gate. `tests/amp_cross.py` checks float output. `tests/metal_budget.c` sweeps 0–8 on both positions, measures scalar and batch cost and counts late blocks per scene. The old benchmark repeated the run total on each scene. `Makefile` adds the tests and pack.

## Verification and handoff

- [`make test`](../../build/m55/test-held.log), [`make sanitize`](../../build/m55/san-final.log), [`make ui-test`](../../build/m55/ui-release.log). All three passed with zero compiler warnings. The suites used isolated build directories and reused engine objects compiled with each suite’s flags. The tutorial-specific engine source was compiled with the relevant test define. After adding the hold at fade entry and switching the alias probe to the batch path, I reran the [sanitized AMP, metal and arrangement tests](../../build/m55/san-focused.log). SDL tests used dummy output, fakes and PTYs.
- [`./build.sh`](../../build/m55/brick-final.log) and [`./build.sh desktop`](../../build/m55/desktop-final.log) built both releases with zero warnings. [ELF checks](../../build/m55/elf.log) show at most GLIBC_2.29. The app depends on SDL2, libm and libc. Both benchmark executables use libm and libc. The REC benchmark also uses libpthread. No new app dependency.
- `make amp-cross QEMU=build/qemu/usr/bin/qemu-aarch64` used the locally extracted SHA-256-checked Ubuntu QEMU user binary and a static test executable compiled for Cortex-A53. The [AArch64 metal suite](../../build/m55/metal-arm.log) also passed with the same rounded 8× results. Emulation is useful for PCM and assertions only. [Listening tool checks](../../build/m55/metal-audio.log) validated 135 WAVs. [Original wet takes](../../build/m55/base-phrases.sha) matched the updated listening tools.
- [`make brick-bench-pack`](../../build/m55/pack-release.log) leaves [budget-aarch64](../../build/budget-aarch64), [metal-budget-aarch64](../../build/metal-budget-aarch64) and [brick-bench.tar.gz](../../build/brick-bench.tar.gz). Extract on writable storage. From `brick-bench/` run `./budget-aarch64` followed by `./metal-budget-aarch64`. Both fixtures, the empty recording directory, two samples, KIT DEMO and three tutorials are in the archive. I verified the extracted tree against the files used by the native benchmark runs. The Brick executables have not run on hardware.

**Device checks for the orchestrator.** Record the two direct speedups, X2 mean and p95 at both tempi for every count, the four-to-five stereo change, and the worst fade entry and late count. Look for ≥2× direct speedup, eight centred amps under 1.76 ms mean and 2.55 ms p95, zero fade misses at 5.33 ms, and no REC drops. Check how the warning reads during playback and whether the short guitar handoff works on headphones and the speaker. Brick callback timings, safe count, drawing load and owner approval remain unverified.
