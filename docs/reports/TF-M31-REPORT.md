<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M31 · Auto-sample a MIDI keyboard

2026-12-14 · `tf-m31` · baseline `d3fe6e5`

**SAMPLE → RECORD → Select + X** opens AUTO-SAMPLE in Simple and Advanced.
The simulated piano produced 30 keys × 3 velocities. Playback uses one
SAMPLE voice per note. All 12 previous masters and 38 stems matched the
baseline byte for byte. Physical FP-60X capture, listening and handheld
performance remain unverified.

## Controls and workflow

1. Stop playback, choose a sound on the keyboard and open **Menu → Input**.
   Press **Select + X**, or up from Record and **A** on Auto-Sample.
   Monitoring switches off. **Y** opens help.
2. Verify MIDI Out and Audio In. The initial selection prefers an ALSA
   card ID matching part of an SDL input name, then an external input.
   Recheck Audio In after changing MIDI Out. The selected capture device
   uses the regular input preference. The MIDI selection and run settings
   are local to this session. The receiver defaults to channel 1.
3. Up/down moves between rows. Left/right adjusts values. **A** opens
   lists for devices, channel and keys. Left/right jumps through a list,
   **A** accepts and **B** cancels. Key lists jump by octaves.
4. Choose the range, step (3, 4 or 6 semitones), velocity set (90,
   55/115 or 40/80/120), hold (0.5–10 s), tail (0–5 s) and optional
   sustain loop. Both endpoints are sampled, including a shorter last
   interval. **A** on Name reuses the sample keyboard. **X** erases and
   **Start** accepts. Names must be unique in the instrument folder.
5. **Start** in setup or **A** on the last row begins. A0–C8 by threes
   at 3 s hold and 1.5 s tail defaults to one layer, about 139 seconds
   and 24.7 MiB. Three layers take about 416 seconds and 74.2 MiB.
   Estimates include the minimum quiet wait and PCM, excluding file
   headers, additional silence waits, latency and save time.
6. The progress view shows both input levels, the take number, key,
   velocity, phase, estimated time remaining and total size. **B** sends
   note-off if held, releases sustain, sends All Notes Off and discards
   the entire run. Normal shutdown joins the sampler before the MIDI
   writer stops. Unplug and write failure trigger best-effort cleanup.
   A physically lost MIDI link cannot deliver a release.
7. After saving, choose **SOUND → Preset → INSTRUMENTS**, or Advanced
   **Patch → Type → A → X**. The run leaves the song unchanged.
   **Y** in SOUND or **Select + A** on Patch saves a My Sound variation.
   Choose internal playback to hear it. LOOP keeps its single-WAV picker.

## Files and design

