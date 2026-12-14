<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M28 · Per-track arpeggiator

2026-12-13 · `tf-m28` · baseline `ab98fad` (TF-M27)

The arpeggiator defaults to **Off** on every track. All **12 masters and 38
stems** in the desktop comparison matched TF-M27 byte for byte. The new
eight-track benchmark ran at **29.56–29.81× realtime** with all 32 voices occupied
and no recording drops. Handheld performance and FP-60X behaviour still
need device testing.

## Try it

Select a track on PLAY and press **Y** for SOUND. In Preset, choose one of
these sounds and press **Start**. They use built-in instruments and select
Harmony automatically. The linked previews are four-bar desktop renders
without the pack, each 8 seconds of 48 kHz stereo PCM16.

| Preset | Category | Pattern | Preview |
| --- | --- | --- | --- |
| Arpeg bells | Mallet | Up-Down, 1/8, two octaves, 75% gate, accented | [WAV](../../build/listen-120.wav) · [Song](../../build/listen-120.tfly) |
| Chip arpeg | Lead | Up, 1/16, three octaves, 50% gate, accented, Free Run | [WAV](../../build/listen-121.wav) · [Song](../../build/listen-121.tfly) |
| Pluck cascade | Pluck | Down, 1/8T, two octaves, 85% gate | [WAV](../../build/listen-122.wav) · [Song](../../build/listen-122.tfly) |

* Press **A** on **Arpeggiator** above Rhythm on SOUND or above Chords in
  Advanced → Source. LOOP streams continuous audio and has no note controls.
* Use up/down to select a row and left/right to edit. **A** opens the Mode
  and Rate lists. **A** accepts a choice and **B** cancels it. **Y** shows
  help. **Start** toggles playback. **B** exits the editor with edits applied.
* For a keyboard performance choose **Keys / MIDI**, enable a pattern and
  hold a chord on the MIDI keyboard or in **Menu → Keys**. The first live
  key also starts the pattern when the transport is stopped.
* On PLAY the right stick changes rate horizontally and gate vertically.
  Right is faster and up is longer. Press **Menu + R**, release Menu and
  hold **R** with the D-pad for the same controls. **A** holds or releases
  the position. Centre returns to the saved values. This also works with
  recorded right-pad movements. Echo and Space retain their base sends.
  The left stick is unchanged.

## Musical behaviour

| Input | Source and recording |
| --- | --- |
| Keys / MIDI | Live keys and Tracker lanes share a pool of up to 16 entries, oldest out first. Sustain holds MIDI keys locally. Record Notes on a Tracker track stores source pitches, instruments, velocities and held durations including pedal holds. Playback uses the current pattern once. The usual grid, offsets, gates and six-lane limits apply. |
| Harmony | The Source patch plays the current progression chord, including sevenths, at the track's Role Octave. With no progression it uses a tonic triad from the scale, major in Chromatic. The voicing follows tuning and scene transposition. Change the progression or record the sounding mix with jam REC. |
| Generator | Each hit feeds its pitch after Follow, instrument and level into a pool of the six most recent distinct pitches. A hit lasts 24 local ticks and a repeated pitch renews it. This lets nearby hits form a chord without adding unrelated pitches. Takes store source hits in the usual sixteenth bins. Set Source to Phrases and keep Generator input to replay. Overlaps survive reuse of a lane across bins. |

Source takes stay editable. Changing the mode, rate or octave span changes
the replay. The recording grid can quantize a live attack and a full bin
can lose hits. Use jam REC for the exact sounding performance.

Up and Down sort pitches. Up-Down and Down-Up turn without doubling the
endpoints. As Played retains input order. Random has a private per-track
stream derived from the song seed, separate from humanization. Octaves
adds up to four tuning periods including the original. Unisons merge and
keys above 127 drop out. Chord sounds the pitches together, keeping the
lowest six when a voicing exceeds the track's lane count. The existing
32-voice allocator shares capacity across tracks, protects new attacks
and prefers quiet or releasing voices when stealing.

