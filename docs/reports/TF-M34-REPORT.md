<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M34 · Song-wide undo and redo

2026-12-14 · `tf-m34` · baseline `0a09f16`

**Menu + Left undoes one edit. Menu + Right redoes it.** The journal
holds 100 edits across Simple and Advanced, including Clear Arrangement.
All four test targets passed. Both release builds had zero compiler
warnings. All 12 masters and 38 stems matched the baseline byte for byte.

## Controls and scope

Hold Menu first, tap a direction, then release Menu. This works on the
editing pages, in Keys, on SAMPLE and in the looper. The virtual XY
combination still owns the D-pad while active. Menu + Up and Down retain
metronome and tap tempo. Confirmation prompts and count-in retain their
own controls. A successful restore closes the music picker and cancels
any source, chord or scale preview.

After the first edit, the page menu adds **Undo** and **Redo** after the
page actions and before Rec Jam WAV. A dash marks an empty direction.
The action appears on the row and in a 1.8-second message such as
**UNDO: PRESET TRACK 2**. Menu → Y and the hint bar show the shortcuts.
A held value direction or an uninterrupted stick turn makes one step.
Separate taps make separate steps. A new edit drops redo. Navigation,
previews, mode changes, saves and failed loads preserve history.
Successful load, New and exit clear it.

- **Song edits** include Tracker rows, chains, phrase fields, generator
  recordings, note takes, presets including My Sounds, parameters, source
  patterns, track enable and removal, sends, master FX, modulation, stick
  and FX takes, meter, feel, metronome switch, scale, tuning, chords,
  harmony, arpeggiators, MIDI routes and clock, export settings, tempo
  including Set Song Tempo, sample assignments, scenes and order.
- **Undo Note Take** still removes the most recent unchanged take while
  keeping later mix edits. That removal is itself reversible with Menu +
  Left. Finish a note, generator or automation pass before restoring.
- **SAMPLE → EDIT → Y** still selects the source of the last WAV edit.
  Temporary looper layers keep M33's Undo Last Layer and Redo Layer.
  WAV data, library file operations, preferences, unsaved live effects
  and ordinary non-scene mutes stay outside the song journal. A patch in
  either direction of history reserves its WAV slots against deletion or
  reuse. Loading or starting a song releases the old history's reservations.
  Other songs on disk still depend on preserving their WAVs.

## Design and memory

The editor keeps one canonical copy of the open song. It compares the
base mix plus stored arrangement, just as Save Song does. Entering a
different scene, following a queued jump or moving the cursor never
records the displayed mix as an edit. Compound edits such as isolating a
shared instrument and rewriting its pattern links are one operation.
This was the reason to use snapshot differences. A separate inverse for
each control would also have to reconstruct those dependent changes.

A step stores the other version of each changed 64-byte chunk and a
16-bit chunk index. Undo and redo swap the bytes in place. A repeat
rebuilds the last step from the gesture's starting state, so a reversal
can shrink its footprint to zero. Named asynchronous takes are separate
steps. The oldest step is released before allocating its replacement.
An allocation failure clears the unusable chain and reports low memory.

| Retained storage on x86-64 | Bytes |
|---|---:|
| One canonical Song | 916,200 |
| History with 100 step descriptors | 4,824 |
| 100 single-chunk tempo edits, including both rows above | 927,624 |
| Worst case, 100 × 14,316 chunks × 66 bytes plus Song and History | 95,406,624 |
| Including the two pre-existing note-take snapshots at maximum | 97,239,024 |

The bound covers retained data, excluding allocator overhead, the editor's
ordinary song, engine queues and audio pools. The change scan also uses
a temporary 28,632-byte index list and short-lived scene copies on the
UI stack. The test fills every chunk of every slot, then appends another
dense image and checks the same ceiling. These artificial images exercise
storage only. They never reach playback.

### Playback

Only the UI thread owns the history or allocates differences. A restore
checks queue capacity before moving the cursor. It publishes the completed
state through the preallocated single-producer/single-consumer song queue.
The callback sees one restore command at a block boundary. No journal
access, heap operations, file access or locks were added to render.

