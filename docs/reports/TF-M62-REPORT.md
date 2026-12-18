<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M62 · Bach Fugue

[BACH FUGUE](../../app/songs/bach-fugue.tfly) plays all 72 bars of the last movement of J. S. Bach’s Toccata in E minor, BWV 914. The [listening guide](TF-M62-LISTEN.md) links the master and three aligned voice exports and marks nine subject entries, including the varied bass entry in bar 17.

## Playing the fugue

In **Menu → Load Song**, move **Right** once from WINTER or **Left** seven times from DEMO. Press **A** twice to load. Turn on **Menu → System → Captions**, press **Start** and tap **L** from PLAY to read both lines in VIEW. Tap **R** to return. On PLAY, use **A** to mute each of the other two tracks. Mutes belong to the current scene. Save edits to a numbered slot.

T2 introduces the subject in the centre. T1 answers on the right (+14), and T3 enters on the left (−14). The tracks follow contrapuntal lines across clefs and staves. At 1:48.125 a low entry belongs to T2 despite its bass register. Try muting T1 and T3 before this point in scene G. The 23 cues give the musical event and a track or mute instruction, with at most four cues per scene. Captions start on bar lines. The guide gives the precise attacks, including the half-bar delays in bars 26 and 41.

## Edition and checking

I transcribed the [public-domain BGA scan](https://s9.imslp.org/files/imglnks/usimg/1/1d/IMSLP03204-Bach_-_BGA_-_BWV_914.pdf) listed in the [IMSLP catalogue](https://imslp.org/wiki/Toccata_in_E_minor%2C_BWV_914_%28Bach%2C_Johann_Sebastian%29) as #03204. Ernst Naumann edited Band 36, Breitkopf und Härtel, Leipzig, 1890. Printed pages 50–53 (PDF leaves 4–7) contribute 9, 21, 21 and 21 bars respectively. Bar 1 starts at the Allegro. No MIDI, recording or modern edition entered the transcription. [CREDITS](../../CREDITS) records the source and PDF SHA-256 `a4798fb5a05154241365c1dfec4d2b95a6fd4cb5736c599135326b2acc309560`.

I first entered pitches, lengths and parts by hand. For an independent second reading I went back through the pages in reverse order at a different scale and wrote out the pitch sequences afresh, without referring to the table. I compared attacks by voice, then checked disagreements against enlarged staves. Both readings were mine. The second list omits durations, so I checked ties, rests and beaming separately. I also compared selected notehead heights against staff positions. This caught shared mistakes, particularly the upper answer and low Bs. Staff height alone cannot resolve accidentals or voice ownership.

The final table differs from the rough entry in 52 of the three main voice lines across 41 bars, counting pitch, register, spelling, rhythm and redistribution. A single line can contain several changes. The [rough table](../../build/m62/proof/first.inc), [second reading](../../build/m62/proof/second) and [correction list](../../build/m62/proof/corrections) are local working files. Highlights and passages to scrutinize follow.

| Bars | Reading adopted |
| --- | --- |
| 1, 5, 10 | G–A–F♯–G in the opening, B4–B5–F♯5–B5 on beat three of the answer, and C4 at the end of the first bass bar. |
| 13–19 | Restored low B2s and the bass register around the two false starts. Bar 17 begins with B2 in place of a rest. The apparent shared D5 on beat three sounds once on T1. |
| 24, 26, 30–36 | Corrected the bass F♯–A–G–F♯, the delayed middle entry, the C♯–D–B–C♯ before the page turn and registers across clef changes. Recheck the interleaved eighths in 34–35. |
| 38–41, 45–48 | F naturals and return to F♯, low A♯ leading to B, natural Gs in 46. Follow the ties in T2 under the runs in 45–48. |
| 51–55, 58, 62, 66 | F naturals in 51, ledger lines and accidentals in 53–54, T2 taking over above T3’s E2 in 55, low B2 returns and the upper C5 figures in 62. |
| 68–72 | Rechecked the thirty-seconds and the close E4/F♯4 sonority. Kept the descending run on T1 into the lower staff, then let T3 build the final E major chord from below. Check the distribution of the rolled chord and the high E in 72. |

## Performance and files

I chose 120 quarter notes per minute to keep eight sixteenths per second clear, with a fixed pulse across the changes of registration. Each tick spans exactly 1,000 samples. The built-in Werckmeister III at A415, reference C, leaves E–B pure and narrows B–F♯ by a quarter Pythagorean comma. This gives the E minor subject and B minor answer distinct colours. Registration, tuning, tempo, voice allocation and ornament realizations are editorial. The ornaments in bars 14, 15 and 41 use measured thirty-seconds.

* `tools/bwv914.inc` contains the bar table. `tools/fugue.c` expands it into a timed note ledger and writes the song. A dot rests, a dash extends the last gate, parentheses split a sixteenth in two, and # and = override the key signature for one note. Extra lanes handle chord tones and off-grid attacks within their parent voice.
* `app/songs/bach-fugue.tfly` has 216 one-bar phrases, 24 chains, eight rows and eight scenes that stop after H. The single 8′ exposes the entries in A and C and the two lines in F. B, D and E use two 8′ choirs. G and H add a 4′ to the 8′. Track levels are 60 with reverb sends of 17.
* `src/ui/ui.h` adds file ID 31 and maps it after WINTER. `src/ui/editor.c` resolves the path and `src/ui/draw.c` displays the name and accommodates its width. Existing file IDs remain stable. The new-file sentinel moves by one. No new screen, input, preferences, DSP or render-path allocation.
* `build.sh` and `tools/package.py` include the song in builds and release archives. `Makefile` adds generation, tests, listening exports, UI fixtures, cleanup and the AArch64 bench.
* `tests/fugue.c` checks playback and benchmarks the shipped file. `tools/fugue_listen.sh` compares two exports and meters the master. `tests/ui.c` exercises menu order, loading, playback and captions. `tests/screens.py` includes the new captures. Existing goldens are unchanged.
* `README.md` and `docs/MANUAL.md` cover loading, muting and listening. `docs/TUTORIAL.md` updates the navigation counts. This branch has 16 built-ins. Reconcile the count, menu order, package lists, tests and documentation when merging other song branches.

## Format and audio checks

The 83,147-byte song uses the existing TUMBLEFLY 7 format. Phrase IDs 0–215 require the expanded M57 reader. Older 128-phrase builds cannot reproduce this arrangement. I did not run an older release. The shipped file SHA-256 is `4f2f99aeff543ad1535a32906f277ce4fae3c1ee275d78578ae826c0fd768739`.

`make fugue-test` compared regeneration including the SPDX header and compared a load/save cycle against the generated body byte for byte. The playback test matched the sample, track, lane, pitch, gate, instrument, registration and attack count for 1,808 attacks (727 upper, 484 middle, 597 bass). It independently checks the initial seven notes, positions and lengths of all nine entries. The full ledger shares the generator’s score reader, so that comparison checks encoding and playback. It cannot establish the accuracy of every printed note. Through the export tail there were zero steals and no observed gain reduction with the limiter enabled.

`./build.sh desktop` followed by `make fugue-listen` produced two byte-identical takes of each stereo WAV at 48 kHz and 24 bits. All four contain 7,104,000 frames, 2:24 of music plus four seconds of tail. FFmpeg’s EBU R128 meter gave the following results. [WAV checksums](../../build/m62/takes.sha256) · [Master meter](../../build/m62/meter.log)

| Export | Integrated LUFS | LRA in LU | True peak in dBTP |
| --- | ---: | ---: | ---: |
| [Master](../../build/m62/bach-fugue.wav) | −16.0 | 2.9 | −3.3 |
| [Upper](../../build/m62/bach-fugue-T1.wav) | −19.3 | 6.1 | −9.5 |
| [Middle](../../build/m62/bach-fugue-T2.wav) | −19.2 | 8.3 | −7.5 |
| [Bass](../../build/m62/bach-fugue-T3.wav) | −20.3 | 7.2 | −6.0 |

I compared 24-bit masters and stems from 09f1620 and this change for all 15 earlier built-ins, both fixtures and constructed BRICKSYNTH versions 1, 2 and 3. All 112 WAV hashes matched. Both [before](../../build/m62-logs/old.sha) and [after](../../build/m62-logs/new.sha) manifests hash to `87240a8157fc95f401d06aff0d01ad59227800b2b2be24edb2d7aa463d16c31c`. The PCM goldens remain `c29d9a0b`, `d8ff59a9` for the v3 demo and `63078316` for startup.

## Desktop budget

I reran `tests/budget.c` on an Intel Core Ultra 9 285HX with GCC, `-O3 -fno-math-errno -ffp-contract=off` and affinity to CPUs 2 and 3. [09f1620](../../build/m62-logs/base-fixed) and [current](../../build/m62-logs/final-fixed) executables were byte-identical (SHA-256 `be317043010af0b4aba7928e553ae4a357c7dca769c6072624788349cf5aebdb`). The initial unpinned runs varied considerably, including 120.59 vs 174.96 µs on the first VIEW-off pass. Even pinned, the later run took about 10% longer on several workloads. With identical binaries, the timing spread reflects run conditions. The bench excludes menu drawing.

| Workload | Before | After |
| --- | ---: | ---: |
| Owner 4 tools, 20 s | 109.65× | 111.85× |
| Startup demo, 20 s | 117.63× | 107.99× |
| 8 tracks + REC + monitor, VIEW off, two means in µs | 124.72 / 124.30 | 137.56 / 137.34 |
| Same with VIEW on | 125.11 / 124.28 | 137.64 / 137.47 |
| Maximum across those four runs | 0.833 ms | 0.259 ms |
| Worst 8 tracks + REC + monitor | 42.19× | 37.80× |
| Full FX, Motion, Granular 32 voices + worst + REC | 24.44× | 22.09× |
| RimeFade VIEW on, mean / p95 / max in µs | 56.38 / 85.17 / 276.69 | 62.52 / 93.51 / 286.14 |

The four REC passes and RimeFade had zero late blocks or drops on both sides.

## Song budget and Brick handoff

[Desktop song probe](../../build/m62-logs/bench.log), 27,000 blocks of 256 frames at 48 kHz, zero late blocks. All timing columns are in µs. The peak is the largest number of active lanes sampled at a block end, including releases.

| Scene | Bars | Register | Blocks | Peak | Desktop mean / p95 / max | Projected A53 mean / p95 |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| A | 1–14 | 8′ | 5250 | 4 | 13.4 / 17.5 / 22.8 | 582.0 / 660 |
| B | 15–25 | 8′+8′ | 4125 | 4 | 18.0 / 22.0 / 32.2 | 676.9 / 750 |
| C | 26–30 | 8′ | 1875 | 3 | 13.2 / 15.1 / 25.6 | 577.2 / 590 |
| D | 31–40 | 8′+8′ | 3750 | 3 | 16.8 / 21.8 / 27.9 | 653.3 / 750 |
| E | 41–48 | 8′+8′ | 3000 | 4 | 19.8 / 22.6 / 27.6 | 717.6 / 750 |
| F | 49–54 | 8′ | 2250 | 3 | 13.8 / 15.6 / 26.1 | 586.6 / 590 |
| G | 55–62 | 8′+4′ | 3000 | 3 | 16.8 / 18.1 / 30.1 | 646.8 / 650 |
| H | 63–72 | 8′+4′ | 3750 | 8 | 20.2 / 30.4 / 52.4 | 724.1 / 950 |

The model starts with the [Winter](TF-M56d-REPORT.md) 450 µs block allowance. I budgeted 70 µs per active single choir lane and 100 µs per double or octave lane, using the roughly 35 to 25 ratio in the [M54 desktop measurements](TF-M54-REPORT.md) to scale the second allowance. These are estimates. The largest projected mean is 13.6% of one core and the busiest sampled block costs 1,250 µs under this model. It cannot predict scheduling spikes, graphics load, driver overhead or thermal effects.

`make brick-bench-pack` built [the archive](../../build/brick-bench.tar.gz). I checked the packed song and probe against their originals. From the extracted `brick-bench/` directory, `./fugue-budget-aarch64` prints measured mean, p95, maximum and late counts beside the projections. The loaded song and all 1,808 attacks are exercised by the probe.

## Builds, screens and remaining checks

* [Normal tests](../../build/m62-logs/final-test.log), [UI tests](../../build/m62-logs/final-ui.log), [README check](../../build/m62-logs/readme.log) and [double render](../../build/m62-logs/final-listen.log) passed. The README checker covered 325 local links and 18 song files. I used a local GCC wrapper to reuse engine objects built separately for the normal and sanitizer flags, with a separate tutorial object. I also ran the final fugue target directly with GCC and [under ASan/UBSan](../../build/m62-logs/subject-san.log) after adding the independent subject checks.
* The full sanitizer suite passed in two parts. The [`make sanitize` run](../../build/m62-logs/sanitize.log) in an isolated copy passed through the record test, then received SIGTERM inside the budget benchmark. I [reran the budget from the beginning and completed the remaining recipes](../../build/m62-logs/san-finish.log) with the same ASan/UBSan flags and engine objects, using lines 58–65 from the Makefile. All four completed with exit code zero. No sanitizer diagnostic occurred. I did not get an uninterrupted exit from the full target.
* [Brick](../../build/m62-logs/brick.log) and [desktop](../../build/m62-logs/desktop.log) builds via `./build.sh` and `./build.sh desktop` finished without warnings. The AArch64 application requires at most GLIBC_2.29 and links only SDL2, libm and libc. The probe needs libm and libc, also through GLIBC_2.29. `python3 tools/package.py` and `python3 tests/packages.py` passed [all three archive and upgrade checks](../../build/m62-logs/packages.log).
* I reviewed a downmixed 16 kHz preview of the master. Stereo placement and small-speaker balance still need an on-device listen. PLAY shows PLUCK for T1 and T3 because panning changes the exact preset match. All three use the harpsichord variant of that engine.

| PNG size | Load Song | PLAY | VIEW |
| --- | --- | --- | --- |
| 1024×768 | [Load](../../build/fugue-load.png) | [Play](../../build/fugue-play.png) | [Caption](../../build/fugue-view.png) |
| 640×480 | [Load](../../build/small-fugue-load.png) | [Play](../../build/small-fugue-play.png) | [Caption](../../build/small-fugue-view.png) |
| 720×720 | [Load](../../build/square-fugue-load.png) | [Play](../../build/square-fugue-play.png) | [Caption](../../build/square-fugue-view.png) |

No hardware or real sound device was used. On the Brick, check the 33% audio and 2.55 ms callback targets with REC, the UI load with captions and VIEW, and overruns around the eight-lane close. Listen for whether T2’s return in G is clear, whether the last low entry carries on the speakers, and whether the close seconds in bars 68–69 and the final rolled chord need adjustment.
