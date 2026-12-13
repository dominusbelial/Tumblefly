# BS-M5 implementation report

Implemented on branch `bs-m5` from `d57e422`. Changes are uncommitted for review.
All requested workstation checks passed. The optimized stress test reached
**29.99× real time**, the 15-second Simple desktop run logged **zero callback
overruns**, and the ARM executable requires **glibc 2.29** at most.

A fresh install opens **Simple → PLAY** with Prism Drift after any first-run
button setup. Later launches use the existing song autosave. The interface
choice is independent of the song. Both modes operate on one editor song,
transport, engine and bank. Switching mode during playback keeps playing.
No changes to the demo, samples, song format, shipped `app/buttons.cfg`,
`proto/` or the main checkout. No device access or deployment.

## Simple controls

All screen labels use gamepad names. Simple content uses the original font
at scale 3 or larger. The two-line button bar uses scale 2 and stays visible
with menus, notifications, held controls and export progress.

| Where | Button | Action |
| --- | --- | --- |
| Both modes | Tap Menu | Open the page menu on the current page. Tap again to close. |
| Both modes | Hold Menu for 1 second | Quit and autosave on normal launch. An export in progress finishes before exit. |
| Both modes | L / R | Previous / next page, wrapping at each end. Tap on PLAY to distinguish page changes from FX. |
| Simple | Start | Play from the top or stop. On Export Time it starts the export. |
| PLAY | D-pad | Move among the four tiles. Left/right chooses a column, up/down a row. |
| PLAY | A | Toggle the selected track's live mute. Stop clears live toggles. |
| PLAY | X | Cycle Tracker → Tumbler → Butterfly → Tracker. |
| PLAY | Y | Open SOUND on this track's preset. |
| PLAY | Hold L | Beat repeat, initially 1/16. While held, left picks 1/4, up 1/8, right 1/16 and down 1/32. The selected division is remembered for the next hold. |
| PLAY | Hold R | Sweep the filter with the horizontal stick. D-pad left/right changes the sweep by 15 points toward low-pass/high-pass. Up/down clears the D-pad offset. |
| PLAY | Hold B | Tape stop. Release to rejoin the running song. |
| PLAY | Hold Select | Delay throw. Release for normal sends and feedback. |
| PLAY | Menu → Randomise | Change the song seed and reroll melodic presets, retaining tempo, key, scale, notes and Tracker sample/noise percussion. |
| SOUND, SONG | Up / down | Move through the rows. |
| SOUND, SONG | Left / right | Change the selected value directly. Hold to repeat. |
| SOUND, SONG | B | Return to PLAY. |
| SOUND | Preset | Cycle through the 15 sounds below. |
| SOUND | Volume, Tone, Space, Echo | Track level, main instrument cutoff, room send and delay send. |
| SOUND | Tumbler | Balls, spin and gravity. |
| SOUND | Butterfly | Chaos, speed and density. Tracker has no extra rows. |
| SONG | Tempo, Key, Scale | Set starting BPM, root note and scale. Existing Tracker notes follow the song's pitch-lock settings. |
| SONG | Choose Song | Select Demo, slots 01–16 or New. Press A and confirm with A. Left from Demo reaches New. |
| SONG | Save Song | Select a numbered slot, press A and confirm with A. B cancels. |
| SONG | Export Time | Left/right adjusts the target. A cycles seconds, hundredths and minutes. Start stops playback and renders the next free numbered WAV in `exports/`. |

On PLAY, a shoulder hold takes **200 ms**. Using a direction with a shoulder
down engages the effect immediately. Stick motion can also engage R. A used
hold never turns into a page change on release. The D-pad controls repeat
when both shoulders are held. The stick can still sweep. The M4 sixteenth
grid, repeat capture boundaries, 256-frame ramps, filter smoothing and
recorded FX rules still apply. Hold through a grid line and allow a full
slice for repeat capture. Opening the menu releases momentary FX.

PLAY shows the main instrument, source, mute/solo state and post-mute stereo
peak meter on each track. The generator miniatures use live scene snapshots
and orbit history during playback. Before the first snapshot the display
uses a preview. Tracker tiles show the current pattern and play position.
A Tracker source with no linked notes can be silent, including the demo's
generator tracks if cycled to Tracker.

## Page menu and persistence

- Simple lists Play, Sound, Song and Randomise. Advanced lists Song, Chain,
  Phrase, Patch, Mods, Source and FX.
- Both continue with Load Song, Save Song, New Song, Export, Mode showing
  the current choice, Button Setup and Quit. Export goes to Simple SONG's
  time row or Advanced's full Export page. L/R cycles all eight Advanced pages.
