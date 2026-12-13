<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M23 · Other handhelds

2026-12-13 · branch `tf-m23` · baseline `4d4ce6e`

**Ready for handheld testing.** Three local archives contain the same
AArch64 executable. Desktop checks cover both layouts, controller input,
audio fallback, package startup and song compatibility. I had no handheld and published no release. The brief requests
upstream checks and also says “no real Network access is allowed” for
those platform docs. I followed the network restriction. The PortMaster
and NextUI conventions below still need confirmation against current
upstream examples.

| Package | Entry point | Writable location | Contents |
| --- | --- | --- | --- |
| [Stock TrimUI](../../build/Tumblefly-TrimUI.zip) | `Apps/Tumblefly/launch.sh` | App directory | [Tree](../../build/Tumblefly-TrimUI.zip.tree) |
| [PortMaster](../../build/tumblefly.zip) | `Tumblefly.sh` in the ports directory | `tumblefly/data/` | [Tree](../../build/tumblefly.zip.tree) |
| [NextUI](../../build/Tumblefly-NextUI.zip) | `Tools/{tg5040,tg3040}/Tumblefly.pak/launch.sh` | `$USERDATA_PATH/Tumblefly/` | [Tree](../../build/Tumblefly-NextUI.zip.tree) |

Links under `build/` point to ignored files in this worktree.
[Install](../../README.md#install) · [Porting checklist](../PORTING.md) ·
[Archive checksums](../../build/checksums.txt)

## Display and controls

- **Menu → Mode → X** cycles AUTO, NORMAL and SMALL without switching modes.
  A still changes mode. B closes the menu. The shared row avoids adding a
  third menu column or changing the normal menu grid. The new hint is
  visible while Mode is highlighted. The preference is local to
  `settings.cfg`. Missing and unrecognized values default to AUTO.
- The handheld window uses the current desktop fullscreen mode. AUTO
  queries the renderer at startup and on window size changes. If the
  short side is under 600 or a fitted 1024×768 canvas would be below
  75%, it chooses 640×480. These conditions reduce to height under 600
  or width under 768. The 720×720 case fits 720×540, about 70% of NORMAL.
  Both canvases stay centred with background-colour bars. No extra
  widescreen columns.
- **PLAY** uses the selected enabled tile's position, including ADD, to
  choose its page. The D-pad moves within a 2×2 page. Up at its top
  opens Scene. Tap either shoulder to swap halves, keeping the relative
  position or clamping to the last available tile. One-page songs retain
  tab cycling. Use Menu for tabs on two-page songs, or Y for SOUND.
  Shoulder holds still repeat or filter. B and Select retain tape stop and
  throw. Page changes update selection only. No song mask or audio state
  is removed. Muting T8 and changing pages kept the mute and playback.
- Primary SOUND and SONG fields use 4× glyphs where they fit, tile titles
  and most values use 3×, and hints and dense labels use 2×. These are
  28, 21 and 14 physical pixels high at 640×480. Long names and
  secondary details sometimes use a smaller size than their Brick
  counterparts. SMALL reuses the animated instruments. Compact lists
  scroll around the highlight, and some current choices use a gold
  underline. SAMPLE Edit shows one group of seven controls at a time.
- **Still scaled in SMALL** are Advanced Song, Chain and Phrase (linked
  tracker grids and sidebar), Patch and Mods (parameter, zone and route
  columns), Source including Life and Rain editing (shared geometry and
  hit coordinates), FX Mix/Space/Dynamics (paired controls, meters and
  performance state), Export (plan and progress), and Arrange and Live
  Scene (eight-block strip and scene comparison). These bodies need
  separate navigation and column changes to preserve their simultaneous
  context. Their header, hints, menus and pickers use SMALL. The
  orchestrator-owned button wizard still uses its original canvas.

## Changes by file

| Files | Implementation |
| --- | --- |
| `src/ui/layout.c`, `ui.h`, `record.c`, `editor.c` | Output classification, logical canvas, tile selection, Menu action and persisted `ui_scale AUTO\|NORMAL\|SMALL` |
| `src/ui/draw.c`, `small.h` | Shared value formatting and illustrations, SMALL screens, lists, status, dialogs, help and hints. Software SDL batches horizontal runs of opaque glyph pixels. Accelerated rendering keeps the existing atlas |
| `src/main.c`, `src/platform/app.c` | `TUMBLEFLY_DATA` or binary directory, fullscreen, resize handling, controller lifecycle and setup fallback |
| `src/platform/input.c`, `input.h` | SDL GameController events, mapping database, filtering of duplicate raw joystick events and cancellation on removal |
| `src/platform/devices.c` | Check for a configured named ALSA PCM after default open failure |
| `packaging/portmaster/{Tumblefly.sh,port.json}`, `packaging/nextui/launch.sh`, `packaging/run.sh` | Frontend startup and logging, seed missing songs and samples without replacing user files |
| `tools/package.py`, `Makefile`, `docker/Dockerfile.desktop` | Allowlisted ZIP payloads, test targets and explicit Python dependency for screenshot generation |
| `.github/workflows/handhelds.yml` | SHA-pinned actions. PR, manual and tag builds test and upload artifacts. Only a pushed v* tag enables the release job and write permission, using the default token |
| `tests/ui.c`, `screens.py`, `draw_calls.c`, `audio.c`, `packages.py` | Display matrix, RGB comparisons, gameplay, controller, performance, ALSA and package checks |
| `README.md`, `docs/PORTING.md` | Installation, storage, shortcuts, hardware feedback and pull requests |

A saved non-provisional map wins. Otherwise SDL uses firmware,
`SDL_GAMECONTROLLERCONFIG` or a database next to the executable. A usable
mapping needs directions, face buttons, Start, Back, shoulders and a Menu
control (Guide, right stick click, then left trigger). Incomplete mappings
fall back to the wizard. Manual Button Setup remains available. Only stock
ships its existing provisional file. PortMaster loads control.txt and
optional device_info.txt, calls get_controls, passes the SDL mapping,
uses ESUDO only for missing executable permission and calls pm_finish
where supplied. Direct SDL input avoids duplicate gptokeyb events. The
port uses a PLAY screenshot and the project's existing icon as cover.
Both new launchers leave clock, power and gain policy to the firmware.

The ALSA default still opens with NULL first. Only after failure, with
the ALSA driver and no user AUDIODEV, the app queries libasound's loaded
configuration via SDL's dynamic loader. This includes private names with
no enumeration hints. Missing APIs or PCMs preserve the original error.
SAMPLE uses successful open state to avoid presenting a failed default as
a live input. A rescans. Resampling remains available without a mic.
No changes to setup.c, stock launch.sh, buttons.cfg, request_realtime,
CAPTURE_DEFAULT enumeration, sampler.c, engine, songs, fixtures or proto.
No CPU affinity or online-core assumption was added to the app.

## Evidence

- [make test](../../build/test.log), [make sanitize](../../build/sanitize.log),
  [make ui-test](../../build/ui-final.log) and [make sanitize-ui](../../build/sanitize-ui-final.log)
  all passed. These ran native engine tests and Bullseye dummy SDL tests.
  Inputs included
  a mapped virtual gamepad with a generated database beside the binary,
  the guided virtual joystick, a private ALSA configuration with wrapped
  opens and fake MIDI nodes. No real sound or MIDI device was used.
- [Whole-song comparison](../../build/compare.log) ran baseline and
  final desktop executables with both factory samples on the four shipped
  songs, both fixtures and generated BRICKSYNTH 1–6 songs. All 12 stereo
  masters and 38 stems matched byte for byte. Demo stayed at 102,857
  frames. Existing PCM goldens passed unchanged. No song format or
  version change. ARM rendering and private songs were not compared.
- [Dummy application](../../build/live.log) ran the desktop executable
  for 12 seconds with SMALL forced in a separate data path containing
  spaces. REC wrote 591,104 frames under that path, zero drops, 0.092 ms
  first-window P95, 0.246 ms maximum, zero missed deadlines. Dummy pacing
  differs from hardware.
- [ARM build](../../build/arm.log) and [desktop build](../../build/desktop.log)
  ran `./build.sh` and `./build.sh desktop` with cached Docker images,
  no compiler warnings. [ELF inspection](../../build/elf.log) found
  667,336-byte AArch64 and 708,656-byte x86-64 PIEs, both requiring
  at most glibc 2.29 and only SDL2, libm and libc directly.
- [make packages](../../build/packages.log) ran ShellCheck 0.11.0 on the
  Bash port launcher and both POSIX sh scripts. It checked ZIP CRCs,
  paths, executable flags, metadata, shared binary bytes, stock launcher
  and map, and ran the new launchers twice with fake frontend variables
  and an executable stub. Setup, log redirection, exit status, cleanup
  and preservation of a modified sample passed. ShellCheck was unpacked
  locally under build after checking its package digest. No system install.
- Parsed the workflow YAML and checked triggers and 40-character pins
  locally. No GitHub Actions run, fresh image build, tag, push or release.

## Screenshots

The tests render all 132 existing captures in each layout plus five
additional SMALL states. Twelve deterministic NORMAL frames are compared
by SHA-256 of uncompressed RGB scanlines against the original executable's
UI tests. They include PLAY, SOUND, SONG, Menu, Scale, Sample Edit, MIDI,
Meter, Delay, Chords, Help and absent input. Time-dependent generator
animation and changing progress frames are outside that pixel assertion.

A [separate comparison](../../build/frame-diff.log) matched **132 of 132**
NORMAL PNGs byte for byte. I built isolated copies of each revision with
the baseline UI driver, a fixed generator seed source and a fixed picker
animation time. In those copies only, the motion assertion checked for
a stationary tile. The regular UI suites still check for movement with
the clock running. The new scale hint when Mode is focused is an
intentional visible change outside the baseline captures.

| Output | AUTO | Forced NORMAL | Forced SMALL |
| --- | --- | --- | --- |
| 640x480 | [SMALL](../../build/layout-640x480-AUTO.png) | [NORMAL](../../build/layout-640x480-NORMAL.png) | [SMALL](../../build/layout-640x480-SMALL.png) |
| 720x720 | [SMALL](../../build/layout-720x720-AUTO.png) | [NORMAL](../../build/layout-720x720-NORMAL.png) | [SMALL](../../build/layout-720x720-SMALL.png) |
| 1280x720 | [NORMAL](../../build/layout-1280x720-AUTO.png) | [NORMAL](../../build/layout-1280x720-NORMAL.png) | [SMALL](../../build/layout-1280x720-SMALL.png) |
| 1024x768 | [NORMAL](../../build/layout-1024x768-AUTO.png) | [NORMAL](../../build/layout-1024x768-NORMAL.png) | [SMALL](../../build/layout-1024x768-SMALL.png) |
| 1920x1080 | [NORMAL](../../build/layout-1920x1080-AUTO.png) | [NORMAL](../../build/layout-1920x1080-NORMAL.png) | [SMALL](../../build/layout-1920x1080-SMALL.png) |

All 15 combinations ran in dummy SDL windows. The test checks logical
dimensions and every pixel outside the fitted canvas. The screenshot
converter checks the right edge of the SMALL hint bar.

| 640×480 area | Examples |
| --- | --- |
| PLAY | [Page 1](../../build/small-play-1.png) · [Page 2](../../build/small-play-2.png) · [Mute](../../build/small-muted.png) · [Repeat](../../build/small-repeat.png) · [Keys](../../build/small-keys.png) |
| Main controls | [SOUND](../../build/small-sound.png) · [SONG](../../build/small-simple-song.png) · [Menu and scale](../../build/small-ui-scale.png) · [Help](../../build/small-help.png) · [Message](../../build/small-message.png) · [Confirm](../../build/small-confirm.png) |
| SAMPLE | [No input](../../build/small-no-input.png) · [Record](../../build/small-sample-record.png) · [Library](../../build/small-sample-library.png) · [Edit](../../build/small-sample-edit.png) · [Use](../../build/small-sample-use.png) · [Rename](../../build/small-sample-rename.png) · [Delete](../../build/small-sample-delete.png) |
| Musical choices | [Source](../../build/small-picker.png) · [Scale](../../build/small-scale-simple.png) · [Tuning](../../build/small-tuning.png) · [Scala](../../build/small-tuning-scala.png) · [Chords](../../build/small-chords.png) · [Chord](../../build/small-chord-pick.png) · [Presets](../../build/small-chord-presets.png) |
| Time and scenes | [Rhythm](../../build/small-rhythm.png) · [Meter](../../build/small-meter.png) · [Scene](../../build/small-arrange-pick.png) · [Transition](../../build/small-arrange-exit.png) · [Scene scale](../../build/small-arrange-scale.png) |
| LOOP and FX | [Sample](../../build/small-loop-library.png) · [Length](../../build/small-loop-length.png) · [Slice](../../build/small-loop-slices.png) · [Delay](../../build/small-fx-delay.png) · [Reverb](../../build/small-fx-reverb.png) · [Duck key](../../build/small-fx-key.png) |
| MIDI | [Out](../../build/small-midi-out.png) · [Port](../../build/small-midi-devices.png) · [Channel](../../build/small-midi-channel.png) · [Program](../../build/small-midi-program.png) · [Help](../../build/small-midi-help.png) |

## Desktop budget

[Three alternating runs](../../build/medians.log) used an Intel Core Ultra
9 285HX. The engine benchmark used native GCC 15.2, affinity 2 and 4,
`-O3 -fno-math-errno -ffp-contract=off`. Results are median multiples
of real time, higher is faster. The optimized before/after benchmark
executables themselves passed `cmp`. All recording cases reported zero
drops. The eight-track stress case retained 3,650 full blocks and 5,263
notes. The measured differences include run-to-run host variation.

| 20 seconds of audio | Before × | After × |
| --- | ---: | ---: |
| Owner as saved | 120.35 | 119.83 |
| Owner + REC | 122.08 | 120.87 |
| Owner + REC + T2 preview | 113.29 | 112.13 |
| Prism Drift | 128.86 | 128.55 |
| Worst | 60.42 | 59.73 |
| Eight tracks + REC + monitor | 44.45 | 44.09 |
| Same with 32 granular voices | 30.56 | 30.45 |
| Full FX + motion + granular + REC + monitor | 28.45 | 28.42 |
| Eight stereo LOOP Stretch tracks | 163.01 | 162.12 |
| Owner CUT / FADE | 131.90 / 63.21 | 132.02 / 63.21 |
| Owner FADE with FX and ramp | 54.66 | 54.74 |


For drawing, the same three alternating runs used Bullseye GCC 10.2.1,
SDL software rendering on dummy video and host CPU 6. Each entry is the
median of the runs' mean microseconds per playing frame. The test runs
257 frames per case, per tile for pickers. Lower is faster.

| Screen | Before µs | After µs |
| --- | ---: | ---: |
| NORMAL Tools | 677.7 | 669.2 |
| NORMAL Motion | 859.4 | 851.9 |
| NORMAL Owner, eight tracks | 1109.1 | 1098.2 |
| NORMAL Owner, four tiles | 739.1 | 732.0 |
| NORMAL Source picker | 281.9 | 257.7 |
| NORMAL Scale picker | 166.5 | 146.9 |
| SMALL Owner, page 1 | — | 296.1 |
| SMALL Owner, page 2 | — | 227.3 |

Software rendering reuses horizontal glyph runs. Opaque picker backgrounds
use ARGB8888 with blending disabled to avoid repeated pixel conversion.
Source peaked at 87 calls per frame, down from 88. Scale stayed at 39.
SMALL PLAY peaked at 230 calls on page 1 and 139 on page 2. These desktop
measurements do not establish the cost on an accelerated handheld display.

## Open hardware checks

- **Stock Brick Pro, orchestrator** — Confirm 1024×768 NORMAL, saved
  bindings and first-run setup, default audio with and without USB, and
  mic gain and governor restoration on exit. Repeat the eight-heavy-track
  REC test against the M13 budget of roughly 33% of one core for audio,
  2.55 ms maximum callback, zero overruns and 7–16% UI.
- **RG40XX H, owner's friend** — Record the muOS or Knulli version and
  check AArch64 userspace, glibc, SDL, PortMaster discovery, launcher
  path, permissions and return to the frontend. Check the actual Menu
  binding and face labels. At 640×480 check readability, shoulder taps
  and holds, mute across pages, REC, export and persistence after update.
  Verify “No input” without capture and try USB audio and MIDI if available.
- **NextUI** — Confirm Tools discovery on Brick and Smart Pro, the
  `tg5040` and `tg3040` directories, `USERDATA_PATH`, executable permissions
  and save retention. Check renderer dimensions and centred bars on
  widescreen, mapping, audio, sleep and quit. Confirm that firmware power
  and mixer policies work with the new launchers.

Other PortMaster distributions, upstream catalogue acceptance and real
controller, audio and MIDI hardware remain unverified.
