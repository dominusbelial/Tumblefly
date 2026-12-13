<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M10 · Orrery, Fireflies and Life

Implemented in `tf-m10` from `5bbbaf7`. Changes remain uncommitted.
Git could not create the worktree index lock on the read-only filesystem.

The new eight-track case ran at
**31.06× real time** with 32 Granular voices, monitoring and REC. The
four-source PLAY screen peaked at **533 draw calls**. Demo, Sounds and
Prism Drift rendered byte-identically to the starting desktop build.

[Play the 30-second mix](../../build/sources/tools.wav) ·
[See PLAY](../../build/tools-play.png) ·
[Open the song](../../app/songs/tools.tfly)

## Play and edit

From **Menu → Load Song** with Demo selected, press **Left twice** for
Tools, **A twice** and **Start**. One Left still selects Sounds. Both
modes load Tools. Use slots 01–16 to keep edits.

| Where | Controls |
| --- | --- |
| PLAY | Select a tile with the D-pad. X cycles Tracker → Tumbler → Butterfly → Orrery → Fireflies → Life → Tracker. A mutes. Y opens SOUND. |
| Simple SOUND | Up/down selects a row, left/right changes it. The three extra rows are Planets, Ratio Set and Spread for Orrery, Count, Coupling and Spread for Fireflies, Rule, Density and Generation for Life. X scatters Fireflies. B returns to PLAY. |
| Advanced SOURCE | From Song use Select + Left. Left/right selects the track and up/down selects a row. Hold A with left/right for fine edits or up/down for coarse edits. B resets. X scatters Fireflies or enters Life drawing. |
| Life drawing | The D-pad wraps the pink cursor. A toggles, B clears, Y re-seeds and X returns to parameters. Drawing works stopped and during playback. The gold strip follows the playhead. |
| Recording | Set Rec Steps to 1–256. Start song playback and press Select + Down on SOURCE. Switch to Phrases to play the inserted take. |
| Mods | Select + Left from SOURCE. Edit From with A and the D-pad. Coarse edits move by six among the original inputs and 22 among the new inputs. |

Simple Randomise varies the new generators' musical controls and chooses
Keys, Pluck or Mallet sounds. It skips disabled tracks and preserves
hand-drawn cells. A muted track continues in sync. Removing a track
clears its runtime generator, voices, sends and signals. Re-enabling
during playback waits for the next sixteenth.

All three generators follow the song key independently of the Tracker
phrase-lock switch. They use the assigned instrument, six-tick gates,
six lanes per track and the existing 32-voice budget. Simultaneous
crossings, flashes and dense chords can steal voices. Capture retains
the last trigger per lane per sixteenth bin. It records the note, level,
instrument and gate. Continuous modulation and exact off-grid trigger
times are outside that recording format.

## Models and choices

### Orrery

Planets 1–8 begin on the right-hand pickup at transport zero. I interpreted
3:4:5 as three, four and five turns per four-beat bar. The 2:3 and 4:5:6:7
sets start at two and four turns. Extra planets continue the consecutive
rates. Fractions uses periods of 1, 3/4, 2/3, 5/8, 1/2, 3/8, 1/3 and 1/4
bar. Golden uses free periods of `2 / (1 + 0.61803398875 × i)` seconds,
rounded to frames for zero-based planet index `i`.

Each planet derives its pitch from degree `i × Spread` with octave carry
and velocity from `92 − 5i`. Secondary pickups subtract ten velocity units.
There are 1–4 equally spaced pickups. Swing delays odd hits by 0–50% of
the spacing, keeping even hits fixed. Eccentricity 0–80% changes the
drawing, preserving timing. The moving angles follow the swung intervals.

The engine compares two deadlines per frame, one in integrated BPM units
and one in audio frames. Every synced crossing uses the original rational
period and integer ceiling, avoiding cumulative rounding. Each planet
publishes bipolar sine and cosine. Alignment measures the magnitude of
their mean unit vector. The sun, segmented trails and pickup flashes use
polylines and batched disc spans.

### Fireflies