- D-pad moves, A selects, B closes or cancels. Load offers Demo and slots
  01–16. Save offers slots 01–16. A second confirmation protects against
  replacing the current song or writing a slot through the menu.
- Mode changes immediately and writes `settings.cfg.tmp` then renames it to
  `settings.cfg` beside the executable. A missing settings file selects Simple.
  A failed write displays a message. The mode choice does not modify song data.
- Button Setup runs the existing guided mapper with optional L and R prompts.
  Eleven-action maps remain valid. Missing shoulder bindings default to
  buttons 4 and 5 if free. A configured dash disables the corresponding input.
  The wizard retains desktop keys. With no gamepad the app reports that fact.
- Advanced keeps Select shortcuts, phrase looping, note preview, generator
  recording, live FX, automation, tape and full export. Y opens help, left/right
  switches help screens and Y or B closes it. Direct navigation to an unlinked
  Chain or Phrase page shows how to link it and guards against invalid edits.

## Starter song and presets

New in Simple uses the current tempo, root and scale with a fresh seed. It
builds a four-bar loop with Butterfly Rubber bass, Tumbler Sun bell, a
kick/snare/hat rhythm and Dusk pad chords. The two generator tracks also
have backing notes for Tracker playback. New in Advanced stays blank.

| Family | Presets |
| --- | --- |
| Bass | Reed bass, Deep bass, Rubber bass |
| Lead | Arc lead, Air lead |
| Pad | Dusk pad, Haze pad |
| Bell | Sun bell, Ice bell |
| Plucked and keys | Oak pluck, Soft keys, Marimba |
| Drums | Kick, Snare, Hat |

Kick and Snare use the shipped sample slots 00 and 01. Hat uses filtered
noise. Preset names are derived from patch values, allowing independent
cutoff edits and round trips through v3 files. Other sounds show the engine
type. Instrument edits take effect on subsequent triggers.

