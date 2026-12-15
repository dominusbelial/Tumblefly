<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M43 · Header status, messages and clipping

2026-12-14 · Worktree and branch `tf-m43` · Baseline `4aed01b`

The status strip keeps the transport and tempo visible while recording,
queuing scenes and using the looper. A dedicated message line leaves the
list and both hint rows readable. The layout test checked **3,142 rendered
layers with zero collisions or overflows**. The desktop releases produced
**25 identical masters and 69 identical dry stems**. Handheld performance
and physical display checks remain with the orchestrator.

[All 33 tab captures at native resolution](TF-M43-tabs.png) · [Eight SMALL detail captures](TF-M43-details.png)

## Layout and controls

- The scrolling tab strip has five visible tabs on SMALL and seven on
  NORMAL. The next line has fixed positions for PLAY, STOP or the count-in,
  BPM, one badge, the metronome, Wi-Fi, callback timing and CPU. Recording
  drops take the timing slot. Pickers, help, the looper and Transfer use
  the same status slots at the top with their own title on the next line.
- **Badge priority, highest first** is REC (jam timer, tool, tape or
  input), NOTES REC with track number, FILL, LOOP, then count-in. The
  transport itself shows the remaining beats even when the badge is busy.
  The looper reports the current bar and length, for example **LOOP ▶ 3/8**,
  or the deck state including ARM, REC, DUB and STOP. Leaving the deck
  keeps its badge available on every tab.
- The second status line carries the scene and chord. A queued jump shows
  NEXT and the target letter in place of the chord. END NEXT and ENDS NOW
  indicate the last two bars of a one-shot arrangement. On PLAY the
  selected track shows STICK FX or STICK STEER. **Menu + X** switches
  modes. A gold STEER tag appears only on tracks in that mode.
- The fixed footer reserves y=422–435 on SMALL and y=682–702 on NORMAL
  for progress, tap tempo, a timed message or a saved-scene notice, in
  that order. General messages including the mic warning last 3.2 seconds.
  Undo, redo and scene notices last 1.8 seconds. The two hint lines
  remain available throughout. Long labels use the available width and
  end in three dots when needed.
- A shared scrollbar marks the visible range on lists with hidden items.
  All eight SONG rows and the grouped Pages menu fit at once in both
  layouts. They need no scrolling. In presets, left/right moves through
  categories and up/down selects sounds. Fourteen categories fit under
  the column headings. Arrows indicate additional categories. The sound
  list has its own scrollbar.
- **A YES / B NO** appears in the same box for every confirmation.
  Action values read OPEN. Load and Save first show a slot selector
  with **A CHOOSE / B BACK**. Tempo confirmation retains left/right
  for half, original and double tempo.
- On FX, hold **Select** and tap **Left/Right** to jump to the first row
  of MIX, SPACE, DYNAMICS, COMP or PUMP. Selection wraps both ways.
  **L/R** still changes tabs. **Up/Down** steps through rows and holding
  **X** brings up the performance controls.

## Changes by file

| File | Work |
| --- | --- |
| `src/ui/draw.c` | Shared status, toast, text fitting, scrollbars, confirmation box, hints and help. Reworked PLAY, TOOL, SAMPLE, FX, ARRANGE, tracker grids, MODS, menu, presets and picker geometry. |
| `src/ui/small.h` | Four-tile layout, two-line status clearance, native list and editor geometry, compact picker and sample panels. Shares the tab, grid, arrangement and live FX renderers. |
| `src/ui/looper_draw.h` | Deck and MIDI list scrolling, input name fitting, action values and shared prompts. |
| `src/ui/font.h` | Playback triangle for the looper badge. |
| `src/ui/editor.c`, `src/ui/ui.h` | Shared FX group boundaries, jump handling, history message format, device label capacity and test-only drawing hooks. |
| `src/ui/history.c` | Compact track labels such as PRESET T1. |
| `src/ui/sampler.c` | Emit the timed monitor status or feedback warning on a monitor change. Default device handling is unchanged. |
| `Makefile`, `tests/ui.c` | Enable geometry checks in the UI test only. Exercise priority, timeout, names, groups, category scrolling, prompts and square rendering. |
| `tests/screens.py` | RGB hashes, screenshot inventory, STEER and plain tile pixel checks, square letterbox checks. |
| `README.md` | Header priority, controls, timed messages, looper states, stick mode and FX navigation. |
| `docs/reports/TF-M43-*.png` | Lossless contact sheets assembled from the software SDL captures. |