Latch holds the released chord until the next fresh attack or until
disabled. Leaving Keys lifts the pads and preserves the latch. Panic
clears it. New Chord restarts the order on the next grid point. Free Run
advances through rests. Accent plays the first of every four steps at
full level and the other three at 75%, before rhythm accents and velocity
variation.

The scheduler uses integer tempo units and the same track deadlines as
the sequencer. Rates span 1/4 through 1/32 with triplets, equivalent to
24, 16, 12, 8, 6, 4, 3 and 2 local ticks. The render loop splits at attacks
and releases. Gate spans 1–100% of the swung interval. Speed, swing,
meter, bounded timing variation, tempo commands and scene ramps all
feed this clock. Pools and clocks have fixed storage. The render path
adds no heap allocation or locks.

Enabling the pattern takes over sequenced attacks and Role and Harmony
layers on that track. Tracker tempo commands still run. Turn it off for
ordinary phrase effects, including **ARP** (effect 1), whose original
three-tick pitch cycle is unchanged. Ordinary patch changes keep the
pattern. Scenes recall their own settings even with Sounds set to Previous.
Scene entry and Stop clear held input. An outgoing fade continues in audio
while the previous MIDI notes release at the boundary.

MIDI OUT follows the sounding lanes. At a 100% gate the old notes end
before the new attacks, even if a repeated pitch changes lane. Keys input
suppresses the dry chord and keeps the pedal local, including when Thru
was already sending sustain at activation. Leave Thru off when returning
to the same piano. The existing MIDI output still sends integer keys.

## Song files and compatibility

No version bump. Versions 7 and 8 accept a standalone comment for each
non-default track configuration. Scene records follow `#tf-order`.

```text
#tf-arpeg scene track mode input rate octaves gate latch retrigger accent
```

Scene −1 selects the song. Scene and track indices otherwise start at zero.
Mode 0–7 follows Off, Up, Down, Up-Down, Down-Up, Random, As Played, Chord.
Input 0–2 selects Keys, Harmony, Generator. Rate 0–7 follows the descending
tick counts above. Octaves is 1–4, gate is 1–100 and the last three fields
are flags. Missing tags mean Off, Keys, 1/16, one octave, 75% gate, latch
off, retrigger on and accent off. The reader rejects invalid ranges, wrong
field counts, missing scenes and duplicates without replacing the song.

TF-M27 loaded a new two-scene file and ignored the tags. Its render differed
as expected. Older readers that discard comments lose these settings on
resave. Factory presets now total 123. Existing instrument parameters and
pack slot numbers remain stable. The musical randomizer uses the original
120 presets.

For the reverse comparison I saved the pre-edit desktop executable, then
rendered each input through both builds with `--whole --stems` and the same
sample data. All WAV SHA-256 values matched for demo, motion, sounds, tools,
owner-4tools, prism-drift and six generated BRICKSYNTH v1–6 files exercising
tracker ARP 0x47. The startup demo master SHA-256 was
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
See the [comparison log](../../build/compare.log).

## Changes by file

