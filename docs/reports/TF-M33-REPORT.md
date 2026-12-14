<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M33 · Live audio looper and WAV tempo detection

2026-12-14 · `tf-m33` · baseline `6a966dd`

**Menu → Input → Select + A** opens the looper from SAMPLE / RECORD in
Simple and Advanced. No live memory is reserved until first use. The desktop
and Brick binaries built without warnings. All 50 baseline WAV comparisons
matched. Device performance and physical piano latency remain unverified.

## Playing and keeping a loop

| Control | Result |
|---|---|
| Left / Right on Length | 1, 2, 4 (default), 8, 16 bars or Free. Clear the loop before changing length. |
| X | Start the song if stopped. Arm on the next downbeat during play. M32 count-in restarts the song for the first take. Press again while armed to cancel. |
| X in Free | Round to the nearest bar, at least one. Wait out an early press or trim a late one and join playback in phase. Fixed takes close automatically. |
| X in PLAY or DUB | Arm a single overdub from the next downbeat, or finish one early. Unrecorded parts are silent. |
| B | Stop the loop and discard an unfinished pass. X rejoins playback. B again asks to clear. |
| Start | Stop or restart the song and loop together from the top. B or Start cancels count-in. |
| Up / Down, Left / Right, A | Select row, adjust value, run action. Choose a layer for level, mute or confirmed delete. Undo hides the latest layer and Redo restores it. Deleting or recording again drops redo history. |
| Up from Length | Reach Bounce Loop to Sample. A saves a new stereo WAV and opens the library. |
| Y, Menu, Menu + Start | Help, back to RECORD with the loop still running, Jam REC. |

The header shows transport, layers used and available, bar position, progress,
BPM and remaining time. The second page holds bus level, mute, Echo + Room
send, Input Offset, MIDI and bounce. The loop takes SAMPLE's selected physical
input with its mode and gain. Direct monitoring at the FP-60X works with
software Monitor off. Internal resampling stays on the existing SAMPLE path.

Both MIDI actions default to Off. Choose a note or CC for Cycle or Stop /
Clear. The picker jumps 16 with Left / Right. CC 64 is labelled for sustain.
An assigned message is consumed on the selected input channel(s). Presses
latch per channel until release, with a CC threshold of 64. Saved mappings
become active across pages after opening the looper once that session.
The MIDI reader and audio queue pass button edges to the UI, so allow time
for the UI to arm before a downbeat. Clearing still needs A.

For latency, Input Offset advances **new takes** by 0–500 ms, initially zero.
A adds 10 ms and Left / Right adjust 1 ms. Record a short attack against the
click, listen to replay and increase the offset by the estimated lateness.
At 48 kHz, 10 ms rotates the read origin by 480 frames. The leading audio
wraps to the end. M31's per-note onset trimming does not measure this live
input/output path. This is manual compensation, with no measured device
default. Offset and mappings persist in `settings.cfg`.

## Audio and memory design

- The UI allocates and touches a stereo PCM16 pool before queuing the first
  command. The audio thread owns transport, layer descriptors and PCM writes.
  It publishes a small snapshot and command serial. The UI releases the pool
  after audio stops and the sample worker joins.
- The existing capture ring has one consumer. While armed or recording it
  pulls once per block and reuses that input for monitoring. Count-in consumes
  just its prefix, including a downbeat partway through a callback. Starvation
  supplies silence. The monitor backlog limit remains in effect. A lost input
  cancels an unfinished pass.
- The engine's bar event starts the take. Integer bar units, BPM increments
  and the fractional tick remainder keep the loop on the song clock. The
  first take establishes the meter and sample grid. Changing BPM repitches
  playback and maps new writes to that grid. Changing meter later does not
  resize recorded audio. Partial passes store a start and count so they need
  no bulk clear. Deletion frees a slot without moving PCM.
- The live bus mixes after the dry tracks and before master processing.
  Level and mute apply to the sum. One send feeds echo and room. Jam REC
  captures the result with the normal monitor and click policy. Dry stems
  stay separate. There is no feedback or decay.
- **Memory ceiling** is 13,600,000 stereo frames × 4 = 54,400,000 bytes.
  A full bounce adds at most 8,388,608 bytes including its header, giving
  62,788,608 bytes before small descriptors, snapshots and scratch space.
  The allocation test checks the pool, WAV allowance, looper and queue
  snapshots against 64,000,000 bytes. The normal bank owns completed WAVs.
  Total process RSS still needs measurement on the Brick.
