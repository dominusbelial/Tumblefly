<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M12 performance pass

**The saved owner song went from 53.50× to 120.46× real time on the workstation.**
That is 2.25× faster and 55.6% less render time. A 30-second SDL run had
zero deadline misses. All six master WAVs and all six 30-second float
renders matched the starting engine byte for byte. **Brick CPU and
latency remain unverified.**

[ARM app ZIP](../../build/Tumblefly-M12.zip) ·
[ARM benchmark with inputs](../../build/TF-M12-benchmark.zip) ·
[Desktop callback log](../../build/live.log) ·
[Budget comparison](../../build/medians.log)

## Which song was measured

The [owner file](../../tests/fixtures/owner-4tools.tfly) arrived during
the pass. I replaced the provisional benchmark results with a new
baseline from the untouched `6460069` engine on `tf-m12`. The only
addition to the supplied file is an SPDX comment. Its `enabled 255`
turns on **eight** tracks. T1–T4 are Swarm/Kick, Butterfly/Sun bell,
Fireflies/Bent tine and Rain/Beacon. T5–T8 add Tumbler, Life, Pendulums
and Double Pendulum. The first three of those extra sources play Soft
keys, an FM sound. All eight have zero sends. The “owner 4 tools” line
honors the saved mask.

For comparison, a separate 60-second run with only T1–T4 enabled
measured 105.74× → 147.16×, **1.39×**. That variant clears the 45×
workstation proxy but falls short of a twofold gain. The saved song
benefits much more from repeated fixed-pitch FM notes. Confirm the
enabled mask on the device before comparing thread readings.

## Profiles

Host `perf record` denied even user CPU-clock sampling
(`perf_event_paranoid=4`). I used GNU gprof in `tumblefly-desktop`
with GCC 10.2.0, static libm, optimized objects and `-pg` at link time
only. This samples self time at 10 ms without a call counter on each
sample. Each pinned run played 480 seconds in 256-frame blocks with
both shipped samples. Percentages include inlined callees. Small shares
are noisy. The same workload took fewer CPU seconds in every row.

| Song | Before, top self times | After, top self times | CPU seconds |
| --- | --- | --- | ---: |
| [Owner before](../../build/base/real.prof) · [after](../../build/final/owner-4tools.prof) | mix 79.66%, bus_frame 8.91%, sound_frame 3.85%, engine_render 2.41%, `__kernel_tanf` 0.80% | voice_block 69.87%, bus_block 10.63%, sound_frame 6.46%, envelope 3.29%, control 1.27% | 8.70 → 3.95 |
| [Motion before](../../build/base/motion.prof) · [after](../../build/final/motion.prof) | mix 54.68%, bus_frame 15.86%, sound_frame 14.31%, engine_render 2.83%, sincosf32x 1.98% | voice_block 42.59%, bus_block 21.03%, sound_frame 19.31%, envelope 4.31%, control and motion_control 1.72% each | 3.53 → 2.90 |
| [Tools before](../../build/base/tools.prof) · [after](../../build/final/tools.prof) | mix 53.60%, bus_frame 18.44%, sound_frame 16.71%, engine_render 2.59%, control and sound_control 1.44% each | voice_block 46.38%, sound_frame 18.10%, bus_block 17.24%, envelope 7.41%, control 2.41% | 3.47 → 2.90 |

Line samples put filter state, coefficient ramps and both stages of FM
inside the original mixer hotspot. The existing sine already uses a
table and a double-precision residual. Most filter math already runs at
750 Hz. Swarm runs at 50 Hz, Fireflies uses a linear mean-field update,
and the other models run on control ticks, physics steps or event
deadlines. Disabled tracks stay skipped. Mute keeps phase, modulation
and voice stealing in sync. I retained those models, the original
floating-point mode, all envelope tails and a single audio thread.

## What saved time

[Incremental runs](../../build/ablation.log) used the median of three
60-second owner renders on CPU 2, GCC 15.2, 3,892 triggers each.
Percentages are throughput changes from the preceding row.

