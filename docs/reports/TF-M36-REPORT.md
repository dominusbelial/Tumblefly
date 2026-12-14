<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M36 · Master compressor and sidechain pump

2026-12-14 · `tf-m36` · baseline `d6e1931` (TF-M35)

**Simple → SONG → Pump** ducks the other tracks on each kick. **Compressor**
offers Glue, Punch and Loud. Both processors start off. All 12 comparison
masters and 38 stems matched the previous desktop build byte for byte.

[Make the pads breathe](../../README.md#make-the-pads-breathe) ·
[Example song](../../build/breathe.tfly) · [Processed WAV](../../build/breathe.wav) ·
[Same mix with both bypassed](../../build/bypass.wav)

The eight-second example plays the shipped kick on T1 against Haze pad on
T2 and Deep bass on T3. Note mode uses 80% depth, a quarter-note release
and the Slow curve. The compressor uses Glue settings. Both renders have
the original limiter on. All links into `build/` are local, ignored artifacts.

## Controls

- On **Simple SONG**, press **A** on Pump to switch it on or off.
  **Left/right** changes Depth by five points. **X** picks the trigger.
  With no trigger chosen, switching on picks the first enabled track.
  With no target bits set, Simple selects all eight. The key is exempt.
  Existing selections survive toggling.
- On **Compressor**, press **A** to choose Off, Glue, Punch or Loud.
  Left/right cycles the same list. Off keeps manual parameters. Custom
  indicates a combination outside the preset list.
- In **Advanced → FX**, move up/down through Mix, Space, Dynamics,
  Comp and Pump. Up from Mix wraps to Pump. Hold **A** and use
  left/right for fine edits or up/down for coarse edits. **B** resets.
  **Y** opens help. **Start** works in the lists.
- Turn Pump on. Tap **A** on Trigger for Off or T1–T8. Confirm with
  **A**, cancel with **B / Menu**. On Duck Track, left/right selects
  the track and **A + right / left** adds or removes it. Gold marks
  the key, mint the targets. Use **Menu + left / right** to undo or redo.
- Advanced Pump lives in master FX because its envelope, key and mask
  span multiple tracks and scenes. This also keeps the detailed timing
  controls off Simple SONG. TF-M20's audio/Pulse ducking and Glue
  blend remain available independently. Both duckers can act together,
  each exempting its own trigger.

| Compressor preset | Threshold | Ratio | Attack | Release | Makeup |
| --- | ---: | ---: | ---: | ---: | --- |
| Glue | −12 dBFS | 2:1 | 10 ms | 150 ms | Auto |
| Punch | −16 dBFS | 4:1 | 30 ms | 100 ms | Auto |
| Loud | −20 dBFS | 8:1 | 2 ms | 80 ms | Auto |

## Signal path

**Compressor.** After sends, looper mix, performance, master filter, EQ,
Glue and Warmth, the louder absolute channel drives one feed-forward gain
before the limiter or soft clipper. Amount lowers the threshold from 0 to
−36 dBFS. Above it, the requested linear gain is
`(threshold / peak) ^ (1 − 1 / ratio)`. Successive square roots implement
the three ratios. Attack and release smooth linear gain reduction with
one-pole time constants (63.2% of a step). Tiny residuals clear to zero.
Manual makeup adds 0–18 dB. Auto replaces it with half the static gain
reduction at a 0 dBFS input. Live makeup and bypass changes ramp over
256 frames. The meter reads linked reduction before makeup from the
audio snapshot, with a 24 dB bar and a numeric readout.

**Pump.** Note mode observes actual voice starts before the internal
MIDI-only signal is cleared. This includes rolls, delayed attacks, live
notes and muted ghost triggers. A LOOP clip has no sequenced note-ons,
so use Audio for its playback. The incoming render stops on event
boundaries. An outgoing scene can cross several boundaries in the same
span, so a 64-bit mask carries its exact attack offsets. Audio mode
follows unmuted stereo peaks before either ducker, blending both scenes.
A peak of 0.25 reaches full depth. Sustained peaks can keep it down.

One shared envelope produces a gain for each frame. Note mode resets
to full depth on the attack frame. Each frame uses the current tempo to
advance a 1/16, 1/8, 1/4 or 1/2 release, or fixed 10–3000 ms in Free MS.
For remaining fraction `d`, the Linear, Fast and Slow curves use `d`,
`d²` and `d × (2 − d)` respectively. Gain is one minus Depth times
the curve. Both scene contributions use that gain before sends. The
mask always excludes the key, even if its saved bit is set.

**Recording and export.** Offline WAV, Jam REC and master resampling
hear the processed master. Stems retain the per-track tap used by TF-M20,
including track ducking and Pump, before all master processing. With
Pump off the new compressor alone cannot change stems. External MIDI
messages retain their original velocities. Sample audition, monitoring
and click retain their original downstream routing.

## Files and compatibility

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `song.c` | Song fields, DSP state, defaults, ranges and transactional serialization |
| `src/engine/engine.c`, `bus.c` | Attack timing, outgoing scene offsets, linked track gains, audio detector and stopped recovery |
| `src/engine/master.c`, `src/platform/queue.h` | Compressor, smoothing, output order and meter snapshot |
| `src/ui/ui.h`, `simple.c`, `editor.c`, `history.c` | SONG rows, presets, trigger picker, routing, undo and redo labels |
| `src/ui/draw.c`, `small.h` | FX views, native small controls, meter, targets, help and hints |
| `tests/master.c`, `looper.c`, `budget.c` | DSP, file, timing, recording, render guards and paired workloads |
| `tests/ui.c`, `screens.py` | Controller, undo, meter and both PNG sizes |
| `README.md` | Walkthrough, controls, signal path, stem behavior and field ranges |

No version bump. The original 18 integers of `#tf-fx` are unchanged.
A separate optional v7/v8 `#tf-dynamics` comment stores 15 integers.
In order, these are compressor enable, amount, ratio index, attack,
release, makeup, Auto, Pump enable, trigger, mode, mask, depth, release
division, free milliseconds and curve. The [format table](../../README.md#songs)
gives ranges and defaults. Neutral songs omit the line. Old builds
ignore it and drop it on resave. New loads reject duplicates, wrong
width and out-of-range values without changing the current song.

On x86-64, Song grew from 977,640 to 977,704 bytes and Engine from
6,866,200 to 6,866,376 bytes. All render state and scratch storage are
bounded. No new allocator, mutex, I/O or worker runs in the render path.

## Desktop budget

[Three alternating pairs](../../build/measure/medians.log) of native
`tests/budget.c` runs, baseline and final binaries, GCC 15.2,
`-O3 -fno-math-errno -ffp-contract=off`, CPUs 2 and 4 on an Intel Core
Ultra 9 285HX. Runs 2–4 use the final engine. Other verification jobs
were running during parts of the measurements. Each row covers
20 seconds in 256-frame calls at 48 kHz. Higher multiples are faster.
Percentages divide wall time by audio duration.

| Workload | TF-M35 | TF-M36 | TF-M36 wall time |
| --- | ---: | ---: | ---: |
| Owner as saved | 116.29× | 116.27× | 0.86% |
| Eight heavy tracks, REC and monitor | 45.92× | 45.58× | 2.19% |
| Granular, 32 voices, REC and monitor | 28.69× | 28.07× | 3.56% |
| Eight arpeggiators, Ladder, full FX and motion | 29.79× | 29.24× | 3.42% |
| Owner fade, FX and tempo ramp | 53.88× | 52.87× | 1.89% |
| Eight Tracker tracks, Ladder, full FX, REC and monitor | 38.46× | 38.40× | 2.604% |
| Same with compressor and Note pump | — | 37.94× | 2.636% |
| Same with compressor and Audio pump | — | 37.86× | 2.641% |

The last three rows use 240 BPM, 50% swing, 32 Saw voices, full sends
and the existing FX workload. The new pair adds −18 dBFS, 4:1, Auto
makeup and T1 pumping seven targets at 50% with an eighth-note release.
All 3,750 blocks hit 32 voices with 10,240 attacks and zero REC drops.
Relative to the matched TF-M36 bypass run, elapsed cost rose **1.21%**
for Note and **1.43%** for Audio. The original heavy eight-track case
moved from 2.178% to 2.194% of real time. The workstation numbers
cannot establish device headroom.

A [22-second dummy SDL run](../../build/callback.log) with both effects
enabled on the eight-track owner song processed 1,078,784 frames.
Worst window P95 was 0.135 ms and maximum callback was 0.371 ms
against 5.33 ms available, with zero deadline misses and skipped
measurements. The software draw test measured 724.9 µs per four-tile
PLAY frame and 294.2 / 225.9 µs for the two small Owner pages.

## Verification

- [make test](../../build/test-final.log) and
  [make sanitize](../../build/sanitize-final.log) passed all engine suites.
  The initial sanitizer process stopped during the budget run. The
  complete rerun used ASan and UBSan with reusable instrumented engine
  objects in an isolated build directory. The final optimized run also
  reused engine objects after adding the fade and callback guard cases.
  PCM goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316`, `8f244947`.
- [make ui-test](../../build/ui-final.log) and a separate
  [ASan/UBSan controller smoke test](../../build/ui-sanitize.log) passed.
  Coverage includes gamepad edits, live snapshots, picker cancellation,
  presets, multi-select, undo/redo and the existing screenshot hashes.
  SDL used dummy drivers and MIDI used fakes and PTYs.
- The compressor tests check five input levels at all ratios, right-side
  detection, linked gain, time constants, exact silent recovery,
  makeup, Auto and bypass ramps. Pump checks include the frame of the
  hit, three curves, free time and all four divisions at 40, 93, 120,
  177 and 300 BPM, key exemption, two targets and an untouched track.
  MIDI-only X2 attacks at frames 6,000 and 9,000 fired in Note mode and
  stayed silent in Audio mode.
- Both modes matched single-frame rendering in 253-frame calls during a
  120–180 BPM fade with only the outgoing key enabled. Heap and mutex
  wrappers guarded both modes with compression active. A 96,000-frame
  WAV matched the Jam recorder and tape capture PCM sample for sample.
  Changing only the compressor left both stems byte-identical.
- [Full-file comparisons](../../build/compare.log) used the same samples
  and both desktop binaries on the four shipped songs, both fixtures
  and generated BRICKSYNTH v1–6 examples. Startup SHA-256 remained
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  TF-M35 rendered the tagged example identically to TF-M36 with the
  comment stripped, master and all three stems. [Hashes](../../build/compat.log)
  also show that enabling the effects changed T2, T3 and the mix and
  preserved T1.

### Release builds

[ELF inspection](../../build/elf.log) confirmed all three are PIE,
with no additional shared libraries. Both apps directly need SDL2,
libm and libc. The benchmark needs libm, libpthread and libc.
All commands exited zero with no compiler warnings.

| Command | Target | Bytes | Highest glibc |
| --- | --- | ---: | --- |
| [./build.sh](../../build/brick.log) | AArch64 Cortex-A53 | 905,880 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 970,224 | 2.29 |
| [make budget-aarch64](../../build/arm-budget.log) | AArch64 Cortex-A53 | 360,256 | 2.29 |

### Screenshots

| View | 1024 × 768 | 640 × 480 |
| --- | --- | --- |
| Simple SONG | [View](../../build/simple-pump.png) | [View](../../build/small-simple-pump.png) |
| Compressor presets | [View](../../build/comp-presets.png) | [View](../../build/small-comp-presets.png) |
| Compressor and live reduction | [View](../../build/compressor.png) | [View](../../build/small-compressor.png) |
| Pump and targets | [View](../../build/sidechain.png) | [View](../../build/small-sidechain.png) |
| Trigger picker | [View](../../build/pump-key.png) | [View](../../build/small-pump-key.png) |
| Master FX help | [View](../../build/fx-help.png) | [View](../../build/small-fx-help.png) |
| Simple help | [View](../../build/simple-help.png) | [View](../../build/small-simple-help.png) |

## Handheld follow-up

- With eight heavy tracks and REC, how do both modes compare to the
  Brick reference of about 33% of one audio core, 2.55 ms maximum
  callback, zero overruns and 7–16% UI? Check P95, drops, free RAM
  and thermals, including scene fades.
- Check the reduction display, trigger colors and target editing on the
  physical controls. Listen for clicks on hard retriggers, especially
  100% depth on sustained bass, and for preset level changes. Note
  attacks deliberately reach full depth on the attack frame.
- Verify physical MIDI timing and listening balance against an external
  kick. The external instrument's audio bypasses this internal master.

No device access, deployment, ARM execution, physical audio or MIDI,
or listening test. ARM PCM identity, private songs and the optional
sound pack remain unverified. Platform setup, launcher, realtime
request, capture selection, button configuration, shipped songs and
`proto/` are unchanged.
