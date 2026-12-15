<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M44 · Reach, colour, naming and help

2026-12-15 · Worktree and branch `tf-m44` · Baseline `bdc634b`

All eleven tabs now have two rows of hints and their own help page in
both layouts. The UI tests checked **4,218 label layers with zero collisions
or overflows**. On each of two desktop runtimes, the before and after
renders matched byte for byte across **25 masters and 69 dry stems**.
Handheld timing, display and controller checks are still open.

## Controls and design

- Tap **L/R** to move between tabs in either layout. On ARRANGE use
  **Left/Right** on the timeline to select a block. PLAY keeps its held
  shoulder effects. Pickers and Keys retain their local controls.
- On SMALL PLAY, **Right** past the edge of page one enters the same row
  on page two. **Down** past the bottom preserves the column. Left or Up
  crosses back. The cursor stops at the last available tile on a short
  page, including Add Track. **Up** from the first row on page one opens
  live scenes. The header shows 1/2 or 2/2 only when paging is needed.
- Hold **L or R** and press **Up/Down** on any of the four lists below.
  The first direction uses the shoulder as a modifier immediately.
  Repeating directions continues the jumps. Releasing the shoulder
  after a jump leaves the tab in place.

| Tab | Jump |
| --- | --- |
| SOUND | Nine rows. Crossing All Settings lands on its first editable row, Engine. |
| TOOL | A visible page of 17 rows on NORMAL or 13 on SMALL, clamped to the list. |
| SONG | Four rows. All eight fit at once, so this moves halfway through the list. |
| FX | First row of the previous or next group, wrapping both ways. Select + Left/Right still works. |

- Hold **Menu** and tap **Up** to toggle the metronome. Hold both for
  **200 ms** to open settings without changing the click or triggering
  quit. The first release also checks elapsed time in case the frame
  update has yet to run. B or Menu restores the prior tab or picker and
  row. Entering settings from Rhythm still returns to Rhythm.
- **Y** opens tab help. Left/Right switches to **More Controls** and back.
  **B** or **Y** closes help. In **Keys**, use **Menu + Y** so all eight
  pads can play notes. The header shows the track and shortcut. Changing
  context releases held pads. The X tool prompt is hidden in Keys.
- Hint pairs follow D-pad, A, B, X, Y, Start, L/R, Select, Menu order.
  Each tab displays six to eight relevant pairs at the same 2× font size.
  Row actions change with the selection. Editors, pickers and active
  performance controls keep their own hints. Each tab help page uses
  aligned button and action columns with at most ten rows.
- Mint marks focus and selection, including muted tracks and destructive
  actions. Gold signals warnings or live state such as REC, STEER and
  playback position. Blue marks secondary information. Tool group
  colours appear on tag text. A single tag table supplies both the tiles
  and the distinct group names in order of appearance in the heading.
  The picker has **8 + 8 + 4** tools. Use **Menu → Remove Track** and
  confirm with A or cancel with B.

## Changes by file

| File | Change |
| --- | --- |
| `src/ui/ui.h` | Pending metronome gesture and return state, list helpers, shared row counts and tool-only picker bounds. |
| `src/ui/editor.c` | Resolve taps and holds, consume shoulder jumps, move across SMALL pages, restore picker state, handle Keys help and remove the extra picker action. |
| `src/ui/draw.c` | Palette rules, mint selection, shared hint and help rendering, Keys header, tool names and page headings, fixed-size hint checks. |
| `src/ui/small.h` | Compact tiles, picker tags, scale and sample colours, Keys prompts and layout-specific drawing. |
| `src/ui/looper_draw.h` | Blue secondary values and sustain reference in the deck and MIDI map. |
| `tests/ui.c` | Exercise input timing, focus, paging, all tool choices, tags, hints and aligned help. Capture both layouts with a fixed preview clock for the picker. |
| `tests/screens.py` | Register screenshots and check 99 RGB hashes. Retire both picker removal captures. |
| `tests/draw_calls.c` | Measure the 20 actual tools. |
| `README.md` | Controls, colour guide, picker contents, Keys, metronome and navigation examples. |
| `docs/PORTING.md` | Display Size path and physical navigation checks. |

## Audit disposition

The audit predates the [M42 tab unification](TF-M42-REPORT.md) and
[M43 status and layout work](TF-M43-REPORT.md). The following includes
the earlier fixes retained in this build.

