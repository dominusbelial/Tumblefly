<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M40 · Predator-Prey and Markov Learner

2026-12-14 · Worktree and branch `tf-m40` · Base `da655ef`

**Menu → Load Song → Dialogue** plays both sources. From Demo press Left
six times, A twice and Start. The [load-only example](../../app/songs/dialogue.tfly)
runs for 12 bars at 112 BPM in C minor pentatonic. Save edits to slots 01–16.

[Master](../../build/tumblefly-dialogue.wav) ·
[T1 Oak Pluck](../../build/tumblefly-dialogue-T1.wav) ·
[T2 Sun Bell](../../build/tumblefly-dialogue-T2.wav)

T1 plays both populations, with prey moving the pan and predators opening
the filter. T2 follows chords, improvising from a 32-note motif. Novelty
feeds the room send and note density moves the pan. The stereo PCM16
export at 48 kHz has 1,234,286 frames. Absolute peaks are 9,922 on the
master and 7,371 and 6,033 on the two dry stems. [Measurements](../../build/audio-check.log),
screenshots and logs below refer to local, ignored build outputs.

## Controls

On PLAY press **X** for the source picker. Use **L/R** for pages, **Y**
for preview, **A** to choose and **B** to cancel. Page 3 keeps Predator-Prey
with Physics because coupled equations drive the notes. Markov Learner
joins Write because the player supplies its musical material. All 18
previous tiles keep their positions. Remove Track starts the second row
when available.

| Tool | Simple SOUND via Y | More in Advanced SOURCE | Steer |
| --- | --- | --- | --- |
| Predator-Prey | Birth Rate, Cycle, Prey Balance | Predation, Noise | Right/up adds prey, left/down adds predators |
| Markov Learner | Mode, Temperature, Density | Order, Learn Window, Pause | Any direction triggers Surprise for one local bar at maximum temperature |

- **Menu + X** on PLAY selects Steer. Centre to rearm. Either stick works.
  The right stick has priority unless it controls the arpeggiator. For
  buttons, press **Menu + R** or **Menu + L**, release Menu, then use the
  D-pad while holding the shoulder.
- On Advanced SOURCE use **A + left/right** for fine edits, **A + up/down**
  for coarse edits, **B** for reset and **Y** for help. **Menu + left/right**
  undoes or redoes. Randomise varies both tools and preserves learned
  material, window and mode.
- Try T2 in **Learn**. Press **X** in SOUND or SOURCE to clear the example.
  Use **Menu → Keys**, pads or MIDI to play a phrase, even while stopped.
  Learn monitors live playing without generating notes. Switch to **Play**
  and start transport for continuous improvisation. For **Learn+Play**,
  start transport and play a call. After 1–8 song beats without an attack,
  a one-local-bar answer starts on the next eligible local sixteenth.
  A new attack interrupts it. A held note counts once. The player can
  save the memory, use Play for offline export or capture a live exchange
  with Jam REC. Learn+Play waits for a live call on each new run.
- **Select + down** on SOURCE records steps. **Menu → Record Notes**
  takes generated notes. Set an active arpeggiator to Generator input.
  Existing phrase lane, note take and voice limits apply.

## Implementation

Both sources use the existing per-track seeded generator, 64-frame control
tick (750 Hz), local step scheduler, swing and track speed. They emit
ordinary gated notes through `generate_note`. That keeps patch and sample
selection, My Sounds, pack references, key/scale projection, chord and
harmony follow, arpeggiation, MIDI Out, mute, solo, recording and stems on
the shared path. Disabled tracks skip simulation and clear their signals.
All new render state and scratch space are bounded. There is no new heap
allocation, file I/O or lock in the callback.

### Predator-Prey

Classical RK4 advances `x' = x(a − by)`, `y' = y(x − 1)` for prey x and
predators y. Birth and predation each map from 1–100 via
`0.55 + 0.009 × setting`. Time is the elapsed local bars times
`2π / (Cycle × √a)`. Cycle sets the small-oscillation period to 4–32
local bars. Larger swings can lengthen it. Seeded starts favour prey.
A push adds 0.85 to the chosen population. Optional independent seeded
noise adds at most ±0.015 per population per local step. Both states stay
within 0.025–6.

