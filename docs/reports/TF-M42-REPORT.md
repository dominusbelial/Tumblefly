<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M42 · One mode, more tabs

2026-12-14 · Worktree and branch `tf-m42` · Baseline `91aa33b`

Tumblefly opens on PLAY with one set of eleven tabs. The desktop release
rendered **23 whole masters and 67 dry stems byte for byte identically**
to the baseline. The engine and file formats are unchanged. All performance
measurements here are desktop results. The handheld still needs a run.

## What changed

| File | Change |
| --- | --- |
| `src/ui/ui.h` | One screen index, cursor state, fixed menu groups and confirmation IDs. EXPORT is outside the tab cycle. Removed the interface mode flag, second page index and input-page flag. |
| `src/platform/app.c` | Dropped the mode log. Refresh SAMPLE while idle. Realtime scheduling and device setup are untouched. |
| `src/ui/editor.c` | Unified tab selection, menu routing, controls, page help, confirmations, SOUND parameter editing, TOOL rows, SONG settings and ARRANGE navigation. Kept tracker row playback and phrase looping. |
| `src/ui/simple.c` | Retained tile, starter song, preset and track isolation helpers. Removed the duplicate quick tool mappings. PHRASE can target another instrument on a multi-voice track. |
| `src/ui/draw.c` | Scrolling strip, transport and performance status, grouped menu, shared SOUND and SONG rows, contextual help and footer hints. Removed the raw button and hat readout. |
| `src/ui/small.h` | Shared strip, menu and settings drawing, four-tile paging, reduced layouts and message positioning. |
| `src/ui/record.c` | Ignore the old mode preference, omit it on save and update recording guidance. |
| `src/ui/history.c` | Stable Undo and Redo entries with contextual labels. History follows the unified tab and selected track. |
| `src/ui/jobs.c` | Export follows the song's output settings. Identify resampling from the SAMPLE tab. |
| `src/ui/sampler.c`, `src/ui/library.c` | Panel navigation, edit undo, bounce destination, take and sample hints. Preserved default capture opening. |
| `src/ui/looper.c`, `src/ui/looper_draw.h` | Direct Looper access, scrolling Stop / Clear row, B and Menu back, shared confirmation prompts. Release held performance controls on a quit request. |
| `tests/ui.c` | Ported navigation and edit checks, added tab, layout, help, reset, confirmation, settings, specific-voice and engine-field coverage. Captures both sizes. |
| `tests/draw_calls.c`, `tests/screens.py` | Updated playback and picker routes, README stick table check, screen inventory and RGB goldens. |
| `README.md` | Tab table, glossary, menu, shortcut reference and revised walkthroughs for editing, recording and export. |

## Controls and choices

- Tap L/R to step through PLAY, SOUND, TOOL, SAMPLE, SONG, ARRANGE,
  SEQUENCE, CHAIN, PHRASE, MODS and FX. The strip shows seven tabs on
  NORMAL and five on SMALL, centres the selected tab where possible and
  marks hidden tabs with arrows. Transport, BPM and CPU occupy the next
  line. Menu offers every tab directly. Its five groups use text headings
  and one highlight colour.
- Select + Left/Right works across the strip, including while keeping
  Select held. L/R select blocks in ARRANGE and swap four-tile groups
  on SMALL PLAY when needed. To leave the global tab chord available on
  SAMPLE, **Select + Up/Down** switches Record, Library, Edit and Use.
  B stops a sample audition or steps out through Library.
- A opens or edits. Hold A with the D-pad on grids. B backs out or
  returns to PLAY, where holding B applies tape stop. **A+B** and
  **Select+B** clear or reset the selected field. Editors that would
  otherwise open a list or commit before B wait for A release.
  Y opens contextual help. Left/right switches to the shared Controls
  reference. The Keys pads and held-X FX performance layer retain their
  musical B/Y assignments.
- SOUND places quick controls and Save As My Sound before **ALL SETTINGS**.
  Engine, envelope, filter and engine-specific fields share one list.
  The divider has no cursor stop. LOOP keeps its sample and root rows.
  Tracker X above the divider opens Steps. **Select + X on Tracker
  PHRASE** targets the selected lane's instrument in SOUND so other kit
  voices remain editable. Shared track links use copy-on-edit.
- TOOL owns note-making controls, harmony and arpeggiation. SONG owns
  tempo, key, scale, chords, pump, compressor, rhythm including meter and
  swing, and MIDI OUT. SEQUENCE retains the chain grid. New Song uses
  the four-track starter at the current tempo, key and scale.
- File operations use the menu. Load and Save require A at the confirmation.
  Select + Y and Select + B cannot write or load slots. Menu → Export
  uses the stored length, time, rate, depth and stem options. Start renders.
  Both hold-to-exit gestures and Menu → Quit open **Quit?** with A for yes
  and B for no. A live loop also shows the loss warning.
- B or Menu leaves the Looper with the loop running. **A on Stop / Clear**
  stops it. A there again asks before clearing. The MIDI stop mapping
  still works. A bounce opens the saved WAV in Library from the deck.