## Verification

| Check | Desktop result |
| --- | --- |
| [make test](../../build/test.log) | Passed. |
| [make sanitize](../../build/sanitize.log) | Passed with ASan and UBSan. Both engine targets used engine objects compiled once per flag set with the Makefile flags and supplied via `ENGINE`. |
| [make ui-test](../../build/ui.log) | Passed with dummy SDL audio and video, virtual controller, fake MIDI, loopback Transfer, wrapped audio calls, PTY, screenshot and draw budget checks. |
| [make sanitize-ui](../../build/sanitize-ui.log) | Passed with ASan and UBSan. The final rerun reused engine objects compiled with the same sanitizer flags in the desktop image. |
| [./build.sh](../../build/arm.log) | AArch64 PIE, 1,034,176 bytes, zero warnings. |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 1,101,472 bytes, zero warnings. |
| [ELF inspection](../../build/elf.log) | Highest required version GLIBC_2.29 on both. Direct dependencies remain `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`. |
| `git diff --check` | Passed. |

The test measures actual formatted and fitted glyph boxes, the metronome
and CPU bar in common coordinates for the 640 and 1024 logical canvases.
It checks every label against earlier labels on the same layer and against
the canvas edges. A prompt starts a new layer after checking its background.
The reserved message band is checked against text and rectangles, including
selection highlights, even when no toast is present. The hooks are excluded
from release and draw-budget binaries.

The tab checks exercise AUTO, SMALL and NORMAL at 640×480, 720×720,
1024×768, 1280×720 and 1920×1080. They check selected tabs, overflow
arrows, letterboxing, crowded status combinations and a visible toast.
The capture path draws the editor, picker, help and confirmation states
on 640×480, 720×720 and 1024×768 surfaces. The square AUTO canvas occupies
720×540 with 90-pixel bands. The test emits 688 distinct PNGs in
[build](../../build/), including the square tab captures. The other square
states are checked in memory. The platform button wizard remains separate.

### Audio and compatibility

No engine, callback, song record, file version, saved preference or asset
changed. Both desktop releases used the same samples and
`--render … --whole --stems`. Full directory comparisons and SHA-256
manifest comparisons were identical.

| Inputs | Masters | Dry stems | Manifests |
| --- | ---: | ---: | --- |
| Every shipped song, both fixtures and generated one-note BRICKSYNTH v1–8 songs | 17 | 48 | [Before](../../build/old.sha) and [after](../../build/new.sha) |
| Engine test songs rolls, old-pads, mixed-pads, pass, sticks, arpeg, pump and clip | 8 | 21 | [Before](../../build/extra-old.sha) and [after](../../build/extra-new.sha) |

The startup demo rendered 102,857 frames with SHA-256
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Legacy coverage used generated songs and the repository fixtures. No
private song collection was examined.

## Desktop performance

[Before](../../build/before.log) and [after](../../build/after.log) runs
of `tests/budget.c` used native GCC with the Makefile release flags. The
two benchmark binaries have the same SHA-256. Higher multiples of realtime
mean faster rendering. All recording cases reported zero drops, including
both paced 2× preview runs.

| 20 seconds of audio | Before | After |
| --- | ---: | ---: |
| Demo | 135.48× | 135.35× |
| Owner four tools | 115.51× | 115.17× |
| Eight heavy tracks, REC and monitor | 45.87× | 46.14× |
| Same with eight live layers | 44.88× | 45.23× |
| Full FX, Motion, 32 Granular voices, eight tracks and REC | 27.41× | 27.51× |
| Eight arpeggiators, ladder, full FX, Motion, Voice and REC | 28.62× | 29.85× |
| Eight stereo LOOP STRETCH tracks with sends | 163.43× | 156.65× |
| Owner arrangement, fade, FX and tempo ramp | 55.02× | 54.40× |