Population z gives density `d = z / (1 + z)`. Each stream accumulates
`0.04 + 0.92 d²` per local sixteenth and plays at most once per step.
Density also raises its scale degree. The two streams split registers
on the track instrument, with prey high and predators low. A separate
destination track would split ownership of arpeggiation, takes, MIDI and
voice allocation. Square-root gains let Prey Balance isolate either
stream at the endpoints. The 96-point history holds about 1.2 nominal
cycles. Batched lines show both curves and their phase portrait, with
gold flashes for attacks.

### Markov Learner

The audio side stamps accepted live note-ons before pad remapping,
including key-relative pitch, velocity, track, scene and a tempo-based
gap. Timing uses block boundaries and continues while stopped. Count-in,
disabled tracks, Play mode and generated output do not train it. A
512-entry single-producer/single-consumer ring hands observations to the
editor. The editor updates the window, saves a history edit per batch and
publishes the song through the normal queue. Load and clear invalidate
stale deliveries. Overflow skips input and displays a warning.

The ordered window is sufficient to derive both orders. Each query scans
at most 256 entries, counting successors independently for pitch, onset
gap and velocity. An unseen pair backs off to the last symbol, then to
the observed distribution. Temperature interpolates from the most
frequent successor at 0 through empirical sampling at 50 to uniform
sampling over distinct observed symbols at 100. The first attack can
play immediately. A sampled gap schedules the next one. Density thins
attacks without stopping the chain. The last 16 observations or generated
steps appear as a roll with velocity shown by thickness. Gold bars rank
up to three predicted pitch offsets before scale and chord projection.
The picker can illustrate an empty learner without writing example notes.

## Persistence and compatibility

No version bump. Optional v7/v8 comment records follow the Models and
Forces convention. Their old field widths and source and signal IDs stay
fixed. Default inactive settings and empty memory need no records.

- `#tf-duet` stores scene (−1 for the base song), track, active type
  (18, 19 or 0 for inactive edits), five population controls, six learner
  controls and expected note count. Snapshots include the window.
- `#tf-memory` stores 1–32 decimal words per line with consecutive offsets.
  Each 16-bit word holds pitch minus root plus 127 in eight bits, the
  rounded gap in sixteenths minus one in four bits and the top four MIDI
  velocity bits. Gaps clamp to 1–16, so simultaneous attacks become
  sequential. The first gap defaults to one. The 16–256 note window
  uses up to 512 bytes of payload per track. Shrinking it drops oldest
  observations. Bad counts, offsets, symbols or control ranges reject
  the load without replacing the current song.
- `#tf-duet-mod` uses inputs 458–489. For zero-based track t, offsets
  0–3 from `458 + 4t` select prey, predators, novelty (one minus the
  learned pitch probability) and density (fraction of the last 16 local
  steps played). All range from zero to one. Unused signals are zero.
- The pre-change desktop executable loaded Dialogue and its arranged
  test variant. Both tracks fell back to empty Tracker patterns. Masters
  and stems were silent. Older readers lose the extensions on resave.
- Song size grew from 1,000,552 to 1,076,712 bytes on this host. History
  stores a plain image when changed chunks plus indices would take more
  space. The 100-edit limit is 108,752,736 bytes. A hundred tempo edits
  used 1,088,136 bytes including the current image.

## Changed files

| Files | Changes |
| --- | --- |
| `src/engine/duet.c`, `engine.h`, `tools.h` | Source IDs, controls, fixed state, integration, learning, predictions, note scheduling and signals |
| `src/engine/models.c`, `generators.c`, `engine.c` | Reset, live edits, dispatch, preview and disabled signal cleanup |
| `src/engine/song.c` | Defaults, ranges, extension boundaries, ordered memory validation and save/load |
| `src/platform/queue.h` | Live input timestamps, bounded handoff and call interruption |
| `src/ui/editor.c`, `simple.c`, `ui.h` | Load slot, picker, control rows, learning batches, clear, trim and Randomise |
| `src/ui/history.c` | Dense edit storage and size accounting |
| `src/ui/draw.c`, `duet_draw.h`, `small.h` | Batched art, previews, status, labels, hints and help on both layouts |
| `tools/dialogue.c`, `app/songs/dialogue.tfly` | Reproducible factory example |
| `Makefile`, `build.sh`, `tools/package.py` | UI fixture, release copies and archive inclusion |
| `tests/sources.c`, `sticks.c`, `budget.c` | Engine, format, recording, steering and eight-track stress coverage |
| `tests/ui.c`, `draw_calls.c`, `screens.py` | Controls, live input, undo, layout captures and drawing measurements |
| `README.md` | Playing guide, picker, stick table, learning, recording, example and file format |