| Finding | Result or reason for retaining the behaviour |
| --- | --- |
| F1 | Load and Save use the menu and require confirmation. Select+B/Y cannot load or save a slot. |
| F2 | Both quit holds and the menu action ask first. A consumed Menu+Up hold cannot quit. |
| F3 | All engines expose their fields under SOUND → All Settings, including Granular. Tone stays a quick editor. |
| F4 | Messages occupy the reserved band clear of the final list row. |
| F5 | The fixed status slots and separate scene line keep transport and tempo visible. Keys has its own title. |
| F6 | Preset headings sit above the scrolling category window. Both layouts cover 19 categories. |
| F7 | Width fitting, shortened history labels and wrapped picker names cover narrow columns. |
| F8 | Raw controller diagnostics stay off the editing panels. |
| F9 | B backs out, including from Looper. Reset uses A+B or Select+B. On PLAY, B starts tape stop immediately because PLAY is home and delaying the effect would affect timing. Keys and held-X FX retain their performance buttons. |
| F10 | Y opens contextual help on the unified tabs. Keys uses Menu+Y to keep the eighth note. |
| F11 | SOUND, Engine, Preset, TOOL and SAMPLE follow the README glossary. Compact tiles keep short names for space. The picker and TOOL heading show full names. |
| F12 | Common mint focus, blue secondary labels and group-coloured tag text. Gold marks live state or a warning. |
| F13 | Actions use OPEN and confirmations share the A Yes / B No box. Grids, sliders and waveform controls keep layouts suited to their data. |
| F14 | L/R changes tabs on SMALL PLAY and ARRANGE. D-pad edges and the page counter handle the tile halves. |
| F15 | Eleven tab pages, Keys and More Controls use the aligned ten-row limit. Separate editor references such as MIDI and Step retain their detailed instructions. |
| F16 | Looper, Moves and Display Size have menu entries. Keys identifies the active track and help shortcut. |
| F17 | L2 and R2 keep their existing assignments. Some devices lack triggers and the left trigger can supply Menu when Guide/R3 is absent. Help and Back work on the existing controls. |
| F18 | Direct metronome hold and four list jumps above. Filter and grain controls are on SOUND, arpeggiation on TOOL, MIDI Out on SONG and Tuning on X in Scale. |
| F19 | Hidden list items have scroll indicators. SONG fits all eight rows. |
| F20 | The shared live badge includes deck state and loop progress under the existing priority rules. |
| F21 | The header labels STICK FX or STICK STEER. Only steering tracks have the gold STEER tag. |
| F22 | Scene and mic notices use the message band, leaving both hint rows available. |
| F23 | Kept count-in, Fill, recording time, audition guidance, meter and remembered input feedback. |
| F24 | Headings derive from visible tags. Removal is a confirmed menu action. |
| F25 | FX group jumps work with either shoulder plus Up/Down and with Select + Left/Right. |
| F26 | Kept the My Sounds counter and horizontal MIDI list jumps. |

## Verification and compatibility

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed, including engine, persistence, legacy loading, render and stem checks. |
| [make ui-test](../../build/ui.log) and [make sanitize-ui](../../build/sanitize-ui.log) | Passed, including the bounds checks, screenshot hashes and simulated devices. No ASan or UBSan findings. |
| [./build.sh](../../build/arm.log) | Passed with zero warnings. AArch64 executable, 1,042,232 bytes. |
| [./build.sh desktop](../../build/desktop.log) | Passed with zero warnings. x86-64 executable, 1,109,728 bytes. |
| [ELF inspection](../../build/elf.log) | Both top out at GLIBC_2.29. Direct dependencies remain `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`. |

The engine suites used native GCC 15.2.0. The UI suites used
`tumblefly-desktop`, SDL dummy audio/video, virtual input, wrappers,
pipes, PTYs and loopback. For the engine suites and sanitized UI run,
`ENGINE` supplied engine objects compiled once per matching flag set.
The regular UI suite built from source. No physical audio or MIDI device
was used.

The UI suite checks shoulder taps and repeated jumps, all FX rows, every
TOOL row across 20 tools, both layouts, visible tags, mint selection
pixels, hint order, sizes and right bounds, help column positions and row
counts. It covers both directions on six-track SMALL PLAY, sparse enabled
tracks and Add, eight-track mute, metronome timing and return paths,
and the Keys help route.

### Song renders

No changes to the engine, audio callback, factory songs, saved preferences,
song records or format version. The new gesture state is transient.
The desktop release rendered each input with `--whole --stems` before and
after. Inputs were the seven shipped songs, both fixture songs, eight
one-note BRICKSYNTH files covering versions 1–8 and eight test songs
(`rolls`, `old-pads`, `mixed-pads`, `pass`, `sticks`, `arpeg`, `pump`, `clip`).

