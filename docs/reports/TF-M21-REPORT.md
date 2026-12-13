<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M21 · Tunings and scene FADE

2026-12-13 · `tf-m21` · baseline `90b64bf`

**12-TET at 440 Hz remains the default.** All 77 desktop master and stem comparisons matched the baseline byte for byte. The FADE changes reduce the time spent at the scene boundary. The Brick's 3.5 ms target still needs a device measurement.

[Player guide](../../README.md#choose-a-tuning) · [Two-scene example](../../build/tuned-fade.tfly) · [Listen to the example](../../build/tuned-fade.wav) · [AArch64 budget executable](../../build/budget-aarch64)

The example uses the owner fixture with one-bar FADEs, both sends, a 112–132 BPM ramp and full master FX. It alternates Rast at 432 Hz with lifted 19-EDO at 442 Hz over eight bars. The whole render includes the four-second export tail. All links into `build/` refer to local ignored files.

## Controls and screenshots

1. Tap **A** on Simple **SONG → Scale**, Advanced **Source → Song Scale**, or **Arrange → Scale** for a scene. The [scale picker](../../build/tuning-scale.png) shows the active tuning and reference. Press **X** to open [Tuning](../../build/tuning.png).
2. **Up/down** selects the table. **Left/right** adjusts A4 by 1 Hz from 415 through 466. **L/R** cycles 415 Baroque, 432, 440 and 442. **X** selects standard tuning. **A** confirms, **B / Menu** returns to Scale and **Start** controls playback. Browsing the tuning list leaves the sound alone until confirmation. [Advanced help](../../build/help.png) and both hint bars show the shortcut.
3. [Scala files](../../build/tuning-scala.png) appear after the built-ins. **A** imports the selected file. The reader works in the editor. It rejects symlinks, non-regular files, oversized input and invalid scales. The previous tuning survives errors. The list shows up to 32 non-hidden files, sorted by filename.
4. On the [Tracker](../../build/tuning-phrase.png), DEG shows signed distance from the tonic. **A + right** on an empty cell inserts +0. **A + left/right** moves one degree and **A + up/down** moves a period. The sidebar identifies the root and period. Slice addresses keep note names.

## Design and compatibility

- A4 sets the frequency of the equal-tempered reference grid. Its value at the song root anchors the table. Degree zero is unison. Signed indexing repeats the table by the final interval, including below the root. The old calculation stays in place for default songs. Tuning math runs at note or pitch changes. The render path uses fixed storage without heap allocation, locks or file reads.
- The twelve-note octave tables keep the 22 existing scale shapes. Just major and minor are 5-limit variants. Pythagorean uses pure fifths and quarter-comma meantone uses fourth roots of five. The chain runs from −4 to +7 fifths. The exact ratios and mapping rules are in the [guide](../../README.md#choose-a-tuning).
- Other tables supply their own scale. The three quarter-tone grids are fixed interpretations of [Rast](https://www.maqamworld.com/en/maqam/rast.php), [Bayati](https://www.maqamworld.com/en/maqam/bayati.php) and [Hijaz](https://www.maqamworld.com/en/maqam/hijaz.php), with the upper Rast option for Hijaz. Slendro and Pelog use illustrative unequal ratios. These choices approximate pitch collections only. The built-ins also include 19-EDO, 24-EDO and 13-step Bohlen-Pierce with a 3/1 period.
- Tracker, generators, pads and MIDI share key numbers 0–127. In degree mode every key counts, including black keys. The root key is +0. Extreme pitches fold by whole periods into the equivalent of MIDI 0–132 before reference, bend and modulation. MIDI input keeps velocity, pedal and continuous ±200-cent bend. MIDI output is unavailable, so no outbound microtonal bend messages are sent.
- Chord names and progression records stay chromatic. Degree mode projects chord tones to the nearest steps, collapses duplicates and stacks the next tones for inversions. Scale harmony uses two and four steps on smaller tables, or approximates the chromatic third and fifth on tables above eight degrees. Octave follows the table period. Existing rhythm, timing, accents, performance FX and the one shared master bus remain in use.
- Sample roots are recording pitches on the 440 Hz grid. Pitched samples scale the correction by key tracking. Zero tracking and slice triggers retain their playback behavior. Granular follows the table. LOOP Song follows the tonic and A4. Chord adds the projected interval, retaining the existing nearest-octave convention. Off and Free ignore tuning. The original Trim, Stretch and Repitch rules still apply.
- Each scene captures the complete tuning and reference, even with Sounds set to Previous. Either side of a FADE can have a different table. Stop restores the base song. A change to the playing scene must be captured to persist. The optional [v7/v8 tuning tag](../../README.md#songs) is separate from the strict scene detail records so previous readers can skip it. Default targets emit nothing. Each target can occur once. The loader validates the entire song before replacement. Older readers play the stored key numbers at 12-TET 440 and lose the tags on resave.
- The [Scala subset](https://www.huygens-fokker.org/scala/scl_format.html) allows 1–24 increasing positive steps, decimal cents and integer or fractional ratios, 100–2160 cent periods, a 16 KiB file limit and 63-byte numeric tokens. Saved intervals have 0.001-cent resolution, including the period. No filename dependency or separate keyboard map. Song size is 745,824 bytes and Engine size is 6,535,416 bytes on x86-64, up 3,868 and 4,224 bytes.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/tuning.h`, `tuning.c` | Built-in tables, signed degree arithmetic, nearest step and bounded Scala parser |
| `src/engine/engine.h`, `engine.c` | Tuning and clip state, pitched voices, roles, tracker lift, borrowed wave slots and eviction |
| `src/engine/generators.c`, `notes.c`, `harmony.c` | Generator ranges, Life, Butterfly, pad periods, chord projection, register and voicings, compact lane reset |
| `src/engine/loop.c` | Follow Key reference and chord corrections |
| `src/engine/song.c`, `arrangement.c` | Defaults, tags, scene capture and recall, selective FADE state transfer |
| `src/ui/ui.h`, `tuning.c`, `editor.c`, `draw.c`, `simple.c` | File selection, gamepad handling, tuning and degree displays, help and Simple New |
| `tests/tuning.c`, `Makefile` | Engine and sanitizer coverage |
| `tests/ui.c`, `screens.py`, `budget.c` | Input and screenshot coverage, block timings |
| `README.md`, this report | Playing instructions, mapping, persistence, evidence and device follow-up |

## FADE investigation

**Median switch block fell 48% from 0.212 to 0.110 ms.** Both proposed causes contributed on desktop. Most of the extra boundary time was memory traffic. The next few blocks were also doing extra DSP for sustained voices whose waveform cursors had been disconnected.

The [structure measurements](../../build/sizes.log) showed a 741,956-byte baseline Song, of which `preserve()` copied 359,992 bytes. It already skipped the arrangement. The larger costs together were 420,480 bytes of sequencer voices, 52,704 of live voices, 136,704 of LOOP players and 57,408 of note queues. Restart also cleared all 420,480 sequencer voice bytes. The benchmark has no tracker lanes, active LOOP players or live keys.

- Copy the shared order and chain grid for clock advancement. Freeze only linked phrases on active tracker tracks and any referenced by queued events. Keep the old voices' patches and generator state. Skip song automation, unused players, empty queue capacity and inactive live slots. The song portion on the benchmark is about 41 KB. Dense tracker songs and Pluck patches can require more copying.
- Copy each voice through its active DSP member. Only Pluck carries its delay line. On restart clear the lane headers (24,576 bytes total). The next attack initializes the DSP storage. The master FX bus, automation and delay/reverb tails remain single and continuous.
- Inherited cached voices borrow the original cache slots, including their cursors. Both sides execute serially. An eviction detaches local and borrowed readers, which continue from exact filter and phase state. New attacks use the outgoing engine's own cache. A single cache for both keys increased later block times in the test below.

### Isolating the cause

[Separate instrumented runs](../../build/profile.log) used a local copy of the benchmark limited to the FADE + FX + ramp case. Monotonic timers bracketed `preserve()` and the full switch in that copy only. Each row is the median over 60 boundaries, six 20-second runs on CPU 2. Times are milliseconds. These short tests were separate from the alternating runs below. The two intermediate builds were diagnostic variants.

| Variant | Preserve | Full switch | Block −1 | Switch block | Block +1 | Block +2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Baseline](../../build/profile-base.log) | 0.05625 | 0.06461 | 0.093 | 0.1735 | 0.106 | 0.107 |
| [Selective copy, inherited caches cleared](../../build/profile-cold.log) | 0.00583 | 0.00886 | 0.096 | 0.124 | 0.107 | 0.108 |
| [Selective copy, all waves shared](../../build/profile-shared.log) | 0.00543 | 0.00822 | 0.113 | 0.118 | 0.079 | 0.080 |
| [Final, only inherited waves borrowed](../../build/profile-final.log) | 0.00489 | 0.00764 | 0.093 | 0.1065 | 0.075 | 0.076 |

### Release benchmark

The checked-in [budget test](../../tests/budget.c) times all 3,750 blocks, identifies scene changes by revision and prints after rendering. Each line gives the two preceding and two following blocks plus the largest remaining block before the next scene and its offset. A block is 256 stereo frames at 48 kHz, with 5.333 ms available.

[Before 1](../../build/before-1.log) · [After 1](../../build/after-1.log) · [Before 2](../../build/before-2.log) · [After 2](../../build/after-2.log) · [Before 3](../../build/before-3.log) · [After 3](../../build/after-3.log)

| FADE + FX + ramp, ms | −2 | −1 | Switch | +1 | +2 | Later peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First switch at block 401, before | 0.052 | 0.052 | 0.157 | 0.123 | 0.124 | 0.138 |
| First switch, after | 0.053 | 0.052 | 0.089 | 0.093 | 0.092 | 0.131 |
| Median of 30 switches, before | 0.0975 | 0.0945 | 0.212 | 0.107 | 0.108 | 0.1295 |
| Median of 30 switches, after | 0.0975 | 0.094 | 0.110 | 0.075 | 0.0775 | 0.125 |

The worst switch block across those runs fell from 0.418 to 0.125 ms. Whole-run maxima, including scheduling delays away from the switch, were **0.233 / 0.465 / 0.421 ms before** and **0.130 / 0.304 / 0.340 ms after**. The final 0.340 ms peak was 250 blocks after switch 3358. The source of individual off-boundary outliers was not established.

### Desktop throughput

[Three alternating pairs](../../build/medians.log), Intel Core Ultra 9 285HX, CPUs 2 and 4, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`. Both versions used the same timing harness. Values are median multiples of real time. Higher is faster. REC cases reported zero drops.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner as saved | 120.46 | 117.14 |
| Stopped | 414,516 | 410,408 |
| Owner + REC | 119.25 | 120.32 |
| Owner + REC + T2 preview | 112.26 | 111.49 |
| Prism Drift | 128.25 | 128.41 |
| Worst | 59.98 | 59.65 |
| Worst + REC and monitor | 59.14 | 58.91 |
| Eight tracks + REC and monitor | 43.91 | 43.69 |
| Three tracks + REC and monitor | 76.93 | 76.06 |
| Eight tracks + REC and monitor, 32 granular voices | 29.62 | 29.48 |
| Same with new sources | 29.42 | 29.31 |
| Same with motion | 28.74 | 28.77 |
| Same with motion and full FX | 27.69 | 27.47 |
| Eight stereo LOOP Stretch tracks | 158.15 | 157.16 |
| Owner CUT | 130.05 | 130.04 |
| Owner FADE | 60.66 | 62.47 |
| CUT + sends + ramp | 118.62 | 118.28 |
| FADE + sends + ramp | 57.62 | 59.53 |
| CUT + FX + ramp | 99.26 | 98.87 |
| FADE + FX + ramp | 53.01 | 54.14 |

The full-chain FADE case gained 2.13% throughput. Ordinary eight-track REC lost 0.50% and full FX with motion and recording lost 0.79%. The owner row lost 2.76% in the short wall-clock runs. A [follow-up CPU-time test](../../build/owner-cpu.log) isolated the owner song on CPU 2 over nine alternating 60-second pairs. Throughput was 120.602× before and 120.240× after, down 0.30%, with 3,892 attacks each time. The desktop results do not establish the cost on the handheld.

## Verification and builds

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed. Phrase, Prism Drift, startup and owner PCM hashes remain `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`. |
| [make sanitize](../../build/sanitize-final.log) | ASan and UBSan passed on a private copy of the final code under `build/final` to keep test files separate. |
| [make ui-test](../../build/ui.log) and [make sanitize-ui](../../build/sanitize-ui.log) | Passed with dummy SDL, virtual buttons and fake inputs. Owner four-tile PLAY measured 742.6 µs/frame in the optimized software draw test. |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 594,120 bytes |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 635,784 bytes |
| [make budget-aarch64](../../build/arm-budget.log) | AArch64 benchmark, 270,776 bytes |

Zero compiler warnings. [ELF checks](../../build/elf.log) found a highest glibc version of 2.29 on all three binaries. Apps still require only SDL2, libm and libc directly. The benchmark uses libm, libpthread and libc.

- [Tuning tests](../../tests/tuning.c) cover all built-in degree frequencies to 0.000001 cent, negative degrees, 52 reference values, period jumps, every chord quality on the new grids, inversions, power chords, role register, MIDI queue and bend, all voice types, fixed sample speed and all three LOOP fits. The [Tracker sine](../../build/tuned-T1.wav), [Rings sample](../../build/tuned-T2.wav) and [chord-following LOOP](../../build/tuned-T3.wav) passed a 100 ms zero-crossing check within 11 Hz of 528.791 Hz. Separate assertions check the exact base increments and LOOP speeds.
- The tests cover Scala ratios, cents, non-octave periods, malformed data, 20,000 deterministic mutations, full-size embedded tables, invalid song tags, scene handoff, wave eviction and Stop restoration. UI tests cover cancel, apply, reference presets, editing during play, failed and successful import, tracker entry and a scene-specific choice.
- [Whole-song comparison](../../build/compare.log) used the before and after Bullseye desktop binaries with the same samples. All 15 masters and 62 stems passed `cmp` for four shipped songs, both fixtures, generated BRICKSYNTH versions 1–6, the owner FADE arrangement and two tracker FADE arrangements spanning the voice types. The startup WAV retained SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. The baseline binary rendered the tagged example identically to the untagged arrangement. The new binary rendered the tuned example differently.
- An [18-second dummy SDL run](../../build/live.log) played the tuned arrangement for 875,264 frames with zero callback deadline misses and zero skipped readings. Worst window P95 was 0.212 ms, maximum 0.542 ms.

## Device follow-up

No device, real audio endpoint, external storage or main checkout was used for builds or measurements. The ARM binaries were cross-compiled only. Physical controls, listening quality, device CPU, ARM PCM identity and the **under 3.5 ms** maximum are unverified. Private song collections were outside the comparison.

1. With Tumblefly running under the same clock and core settings as M20, does the ARM budget keep FADE + FX + ramp below 3.5 ms on repeated runs? The supplied M20 maxima were 5.50, 5.61, 6.74 and 4.64 ms. Check the new switch lines and later offsets separately, along with P95, deadline misses, REC drops and temperature.
2. Repeat with Pluck, tracker-heavy and simultaneous LOOP scenes, where the old transport needs more state. Listen for discontinuities on chord changes and cues during a fade. Check Stretch on tuned clips against the other pitched tracks.
3. Confirm that degree signs, the reference readout and the distinction between the old Pelog scale and the new Pelog tuning are clear on the Brick. Check the chosen approximations with musicians familiar with the traditions.