I used a mean-field Kuramoto model for 4–32 oscillators. Each control
interval computes the complex mean of all phase vectors with an
interpolated sine table. Its magnitude is Sync and its angle in turns is
Mean Phase. Each fly advances at one cycle per bar plus seeded detuning
of up to ±0.5 cycles per bar at 100% Spread. The correction is twice
normalized Coupling times Sync times the sine of the phase difference
to the mean. A floor of 0.05 cycles per bar prevents reverse flashes.
Work is linear in the number of flies.

A wrap triggers degree `5 + (7i mod 12)` with velocity `48 + 5(i mod 6)`.
Free flashes trigger at 750 Hz control resolution. Quantised flashes wait
for the next sixteenth or eighth. A 32-bit pending mask keeps each fly's
identity. Scatter resets the phases and pending flashes, retaining the
natural rates and leaving other tracks alone. Glows decay in about
110 ms to 1/e. The bar shows Sync. Drift is visual only.

### Life

The 16 × 8 torus supports Conway B3/S23, HighLife B36/S23 and Seeds B2/S.
Seeds include random fill at 1–100%, a glider, R-pentomino and bilateral
mirror. One column sounds per sixteenth. The lowest 1–6 live rows win
according to Max Notes. The rows ascend from the root by scale degree.
At high MIDI roots the whole grid shifts down by octaves to fit under 128.

The first column plays the starting pattern. Generation advances before
the next step or after 1, 2 or 4 passes. Auto Re-seed replaces extinct
grids and exact fixed points. Oscillators survive. An explicit clear
keeps a blank canvas for editing. Density starts a fresh random or
mirrored grid. A stroke during playback copies the visible generation,
then applies the edit. Multiple strokes ahead of the audio queue build on
the latest edit. Song saves retain that starting pattern. Playback alone
does not overwrite it.

Population and births are counts divided by 128. Column density is the
live count divided by eight before capping. The display groups cells by
color into at most four batches and flashes the rows actually triggered.

## Song format

Saves and autosaves use **TUMBLEFLY 6**. Versions 1–5 still read with
their previous source widths, bounds and track rules. Older apps cannot
read v6. Keep pre-upgrade copies for downgrade.

- Source IDs 3, 4 and 5 select Orrery, Fireflies and Life. After the
  original 18 fields, `source` adds six Orrery, four Fireflies and six
  Life settings, then the scatter counter, grid revision and drawn flag.
  The inactive settings also round-trip.
- `cells` holds the track number and 16 decimal column bytes. Bit 0 is
  the lowest note. The default is empty. Live evolution and pending
  triggers are transient.
