<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M32 · Metronome, count-in and tap tempo

2026-12-14 · `tf-m32` · baseline `9418429`

**Menu + Up** toggles the metronome. **Menu + Down** taps tempo.
Jam REC now leaves the click out by default while the player still hears it.
The first six seconds of a live 7/8 Jam matched the old build’s recording
with its click disabled. With Click in Recordings on, the same passage
matched the old build’s recording with its click enabled. All 12 offline
masters and 38 stems matched the baseline byte for byte.

## Controls and choices

- Hold Menu first. The shortcuts work on every Simple and Advanced tab,
  in Keys and in pickers. Menu + L/R still gives the virtual sticks the
  D-pad. Tap Menu alone to open pages or go back. The header shows a
  mint metronome with a gold weight when the song switch is on.
- Tap **X** on SONG’s Tempo row or the Advanced Song BPM row. The latter
  uses X for tempo in place of step preview on that row. The result
  appears in the hint bar. Tap quarter notes even in 7/8. The last 2–8
  taps give a rounded 40–300 BPM from elapsed time across all intervals.
  A gap over 2 seconds clears the history.
- Open **SONG → Rhythm → Metronome**. Advanced uses the final Source row
  for Rhythm. Left/right still toggles the song switch. **A** opens the
  settings. Up/down selects, left/right changes, X resets, B or Menu
  returns. A adds 10 points on Level or cycles the other rows.
- **Practice Click** keeps the enabled metronome running while stopped.
  Stop starts a new practice bar. The practice clock follows the song BPM,
  meter and groups without moving the transport. Menu + Up silences it.
- **Count-in** offers Off, 1 bar and 2 bars. It sounds even when the song
  switch is off. Level zero leaves just the visual count. The header shows
  remaining denominator beats, the pending action, meter and tempo.
  **B** or **Start** cancels and leaves playback stopped.
- I chose to restart a playing song for counted Jam REC and counted note
  takes. This gives the take a fresh downbeat at the ordinary Start position
  instead of resuming in the middle of a beat. A stopped **Menu + Start**
  counts into a live Jam with the song still stopped. **Select** in Keys or
  **Menu → Record Notes** can start a counted song and overdub in one action
  from stopped. With count-in off, note takes retain the running-song
  requirement and Jam starts immediately. SAMPLE input retains its separate
  count. Auto-Sample has no added count-in.

## Implementation by file