Ordinary edits preserve playback position, including scene levels, tempo
and mute. The scene tag and existing revision check handle a bar crossing
between enqueue and consumption. Shared edits retain the actual playing
predecessor for Previous sounds. Changes to the order, scene timing, exit,
Lift or sound inheritance can invalidate a playing or queued block. Those
restores stop, replace and restart the running song from its base in one
command. A new transport serial rejects stale scene notifications. A
stopped song stays stopped. An active tape capture or unfinished loop
pass blocks a restart. A playing audio loop follows the transport.

## Files

| File | Change |
|---|---|
| `src/ui/history.c` | Canonical state, reversible chunk storage, action labels, coalescing, memory accounting, sample reservations and scene classification |
| `src/ui/ui.h` | Journal state, APIs and menu sizing |
| `src/ui/editor.c` | Capture at song commits, scale picks, export time, scene operations and recordings. Restore selection, transport and input state. Dispatch shortcuts and menu rows |
| `src/ui/sticks.c` | End a gesture on centre |
| `src/ui/record.c`, `jobs.c`, `library.c` | Name take, automation, tape and sample edits, protect sample references and free history at shutdown |
| `src/platform/queue.h` | Cancel previews, refresh scene mutes and apply structural restores atomically with a fresh transport serial |
| `src/ui/draw.c`, `small.h` | Dynamic labels, two-column layout, help and shortcut hints in both sizes |
| `tests/ui.c`, `tests/draw_calls.c`, `tests/screens.py` | Round trips, controller and playback tests, memory ceiling, test instance cleanup and new captures |
| `README.md` | Controls, lifetime, playback and audio boundaries |

No song record, version, parser, writer, DSP, default setting, shipped
song, fixture or golden changed. History lives in the UI only. Setup,
launcher, bindings, realtime priority, capture-device selection and
`proto/` are untouched.

## Verification

- [make test](../../build/test-final.log) and [make sanitize](../../build/sanitize-final.log)
  passed. The final repeats reused separately compiled engine objects at
  the respective Makefile flags. The sanitizer build used a separate
  copy under `build/san/`. PCM hashes stayed `c29d9a0b`, `d8ff59a9`,
  startup `63078316` and owner 20 s `8f244947`.
- [make ui-test](../../build/ui-final.log) and
  [make sanitize-ui](../../build/san-ui-final.log) passed, including
  the existing RGB comparisons. ASan and UBSan reported no errors.
  Tests used dummy SDL, simulated controller edges, fake audio,
  pipes and PTY MIDI.
- For each new edit case the UI test captures the base song independently,
  undoes and redoes through Menu shortcuts, compares full Song bytes,
  serializes both states for byte comparison and checks 6,144 stereo float
  frames plus dry stem values at block boundaries. Cases cover Tracker
  links and notes, patches, presets, sources, modulation, sends, FX,
  tracks, export, rhythm, tuning, scale, chords, harmony, arpeggiators,
  MIDI, samples, note and FX takes, randomise, capture, repeat, removal,
  scene settings, mute and clear. It also checks both menu actions, held
  repeats, encoder reversal and centring, branch replacement, a full
  command queue, file boundaries, 107 edits with 100 retained, all 100
  undos and redos, and a stale scene response after clear.
- The [offline comparison](../../build/compare.log) used pre-change and
  final desktop executables, both factory WAVs and `--whole --stems`.
  `cmp` matched all **50 WAV files** including headers across demo,
  motion, sounds, tools, owner-4tools, prism-drift and generated one-note
  BRICKSYNTH v1–6 songs. Demo had 102,857 frames and SHA-256
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  Private legacy songs and a full optional sound pack were not tested.

## Desktop budget

Intel Core Ultra 9 285HX, native GCC 15.2.0, `-O3 -fno-math-errno
-ffp-contract=off`, 20 seconds of music per case in 256-frame blocks.
Higher multiples of real time are faster. The first [before](../../build/before.log)
and [after](../../build/after.log) used normal scheduling. The repeat
[before](../../build/pinned-before.log) and [after](../../build/pinned-after.log)
used affinity to CPUs 2 and 4.