- The original inputs 0–49 retain their meanings. At `50 + 22 × track`
  (zero-based), offsets 0–15 alternate planet sine and cosine. Offsets
  16–21 are Align, Sync, Phase, Pop, Births and Column. Unused inputs are
  zero. The [song reference](../../README.md#songs) lists ranges and defaults.

## Tools and artifacts

Tools is a 12-bar piece in A minor pentatonic at 96 BPM. Moon harp plays
a swung 3:4:5 figure against Glass drop flashes. Wood rain scans two
gliders and a blinker. A Butterfly plays Tide bass with wing changes.
Orrery moves the glasses in stereo and feeds the harp into the room.
Sync shapes Wood rain hardness. Life column density moves the bass
wavetable. Rebuilding with [tools/tools.c](../../tools/tools.c) reproduced
the shipped file byte for byte.

The [render check](../../build/render.log) verified stereo 48 kHz PCM16.
The complete order and 30-second exports matched. For each solo I set the
other mix levels to zero in a build-local song copy, preserving cross-track
modulation and effects.

| Audio | Seconds | Frames | Absolute peak | RMS |
| --- | ---: | ---: | ---: | ---: |
| [Tools](../../build/sources/tools.wav) | 30 | 1,440,000 | 0.70880 | 0.14907 |
| [Orrery](../../build/sources/orrery.wav) | 15 | 720,000 | 0.47446 | 0.11906 |
| [Fireflies](../../build/sources/fireflies.wav) | 15 | 720,000 | 0.30188 | 0.03246 |
| [Life](../../build/sources/life.wav) | 15 | 720,000 | 0.43552 | 0.05296 |

The [four tiles](../../build/tools-play.png) and [modulation matrix](../../build/tools-mods.png)
show live snapshots. All captures are 1024 × 768 PNGs.

| Source | Advanced | Simple |
| --- | --- | --- |
| Orrery | [Orbits](../../build/orrery.png) | [SOUND](../../build/sound-orrery.png) |
| Fireflies | [Swarm](../../build/fireflies.png) | [SOUND](../../build/sound-fireflies.png) |
| Life | [Scan](../../build/life.png) · [Drawing cursor](../../build/life-draw.png) | [SOUND](../../build/sound-life.png) |

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed on GCC 15.2.0, including ASan and UBSan with recovery disabled.
  A test-only linker wrapper logged each generated event before voice
  allocation, including simultaneous hits. Six-second runs at 137 BPM
  produced identical event frames, fields and float PCM in 1-frame and
  509-frame calls. Tests covered all five ratio sets, three flash grids
  and three automata, plus 32-step capture, insertion and phrase replay.
  All 42 new generator/instrument combinations produced finite nonzero audio.
- Orrery matched all 96 expected crossings over eight bars with a change
  from 137 to 91 BPM at frame 123,457. Four pickups with maximum swing,
  free rate at two tempos and reactivation on a fractional grid passed.
- At 32 flies, full spread and seed 739, mean order was **0.1523** at
  zero coupling, **0.8327** at 32 and **0.9899** at 100. The test averaged
  the final eight seconds of each 12-second run. Scatter reduced order
  below 0.5. Quantised triggers landed on the specified grid.
- Life passed a wrapped blinker with period two, a glider translating
  after four generations, a wrapped still block, the alternative birth
  and survival rules, mirrored seed, extinction and fixed-point re-seed
  on/off, four generation rates and six note caps. All eight pitches
  stayed ascending and in key at all 128 MIDI roots in all ten scales.
- All 22 new signals became active and stayed in range. Tests checked
  inactive sources, track isolation, mute, solo, disabled tracks, v6
  round-trip with maximum values and drawn cells, malformed records,
  old version limits and transactional failure.
- [make ui-test](../../build/ui.log) and a separate
  [ASan/UBSan UI run](../../build/ui-sanitize.log) passed with dummy SDL
  drivers, virtual controls and a local MIDI glob. The tests loaded Tools,
  cycled all six sources, changed the Simple and Advanced fields, scattered
  phases, cleared, re-seeded and drew cells, edited the matrix and used
  Randomise. A regression test checks two rapid strokes before any audio
  update, plus multi-cell drawing while stopped.
- The [16-second desktop run](../../build/tools-live.log) used a separate
  dummy-driver fixture with Tools as its timed song and jam REC enabled.
  All 788,224 recorded frames matched the offline mix. Zero drops, zero
  missed deadlines, 0.251 ms maximum callback against 5.33 ms.

### Legacy audio

I built the [starting revision](../../build/baseline.log) before editing.
Whole-song stereo 48 kHz PCM16 exports passed both `cmp` and
[SHA-256 comparison](../../build/compare.log). Existing PCM goldens remain
`c29d9a0b` for the phrase, `d8ff59a9` for eight seconds of Prism Drift and
`63078316` for the startup demo.

| Song | Frames | SHA-256 before and after |
| --- | ---: | --- |
| Demo | 102,857 | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` |
| Sounds | 869,434 | `64eb17c3309b3baf5cda21ac7b4b8fad4f6dd1702512bdf6a9f399d908d1c2fa` |
| Prism Drift | 822,857 | `d6cfeaf0dcac4104b8695a8aa7e015f46358aba05f500f2ffed542acb0e7e401` |

### CPU and drawing

Each workload rendered 20 seconds in 3,750 blocks of 256 frames.
Every monitored run wrote 960,000 frames with zero drops. The existing
benchmark's demo is Prism Drift. The last case uses three eight-planet
Orreries with four pickups, three 32-fly swarms at full coupling and
spread, and two full 16 × 8 grids evolving every step with cap six and
100% re-seed density. It keeps eight routes, 240 BPM, heavy bus FX,
REC, monitoring and the most expensive measured M9 instrument. Both
runs selected Granular. The optimized result cleared the 23× target.

| Workload | Seconds | Optimized | Sanitized | Full blocks | Triggers |
| --- | ---: | ---: | ---: | ---: | ---: |
| Demo | 0.1596 | 125.32× | 24.48× | 0 | 486 |
| Worst | 0.3725 | 53.70× | 13.05× | 3,638 | 2,602 |
| Worst + REC + monitor | 0.3782 | 52.89× | 13.05× | 3,638 | 2,602 |
| Eight-track worst + REC + monitor | 0.5099 | 39.22× | 9.40× | 3,650 | 5,263 |
| Three-track worst + REC + monitor | 0.2923 | 68.41× | 16.91× | 3,638 | 2,024 |
| Granular + eight-track worst + REC + monitor | 0.6412 | 31.19× | 7.23× | 3,650 | 5,263 |
| New sources + Granular + REC + monitor | 0.6440 | 31.06× | 7.20× | 3,747 | 20,090 |

The [SDL counter](../../tests/draw_calls.c) counts clear, copy, line,
polyline and rectangle submissions with the software renderer. State
changes and presentation are excluded. Tools took **453** calls stopped,
**532** after 1,024 snapshots of 256 frames and **533** at peak over
257 consecutive full-trail draws. The unchanged startup song measured
542 and 842, matching M8. These counts do not measure GPU or UI CPU time.

### Builds

Both Docker builds passed with zero warnings. [ELF inspection](../../build/elf.log)
showed only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` as direct app
dependencies. All three shipped songs matched their source files in both
packages. A [standalone ARM benchmark](../../build/budget-aarch64) was
also cross-compiled.

| Command | Target | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 246,496 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 253,888 | 2.29 |

## Changes by file

| Files | Work |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Source and modulation IDs, saved columns, runtime and visual state, deadlines, disabled-track cleanup. |
| `src/engine/tools.c`, `tools.h` | Three simulations, scheduling, signals, seeded grids, flash queues, live parameter updates and shared random stream helper. |
| `src/engine/generators.c` | Transport, control and capture integration, ascending Life pitches. |
| `src/engine/song.c` | Bounds, defaults, versioned validation, v6 read/write and old-format limits. |
| `src/platform/queue.h` | Compare old and incoming source state at audio block boundaries. |
| `src/ui/ui.h`, `editor.c` | Tools selection, source rows, cycle order, matrix navigation, drawing mode, cursor and scatter. |
| `src/ui/simple.c`, `draw.c` | SOUND fields, Randomise, live and stopped artwork, signal labels, gamepad hints and menus. |
| `tools/tools.c`, `app/songs/tools.tfly`, `build.sh` | Original showcase, reproducible composition and packaging. |
| `Makefile`, `tests/sources.c`, `tests/test.c` | New engine test target, event capture and regression tests, explicit legacy T8 twin input. |
| `tests/budget.c`, `tests/draw_calls.c` | New eight-track load and repeatable four-tile drawing measurements. |
| `tests/ui.c`, `tests/screens.py` | Controller flows, updated cycle and matrix traversal, nine additional captures. |
| `README.md`, `docs/reports/TF-M10-REPORT.md` | Usage, limits, format reference and results. |

## Device checks still open

No requested workstation checks were skipped. I did not access hardware,
run ARM code, listen through speakers, test real audio devices or verify
cross-architecture PCM identity. The main checkout, setup code, mappings,
startup song and `proto/` were left alone. All linked build artifacts and
logs are local to the ignored `build/` directory in this worktree.

1. On the handheld, how much audio headroom remains under sustained
   32-voice Granular playback, synchronized flashes and recording?
   Check maximum callback time and temperature as well as average speed.
2. Is the Life cursor easy to follow on the small screen during playback?
   Check fast strokes, repeated D-pad movement, scatter and page changes.
3. Are the pickup flashes and trails visible outdoors, and how much UI CPU
   does PLAY use at four and eight animated tiles?
4. Listen for voice stealing and balance when all planets align or the
   swarm synchronizes. Check v6 save, restart and recall on device storage.
