<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# BS-M7 eight-track report

Implemented on `bs-m7` from `fa9cc6a`. Changes are uncommitted for review.
The eight-track stress run reached **41.61× real time** with REC and monitoring
and zero drops. All three test targets and both builds passed. A complete
desktop render of Prism Drift matches the starting commit byte for byte.

**The 2× device target still needs a Brick measurement.** The result clears
the requested 23× workstation threshold. Applying the brief's approximate
11× slowdown gives 3.78×, but the new oscillator changes the instruction mix
and that scaling may change. The [ARM benchmark](../../build/budget-aarch64) is ready.
All linked build products, logs and screenshots are local to this worktree's
ignored `build/` directory.

## Using the eight tracks

**For a second Butterfly**, start on PLAY at T1, press Down to T5 and tap X
twice. Press Y and choose a preset with left/right. B returns to PLAY.
Simple New keeps the original four-bar starter on T1–T4 and puts empty
Tracker tracks with independent sine patches on T5–T8. Prism Drift remains
the shipped demo. Its four additional empty tiles initially use patch 00.

| Where | Controls |
| --- | --- |
| PLAY | Left/right moves one column. Up/down chooses T1–T4 or T5–T8 in the same column. Movement stops at the edges. A toggles mute. X cycles Tracker → Tumbler → Butterfly. Y opens SOUND. Start plays or stops. |
| PLAY holds | L repeats, with left/up/right/down for quarter through thirty-second notes. R sweeps with stick or left/right, up/down resets the offset. B brakes, Select throws to delay. |
| Simple pages | Tap L/R for PLAY, SOUND and SONG. Up/down chooses a row, left/right changes it, B returns to PLAY. On SONG use A for song choices and time units, Start on Export Time for the score export. |
| Randomise | Menu → Randomise changes the seed and melodic presets on populated tracks. To include sample and noise Tracker tracks while retaining their kit or recording, it varies their room send by 1–5 points. Empty Tracker tiles are skipped. |
| Both modes | Tap Menu for pages, mode, files, recording and setup. Hold Menu for one second to quit. Menu + Start toggles jam REC. Input → X samples to the selected track. |
| Keys and MIDI | Select any track before entering Keys. D-pad and A/B/X/Y play pads, L/R shifts octave. MIDI follows the selected track. During song playback on a Tracker, Select in Keys or Menu → Record Notes starts or ends a take. The armed destination stays fixed. Menu → Undo Note Take restores the links and notes. |
| Advanced Song | All eight columns are visible. Left/right selects T1–T8. Up/down selects rows. Hold A with directions to edit a link or MIX level. Select + right follows the link to Chain and then Phrase. L/R cycles pages. |
| Advanced Source and Mods | Select + left from Song opens Source, again opens Mods. On Source use left/right for the track, A + directions to edit, Select + down to record a generator to phrases. On Mods choose the slot and field, then A + directions for input, target, parameter and depth. |
| Advanced FX and Export | Select + down from Song opens FX. Left/right selects either row of four tracks for send editing. Hold X and tap Start for mute or Select for solo. Select + down records automation, Select + up arms tape. Select + right opens Export. Enable Stems for the master plus T1–T8, then Start. |

## CPU strategy and measurements

The render path stays single-threaded. This keeps note order, sharing decisions,
modulation feedback, bus summation and offline export deterministic. The
existing asynchronous REC writer and export job remain separate. No render
worker, lock or heap allocation was added. The same engine runs on one core.
There is no second thread count to compare.

- Each track retains six sequencer lanes. A global limit of **32 active
  sequencer voices** allows all six on four tracks. Keys and MIDI keep
  their separate six live voices, so up to 38 voices can sound.
- A trigger on an idle lane counts active lanes, including the request when
  calculating the busiest track. At capacity it takes a voice from the
  busiest tracks, excluding each track's newest active note. Quiet non-attack
  voices come first, then release tails, then other voices, oldest first
  within each class. This gives four lanes each under sustained equal demand.
  A full six-lane generator still recycles its oldest lane. Explicit Tracker
  lane replacement stays in place. Dense material can lose older notes or
  shorten tails. Muting still leaves generators and envelopes running.
