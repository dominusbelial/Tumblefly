<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M25 · Safe setup and Simple mode

2026-12-13 · `tf-m25` · baseline `ddb67f5`

**Button remaps require a choice, confirmation and a reviewed save.**
Simple SONG now opens the same MIDI OUT editor as Advanced. SAMPLE
RECORD identifies the active input even when the Source row scrolls
off screen. The changes leave the audio engine and capture code intact.

## Controls and design

- In either mode, press **A** on **Menu → Button Setup**. The existing
  menu row now offers **Buttons**, **Sticks** and **Back**, each with a
  description. X on the menu row no longer starts setup. B or Back
  returns to the menu. Sticks starts the existing axis and click prompts,
  or reports that SDL already maps the sticks.
- Choose **Buttons** and confirm with the **current A**. Current B returns
  to the choices. During a remap, hold the **old Menu or B for two seconds**
  to cancel, including while waiting for release or retrying a duplicate.
  The original 13 prompts, rest sampling, 24,000 capture threshold, 8,000
  release threshold and six-second optional skip remain. A direction on
  a hat or axis is a distinct input. Only hat zero is usable.
- Review shows all actions, including skipped ones. Release the controls,
  then tap the **new A** to save or the **new B** to redo. A held answer
  cannot save at the three-second cancellation boundary. Waiting 15 seconds
  or holding any control for three seconds cancels. Losing focus or the
  joystick also cancels. The live map changes only after a successful remap.
  The app keeps an SDL GameController open until the manual map succeeds.
- I interpreted the first-run exception as retaining automatic completion
  on a fresh raw pad with no map or usable backup. A shipped provisional
  file still triggers automatic setup on an unmapped joystick and gets
  the review. Cancelling startup setup without a usable previous map exits.
  `--setup` still goes straight to the wizard.
- **Simple SONG → MIDI OUT → A** opens the selected track. Up from Tempo
  wraps directly to it. The export instructions occupy the last line while
  the Export row is selected. **Advanced SONG → Select + X** still works.
  L/R changes track, X rescans, Y opens shared help and B backs out one
  level. On return to Simple the selected track must be visible.
- **SAMPLE → RECORD** compares full device names. Mint marks the remembered
  input. Gold names both the unavailable preference and the active fallback.
  Source left/right switches and A rescans. The display derives status
  from existing state. A mismatch can also mean that opening the preferred
  device failed. The UI cannot distinguish a busy input from an unplugged
  one. No extra scans or opens run during drawing.
- **Y in the open page menu** shows help in either mode. Left/right
  switches between music controls and sample/setup controls. B or Y
  returns to the selected row. Holding Menu and pressing Y on PLAY
  still opens Moves.

## Simple-mode audit

The [UI harness](../../tests/ui.c) drives SDL button edges and draws
NORMAL and SMALL. The new row walk covers all Simple menu items, all
12 source types in SOUND, SONG, MIDI OUT and its three lists, RECORD,
EDIT, USE and Moves. It checks wraparound and back paths. The focused
tests cover the actions, dialogs, pickers, playback and recording.
I reviewed the relevant screenshots and compared hints with handlers.
The suite uses synthetic input and software rendering.

**Y** means the route or main action has accurate on-screen guidance.
Help includes the page-menu overview and dedicated editor overlays.
**N** means the overview omits that operation or it needs more detail.
A row may have accurate hints even when the full editor is Advanced-only.