| Files | Change |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Click settings, shared beat clock, three sounds, group accents, live click placement and stopped reset |
| `src/engine/audio_io.h`, `jam.c` | Prepare the WAV with the producer waiting, open recording at the downbeat, discard empty cancelled takes |
| `src/platform/queue.h` | Deliver settings, count on audio time, publish remaining beats, gate MIDI and pads, start the take inside a block and choose the Jam tap |
| `src/ui/ui.h`, `editor.c` | Shortcuts, tap history, Rhythm subpage, transport commands and matching count acknowledgements |
| `src/ui/record.c` | Read and validate preferences, save them, prepare Jam and note takes |
| `src/ui/draw.c`, `small.h` | Both layouts, click icon, countdown, settings, hints and help |
| `tests/rhythm.c` | PCM, timing, practice, note placement, Jam, tape and stem tests |
| `tests/ui.c`, `screens.py` | Button paths, settings persistence, tempo maths, cancellation, actual Jam WAV and offline file comparisons, PNGs |
| `README.md` | [Metronome](../../README.md#metronome), controls and recording guidance |

The 48 kHz count advances by BPM units per frame. A sixteenth is 720,000
units. Each beat carries any sub-frame excess into the next beat. The count
therefore lasts `ceil(bars × beats × sixteenths_per_beat × 720000 / BPM)`
frames. The live queue prepares the transport, then renders only the
count and any direct input monitor for this prefix. The song clock stays
at zero. Pad and MIDI attacks in the prefix are discarded. When the count
expires, the queue arms the note take or enables the Jam producer and
renders the rest of that same block. The MIDI output offset includes the
prefix. Input events still have the existing callback granularity.

The regular sequencer schedules the click at its original beat boundary.
The live path keeps its offset within each 256-frame span. Even a 300 BPM
eighth lasts 4,800 frames. The click lasts 480 frames. Beep preserves
the double sine lookup and multiplication order. Wood combines two
partials under a quadratic decay. Hat uses three square partials. All
three use the same downbeat, group and ordinary pitch ordering.

The live path now adds the click after audition and monitor mixing. Jam
copies the mix before this addition by default, or after it when enabled.
This avoids subtracting a click from clipped audio. The final click sum
is bounded. At high monitor levels the clipping order can differ from the
old live mix. Tape and dry stems remain upstream. The export engine never
enables live clicks. The UI opens the file and starts the writer before
the count. An atomic transition enables the producer without reviving a
cancelled take. No allocation, lock, file operation or timer read was
added to the render path.

## Settings and compatibility

| `settings.cfg` key | Range | Default |
| --- | --- | --- |
| `click_level` | 0–100% | 50, original amplitude |
| `click_sound` | 0 Beep, 1 Wood, 2 Hat | 0 |
| `count_bars` | 0–2 | 0 |
| `practice_click` | 0 or 1 | 0 |
| `record_click` | 0 or 1 | 0 |

Missing and invalid entries retain defaults. An existing installation
without `record_click` also gets clean Jam recordings. The old `count`
preference still belongs to SAMPLE input. No song version or record
changed. The final `#tf-rhythm` field keeps the song or scene switch.
Tap tempo uses the existing BPM field.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed. ASan and UBSan used the same source tree via links in
  `build/sanitized/` with a separate output directory. Golden PCM hashes
  remained `c29d9a0b`, `d8ff59a9`, `63078316` and owner `8f244947`.
- [make ui-test](../../build/ui-final.log) passed with dummy SDL drivers,
  synthetic button input, fake audio and local MIDI pipes or PTYs. Existing
  screenshot hashes passed unchanged. The four-tile owner PLAY view peaked
  at 248 draws and averaged 712.4 µs per software frame.
  [make sanitize-ui](../../build/sanitize-ui.log) also passed with ASan
  and UBSan.
- Rhythm tests checked all 480 original downbeat samples, silent level
  zero, distinct bounded sounds at 100%, group pitches, stopped 7/8 and
  both practice switches. All 24 combinations of 53, 120, 137 and 299 BPM,
  4/4, 7/8 and 12/8, and one or two bars reached the exact overdub boundary.
  The first accepted MIDI note had take time zero. In a 256-frame block
  containing 93 count frames, Jam captured exactly the remaining 163 frames.
  Both routing choices produced identical speaker samples.
- UI coverage includes all 12 tabs, a shortcut inside Rhythm, steady and
  uneven taps, a sliding eight-tap window, both BPM limits, a three-second
  gap, settings reload, cancellation of all three actions and a Keys attack
  on beat one. The recorded PCM16 file matched an independent dry render.
  Click-on and click-off exports matched in both master and T1 stem.
- [Whole-song comparison](../../build/compare.log) used both desktop
  executables, the same sample bank and `--whole --stems`. The four
  shipped songs, both fixtures and one generated BRICKSYNTH example for
  each version 1–6 gave 50 identical files. The demo’s 102,857-frame WAV
  SHA-256 was `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
- [Live comparison](../../build/live/comparison.log) used the eight-track
  owner fixture in 7/8 at 112 BPM and dummy SDL with REC. The old
  [dry](../../build/live/dry.log) and [click](../../build/live/previous.log)
  recordings differed. Each matched the corresponding new
  [clean](../../build/live/clean.log) and [printed](../../build/live/printed.log)
  file over 288,000 stereo PCM16 frames, excluding headers and variable
  shutdown lengths. The two new runs had callback P95 of 0.094 and 0.132 ms,
  maxima of 0.325 and 0.437 ms and zero overruns or drops.

## Desktop budget and builds

[Median measurements](../../build/medians.log) are multiples of real time,
higher is faster. Three runs per build used native GCC 15.2,
`-O3 -fno-math-errno -ffp-contract=off`, an Intel Core Ultra 9 285HX,
affinity to CPUs 2 and 4 and the unchanged `tests/budget.c`. Each case
runs 20 audio seconds in 256-frame blocks. Other verification work
overlapped some runs. These workloads use the default click settings.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner as saved | 118.03 | 118.17 |
| Stopped | 386279 | 403869 |
| Prism Drift | 134.57 | 132.85 |
| Eight heavy tracks + REC + monitor | 45.79 | 45.55 |
| Same with 32 Granular voices | 28.84 | 28.32 |
| Full FX, Motion, 32 Granular + REC + monitor | 27.12 | 26.82 |
| Auto piano, full FX and Motion + REC + monitor | 54.64 | 54.37 |
| Eight stereo LOOP Stretch tracks + sends | 154.24 | 152.46 |
| Owner FADE, FX and ramp | 54.31 | 53.16 |

The eight-track median took 0.4368 → 0.4391 seconds, about 0.5% slower.
Ranges overlapped at 45.53–46.23× before and 45.45–45.58× after. All six
runs had 3,650 full blocks, 5,263 notes and zero REC drops. The largest
slowdown in the table was 2.1% for the owner fade. Desktop timing cannot
establish the handheld cost.

| Command | Target | Bytes | Warnings | Highest glibc |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE | 845936 | 0 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE | 894344 | 0 | 2.29 |

[ELF inspection](../../build/elf.log) found only SDL2, libm and libc as
direct dependencies. The setup code, launcher, button maps, realtime
request, capture device selection, Auto-Sample code and `proto/` are unchanged.

## Screenshots

Local PNGs in the ignored `build/` directory are generated by `make ui-test`.

| View | NORMAL | SMALL |
| --- | --- | --- |
| Header icon | [1024×768](../../build/click-icon.png) | [640×480](../../build/small-click-icon.png) |
| Hold Menu | [1024×768](../../build/click-shortcuts.png) | [640×480](../../build/small-click-shortcuts.png) |
| Click settings | [1024×768](../../build/click-settings.png) | [640×480](../../build/small-click-settings.png) |
| Start count-in | [1024×768](../../build/count-in.png) | [640×480](../../build/small-count-in.png) |
| Note count-in | [1024×768](../../build/count-notes.png) | [640×480](../../build/small-count-notes.png) |
| Tap tempo | [1024×768](../../build/tap-bpm.png) | [640×480](../../build/small-tap-bpm.png) |
| Page help | [1024×768](../../build/simple-help.png) | [640×480](../../build/small-simple-help.png) |

## Device questions

1. Are Wood, Hat and the group accents easy to distinguish alongside the
   FP-60X? Check the level range on speakers and headphones. A microphone
   can still pick up the speaker click acoustically.
2. Are the icon and remaining-beat count legible in both layouts? Try
   cancelling a two-bar 12/8 count, then starting a fresh take.
3. How does the first played note line up with the downbeat through USB
   MIDI and monitored audio? Check both a stopped Jam and a running restart.
4. With eight heavy tracks, REC and the click, compare audio CPU, maximum
   callback, overruns and UI CPU against the prior device figures of
   about 33% of a core, 2.55 ms, zero and 7–16%.

I used no handheld, real audio or MIDI devices, or external storage. I did
not run the ARM app, audition the sounds, measure physical latency or test
private songs outside the worktree. Changes are uncommitted in `tf-m32`.