| Cumulative changes | Real time | Gain |
| --- | ---: | ---: |
| Original engine and flags | 53.56× | — |
| `-O3 -fno-math-errno`, retaining `-ffp-contract=off` | 56.82× | 6.1% |
| Skip empty feedback lines and silent stopped blocks | 57.84× | 1.8% playing |
| Render each voice up to the next event, wrap phase only when needed | 60.24× | 4.2% |
| Share exact, filtered note beginnings | 104.18× | 72.9% |
| Process cached ADSR segments in vectorizable loops | 108.04× | 3.7% |
| Skip unchanged controls and zero ramps, specialize moving FM | 118.20× | 9.4% |
| Accumulate track sends, meters and dry mix in blocks | 121.86× | 3.1% |
| Final shared mixer, stricter cache eligibility and release bound | 120.77× | −0.9% |

- **Event timing.** Spans are at most 64 frames. They end before a
  sequencer tick, generator deadline, physics step, control change or
  note-take boundary. Voice and track summation order is unchanged.
  Tape still stops on the exact frame. The last dry frame remains
  available for stems and track removal.
- **Wave reuse.** Each engine owns 24 fixed slots for up to 20,480
  samples each. Sine, FM and Wavetable notes with steady controls share
  only when type, phase increment, relevant oscillator settings and
  filter coefficients match. A miss computes the requested samples.
  The cache stores the signal before ADSR, velocity, volume and stereo
  gains. Each eighth frame stores phase and filter state. Partial spans
  compute the remainder so a bend, live edit, eviction or longer note
  resumes exactly. Butterfly modulation stays live. The tradeoff is
  **2,951,152 additional bytes per engine** on x86-64, from 2,753,664 to
  5,704,816 bytes. Export allocates a separate engine. There is no
  allocation, lock, file access or worker barrier in the render path.
- **Silence.** Stop already cleared the bus and voices immediately.
  Audition, MIDI, track fades and score release can still sound with
  transport off. Delay and room wait for a full buffer of zero writes
  with drained feedback and damping. Empty buffers can then stand still.
  Once quiet, the engine zeroes the output. Command handling, monitoring,
  recording, snapshots and timing stay available. Full-rate snapshots
  preserve trail samples and meter decay.

A [separate callback harness](../../build/callback.log) invoked the
actual SDL callback directly with a consumer draining the queues.
Median time per 256 frames over three 20-second runs fell from
101.436 to 45.104 µs playing and **14.616 to 0.592 µs stopped**.
This includes peak scanning and publishing. The engine-only silent
benchmark below is very short and sensitive to timer noise.

## Budget

[tests/budget.c](../../tests/budget.c) used an Intel Core Ultra 9 285HX,
native GCC 15.2 and affinity to CPUs 2 and 4. Results are per-case
medians of three alternating before/after runs. Each song rendered
960,000 frames in 3,750 calls. The legacy “demo” line means Prism Drift.
The recording cases wrote every frame with zero drops. Trigger and
full-block counts matched.

| Workload | Before seconds | After seconds | Before × | After × | Full blocks | Notes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| owner 4 tools | 0.3738 | 0.166033 | 53.50 | 120.46 | — | 1,326 |
| stopped | 0.0550 | 0.000046 | 363.75 | 439,059 | — | 0 |
| demo | 0.1588 | 0.1528 | 125.96 | 130.90 | 0 | 486 |
| worst | 0.3725 | 0.3267 | 53.70 | 61.23 | 3,638 | 2,602 |
| worst + REC + monitor | 0.3758 | 0.3301 | 53.23 | 60.58 | 3,638 | 2,602 |
| 8-track worst + REC + monitor | 0.5036 | 0.4435 | 39.71 | 45.10 | 3,650 | 5,263 |
| 3-track worst + REC + monitor | 0.2914 | 0.2553 | 68.63 | 78.33 | 3,638 | 2,024 |
| 32 Granular + 8-track worst + REC + monitor | 0.6448 | 0.6544 | 31.02 | 30.56 | 3,650 | 5,263 |
| New sources + 32 Granular + REC + monitor | 0.6518 | 0.6565 | 30.69 | 30.47 | 3,747 | 20,090 |
| Motion + 32 Granular + REC + monitor | 0.6614 | 0.6728 | 30.24 | 29.72 | 3,735 | 7,067 |