| Feature | Simple | Advanced | Hint correct | Help correct |
| --- | --- | --- | :---: | :---: |
| HOME / PLAY, mute, transport | D-pad, A, Start. SMALL L/R swaps tile groups | Song columns, Start. FX hold X + Start mutes | Y | Y |
| Add, restore, remove | A on Add. Menu → Remove Track or source picker → Remove, confirm A | Source → Track On/Off, A + left/right | Y | N |
| Source picker and preview | PLAY X, Y toggles preview, A picks, B cancels | A on first Source row | Y | Y |
| SOUND, presets, generator controls | PLAY Y, up/down then left/right. X for Scatter, Kick or Pattern where shown | Source and Patch, A + D-pad | Y | Y |
| Randomise | Menu → Randomise | Switch to Simple for the same operation | Y | N |
| SONG tempo, key, scale | SONG rows, left/right or A on Scale | Song tempo and Source root / Song Scale | Y | Y |
| Tuning, A4, Scala | A on Scale, X, L/R presets, A apply, B back | Source → Song Scale, A then X | Y | Y |
| Chords, presets, quality | SONG → Chords, A picks, X presets, Y inserts | Source → Chords | Y | Y |
| Harmony | SOUND → Follow, Harmony, Role, Octave on non-LOOP tracks | Source harmony rows | Y | Y |
| Rhythm, meter, speed | SONG → Rhythm or last SOUND row. A for meter, L/R for track | Last Source row | Y | Y |
| Arrange, scene, exit, scale | SONG → Arrange, X capture, A for lists or cue | Song Select + A | Y | Y |
| Live scene | Up from top PLAY tiles, A recall or queue | Arrange timeline, A | Y | Y |
| MIDI OUT, ports, channel, program | SONG → MIDI OUT, A for lists, Y help | Song Select + X | Y | Y |
| LOOP library, length, slices | PLAY X → LOOP, SOUND X for library, A on Length or Start | Source X or A on matching rows | Y | Y |
| Live FX and sends | Hold L/R with D-pad, B tape stop, Select throw. SOUND Space and Echo | FX hold X for performance, Mix for sends | Y | Y |
| Master FX, delay, reverb and duck lists | Switch mode for full controls | Menu → FX, A on list rows, Y help | Y | Y |
| XY, Steer, latch and recorded moves | PLAY Menu + L/R then D-pad, A latch. Menu + X mode, Menu + Y Moves, Y help | Switch to Simple for pads. FX Select + down records a full pass | Y | Y |
| SAMPLE REC, monitor, source | Menu → Sample or Input. A scan on Source, X record or stop | Menu → Input | Y | Y |
| Master resampling | REC Source → Resample, set bars, Start then A on Record | Same, or FX Select + up | Y | N |
| LIB, play and file actions | Select + right from REC. X audition, B stop, left/right action, A run | Menu → Sample | Y | Y |
| Rename / delete dialogs | LIB action A, Start saves name, A confirms delete, B cancels | Same | Y | N |
| EDIT, trim, slices and undo | Select + right from LIB or REC Y with a sample. X audition, A apply, Y undo | Same | Y | Y |
| USE, granular and slice assignment | Select + right from EDIT. Choose mode and track, A assign | Same | Y | Y |
| Keys, note record, undo | Menu → Keys, Select for note take, Menu → Undo Note Take | Same | Y | Y |
| Jam WAV | Menu + Start or Menu → Rec Jam WAV | Same | Y | Y |
| Load, save, new, confirmation | SONG or Menu, A confirm, B cancel | Menu or Song file shortcuts | Y | N |
| Export | SONG → Export, Start | Menu → Export, Start | Y | Y |
| Mode and display size | Menu → Mode, A switches mode, X cycles scale | Same | Y | Y |
| Setup choice, confirmation, review | Menu → Button Setup → Buttons | Same | Y | Y |
| Stick calibration | Menu → Button Setup → Sticks, B cancels | Same | Y | Y |
| Help and quit | Tap Menu then Y for help. Hold Menu one second to quit | Same, plus Y in editors | Y | N |

**Small fixes.** SMALL Add no longer offers X/Y actions that do nothing.
Arrange distinguishes lists, switches, numeric edits and timeline cues.
LOOP shows its audio-only restriction in MIDI OUT. RECORD distinguishes
stop from cancel, shows the Y edit shortcut when available and retains
the monitor warning. SMALL EDIT shows B for stop or library. A reserved
axis bound to B can now leave stick setup. B returns to the choice picker.

**Proposals.** Consider short contextual help in the file, track and
sample dialogs for the N entries above, especially the effect of deleting
a WAV shared by saved songs. A dedicated Simple master FX or full tracker
editor would need more than a shortcut, since their editing gestures
conflict with PLAY. Keep those in Advanced pending a separate design.
Consider a recovery action for a syntactically valid but unwanted map
that could be invoked without relying on that map.

