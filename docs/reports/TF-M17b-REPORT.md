<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M17b · LOOP

LOOP plays a recording continuously on its own transport, with a waveform
and playhead. Existing sources retain IDs 0–10. **All six existing songs
matched the original desktop WAVs byte for byte.** Eight simultaneous
stereo STRETCH tracks with sends measured **126.87 ns per output frame**
on desktop. Brick timing and listening remain unverified.

[Controls and file format](../../README.md#play-a-recording-with-loop) ·
[Engine tests](../../tests/loop.c) · [Desktop comparison](../../build/compare.log)

## Try it

1. On PLAY, press **X** and choose **LOOP** at bottom right in Write.
   With no playable Sample or Granular patch, **A** opens the existing
   library. Pick with up/down, **X** to listen, **A** to assign and
   **B / Menu** to cancel. Cancel leaves the song unchanged. Remove Track
   is now in the header, down from LOOP or up from Tumbler.
2. **Start** begins at the top of the clip. **Y** opens SOUND. Use
   up/down for rows, left/right for values and **X** to change the sample.
   **A** on Length picks Auto, half a bar, 1, 2, 4, 8 or 16 bars.
   **A** on Start picks the beginning or a saved slice boundary.
3. Advanced Source has the same controls. Hold **A** with left/right
   for fine edits or up/down for coarse changes. **B** resets a field.
   Set Root Note on Patch or Simple SOUND. **Y** on Source shows LOOP help.

For a desktop comparison I rendered one bar of the shipped 112 BPM Demo
into a private [sample slot](../../build/loop-example/samples/02.wav),
then played four one-bar passes at 137 BPM. Each WAV and its dry T1 stem
has 336,350 stereo frames. The song and WAV files are local to the ignored
`build/loop-example/` folder. Factory songs and samples are unchanged.

| Fit | Four-bar master | Dry stem | Editable song |
| --- | --- | --- | --- |
| Trim | [Listen](../../build/loop-example/trim.wav) | [T1](../../build/loop-example/trim-T1.wav) | [Song](../../build/loop-example/trim.tfly) |
| Stretch | [Listen](../../build/loop-example/stretch.wav) | [T1](../../build/loop-example/stretch-T1.wav) | [Song](../../build/loop-example/stretch.tfly) |
| Repitch | [Listen](../../build/loop-example/repitch.wav) | [T1](../../build/loop-example/repitch-T1.wav) | [Song](../../build/loop-example/repitch.tfly) |

## Playback design and decisions

- One fixed player per track keeps the clip out of both the 32-voice
  allocator and the live input pool. Each player costs 17,080 bytes on
  x86-64, including a stereo history buffer and the existing voice
  structure for filter and gain ramps. Eight cost 136,640 bytes per
  engine. The render path allocates no heap memory and takes no locks.
  It reads the current bank slot on every span and retains no PCM pointer.
- The shared 4/4 `bar_units()` function supplies LOOP and the chord clock.
  Deadlines use the engine's integer tempo clock with residual carry.
  They survive row wraps and callback splits. Auto rounds the selected
  region to the nearest whole bar, minimum one, and recalculates at each
  pass. Stretch and Repitch keep phase through tempo changes. Trim plays
  through at natural speed and realigns on the next bar.
- Every Loop repeats at Length. Every N also forces a restart every
  1–64 bars, so it can cut a longer cycle. Once plays one scheduled pass
  and then falls silent. Free repeats the region at native speed without
  grid resets, pitch following or fit processing. Enabling normally
  waits until the next bar. In Phase joins immediately, except for Once.
  Start/End use thousandths of the file or an exact start marker. End
  is exclusive. Missing WAVs are silent.
- Chance hashes the song seed, track and pass index. Skip admits every
  first, second, third or fourth pass starting at pass zero. A silent
  pass advances time. Follow Key defaults off. Song and Chord move the
  patch root to the nearest matching pitch class, with ties down.
  Chord falls back to Song. Stretch changes the pitch inside grains.
  Trim and Repitch multiply the read speed. Faster Repitch can wrap
  before the grid restart and slower playback can be cut short.
- Stretch uses waveform-similarity overlap-add. Grains advance at
  source rate adjusted for pitch. Their target positions follow the
  beat. A bounded two-stage search within 6 ms compares 16 samples of
  the outgoing 8 ms overlap and uses one offset for both channels.
  Hops vary from 1,104 to 1,195 frames across tracks to spread searches.
  Large ratios, very short clips, percussion and dense polyphony can
  blur, repeat attacks or sound grainy. Linear resampling can alias.
- A 1–10 ms blend (4 ms default) reflects the outgoing tail into the
  new head without shortening the loop. Cuts into silence ramp down.
  The one-frame TRIM padding regression reproduced a step above 0.005
  before the fix. The test now passes. A short blend can still soften
  an attack. Listening is needed on real recordings.
- The clip bypasses note envelopes, patch loop points, harmony voices
  and roles. It uses track volume, patch gain/pan, the shared filter
  with modulation, and the normal dry track path before mute/solo,
  sends and performance effects. Jam REC and export use the same mix.
  Whole Song keeps the order duration. Bars can cover longer clips.
  Generator note takes exclude LOOP. Randomise preserves its recording.

## Format and compatibility

No version bump. Saves use v7, or v8 when a slice map is present.
The ordinary instrument and slot reference remain in place, including
sample reservation. A LOOP track writes Tracker in the legacy `source`
record, then a validated `#tf-loop` comment with track, active flag,
Length, Fit, Start, End, Restart, N, Chance, Skip, Follow Key, Crossfade
and Join. Inactive edits persist with flag zero. Neutral non-LOOP tracks
write no tag. Previous readers play any linked Tracker phrases and
discard the extension if they save again.

I built the baseline from `8f07dbd` before editing. Using the same sample
bank and `--whole` on both desktop builds, `cmp` passed on Demo, Motion,
Sounds, Tools, Prism Drift, owner-4tools and six generated BRICKSYNTH
v1–v6 fixtures. [Demo](../../build/compat/demo.wav) retained 102,857 frames
and SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
The baseline loaded a [v8 LOOP example](../../build/example.tfly) and
produced the same WAV as the current build with the extension removed.
The current build with LOOP enabled produced different PCM.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed. Phrase, Prism Drift, startup and owner hashes stayed `c29d9a0b`, `d8ff59a9`, `63078316`, `8f244947`. |
| [make sanitize](../../build/sanitize.log) | Passed with ASan and UBSan, including the new engine tests and budget workloads. |
| [make ui-test](../../build/ui.log) | Passed with dummy SDL, virtual gamepad and local MIDI FIFO. The picker traversal now covers 12 sources and Remove Track. Peak 88 submissions against the existing 158 limit. |
| Transport | All three fits checked at every boundary over 64 bars starting at 97, 137 and 233 BPM, each changing to 173 mid-pass. Auto rounding, all fixed lengths, Trim realignment, Once, Every N, Free, chance, skip and both activation choices passed. |
| Audio | 44.1 kHz stereo rendered identically in 32-frame blocks and a single large call. Covered high-rate wraps, slice bounds, missing files, shared patches, live controls, sends, performance FX and 512 blocks at the 32-note ceiling. A LOOP-only jam matched all 256 stereo frames after PCM16 conversion, with zero drops. |
| Seam | A discontinuous ramp across a restart stayed below 0.015 peak sample step for all fits. Trim measured 0.010154, 0.002545, 0.001458 and 0.001023 at 1, 4, 7 and 10 ms. These bounds apply to that test signal. |

The final optimized suite ran from `build/optimized/` with links to the
worktree Makefile, sources, tests and app, keeping its outputs separate
from the sanitizer run. An additional Docker UI smoke run with ASan
and UBSan [failed at startup](../../build/ui-sanitize.log) with repeated
DEADLYSIGNAL and no stack trace. The same executable passed at
[32 MiB](../../build/ui-sanitize-retry.log) and again at the
[default 8 MiB](../../build/ui-sanitize-default.log) stack. I could not
reproduce or identify the initial failure.

Pitch checks scanned 1 Hz bins from 100–1,000 Hz on exported 48,000-frame
dry stems and checked the master peak. Input was 440 Hz. The resampling
test also checked the fractional cursor against the exact ratio.

| Fit and follow | Source frames | Expected Hz | Measured Hz |
| --- | ---: | ---: | ---: |
| Trim | 48,000 | 440 | 440 |
| Stretch | 72,000 | 440 | 440 |
| Stretch | 24,000 | 440 | 440 |
| Stretch, Song +4 | 72,000 | 554.365 | 555 |
| Stretch, Chord +3 | 72,000 | 523.251 | 523 |
| Repitch, Song +4 | 48,000 | 554.365 | 554 |
| Repitch | 72,000 | 660 | 660 |

Both release builds completed with zero warnings. [ELF inspection](../../build/elf.log)
found only SDL2, libm and libc as direct dependencies. The
[AArch64 benchmark](../../build/budget-aarch64) also cross-compiled
with [make budget-aarch64](../../build/cross-budget.log).

| Command | Target | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 491,712 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 530,352 | 2.29 |

## Desktop CPU

[tests/budget.c](../../tests/budget.c) ran with native GCC 15.2 on an
Intel Core Ultra 9 285HX, affinity to CPUs 2 and 4, project release flags,
256-frame buffers and 20 seconds of audio per workload. The table shows
[medians of three alternating runs](../../build/medians.log), in multiples
of real time. Higher is faster. Other verification jobs ran concurrently.
All benchmark REC cases reported zero drops. Preview now visits one more
source. The eight-track REC case changed by −0.16%, within run variation.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner, eight enabled | 121.71 | 121.59 |
| Stopped | 441,034 | 441,452 |
| Owner + REC | 123.30 | 123.14 |
| Owner + REC + source preview | 112.45 | 113.23 |
| Prism Drift | 131.06 | 130.57 |
| Worst | 60.41 | 60.41 |
| Worst + REC + monitor | 59.86 | 59.37 |
| Eight tracks + REC + monitor | 44.24 | 44.17 |
| Three tracks + REC + monitor | 77.74 | 77.54 |
| Granular 32 + eight tracks + REC + monitor | 30.37 | 30.23 |
| New sources + Granular 32 + REC + monitor | 30.05 | 29.94 |
| Motion + Granular 32 + REC + monitor | 29.53 | 29.44 |
| Eight stereo LOOP tracks, Stretch + sends | — | 164.21 |

The new workload alternates one- and two-bar targets at 137 BPM on a
three-second stereo input. The [median run](../../build/after-3.log)
used 0.121797 seconds for 960,000 output frames. Including the mixer and
sends, that is 126.87 ns per stereo frame or 15.86 ns per track per frame.
This is a desktop throughput measurement. It cannot establish Brick
callback peaks or missed deadlines.

## Screenshots

- [Picker](../../build/loop-picker.png) · [Sample library](../../build/loop-library.png) · [PLAY](../../build/loop-play.png)
- [SOUND](../../build/loop-sound.png) · [Lower settings](../../build/loop-timing.png) · [Length](../../build/loop-length.png) · [Slice start](../../build/loop-slices.png)
- [Advanced Source](../../build/loop-source.png) · [Help](../../build/loop-help.png)

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `src/engine/loop.c` | Appended ID, parameters, player and scene state, clock, region, pitch, stretching, variation and seams. |
| `src/engine/engine.c`, `generators.c`, `tools.c`, `harmony.c` | Activation, source preview and acceptance, shared DSP and bar units, isolation from note generators and roles. |
| `src/engine/song.c` | Defaults, bounds, tagged records and old-reader fallback. |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Picker navigation, assignment, shared instrument handling, track controls and Randomise. |
| `src/ui/library.c`, `draw.c` | Cached thumbnails for loaded songs, waveform and playhead, overlays, hints and help. |
| `Makefile`, `tests/loop.c`, `tests/test.c`, `tests/sources.c`, `tests/budget.c` | Dedicated suite, source preview coverage, note-only sweeps and stereo stress workload. |
| `tests/ui.c`, `tests/draw_calls.c`, `tests/screens.py` | Gamepad tests, jam PCM, grid traversal and PNG capture. |
| `README.md`, this report | Controls, behavior, compatibility and evidence. |

## Handheld checks still open

1. On an FP-60X take, vocals and drums, how do attacks, sustain and seams
   sound at 1–10 ms, especially during tempo changes and chord shifts?
2. With eight stereo loops plus REC, what are callback P95, maximum,
   missed deadlines, UI load, memory and drops? Compare with the owner
   song and check rapid switching and re-enabling.
3. Are the playhead, Auto result, sample list and Remove Track navigation
   clear on the Brick?

No device, real audio I/O, external storage or main checkout was used.
ARM execution, cross-architecture PCM and listening were not verified.
Work remains uncommitted in `tf-loop`.
