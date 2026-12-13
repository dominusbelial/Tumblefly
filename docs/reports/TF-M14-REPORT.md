<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M14 built-in microphone

Implemented on `tf-m14` from `6582767`. **AUTO saves a left-only Brick
take as a one-channel 48 kHz PCM16 WAV.** Monitoring starts off. The
launcher tries 10/31 on MIC1 for the duration of the app. That setting
needs a listening and clipping check on the Brick.

All three required suites passed. Both release builds compiled without
warnings. All four shipped master WAVs and both fixtures matched the
starting revision byte for byte. No handheld, real mixer, sound device
or external storage was accessed.

## INPUT controls

Open **Menu → Input** from Simple or Advanced. Up/down wraps through
the rows. Left/right changes a value. A advances or toggles except on
Device and Auto Level.

| Control | Operation |
| --- | --- |
| Device | Left/right selects an SDL input. A rescans. The built-in codec reads BUILT-IN MIC. USB inputs keep their names. |
| Monitor | Off on startup, device change and disconnect. On the built-in mic, enabling it displays **SPEAKER FEEDS THE MIC: USE HEADPHONES** in the hint bar. |
| Monitor Gain | 0–200% in steps of 5, initially 75%. Affects the monitor mix and jam WAV. |
| Channel Mode | AUTO, LEFT, RIGHT, STEREO. M beside L or R marks mono. Two bars show stereo. |
| Input Gain | −24 to +12 dB in 1 dB steps, initially 0. Applies to the take, start threshold, meter and monitor. |
| Auto Level | A measures three seconds. Make the loudest expected sound. X cancels. The result appears below the rows and in Input Gain. |
| Duck Song on Mic | On by default. Reduces the engine output by 12 dB while taking a built-in mic sample. |
| Start Level / Count In / Max Length | 0–100%, 0–8 beats, 1–30 seconds. Count first, then wait for a selected channel to cross the threshold. Zero disables either wait. |
| MIDI Channel / Note Grid / Note Take | Omni or 1–16, Off or 1/16 or 1/8, Until Stop or 1–16 bars. |
| X / Y | X arms, finishes early or rescans if disconnected. Y reopens the latest take. |
| Start / B | Play or stop the song independently. B backs out of the editor or INPUT. |
| Sample editor | Up/down selects a row. Left/right trims, normalises or slices. Hold Select for fine trim. A saves a new result. |

## Signal path and settings

- The capture callback stores raw stereo PCM as before. Each channel
  counts as active from magnitude 104 of 32767 (about −50 dBFS), above
  the reported idle right-channel peak of 50. The live meter and monitor
  hold activity for 250 ms to bridge brief pauses. AUTO uses one channel
  only when exactly one is active. Both active or both quiet gives stereo.
- After CAP_DONE the UI scans the **entire take** before gain, so even
  non-overlapping left and right sounds preserve stereo. Forced sides
  ignore the other channel. The UI applies gain with saturation, compacts
  mono in place and tries to shrink unused capacity before publishing
  immutable PCM. The waveform, trim, normalisation, slices and WAV writer
  preserve the channel count. The engine's existing mono path feeds both
  sides at centre pan. The live monitor also routes a mono side to both ears.
- CLIP holds for 1.2 seconds on a selected raw full-scale peak or software
  overload. Lowering software gain cannot recover analogue clipping.
  Auto Level borrows the take buffer for exactly 144,000 frames (576,000
  bytes), bypassing count-in, threshold and ducking. It measures raw
  selected peaks, rounds the gain needed for −6 dBFS to the nearest dB
  and clamps to the allowed range. Quiet input, cancellation and unplug
  keep the previous gain. No sample slot is consumed.
- Ducking starts after capture progress begins. The output thread ramps
  down and back over 256 frames each (5.33 ms at 48 kHz), before adding
  monitor audio. Keys, live instruments and the song share that engine
  mix. Concurrent jam REC captures the resulting output. The input file
  itself receives only Input Gain. The callback paths add no allocation,
  locks or file operations.
- `settings.cfg` stores `input_mode` (0–3 in display order), `input_db`
  (including the Auto Level result) and `mic_duck` (0/1). Missing or
  invalid values retain defaults 0, 0 and 1. The old `gain` and `channel`
  keys remain monitor percentage and MIDI channel. Monitor on/off is
  temporary. The raw SDL name remains the preference for reconnects.