- The bank's 8 MiB WAV limit leaves 2,097,141 frames, about 43.69 s per
  stereo take. **Eight layers include the first take** up to 35.42 s.
  Longer takes fit six or seven. The UI refuses impossible fixed lengths
  and the engine checks again at the downbeat. Free closes at the last
  whole bar that fits. The pool stays allocated until exit.
- Bounce uses an acknowledged snapshot of immutable slots. New recording
  waits for the worker. It writes the layer and bus mix with PCM16 clipping
  before master FX, without song, click or monitor. Assign the WAV on LOOP
  and save the song to retain playback and offline export. Editable layers
  remain temporary. Quit, load and new song warn even after a bounce.
  Cancelling preserves the loop. A successful replacement clears it.

## Tempo, length and compatibility

The detector works at the file's native rate, on bank load or in the sample
worker. It takes 5 ms peaks across channels, finds attacks against a decaying
envelope with 70 ms separation, then counts matching attack pairs across
40–300 BPM. It scores multiples and whole-beat fits. Sparse or inconsistent
evidence produces **NO TEMPO** or a **?** on a weak estimate. Positive and
negative results live with each loaded WAV and are replaced with the slot.
There is no disk cache or callback analysis.

LIBRARY, LOOP SOUND and Advanced Source show BPM, bars in the current meter,
and half / double alternatives. **Select + A** opens Set Song Tempo. Left /
Right chooses a valid 40–300 BPM value, A changes only BPM, B cancels.
Song edit undo awaits M34. **Detect** sits above Auto in the Length picker.
It derives bars for the selected region at the estimated file tempo.
Without a tempo it uses Auto. Auto still uses song BPM. Choosing a half or
double song tempo leaves the file estimate and Length untouched.

The optional pack's individual WAVs appear read-only in the library and
LOOP picker. Duplicate for normal sample assignment. **No format version
bump** was needed. The v7/v8 comment extension mechanism preserves old
readers. Scene −1 means the base song.

| Record | New reader | Earlier reader |
|---|---|---|
| `#tf-detect scene track` | Restores Detect after the order and ordinary LOOP data | Sees Auto in `#tf-loop` |
| `#tf-wave scene instrument pack-slot` | Restores one zero-based pack WAV, including an individual multisample zone | Keeps the Triangle fallback |

Canonical pack presets keep `#tf-pack`. Neither live PCM nor MIDI mappings
enter the song. The baseline desktop binary loaded and rendered both new
plain and arranged test songs with fallback records.

## File guide

| Files | Changes |
|---|---|
| `src/engine/looper.c`, `looper.h` | Audio state machine, allocation, layer operations, input rotation, live mix and bounce |
| `src/engine/engine.c`, `engine.h`, `bus.c` | Transport, bank metadata, downbeat and master bus integration |
| `src/engine/audio_io.h`, `capture.c` | Shared capture pull and monitor path |
| `src/engine/tempo.c`, `bank.c`, `loop.c`, `song.c` | Detector and cache, region fitting, compatible persistence |
| `src/engine/midi.c`, `midi.h`, `src/platform/devices.c`, `queue.h` | Opt-in CC parsing, mapping, queued commands, snapshots, count-in split and sample install |
| `src/platform/input.c`, `app.c` | Route window and setup quit requests through the loss warning |
| `src/ui/looper.c`, `looper_draw.h`, `ui.h` | Controller actions, session state, MIDI picker, both layouts, help and confirmations |
| `src/ui/editor.c`, `sampler.c`, `simple.c`, `record.c`, `jobs.c` | Entry point, transport and file guards, Detect selection, settings, cleanup |
| `src/ui/library.c`, `draw.c`, `small.h` | Worker bounce, pack browsing, tempo actions, hints and sample/LOOP views |
| `Makefile`, `tests/looper.c`, `budget.c`, `ui.c`, `screens.py` | Engine and controller coverage, callback guards, timing and screenshots |
| `README.md` | Controls, calibration, timing, storage and format |

Capture-device opening, realtime priority, setup, launch scripts, button
configuration and `proto/` are unchanged.

## Verification

`make test`, `make sanitize` (ASan + UBSan) and `make ui-test` passed.
The full engine suites were repeated with reusable objects after moving
arming to the bar event. The final additional limit, monitor, punch and
Detect fallback cases also passed standalone optimized and sanitized runs.
The SDL dummy controller smoke test also passed under ASan + UBSan.
Tests used synthetic capture, dummy drivers and fake/PTY MIDI.