## Tests and build evidence

- [make test](../../build/test.log), [make sanitize](../../build/sanitize.log)
  (ASan and UBSan) and [make ui-test](../../build/ui.log) exited 0.
  The first two reused per-file engine objects compiled with the respective
  target flags via Make's `ENGINE` variable. Sanitizers ran in a separate
  copy under `build/san`. The UI suite built from source in the desktop
  container using dummy SDL drivers and fake MIDI/audio endpoints.
- Existing PCM goldens stayed at `c29d9a0b`, `d8ff59a9`, `63078316`
  and owner `8f244947`. The pre-change and final desktop releases rendered
  all six prior factory songs, both repository fixtures and six generated
  non-silent one-note BRICKSYNTH files covering v1–6 with the same assets.
  Whole WAVs compared byte for byte, including headers, for **14 masters
  and 44 stems**. The startup demo master SHA-256 was
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  [Reference hashes](../../build/compare.log) · [Audio checks](../../build/audio-check.log)
- Dialogue's five-second master and both stems repeated identically.
  Changing the seed changed each. Tests covered scene recall, inactive
  settings, a full 256-note window, trimming, malformed records, all 22
  scales, chord follow, 320 generator/instrument pairs, Generator arpeggiation,
  MIDI packets, note takes with undo and captured phrase replay.
- At 300 BPM and 4× speed, both ten-minute runs stayed within the rate
  limits with finite PCM, bounded states and active and inactive signals
  in range. Six-second renders matched event frames and PCM using blocks
  of 1 and 509 frames.

| Source | Six-second attacks | Notes in 32 recorded steps | Ten-minute attacks | Maximum per local sixteenth |
| --- | ---: | ---: | ---: | ---: |
| Predator-Prey | 39 | 24 | 35,236 | 2 |
| Markov Learner | 55 | 32 | 48,000 | 1 |

The unperturbed unit-rate chase preserved `x + y − log(xy)` within
1e−9 over eight seconds. Doubling tempo reached the same state in half
the time within 1e−8. Tests also checked register split, balance endpoints,
noise, both Markov orders, predictions, gaps, velocity, transposition,
density endpoints, modes, Surprise duration and rearming. Steering either
stick changed 563 of 600 dry blocks for Predator-Prey and 552 for Markov.

Controller tests loaded Dialogue, navigated the picker, previewed and
cancelled, edited every new row, undid changes and checked modulation
and Randomise. They exercised stopped Keys, injected MIDI timing and
velocity, Play input isolation, clear and undo, the first eligible reply
step after the pause, interruption and no feedback from generated notes.
Dense undo and redo passed at the history ceiling.

- [./build.sh](../../build/arm.log) and [./build.sh desktop](../../build/desktop.log)
  completed with zero compiler warnings. The Cortex-A53 AArch64 executable
  is 1,028,880 bytes and x86-64 is 1,096,472 bytes. [ELF checks](../../build/elf.log)
  found a maximum GLIBC_2.29 and only SDL2, libm and libc as direct
  dependencies on both. [make budget-aarch64](../../build/arm-budget.log)
  also passed.
- Regenerating Dialogue matched the shipped file byte for byte.
  [Packaging and upgrade tests](../../build/packages.log) passed for all
  three archives with `python3 tools/package.py` and `python3 tests/packages.py`.

## Desktop budget