| Workload | Before × | After × | Pinned before × | Pinned after × |
|---|---:|---:|---:|---:|
| Owner | 117.67 | 107.38 | 119.02 | 118.97 |
| Eight heavy tracks + REC + monitor | 47.38 | 45.89 | 45.86 | 45.70 |
| Same with eight live layers | 46.23 | 44.84 | 44.92 | 44.64 |
| 32 Granular voices + eight tracks + REC | 29.57 | 29.53 | 28.96 | 29.23 |
| Full FX + Motion + Granular + REC | 27.74 | 27.68 | 27.49 | 27.37 |
| Eight arpeggiators + Ladder + FX + Motion + Voice + REC | 30.19 | 29.79 | 29.90 | 29.71 |
| Owner Fade + FX + ramp | 54.80 | 54.78 | 54.35 | 53.91 |

Both `tests/budget.c` executables had identical SHA-256 hashes. The
benchmark measures engine throughput and excludes UI history. The pinned
eight-track workload took 0.4361 → 0.4377 seconds, about 2.18% of
playback time. Both counted 3,650 full blocks and 5,263 notes. All REC
cases reported zero drops. Host scheduling and load varied.

A [separate local harness](../../build/restore-cost.c) alternated undo
and redo every block with the owner fixture and 16 scenes. Wrappers
asserted against malloc, calloc, realloc, free and pthread mutex acquisition
inside `render_block`. It compared editor and engine songs after each
block. [Results](../../build/restore-cost.log) include command processing,
render and publication. The harness ran serially on desktop CPU 6.

| 1,000 operations each | Mean UI action | Mean block | Max block |
|---|---:|---:|---:|
| Scene tempo | 50.4 µs | 64.9 µs | 0.082 ms |
| Clear Arrangement | 76.0 µs | 147.6 µs | 0.179 ms |

A [12-second dummy SDL run](../../build/live.log) with the owner song
and Jam REC wrote 591,104 frames. The first window had p95 0.137 ms,
with maximum 0.346 ms overall and zero missed deadlines, skips or drops.
Software PLAY drawing averaged 1,061.5 µs per frame with eight tiles
and 709.6 µs with four. These are desktop measurements.

## Builds and screenshots

| Build | ELF | Bytes | Highest required glibc |
|---|---|---:|---|
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE | 880,648 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE | 941,088 | 2.29 |

Both compiler logs were warning-free. [ELF inspection](../../build/elf.log)
found only SDL2, libm and libc as direct dependencies. Logs, harnesses,
PNGs and binaries are local ignored outputs under `build/`.

| View | NORMAL | SMALL |
|---|---|---|
| Named undo | [Menu](../../build/undo-menu.png) | [Menu](../../build/small-undo-menu.png) |
| Named redo | [Menu](../../build/redo-menu.png) | [Menu](../../build/small-redo-menu.png) |
| Advanced | [Menu](../../build/advanced-menu.png) | [Menu](../../build/small-advanced-menu.png) |
| Preset restored | [Undo](../../build/undo-edit.png) | [Undo](../../build/small-undo-edit.png) |
| Preset reapplied | [Redo](../../build/redo-edit.png) | [Redo](../../build/small-redo-edit.png) |
| Held Menu | [Hints](../../build/undo-shortcuts.png) | [Hints](../../build/small-undo-shortcuts.png) |
| Page help | [Music](../../build/simple-help.png) | [Music](../../build/small-simple-help.png) |
| Advanced help | [Performance](../../build/help-fx.png) | [Performance](../../build/small-help-fx.png) |

## Device questions

1. Can both directions be reached comfortably on the Brick while holding
   Menu without accidental quit, taps or virtual XY input? Check both
   layouts and physical stick centring.
2. During eight heavy tracks and REC, repeat large edits and restores.
   Compare audio near 33% of one core, callback maximum near 2.55 ms,
   zero overruns and UI around 7–16%. Check free RAM with a loaded pack,
   100 large edits and the looper pool active.
3. Listen across scene boundaries, Previous inheritance, external MIDI
   notes, queued jumps and structural restarts. Check that the restart
   from the top feels predictable with a playing loop.

No physical device, real sound or MIDI port, ARM execution, deployment
or push was used. Changes remain uncommitted in the milestone worktree.