- The case-insensitive name table matches SUNXI, codec and explicit
  card-zero identifiers such as hw:0, card 0, CARD=0 and pcmC0D.
  USB names take priority, including USB Audio CODEC. SDL list position
  alone cannot establish ALSA card identity. An opaque name without any
  identifier may need another table entry after device testing.

## Mixer handling

The launcher keeps its CPU and stay-awake code. When `amixer` is available
it reads card 0's `MIC1 gain volume` with cget. A successful single integer
read installs an exit trap and enables cset to 10. This backs off eight
steps from the reported clipping point of 18/31, leaving room for nearby
speech. The gain per step and actual headroom are unmeasured. Missing
tools, failed reads, malformed values and failed writes do not prevent
launch. The exit trap attempts restoration even after an app error.
HUP, INT and TERM request shell exit. SIGKILL, power loss or a failed
restore can leave the control changed. There is no ALSA library dependency.

## Verification and screenshots

| Check | Evidence |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed, including ASan and UBSan. Synthetic left, right, stereo, silence, threshold boundary, separated peaks, all forced modes, gain, saturation, auto target and cap, selected-side threshold, monitor, duck on/off and release. Saved mono was reloaded and rendered with nonzero equal L/R samples at centre pan. |
| [make ui-test](../../build/ui.log) and [sanitised UI](../../build/ui-asan.log) | Passed with SDL dummy drivers, virtual pad and local MIDI FIFO. The test injects the codec name and PCM into a paused dummy input. It checks default monitor, warning, exact measurement length, +6 dB from a 0.25 peak, clipping, settings reload, duck toggle, mono waveform, edit and unplug. Python wave independently read the [edited WAV](../../build/ui-fixture/samples/03.wav) as 47,520 mono frames at 48 kHz. |
| [Mixer tests](../../build/mixer.log) | `sh -n app/launch.sh` passed. A private PATH, fake amixer and stub app verified save, set during execution and restoration after exit, including original zero, missing control, malformed multi-value output, failed writes and absent amixer. Both system paths in the launcher copy were redirected to the fixture. |
| [Whole-song comparison](../../build/identity.log) | Desktop 48 kHz PCM16 exports including headers passed cmp and SHA-256 for Demo, Sounds, Tools, Motion, Prism Drift and owner-4tools. Existing PCM hashes remain c29d9a0b, d8ff59a9, 63078316 and host owner 8f244947. |
| [30-second desktop run](../../build/live.log) | Owner song, dummy audio/video, local MIDI glob, jam REC and normal priority. 1,485,312 frames, P50 0.071–0.074 ms, P95 0.132–0.135 ms, maximum 0.308 ms. Zero overruns, skipped timing entries or REC drops. Dummy pacing differs from a physical clock. |

The 1024 × 768 software-rendered PNGs in ignored `build/` regenerate
with `make ui-test`. See [listening](../../build/mic-listen.png),
[mono and gain result](../../build/mic-level.png),
[monitor warning](../../build/mic-warning.png),
[clip indication](../../build/mic-clip.png) and
[stereo input](../../build/input.png).

## Performance

[Three alternating runs](../../build/medians.log) of the original and
final host binaries used CPUs 2 and 4 and the release flags. Every
median throughput change was under 1%. The saved eight-track owner
song went from 121.74× to 121.45×. Preview during REC went from 112.71×
to 112.86×. Motion with Granular, monitoring and REC went from 29.89×
to 29.81×. These are workstation measurements. The monitor benchmark
uses synthetic stereo and does not time the post-take conversion.
The first standalone baseline invocation lacked the recording fixture
directory. Creating it as in the Makefile resolved that setup error.

The following is the release `make test` output from the unchanged
[tests/budget.c](../../tests/budget.c). Each timed song uses 256-frame
blocks. The legacy demo label means Prism Drift.

