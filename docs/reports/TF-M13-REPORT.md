<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M13 · Source picker with live preview

Implemented on `tf-m13` from `bd0c82f`. **X on PLAY opens the source grid.**
The seven other stereo stems matched untouched playback sample for sample
while browsing. All six legacy WAV comparisons passed. The picker averaged
**281.4 µs per frame** during playback on the workstation. A 30-second
eight-track desktop run with live browsing and jam REC had **zero deadline
misses and zero drops**. Handheld performance and listening remain unverified.

## Controls

| Where | Action |
| --- | --- |
| Simple PLAY | X opens the selected track’s source grid. Held performance effects release. Mute and solo stay in effect. |
| ADD TRACK | A enables the lowest free track and opens the picker. Cancel keeps the track enabled with its starting source. |
| Advanced SOURCE | Tap A on the first row. The tap resolves on release so A + left/right can still cycle types and A + up/down can make coarse changes. Plain left/right still selects a track. Tracker is called Phrases in the editor. |
| Picker | The D-pad wraps by row and column. NOW marks the committed source. A picks. B or Menu cancels. L/R stay on the picker. Start plays or stops explicitly. |
| Preview | Y toggles PREVIEW ON/OFF immediately. The default is on. Stopped transport stays silent while the highlighted tile animates. |
| Remove Track | A opens the existing confirmation. A confirms, B or Menu returns to the picker. The tile disappears for the last enabled track or an off column. Take and sample destination guards still apply. |
| Jam REC | The red elapsed time and REC hint stay visible while browsing. The WAV contains the monitored master, including auditions even when cancelled. |

The grid reads across each row. Small colored labels identify Write, Chaos,
Physics, Rhythm and Texture. The description changes with the highlight.
An empty Tracker can be silent. A muted, solo-excluded or disabled track
also stays silent. Highlighting Remove returns to the original sound.

## State, audio and persistence

- Navigation sends a short command through the existing bounded queue.
  The editor song, autosave and the main sequencer retain the original
  selection until A. Turning preview off restores the original sound.
  Subsequent moves with preview off send no audio changes.
- A preallocated scratch engine runs one enabled track. It uses the track's
  saved settings, generator patch, key and scale. Tracker uses its linked
  notes, per-step instruments and Phrase Lock. The candidate follows the
  main row, chain, step, tick and sample clock. Its own orbital events split
  only its own rendering. Its Tracker tempo commands cannot retime the song.
- The original generator and voices keep advancing for exact cancellation,
  outgoing modulation, tempo commands and global voice allocation. The
  candidate reads external modulation and LFOs, and has private voices and
  a private wave cache. Its sequenced audio replaces that track's contribution
  before live input, mute, sends, master FX and jam capture. No second bus
  is mixed. The callback adds no allocations, locks or file operations.
- A **256-frame fade** (5.33 ms at 48 kHz) interpolates from the previous
  audible stereo stem value into the incoming signal before sends. Rapid
  moves begin at the last blended value. Cancel resumes the original
  simulation without restarting. Shared delay and room tails can linger.
  During ordinary song playback, A transfers a running preview's simulation,
  modulation and ringing notes into the normal 32-voice budget. Dense
  arrangements can steal voices again at commit. Phrase loop and pending
  track activation retain their own transport rules.
- On x86-64 the scratch engine adds **5,704,928 bytes** to the queue.
  The main engine grew by 112 bytes from M12. The picker uses one 1024 × 768
  opaque texture (about 3 MiB at 32 bits per pixel). This is a memory and
  temporary audio CPU tradeoff for isolation during browsing.
- `settings.cfg` stores `preview 0` or `preview 1`. The existing v7 song
  records already persist inactive parameters, Life cells, Rain stones
  and all four rings per track. Only the type field changes on selection.
  Instrument assignment is track-wide. No song format or shipped song changed.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed, including ASan and UBSan. PCM goldens remain `c29d9a0b`, `d8ff59a9` and `63078316`. The 20-second owner hash is `8f244947` on this host. |
| Stem isolation | At 137 BPM, 25,876 of 30,000 stereo frames changed on T1. T2–T8 stayed bit-identical through Tracker, Orrery and Rings with cross-track pitch modulation, a preview tempo command and saturated polyphony. The master matched again after cancellation and the fade. |
| Sound and transition | A customized Rings audition on a silent Tracker matched independent playback after the fade, including across acceptance. The test checks the scale degree and instrument. The sustained pulse test measured **0.000984** maximum adjacent change against a **0.005** bound, including reversal halfway through a fade. |
| [make ui-test](../../build/ui.log) and [sanitized UI](../../build/ui-asan.log) | Virtual pad, dummy SDL and local MIDI FIFO. Covered entry, wrapping, FX release, blocked shoulders, pick, B/Menu restoration, stored settings, add, remove, last-track skipping, Advanced shortcut, silent stopped browsing and preview-off PCM identity. A pixel comparison localized animation to the selected tile. The recorded jam matched all 53,760 frames of expected stereo PCM16. |
| [Whole-song comparison](../../build/compare.log) | Baseline and final desktop binaries rendered the four shipped songs, Prism Drift and the saved owner fixture at 48 kHz PCM16. Both `cmp` and SHA-256 matched for each complete WAV, including its header. |

## Drawing cost

The [counter](../../tests/draw_calls.c) uses the 1024 × 768 SDL software
renderer with dummy drivers. It counts drawing submissions excluding state
changes and present. CPU time includes present inside `ui_draw`. The picker
test visits all 12 tiles for 257 draws each, per transport state, on the
owner's eight-track song. The slowest of the 12 per-tile means was 317.8 µs
playing and 319.6 µs stopped. Before audio opens, the one-time illustration
cache took 223 calls and 4.028 ms. The first picker frame took 46 calls and
591 µs. Software timing varies between runs.

