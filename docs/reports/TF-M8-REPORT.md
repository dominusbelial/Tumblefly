<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M8 add and remove tracks

Implemented in the `tf-m8` worktree from `3889847`. Changes are uncommitted.
The startup song opens with **T1–T3 and ADD TRACK**. Both whole-song
renders matched the starting revision byte for byte. The three-track
stress case reached **72.55× real time** with REC, monitoring and zero drops.
PLAY with full trails went from **6,779 to 842 SDL drawing calls per frame**.
All requested workstation checks passed. Device CPU and listening tests
remain open.

## Controls

| Where | How to use it |
| --- | --- |
| Simple PLAY | The D-pad moves between occupied cells of the 4 × 2 grid. Tracks stay in numerical order. Gaps close after removal. Up/down stays in the same column. |
| ADD TRACK | Press A to restore the lowest disabled number. Selection moves to that track with the hint **X SOURCE  Y SOUND**. From the startup song, press Right three times then A for T4. Once the top row is full, move Down from its first tile to reach the second row. ADD disappears at eight. |
| Remove | Select a track on PLAY, tap Menu, choose **Remove Track** and press A. The prompt says **KEEPS NOTES. ADD TRACK BRINGS IT BACK**. A confirms, B cancels. Removal is blocked on the last enabled track and the destination of an active take or sample capture. |
| Mute | A on a track keeps it running in sync. Its grey tile has no animation or meter. An empty enabled Tracker has a static IDLE tile with source and recording hints. Existing performance holds are unchanged. |
| Advanced | Song shows all eight columns, with disabled columns dimmed and labelled OFF. Select + Left opens Source. Choose a track with Left/Right, then Down from Source to **Track On/Off**. A + Left disables, A + Right enables. Entering a pitched note on Phrase also enables that track. |
| Recording and export | Keys and new MIDI notes require an enabled destination. An armed take retains its destination. Menu + Start toggles jam REC. Stems use real track numbers, so T3 and T8 export as `-T3.wav` and `-T8.wav`. |

## Song state and playback

Saves and autosaves use **TUMBLEFLY 4** with an optional-on-read
`enabled <mask>` record. Bit 0 is T1, bit 7 is T8. A mask of 7 enables
T1–T3. The reader rejects duplicate records and out-of-range masks,
including bits outside a four-level mix. Older builds that reject unknown
records need an older copy of the song.

Without this record, v1–v4 files enable Tumbler and Butterfly sources plus
Trackers with at least one linked pitched note on any lane. An unlinked
pattern, empty link, note-off or pad map alone does not qualify. The
shipped v3 demo stays unchanged and infers 7. Prism Drift infers 15.
An entirely empty legacy song opens on ADD TRACK. Simple New enables
the four-track starter. I chose a single enabled T1 for Advanced New.

Removing a track preserves its links, phrases, instruments, pads, mix and
generator settings. New blank slots use Soft Keys when a patch is available.
Existing assignments such as the demo's T4 Hat are retained. Randomise
skips disabled tracks and empty Trackers. Its seed remains song-wide.
Shared chains and patches remain reserved while a track is disabled.

The audio thread applies the new mask between blocks. A removed track
immediately loses its sequencer and live voices, generator state, meter,
modulation inputs, sends and stem. The bus carries its last stereo dry
value down to zero over 256 frames (5.33 ms at 48 kHz). Shared delay and room
tails can still decay. During playback a new track waits in silence until
tick zero of the next sixteenth, resets from the current seed and fades in
over 256 frames. Other tracks keep their clocks. The callback adds no heap
allocation or locks.

Disabled tracks contribute no generator simulation, voice processing,
track sends or dry audio. Fixed-size loops still check mask bits. Recorded
and live mute/solo ignore disabled bits. Row length, order wrap, tempo
commands and export planning follow enabled tracks. The WAV writer packs
only requested enabled channels before rate conversion.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed with host GCC 15.2, including ASan and UBSan. Tested v1–v4 inference, both v4 widths, explicit empty-on and populated-off round trips, malformed input, disabled generators, zero voices, exact zero stereo stems, sends, solo masks, tempo and wrap. |
| Transitions and determinism | The 137 BPM test changes the seed while reactivation is pending and checks the exact restart frame. Maximum adjacent change on the controlled pulse fade test was **0.001378** against a 0.005 bound. Sparse and eight-generator renders matched for single-frame and 256-frame calls. |
| Export | A sparse 24-bit 44.1 kHz score produced only master, T3 and T8 with matching lengths and final fades. Existing eight-stem PCM tap comparisons passed with maximum clean sum difference of 6 LSB. |
| [make ui-test](../../build/ui.log) and [sanitized UI](../../build/ui-sanitize.log) | Passed with dummy SDL audio/video, virtual controller and local MIDI FIFO. Covered ADD to eight, cancellation, sparse navigation, last-track guards, restoration, Randomise isolation, OFF/ON, note entry, blocked MIDI and Keys, REC, sampling, CPU display and export. Extra UI run used ASan/UBSan with `-no-pie`. |
| [Desktop smoke test](../../build/dummy.log) | Eight-second timed demo with dummy SDL, local MIDI glob and REC. 393,984 frames, zero drops, zero deadline misses and 0.399 ms maximum callback against 5.33 ms. |