The incremental cost test subtracts the playing, empty eight-track
mixer. It retriggers the same 32 notes every 64 ms for four seconds,
which favors waveform reuse. Continuously moving FM and new pitches
will cost more. Granular rose 3.6% per voice and its three stress
workloads lost 0.7–1.7% throughput.

| Type | Before ns/voice/sample | After ns/voice/sample |
| --- | ---: | ---: |
| Sine | 8.24 | 1.03 |
| Pulse | 5.63 | 4.73 |
| Saw | 5.12 | 4.44 |
| Triangle | 5.09 | 4.47 |
| Noise | 5.49 | 4.69 |
| FM | 14.34 | 1.42 |
| Sample | 8.24 | 7.38 |
| Pluck | 9.46 | 8.23 |
| Drum | 17.20 | 14.83 |
| Wavetable | 7.73 | 1.05 |
| Supersaw | 14.22 | 13.05 |
| Organ | 13.46 | 11.82 |
| Mallet | 8.81 | 7.64 |
| Granular | 18.69 | 19.37 |

## Audio and regression tests

[make test](../../build/test.log), [make sanitize](../../build/sanitize.log)
(ASan and UBSan) and [make ui-test](../../build/ui.log) passed. Existing
phrase, Prism Drift and startup hashes remain `c29d9a0b`, `d8ff59a9`
and `63078316`. No existing golden changed. The new tests compare
cached and uncached synthesis across edits, eviction, release and MIDI
bend. They check stopped previews with delay and room, eventual silence,
MIDI wake, and 20 seconds of the owner file in blocks of 256 versus
107 + 149 frames.

[Whole-song PCM16 WAVs](../../build/compare.log) from the original and
final desktop builds on the host passed `cmp`. SHA-256 covers the entire
file, including its header.