```text
owner 4 tools 20s in 0.164525s = 121.56x realtime, 1326 notes
stopped 20s in 0.000054s = 367694.42x realtime, 0 notes
Owner + REC, preview off (0 drops) 20s in 0.161690s = 123.69x realtime
Owner + REC, preview T2 (0 drops) 20s in 0.177457s = 112.70x realtime
Sine       1.04 ns/voice/sample
Pulse      4.75 ns/voice/sample
Saw        4.46 ns/voice/sample
Triangle   4.50 ns/voice/sample
Noise      4.70 ns/voice/sample
FM         1.42 ns/voice/sample
Sample     7.37 ns/voice/sample
Pluck      8.30 ns/voice/sample
Drum       14.85 ns/voice/sample
Wavetable  1.05 ns/voice/sample
Supersaw   13.04 ns/voice/sample
Organ      11.82 ns/voice/sample
Mallet     7.67 ns/voice/sample
Granular   19.30 ns/voice/sample
demo 20s in 0.1520s = 131.62x realtime, 0 full blocks, 486 notes
worst 20s in 0.3270s = 61.16x realtime, 3638 full blocks, 2602 notes
worst + REC + monitor (0 drops) 20s in 0.3302s = 60.57x realtime, 3638 full blocks, 2602 notes
8-track worst + REC + monitor (0 drops) 20s in 0.4463s = 44.82x realtime, 3650 full blocks, 5263 notes
3-track worst + REC + monitor (0 drops) 20s in 0.2562s = 78.06x realtime, 3638 full blocks, 2024 notes
Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6553s = 30.52x realtime, 3650 full blocks, 5263 notes
New sources + Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6580s = 30.40x realtime, 3747 full blocks, 20090 notes
Motion + Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6724s = 29.75x realtime, 3735 full blocks, 7067 notes
```

The [UI counter](../../build/ui.log) measured 343 peak drawing calls and
1,084.2 µs/frame for eight-track PLAY, 247 and 719.5 µs for four tracks.
The playing picker peaked at 88 calls and averaged 284.0 µs/frame.

## Builds

[ELF inspection](../../build/elf.log) shows exactly `libSDL2-2.0.so.0`,
`libm.so.6` and `libc.so.6` as direct dependencies on both targets.
The ARM build retains `-mcpu=cortex-a53` and meets the glibc 2.31 ceiling.

| Command | ELF | Bytes | Highest glibc | Warnings |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 | 388,704 | 2.29 | 0 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 428,464 | 2.29 | 0 |

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/audio_io.h`, `src/engine/capture.c` | Channel and gain configuration, live activity, post-take conversion, peak measurement, monitor, duck ramp and channel-aware editing. |
| `src/engine/wav.c` | Channel count, block alignment, byte rate and payload size for mono and stereo samples. Master exports remain stereo. |
| `src/platform/devices.h`, `src/platform/devices.c` | Table for identifying the built-in input. |
| `src/ui/ui.h`, `src/ui/record.c` | INPUT rows, meter, calibration state, settings defaults, parsing and saving. |
| `src/ui/sampler.c` | Device configuration, gain controls, calibration lifetime, warning, clip hold, completion, buffer resizing and waveform. |
| `src/ui/draw.c` | Device label, meter channels, M badge, clip, listening and duck status, compact rows and gamepad hints. |
| `app/launch.sh`, `tests/mixer.sh`, `Makefile` | Temporary MIC1 gain and isolated launcher test in both engine suites. |
| `tests/record.c`, `tests/ui.c`, `tests/screens.py` | Audio, WAV, controller, settings and disconnect checks, plus four PNGs. |
| `README.md`, this report | Sampling instructions, mixer behaviour, evidence and device follow-up. |

The setup wizard, app priority code, button map, assets, song format,
benchmark source and `proto/` are unchanged.

## Device checklist for the orchestrator

1. Note MIC1 before launch, confirm 10 while running and the old value
   after a normal quit. Check the exact SDL name, BUILT-IN MIC label
   and Monitor off with no USB device.
2. Try nearby speech and a loud transient. Check M and L, CLIP, Auto
   Level and playback on headphones. Verify that 10/31 provides useful
   headroom. Trim, normalise, slice, save and reload.
3. With headphones connected, enable Monitor and check the warning,
   centre image and latency. Turn Monitor off before unplugging them.
   Compare speaker bleed with duck on/off, count-in, threshold, early
   stop and a simultaneous jam recording.
4. Switch to USB stereo, unplug during capture, reconnect and rescan.
   Verify the partial take, monitor shutoff, preferences and real-time
   performance with the eight-track song.

ARM execution, physical controls, actual SDL/ALSA enumeration and
mixer output, clipping margin, feedback, acoustic bleed, listening
quality and handheld CPU/latency remain unverified.

Changes remain uncommitted in this worktree. Git could not create
`index.lock` while staging because the worktree metadata is read-only.