- A 256-entry double sine table is initialized once per engine. Angle addition
  with a short Taylor expansion over the residual (at most π/256) replaces
  per-sample sine calls for sine and both FM stages. Synths and mono samples
  run one state-variable filter before panning. Stereo samples keep two.
  Both builds use `-O2 -ffp-contract=off` to retain the reference arithmetic,
  including chaotic generator integration. Only ARM adds `-mcpu=cortex-a53`.
- The callback updates a moving average with weight 1/32 from elapsed time
  divided by the duration of the actual frames. The next snapshot carries
  the percentage. PLAY and Advanced show a bar and number, gold from 75%,
  red from 100%. The exit log still counts individual deadline misses and
  the longest callback. A short spike may only appear in the log.

Workstation GCC 15.2, 48 kHz, 20 seconds per case in 3,750 blocks of 256
frames. The first three [baseline measurements](../../build/baseline.log) use
the starting code. The eight-track baseline uses the [straight expansion](../../build/uncapped.log)
with 48 lanes and the original DSP. The original three output formats
and workloads are retained in [make test](../../build/test.log).

| Case | Before seconds / factor | Final seconds / factor | Full blocks | Notes | Sanitized factor |
| --- | ---: | ---: | ---: | ---: | ---: |
| Demo | 0.2290 / 87.32× | 0.1702 / 117.48× | 0 | 486 | 21.84× |
| Four-track worst | 0.7008 / 28.54× | 0.3681 / 54.34× | 3,638 | 2,602 | 12.34× |
| Four-track worst + REC + monitor | 0.6997 / 28.58× | 0.3750 / 53.33× | 3,638 | 2,602 | 12.36× |
| Eight-track worst + REC + monitor | 1.3962 / 14.32× | **0.4806 / 41.61×** | 3,650 | 5,263 | 9.56× |

Full means 24 sequencer voices on the old workloads and 32 on the new one.
The new case runs four 12-ball Tumblers and four twin Butterflies with bass,
eight routes, long-release FM, both sends, delay, room, repeat, crush, throw,
filter sweep and repeated tape braking. Both REC cases inject stereo input,
monitor at 80% and write all 960,000 frames with zero drops. Timing excludes
the final writer join. The benchmark measures throughput on the host.
It does not include extra live chords or the UI.

The [24-voice cap alone](../../build/capped.log) reached 27.37× on the eight-track
case. [Adding the sine approximation](../../build/fast.log) reached 48.85× at
that cap. The final mono filter path and 32-voice cap trade some of that
margin for eight additional voices.

## Songs and sound

New saves and autosaves always write `BRICKSYNTH 4`, BPM and eight levels
on `mix`, and include the tick offset on every step and lane. Track indices
are 0–7 for orders, sources, pad maps, sends and mod targets. Input IDs
0–1 are LFOs, followed by six IDs per track through 49. Move masks are
0–255 with T1 at bit 0. The callback packs mute at bits 14–21 and solo at
22–29, above the existing effects and signed sweep.

The reader accepts v1–v3 and M6's four-level v4 with pads, offsets and long
gates. Four-level songs retain the narrower index, route and mask limits.
T5–T8 have no links, generators or sends, with default levels ready for use.
Invalid records report a line and leave the edited song intact. Keep old
copies for downgrade because previous builds cannot read eight-level saves.

The unchanged goldens are phrase PCM `c29d9a0b` and demo PCM `d8ff59a9`.
I built the [starting revision](../../build/previous.log) in a subdirectory here.
The [full-song comparison](../../build/compare.log) matched all 822,857 stereo
frames at 48 kHz PCM16. [T5–T8 were entirely silent](../../build/legacy-stems.log).
The sine calculation is an approximation, so arbitrary other renders could
differ at rounding boundaries. No demo, sample or golden was replaced.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log), [make sanitize](../../build/sanitize.log) | Passed including ASan and UBSan. Covered high-bit masks, T8 sends and twin modulation, T8 snapshots and generator take insertion, voice stealing and simultaneous 48-lane requests, v1–v3 migration, both v4 widths, round trips, malformed files and transactional rejection. |
| Rendering and stems | Eight generators at maximum FM ratio and depth produced bit-identical floats in 1-frame and 256-frame calls. All eight test stems were audible. Each PCM16 channel matched its engine tap exactly. The clean float sum matched within 1e-6. Independent integer truncation gave a maximum 6 LSB sum difference within the 8-channel bound. Also checked T8 and master 24-bit 44.1 kHz score fade and length. |
| [make ui-test](../../build/ui.log), [extra sanitized UI run](../../build/ui-sanitize.log) | Passed with dummy SDL devices, virtual pad and local FIFO. Covered all eight tiles, extra generators, empty tracks, randomise, mode switch, T8 Song, Source, FX, Mods, Keys, MIDI and note takes, undo, REC, sampling and export. The extra run used ASan/UBSan and `-no-pie`. |
| Desktop callback | Two 10-second Simple runs with REC on dummy SDL, MIDI restricted to a local glob. [Prism Drift](../../build/dummy.log) recorded 493,824 frames with max callback 0.211 ms. An [eight-generator fixture](../../build/stress/songs/demo.bsong) with automated FX [recorded 480,256 frames](../../build/stress.log) with max 0.523 ms. Both had zero overruns against 5.33 ms and zero drops. Dummy pacing varies. These callback runs omitted external monitoring. |