| Song | Frames | SHA-256 before and after |
| --- | ---: | --- |
| Prism Drift | 822,857 | `d6cfeaf0dcac4104b8695a8aa7e015f46358aba05f500f2ffed542acb0e7e401` |
| Demo | 102,857 | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` |
| Sounds | 869,434 | `64eb17c3309b3baf5cda21ac7b4b8fad4f6dd1702512bdf6a9f399d908d1c2fa` |
| Tools | 1,440,000 | `d2907ccab65c684321247700754ce85840733257acd73ba267c7cf140639eaf6` |
| Motion | 1,440,000 | `f12aee695133755ed375f171b1de8dc38dd0f061b490d741131e5d510c6212dc` |
| Owner | 102,857 | `71c77e6d0d134dc68019aa137af75ac2e6053545af877f936e886958ea9cbbee` |

I also compared 30 seconds of stereo float32 per song in 256-frame
blocks on the host and [inside Bullseye](../../build/dockercompare.log).
Maximum absolute error before vs after was **zero** for every pair.
The original engine already gives different results across the two
libm environments. The owner's 20-second quantized PCM hash is
`8f244947` on the host and `f3e693f8` in Bullseye. I reproduced the
difference with the same old desktop executable in both environments.
The new test recognizes those two measured baselines. Other math
libraries and ARM PCM identity are unverified.

## PLAY drawing

[Before](../../build/base/draw.log) and [after](../../build/ui.log)
measurements use the 1024 × 768 SDL software renderer, dummy drivers
and the [drawing test](../../tests/draw_calls.c). Counts exclude state
changes and present. CPU time covers only `ui_draw`, including present,
over 257 draws after filling 1,024 trail samples. The baseline uses
the median of three runs. The after column is the final UI test.
These runs precede the first ten-second P95 reading.

| PLAY | Stopped calls | Playing calls | Peak calls | CPU µs/frame |
| --- | ---: | ---: | ---: | ---: |
| Owner T1–T4 | 446 → 193 | 524 → 275 | 524 → 275 | 955.3 → 711.2 |
| Owner as saved | 661 → 301 | 754 → 400 | 766 → 413 | 1,403.1 → 1,067.5 |
| Tools | 453 → 192 | 532 → 275 | 533 → 275 | 905.5 → 661.3 |
| Motion | 445 → 158 | 473 → 191 | 475 → 193 | 1,100.2 → 828.4 |

Batching the 16 meter bars by color alone cut four-tile playing
calls to 468 with essentially flat software CPU. Using the existing
batched glyph rectangles on software SDL brought the total to 275.
Accelerated rendering keeps its tinted texture atlas. Font, colors,
positions, trail density and refresh limits stay intact. Software
screenshots differ at glyph edges because integer rectangles make
three-times glyph pixels uniformly three pixels wide. The old SDL
scaler sometimes used two or four. [Meter example](../../build/eight.png)
uses a simulated 3.2 ms P95. GPU cost and device UI CPU are unmeasured.

## Callback telemetry

The callback publishes elapsed performance-counter ticks and a
deadline flag to a fixed 4,096-entry single-producer ring. The UI
computes nearest-rank percentiles and flushes stdout every ten seconds
and on exit for a partial window. A blocked UI can extend the window.
If the ring fills, `skipped` counts lost timing entries. The lifetime
deadline counter still sees every callback. A local synthetic check
covered both ranks, small sample counts and index wrap. The meter
shows the latest P95 in milliseconds below the smoothed CPU value.

```text
callback window=10006ms n=1919 p50=0.072ms p95=0.106ms max=0.300ms overruns=0 skipped=0
callback window=10004ms n=1918 p50=0.071ms p95=0.087ms max=0.176ms overruns=0 skipped=0
callback window=10010ms n=1912 p50=0.072ms p95=0.083ms max=0.183ms overruns=0 skipped=0
```

The [30-second run](../../build/live.log) used the saved owner file
as `songs/demo.tfly` in an isolated copy of the desktop build,
`--demo 30`, SDL dummy audio/video and a local MIDI glob. It rendered
1,471,744 frames with peak 0.9595 and zero callback overruns. Maximum
render time was 0.300 ms against 5.333 ms. Dummy-driver pacing differs
from a physical audio clock. These counters measure render deadlines.

## Builds and device handoff

Both builds and the benchmark compiled with zero warnings.
[ELF inspection](../../build/elf.log) shows the apps still require only
SDL2, libm and libc directly. The benchmark uses libm, libpthread and
libc. No added shared libraries. ARM retains `-mcpu=cortex-a53`.

| Build | Architecture | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 | 358,416 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 398,184 | 2.29 |
| [make budget-aarch64](../../build/arm-budget.log) | AArch64 | 167,112 | 2.29 |

1. Extract the [benchmark ZIP](../../build/TF-M12-benchmark.zip) in
   writable storage. From its `TF-M12-benchmark` directory run
   `./budget-aarch64`. It includes both fixtures, both samples and
   `build/record-fixture/`. The [standalone executable](../../build/budget-aarch64)
   expects that same layout. I tested the directory with the native
   benchmark and checked both ZIPs for integrity.
2. At the same 1.416 GHz floor and core count, compare warmed five-second
   thread deltas for SDLAudio and UI on PLAY, first as saved, then with
   T5–T8 disabled. Record the mask. Target ≤25% of one core for the
   saved song, UI ≤16%, and near-zero audio after Stop.
3. Collect multiple ten-second log windows through cold start, sustained
   play, Stop, MIDI or preview wake, effects and REC. Check P95, max,
   overruns, skipped entries, REC drops, temperature and free memory.
   Include a long-note and Granular stress run to check the tradeoffs.

I did not access the handheld, real sound devices, or external storage.
No ARM binary was executed. The app's setup code, launcher, mappings,
shipped songs and `proto/` are unchanged. All binaries, measurements
and supporting harnesses are local to the ignored `build/` directory.

Changes remain uncommitted. Git could not create the worktree's
`index.lock` on the read-only Git metadata filesystem. The report
and the owner fixture are untracked alongside the modified sources.
