<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF73 · Review of the note tools, and the ground for more

24 December 2026 · worktree on `c012729` · changes uncommitted

The note tools held up. The review found no crash, no bad read and no data race in the shipped code. It found one real fault, in saving songs, which is fixed. Two traps that would have caught the next tool are gone, and `make sanitize` runs again. All 29 shipped songs and fixtures still render bit for bit the same.

`make ui-test` does **not** pass on this machine, with or without these changes: its stored picture hashes expect another SDL build. Details are under [Test results](#test-results). The reviewer needs to run it in the usual container.

## Findings

| | Finding | Where | Proof | State |
| --- | --- | --- | --- | --- |
| **High** | Saving renamed the new file over the old one without flushing it to the card. Power lost just after a save could leave an empty or cut song where the last good copy was. Quit autosave uses the same path. WAV export, My Sounds and Transfer already flushed. | `src/engine/song.c:1058` | `durable_save` in `tests/test.c` watches `fsync` and `rename`. It fails on the old code and passes now. | Fixed |
| **Medium** | `make sanitize` stopped after a few tests, so most of the suite never ran under it here. GCC 14 raises a false alarm on an indexed string choice in the Zumba composer. The index is valid. | `tools/zumba.c:121` | Same stop on the untouched base. Written as an array it passes, and the four songs it composes still match the shipped files. | Fixed |
| **Medium**, latent | A tool missing from Vary's field table would have had its *type* varied: the empty entry means setting 0, the tool number. All 19 present tools are listed, so no user can meet it today. | `src/engine/vary.c:175` | With Markov's entry removed, 39 of 64 Markov tracks turned into other tools. Now 0. `tools_varied` in `tests/vary.c` also fails if a tool has no entry. | Fixed |
| **Low**, latent | Picker descriptions were stored by picker position, not by tool. Moving a tile would have given tools each other's text. | old `src/ui/draw.c:1695` | By reading | Fixed by the table |
| **Low** | Starting from a later row ignores Tempo commands in the rows before it. A song that goes from 120 to 180 BPM in row 0 plays row 1 at 120 when started there. | `src/engine/engine.c:785` | Small program: 180 BPM from the top, 120 from row 1 | **Left.** Changing it changes what is heard. Owner's choice. |
| **Low** | `16>>div` is zero for a tape repeat above 4, which would then divide by zero. The screen and the loader both stop at 4, so it cannot be reached. | `src/engine/bus.c:98` | Fuzz with illegal values crashed there; legal ones cannot | Left |

## Works as designed, but worth knowing

Starting from the middle gives the same note times as playing through, for straight, swung and locally swung tracks, ratchets and odd meters (160 random songs, start rows 1–3). These differ on purpose:

- Generators and LFOs begin at their first state.
- Tracks with Speed other than 1× count from the selected row.
- Timing humanise restarts its random stream, as the manual says.
- Step conditions count passes from the moment of Play.

## What was checked

| Area | How | Result |
| --- | --- | --- |
| Damaged songs | `tests/fuzz.c` with ASan and UBSan, 12 seeds, thousands of files. Each accepted file is saved, loaded, compared and played with random live edits. | No fault |
| Other outside data | 400,000 damaged HTTP requests, 60,000 WAVs, 200,000 sound files, 3 million MIDI bytes, under the same sanitizers | No fault |
| Transfer file names, QR, DHCP, USB names | Read | No way out of the folders found |
| Screen and sticks | Random buttons, sticks and tools in both layouts, up to 14,000 steps a seed, 12 seeds | No fault |
| Audio and screen threads | ThreadSanitizer with screen, audio and input threads, plus reading `queue.h`, `view_tap.h`, looper and MIDI ring for ARM's weak ordering | No race in the app. One report came from the test program, which skipped closing the capture device first. |
| Block sizes | 29 songs at 1, 64 and random block sizes against 256 | Same samples |
| Vary | 1,044 variations saved and loaded | All equal |
| Longest saved line | Every field at its widest | 235 characters, limit 255 |

Not checked: the handheld, a real ARM processor, the Docker builds and listening. Map manifests, Scala files and the small `.cfg` files were read but not fuzzed. Library, history and preset code got a lighter read than the generators.

## Ground for new tools

Nothing changed its saved number. The tests now stop the build if a tool, setting or signal number moves.

- **`src/ui/tool_info.c`** is one table for what the screens say about a tool: short code, name, full name, group, first and last setting, picker line, X action and its help text. It replaces seven separate lists. The picker order sits below it.
- **`family[]` in `src/engine/song.c`** has one row per saved record pair. Reading, writing, the list of known keys and record widths all follow from it. It replaces five arrays and four hard-coded counts.
- **`signal_block[]` in `src/engine/generators.c`** lists the modulation signals. Clearing a track, the MODS jump and lookup use it. It replaces two copied lists of six `memset` calls.

Stick names, drawing and row values stay next to their code. A table of function pointers across engine and screen would not have been clearer.

### Steps to add a tool

I tried the engine steps with a dummy tool 20 in a scratch copy. All 29 old songs saved byte for byte the same, the new record survived a round trip, and the build from `c012729` opened the file with that track as Tracker.

**Engine**

1. `engine.h`: add the tool before `SOURCES`, its settings before `SETTINGS`, and its state to the union in `Scene`. Never insert in the middle.
2. `engine.h`, only for new signals: start a new enum at the present `INPUTS` value, move `INPUTS` to its end, and raise `SIGNAL_BLOCKS`. Add the row to `signal_block[]`.
3. `song.c`: extend `source_min`, `source_max` and `default_source`. Defaults must be neutral.
4. `song.c`: add **one** `family[]` row for the whole batch, before the last row: first setting, first tool, first signal, `#tf-…`, `#tf-…-mod`. Do not extend the `#tf-duet` row, or its width changes and older builds refuse the file. Once a batch has shipped its row is frozen, and later tools need a new one. A batch without signals repeats the next row's signal number.
5. `models.c`: branch to the new file at the top of `model_reset`, `model_control` and `model_step`, before `>=PREDATOR_PREY`, which would otherwise catch every new tool. Say in `model_edit` which settings restart the tool. Add prototypes to `tools.h`.
6. `rhythm.c`: `clocked()` and `interval()` if the tool can run free of the grid.
7. `pads.c`: tools from Bouncing Ball on share both sticks. Read them in the tool's own code.
8. `vary.c`: two settings in `tool()` that are safe to vary. Clocks, note counts and drum maps are not.

**Screen**

9. `tool_info.c`: one row, and one place in `pick_order`.
10. `draw.c`: setting labels in `source()`, value names in `source_value()`, signal names in `matrix()`, the live picture in `tool_scene()` and the picker picture in `miniature()`. Put the drawing in a `*_draw.h`.
11. `sticks.c`: a row in `steer_maps`, and flick texts in `stick_readout()` if needed.
12. `editor.c`: the X action, if it has one. `simple.c`: what random does with it.

**Tests and papers**

13. `tests/sources.c` for behaviour, scale and repeatability; also its signal choice near line 146 and the saved-number asserts. Then `tests/sticks.c`, `tests/budget.c`, `tests/ui.c` (picker positions and `PICK_PAGES==3`) and `tests/screens.py`.
14. The stick table in `README.md`, which a test reads in tool order. In `docs/MANUAL.md`: the picker, tool, X, stick and file format tables.
15. An example song must be listed in `Makefile`, `build.sh`, `tools/package.py` and the file list in `editor.c`.

**Watch out**

- Twelve more tools make 32. `1u<<SOURCES` then no longer works. I changed the one place that used it, in `tests/ui.c`; use 64 bits in new code.
- The picker grows from three pages to four.
- Every signal is copied to the screen with each snapshot, and `Scene` with it. Reuse the union, and look at `tests/budget.c`.

## Test results

| Check | Result |
| --- | --- |
| `make test` | Passed, 0 warnings |
| `make sanitize` | Passed, every target of `make test` plus the new fuzz test, 0 warnings. To save time the targets ran in groups, not as one command. |
| `make ui-test` | **Stops at `tests/screens.py`**, on the base as well. The UI program itself passes. 23 stored picture hashes differ here, the same 23 on base and new. I ran the steps after that point by hand and they pass: audio, MIDI device and draw calls. |
| Pictures, base against new | 1,271 compared. 27 differ, and each of those also differs between two runs of the same code (random seeds, transfer codes, clock-driven drawings). I looked at the picker, SEQUENCE and tool help at 1024×768 and 640×480. |
| Compiler warnings in the app | Two in `src/platform/midi_writer.c` (lines 195 and 312), also on the base. GCC 14 misjudges the size of a ring buffer slot. Left alone. |
| Shipped songs | 29 of 29 identical: 164 WAV files, whole songs at 24 bit with stems. Saved again, all 29 files match byte for byte. |

The suites ran in separate copies of the tree.

`make fuzz-test` is new: 900 damaged songs, a fixed seed, about 50 seconds. `make sanitize` runs it first.

## Speed

The machine was busy with other work, so base and new ran next to each other and I kept the best of three.

| Measure | Base | New |
| --- | --- | --- |
| Eight tool-heavy songs, 8 s each | 886 ms | 873 ms |
| `tests/budget.c`, median of 178 lines | — | −0.4% |

Single budget lines moved up to 30% in both directions, which is the load and not the code. No slowdown shows, but only the handheld can confirm it.