- X previews tools and chords. Scale preview uses Select + A because X
  opens Tuning. Select + A inserts a chord or repeats a block, Select + B
  removes it. Select + X requests deletion in My Sounds. Life uses
  Select + A to reseed. SAMPLE uses A on Undo. X operations that erase
  or overwrite Markov memory, a ring pattern, an automaton seed, scene
  data or existing Moves ask first. Clear Arrangement still confirms.
- The Controls reference includes Menu + Up/Down for metronome and tap
  tempo, Menu + Left/Right for undo and redo, Menu + A for Fill and
  Menu + Start for jam recording. Menu + X/Y/L/R remain PLAY stick
  shortcuts. Menu → Moves also opens that editor directly.

## Compatibility and verification

No song or sound record, version, audio callback, renderer DSP, library
dependency or factory asset changed. Legacy `mode advanced` and
`mode=Advanced` lines are ignored. Saving preferences drops them and
preserves independent settings such as `ui_scale`, gain and input mode.
Display Size has its own System row. A or X cycles AUTO, NORMAL and SMALL.

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed. |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan. Both engine targets used the Makefile flags with engine objects compiled once per flag set and supplied via `ENGINE`. |
| [make ui-test](../../build/ui.log) | Passed, including SDL dummy video/audio, virtual pads, fake MIDI, transfer on loopback, audio wrappers, PTY tests, screenshots and draw budgets. |
| [make sanitize-ui](../../build/sanitize-ui.log) | Passed. The [final instrumented UI rerun](../../build/final-asan.log) also exercises the last button-order changes. |
| [./build.sh](../../build/arm.log) | Passed without warnings. AArch64 PIE, 1,034,112 bytes. |
| [./build.sh desktop](../../build/desktop.log) | Passed without warnings. x86-64 PIE, 1,093,096 bytes. |
| [ELF inspection](../../build/elf.log) | Both require at most GLIBC_2.29. Direct dependencies remain libSDL2-2.0.so.0, libm.so.6 and libc.so.6. |
| `git diff --check` | Passed. |

The tab test walks every menu destination, holds Select through both
directions, opens and dismisses help, checks B and uses a real, distinct
slot to catch accidental loading or saving. Both clear chords are exercised
on CHAIN and PHRASE. The tests hold Menu for 1.5 seconds and advance the
Select + Start timer, check that quit remains false, cancel and confirm.
The layout test reads actual rendered pixels for the selected cell and
both arrows across 11 tabs × 5 resolutions × 3 size choices. It also
checks letterboxing at 640×480, 720×720, 1024×768, 1280×720 and 1920×1080.
The engine list test checks coverage of every parameter, no duplicate
fields within an engine, and the named Granular, Pluck, Pulse and FM extras.

### Audio comparison

The baseline and final desktop binaries used the same samples and
`--render … --whole --stems`. Compared full WAV bytes and SHA-256 manifests.

| Inputs | Masters | Stems | Evidence |
| --- | ---: | ---: | --- |
| All seven shipped songs, both fixtures and generated one-note BRICKSYNTH v1–6 songs | 15 | 46 | [Before](../../build/old.sha) and [after](../../build/new.sha) |
| Engine test songs rolls, old-pads, mixed-pads, pass, sticks, arpeg, pump and clip | 8 | 21 | [Before](../../build/extra-old.sha) and [after](../../build/extra-new.sha) |

Both directory comparisons and manifest diffs were empty. The startup demo
remained 102,857 frames with SHA-256
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Legacy coverage used generated files. No private song collection was tested.

## Desktop performance