| Two-bar 48 kHz take | Frames | Two-bar 48 kHz take | Frames |
|---|---:|---|---:|
| 70 BPM, 4/4 | 329,143 | 137 BPM, 5/4 | 210,219 |
| 92 BPM, 3/4 | 187,827 | 174 BPM, 7/8 | 115,863 |
| 120 BPM, 6/8 | 144,000 | 300 BPM, 12/8 | 115,200 |

- Verified the last REC frame, immediate PLAY, stop/restart, next bar,
  299→40 BPM at a downbeat, count-in split, early and late Free rounding.
  At 90 BPM Free stopped after 16 bars and refused a seventh long layer.
  A 16-bar 12/8 take at 40 BPM was refused before recording.
- Eight aligned stereo impulses shifted by 480 frames summed exactly. A
  one-frame punch on bar two checked mono selection, monitoring and silence
  elsewhere. Tests covered independent level/mute, undo, redo, deletion,
  bus level/mute and sends, silent dry stems and a refused ninth layer.
  Linker wrappers reject malloc, calloc, realloc, free and pthread mutex
  acquisition during the exercised capture, command and render paths.
- A saved/reloaded bounce matched every PCM byte. The UI test drove CC 64
  through count-in and the controller through overdub, checked a real Jam
  WAV against output, installed a bounce, checked loss prompts and compared
  the entire Song after cancel and after changing only BPM. Note and generic
  CC mapping, release latching, cache reuse, half/double, sustained sine,
  Detect versus Auto fallback and scene round trips passed.

### Tempo results

All five four-bar, 4/4 click files at 44.1 or 48 kHz and the corresponding
grids made from actual drum attacks returned the exact BPM and bar count.

| Expected BPM | Click BPM | Source repeated on a known grid | Detected BPM | Bars for both |
|---:|---:|---|---:|---:|
| 70 | 70 | Factory kick | 70 | 4 |
| 92 | 92 | Factory snare | 92 | 4 |
| 120 | 120 | CC0 live kick | 120 | 4 |
| 140 | 140 | CC0 live snare | 140 | 4 |
| 174 | 174 | CC0 live hat | 174 | 4 |

There are no tempo-labelled factory or pack loop WAVs to score directly.
Both standalone factory WAVs and all 75 unmodified CC0 zones returned NO
TEMPO. The pinned pack build produced SHA-256
`990cb532ddb7ca787ca41e9b15ba1a89b26f45719b9223bee6c5da8534093a4c`.
As a music check, four-bar renders from the baseline gave the following
results. These were used during tuning. All four were flagged weak.
Syncopation, rubato, quiet attacks and octave ambiguity remain limitations.

| Factory song | Song BPM | Detected BPM |
|---|---:|---:|
| demo | 112 | 112 |
| motion | 128 | 128 |
| sounds | 106 | 106 |
| tools | 96 | 96 |

### Desktop performance

Native GCC 15.2.0, Core Ultra 9 285HX, `-O3 -fno-math-errno -ffp-contract=off`,
CPU affinity 2,4. Median of three runs per binary, 20 seconds of audio at
256 frames/block. Higher multiples of realtime are faster. The extra trial
repeats the eight-track REC + monitor workload with eight four-second
stereo layers at 75%, bus 80% and send 30%.

| Workload | Baseline | M33 off | M33 playing eight layers |
|---|---:|---:|---:|
| Owner four tools | 118.20× | 116.72× | — |
| Demo | 133.27× | 132.99× | — |
| Eight heavy tracks + REC + monitor | 45.25× | 45.67× | 44.51× |
| Granular 32 + eight heavy + REC + monitor | 28.09× | 28.20× | — |
| Full FX + Motion + Granular + eight heavy + REC + monitor | 26.42× | 26.52× | — |
| Eight stereo LOOP Stretch + sends | 151.59× | 151.56× | — |

The heavy run took 441.9 ms before, 437.9 ms off and 449.3 ms playing.
Eight layers cost about **2.6% extra elapsed render time** over M33 off,
from 2.19% to 2.25% of the realtime interval. Both trials saw 3,650 full
blocks, 5,263 notes and zero Jam drops. The medians preceded the final
downbeat event adjustment. The subsequent full test run measured 45.88×
off and 45.14× playing, also zero drops. Host load varied. These times
measure desktop throughput and cannot predict the Brick's callback maximum
or CPU usage. The new timed trial measures playback, with input recording
covered separately by the functional tests.

### Builds and byte comparisons

