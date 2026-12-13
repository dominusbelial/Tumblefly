<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M17 · Harmony

Implemented on `tf-m17` from `17fe2dc`. **All six existing songs rendered
byte-identically on desktop.** With harmony off, the eight-track recording
stress case measured 45.28× before and 45.36× after, with zero drops.
Both release builds require at most glibc 2.29. Handheld performance and
listening remain unverified.

[Four-bar example WAV](../../build/pop.wav) ·
[Editable example song](../../build/pop.tfly) ·
[Controls in README](../../README.md#make-a-chord-progression)

The example starts from Demo, adds I–V–vi–IV, sets T1 to Chord and T2 to
Chord+Scale with a third. The shipped songs are unchanged. The example,
screenshots, binaries and logs are local to the ignored `build/` directory.

## Controls and musical behavior

1. Select a PLAY tile and press **Y**. Scroll to **Follow** on SOUND and
   set it to Chord. Use the same page for Harmony, Role and Role Octave.
   In Advanced, these controls follow the generator settings on Source.
   Hold A with left/right to edit there. B resets a field.
2. Press **A** on **SONG → Chords**, or on the last Source row in
   Advanced. **X** opens presets. Up from the first row also selects
   the presets entry. **A** loads an editable copy.
3. Move with the D-pad. Press **A** to add the first chord or edit a slot.
   Left/right selects the degree and up/down selects quality. **L/R**
   cycles 1, 2 and 4 bars in the editor. **Y** inserts a copy after the
   cursor. **Select + Y** deletes it. Deleting the last slot restores
   OFF. **B / Menu** leaves the editor. PLAY shows the active chord in
   gold and the editor marks it NOW.
4. In either picker, **Y** toggles the shared Preview preference,
   **Start** plays or stops, **A** confirms and **B / Menu** cancels.
   Preview pins a single highlighted chord or runs a preset at the
   current musical position. It affects participating tracks only.
   A song with every track on Scale and Role Off sounds unchanged.
   Browsing while stopped is silent. A jam records what is heard.

### Timing and pitch

A progression holds up to 16 slots. Degrees are offsets from the song
tonic, with major-scale Roman numbering and flats for the intervening
semitones. This keeps vi, iv and ♭VII explicit across all 22 scales.
Quality selects major, minor, diminished, dominant seventh, major seventh,
minor seventh, sus2 or sus4. Displays use common enharmonic pitch names.

The eight presets are I–V–vi–IV, vi–IV–I–V, ii–V–I (two bars on I),
i–♭VI–♭III–♭VII, 12-bar blues with dominant sevenths, i–iv–v,
Andalusian i–♭VII–♭VI–V and I Only. The clock adds the selected row's
bar offset to elapsed musical time. It runs through tempo commands,
order wraps and phrase loops. Whole Song export retains the existing
order length. Bars export can cover a longer progression.

Scale keeps generator pitches and the original opt-in Phrase Lock.
Unlocked Tracker notes stay literal. Chord snaps new notes to the nearest
chord tone, with ties down. Chord+Scale gives the first sixteenth of
each beat to chord tones and uses scale tones between them. With no
progression both fall back to Scale. Changing chords leaves held melody
voices untouched. Tracker pitch effects and modulation remain available.
The preview override lives on the audio engine, survives song sync and
clears on cancel, commit, Preview Off or Stop. It never enters autosave.

### Voices and roles

Harmony applies to generated and sequenced notes. It adds a third,
fifth, both, an octave, or a fifth and octave. Thirds and fifths span two
and four scale steps, or four and seven semitones in Chromatic. A followed
chord tone uses the next two chord tones in inversion. High notes wrap by
octaves. The parts use 75% of the lead level. Gates, CUT, OFF and
retrigger follow the lead lane. Generator takes capture the resolved lead.
Keys and MIDI retain their separate live pool.

Each extra borrows a spare lane, starting at the high end of the track's
six lanes. A Tracker note reclaims its own lane. The local allocator and
the 32-voice allocator prefer stealing the oldest harmony voice. Extras
are skipped when only leads remain at capacity. The existing balancing,
newest-note protection and quiet/tail preference then apply to lead
stealing. Dense tracks can lose some or all of a voicing.

Root and Drone replace source attacks. Root holds the current root until
the chord changes. Drone holds its starting root and perfect fifth through
changes. Bass plays a one-beat root on changes, suppresses coincident
source attacks and folds subsequent notes into the chosen octave.
Octaves 0–5 default to 2. Without chords, roles use the song key.
Role attacks use the Source instrument and its natural envelope, so
one-shots and decaying instruments can fall silent. Tracker tempo commands
still run. All state is bounded. No render-path allocation or lock was added.

## Format and compatibility

Saves retain v7, or v8 for slice maps. The previous parser rejects unknown
records and ignores comments. Two reserved comment tags allow old builds
to load the rest of a song. Re-saving there drops the extensions.

- `#tf-chord degree quality bars` stores 0–11 semitones, quality 0–7
  in the order above and 1, 2 or 4 bars. Lines play in file order.
- `#tf-harmony track follow harmony role octave` stores track 0–7 and
  zero-based mode IDs in UI order. The neutral values are `0 0 0 2`.
  Neutral tracks and the empty progression write no tags.

[Desktop comparisons](../../build/compare.log) used the untouched and
final Docker-built executables, identical sample banks, whole-song
48 kHz PCM16 exports and `cmp`. Demo, Motion, Sounds, Tools, Prism Drift,
the owner fixture and generated BRICKSYNTH v1–v6 examples matched.
Demo retained 102,857 frames and SHA-256
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
The previous executable also loaded the new example and produced the
original four-bar Demo WAV exactly. The new executable produced different
PCM with the tags enabled.

## Tests and builds

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed. Unchanged phrase, Prism Drift, startup and owner hashes of `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`. |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan. The initial command session ended with signal 15. Clean monitored reruns completed, including the final generator sweep. |
| [make ui-test](../../build/ui.log) | Passed with dummy SDL drivers, virtual pad and local MIDI FIFO. Covered both entry points, insert/delete through 16 slots, length wrap, settings, preview toggle, sync, PCM continuity, cancellation and restart. Regenerates the PNGs. |
| Extra sanitized UI | One launch stopped before setup with ASan DEADLYSIGNAL and no stack trace. The same binary passed at [32 MiB](../../build/ui-sanitize-retry.log) and again at the [default 8 MiB](../../build/ui-sanitize-default.log) stack. Cause unconfirmed. |
| Timing and pitch | Two loops per preset in every key, all MIDI pitches, all qualities and scales, 137/173 BPM changes with residual carry, delayed Tracker attacks across changes, seek, one-bar order under 12-bar blues. All ten generators emitted only chord tones across 632 attacks. |
| Render and pool | Seven non-silent four-bar dry stems matched independently programmed literal parts sample for sample, covering Chord, unchanged Tracker, triad, Drone, Root, Bass and Rings. Gate, OFF, CUT, simultaneous lanes, all six voicings, local and global stealing, role reactivation, validation and round trip passed. |

Both builds emitted zero warnings. [ELF inspection](../../build/elf.log)
found only SDL2, libm and libc as direct dependencies.

| Command | Target | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 466,344 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 501,088 | 2.29 |

## Desktop CPU budget

[tests/budget.c](../../tests/budget.c) ran with native GCC 15.2, the
project optimization flags, an Intel Core Ultra 9 285HX and affinity to
CPUs 2 and 4. [Medians](../../build/medians.log) use three alternating
before/after runs, 20 seconds per workload and 256-frame blocks. Higher
is faster. Counts of triggers and full blocks matched. All recording
cases reported zero drops.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner, eight enabled | 121.78 | 121.92 |
| Stopped | 472,947 | 455,965 |
| Owner + REC | 123.57 | 123.80 |
| Owner + REC + T2 source preview | 112.26 | 113.02 |
| Prism Drift | 132.81 | 132.18 |
| Worst | 62.11 | 61.93 |
| Worst + REC + monitor | 61.49 | 61.29 |
| Eight tracks + REC + monitor | 45.28 | 45.36 |
| Three tracks + REC + monitor | 79.34 | 79.37 |
| Granular 32 + eight tracks + REC + monitor | 30.55 | 30.49 |
| New sources + Granular 32 + REC + monitor | 30.33 | 30.37 |
| Motion + Granular 32 + REC + monitor | 29.71 | 29.77 |

Playing throughput changed by less than 0.7% in every default workload.
Stopped took about 42–44 µs total. An [additional owner run](../../build/active.log)
counted voices after every block. Median throughput was 122.21× with
features off, 118.31× with all tracks on Chord, 117.19× with T2 also
on Triad and 109.69× with Chord and Triad on all eight. All peaked at
32 voices. Software PLAY drawing on the saved owner song averaged
1,093.7 µs/frame, peaking at 344 submissions.

## Screenshots

- [SONG](../../build/chords-song.png) · [Empty editor](../../build/chords-off.png) · [Playing editor](../../build/chords.png)
- [Chord picker](../../build/chord-pick.png) · [Preset picker](../../build/chord-presets.png)
- [PLAY](../../build/chords-play.png) · [SOUND](../../build/harmony-sound.png) · [Advanced Source](../../build/harmony-source.png) · [Help](../../build/help.png)

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `src/engine/harmony.c` | Song and engine state, presets, chord lookup, follow and voicing rules. |
| `src/engine/generators.c`, `src/engine/engine.c` | Shared pitch snapping, trigger and tick integration, roles, gate ownership, voice priority and source auditions. |
| `src/engine/song.c` | Defaults, tagged records, range validation and saving. |
| `src/platform/queue.h` | Chord preview commands and audio-to-UI position. |
| `src/ui/ui.h`, `src/ui/editor.c`, `src/ui/simple.c` | Navigation, editing, track settings and preview lifecycle. |
| `src/ui/draw.c`, `src/ui/font.h` | Editor, pickers, track rows, PLAY label, glyphs, help and hints. |
| `Makefile`, `tests/harmony.c`, `tests/sources.c` | Engine, format, timing, pool, generator and WAV tests. |
| `tests/ui.c`, `tests/screens.py` | Controller paths, PCM assertions, navigation updates and captures. |
| `README.md`, this report | Usage, compatibility and verification. |

## Device questions

1. Are small accidentals, minor numerals, NOW and the PLAY chord legible
   on the Brick? Check D-pad repeat, shoulder lengths and Select + Y.
2. Do long tails, fast preview changes, root attacks and dense voice
   stealing sound musical on headphones? Compare sustained and percussive patches.
3. On the eight-track owner song with REC, check callback P95, max,
   overruns, dropped frames, UI CPU and memory with harmony off and on.

No device, real audio input/output or external storage was used. ARM
execution, cross-architecture PCM, hardware timings and listening remain
unverified. Setup, launch, mappings, audio priority, capture selection,
shipped songs and `proto/` are unchanged. Work is uncommitted in `tf-m17`.
