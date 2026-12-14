<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M30 · My Sounds

2026-12-13 · `tf-m30` · baseline `82d6b43`

My Sounds stores up to 128 named instruments for reuse across songs. The library is local to the app's data folder. **Songs still embed the instrument.** I verified that deleting the entire library and reopening a saved song preserves its instrument bank.

## Controls and design

- **Simple** — Press **Y** on PLAY to open SOUND. Press **Y** again from any row, or press **A** on **SAVE AS MY SOUND** above Arpeggiator. On LOOP the action sits above Rhythm. Simple takes the same main instrument as the Tone editor, including on multi-instrument Tracker tracks.
- **Advanced** — Press **Select + A** on Patch to save the displayed slot. This works for an assigned instrument or the instrument at the selected phrase step.
- **Name** — The existing sample keyboard suggests the preset name plus an unused number, shortening the prefix to fit. Unidentified patches use the engine or recording label. The D-pad chooses a key, **A** types, **X** erases, **Start** or OK saves and **B** cancels. Names use up to 12 uppercase letters, digits, spaces or dashes. Blank and duplicate names leave the dialog open.
- **Load** — Press **A** on SOUND → Category or Preset. In Advanced use **A** on Patch → Type, then **X**. MY SOUNDS appears immediately left of Bass after the first save. Browse alphabetically with up/down, load with **A** or cancel with **B**. Left/right on the two SOUND rows also cycles groups or sounds. LOOP keeps its dedicated sample picker.
- **Manage** — In MY SOUNDS, **X** opens Rename. **Y** asks to delete, **A** confirms and **B** cancels. Rename keeps the cursor on the renamed item after sorting. Removing the last item closes the picker and hides the category. Neither action changes a song or removes audio.

The name screen snapshots the instrument on entry so playback can move to another scene while typing. **The arpeggiator belongs to the destination track.** This preserves its note pattern and input routing when changing timbre, including when the original patch came from one of the three factory arpeggiator presets. Track level, sends, harmony, generator and LOOP playback settings stay on the track. As with ordinary presets, Simple isolates shared patches and clears that track's pad assignments. Advanced edits affect all uses of the selected instrument.

## Files changed

| Files | Work |
| --- | --- |
| `src/ui/my_sounds.c`, `my_sounds.h` | Bounded library, text reader and writer, suggested names, sorting, sample identity checks, fallbacks, rename and delete. |
| `src/engine/presets.c`, `presets.h` | Append the category ID and label. Existing preset IDs and DSP stay unchanged. |
| `src/ui/ui.h`, `editor.c` | Library state, startup scan, SOUND action, Patch shortcut, name and delete dialogs, selection and scene-safe snapshot. |
| `src/ui/simple.c` | Shared preset application, category and preset cycling, selection tracking for identical patches and fallback sounds. |
| `src/ui/library.c`, `draw.c`, `small.h` | Reuse keyboard input and both keyboard layouts. Add category, engine, filter, PACK marker, warnings, confirmation, hint bar and Sounds help. |
| `README.md` | Controls, data paths, recovery, song independence and saved sound format. |
| `Makefile`, `tests/my_sounds.c`, `tests/ui.c`, `tests/screens.py` | Storage and playback checks, controller sequences and PNG output in both sizes. |

## Storage and compatibility

The UI uses the existing working directory selected by `src/main.c`. On stock Brick that is the app folder, on NextUI it is the configured user directory or pak data directory, on PortMaster it is `tumblefly/data/`, and on desktop it defaults to the executable directory. A separate `TUMBLEFLY_DATA` directory worked in the desktop smoke test. The first save creates `sounds/`. Save and rename write a unique temporary file there, flush, sync, close and rename it before updating the UI list. Delete unlinks just the selected file.

