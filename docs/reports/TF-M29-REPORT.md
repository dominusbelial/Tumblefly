<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M29 · Arrangement usability

2026-12-13 · `tf-m29` · baseline `c70ec8b`

A first capture now loops. Existing Stop songs still stop. Both layouts warn during the final two bars and explain how to replay or clear the order. Track edits follow the playing scene across repeats. The UI test reproduces the four-bar Stop at 102 BPM (about 9.41 seconds) and exercises the preset picker across a scene restart.

## Controls and decisions

- **SONG → Arrange** shows the number of distinct letters and Loop or Stop. The selected empty row says OFF. The unfocused empty row keeps its existing zero count. **A** opens Arrange. **X** in the editor captures a letter. During ordinary playback, the first capture queues A for the next bar.
- **SCENE A 3/4** means the third bar of four. The header also identifies Hold, a queued jump, and the stopped edit target. On the final finite Stop block, ENDS NEXT BAR becomes ENDS THIS BAR. A pending jump takes precedence. SONG END remains until a button press. **Start** on PLAY restarts at the top.
- **Edit the letter in the header.** During playback the timeline cursor can be elsewhere. While stopped it selects the edit target, initially the first block. Manual Stop returns to the cursor. Natural completion leaves the final block selected. Repeated letters share the same settings. Explicit Arrange controls still address the selected block.
- **SAVED TO SCENE A** appears for 1.8 seconds on the first mix edit to each letter per loaded song. This is an in-memory change. **Save Song** writes it to disk. I kept one editing rule and omitted the optional all-scenes switch. Undo Note Take restores patterns and links only. There is no arrangement undo or redo.
- **Clear Arrangement** is available with **X** on the SONG Arrange row or **Up** from the Arrange timeline followed by **A**. **A** confirms and **B** cancels. Removing the last block also asks. Clear keeps the displayed sounds, settings and effective key, patterns and shared effects. It drops the order, scenes, transitions, Tracker transpose, mutes and solos. Running playback restarts from the top in the ordinary loop. A stopped transport stays stopped.
- **Menu → Y → Left** from the first help page opens Arrangement help. The hint bar covers the two clear routes, confirmation and replay.

## Scene ownership and implementation