| Command | Output | ELF | Bytes | Highest GLIBC |
|---|---|---|---:|---|
| `./build.sh` | `build/Tumblefly/tumblefly` | AArch64 PIE | 867,776 | 2.29 |
| `./build.sh desktop` | `build/desktop/tumblefly` | x86-64 PIE | 924,192 | 2.29 |

Both logs had zero compiler warnings. `readelf -d` lists only
`libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` for each executable.
The AArch64 binary was inspected only.

The saved pre-change desktop executable and final desktop executable rendered
`--whole --stems` against the same app data. All **12 masters and 38 dry
stems** matched with `cmp`, including WAV headers. The inputs were demo,
motion, sounds, tools, owner-4tools, prism-drift and generated BRICKSYNTH
v1–6 examples. Other historical songs were outside the legacy comparison. Demo master SHA-256 was
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Unchanged PCM goldens were `c29d9a0b`, `d8ff59a9`, startup `63078316`
and owner 20 s `8f244947`. Existing screenshot checks passed unchanged.

Local evidence under `build/` includes `test-post.log`, `sanitize-post.log`,
`ui-final.log`, `ui-asan.log`, `bench/`, `medians.log`, `tempo.log`,
`compare.log`, `arm.log`, `desktop.log` and `elf.log`.

## Screenshots

`make ui-test` generates these PNGs in the ignored `build/` directory.

| View | 1024 × 768 | 640 × 480 |
|---|---|---|
| Entry hint | [Normal](../../build/sample-record.png) | [Small](../../build/small-sample-record.png) |
| Help | [Normal](../../build/looper-help.png) | [Small](../../build/small-looper-help.png) |
| MIDI mapping | [Normal](../../build/looper-map.png) | [Small](../../build/small-looper-map.png) |
| Count-in | [Normal](../../build/looper-count.png) | [Small](../../build/small-looper-count.png) |
| Recording | [Normal](../../build/looper-record.png) | [Small](../../build/small-looper-record.png) |
| Playback | [Normal](../../build/looper-play.png) | [Small](../../build/small-looper-play.png) |
| Overdub | [Normal](../../build/looper-dub.png) | [Small](../../build/small-looper-dub.png) |
| Bus, offset and bounce | [Normal](../../build/looper-mix.png) | [Small](../../build/small-looper-mix.png) |
| Delete layer | [Normal](../../build/looper-delete.png) | [Small](../../build/small-looper-delete.png) |
| Clear loop | [Normal](../../build/looper-clear.png) | [Small](../../build/small-looper-clear.png) |
| Change song | [Normal](../../build/looper-load.png) | [Small](../../build/small-looper-load.png) |
| Quit | [Normal](../../build/looper-quit.png) | [Small](../../build/small-looper-quit.png) |
| WAV tempo in library | [Normal](../../build/tempo-library.png) | [Small](../../build/small-tempo-library.png) |
| Set Song Tempo | [Normal](../../build/tempo-confirm.png) | [Small](../../build/small-tempo-confirm.png) |
| Simple LOOP SOUND | [Normal](../../build/tempo-sound.png) | [Small](../../build/small-tempo-sound.png) |
| Advanced Source | [Normal](../../build/tempo-source.png) | [Small](../../build/small-tempo-source.png) |
| Length picker | [Normal](../../build/loop-length.png) | [Small](../../build/small-loop-length.png) |
| LOOP sample picker | [Normal](../../build/loop-library.png) | [Small](../../build/small-loop-library.png) |

## Open questions for the Brick test

No hardware, real sound device or physical MIDI port was used.

1. What offset aligns an FP-60X attack with the Brick click over USB, with
   direct monitoring and with software Monitor? Check the built-in mic
   separately. Does a long overdub stay aligned across the two clocks?
2. Does the sustain pedal cross and release CC 64 reliably on the selected
   channel? Check repeated presses near a downbeat, stop and confirmed clear.
3. With eight heavy tracks, eight layers, sends, click and Jam REC, how do
   audio CPU, maximum callback, overruns, recording drops and UI CPU compare
   with the device baseline of about 33%, 2.55 ms, zero overruns and 7–16%
   UI? Repeat while dubbing the eighth layer and bouncing during playback.
4. How much RAM remains with the optional pack and a full sample library?
   Check first-open latency, a long Free take, a full-size bounce, low disk
   space and USB removal mid-pass. Confirm the saved WAV survives restart.
5. Check tempo and half/double choices on the owner's real piano phrases,
   especially sustained chords and syncopated playing.
