<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M22 · MIDI output

2026-12-13 · `tf-m22` · baseline `90b64bf`

**Ready for a Brick and FP-60X test.** The desktop app played a fake duplex piano and released all 21 notes on exit. All 50 existing master and stem comparisons matched byte for byte. The physical piano, ALSA driver, handheld timing and USB latency remain unverified. The owner fixture had a small desktop throughput loss, detailed below.

[Brick ZIP with separate test song](../../build/TF-M22-Brick.zip) · [Brick build](../../build/Tumblefly/tumblefly) · [Desktop build](../../build/desktop/tumblefly) · [Test song](../../build/FP-60X.tfly) · [Controls](../../README.md#play-an-external-instrument)

## First play

1. Open Advanced **Song**, select a track with notes and press **Select + X** for [MIDI OUT](../../build/midi-out.png). Simple mode keeps its existing controls.
2. Press **A** on [Device](../../build/midi-devices.png) and select **PIANO.0**. The owner reports ALSA card `Piano`, `/dev/snd/midiC1D0`, USB `0582:029c`, full speed. The device picker shows the card ID, port and node. **X** requests a rescan, with automatic scans every second.
3. Select **Both**, [channel 1](../../build/midi-channel.png) and [GM program](../../build/midi-program.png) 1 or Keep. Leave MIDI Thru off. **Start** plays and stops. Compare Both and MIDI. The optional test song uses Both on T1, C–E–G–C at increasing velocity, then a held C major chord. Stop midway through that chord to check release.
4. Use **up/down** for rows, **left/right** for changes and **L/R** for tracks. **A** opens lists, toggles switches or zeros Delay. Lists use **up/down** for singles, **left/right** for jumps, **A** to accept and **B / Menu** to cancel. **Y** opens [help](../../build/midi-help.png). **B / Menu** returns to Song.
5. Check whether the device receives CC7, CC10 and GM programs on the selected channel. Try Thru only with a safe return path. With a sustained key, change tracks, release the key and lift the pedal. Check stop, mute, disable, source change, switch to Internal, unplug and reconnect. If a disconnected receiver holds a note, use its local reset.

## Design and scope

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `song.c` | Per-track route, song clock, defaults, validation and optional v7/v8 records |
| `src/engine/midi_out.h`, `midi_out.c` | Timestamped packets, channel ownership, voice and pedal tracking, configuration changes, clock and reconnect handling |
| `src/engine/engine.c`, `bus.c` | Observe final notes at render boundaries, live events, stops and tails. Silence MIDI-only dry audio before mixing and sends, including both sides of a scene fade |
| `src/platform/queue.h`, `app.c` | Audio-owned producer, callback time anchor, exit handling and final stop |
| `src/platform/devices.h`, `devices.c`, `midi_writer.c` | Output worker alongside the input reader, card matching, hot-plug, per-device deadlines, actual transmitted note counts and emergency cleanup |
| `src/ui/ui.h`, `editor.c`, `draw.c`, `record.c` | Advanced overlay, pickers, contextual hints, help, port status, delay preferences and session Thru |
| `tests/midi_out.c`, `midi_device.c`, `ui.c`, `screens.py`, `Makefile` | Engine, duplex PTY, fault injection, gamepad tests, builds and PNGs |
| `README.md` | Setup, musical behavior, file records and limitations |

**Music.** Each real sequencer lane remembers its last sounding serial and key. After the generators and tracker have run, changes emit the old note-off before a new attack. Gates, cuts, harmony, arpeggios, retriggers, voice stealing and sample endings follow the internal voice lifecycle. Attacks replaced before a single rendered frame produce no packet. The 20-second owner run had 1,326 internal starts and 1,322 paired wire notes. MIDI-only still runs voice state and DSP to preserve allocation and timing. It removes the dry audio contribution. Both retains the ordinary signal path. Internal FX tails can ring after changing routes. REC, tape and exported audio contain only the internal mix. Export never opens a device.

**Live input.** Live Keys and input events keep their original destinations even for a press and release inside one callback. MIDI Thru defaults off each session and suppresses all incoming note and pedal forwarding. When enabled, it passes note velocity and binary sustain (CC64, 0 or 127) to the routed track. Pads and sequenced notes work without Thru. CC7 follows track volume and CC10 follows patch Pan, with the latest instrument taking precedence. Program Keep skips program change. Named sounds are General MIDI suggestions, with no Roland bank selection.

**Boundaries.** A device/channel has one owner because program, sustain and All Notes Off are channel-wide. A lower numbered enabled track wins a conflict. Routes apply song-wide across TF-M19 scenes. A transition releases the previous MIDI notes and uses the incoming scene, even during an internal crossfade. Private browsing engines and the outgoing scene never produce duplicate streams. [LOOP](../../build/midi-loop.png) has no notes and always remains audio-only. TF-M21 follow-up belongs at the integer key conversion in `midi_out_span`. Output is 12-TET only. No outgoing pitch bends, continuous slide conversion or microtonal channel allocation. Input bend and tuning math are unchanged.

**Timing.** The callback reuses its SDL performance counter sample. The audio thread adds the sample offset and queues packets through a fixed 1,024-entry single-producer/single-consumer ring. No new render-time system calls, locks or allocation. The writer schedules each port separately with room for 512 pending packets per port. Default scheduling is 5 ms after the corresponding callback-relative frame. Per-device Delay adds −5 to +100 ms, persisted locally under `midi_delay` in `settings.cfg`. Start and Stop bracket the optional unswung 24 PPQN master tick stream once per routed device, including when multiple tracks use different channels there.

**Devices and failures.** The existing input reader keeps `O_RDONLY | O_NONBLOCK`. The writer opens the same path independently with `O_WRONLY | O_NONBLOCK | O_CLOEXEC`. A PTY allowed both at once. Only enumerated paths can be opened. Up to 16 ports are matched by ALSA card ID and device number from `/proc/asound/cards`, with a raw node name fallback. Duplicate or changing card IDs may require reselection. Reconnecting a device requests a refresh only for that device. A hard write error, poll hangup or 50 ms without completing a blocked packet triggers cleanup and rescan. Short writes resume at the unsent byte. A queue overflow bypasses the ring, discards stale work, releases transmitted notes and requests fresh state.

**Stops.** Stop, restart, export, arrangement end, track disable, mute/solo exclusion, routing, source and scene changes release outstanding notes, lift sustain and send CC123. Normal exit stops the engine after audio shutdown and joins the writer. The writer tracks actual completed transmissions independently of future queued events. Disconnect, shutdown and fatal signal handling attempt cleanup from that ledger. Fatal handlers for HUP, ABRT, SEGV, ILL, FPE and BUS use lock-free integer state, nonblocking writes and `_exit`. The signal test used HUP. Delivery cannot be guaranteed after physical removal, a persistently blocked port, power loss or SIGKILL. The tests do not simulate an actual memory fault.

## Compatibility and evidence

- No format bump. Optional `#tf-midi Piano.0 0 2 1 1` means device, zero-based track, mode (0 Internal, 1 MIDI, 2 Both), channel 1–16 and GM program 0–128, with 0 for Keep. A dash denotes no port. `#tf-clock 1` enables clock. Untouched routes default to Internal, track number as channel, no port and Keep. Neutral settings write no tags. Duplicate or malformed records fail transactionally. Old readers ignore these comments and discard them on resave.
- [Before and after](../../build/compare.log) used the original and final Bullseye desktop executables, both shipped samples and whole-song PCM16 with stems. All 12 masters and 38 stems passed `cmp` across the four shipped songs, both fixtures and generated BRICKSYNTH 1–6 examples. Startup remained 102,857 frames. Existing hashes remained `c29d9a0b`, `d8ff59a9`, `63078316` and owner `8f244947`. Private songs and ARM PCM identity were not tested.
- [Route comparison](../../build/modes.log) used the test song. Both matched the old executable's master and T1 stem. MIDI-only produced exact silence on both files for 120,000 frames. [The engine test](../../tests/midi_out.c) also compared 20 seconds of owner stereo floats for Internal and Both.
- [make test](../../build/test-final.log), [make sanitize](../../build/sanitize-final.log), [make ui-test](../../build/ui-final.log) and [make sanitize-ui](../../build/sanitize-ui.log) passed. Engine ASan/UBSan ran from an isolated source copy under `build/san-final`. UI tests used dummy SDL drivers. No existing golden changed.
- [Duplex PTY](../../tests/midi_device.c) exercised actual reader and writer threads on a raw pseudo-terminal with a fake card list. It checked a short program write, EAGAIN, EPIPE and ENODEV injection, node removal and return, overflow panic, normal exit, HUP, no echo, enabled Thru, pedal and a 20 ms deadline. The engine test filled the producer queue and verified the panic request. The PTY test exercised the consumer's response separately.
- [Full application](../../build/live.log) ran seven seconds with dummy SDL and a PTY. It emitted 21 attacks, 21 releases, CC123, 280 clocks and one Start/Stop pair. The callback P95 was 0.028 ms, maximum 0.264 ms and zero deadline misses over 1,363 callbacks. Dummy driver pacing differs from the hardware clock.

| Clock test | Result |
| --- | --- |
| 60 simulated seconds each at 40, 91, 120, 137 and 300 BPM | 960, 2,184, 2,880, 3,288 and 7,200 ticks respectively. Every timestamp matched the expected sample within one frame despite swing. |
| [200 real-time PTY clocks](../../build/ui-final.log) at 250 BPM | Lateness from scheduled deadline to master read had P50 0.199 ms, P95 0.463 ms and maximum 1.969 ms. Includes receiver wakeup. Excludes USB and piano synthesis. |

## Desktop budget and builds

[Three alternating runs](../../build/medians.log) of `tests/budget.c` used native GCC 15.2, Intel Core Ultra 9 285HX, CPU affinity 2 and 4, `-O3 -fno-math-errno -ffp-contract=off`. Each row gives median multiples of real time, higher is faster. The original benchmark uses the default song routes without an attached writer. All recording cases reported zero drops. The eight-track heavy case kept 3,650 full blocks and 5,263 triggers. Owner throughput declined 1.7%, or 3.0% with REC. Moving the new fields in a [trial build](../../build/opt/opt.log) did not recover the owner difference.

| 20-second workload | Before × | After × |
| --- | ---: | ---: |
| Owner as saved | 119.68 | 117.65 |
| Owner + REC | 121.01 | 117.41 |
| Owner + REC + T2 preview | 112.49 | 108.93 |
| Prism Drift | 128.20 | 128.82 |
| Worst | 59.89 | 59.89 |
| Eight tracks + REC + monitor | 43.92 | 43.99 |
| Same with 32 granular voices | 29.65 | 29.43 |
| Motion + granular + full FX + REC + monitor | 27.34 | 27.51 |
| Eight stereo LOOP Stretch tracks | 156.46 | 157.78 |
| Owner CUT / FADE | 128.90 / 60.27 | 127.05 / 59.73 |
| Owner FADE with FX and ramp | 52.79 | 52.05 |

An [additional producer benchmark](../../build/budget-midi.log) on CPU 2 compared five warmed owner runs within the final binary. Median throughput was 120.15× unattached, 119.80× with the queue attached on Internal and 118.51× with eight Both tracks and clock. That adds about 1.1% render time for active output over attached Internal. The harness discarded packets each block, so writer CPU and device latency are excluded. The optimized UI draw test measured 731.5 µs/frame for the owner's four-tile PLAY view.

| Build | Architecture | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE | 602,384 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE | 643,984 | 2.29 |

Zero warnings. [ELF inspection](../../build/elf.log) shows only SDL2, libm and libc as direct dependencies. No new shared library. Links under `build/` refer to local ignored files. No physical sound device, handheld or external storage was accessed. Setup, launcher, button mappings, realtime request, capture code, shipped songs and `proto/` were left alone.

## Open device checks

- Can the Brick hold both raw MIDI opens on the FP-60X, including after a USB reconnect or a change in ALSA card number? Does the piano receive on the selected channel without a local echo?
- Which GM programs and pan/volume messages does the piano honor in its current mode? What Delay aligns Both on the actual speakers or headphones?
- Does the heavy eight-track REC run keep its callback budget and zero drops with USB traffic? Measure audio, UI and writer threads separately, including stopped power use, clock jitter and unplug during a chord.
