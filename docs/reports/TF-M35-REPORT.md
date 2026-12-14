<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M35 · Ratchets and step conditions

2026-12-14 · `tf-m35` · baseline `9281029` (TF-M34)

A single Tracker phrase can play a rising X3 hat, a crash once every
four visits and a snare roll on demand. Hold **Menu + A** for Fill.
All 12 comparison masters and 38 stems matched TF-M34 byte for byte.

## Playing and editing

- In Simple, select a Tracker on PLAY, press **Y** for SOUND and **X**
  for Steps. Linked Phrase cycles through the track's phrases in order
  of first use. An empty track prompts for a recording or a linked phrase.
- In Advanced, select a Phrase row and press **Select + A**. Both modes
  use **L/R** for the step and **up/down** for the field. Select Lane
  to switch voices. **Left/right** adjusts values. **A** opens or
  confirms the seven-choice Condition picker. On Probability, **A** adds
  ten percentage points. **X** resets a field. **Y** opens step help.
  **B** or **Menu** goes back. **Start** controls transport.
- **X2**, **X3** and **X4** show total hits. A gold underline marks any
  condition other than Always. **Menu + left/right** undoes or redoes
  the edit through the existing history, including during playback.
- Hold **Menu** first, then **A**. The header shows **FILL** and the
  hint bar shows how to release it. Either button up, Stop or input
  cancellation clears it. The combination consumes the usual A action
  and Menu hold-to-quit. Fill is a live control. WAV export assumes it
  is released. Use Jam REC to preserve a performance.