### Audio comparison

The [starting desktop build](../../build/baseline.log) and final desktop
build rendered one whole cycle each, stereo PCM16 at 48 kHz. Both
[`cmp` and SHA-256](../../build/compare.log) agreed for both WAVs.

| Song | Frames | SHA-256 before and after |
| --- | ---: | --- |
| Startup demo | 102,857 | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` |
| Prism Drift | 822,857 | `d6cfeaf0dcac4104b8695a8aa7e015f46358aba05f500f2ffed542acb0e7e401` |

PCM test hashes were `c29d9a0b` for the phrase, `d8ff59a9` for eight
seconds of Prism Drift and `63078316` for the complete startup demo.

### Workstation budget

`tests/budget.c` renders 20 seconds per case at 48 kHz in 3,750 blocks of
256 frames. The existing demo line uses Prism Drift. The final case runs
one 12-ball Tumbler and two twin Butterflies with five additional configured
generators disabled. Full blocks end at 18 voices for three tracks, 24 for
four and 32 for eight. All three REC runs wrote 960,000 frames with zero drops.

| Case | Seconds | Real-time factor | Full blocks | Notes | Sanitized factor |
| --- | ---: | ---: | ---: | ---: | ---: |
| Demo | 0.1581 | 126.53× | 0 | 486 | 24.29× |
| Worst | 0.3589 | 55.73× | 3,638 | 2,602 | 13.12× |
| Worst + REC + monitor | 0.3578 | 55.90× | 3,638 | 2,602 | 13.13× |
| 8-track worst + REC + monitor | 0.4774 | 41.89× | 3,650 | 5,263 | 9.63× |
| 3-track worst + REC + monitor | 0.2757 | 72.55× | 3,638 | 2,024 | 16.99× |

### Drawing cost

The same [counter](../../tests/draw_calls.c) ran on the [baseline](../../build/draw-before.log)
and [final code](../../build/ui.log) with the shipped song, SDL software
renderer and 1024 × 768 surface. It counts clear, copy, line, polyline and
rectangle submissions, excluding state changes and presentation. The first
measurement is the stopped preview. The second follows 1,024 snapshots of
256 frames each, filling both Butterfly trails. The old grid drew five
additional idle tiles.

| PLAY | Before | After | Reduction |
| --- | ---: | ---: | ---: |
| Stopped preview | 2,221 | 542 | 75.6% |
| Playing with full trails | 6,779 | 842 | 87.6% |

The glyph atlas stays in place. Each orbit stroke now submits up to 16
segments per polyline with one tint per group. The 30 fps cap stays in
effect during interaction and playback. Quiet stopped screens refresh at
most every 250 ms for status updates. Each presented frame still redraws
the full screen. Device CPU time still needs measurement.

### Builds and screenshots

[ELF inspection](../../build/elf.log) found only `libSDL2-2.0.so.0`,
`libm.so.6` and `libc.so.6` as direct dependencies of either executable.

| Command | Architecture | Bytes | Warnings | Highest required glibc |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 | 198,592 | 0 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 206,536 | 0 | 2.29 |

The UI suite produced 33 PNGs under the worktree's ignored `build/` directory.
The CPU reading on the eight-track screen uses simulated callback timing.

- [Startup PLAY with three tracks and ADD](../../build/three.png)
- [Eight tracks, no ADD](../../build/eight.png)
- [Remove confirmation](../../build/remove.png)
- [Muted Butterfly](../../build/muted.png)
- [Song with OFF columns](../../build/off-song.png)
- [Source on the Track On/Off row](../../build/off-source.png)

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `song.c` | Track mask, legacy note detection, validation, persistence and enabled order lengths. |
| `src/engine/engine.c`, `generators.c`, `bus.c` | Mask transitions, voice cleanup, grid restart, modulation, simulation, mute/solo and fades. |
| `src/engine/notes.c`, `wav.c` | Take arming and blank-order handling, tempo planning, sparse stem selection and channel packing. |
| `src/platform/queue.h`, `app.c` | Snapshot application, MIDI and performance routing, stopped redraw cadence. |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Compact grid selection, add, confirm/remove, starter defaults, Source switch, note entry and Randomise. |
| `src/ui/draw.c`, `record.c`, `jobs.c` | Tile and column states, prompts, orbit drawing, input destinations and stem file checks. |
| `tests/test.c`, `performance.c`, `record.c`, `budget.c` | Engine checks, legacy fixtures, sparse output, demo golden and three-track workload. |
| `tests/ui.c`, `screens.py`, `draw_calls.c`, `Makefile` | Controller flows, PNG generation and repeatable SDL call measurement in the UI target. |
| `README.md` | Controls, defaults, export naming and v4 migration. |

## Device checks still open

1. Measure UI and audio CPU with stopped PLAY, full trails, a muted track and three versus eight enabled tracks. Check long runs for thermal throttling and deadline misses.
2. Listen for clicks and timing when removing and restoring sustained notes, live chords and generators during REC, including delay and room tails.
3. Check readability, grid navigation, confirmation and the Source switch on the handheld. Verify real MIDI, audio input and storage under load.

No device access, ARM execution, real sound hardware or listening test was performed.
The demo, samples, button mappings, setup code, `proto/` and main checkout were left untouched.