The [README field table](../../README.md#arrange-a-song) details ownership. A letter stores enabled tracks, mute mask, volumes, both sends, target BPM, root, scale, tuning, progression, harmony, arpeggiators, rhythm and track feel. Length, exit, fade, ramp, Lift and Sounds also belong to the letter. The arrangement owns order and End.

**Previous** uses the actual predecessor in playback and walks back to the last Captured letter or base song while stopped. **A** on a stopped timeline recalls the full stored bank. Changing a sound switches that letter to **Captured** and saves its effective seed, sources, generator and LOOP parameters, instruments, filters, zones, sample references, slices and pads together. A send or tempo adjustment leaves inheritance intact. SONG Key compensates for Lift, folding it into Key if the underlying root would be out of range.

Patterns, chains, sample audio, modulation, master FX, MIDI routing, clock, automation and export settings remain shared. Ordinary mutes follow the letter. Solo, held FX and stick gestures remain live. Capture includes audible solo exclusions. During automation recording, mute and solo remain gestures.

| Files | Change |
| --- | --- |
| `src/engine/arrangement.c`, `engine.h`, `bus.c` | Set Loop only on the first successful capture into an empty order. Latch the active letter separately from the block index so order edits preserve the playing scene and its transitions. |
| `src/platform/queue.h` | Publish the live song and updated arrangement together in a preallocated queue slot. Tag the edited letter and guard scale changes by revision. Adjust playing and queued slots on insertion. Retain a natural end across a full visual queue. |
| `src/ui/editor.c`, `ui.h` | Keep base and displayed snapshots separate. Merge changed field groups on the UI thread, preserve direct timeline edits, select stopped scenes and handle first capture, mute, notices, replay and confirmed clear. |
| `src/ui/library.c`, `jobs.c`, `record.c` | Route patch and sample installs, takes, note undo and automation through the same synchronization path. Restore the stopped selection after export. |
| `src/ui/draw.c`, `small.h`, `README.md` | Add both headers, SONG status, end warning and message, clear actions, hints, fourth help page and control documentation. |
| `tests/arrangement.c`, `arpeggiator.c`, `midi_out.c` | Check the first capture, append, reload and completion. Explicitly choose Stop in tests requiring a finite arrangement. |
| `tests/ui.c`, `screens.py` | Drive the editor and audio engine through restarts, boundary races, clear and replay. Capture both layouts and retain existing screenshot hashes. |

If an edit crosses a boundary, the audio thread preserves the new letter's live mix while accepting the updated order. A repeat of the edited letter immediately uses its updated state. On receipt, the UI combines the latest local scene with inherited audio state so an older queued repeat cannot roll back an edit. The audio path uses the existing single-producer/single-consumer queues and fixed storage. No render-time allocation or locks were added.

## Compatibility and tests

The file version, parser, writer and export formats are unchanged. Existing `#tf-order` values still mean 0 for Stop and 1 for Loop. Loading and appending preserve End. Save, autosave, restart and export use the base mix with the updated arrangement.

- **`make test` passed.** Existing PCM checks include `c29d9a0b`, `d8ff59a9`, `63078316` and owner `8f244947`. The stereo LOOP crossfade test measured peak dry stem step 44 and 126,757 wet tail frames.
- **`make sanitize` and `make sanitize-ui` passed** with ASan and UBSan in isolated build copies. The UI sanitizer wrapper exited early with status 143. The running test container completed the suite and returned 0, verified with `docker wait`.
- **`make ui-test` passed** with dummy SDL, a virtual gamepad, simulated audio and fake MIDI. Existing screenshot goldens passed. The tests compare the scene after re-entry across track enable, mute, levels, sends, presets, filters, seed, source, inactive slots, slices, pads, tempo, lifted key, scale, tuning, chords, harmony, arpeggiator, rhythm and feel. They also cover shared FX, note undo, save and reload, Previous, same-letter and different-letter boundary edits, a full return queue, the 102 BPM end and replay, and both clear routes while running or stopped.
- **14 masters and 47 stems matched byte for byte** against the pre-change desktop binary with `--whole --stems`. Inputs were all four shipped songs, both fixtures, generated BRICKSYNTH versions 1–6 and two saved Stop arrangements. The startup demo rendered 102,857 frames at 48 kHz. Its WAV SHA-256 was `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. The optional sound pack was absent. Legacy coverage used generated files.

Local logs include [engine](../../build/test-final.log), [sanitizers](../../build/sanitize.log), [UI](../../build/ui-final.log), [UI sanitizers](../../build/sanitize-ui.log) and [render comparisons](../../build/compare.log).

## Desktop performance

`tests/budget.c` ran on an Intel Core Ultra 9 285HX with GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`, affinity 2,4, 20 seconds of music per case and 256-frame blocks. Numbers are multiples of real time, higher is faster. Pair 1 ran baseline first. Pair 2 reversed the run order. Background load varied. All REC cases reported zero drops.

| Workload | Before 1 | After 1 | Before 2 | After 2 |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools | 116.28 | 118.57 | 120.41 | 120.14 |
| Eight heavy tracks + REC + monitor | 45.74 | 45.79 | 45.93 | 45.96 |
| Above with Granular, 32 voices | 28.13 | 28.96 | 29.21 | 29.11 |
| Granular + Motion + full FX + REC | 26.44 | 26.97 | 27.60 | 27.28 |
| Eight arpeggiators + Ladder + full FX + Motion + Voice + REC | 29.71 | 29.80 | 29.90 | 29.30 |
| Owner Cut | 129.64 | 131.01 | 131.62 | 130.72 |
| Owner Fade | 62.63 | 63.04 | 63.05 | 63.26 |
| Cut + sends + ramp | 118.77 | 119.38 | 119.68 | 119.17 |
| Fade + sends + ramp | 59.65 | 59.89 | 60.04 | 59.73 |
| Cut + FX + ramp | 99.74 | 100.07 | 100.36 | 100.21 |
| Fade + FX + ramp | 54.02 | 53.92 | 54.63 | 54.49 |

Rendering eight heavy tracks with REC took about 2.18% of playback time in both builds (3,650 full blocks, 5,263 notes). This is a wall-clock estimate of render load. The benchmark does not measure per-thread CPU usage. Peak times varied. Fade + FX + ramp went from 0.137 to 0.461 ms per block in pair 1 and from 0.436 to 0.133 ms in pair 2. See [before 1](../../build/pinned-before.log), [after 1](../../build/pinned-after.log), [before 2](../../build/reverse-before.log) and [after 2](../../build/reverse-after.log).

A [12-second desktop smoke test](../../build/live.log) used dummy SDL, normal priority, 48 kHz, 256 frames and jam recording with a two-scene Fade and ramp ending in Stop. The first 10 seconds had a 0.040 ms p95 and 0.432 ms maximum callback. There were zero deadline misses, skipped callbacks or recording drops. This run includes stopped time. The owner four-tile PLAY view peaked at 248 draw calls and averaged 728.5 µs per playing frame in the UI test.

## Release builds

| Command | Output | Bytes | Warnings | Highest required glibc |
| --- | --- | ---: | ---: | --- |
| [`./build.sh`](../../build/arm.log) | `build/Tumblefly/tumblefly` AArch64 PIE | 781,528 | 0 | 2.29 |
| [`./build.sh desktop`](../../build/desktop.log) | `build/desktop/tumblefly` x86-64 PIE | 834,616 | 0 | 2.29 |

[ELF inspection](../../build/elf.log) found only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` on both targets.

## Screenshots

Local PNGs in `build/` are generated by the UI suite. The logs and PNGs are ignored build artifacts.

| State | NORMAL | SMALL |
| --- | --- | --- |
| Empty SONG row | [NORMAL](../../build/arrange-song.png) | [SMALL](../../build/small-arrange-song.png) |
| One scene with Loop | [NORMAL](../../build/scene-loop.png) | [SMALL](../../build/small-scene-loop.png) |
| Stopped edit target and two-letter summary | [NORMAL](../../build/scene-stopped.png) | [SMALL](../../build/small-scene-stopped.png) |
| Arrange timeline | [NORMAL](../../build/arrange.png) | [SMALL](../../build/small-arrange.png) |
| Hold and queued cue | [NORMAL](../../build/arrange-play.png) | [SMALL](../../build/small-arrange-play.png) |
| PLAY at bar 3 of 4 | [NORMAL](../../build/scene-last-two.png) | [SMALL](../../build/small-scene-last-two.png) |
| PLAY at bar 4 of 4 | [NORMAL](../../build/scene-last-bar.png) | [SMALL](../../build/small-scene-last-bar.png) |
| PLAY after Stop | [NORMAL](../../build/scene-play-end.png) | [SMALL](../../build/small-scene-play-end.png) |
| SONG warning | [NORMAL](../../build/scene-ends.png) | [SMALL](../../build/small-scene-ends.png) |
| SONG after Stop | [NORMAL](../../build/scene-end.png) | [SMALL](../../build/small-scene-end.png) |
| First edit notice | [NORMAL](../../build/scene-saved.png) | [SMALL](../../build/small-scene-saved.png) |
| Preset picker | [NORMAL](../../build/scene-preset.png) | [SMALL](../../build/small-scene-preset.png) |
| Advanced FX | [NORMAL](../../build/scene-fx.png) | [SMALL](../../build/small-scene-fx.png) |
| Clear Arrangement row | [NORMAL](../../build/scene-clear-row.png) | [SMALL](../../build/small-scene-clear-row.png) |
| Editor confirmation | [NORMAL](../../build/scene-clear-editor.png) | [SMALL](../../build/small-scene-clear-editor.png) |
| SONG confirmation | [NORMAL](../../build/scene-clear-song.png) | [SMALL](../../build/small-scene-clear-song.png) |
| Arrangement help | [NORMAL](../../build/scene-help.png) | [SMALL](../../build/small-scene-help.png) |

## Open checks for Brick Pro

The ARM binary was cross-built only. No physical device, audio interface, MIDI hardware or listening test was used.

1. At 102 BPM, does a new four-bar capture keep playing, and are the countdown, SONG END and clear hints legible on the handheld with both layouts?
2. While stepping through presets near a downbeat, does the selection stay put on repeat? Listen for clicks on a cue, a fade and a live clear with effects tails.
3. With eight heavy tracks and REC, compare device audio load, maximum callback, overruns and UI load with the previous targets of about 33% of one core, 2.55 ms, zero overruns and 7–16% UI. Repeat while editing sounds across scene boundaries.