Intel Core Ultra 9 285HX, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`,
CPU affinity 2,4. Values are median multiples of real time over three
20-second runs per build, higher is faster. The first after run overlapped
other verification work. [All samples and medians](../../build/medians.log) ·
[Before 1](../../build/before.log), [2](../../build/before2.log), [3](../../build/before3.log) ·
[After 1](../../build/after1.log), [2](../../build/after2.log), [3](../../build/after3.log)

| Workload | Base | TF-M40 |
| --- | ---: | ---: |
| Owner four tools | 118.95× | 118.61× |
| Budget demo | 135.84× | 135.62× |
| Eight-track worst + REC + monitor | 45.77× | 45.94× |
| Same with eight live layers | 44.83× | 44.93× |
| Eight tracks, 32 Granular voices + REC + monitor | 28.98× | 29.18× |
| Full FX + Motion + 32 Granular + REC + monitor | 27.14× | 27.39× |
| Eight arpeggiators + Ladder + full FX + Motion + 32 Voice + REC + monitor | 29.74× | 29.83× |
| Full FX + Models + 32 Granular + REC + monitor | 27.86× | 27.80× |
| Full FX + Forces + 32 Granular + REC + monitor | 27.64× | 27.64× |
| Full FX + Dialogue + 32 Granular + REC + monitor | — | **28.11×** |
| Owner arrangement FADE + FX + ramp | 54.74× | 54.67× |

The new 240 BPM stress case alternates four chases at maximum rates and
noise, four-bar cycles, and four order-2 learners with full 256-note
windows and one-step gaps. All eight tracks modulate pan. With sends,
performance FX, monitoring and recording, 3,704 of 3,750 blocks reached
32 active voices. Each run produced 1,938 attacks, 960,000 recorded
frames and zero drops. The median took 0.7115 s, averaging 0.190 ms per
256-frame block. The throughput test excludes waits for the WAV writer.
Paced owner REC at 2× with preview off and on also had zero drops.
These desktop averages cannot establish worst-case handheld deadlines.

[Software SDL draw measurements](../../build/ui.log) used 257 frames
per playing view or picker selection. The stopped NORMAL Dialogue view
submitted 78 calls. The picker figures cover all sources.

| View | Peak calls | Mean CPU time per draw |
| --- | ---: | ---: |
| NORMAL Dialogue playing | 81 | 420.8 µs |
| SMALL Dialogue playing | 71 | 203.5 µs |
| Source picker playing | 88 | 301.2 µs |
| Source picker stopped | 88 | 294.2 µs |

## Screenshots

`make ui-test` regenerates these PNGs. The PLAY row shows both tiles together.

| View | NORMAL · 1024 × 768 | SMALL · 640 × 480 |
| --- | --- | --- |
| PLAY | [Dialogue](../../build/dialogue-play.png) | [Dialogue](../../build/small-dialogue-play.png) |
| Source picker 3/3 | [Physics / Write](../../build/dialogue-picker.png) | [Physics / Write](../../build/small-dialogue-picker.png) |
| Predator-Prey SOURCE | [Curves and phase](../../build/predator.png) | [Curves and phase](../../build/small-predator.png) |
| Markov SOURCE | [Roll and predictions](../../build/markov.png) | [Roll and predictions](../../build/small-markov.png) |
| Predator-Prey SOUND | [Controls](../../build/sound-predator.png) | [Controls](../../build/small-sound-predator.png) |
| Markov SOUND | [Controls](../../build/sound-markov.png) | [Controls](../../build/small-sound-markov.png) |
| MODS | [Routing](../../build/dialogue-mods.png) | [Routing](../../build/small-dialogue-mods.png) |
| Help | [Dialogue](../../build/dialogue-help.png) | [Dialogue](../../build/small-dialogue-help.png) |

## Device checks still open

No handheld, physical controller, FP-60X, real audio device or storage
media was used. The ARM binaries were cross-built only. ARM PCM equality,
optional pack audio with actual pack assets, subjective sound and latency
remain unverified. Legacy coverage is limited to the files listed above.

1. On Brick Pro, how do the new eight-track case and the existing heavy
   REC case compare with the prior ~33% audio core use, 2.55 ms callback
   maximum, zero overruns and 7–16% UI use? Include live learning bursts
   while recording, since the throughput case plays a prefilled window.
2. Does a held pedal, a fast FP-60X chord or a pickup just after a beat
   produce a musically useful pause and reply? Check the one-step minimum
   gap, 16 velocity bins, interruption and actual MIDI Out.
3. Are the phase trail, prediction ranks and flashes legible on the
   handheld? Check stick rearming, D-pad steering, the register split on
   speakers and headphones, and the optional pack with a saved learner.