Each `.tfs` contains `TFSOUND 1`, the name, `inst` with all 77 integer parameters in enum order, `slices` with the count and any boundaries, one `sample` line per active non-pack zone, then `end`. Numeric filenames are independent of the display name. The reader bounds regular files at 4096 bytes and validates ranges, loop points, splits, pack slots, slice maps and sample references. It logs and skips invalid, oversized, duplicate-name and excess files. The first valid occurrence of a name wins in directory scan order. The UI sorts accepted entries by name. External file changes take effect on restart.

- **CC0 pack** — Upper slots identify known pack instruments. The picker marks them PACK. If the pack is absent or incomplete, loading warns and keeps the original slot assignments and edits. M27's shared triangle samples remain playable and reinstalling the pack restores playback.
- **Recordings** — Each active zone stores its slot, actual filename and a 32-bit fingerprint of rate, channel count and decoded PCM. This catches a different recording under the same numbered filename. A missing or mismatched zone warns and substitutes a Triangle patch for the whole instrument. A LOOP using that slot keeps its previous patch because LOOP requires sample data. The library entry remains intact. Restore the WAV and slot mapping, restart and load the sound again. A song saved with the Triangle replacement embeds that replacement. Library display-name changes leave WAV identity intact.
- **Song format** — No new record or version. Selection IDs and names are UI-only. Existing `.tfly` and BRICKSYNTH loading, arrangement snapshots, pack references and offline rendering are unchanged. No library lookup, allocation, lock or file I/O was added to the audio callback.

## Verification

- [`make test`](../../build/test.log) and [`make sanitize`](../../build/sanitize.log) passed. PCM goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316` and owner `8f244947`. The sanitizer suite ran in a separate build directory. I enlarged a test-only formatting buffer after a GCC truncation warning and [reran the sanitized library test](../../build/san-sounds.log) without warnings.
- The new test compares loaded instrument bytes for all **20 engines**, including non-default M26 parameters, a sliced recording, four zones and **24 pack patches**. It checks nonzero fallback audio, replaced PCM, a different filename, a missing secondary zone, recovery, failed file operations, duplicate names, invalid or incomplete records, oversized files, a symlink, a FIFO, sorting, the limit and song independence.
- [`make ui-test`](../../build/ui-test.log) and [`make sanitize-ui`](../../build/sanitize-ui.log) passed in the desktop image with dummy SDL, fake audio and MIDI devices. Both containers exited 0. Existing screenshot hashes passed unchanged. Tests cover both save routes, a patch change while typing, name editing and validation, sorting, confirm and cancel, quick cycling, category visibility, full-bank wrap, the limit message, pack warnings, missing recordings and LOOP retention. The four-tile owner view peaked at 248 draw calls and averaged 709.5 µs per playing frame in the software renderer.
- [Desktop render comparison](../../build/compare.log) used the baseline and final binaries with the shipped samples and `--whole --stems`. All **12 masters and 38 stems matched byte for byte** across the four shipped songs, both fixtures and generated one-note BRICKSYNTH v1–6 files. The demo master was 102,857 frames with SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
- [Desktop smoke test](../../build/live.log) used the owner fixture, 128 sound files, one unsupported file, SDL dummy drivers and jam REC. The invalid file was skipped. At 48 kHz and 256 frames the first ten seconds had callback p95 0.134 ms. Maximum over 12 seconds was 0.359 ms with zero deadline misses, skipped callbacks or recording drops.

## Release builds

| Command | Output | Bytes | Compiler warnings | Highest required glibc |
| --- | --- | ---: | ---: | --- |
| [`./build.sh`](../../build/arm.log) | AArch64 Cortex-A53 PIE | 794,912 | 0 | 2.29 |
| [`./build.sh desktop`](../../build/desktop.log) | x86-64 PIE | 852,048 | 0 | 2.29 |

[ELF inspection](../../build/elf.log) found only SDL2, libm and libc as direct dependencies for both apps.

## Desktop performance

[`tests/budget.c`](../../tests/budget.c) ran on an Intel Core Ultra 9 285HX, GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`, affinity 2,4. Each row measures 20 seconds in 256-frame blocks. Higher multiples of realtime are faster. The final [before](../../build/idle-before.log) and [after](../../build/idle-after.log) pair ran after the other suites finished.