The last case's maximum block time was 0.335 ms before and 0.464 ms
after. These are individual desktop runs of the same engine. Timing
variation includes host scheduling.

The [baseline](../../build/ui-before.log) and [final](../../build/ui.log)
SDL software draw tests report CPU time per frame in microseconds and peak
draw calls. The existing draw limits were unchanged.

| View | Before µs | After µs | Before calls | After calls |
| --- | ---: | ---: | ---: | ---: |
| Tools playing | 668.2 | 654.0 | 258 | 254 |
| Motion playing | 837.8 | 821.2 | 188 | 182 |
| Owner playing | 1082.3 | 1062.7 | 362 | 350 |
| Owner four tiles | 726.1 | 717.3 | 258 | 254 |
| SMALL Owner page 1 | 293.0 | 269.4 | 243 | 238 |
| SMALL Owner page 2 | 257.3 | 232.2 | 152 | 147 |
| Tool picker playing | 275.0 | 277.4 | 88 | 90 |
| Scale picker playing | 143.1 | 134.4 | 39 | 39 |
| Sample Edit | 287.7 | 291.2 | 114 | 116 |
| Sample Delete | 321.4 | 927.5 | 35 | 80 |

The largest additional cost is the sample-delete confirmation. It draws the
library behind the prompt and blends the exposed margins. The final version
skips blending beneath the opaque box. The measured increase was about
0.61 ms per frame while that dialog is open. Its peak was 80 calls against
the existing limit of 247. Check the modal on the handheld during playback.

## Screenshot baselines

The 16 previous RGB hashes were updated individually. All now include
the fixed status positions and reserved footer. The table gives the
additional visible changes and the first ten digits of each SHA-256.

| Golden | Before | After | Reason |
| --- | --- | --- | --- |
| [play](../../build/play.png) | `5469dc83ea` | `a47405cfd3` | Selected stick mode in the header and plain tiles without FX tags. |
| [sound](../../build/sound.png) | `d3d0632905` | `95574ae213` | Fitted settings columns and OPEN on the save action. |
| [simple-song](../../build/simple-song.png) | `30a831a5a5` | `4b9ddeb6bf` | All eight settings share aligned values and stay visible. |
| [menu](../../build/menu.png) | `bcb4e4d504` | `321f4db7f8` | Fitted group and item text with the full tab header above. |
| [scale-simple](../../build/scale-simple.png) | `9b040d0dbf` | `25251e54b8` | Picker title below status and inset scale names. |
| [sample-edit](../../build/sample-edit.png) | `c3ca2ba9b4` | `570cfedb0c` | Edit panel and action labels clear the notification line. |
| [midi-out](../../build/midi-out.png) | `d21faa4d22` | `d225f4fa61` | MIDI title beneath status and device column fitted to width. |
| [meter](../../build/meter.png) | `e59ce4e386` | `1b20766927` | Meter picker title and choices below the status strip. |
| [fx-delay](../../build/fx-delay.png) | `e270849523` | `3eb784b0b7` | Delay picker title below status and revised hints. |
| [chords](../../build/chords.png) | `27a489de79` | `e04f2e298c` | Chord editor heading separated from transport and chord status. |
| [help](../../build/help.png) | `d5350eb431` | `f480e94960` | Help now shows status above a fitted heading. |
| [no-input](../../build/no-input.png) | `f7a51f7f25` | `3ee3c1e72b` | Record controls, scan action and hints fit around the message band. |
| [patch-pluck](../../build/patch-pluck.png) | `8d19ab791c` | `5686c3a665` | Shared SOUND list and scrollbar with fitted Pluck fields. |
| [patch-granular](../../build/patch-granular.png) | `efacdf8c3e` | `386cdbff41` | Shared SOUND list and scrollbar with fitted Granular fields. |
| [small-patch-pluck](../../build/small-patch-pluck.png) | `431a864ec2` | `dd79d9d7c6` | Compact SOUND rows and Pluck values under the five-tab strip. |
| [small-patch-granular](../../build/small-patch-granular.png) | `1a3590e3ad` | `b118fef58c` | Compact SOUND rows and Granular values under the five-tab strip. |