For a multi-instrument Tracker track the primary sound is the assigned
generator instrument if used in the notes, otherwise the first sounding
instrument. Editing this sound leaves the other kit voices alone. Shared
instruments and any necessary shared patterns and chains are copied into
free storage before editing. If storage runs out, the individual edit is
refused with a message. Simple export applies the M4 score planner to the
target duration and retains the song's format, stems and tempo bounds. It
preserves the Advanced length-mode selection.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/ui/ui.h`, `src/ui/editor.c` | Mode settings, page and modal state, shared transport and file actions, tap/hold timing, live controls, input cancellation and meter decay. |
| `src/ui/simple.c` | New preset definitions, main sound selection, shared-link isolation, starter music, randomisation and direct value edits. |
| `src/ui/draw.c`, `src/ui/font.h` | PLAY tiles, resizable generator views, SOUND and SONG, overlay and confirmation screens, context hints, Advanced help, empty pages and colon glyph. |
| `src/ui/jobs.c` | Simple score planning and mode-appropriate tape completion message. |
| `src/platform/input.c`, `src/platform/setup.c` | Optional backward-compatible shoulder bindings, guided prompts, setup hints and focus-loss cleanup. |
| `src/platform/app.c` | Menu-driven guided setup, joystick initialization on demand and startup mode in the log. |
| `src/platform/queue.h` | Publish track peaks, reset accumulators and apply live seed changes without cutting ringing voices. |
| `src/engine/engine.h`, `src/engine/bus.c` | Peak accumulators after the existing track mute ramps. No new callback allocation, locks or file access. |
| `Makefile`, `tests/ui.c`, `tests/screens.py` | Link the wizard into UI tests, script gamepad events and virtual setup, assert song, audio and persistence behavior, generate 19 PNGs. Engine test and sanitizer targets unchanged. |
| `README.md` | Simple start guide, desktop equivalents, Advanced navigation and map compatibility. |

## Verification

All commands exited 0. Logs and screenshots are local under the ignored
`build/` directory. Tests used host GCC 15.2.0 for the engine and the existing
Docker images for SDL and the cross-compiler.

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed timing, envelopes, effects, WAV, mixing, storage and migration, queues, generators, modulation, recording, bus, performance, tape, replay, stems and score tests. |
| [make sanitize](../../build/sanitize.log) | Same suite passed with ASan and UBSan, recovery disabled. Both builds retained phrase PCM `c29d9a0b` and demo PCM `d8ff59a9`. Seven transition cases peaked at 0.015625 adjacent-sample change. |
| [make ui-test](../../build/ui.log) | Passed fresh Simple PLAY, short Menu without quit, navigation and close, shoulder taps, held repeat and all divisions, stick and D-pad sweep, releases, tape stop, throw, mute, source, preset and sound parameters. |
| Simple song checks | Passed key/scale and backing-note checks. First two seconds after Start peaked at 0.6881 on the optimized run. Randomise changed the seed and both generator patches. Mode changes preserved the complete song byte for byte and playback continued. Reinitializing the UI from disk restored both mode choices. |
| Files and navigation | Passed slot save/reload, 3.01-second score plan at 48 kHz (144,480 frames) and worker completion, one-second Menu quit, shared/repeated link isolation and capacity rollback, focus loss and empty Advanced pages. |
| Setup and Advanced | The SDL virtual pad completed all 13 guided prompts and reloaded the resulting map. Legacy bindings, hat, button, key, axis, Advanced editing, take, FX pass, resampling, sample installation and worker progress tests passed. |
| [Sanitized UI](../../build/ui-sanitize.log) | Docker UI suite passed at `-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`. |

### CPU proxy

The unchanged benchmark renders 20 seconds at 48 kHz in 256-frame blocks.
The stress case kept all 24 voices active at the end of 3,638 of 3,750
blocks. The M4 optimized baseline was 29.06×, giving a 90% floor of 26.154×.
The observed **29.99×** is about 3.2% above the M4 run.

| Workload | Notes | Optimized seconds | Optimized factor | Sanitized seconds | Sanitized factor |
| --- | ---: | ---: | ---: | ---: | ---: |
| Demo | 486 | 0.2141 | 93.41× | 0.8356 | 23.93× |
| Stress | 2602 | 0.6668 | 29.99× | 1.6544 | 12.09× |

### Builds and desktop

Both build logs show `-O2 -std=c11 -Wall -Wextra -ffp-contract=off`.
[ELF inspection](../../build/elf.log) used `file`, `stat`, `readelf -d` and
`objdump -T`. Direct dependencies are SDL2, libm and libc.

| Command | Architecture and staged binary | Bytes | Warnings | Required GLIBC versions |
| --- | --- | ---: | ---: | --- |
| [./build.sh](../../build/arm.log) | aarch64 `build/BrickSynth/bricksynth` | 148304 | 0 | 2.17, 2.27, 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 `build/desktop/bricksynth` | 149552 | 0 | 2.2.5, 2.3, 2.7, 2.14, 2.27, 2.29 |

```sh
SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=pipewire LIBGL_ALWAYS_SOFTWARE=1 \
    build/desktop/bricksynth --demo 15
```

[Desktop run](../../build/run.log) logged Simple mode, stereo 48 kHz, 256-frame
buffers, 15,004 ms elapsed, 719,104 frames, peak 0.6651, **0 callback
overruns** and a maximum render time of 0.350 ms against a 5.33 ms budget.
[X11](../../build/window.log) showed a viewable window. The sampled [PipeWire
HDMI output](../../build/pw.log) readings showed zero errors.

### Screenshots

All 19 are 1024×768 SDL software-rendered PNGs generated by `make ui-test`.

- [PLAY](../../build/play.png), [SOUND](../../build/sound.png), [SONG](../../build/simple-song.png), [Simple menu](../../build/menu.png)
- [L held](../../build/repeat.png), [R held](../../build/sweep.png), [Advanced menu](../../build/advanced-menu.png)
- [Advanced Song and hints](../../build/song.png), [Chain](../../build/chain.png), [Phrase](../../build/phrase.png), [Patch](../../build/patch.png)
- [Mods](../../build/mods.png), [Butterfly](../../build/butterfly.png), [Tumbler](../../build/tumbler.png), [Live FX](../../build/fx.png)
- [Export](../../build/export.png), [Progress](../../build/progress.png), [Editing help](../../build/help.png), [Performance help](../../build/help-fx.png)

## Open device questions

- Does the 200 ms shoulder threshold separate page taps from performance
  holds reliably? Verify old maps, guided shoulder capture and release, axis
  0 availability, stick dead zone and the D-pad fallback on the Brick.
- Are the hints readable at 4.6 inches? Can a first-time player find the
  menu, hold effects, new song, save and score controls without coaching?
- Listen to starter balance, preset changes, repeat seams, sweep and tape
  recovery over the handheld output. No independent listening test was done.
- Verify real ALSA deadlines under load, battery/thermal behavior and
  persistence on the device filesystem. ARM execution, hardware input and
  physical screen legibility remain unverified as required by the no-device rule.