### Builds and artifacts

[ELF inspection](../../build/elf.log) showed both applications link directly to
only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`. No new app dependencies.

| Command or artifact | Architecture | Bytes | Warnings | Highest glibc |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 | 189,696 | 0 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 197,664 | 0 | 2.29 |
| [Standalone benchmark](../../build/budget-aarch64) | AArch64 | 69,728 | 0 | 2.29 |

The benchmark uses pthreads for the existing writer. Rebuild it with

```sh
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/src" bricksynth-toolchain \
    sh -ec 'aarch64-linux-gnu-gcc -O2 -mcpu=cortex-a53 -std=c11 -Wall -Wextra -ffp-contract=off -o build/budget-aarch64 tests/budget.c src/engine/*.c -pthread -lm'
```

Run from a directory containing `app/songs/demo.bsong`, `app/samples/00.wav`,
`app/samples/01.wav` and a writable `build/record-fixture/`. The test uses
synthetic input and removes its completed jam files.

The UI suite generated 28 PNGs at 1024×768. The three new screenshots use
simulated callback durations for the meter. The generators and meters on
the tiles come from the live engine.

- [PLAY with two Butterflies, two Tumblers, T8 muted and CPU at 48%](../../build/eight.png)
- [Advanced Song with eight columns, T8 selected and CPU at 84%](../../build/eight-song.png)
- [Advanced FX with T8 solo](../../build/eight-fx.png)
- [Prism Drift](../../build/play.png), [Keys on T8](../../build/keys.png), [MIDI](../../build/midi.png), [REC](../../build/rec.png)

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Eight-track storage, 50 mod inputs, sequencer budget, voice selection, sine table and mono filtering. Existing track-count loops expand traversal, generators, bus, notes and WAV export. |
| `src/engine/song.c` | Eight-level v4 writer, four-level legacy compatibility and width-specific validation. |
| `src/platform/queue.h`, `app.c` | Nonoverlapping live control bits, callback timing average and snapshot delivery. |
| `src/ui/editor.c`, `simple.c`, `draw.c` | D-pad movement, control packing, empty tracks, randomise, eight tiles, Song columns, FX states, CPU and export labels. |
| `tests/budget.c`, `test.c`, `performance.c`, `record.c` | Workload, migration, malformed records, voice fairness, T8 recording and modulation, stem sum and determinism. |
| `tests/ui.c`, `screens.py` | Pad navigation, routing, recording, Advanced edit limits, load display and screenshots. |
| `build.sh`, `app/config.json`, `README.md` | ARM tuning, launcher description, owner controls, polyphony, format and export reference. |

## Device questions

1. Does the ARM benchmark sustain at least 2× on the same A53 setup after
   warming up, with no drops? Compare all four lines and check thermal behavior.
2. Are the tile labels, small trajectories, eight Song columns and CPU warnings
   legible on the handheld? Check Down, X twice, Y from T1 and listen to the
   second Butterfly alongside the first.
3. Under long tails and dense chords, are stolen notes acceptable? Check a
   six-note live chord on top of the stress song, with monitoring, capture,
   REC and the physical controls. Compare perceived glitches with the CPU
   display, deadline log and writer drop count.

Hardware speed, physical screen and controls, real MIDI/audio, listening and
long-term storage behavior remain unverified. The device and real sound nodes
were left alone. No changes to `proto/`, setup, button mappings, main checkout
or remotes.