## Files and compatibility

| Files | Change |
| --- | --- |
| `src/platform/setup.c`, `setup.h` | Staged bindings, old-control cancellation, duplicate retry, review, redo, hold and timeout handling, explicit result |
| `src/platform/input.c` | Validate before publishing, resolve backup for keys, provisional status and axes, copy and replace safely, pass reserved axes through during stick setup |
| `src/platform/app.c` | Keep the old controller until success, handle cancel and restore stick input |
| `src/ui/ui.h`, `editor.c`, `simple.c` | Setup and help states, menu transitions, shared MIDI entry and one SONG row |
| `src/ui/draw.c`, `font.h` | Both layouts, hints, help, REC status and parentheses in device names |
| `Makefile`, `tests/ui.c`, `tests/screens.py` | Virtual clock limited to the test wizard, row walk, regression tests and PNG generation |
| `README.md` | Entry points, controls and recovery |

The config syntax is unchanged, including eleven-action legacy maps.
The wizard preserves key bindings and the valid `#sticks` values.
The writer validates a temporary replacement, copies the original bytes
through a temporary backup, then renames the replacement. A backup write
failure prevents replacement. A malformed primary cannot displace a
valid recovery copy. Startup tries the primary and then `buttons.cfg.bak`
before defaults. Recovery reads the backup in place. A valid but undesired
primary still wins, so move it aside to use the backup.

No song version, record, default MIDI route, engine, audio callback,
real-time request, launcher, shipped config, song, fixture, golden or
prototype changed. The capture implementation in `devices.c` and
`sampler.c` retains the running fallback from `ddb67f5`.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed. PCM goldens remain `c29d9a0b`, `d8ff59a9` and `63078316`.
- [make ui-test](../../build/ui-final.log) and [make sanitize-ui](../../build/san-ui.log)
  passed with the existing RGB hashes, ASan and UBSan. The suite uses
  dummy SDL, virtual controllers, fake MIDI paths, pipes, PTYs and wrapped
  audio opens. The deterministic wizard advances in 10 ms steps and
  checks the original bytes and absence of a backup at each step before
  committing. It retries a duplicate, learns an axis for A and a hat for
  B, exercises old B and Menu, times out, cancels on held A and an
  unassigned button, redoes, saves and reloads. The tests include release
  exactly at the two- and three-second deadlines, missing and malformed
  primary files, keyboard and stick recovery, and a blocked backup write.
- The UI tests enter the picker and confirmation through the current
  bindings, cancel, go back, check X cannot start setup, and enter
  both branches. They also check B on an axis in stick setup, both MIDI
  entry paths, the help overlays and both REC labels. The missing-piano
  rescan leaves the paused dummy device open.
- [Offline render comparison](../../build/compare.log) against a desktop
  binary built before editing used both factory WAVs, all four shipped
  songs, both test fixtures and six generated BRICKSYNTH versions 1–6.
  SHA-256 matched for all **12 whole masters and 38 stems**. Demo has
  102,857 frames. This checks representative legacy files, not every
  private song.
- [./build.sh](../../build/arm.log) and [./build.sh desktop](../../build/desktop.log)
  completed with zero compiler warnings in the cached Docker images.
  [ELF inspection](../../build/elf.log) shows AArch64 and x86-64 PIEs
  of 709,984 and 750,960 bytes respectively. Both require at most
  **glibc 2.29** and directly depend only on SDL2, libm and libc.

## Desktop budget