| Files | Change |
| --- | --- |
| [src/engine/arpeggiator.c](../../src/engine/arpeggiator.c), `engine.h` | Added track and scene settings, input pools, ordering, octave expansion, seeded choices, clock, gate and pad mapping. |
| `src/engine/engine.c`, `generators.c` | Connected live, Tracker and generator events to the shared allocator. Included deadlines in transport, stopped-key playback, audition and outgoing fades. Reset state on source and transport changes. |
| `src/engine/notes.c`, `src/platform/queue.h` | Closed held source notes at take end, synchronized edits and separated lifting pads on page exit from panic. |
| `src/engine/midi_out.c`, `pads.c` | Ordered MIDI releases before attacks, handled pedal ownership and reassigned the right pad while enabled. |
| `src/engine/arrangement.c`, `song.c` | Captured and restored per-scene settings and added validated optional song records. |
| `src/engine/presets.c`, `presets.h` | Added three patch and pattern combinations and a shared loader for both interfaces. |
| `src/ui/ui.h`, `editor.c`, `simple.c`, `record.c` | Added row navigation, editor actions, preset application, patch selection and prompts for incompatible recording inputs. |
| `src/ui/draw.c`, `small.h` | Drew the rows, editor, pickers, help, hints and live PLAY values in both layouts. |
| `Makefile`, [tests/arpeggiator.c](../../tests/arpeggiator.c), `tests/budget.c` | Registered engine tests in the normal and sanitizer suites and added the eight-track stress case. |
| `tests/ui.c`, `tests/screens.py`, [README.md](../../README.md#arpeggiator) | Exercised controls and captures, documented setup, performance, takes, scene behaviour and file format. |

## Tests and builds

* [`make test`](../../build/test-final.log) and [`make sanitize`](../../build/san-final.log)
  passed with the optional pack. The sanitizer run used ASan and UBSan with
  a separate output tree under `build/san`. The PCM goldens stayed
  `c29d9a0b`, `d8ff59a9` and `63078316`.
* Engine assertions cover the seven modes, endpoints, velocity pattern,
  octaves, latch replacement, release, stopped input and retrigger.
  At 137 BPM the clock test checks both sides of 40 attacks and 43% gate
  boundaries for every rate and meter against the track clock, spanning
  all six track speeds, swing grids and an override. It also tests a tempo
  command and recorded stick movement. Random with swing, timing and
  velocity variation matched across different live and offline block
  splits on the master and stem.
* Fake MIDI tests mix running-status keyboard bytes with pads, pedal and
  Thru. They check source-take replay, pedal changes during activation,
  100% gates, on/off ordering and empty held sets on Stop and natural
  completion. The scene test changes chords, octave, meter, transposition
  and mode through a fade and tempo ramp. File tests round-trip the scene
  song and reject malformed tags.
* Rings hits and overlapping bins replayed. All 20 engines and all 24
  optional patches produced nonzero finite stem samples while the unused
  stem stayed silent. The focused test also passed without the pack.
  `python3 tools/soundpack.py` reproduced the TF-M27 archive, 33,542,952
  bytes with SHA-256 `990cb532ddb7ca787ca41e9b15ba1a89b26f45719b9223bee6c5da8534093a4c`.
* [`make ui-test`](../../build/ui-final.log) passed with dummy SDL drivers,
  wrapped audio and fake MIDI. It covered preset selection, both paths
  into the editor, mode and rate lists, help and button-controlled XY.
  All previous NORMAL pixel hashes passed unchanged. The owner four-tile
  PLAY view peaked at 248 draw calls over 257 frames and averaged 707.5
  µs per frame on desktop.

All three builds completed with zero warnings. [ELF inspection](../../build/elf.log)
showed a highest required symbol version of **GLIBC_2.29** on each binary.
Both applications retain only SDL2, libm and libc. The benchmark uses libm,
libpthread and libc.

| Command | Output | Bytes |
| --- | --- | ---: |
| [`./build.sh`](../../build/arm.log) | `build/Tumblefly/tumblefly`, AArch64 PIE, Cortex-A53 | 781,360 |
| [`./build.sh desktop`](../../build/desktop.log) | `build/desktop/tumblefly`, x86-64 PIE | 822,096 |
| [`make budget-aarch64`](../../build/arm-budget.log) | `build/budget-aarch64`, AArch64 PIE | 333,944 |

## Desktop budget

The desktop measurements used an Intel Core Ultra 9 285HX, x86-64 GCC
15.2.0, `-O3 -fno-math-errno -ffp-contract=off`, affinity 2,4 and the
same optional pack. I ran [tests/budget.c](../../tests/budget.c) with
the pre-edit executable and the final build, then reversed the order.
Each run renders 20 seconds per case. Values are multiples of realtime. Higher is faster.
All rows except Owner four tools include REC and monitoring.

| Workload | M27 first | M28 second | M28 first | M27 second |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools | 119.10 | 118.69 | 120.32 | 120.41 |
| Eight-track worst | 45.86 | 45.50 | 45.85 | 45.99 |
| Granular, 32 voices | 29.16 | 28.78 | 29.01 | 29.13 |
| Granular, Motion, full FX | 27.14 | 26.13 | 27.61 | 27.55 |
| Voice, Ladder, Motion, full FX | 30.03 | 29.89 | 30.03 | 29.99 |
| CC0 pack, Motion, full FX | 54.37 | 52.84 | 54.20 | 55.01 |
| Eight arpeggiators, Voice, Ladder, Motion, full FX | — | 29.56 | 29.81 | — |

[First pair, M27](../../build/final-before.log) · [M28](../../build/final-after.log) ·
[Reverse pair, M28](../../build/reverse-after.log) · [M27](../../build/reverse-before.log)

The existing eight-track case ran 0.3–0.8% slower in these pairs. The pack
case ran 1.5–2.8% slower. The 3.7% drop for Granular with full FX in
the first pair disappeared in the second. Other test processes were active
on this desktop, so small differences warrant rechecking on the handheld.

The new test repeats four-note seventh chords on eight tracks at 240 BPM,
1/32T, 100% gate. It triggered 30,720 notes in 20 seconds. All 3,750
blocks reached the 32-voice limit. No block exceeded the cap and the
recording writer reported zero drops. The test checks finite, bounded
output as well.

In a separate [12-second desktop run](../../build/live.log) the release
app played [eight Voice and Ladder tracks](../../build/live/songs/demo.tfly)
with sends and jam REC using SDL dummy audio and video, 48 kHz, stereo,
256-frame buffers and normal priority. The first ten seconds had a
0.191 ms median and 0.258 ms p95 callback. Overall maximum was 0.524 ms
with zero deadline misses, skipped callbacks or recording drops across
576,512 frames. This run used a fake MIDI glob.

## Screenshots

These links point to local, ignored build output. `make ui-test` regenerates
the PNGs. The editor and both lists have dedicated layouts at each size.

| View | NORMAL 1024×768 | SMALL 640×480 |
| --- | --- | --- |
| Simple SOUND | [PNG](../../build/arpeg-sound.png) | [PNG](../../build/small-arpeg-sound.png) |
| Advanced Source | [PNG](../../build/arpeg-source.png) | [PNG](../../build/small-arpeg-source.png) |
| Editor | [PNG](../../build/arpeg-editor.png) | [PNG](../../build/small-arpeg-editor.png) |
| Mode list | [PNG](../../build/arpeg-mode.png) | [PNG](../../build/small-arpeg-mode.png) |
| Rate list | [PNG](../../build/arpeg-rate.png) | [PNG](../../build/small-arpeg-rate.png) |
| Help | [PNG](../../build/arpeg-help.png) | [PNG](../../build/small-arpeg-help.png) |
| PLAY pad values | [PNG](../../build/arpeg-play.png) | [PNG](../../build/small-arpeg-play.png) |

## Open device checks

No handheld, physical audio input or output, real MIDI port or FP-60X was
used. The AArch64 binaries were inspected only. I checked the rendered
samples and reviewed the screenshots, but did no listening test.

1. Run the AArch64 benchmark and record a dense eight-track performance
   on Brick Pro. Compare audio CPU with the prior ~33% of one core,
   maximum callback with 2.55 ms, overruns with zero and UI with 7–16%.
   Check memory and callback peaks through an eight-track scene fade.
2. Play overlapping chords on the FP-60X. Check pedal-down activation,
   rapid chord replacement, Thru, latency, Stop and scene cuts and fades.
   Listen for doubled notes and sustained notes after release.
3. Check right-stick dead zone, rate boundaries, return to centre and
   the D-pad equivalent. Check the thin scaled Advanced Source text on
   the SMALL screen and the PLAY readout in motion.
4. Listen to the three presets, short gates on slices and kit hits,
   dense Chord voicings under steals and tails through scene fades.