The 25 new hashes cover [PLAY with loop](../../build/play-loop.png),
[simultaneous jam, notes, fill, loop, click, Wi-Fi and chord](../../build/header-worst.png)
and [19 categories](../../build/categories-19.png) on both NORMAL and SMALL,
plus all 19 confirmations on NORMAL. The category fixture includes the
pack, Instruments and My Sounds. Each confirmation also has a SMALL PNG
and an assertion on the square render.

| Confirmation | NORMAL | SMALL |
| --- | --- | --- |
| New song | [confirm-new](../../build/confirm-new.png) | [small-confirm-new](../../build/small-confirm-new.png) |
| Load song | [confirm-load](../../build/confirm-load.png) | [small-confirm-load](../../build/small-confirm-load.png) |
| Save song | [confirm-save](../../build/confirm-save.png) | [small-confirm-save](../../build/small-confirm-save.png) |
| Remove track | [confirm-remove](../../build/confirm-remove.png) | [small-confirm-remove](../../build/small-confirm-remove.png) |
| Clear arrangement | [confirm-arrangement](../../build/confirm-arrangement.png) | [small-confirm-arrangement](../../build/small-confirm-arrangement.png) |
| Clear loop | [confirm-loop](../../build/confirm-loop.png) | [small-confirm-loop](../../build/small-confirm-loop.png) |
| Delete layer | [confirm-layer](../../build/confirm-layer.png) | [small-confirm-layer](../../build/small-confirm-layer.png) |
| Quit | [confirm-quit](../../build/confirm-quit.png) | [small-confirm-quit](../../build/small-confirm-quit.png) |
| Change song with live layers | [confirm-change](../../build/confirm-change.png) | [small-confirm-change](../../build/small-confirm-change.png) |
| Set song tempo | [confirm-tempo](../../build/confirm-tempo.png) | [small-confirm-tempo](../../build/small-confirm-tempo.png) |
| Clear Markov memory | [confirm-markov](../../build/confirm-markov.png) | [small-confirm-markov](../../build/small-confirm-markov.png) |
| Clear moves | [confirm-moves](../../build/confirm-moves.png) | [small-confirm-moves](../../build/small-confirm-moves.png) |
| Replace moves | [confirm-replace](../../build/confirm-replace.png) | [small-confirm-replace](../../build/small-confirm-replace.png) |
| Update scene | [confirm-scene](../../build/confirm-scene.png) | [small-confirm-scene](../../build/small-confirm-scene.png) |
| Replace rings | [confirm-rings](../../build/confirm-rings.png) | [small-confirm-rings](../../build/small-confirm-rings.png) |
| Save seed row | [confirm-seed](../../build/confirm-seed.png) | [small-confirm-seed](../../build/small-confirm-seed.png) |
| Redo buttons | [confirm-buttons](../../build/confirm-buttons.png) | [small-confirm-buttons](../../build/small-confirm-buttons.png) |
| Delete My Sound | [confirm-sound](../../build/confirm-sound.png) | [small-confirm-sound](../../build/small-confirm-sound.png) |
| Delete sample | [confirm-sample](../../build/confirm-sample.png) | [small-confirm-sample](../../build/small-confirm-sample.png) |

## Handheld follow-up

All measurements and screenshots here use desktop binaries or SDL software
surfaces. The AArch64 build was inspected without running it. No device,
physical sound input, real MIDI hardware or hardware-accelerated screen
was exercised. The automated geometry checks cover the rendered states
and text bounds. They do not evaluate every possible animation frame,
font contrast on a panel or unusual user data.

- Does eight-track playback with REC, metronome and Wi-Fi remain within
  the handheld callback and UI budgets, including opening a confirmation?
- Are the SMALL tab labels, category arrows, tracker cells, long device
  names and gold STEER tag legible on 640×480 and square panels?
- Does the looper position stay easy to follow through arm, record, dub,
  stop and restart with a physical input and controller?

## Contact sheets

The first sheet preserves native pixels for every tab. Columns run from
640×480 to 720×720 to 1024×768. Select the image to inspect at full size.

[![All eleven tabs at three display sizes](TF-M43-tabs.png)](TF-M43-tabs.png)

[![SMALL status, stick, MODS, messages, category and confirmation captures](TF-M43-details.png)](TF-M43-details.png)
