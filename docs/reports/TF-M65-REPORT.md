<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M65 · Goldberg Var. 1

[Song](../../app/songs/goldberg-1.tfly) · [Listening guide](TF-M65-LISTEN.md) · [Stereo WAV](../../build/m65/goldberg-1.wav) · [Manual](../MANUAL.md#goldberg-var-1)

Branch `tf-m65`, baseline `09f1620`. In **Menu → Load Song** go **Right**
once from WINTER or **Left** seven times from DEMO. Press **A** twice,
then **Start**. Switch on Captions and tap **L** from PLAY for both lines
in VIEW. Save changes in a numbered slot.

Only BWV 988, Variation 1 plays. The 32 written bars in G major take
64 bars with both repeats. Each half takes 24 seconds at quarter = 120.
The 48 kHz, 24-bit master measures **−15.9 LUFS integrated, −6.8 dBTP,
1.0 LU LRA** with zero observed limiter reduction and zero voice steals.

## Reading the score

[IMSLP’s catalogue](https://imslp.org/wiki/Goldberg-Variationen%2C_BWV_988_%28Bach%2C_Johann_Sebastian%29)
identifies the Schmid first edition, Nuremberg, ca. 1741. I read
*Variatio 1 a 1 Clav.* on printed page 2, PDF page 4, by hand from
[IMSLP #394103](https://vmirror.imslp.org/files/imglnks/usimg/0/07/IMSLP394103-PMLP02982-N55005962_%28BWV_988%29.pdf).
For the second reading I used new enlargements of
[#74598](https://vmirror.imslp.org/files/imglnks/usimg/2/2d/IMSLP74598-PMLP02982-Goldberg_Variations_%28facsimile%29.pdf).
Both scans show the same copy in Paris. [CREDITS](../../CREDITS) lists
the complete PDF digests, editions, pages and editorial contributions.

My first draft used pitch names. I independently entered the second
reading in staff coordinates, counting line and space positions from
the bottom up, with clef changes, accidentals, rests and continuations.
Then I converted those coordinates to pitches and compared the two
readings. Both had mistakes. I returned to Schmid for disagreements
and used Becker’s [Bach-Gesellschaft III, pp. 264–265, IMSLP #00823](https://vmirror.imslp.org/files/imglnks/usimg/f/f8/IMSLP00823-BWV0988.pdf)
to check unclear clefs, beams, accidentals and ledger lines. No digital
score or recording supplied notes. This was a second pass by the same
reader. It cannot rule out a shared misreading.

* Bars 4, 13–14 and 21–24 switch clefs inside the figure. The tracks
  follow the printed hands even where their pitches reverse order.
  In 13, the right descends from D5 to two F♯3 attacks under the left.
* In 12, the right hand's low A3 sits against the left hand's G3.
  The close noteheads belong to separate parts. In 16–17 the bass D2
  sits below a ledger line. Bar 18 ends B–A–G–F♯ in the upper part.
* Bars 9 and 29 open on B5, in the space above a single ledger line.
  In 29 the F naturals in both parts lead into the chromatic ascent
  and cancellation in 30. The right hand reaches D6.
* The ties over 7–8, 20–21 and 22–23 each dispatch once. In particular
  the B4 at beat two of 20 extends through the first sixteenth of 21.

Local working notes include the [rough draft](../../build/m65/proof/first.txt),
[second pass](../../build/m65/proof/second), [initial comparison](../../build/m65/proof/differences),
[reconciled staff positions](../../build/m65/proof/reconciled) and
[converted pitches](../../build/m65/proof/rechecked). All 64 reconciled
staff-bars agree with the shipped bar table. Only the table ships in source.

## Arrangement and files

[tools/goldberg.c](../../tools/goldberg.c) keeps the printed notes in
two columns, with 12 sixteenth positions per hand per bar. The generator
checks bar sums, ties, gate bounds, cell collisions and caption widths.
It writes [goldberg-1.tfly](../../app/songs/goldberg-1.tfly) through the
ordinary song writer. The checked-in copy adds its SPDX header.

| Scene | Row | Written bars | RH attacks | LH attacks | Entry |
| --- | --- | --- | ---: | ---: | ---: |
| A | 00 | 1–16 | 148 | 135 | 0:00 |
| B | 01 | 1–16 | 148 | 135 | 0:24 |
| C | 02 | 17–32 | 150 | 119 | 0:48 |
| D | 03 | 17–32 | 153 | 119 | 1:12 |

* Each scene recalls both sounds and uses Cut. D ends on Stop.
  The 96 phrases and eight chains are independent across passes.
  Fifteen captions point out the exchanges, crossings and repeats.
* *A 1 Clav.* calls for one manual. I chose a single 8′ so the quick
  exchanges share one attack colour without a second choir beating
  against the first. T1 right and T2 left have slight opposing pans
  (+9 and −9), equal volume 62 and room sends 16. Both use fixed
  quill touch. The engine takes the written level 90 to 100.
* The 120 BPM pulse gives eight sixteenths per second. Ordinary
  sixteenths keep all six ticks. Eighths lift two ticks early, longer
  notes one tick early, and each half’s final beat rings in full.
  The first repeat is literal. The only variation in D is a short
  upper-neighbour shake on B4 in 20. C5–B4–C5 take three ticks each,
  then B4 sustains to the original release. Offset attacks use lane 2.
  The shake is editorial and lives outside the printed table.
* Werckmeister III at A4 = 415 Hz, reference C, keeps the two existing
  Bach selections and this one at the same pitch. The narrower G–D
  and D–A fifths colour the move from G to D. Tempo, registration,
  articulation and tuning are performance choices. I make no claim
  about Bach's own setup.

[src/ui/ui.h](../../src/ui/ui.h), [editor.c](../../src/ui/editor.c),
[draw.c](../../src/ui/draw.c) and [view_draw.h](../../src/ui/view_draw.h)
append song ID 31, handle the label and group it between WINTER and
DIALOGUE. Existing song IDs and DEMO startup are unchanged. There is
no new control or screen. [README](../../README.md#goldberg-var-1),
[MANUAL](../MANUAL.md#goldberg-var-1) and [TUTORIAL](../TUTORIAL.md)
cover the music and navigation. [build.sh](../../build.sh) and
[package.py](../../tools/package.py) include the song. The
[Makefile](../../Makefile) adds the test, listening, UI fixture, cleanup
and bench targets. [tests/ui.c](../../tests/ui.c) and
[screens.py](../../tests/screens.py) cover navigation, playback, captions
and capture at three sizes.

## Compatibility and verification

The file is 46,765 bytes, TUMBLEFLY 7, with no new record, sample pack,
DSP, render allocation or lock. All its phrase and chain IDs fit below
128. The baseline desktop player rendered the new song. No claim about
older releases was tested. No engine or platform source changed.

The baseline and updated desktop builds rendered the 15 prior built-ins,
both fixtures and four small constructed BRICKSYNTH 1–4 files at 24 bits.
All **114 masters and stems** matched. [Baseline](../../build/baseline.sha)
and [updated](../../build/desktop.sha) SHA-256 manifests both hash to
`f383d879f080d2b095ea0023dc67e5a1f32601368b157fafeedd36421e81c989`.
The legacy probes exercise representative files. They do not cover
every possible external user song.

[tests/goldberg.c](../../tests/goldberg.c) loads the shipped file and checks
the [ledger](../../build/goldberg.events) against actual voice serials,
track, lane, pitch, instrument, registration, level and gate at the first
sample of every onset. One tick is exactly 1,000 frames. The four direct
starts and the continuous pass matched all **1,107** attacks, including
the three extra attacks in D. A separate check compares repeat content.
Generation and canonical resave matched byte for byte. Two engine runs
matched sample for sample on stereo PCM and at block ends on both stems.

[tools/goldberg_listen.sh](../../tools/goldberg_listen.sh) compares two
entire desktop WAV exports including both stems and runs FFmpeg EBU R128.
Music occupies 4,608,000 frames plus 192,000 release frames. Both
4,800,000-frame masters matched, as did each stem pair. The
[measurements](../../build/final-listen.log) include mono and 150 Hz
high-pass checks. I auditioned mono excerpts of the opening, crossings,
shake and ending. Full stereo and device listening remain open.

## Performance

[Baseline](../../build/pin-base.log) and [updated](../../build/pin-after.log)
runs of `tests/budget.c` used the same desktop CPU 5 on an Intel Core
Ultra 9 285HX, GCC with `-O3 -fno-math-errno -ffp-contract=off`.
The two budget binaries matched byte for byte. Other jobs were active.
Both runs had zero late blocks and zero drops in the paired capture cases.

| Desktop case | Before | After |
| --- | ---: | ---: |
| Owner four tools, × real time | 95.39 | 100.36 |
| DEMO, × real time | 103.16 | 100.44 |
| Eight tracks + REC + monitor, × real time | 36.06 | 35.09 |
| Full FX + Motion + Granular 32 + eight tracks + REC, × real time | 21.77 | 21.88 |
| Eight tracks + REC + monitor, VIEW off, two means in µs | 144.08 / 143.82 | 147.67 / 147.75 |
| Same with VIEW on, two means in µs | 143.55 / 143.89 | 147.57 / 147.44 |
| Largest of those four maxima in ms | 0.189 | 0.176 |

The VIEW means rose about 3% on identical code. I repeated with CPU
affinity because the [initial baseline](../../build/before.log) and
[unrestricted suite run](../../build/test2.log) varied considerably with
load, from 40.75× to 30.95× in the eight-track recording case.

### Song probe

[Scene timings](../../build/m65/bench.log) use 4,500 blocks of 256 frames
per scene at 48 kHz. All 18,000 met the desktop deadline of 5.333 ms.
Scene starts fall exactly at block boundaries.

| Scene | Peak voices | Desktop mean / p95 / max in µs | A53 estimate mean / p95 in ms |
| --- | ---: | ---: | ---: |
| A | 2 | 13.6 / 14.8 / 70.1 | 0.593 / 0.596 |
| B | 2 | 13.5 / 14.8 / 30.2 | 0.593 / 0.596 |
| C | 2 | 13.4 / 14.6 / 61.1 | 0.594 / 0.596 |
| D | 3 | 13.5 / 14.6 / 25.8 | 0.594 / 0.596 |

For comparison with [WINTER](TF-M56d-REPORT.md), I allowed 450 µs
per block and 73 µs per active lane including release at the end of
each block. This uses WINTER’s solo violin allowance as a proxy for a
single quill. There is no measured A53 quill coefficient here. The
extra lane in D briefly raises the estimate to 669 µs. This model
cannot predict dispatch spikes, scheduling or contention with VIEW
and REC. The 1.76 ms mean and 2.55 ms maximum targets need a device test.

[make brick-bench-pack](../../build/bench-pack.log) produced
[brick-bench.tar.gz](../../build/brick-bench.tar.gz) with the song
verified byte for byte and `goldberg-budget-aarch64`. Run
`./goldberg-budget-aarch64` from the unpacked `brick-bench` directory.

## Screens and build evidence

| Existing screen | Normal | Small | Square |
| --- | --- | --- | --- |
| Load Song | [PNG](../../build/goldberg-load.png) | [PNG](../../build/small-goldberg-load.png) | [PNG](../../build/square-goldberg-load.png) |
| PLAY | [PNG](../../build/goldberg-play.png) | [PNG](../../build/small-goldberg-play.png) | [PNG](../../build/square-goldberg-play.png) |
| VIEW | [PNG](../../build/goldberg-view.png) | [PNG](../../build/small-goldberg-view.png) | [PNG](../../build/square-goldberg-view.png) |

* [Brick](../../build/brick.log) and [desktop](../../build/desktop.log)
  builds passed with zero compiler warnings. The application requires
  only SDL2, libm and libc on AArch64. The song bench needs libm and libc.
  Both require at most GLIBC_2.29. [Package verification](../../build/packages.log)
  passed for all three archives, including fake launchers and upgrades.
  I ran `tools/package.py` and `tests/packages.py` directly.
* [make ui-test](../../build/screens-continued.log) passed with dummy
  drivers and fakes, unchanged existing goldens and nine captures.
  After fixing the tutorial navigation counts, I repeated the suite.
  The final Docker client disconnected during the run. I followed the
  same running container to exit 0 and collected its log.
* `make readme-check` passed with 18 songs and fixtures.
  [make goldberg-listen](../../build/final-listen.log) passed.
* [make test](../../build/test-final.log) passed, including the Vary
  matrix for the new song, regeneration, round trip, playback and old
  goldens. The desktop tests reused engine objects per flag set, with
  `engine.c` rebuilt for the tutorial instrumentation. The baseline
  budget run needed the usual `build/record-fixture` directory.
* The [sanitizer run](../../build/san-final.log) used the Makefile’s
  AddressSanitizer and UndefinedBehaviorSanitizer flags in a separate
  local build. It was terminated during `sourcetest` after the looper
  checks. I split out [the remaining recipes](../../build/rest/build/remaining.mk)
  starting at that test using the same flags and objects. Early retries
  exposed leftover temporary exports, a missing credits file and an
  output directory needed before rendering presets. I used clean test
  directories with the required inputs and ran recording before budget
  to keep their outputs separate. The two B5 corrections landed after
  the sanitizer copy was made. I [reran Goldberg and Vary](../../build/san-goldberg.log)
  with sanitizers against the final file. Both passed.
  [All ten resumed tests](../../build/san-complete.log) passed through
  completion. The full sanitizer suite therefore passed in parts.
  I did not obtain a single uninterrupted `make sanitize` exit.

## Handheld checks still open

No Brick, physical controls, real capture device or hardware speakers
were used. Check the bench maximum, then watch late blocks, drops and UI
load with REC and VIEW at the repeat cuts and D’s shake. At low volume
check whether the low D remains audible under the high answer at 0:48.
Listen for harshness at 1:30 and a clean release after the unison G.

The changes remain uncommitted in `tf-m65`. Git could not create
`index.lock` because the worktree’s Git metadata is read-only.