Intel Core Ultra 9 285HX, GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`.
Each [before](../../build/before.log) and [after](../../build/after.log)
`tests/budget.c` workload renders 20 seconds. Values are multiples of
realtime, higher is faster. The two benchmark executables had identical
SHA-256 hashes. These are single runs and small differences include host
scheduling variation. All recording cases reported zero drops.

| Workload | Before | After |
| --- | ---: | ---: |
| Demo | 134.67× | 136.27× |
| Owner four tools | 114.57× | 114.39× |
| Eight heavy tracks + REC + monitor | 45.85× | 46.83× |
| Same with eight live layers | 44.51× | 44.53× |
| Same eight tracks with 32 Granular voices | 29.29× | 29.53× |
| Full FX + Motion + Granular + eight tracks + REC + monitor | 27.18× | 27.07× |
| Full FX + Dialogue + Granular + eight tracks + REC + monitor | 28.50× | 28.70× |
| Owner arrangement FADE + FX + ramp | 54.48× | 54.16× |

The last workload's maximum block time was 0.349 ms before and 0.344 ms
after. Software SDL PLAY measurements from the [baseline](../../build/ui-before.log)
and [final run](../../build/ui.log) show the extra strip drawing cost.

| Playing view | Peak calls before → after | CPU µs/frame before → after |
| --- | ---: | ---: |
| Owner | 361 → 362 | 1095.8 → 1095.1 |
| Owner four tiles | 257 → 258 | 721.4 → 735.7 |
| SMALL Owner first group | 238 → 243 | 291.3 → 287.0 |
| SMALL Owner second group | 147 → 152 | 252.8 → 252.5 |
| Tools | 257 → 258 | 671.2 → 671.9 |
| Motion | 187 → 188 | 848.1 → 848.2 |

## Screenshots and goldens

The suite generated 633 PNGs in `build/`. Existing capture filenames
remain usable. The dedicated tab captures follow the new order.

| Page | NORMAL | SMALL |
| --- | --- | --- |
| PLAY | [1024×768](../../build/tab-play.png) | [640×480](../../build/small-tab-play.png) |
| SOUND | [1024×768](../../build/tab-sound.png) | [640×480](../../build/small-tab-sound.png) |
| TOOL | [1024×768](../../build/tab-tool.png) | [640×480](../../build/small-tab-tool.png) |
| SAMPLE | [1024×768](../../build/tab-sample.png) | [640×480](../../build/small-tab-sample.png) |
| SONG | [1024×768](../../build/tab-song.png) | [640×480](../../build/small-tab-song.png) |
| ARRANGE | [1024×768](../../build/tab-arrange.png) | [640×480](../../build/small-tab-arrange.png) |
| SEQUENCE | [1024×768](../../build/tab-sequence.png) | [640×480](../../build/small-tab-sequence.png) |
| CHAIN | [1024×768](../../build/tab-chain.png) | [640×480](../../build/small-tab-chain.png) |
| PHRASE | [1024×768](../../build/tab-phrase.png) | [640×480](../../build/small-tab-phrase.png) |
| MODS | [1024×768](../../build/tab-mods.png) | [640×480](../../build/small-tab-mods.png) |
| FX | [1024×768](../../build/tab-fx.png) | [640×480](../../build/small-tab-fx.png) |
| MENU | [1024×768](../../build/menu.png) | [640×480](../../build/small-menu.png) |
| QUIT | [1024×768](../../build/quit.png) | [640×480](../../build/small-quit.png) |
| EXPORT | [1024×768](../../build/menu-export.png) | [640×480](../../build/small-menu-export.png) |

### Re-baselined RGB checks

The following are all changed pinned images in `tests/screens.py`.
Prefixes refer to SHA-256 of RGB scanlines including the PNG filter byte.

| Image | Old → new | Reason |
| --- | --- | --- |
| [play](../../build/play.png), complete composite | `d7ed78ac85` → `5469dc83ea` | New strip, status and X Tool / Y Help hints. |
| play, restored background | `66fe2b2c91` → same full composite above | The former restoration rectangles included the old header. The complete new screen is pinned directly, with separate badge pixel checks. |
| [sound](../../build/sound.png) | `28ada535c1` → `d3d0632905` | Merged quick controls and engine list with All Settings divider. |
| [simple-song](../../build/simple-song.png) | `a45782a0d6` → `30a831a5a5` | SONG shows settings with files and arrangement moved out. |
| [menu](../../build/menu.png) | `ee84a5f28b` → `bcb4e4d504` | Three columns, five labelled groups and direct page choices. |
| [scale-simple](../../build/scale-simple.png) | `77a8b61c82` → `9b040d0dbf` | The preview hint moved to Select + A. |
| [sample-edit](../../build/sample-edit.png) | `8f1a487a01` → `c3ca2ba9b4` | Tab strip, panel navigation and help replace the old Y undo hint. |
| [chords](../../build/chords.png) | `b11f60cda3` → `27a489de79` | Insert and delete hints use Select + A/B. |
| [help](../../build/help.png) | `89a0993232` → `d5350eb431` | SOUND help and navigation to shared Controls replace the old grid help. |
| [no-input](../../build/no-input.png) | `4e14df603f` → `f7a51f7f25` | SAMPLE header, Input label and current navigation hints. |

The MIDI OUT, meter and FX delay picker hashes stayed unchanged.
Four additional full-screen goldens pin the visible engine extras.

| Engine | NORMAL | SMALL |
| --- | --- | --- |
| Pluck | [Damping, brightness, pick and stretch](../../build/patch-pluck.png) | [Same fields](../../build/small-patch-pluck.png) |
| Granular | [Slot, root, grain ms, density, position, spray and transpose](../../build/patch-granular.png) | [Same fields](../../build/small-patch-granular.png) |

## Handheld checks still open

- Measure eight heavy tracks with REC on the Brick Pro, including callback
  peaks, overruns and UI CPU while changing tabs and scrolling SOUND.
- Check strip and grid legibility at handheld scale, particularly SEQUENCE
  and the five-tab SMALL layout. Try the shoulder hold threshold and
  Select + Up/Down panel changes with real buttons.
- Check the quit prompt during live playing and Looper Stop / Clear with
  a physical pedal. Verify actual mic and USB input, MIDI routing and
  audible continuity under load. Tests used dummy drivers, pipes,
  wrappers and virtual controllers. No device or physical audio I/O was used.