File comparisons and SHA-256 manifests agreed for all 94 WAVs within
each runtime. The demo has 102,857 frames. Across runtimes, eight WAVs already differed
at baseline and the same eight still differ. These are the demo,
Dialogue, Forces, Motion, Prism Drift and Tools masters plus Dialogue T1
and Forces T3. The cause of the runtime difference has not been isolated.

| Runtime | Before and after demo SHA-256 | Manifests |
| --- | --- | --- |
| Host | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` | [Before](../../build/host-old.sha) · [After](../../build/host-new.sha) |
| Desktop container | `f36c9a9360493f6c5016e8120517dabfab444c06feaf1bee4845c7506abaf722` | [Before](../../build/old.sha) · [After](../../build/new.sha) |

## Desktop performance

`tests/budget.c` ran on an Intel Core Ultra 9 285HX with
`-O3 -fno-math-errno -ffp-contract=off`. The [before](../../build/before.log)
and [after](../../build/after.log) budget executables were byte-identical.
Values are multiples of realtime over 20 seconds, higher is faster.
Both runs had zero recording drops, including paced 2× with preview off
and on. The FADE maximum block time was 0.444 ms before and 0.130 ms after.

| Workload | Before | After |
| --- | ---: | ---: |
| Demo | 134.14× | 136.08× |
| Owner, four tools | 115.36× | 115.15× |
| Eight heavy tracks + REC + monitor | 45.57× | 45.72× |
| Same plus eight live layers | 44.26× | 44.83× |
| Full FX, Motion, 32 Granular voices, eight tracks + REC | 27.23× | 27.71× |
| Full FX, Dialogue, 32 Granular voices, eight tracks + REC | 28.66× | 28.81× |
| Eight arpeggiators, Ladder, Full FX, Motion, Voice + REC | 28.91× | 29.68× |
| Stereo LOOP STRETCH + sends | 159.39× | 157.17× |
| Owner arrangement FADE + FX + ramp | 53.73× | 54.72× |

Software SDL [before](../../build/ui-before.log) and [after](../../build/ui.log)
measurements show peak calls and mean CPU microseconds per frame.
These single runs include scheduling variation. Sample Edit took 16.4 µs
more per frame at the same call count. PLAY used fewer draws in both
layouts. Handheld CPU use cannot be inferred from these desktop timings.

| Screen | Calls before | Calls after | µs before | µs after |
| --- | ---: | ---: | ---: | ---: |
| Owner playing | 350 | 341 | 1074.0 | 1061.7 |
| Owner playing, four tiles | 254 | 245 | 706.0 | 689.7 |
| SMALL Owner page 1 | 238 | 235 | 273.2 | 263.6 |
| SMALL Owner page 2 | 147 | 144 | 233.7 | 225.4 |
| Tool picker playing | 90 | 90 | 262.4 | 253.6 |
| Scale picker playing | 39 | 39 | 143.3 | 134.3 |
| Sample Edit | 116 | 116 | 282.7 | 299.1 |

## Screenshots

`make ui-test` generates 716 PNGs in the ignored `build/` directory.
The links below refer to these local artifacts. The 58 new hash checks
cover all tab hints and help in both layouts, Keys and its reference,
More Controls, each page of tools and both SMALL PLAY pages. Square
AUTO tab captures provide an additional layout check.

| Tab | NORMAL | SMALL | Square AUTO |
| --- | --- | --- | --- |
| PLAY | [Hints](../../build/tab-play.png) · [Help](../../build/help-play.png) | [Hints](../../build/small-tab-play.png) · [Help](../../build/small-help-play.png) | [Tab](../../build/square-tab-play.png) |
| SOUND | [Hints](../../build/tab-sound.png) · [Help](../../build/help-sound.png) | [Hints](../../build/small-tab-sound.png) · [Help](../../build/small-help-sound.png) | [Tab](../../build/square-tab-sound.png) |
| TOOL | [Hints](../../build/tab-tool.png) · [Help](../../build/help-tool.png) | [Hints](../../build/small-tab-tool.png) · [Help](../../build/small-help-tool.png) | [Tab](../../build/square-tab-tool.png) |
| SAMPLE | [Hints](../../build/tab-sample.png) · [Help](../../build/help-sample.png) | [Hints](../../build/small-tab-sample.png) · [Help](../../build/small-help-sample.png) | [Tab](../../build/square-tab-sample.png) |
| SONG | [Hints](../../build/tab-song.png) · [Help](../../build/help-song.png) | [Hints](../../build/small-tab-song.png) · [Help](../../build/small-help-song.png) | [Tab](../../build/square-tab-song.png) |
| ARRANGE | [Hints](../../build/tab-arrange.png) · [Help](../../build/help-arrange.png) | [Hints](../../build/small-tab-arrange.png) · [Help](../../build/small-help-arrange.png) | [Tab](../../build/square-tab-arrange.png) |
| SEQUENCE | [Hints](../../build/tab-sequence.png) · [Help](../../build/help-sequence.png) | [Hints](../../build/small-tab-sequence.png) · [Help](../../build/small-help-sequence.png) | [Tab](../../build/square-tab-sequence.png) |
| CHAIN | [Hints](../../build/tab-chain.png) · [Help](../../build/help-chain.png) | [Hints](../../build/small-tab-chain.png) · [Help](../../build/small-help-chain.png) | [Tab](../../build/square-tab-chain.png) |
| PHRASE | [Hints](../../build/tab-phrase.png) · [Help](../../build/help-phrase.png) | [Hints](../../build/small-tab-phrase.png) · [Help](../../build/small-help-phrase.png) | [Tab](../../build/square-tab-phrase.png) |
| MODS | [Hints](../../build/tab-mods.png) · [Help](../../build/help-mods.png) | [Hints](../../build/small-tab-mods.png) · [Help](../../build/small-help-mods.png) | [Tab](../../build/square-tab-mods.png) |
| FX | [Hints](../../build/tab-fx.png) · [Help](../../build/help-fx.png) | [Hints](../../build/small-tab-fx.png) · [Help](../../build/small-help-fx.png) | [Tab](../../build/square-tab-fx.png) |

| Additional check | NORMAL | SMALL |
| --- | --- | --- |
| Keys title and pad prompts | [keys](../../build/keys.png) | [small-keys](../../build/small-keys.png) |
| Keys controls | [help-keys](../../build/help-keys.png) | [small-help-keys](../../build/small-help-keys.png) |
| Shared shortcuts | [help-more](../../build/help-more.png) | [small-help-more](../../build/small-help-more.png) |
| Write, Chaos, Physics | [tools-1](../../build/tools-1.png) | [small-tools-1](../../build/small-tools-1.png) |
| Texture, Rhythm | [tools-2](../../build/tools-2.png) | [small-tools-2](../../build/small-tools-2.png) |
| Physics, Write and no removal tile | [tools-3](../../build/tools-3.png) | [small-tools-3](../../build/small-tools-3.png) |

See [SMALL PLAY page one](../../build/small-play-1.png),
[page two](../../build/small-play-2.png) and
[metronome settings](../../build/click-settings.png).
The former shared `help-fx` capture is now `help-more`. The name
`help-fx` now shows the FX tab reference. The former `picker-remove`
and `small-picker-remove` screenshots retired with the removal tile.

### Changed goldens

Forty of the previous 41 checks changed. The [button confirmation](../../build/confirm-buttons.png)
stayed identical. Hashes below are the first ten digits of the RGB
scanline SHA-256. The full expected hashes are in
[tests/screens.py](../../tests/screens.py). Changes behind confirmations
come from the visible underlying screen. The confirmation action and
button order remain the same.

| Image | Before | After | Reason |
| --- | --- | --- | --- |
| [play](../../build/play.png) | `a47405cfd3` | `ec172117fc` | STICK FX status, track accents and ordered tile hints. |
| [sound](../../build/sound.png) | `95574ae213` | `d5fd3797e3` | Tab arrows and row-specific SOUND controls. |
| [simple-song](../../build/simple-song.png) | `4b9ddeb6bf` | `6b177c9603` | Blue navigation arrows and SONG hint order. |
| [menu](../../build/menu.png) | `321f4db7f8` | `0c9c048c31` | Blue secondary labels and navigation accents. |
| [scale-simple](../../build/scale-simple.png) | `25251e54b8` | `91ae94a2cf` | Mint scale focus across groups and revised secondary colours. |
| [sample-edit](../../build/sample-edit.png) | `570cfedb0c` | `1c365b5bf1` | Mint edit focus, blue markers and revised panel hints. |
| [midi-out](../../build/midi-out.png) | `d225f4fa61` | `4fc3834ffb` | Secondary labels and second-row controls use blue. |
| [meter](../../build/meter.png) | `1b20766927` | `5edf976256` | Blue group annotations and beat markers. |
| [fx-delay](../../build/fx-delay.png) | `3eb784b0b7` | `91cd59a441` | Blue NOW marker and second hint row in the delay picker. |
| [chords](../../build/chords.png) | `e04f2e298c` | `a4f01e17af` | Blue key and pitch labels and secondary hints. |
| [help](../../build/help.png) | `f480e94960` | `3fbb22a4d4` | Aligned button and action columns with a More link. |
| [no-input](../../build/no-input.png) | `3ee3c1e72b` | `67df2f62ad` | SAMPLE Record actions follow the shared hint order. |
| [patch-pluck](../../build/patch-pluck.png) | `5686c3a665` | `4bfadbbb04` | SOUND field actions and secondary text for Pluck. |
| [patch-granular](../../build/patch-granular.png) | `386cdbff41` | `75e26dd7c6` | SOUND field actions and secondary text for Granular. |
| [small-patch-pluck](../../build/small-patch-pluck.png) | `dd79d9d7c6` | `daca59319f` | SOUND field actions and secondary text for Pluck. |
| [small-patch-granular](../../build/small-patch-granular.png) | `b118fef58c` | `f329bde4a0` | SOUND field actions and secondary text for Granular. |
| [play-loop](../../build/play-loop.png) | `ed7c61f443` | `a6739e5889` | PLAY status colours and controls on the Loop tile. |
| [header-worst](../../build/header-worst.png) | `3f4b850ae6` | `5735d84960` | Live badge, navigation accents and PLAY hints under load. |
| [categories-19](../../build/categories-19.png) | `28c916ebf7` | `af43b4e1fd` | Mint category focus, blue scroll arrows and filter text. |
| [small-play-loop](../../build/small-play-loop.png) | `df461641c4` | `817be3f0c5` | PLAY status colours and controls on the Loop tile. |
| [small-header-worst](../../build/small-header-worst.png) | `66e76286c5` | `cde3f05687` | Live badge, navigation accents and PLAY hints under load. |
| [small-categories-19](../../build/small-categories-19.png) | `bdca3d1597` | `345c832d99` | Mint category focus, blue scroll arrows and filter text. |
| [confirm-new](../../build/confirm-new.png) | `38be71dbe0` | `625e7c752b` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-load](../../build/confirm-load.png) | `c83dac8cd8` | `519eea0be8` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-save](../../build/confirm-save.png) | `a5a184d34d` | `b11b9f55ca` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-remove](../../build/confirm-remove.png) | `58a8505975` | `a3e2af5179` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-arrangement](../../build/confirm-arrangement.png) | `15ad9c0e10` | `28fefc36de` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-loop](../../build/confirm-loop.png) | `25a0fc03d0` | `049b46ddf6` | Blue values behind the Looper clear prompt. |
| [confirm-layer](../../build/confirm-layer.png) | `2845372203` | `125c9b1c6d` | Blue values behind the layer delete prompt. |
| [confirm-quit](../../build/confirm-quit.png) | `10d05eb02c` | `16407d46b5` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-change](../../build/confirm-change.png) | `40939d39c5` | `2f52a3bc71` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-tempo](../../build/confirm-tempo.png) | `58d74ee3be` | `c8da31d839` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-markov](../../build/confirm-markov.png) | `8e73f2899f` | `4edcc04fd4` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-moves](../../build/confirm-moves.png) | `41e7819089` | `587eb9847d` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-replace](../../build/confirm-replace.png) | `d8da26521e` | `5b1c1586a3` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-scene](../../build/confirm-scene.png) | `e0891a65ba` | `0da9d8b94d` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-rings](../../build/confirm-rings.png) | `4fb4cbe5cb` | `6c535de40e` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-seed](../../build/confirm-seed.png) | `f422a196e8` | `1a85a21c08` | PLAY strip arrows and stick status behind the prompt. |
| [confirm-sound](../../build/confirm-sound.png) | `2512f9547c` | `02e69e19d1` | Mint My Sounds category and blue preset count behind deletion. |
| [confirm-sample](../../build/confirm-sample.png) | `49bc625599` | `4f3d0c1ae8` | SAMPLE Library colours and controls behind sample deletion. |

## Handheld follow-up

No handheld was accessed. The ARM build was inspected on desktop.
The following checks remain for the device run.

- Does the 200 ms hold feel reliable for both metronome gestures at the
  device frame rate? Check repeated shoulder jumps, releasing either
  button first and PLAY effects after switching tabs.
- With six and eight tracks, are both SMALL page crossings predictable
  and are the counter, coloured tags, mint cursor and two hint rows
  legible on the panel? Check muted tracks and STEER in bright light.
- Does the physical pad release all notes when entering Keys help?
  Check real MIDI, capture and live playback with the device mappings.
- With eight heavy tracks and REC, compare callback CPU, maximum block
  time, overruns and UI CPU against the M13 handheld measurements
  (about 33% of one core, 2.55 ms maximum, zero overruns and 7–16% UI).
  Include Sample Edit, picker previews and repeated page changes.