[Before](../../build/before.log) and [after](../../build/after.log)
runs of `tests/budget.c` on an Intel Core Ultra 9 285HX with GCC 15.2
and `-O3 -fno-math-errno -ffp-contract=off`. One run per binary, 20 s
of music per case. Higher multiples of real time are faster. The two
benchmark executables have identical SHA-256 hashes. These small timing
differences reflect host variability. All REC cases had zero drops.
The eight-track case retained 3,650 full blocks and 5,263 notes.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner fixture | 114.46 | 114.29 |
| Prism Drift | 129.13 | 128.36 |
| Worst | 60.39 | 59.43 |
| Eight tracks + REC + monitor | 44.66 | 43.94 |
| Same with 32 Granular voices | 30.44 | 30.43 |
| Full FX + Motion + Granular + REC + monitor | 28.49 | 28.49 |
| Eight stereo LOOP Stretch tracks | 162.19 | 161.97 |
| Owner Cut / Fade | 131.75 / 63.27 | 131.51 / 63.03 |
| Owner Fade + FX + ramp | 54.60 | 54.60 |

The two paced owner REC checks with and without T2 preview took about
10 s each at 2×. A separate [12 s dummy SDL run](../../build/live.log)
played the owner fixture with jam REC. It wrote 589,568 frames with zero
drops, skipped timings or missed callback deadlines. First-window P95
was 0.131 ms and the maximum callback was 0.323 ms.

Software SDL drawing with `tests/draw_calls.c`, mean CPU µs/frame,
[baseline](../../build/draw-before.log) and [current](../../build/ui-final.log).
Lower is faster. The extra REC status line and hints added seven peak
draw calls, 74 to 81. PLAY peak counts were unchanged.

| View | Before µs | After µs |
| --- | ---: | ---: |
| PLAY eight tiles | 1073.6 | 1060.0 |
| PLAY four tiles | 709.8 | 703.5 |
| SMALL PLAY first / second | 291.1 / 223.1 | 286.5 / 221.7 |
| SAMPLE RECORD | 235.1 | 243.8 |

## Screenshots

The harness produces local PNGs and logs under ignored `build/`.
The blocking wizard retains its original logical canvas in both layouts.

| Screen | NORMAL | SMALL |
| --- | --- | --- |
| Setup entry | [Menu](../../build/setup-menu.png) | [Menu](../../build/small-setup-menu.png) |
| Choice | [Picker](../../build/setup-choice.png) | [Picker](../../build/small-setup-choice.png) |
| Confirmation | [Current map](../../build/button-confirm.png) | [Current map](../../build/small-button-confirm.png) |
| Wizard | [Prompt](../../build/button-prompt.png) · [Retry](../../build/button-duplicate.png) · [Review](../../build/button-review.png) | Same canvas |
| Stick setup | [Axes](../../build/stick-setup.png) · [Clicks](../../build/stick-click.png) | [Axes](../../build/small-stick-setup.png) · [Clicks](../../build/small-stick-click.png) |
| Menu help | [Music](../../build/simple-help.png) · [Setup](../../build/setup-help.png) | [Music](../../build/small-simple-help.png) · [Setup](../../build/small-setup-help.png) |
| Simple MIDI OUT | [Row](../../build/simple-midi-row.png) · [Editor](../../build/simple-midi.png) | [Row](../../build/small-simple-midi-row.png) · [Editor](../../build/small-simple-midi.png) |
| Shared MIDI help | [Help](../../build/midi-help.png) | [Help](../../build/small-midi-help.png) |
| Active preference | [Remembered](../../build/input-remembered.png) | [Remembered](../../build/small-input-remembered.png) |
| Missing preference | [Fallback](../../build/input-fallback.png) | [Fallback](../../build/small-input-fallback.png) |

## Open device checks

1. On a disposable data copy, test the physical Menu and B hold timings,
   optional skips, held triggers, stick drift and the readability of the
   review on both handheld sizes. Check controller continuity after
   cancelling a manual remap.
2. With the piano unplugged, confirm the actual USB name is recognizable
   after shortening and playback stays continuous on entering SAMPLE.
   Reconnect, rescan and check Simple MIDI OUT on the external instrument.
3. Recheck the eight-track recording load at the usual handheld governor
   and core count. Compare audio around 33% of one core, peak callback
   near 2.55 ms, zero overruns and UI around 7–16%. Check sustained REC
   and controller responsiveness during setup.

No handheld, physical audio or MIDI device, ARM execution, power-loss
test, deployment or push was performed.