| Screen | Peak calls | Mean CPU µs/frame |
| --- | ---: | ---: |
| Picker playing | 88 | 281.4 |
| Picker stopped | 88 | 281.7 |
| PLAY owner, eight tracks, same run | 343 | 1,078.0 |
| PLAY owner, four tracks, same run | 247 | 738.6 |
| M12 PLAY owner, eight tracks | 413 | 1,067.5 |
| M12 PLAY owner, four tracks | 275 | 711.2 |
| M12 PLAY Motion | 193 | 828.4 |
| M12 PLAY Tools | 275 | 661.3 |

## Audio cost

[Five alternating measurements](../../build/owner.log) used the owner function
from each revision's `tests/budget.c`, host GCC with the release math flags,
affinity to CPUs 2 and 4, 20 seconds per song and 256-frame blocks. The
legacy “4 tools” label still loads the saved mask of 255, all eight tracks.
Ordinary playback measured **120.28× before and 121.03× after** at the median.
Smoothing skips a track only when both the modulation sum and its current
smoothed state are zero.

With the jam writer running, the final engine measured **122.48×** without
audition and **111.75×** switching T2 every 64 blocks through all source
IDs. That is about **9.6% more render time while browsing**. Both had zero
drops. The unpinned [full suite](../../build/test.log) ran alongside other
checks and gave lower absolute rates. Its eight-track Motion + Granular
stress case with monitoring and REC reached 29.87×.

The two desktop checks below used the saved owner file as the demo in
isolated directories, dummy SDL audio and video, a local MIDI glob and
`TUMBLEFLY_DEMO_REC=1`. Both recorded 1,474,304 frames at normal thread
priority. The picker check linked a [test input driver](../../build/live-picker/drive.c)
around `ui_update` to move the D-pad every 340 ms with the actual callback.
P50 and P95 are ranges across three ten-second windows. Timing noise
limits comparisons between individual runs.

| 30-second run | P50 ms | P95 ms | Max ms | Overruns / skipped / REC drops |
| --- | ---: | ---: | ---: | ---: |
| [PLAY](../../build/live.log) | 0.073–0.091 | 0.136–0.143 | 0.496 | 0 / 0 / 0 |
| [T2 picker](../../build/live-picker.log) | 0.077–0.085 | 0.107–0.141 | 0.321 | 0 / 0 / 0 |

## Builds and screenshots

Both Docker builds compiled without warnings. [ELF inspection](../../build/elf.log)
shows only SDL2, libm and libc as direct dependencies on each target.
The ARM build retains `-mcpu=cortex-a53` and stays below the glibc 2.31 ceiling.

| Build | Architecture | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 | 383,904 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 415,480 | 2.29 |

The screenshots use a software renderer at 1024 × 768. The controller test
drives audio directly, so CPU shows zero in these captures.

- [Simple picker during jam REC](../../build/picker.png)
- [Stopped with preview off](../../build/picker-off.png)
- [New T5 from ADD TRACK](../../build/picker-add.png)
- [Advanced with only one track enabled](../../build/picker-advanced.png)
- [Remove confirmation from the picker](../../build/picker-remove.png)

Build products, screenshots and measurement logs are local to the ignored
`build/` directory. Running `make ui-test` regenerates the screenshots.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Picker state, grouped navigation, modal input, add and remove, tap versus chord handling and preview commands. |
| `src/ui/record.c` | Load and save the preview toggle alongside mode and recording preferences. |
| `src/ui/draw.c`, `font.h` | Reuse PLAY drawings, cache static illustrations, animate one selection, batch dot spans and show descriptions, comma glyph, NOW, REC, hints and help. |
| `src/platform/app.c` | Prepare the texture once and keep stopped picker animation under the existing frame cap. Real-time priority code is unchanged. |
| `src/platform/queue.h` | Fixed scratch storage, browse command, candidate snapshots and source handoff on song sync. |
| `src/engine/engine.h`, `engine.c` | Isolate candidate scheduling and voices, follow the main clock, transfer state on commit and clean up on stop or removal. |
| `src/engine/generators.c`, `bus.c` | Read incoming modulation, skip smoothing already-zero routes with zero input and fade individual stereo stems before sends. |
| `tests/test.c`, `budget.c` | Stem, tempo, signal, voice budget, pitch, pattern, transition and render cost checks. |
| `tests/ui.c`, `screens.py`, `draw_calls.c` | Controller flows, inactive-tile pixel check, REC comparison, PNGs and per-frame measurements. |
| `README.md`, this report | User controls, persistence, tradeoffs, measurements and device checks. |

## Device questions

1. At the same frequency and core count as M12, does the eight-track owner
   song plus REC retain the roughly 23% audio and 16% UI readings on PLAY?
   Compare stationary and rapidly changing highlights, a muted destination
   and preview off. Check P50, P95, max, misses, skipped samples, REC drops,
   free memory and temperature over a sustained session.
2. Are transitions clean on headphones with low sustained notes, zero-attack
   patches, long samples, heavy sends and rapid A/B/Y changes? Check dense
   voice stealing on confirm, and listen back to the jam.
3. Are the group labels, Double Pendulum name, NOW badge, preview status and
   REC timer readable on the Brick? Check repeated directions, shoulder
   release and the A tap versus hold distinction on the physical controls.

No handheld, real sound device or external storage was accessed. ARM execution,
hardware GPU and audio timing, cross-architecture PCM identity and listening
tests remain unverified. The launcher, setup wizard, device mappings, shipped
songs and `proto/` are unchanged.

Changes remain uncommitted in this worktree. Git could not create
`index.lock` in the read-only worktree metadata directory during staging.
