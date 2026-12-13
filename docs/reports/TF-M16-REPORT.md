<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M16 · More scales and a live scale picker

Built on `tf-m16` from `1c6f17d`. **Tap A on Scale** to browse 22 scales
in six groups. All 12 additions follow Whole Tone. The startup song and
five other full WAV exports match the starting build byte for byte.
The software renderer averaged **151.3 µs/frame** during scale preview,
compared with 273.4 µs/frame in the source picker.

## Controls

- In Simple, open **SONG → Scale**. In Advanced, open **Source → Song Scale**.
  Left/right on either row wraps through the file order below. On other
  Advanced Source rows left/right still selects the track. Advanced resolves
  an A tap on release to keep A + left/right and coarse A + up/down edits.
- In the grid, left/right wraps within a group. Up/down moves to the tile
  above or below the highlight's centre and wraps between the first and last
  groups. **NOW** stays on the committed scale. The large note line follows
  the highlight and song root. A keeps the selection. B or Menu cancels.
- Y toggles the shared source and scale picker preference. It defaults on
  and persists as `preview 0` or `preview 1` in `settings.cfg`. Start plays
  or stops explicitly. Browsing while stopped is silent. With preview off,
  playback keeps the original scale until confirmation. Opening releases
  momentary effects while retaining mute and solo. L/R stay in the picker.

## Scale table and verification