| Files | Change |
| --- | --- |
| `src/engine/auto_sample.h`, `auto_sample.c` | Plan, time and memory bounds, capture sequence with replaceable MIDI and audio endpoints, trim, loops, shared level and staged writes |
| `src/engine/audio_io.h`, `capture.c` | Optional single-producer stereo PCM16 ring tapped from the raw SDL input |
| `src/platform/devices.h`, `midi_writer.c` | Worker request and acknowledgement, exclusive output on the chosen port, immediate MIDI through the existing writer and wire ledger |
| `src/engine/engine.h`, `maps.c`, `wav.c`, `src/main.c` | Folder identity, bounded manifest and WAV loader, startup and CLI discovery, ownership, missing media reporting |
| `src/engine/sample.c`, `engine.c`, `loop.c`, `src/platform/queue.h` | Resolve key, velocity, sample rate and loop once at note start, isolate LOOP, publish new map pointers to audio |
| `src/engine/song.c`, `presets.c`, `presets.h` | Song and scene reference, old-reader fallback, reservation rules, INSTRUMENTS category |
| `src/ui/auto_sample.c`, `ui.h`, `sampler.c`, `record.c` | Setup, pairing, input lists, worker lifetime and capture disconnect handling |
| `src/ui/editor.c`, `simple.c`, `library.c`, `my_sounds.c` | Preset and quick cycling, fixed map controls, missing warning, recording isolation, versioned My Sounds reader and writer |
| `src/ui/draw.c`, `small.h`, `README.md` | Both layouts, hints, help, [Sample your keyboard](../../README.md#sample-your-keyboard) and format documentation |
| `Makefile`, `tests/auto_sample.c`, `budget.c`, `midi_device.c`, `ui.c`, `screens.py` | Fake piano, bank, render and storage tests, new budget pass, PTY failures, gamepad integration and screenshots |

The worker consumes a 16,384-frame ring at the 48 kHz capture clock.
Attaching and detaching the ring uses the SDL capture device lock outside
callbacks. The worker waits for 125 ms continuously below a raw peak of
105 PCM units, with an eight-second timeout. It measures onset against
three times the quiet peak plus 12 units, allowing up to 500 ms latency.
It keeps or pads 5 ms before onset, times note-off from the attack request
and includes the measured input delay in the capture end. The ordinary
input gain, channel mode and threshold do not affect this stereo pass.
The loudest absolute value across all channels and takes scales to 29,000.
This preserves the recorded velocity differences. Digital gain cannot
repair source clipping or recover detail below the PCM16 noise floor.

The optional loop starts at 40% of hold and spans about 45% of hold,
rounded to whole nominal pitch cycles. Playback crossfades into the loop
pre-roll for up to 20 ms. This is intended for steady, tuned sources.
Leave it off for piano. The SAMPLE envelope handles key release.

The worker owns a separate command mailbox. The MIDI writer keeps the
chosen port open, defers to the sampler for that port and discards song
packets for it during capture. It acknowledges completed transmissions,
including retries for partial writes. It refreshes routing afterwards.
The existing audio producer ring retains one producer. Capture stalls,
overruns and device loss abort the run. The capture worker handles
allocation and disk writes. Render only receives immutable map pointers
through the command queue. No new locks, heap operations or disk access
were added to the render path.

## Storage and compatibility

- The data folder's `instruments/<name>/` contains `manifest` and
  `KKK-VVV.wav` files. Names use 1–12 uppercase letters, digits, spaces
  and dashes without edge spaces. A run accumulates PCM in memory, writes
  a private `.take-*` directory, closes all files and renames it into
  place. Existing names are refused. Interrupted power can leave a hidden
  directory. The loader ignores it. This is an atomic publication step,
  without a power-loss durability guarantee.
- The manifest starts with `TFMAP 1`, then key and layer counts, then
  decimal rows of key, velocity, start frame and exclusive end frame.
  Zero/zero means no loop. Keys strictly increase and all rows share the
  same ascending velocity set. Filenames are derived from those numbers.
  The reader checks bounds, regular files, complete records, WAV validity
  and loop ranges. A bad region rejects the folder. Limits are 8 KiB per
  manifest, 8 MiB per WAV, 44 roots × 3 layers, 32 folders and 128 MiB
  total decoded map PCM. The same startup scan serves offline rendering.
- The nearest recorded key and velocity win, with midpoint ties going up.
  The engine converts its 0–100 level to 0–127 for layer switching.
  Outer keys extend to the MIDI limits. The existing 32-voice sequencer
  budget is unchanged. Map selection uses no library or pack slots.
  Ordinary four-zone patches, slices and the optional CC0 bank keep their
  playback rules. Patch can change tone, envelope and tracking. Selecting
  a different engine clears the named map.
- The v7/v8 song writer emits a Triangle fallback plus an optional
  `#tf-map NAME scene instrument` after any extended sound settings.
  Spaces become underscores. Scene −1 is the song. Earlier builds play
  Triangle and lose the reference if they re-save. Current builds warn
  on load, mark affected tiles and keep the reference even while missing.
  Only the sounding voice substitutes Triangle. Restore the folder and
  restart. CLI renders warn on stderr.
- Folder-based saved sounds use `TFSOUND 2` and one `folder NAME` line
  after `slices 0`. The name here retains spaces. Existing sounds keep
  version 1, including the original four sample identity records when
  applicable. Both versions load. My Sounds rename and delete affect
  only the saved preset. Songs depend directly on the instrument folder.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed. The sanitizer suite ran in an isolated copy under `build/`.
  After adding finer progress counters I reran the
  [auto-sampler under ASan and UBSan](../../build/san-auto.log).
  Goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316` and owner `8f244947`.
- The fake piano synthesises pitch, velocity, decay, release, noise and
  variable latency. Tests cover quiet waits, missing notes, all 90 takes,
  pre-roll, common gain ratios, loop and one-shot settings, all 128 keys
  × 101 engine levels, audible stems through loop wraps, no bleed to T2,
  cancellation, input and output loss, incomplete WAV sets, malformed
  manifests, symlinks, scenes, missing fallback, My Sounds and slot isolation.
- [make ui-test](../../build/ui-final.log) and
  [make sanitize-ui](../../build/sanitize-ui.log) passed. Gamepad tests use
  dummy SDL, paused capture with injected blocks and a fake output file.
  They check exact MIDI bytes for cancel, success and input disconnect,
  immediate publication, the picker, My Sounds and missing state.
  The PTY test checks short writes, EAGAIN and ENODEV on note-off with
  emergency cleanup. Existing screenshot hashes passed.
- [Whole-song comparison](../../build/compare.log) used the original and
  final desktop binaries with the same shipped samples. `cmp` matched
  12 masters and 38 stems across all four shipped songs, both fixtures
  and generated BRICKSYNTH v1–6 songs. Demo SHA-256 was
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
- [CLI test](../../build/cli.log) used a separate data path and a generated
  folder from the UI run. Installed and restored master and T1 samples
  matched. The missing render warned and matched the old reader's fallback.
  Both differed from the installed audio. Six malformed map tags failed.
  A [12-second desktop dummy run](../../build/cli/live.log) with that
  single-track song and jam REC had P95 0.031 ms for the first ten
  seconds, 0.252 ms maximum, zero deadline misses and zero REC drops.

## Desktop performance

Native GCC 15.2.0, Intel Core Ultra 9 285HX, CPUs 2 and 4,
`-O3 -fno-math-errno -ffp-contract=off`. The table shows multiples of
realtime over 20 seconds in 256-frame blocks. The two pairs ran in
opposite order. Other verification work overlapped part of the first pair.
The eight-track stress rows include REC and monitor.

| Workload | [Before](../../build/before1.log) | [After](../../build/after1.log) | [Repeat before](../../build/before2.log) | [Repeat after](../../build/after2.log) |
| --- | ---: | ---: | ---: | ---: |
| Owner as saved | 120.38 | 117.63 | 120.11 | 118.49 |
| Eight heavy tracks | 45.52 | 45.71 | 45.75 | 45.74 |
| Same with 32 Granular | 29.07 | 29.25 | 29.33 | 29.45 |
| Full FX, Motion, 32 Granular | 26.84 | 27.35 | 27.40 | 27.56 |
| Eight arpeggiators, Ladder, full FX, Motion, 32 Voice | 29.81 | 29.71 | 29.86 | 29.73 |
| Owner FADE, FX and ramp | 53.92 | 54.57 | 53.87 | 54.71 |
| Eight tracks, 90-region stereo piano, full FX and Motion | — | 55.56 | — | 56.69 |

Eight heavy tracks took 0.4393 → 0.4376 s and 0.4372 → 0.4373 s,
with 3,650 full blocks and 5,263 notes each time. The owner fixture lost
2.3% and 1.3% throughput in these runs. The ordinary SAMPLE cost measured
8.28 → 8.16 and 8.13 → 8.25 ns per voice per sample. The synthetic piano
took 0.3600 and 0.3528 seconds, about 1.8% of playback time, with 7,067
triggers and 32 active voices in 3,735 of 3,750 blocks. All budget REC
passes had zero drops. These are desktop wall times.

## Builds

[ELF inspection](../../build/elf.log) found only SDL2, libm and libc
directly linked by the apps. The standalone benchmark uses libm,
libpthread and libc. No new shared libraries.

| Command | Target | Bytes | Warnings | Highest glibc |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE | 829,264 | 0 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE | 877,840 | 0 | 2.29 |
| [make budget-aarch64](../../build/arm-budget.log) | AArch64 Cortex-A53 | 338,912 | 0 | 2.29 |

## Screenshots

`make ui-test` regenerates both sizes. The setup image uses a simulated
Roland label. The input picker shows the dummy SDL driver.

| View | NORMAL | SMALL |
| --- | --- | --- |
| Record shortcut | [1024×768](../../build/auto-row.png) | [640×480](../../build/small-auto-row.png) |
| Range and devices | [1024×768](../../build/auto-setup.png) | [640×480](../../build/small-auto-setup.png) |
| Layers and timing | [1024×768](../../build/auto-timing.png) | [640×480](../../build/small-auto-timing.png) |
| MIDI port | [1024×768](../../build/auto-ports.png) | [640×480](../../build/small-auto-ports.png) |
| Audio input | [1024×768](../../build/auto-input.png) | [640×480](../../build/small-auto-input.png) |
| Channel | [1024×768](../../build/auto-channel.png) | [640×480](../../build/small-auto-channel.png) |
| Key list | [1024×768](../../build/auto-keys.png) | [640×480](../../build/small-auto-keys.png) |
| Name | [1024×768](../../build/auto-name.png) | [640×480](../../build/small-auto-name.png) |
| Help | [1024×768](../../build/auto-help.png) | [640×480](../../build/small-auto-help.png) |
| Capture | [1024×768](../../build/auto-progress.png) | [640×480](../../build/small-auto-progress.png) |
| Instruments | [1024×768](../../build/auto-picker.png) | [640×480](../../build/small-auto-picker.png) |
| My Sounds | [1024×768](../../build/auto-sound.png) | [640×480](../../build/small-auto-sound.png) |
| Missing folder | [1024×768](../../build/auto-missing.png) | [640×480](../../build/small-auto-missing.png) |

## Device checks for the orchestrator

1. Confirm PIANO.0 selects Roland Digital Piano, USB Audio on Brick.
   Check SDL conversion from the FP-60X's 44.1 kHz USB stream, the raw
   meter, quietest attacks at velocity 40 and final gain. Start with C4–C5.
2. With headphones, listen for trimmed transients, noise, decay and layer
   balance. Try a sustained source for loop seams and tuning. Cancel a
   held note and check releases, then disconnect and reconnect each link.
3. Measure free RAM, SD save time, cold load and export with a full
   three-layer piano. Run eight tracks with REC on the device and compare
   against the prior targets of about 33% of a core for audio, 2.55 ms
   maximum callback, zero overruns and 7–16% UI CPU.

I used no handheld, real MIDI or audio hardware, or external storage.
I did not execute ARM binaries, audition the audio, test power loss or
install the optional CC0 pack. The setup code, launcher, bindings,
realtime request, default capture open path and `proto/` are unchanged.
Changes are uncommitted in `tf-m31`. Logs, binaries, generated audio
and PNGs are local ignored build outputs.