The [README walkthrough](../../README.md#ratchets-and-step-conditions)
uses a crash, hi-hat and snare. Local examples
include the [five-bar song](../../build/m35-example.tfly), [normal
export](../../build/m35-straight.wav) and [Fill on bar
four](../../build/m35-fill.wav). The song uses shipped drum samples
and a long noise hat for the crash. The Fill WAV uses simulated button
state in the engine. The UI test drives the actual button path separately.

## Timing, passes and MIDI

Each track counts visits to each 16-step phrase independently. Returning
through another link or wrapping the order advances the count. Muting
keeps the clock running. Start, starting a phrase loop and every scene
entry reset it, including repeats and cues back to the same letter.
A held scene continues counting. During a fade the outgoing part retains
its own state.

The sequencer tests each lane once at the swung step boundary, before
tick offsets or timing variation. The result covers the whole roll.
Releasing Fill partway through an accepted roll lets it finish. A skipped
cell behaves like an empty cell. Previous gates count down and tempo
commands still run. Probability mixes the saved song seed (the active
scene seed in an arrangement), track, phrase, position, lane and pass
into a local draw. Other lanes and render block sizes cannot consume
that draw.

X2–X4 subdivide the time from the note's tick offset to the next local
step. The first attack counts. At 120 BPM on a straight grid, X3 attacks
land at frames 0, 2000 and 4000 at 48 kHz. Deadlines follow track speed,
swing and tempo. Fixed storage holds at most 18 extra attacks per track
per step. There is no new audio-thread allocation or locking.

All lanes and repeats share the step's timing delay. On a roll this is
capped at half the last gap. If a late preceding step overlaps the roll,
the scheduler moves the group together and preserves a frame before the
following step can release the last attack. Accents use the original
beat. Each hit gets velocity variation, then Flat, Up (half to full)
or Down (full to half). A roll replaces RETRIG and bounds the final
gate by the following step. One-shot slices retain their release rules.

MIDI Out ends old notes before starting any new ones, including when
a pitch changes lanes. The arpeggiator filters Tracker input by condition
and ignores rolls and their ramps. This leaves a single rate and gate
for the whole chord. The optional X6 and X8 subdivisions are omitted.

## Format and compatibility

The optional v7/v8 comment is
`#tf-step phrase position lane hits ramp condition A B`. All indices are
zero-based. Phrase, position and lane ranges are 0–127, 0–15 and 0–5.
Hits is 0, 2, 3 or 4. Ramp is 0 Flat, 1 Up or 2 Down and must be Flat
with hits Off.

| ID | Condition | A | B |
|---|---|---|---|
| 0 | Always | 0 | 0 |
| 1 | Probability | 1–99 | 0 |
| 2 | A:B | 1 through B | 2–8 |
| 3 / 4 | First / Not First | 0 | 0 |
| 5 / 6 | Fill / Not Fill | 0 | 0 |

Missing records mean Off, Flat and Always. Neutral cells produce no
record. Duplicate, malformed, out-of-range and redundant neutral records
are rejected. No version bump was needed. TF-M34 ignores these comments
and drops them on save. Its render of the tagged example matched TF-M35
with the tags stripped (SHA-256
`ff559acf0cfa8b744cd3083e7ba6ea39289d038af40dc2a6e64443b22f4afb20`).

Rules belong to the phrase and are shared by links and scenes. Copies
made for note takes and preset isolation preserve them. Rule-only cells
reserve storage even without a note. On x86-64 the five bytes per cell
add 61,440 bytes per Song, from 916,200 to 977,640. Engine is 6,866,200
bytes. Delayed stays at 56 bytes. The history test measured 989,064
bytes for the song and 100 tempo edits.

## Changes by file

| Files | Change |
|---|---|
| `src/engine/engine.h`, `engine.c` | Rule storage, track visits, seeded decisions, repeat deadlines, ramps, gate limits, playback and audition |
| `src/engine/arrangement.c`, `bus.c` | Preserve rules and propagate live Fill through crossfades |
| `src/engine/arpeggiator.c`, `midi_out.c` | Filter Tracker input and pair releases before repeat attacks |
| `src/engine/song.c`, `notes.c`, `src/ui/simple.c` | Validate and save comments, preserve edits during phrase allocation and copying |
| `src/engine/wav.c`, `src/platform/queue.h` | Export with Fill released and sample the atomic live flag at audio block boundaries |
| `src/ui/ui.h`, `editor.c`, `history.c` | Step editor, linked phrase navigation, controls and undo labels |
| `src/ui/draw.c`, `small.h` | Both layouts, markers, picker, Fill header, hints and help |
| `Makefile`, `tests/ratchets.c`, `tests/arpeggiator.c` | Timing, masks, reproducibility, format, copies, MIDI and arp regression tests |
| `tests/budget.c`, `tests/ui.c`, `tests/screens.py` | Eight-track benchmark, button and history tests, PNGs |
| `README.md`, this report | Controls, example, format and verification |

## Verification

All four test targets passed. Desktop tests used fake inputs, dummy
SDL drivers and PTYs. The sanitizer targets ran from separate copies
of the same sources under `build/` to keep their binaries and fixtures
isolated.

- `make test` and `make sanitize` cover X2/X3/X4 in 4/4, 3/4, 6/8,
  5/4, 7/8 and 12/8 at 53, 120, 137, 299, 231 and 173 BPM respectively.
  Checks straddle each exact attack frame for straight timing and
  both swing grids at 53%,
  with normal, 3:2 and 4× speed, a tick-five offset, all ramps and shared
  jitter. Tests include drums, synth and sample playback.
- Exact 16-pass masks cover Always, First, Not First, Fill, Not Fill,
  all 35 valid A:B pairs and seeded Probability. At 50%, seed 1 plays
  passes 4, 6, 8, 13, 14, 15, 16. Seed 2 plays 1, 9, 11, 12, 13, 14.
  Tests also check separate track and phrase counts, restart, isolated
  loops, scene changes, fade and a cue back to the same scene.
- A six-lane stress case compares rendering in 256-frame blocks with
  107 + 149 splits. Two 288,000-frame WAV exports with the same seed
  match on master and all three stems. Changing the seed changes all
  four. Round trips, invalid tags and copy-on-write plus undo are covered.
- The strict MIDI test checks each attack and release, same-key lane
  changes, stopping and cancelling mid-roll, and arp ownership. At
  300 BPM, 4× speed, 75% swing, 20 ms timing variation and tick-five
  offsets, alternating straight and X4 steps delivered all 3,995 attacks
  in 20 seconds with zero drops and no held notes after Stop.
- `make ui-test` and `make sanitize-ui` exercise Simple and Advanced,
  picker cancel and confirm, live undo/redo, Fill down and both release
  orders, long hold and loss of input. Existing goldens are unchanged.
- The baseline and new desktop binaries rendered `--whole --stems` for
  demo, motion, sounds, tools, owner-4tools, prism-drift and six generated
  one-note BRICKSYNTH v1–6 songs.
  [All 50 files matched](../../build/last-compare.log). Startup demo
  has 102,857 frames, PCM golden `63078316` and WAV SHA-256
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.

## Desktop budget

Median of three runs of `tests/budget.c` per build, Intel Core Ultra 9
285HX, GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`, pinned to
logical CPUs 2 and 4. Values are multiples of real time, higher is faster.
The baseline executable was built before editing. For the added Tracker
case I also ran the Off workload against the archived TF-M34 engine,
omitting the new rule assignment and X4 trial.

| 20 seconds at 48 kHz | TF-M34 | TF-M35 |
|---|---:|---:|
| Owner four tools | 116.52× | 110.70× |
| Eight heavy tracks, REC and monitor | 45.45× | 45.17× |
| Granular, 32 voices, REC and monitor | 28.52× | 27.88× |
| Eight arpeggiators, Ladder, full FX and motion | 27.87× | 28.84× |
| Owner arrangement, fade, FX and tempo ramp | 52.69× | 51.44× |
| Eight Tracker tracks, rolls Off | 38.45× | 38.36× |
| Same, X4 Up on every note | unavailable | 38.01× |

The new pair runs four Saw voices per track with Ladder, full FX,
sends, 240 BPM, 50% swing, REC and monitoring. All 3,750 blocks of
256 frames reached 32 voices. X4 raised the attack count from 10,240
to 40,960 with zero recorder drops. On TF-M35 the median elapsed cost
rose by 0.9%, from 2.61% to 2.63% of real time. The original eight-track
test moved from 2.20% to 2.21%. These are wall-time ratios.

The four-tool case ran about 5% slower during parallel builds. I repeated
just that benchmark on CPU 2 with the same compiler flags, alternating
TF-M34, TF-M35, TF-M35, TF-M34 for eight rounds. The 16-run medians were
[119.72× before](../../build/measure/owner-m34.log) and
[119.68× after](../../build/measure/owner-m35.log). The initial
difference did not reproduce. Device profiling remains necessary.

The software renderer measured 708.3 µs per four-tile PLAY frame,
peaking at 248 draw calls. The two small Owner pages measured 289.6
and 222.3 µs per frame.

## Builds

Both release builds exited zero with no compiler warnings. `file` and
`readelf` identified PIE executables with the following properties.

| Command | Output | Target | Bytes | Highest glibc symbol |
|---|---|---|---:|---|
| `./build.sh` | `build/Tumblefly/tumblefly` | AArch64, Cortex-A53 | 901,520 | 2.29 |
| `./build.sh desktop` | `build/desktop/tumblefly` | x86-64 | 953,600 | 2.29 |

Both list only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`.
`make budget-aarch64` also built `build/budget-aarch64` for the
handheld benchmark, with the same glibc ceiling.
Local logs are in `build/last-*.log`, `build/elf.log` and
`build/measure/`. No changes to platform setup, launch, capture defaults,
realtime requests, installed songs or `proto/`.

## Screenshots

`make ui-test` regenerates these local PNGs under `build/`.

| View | 1024 × 768 | 640 × 480 |
|---|---|---|
| Tracker SOUND | [View](../../build/step-sound.png) | [View](../../build/small-step-sound.png) |
| Simple Steps | [View](../../build/step-simple.png) | [View](../../build/small-step-simple.png) |
| Advanced Steps | [View](../../build/step-advanced.png) | [View](../../build/small-step-advanced.png) |
| Conditions | [View](../../build/step-condition.png) | [View](../../build/small-step-condition.png) |
| Step help | [View](../../build/step-help.png) | [View](../../build/small-step-help.png) |
| Phrase markers | [View](../../build/step-phrase.png) | [View](../../build/small-step-phrase.png) |
| Simple Fill | [View](../../build/fill.png) | [View](../../build/small-fill.png) |
| Advanced Fill | [View](../../build/fill-advanced.png) | [View](../../build/small-fill-advanced.png) |
| Simple help | [View](../../build/simple-help.png) | [View](../../build/small-simple-help.png) |
| Performance help | [View](../../build/help-fx.png) | [View](../../build/small-help-fx.png) |

## Handheld follow-up and limits

- Does Menu + A feel comfortable while performing, and are both markers
  readable at native size with the CPU display and Jam REC active?
- Compare the original eight-track REC load and the new X4 workload to
  the device targets of about 33% of one audio core, 2.55 ms maximum
  callback, zero overruns and 7–16% UI. Check free RAM with a long undo
  history and during fades.
- Listen for timing and release behavior through external MIDI hardware
  at high repeat rates. Packet tests cannot establish physical link
  throughput or receiver latency.

No device access, deployment, ARM execution, physical audio or MIDI I/O,
or listening test was performed. The optional sound pack and private
legacy songs were unavailable. Legacy rendering evidence covers the
supplied fixtures and generated examples described above. Screenshots,
logs and example audio are local build artifacts.