I converted the named intervals in [Tonal's scale dictionary](https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts)
to semitones from the tonic and checked all 22 rows. The links below
identify the corresponding entries in that reference. **No requested
interval changed.** Minor is natural minor, Melodic Minor uses the ascending
form in both directions, and Blues uses the minor blues collection. Pelog
is the requested five-note 12-TET approximation. It does not model the
tuning of a particular gamelan.

| ID | Label | Semitones | Reference |
| ---: | --- | --- | --- |
| 0 | CHROMATIC | 0 1 2 3 4 5 6 7 8 9 10 11 | [Chromatic][chrom] |
| 1 | MAJOR | 0 2 4 5 7 9 11 | [Major][basic] |
| 2 | MINOR | 0 2 3 5 7 8 10 | [Minor][basic] |
| 3 | DORIAN | 0 2 3 5 7 9 10 | [Dorian][basic] |
| 4 | PHRYGIAN | 0 1 3 5 7 8 10 | [Phrygian][basic] |
| 5 | LYDIAN | 0 2 4 6 7 9 11 | [Lydian][basic] |
| 6 | MAJ PENT | 0 2 4 7 9 | [Major pentatonic][basic] |
| 7 | MIN PENT | 0 3 5 7 10 | [Minor pentatonic][five] |
| 8 | HIRAJOSHI | 0 2 3 7 8 | [Hirajoshi][five] |
| 9 | WHOLE TONE | 0 2 4 6 8 10 | [Whole tone][whole] |
| 10 | MIXOLYDIAN | 0 2 4 5 7 9 10 | [Mixolydian][basic] |
| 11 | LOCRIAN | 0 1 3 5 6 8 10 | [Locrian][basic] |
| 12 | HARM MIN | 0 2 3 5 7 8 11 | [Harmonic minor][basic] |
| 13 | MELOD MIN | 0 2 3 5 7 9 11 | [Melodic minor][basic] |
| 14 | BLUES | 0 3 5 6 7 10 | [Minor blues][basic] |
| 15 | IN-SEN | 0 1 5 7 10 | [In-sen][five] |
| 16 | IWATO | 0 1 5 6 10 | [Iwato][five] |
| 17 | PELOG | 0 1 3 7 8 | [Pelog][five] |
| 18 | PHRYG DOM | 0 1 4 5 7 8 10 | [Phrygian dominant][minor] |
| 19 | HUNG MIN | 0 2 3 6 7 8 11 | [Hungarian minor][minor] |
| 20 | DIM H-W | 0 1 3 4 6 7 9 10 | [Half-whole diminished][half] |
| 21 | DIM W-H | 0 2 3 5 6 8 9 11 | [Whole-half diminished][basic] |

[basic]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L4-L19
[five]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L28-L36
[whole]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L55
[minor]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L101-L121
[half]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L186-L191
[chrom]: https://github.com/tonaljs/tonal/blob/main/packages/scale-type/data.ts#L201-L202

## Preview and compatibility

The UI stores the highlight separately. The editor song and autosave retain
the original ID until A. A small command through the existing queue changes
the audio song's scale between blocks. A recording that finishes and sends
a song snapshot during preview cannot overwrite the highlight. Accept,
cancel, preview off and Stop clear the override. Starting again from the
grid applies the highlighted scale if preview is on.

Generators and scale-locked phrases use the current scale at trigger
time. Butterfly sizes its melody range by the current number of degrees.
Tumbler now queues wall, octave, instrument and level until the quantised
hit fires, so a switch from seven to five notes also updates a pending hit.
The other generators already translate degrees at playback. Unlocked
Tracker notes, pad and slice exceptions keep their existing behaviour.
No generator reset, transport restart, retuning of sustained voices, extra
audio engine, render-path allocation or lock is needed. Cancellation
restores the scale exactly. Notes already played and their effect tails
can still be heard, and jam REC includes the audition.

The existing `key <root> <scale> <seed>` record is unchanged. Saves still
use v7 or v8 according to sample maps. Unknown nonnegative scale IDs within
the parser's numeric limits load as Chromatic, keeping root, seed and other
records. Saving then writes ID 0. Negative IDs, invalid roots and invalid
seeds still fail. In a [desktop comparison](../../build/compare.log),
the original ten-scale build rejected the whole song at the key line for
IDs 10, 21, 22 and 1000. The new build loaded all four. IDs 22 and 1000
rendered byte-identically to ID 0.

## Checks and measurements

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed, including ASan and UBSan. Independent interval table, degrees 0–127 and snap inputs 0–127 at all 128 roots, Life ordering, Keys, every scale saved and reloaded, future ID fallback and malformed records. |
| Source sweep | Each of 11 sources ran for 30 seconds on each of 22 scales at MIDI root 127. All 90,948 triggers passed range and scale checks. The test captures generator events before voice stealing and checks the locked Tracker lane after each block. A separate queued Tumbler collision followed the new five-note scale. |
| [make ui-test](../../build/ui.log) and [sanitized UI](../../build/sanitized-ui.log) | Passed using a virtual pad, dummy SDL drivers and a local MIDI FIFO. Covered both entry points, cycling, wrap, FX release, stop and restart, shared Y persistence, A with preview on and off, B and Menu, and all 2,816 root and scale spellings. |
| Audio continuity | A locked phrase matched untouched stereo float PCM for 5,120 frames through preview-off browsing and enabling preview during a sustained note. The next note changed from MIDI 62 to 63, then returned to 62 after cancel. Frame position continued through both changes. |
| Legacy playback | Phrase, Prism Drift and startup hashes stayed at `c29d9a0b`, `d8ff59a9` and `63078316`. Owner 20 s hash was `8f244947`. The saved eight-track owner benchmark reached 118.25× real time on this host. |
| [Whole WAVs](../../build/compare.log) | Desktop builds before and after passed `cmp` and SHA-256 on Demo, Motion, Sounds, Tools, Prism Drift and the owner fixture at 48 kHz PCM16. Demo retained 102,857 frames and SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. |

The [drawing harness](../../tests/draw_calls.c) visits every tile with the
D-pad on the eight-track owner fixture, 257 frames per tile per state.
The 1024 × 768 SDL software renderer counts submissions excluding state
changes and present. CPU time includes present inside `ui_draw`. These
workstation timings vary between runs.

| Picker | Peak calls | Mean µs/frame | Slowest tile mean µs/frame |
| --- | ---: | ---: | ---: |
| Scale playing | 35 | 151.3 | 160.1 |
| Scale stopped | 35 | 151.2 | 160.0 |
| Source playing | 88 | 273.4 | 314.6 |
| Source stopped | 88 | 276.5 | 313.1 |

The scale grid adds one opaque 1024 × 456 texture, about 1.78 MiB at
32 bits per pixel. Both caches together took 296 calls and 4.815 ms at
startup. The first scale frame took 295 µs. The grid can draw directly if
texture creation fails. The note line uses successive letters for seven-note
scales and common enharmonic names elsewhere or in place of double
accidentals. The root is stored as a MIDI number, so the picker can show a
flat equivalent of a sharp on the Key row.

## Builds and screenshots

Both Docker builds completed with zero compiler warnings.
[ELF inspection](../../build/elf.log) showed only SDL2, libm and libc as
direct dependencies on both targets.

| Command | Architecture | Bytes | Highest glibc |
| --- | --- | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64, Cortex-A53 | 436,424 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 471,592 | 2.29 |

The four 1024 × 768 PNGs and all logs are local to the ignored `build/`
directory. `make ui-test` regenerates the images. The controller test drives
audio directly, so callback CPU reads zero.

- [SONG with Mixolydian](../../build/scale-song.png)
- [Simple picker, C harmonic minor](../../build/scale-simple.png)
- [Advanced picker, G Phrygian dominant](../../build/scale-advanced.png)
- [Stopped picker, G melodic minor](../../build/scale-root.png)

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `src/engine/generators.c` | Append IDs, expose one read-only interval table, resolve queued Tumbler pitches on the beat. |
| `src/engine/song.c` | Future scale fallback. |
| `src/platform/queue.h` | Audio-side preview and selection commands, preserve an audition across song sync. |
| `src/ui/ui.h`, `src/ui/editor.c` | Distinguish the two pickers, add group navigation, shortcuts, preview, commit and restore. |
| `src/ui/draw.c`, `src/ui/font.h` | Grid cache, labels, mood lines, note spelling, flat glyph, help and contextual hints. |
| `tests/test.c`, `tests/sources.c`, `tests/record.c` | Interval and persistence tests, full source sweep, pending collision and updated Keys and Life coverage messages. |
| `tests/ui.c`, `tests/screens.py`, `tests/draw_calls.c` | Gamepad flows, PCM continuity, captures, spelling and comparable picker benchmarks. |
| `README.md`, this report | Scale list, controls, compatibility and verification. |

## Device questions

1. Are the group headings, NOW marker, accidentals and longest name
   readable on the Brick? Check held D-pad repeat and A taps versus chords.
2. Do sustained voices, long sends, quantised collisions and rapid Y or
   cancel changes sound clean on headphones, including during jam REC?
3. Does the eight-track song retain comfortable callback headroom while
   scrolling? Check P95, overruns, recording drops, UI CPU and free memory.

No handheld, real audio device or external storage was accessed. ARM
execution, hardware GPU cost, cross-architecture PCM identity and listening
remain unverified. Shipped songs, setup, launcher, buttons, audio priority,
capture selection and `proto/` are unchanged.

The changes remain uncommitted. Git could not create `index.lock` while
staging because the worktree's Git metadata is read-only.