| Workload | Before | After |
| --- | ---: | ---: |
| Owner four tools | 120.75× | 120.19× |
| Eight heavy tracks + REC + monitor | 46.07× | 46.06× |
| Same with 32 Granular voices | 29.48× | 29.60× |
| Full FX + Motion + 32 Granular + REC + monitor | 27.65× | 27.67× |
| Eight arpeggiators + Ladder + full FX + Motion + 32 Voice + REC + monitor | 30.01× | 29.89× |
| Owner Fade + FX + ramp | 54.53× | 54.61× |

Eight heavy tracks took 0.4341 → 0.4342 seconds, about 2.17% of playback time, with 3,650 full blocks and 5,263 notes in both builds. The table measures render wall time. All benchmark REC cases reported zero drops. In two earlier pairs with varying background load, the same workload measured [46.12×](../../build/before.log) → [45.86×](../../build/after.log) and [46.23×](../../build/repeat-before.log) → [45.98×](../../build/repeat-after.log) with reversed run order. The isolated comparison stayed within 0.5% on each row. Device CPU and callback latency remain open.

## Screenshots

`make ui-test` regenerates the following local PNGs under `build/`.

| View | NORMAL | SMALL |
| --- | --- | --- |
| SOUND save action | [1024×768](../../build/my-save-row.png) | [640×480](../../build/small-my-save-row.png) |
| Patch shortcut | [1024×768](../../build/my-patch.png) | [640×480](../../build/small-my-patch.png) |
| Save name | [1024×768](../../build/my-save.png) | [640×480](../../build/small-my-save.png) |
| SOUND category and preset | [1024×768](../../build/my-sound.png) | [640×480](../../build/small-my-sound.png) |
| Picker with pack available flag | [1024×768](../../build/my-pack-ready.png) | [640×480](../../build/small-my-pack-ready.png) |
| Picker with absent pack | [1024×768](../../build/my-picker.png) | [640×480](../../build/small-my-picker.png) |
| Rename | [1024×768](../../build/my-rename.png) | [640×480](../../build/small-my-rename.png) |
| Delete confirmation | [1024×768](../../build/my-delete.png) | [640×480](../../build/small-my-delete.png) |
| Pack load warning | [1024×768](../../build/my-pack-warning.png) | [640×480](../../build/small-my-pack-warning.png) |
| Sample load warning | [1024×768](../../build/my-sample-warning.png) | [640×480](../../build/small-my-sample-warning.png) |
| Full library message | [1024×768](../../build/my-limit.png) | [640×480](../../build/small-my-limit.png) |
| Last item of 128 | [1024×768](../../build/my-full.png) | [640×480](../../build/small-my-full.png) |
| Sounds help | [1024×768](../../build/sound-help.png) | [640×480](../../build/small-sound-help.png) |

## Open checks for the device

No handheld, external storage, real audio interface or MIDI hardware was used. The ARM build was cross-compiled only. The full CC0 download was absent. Tests used real missing-pack fallback PCM and simulated the available flag for the installed picker layout and parameter checks. I did not listen to the sounds or test power loss during writes.

1. On Brick Pro, NextUI and PortMaster, save, rename, quit and reopen with the intended launcher. Check the writable data path, SD card latency at 128 sounds and both layouts on hardware.
2. During eight-track playback with REC, save a four-zone patch with large WAVs and step through the library. Check the prior device targets of about 33% of one core for audio, 2.55 ms maximum callback, zero overruns and 7–16% UI CPU.
3. Listen with the complete pack, then remove and restore it between launches. Repeat with a replaced numbered recording and a missing secondary zone. Check the warnings, LOOP retention and recovery after reselecting the sound.

Changes are uncommitted in `tf-m30`. Logs, screenshots and binaries are ignored local build outputs.
