<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56d · WINTER

[Song](../../app/songs/winter.tfly) · [Listening guide and scene times](TF-M56d-LISTEN.md) · [48 kHz stereo master](../../build/m56d/winter.wav) · [Player guide](../MANUAL.md#winter)

WINTER plays all three movements of Vivaldi’s RV 297 in one pass. From **Menu → Load Song**, go right once from BRIGHT CALLS or left seven times from DEMO. Press **A** twice and **Start**. Turn captions on and tap **L** from PLAY to see the two-line cues in VIEW. Cue A, E or G for the movement starts. Save edits in a numbered slot.

## Score and proof

I read the five public-domain Le Cène parts by hand, stopping before Concerto V. The [source table](../plans/TF-M56-PLAN.md) and [CREDITS](../../CREDITS) identify the 1725 edition, printed pages and IMSLP 310709–310713. SHA-256 matched all five PDFs. I used the page images for the notes, with no modern score, digital encoding or recording as a note source.

[tools/rv297.txt](../../tools/rv297.txt) has 63 + 18 + 153 measures for each of the five parts, including counted rests. The page and first bar begin each group. Accidentals affect individual pitches. A tilde extends the last event, including across barlines. D, U and W carry additional solo stops. The lower voice in I.47–55 moves independently. III.85 has a four-note attack.

I finished a first table, then read through each staff again from fresh page renders without consulting that table during entry. I wrote a separate pitch, tie and rest sequence for comparison. This was my own second reading, with visual checks of rhythm and a full tick count per measure. It was not a second human edition or a second complete encoding of durations. The first pitch comparison flagged 23 measures across the separate voices. Revisiting the images, adjacent sequences, ties and rhythms changed **39 distinct staff-bars** from the first table. That count merges multiple stops on one staff and ignores whitespace. Some differences were in the second pass itself.

| Movement | Changed staff-bars | Locations |
| --- | ---: | --- |
| I | 13 | Solo 46–55 and 61, viola 43 and 56 |
| II | 6 | Solo 2, 3, 11, 16 and 18, violins II 8 |
| III | 20 | Solo 56, 58, even bars 62–72, 85–86, 121–123, 128 and 134, violins II 119, bass 48–49, 89 and 99 |

Local working evidence includes the [first table](../../build/m56d/proof/first.txt), [second reading](../../build/m56d/proof/second.txt), [initial differences](../../build/m56d/proof/differences.txt) and [corrections](../../build/m56d/proof/corrections.txt). The overlapping stems of I.47–55, high ledger lines of III.62–72 and cancellations in the bass descent at III.48–49 deserve particular scrutiny. I read the bass descent with the falling upper strings. The tests establish what plays from the table. They cannot certify every reading of the print.

## Arrangement

[tools/winter.c](../../tools/winter.c) validates page coverage, measure sums, ties, gate bounds, caption widths and collisions. It separates the written lines from trill realization, pressure, bow choices, register, dynamics and organ harmony. The file uses 1,188 ordinary phrase slots, 96 chains, 16 sequence rows, 15 scenes and 20 captions. There is no extra score pool. Each scene recalls sounds and uses Cut. O has End Stop. The [manual](../MANUAL.md#winter) maps all rows and instrument slots.

* I is at quarter 76. The first bows use short bridge strokes, then spiccato and offset legato pairs. C ends after bar 47, before the tied lower notes beginning in 48.
* II is at quarter 40 in E-flat. E spans bars 1–10 and F spans 11–18 to keep the viola ties intact. Separate pizzicato figures on T2 and T3 leave room for the central violin. The synced Bright modulation brings vibrato in with rising bow pressure. This is a periodic swell. It does not reset a delay on each note.
* III maps 3/8 to 3/4 at double the printed quarter tempo. A printed eighth occupies 24 ticks, a sixteenth 12, a thirty-second 6 and a triplet sixteenth 8. H crosses rows 07–08 to keep the C pedal intact. I ends at bar 60 after the violin ties, K at 88 after the G pedal. M slows from 156 to 92 for the 19-bar Lento. N returns to 156. I kept the cadences in time without extra ritardandi.
* T5 plays cello and adds violone an octave below in selected tuttis where the range permits. The violone rests in II. T6 shares the cello line on Gedackt 8′ and adds two-note right-hand harmonies selectively. At *tasto solo* only the bass remains on the organ. No Principal 4′. T7 and T8 remain available. Trills start on the beat with the upper neighbour. Bow links, articulation lengths and continuo voicings are editorial.

## Listening and level

Music occupies 23,939,360 frames. The 24-bit export includes 192,000 release frames for **24,131,360 frames or 8:22.737**. The three movement WAVs concatenate to the identical master PCM. [tools/winter_listen.sh](../../tools/winter_listen.sh) renders twice, compares the master and six stems, cuts the movements by sample number and meters them using FFmpeg EBU R128. Run `./build.sh desktop` followed by `make winter-listen`. The [hash list](../../build/m56d/takes.sha256) covers the twelve WAVs.

| Signal | Integrated LUFS | LRA LU | dBTP |
| --- | ---: | ---: | ---: |
| Full | −16.1 | 6.0 | −2.6 |
| I | −15.5 | 4.7 | −2.6 |
| II | −18.8 | 1.5 | −7.8 |
| III | −15.8 | 5.7 | −3.2 |
| Half-sum mono, dual-mono compensation | −16.2 | 6.0 | −2.7 |
| 150 Hz high-pass, float64 | −17.0 | 5.8 | −0.3 |
| A, either tuning | −17.1 | 5.1 | −5.2 |

The limiter is armed. Full playback showed zero reduction and zero steals. The initial high-pass monitor overshot during the storm. Reducing the repeated tutti accents from bar 140 kept the filtered check below full scale. The filter is only in the measurement path. The Largo is 3.3 LU quieter than I. [Stem readings](../../build/m56d/stems.log) put the solo at −21.4 LUFS in II and the two rain parts at −32.6 each.

I compared mono previews of [Vallotti](../../build/m56d/winter-A.wav) and [Werckmeister III](../../build/m56d/werckmeister-A.wav), especially 0:15–0:28 and 0:33–0:46. The change in the pulse chords was small. The rapid exposed passage sounded very similar. At A4 = 415, reference C, the engine’s F–C fifth is 698.04 cents in Vallotti and 701.96 in Werckmeister III. F–A-flat is 294.13 in both. I kept Vallotti throughout. Listening was by excerpt through downmixed previews. Full-length stereo and Brick listening remain open.

## Integration and verification

* [ui.h](../../src/ui/ui.h), [editor.c](../../src/ui/editor.c) and [draw.c](../../src/ui/draw.c) add the new built-in ID after the existing IDs and insert WINTER in display order before DIALOGUE. Startup remains DEMO. The existing picker and controls suffice. [README](../../README.md#winter), [tutorial](../TUTORIAL.md) and [manual](../MANUAL.md#winter) reflect the new navigation.
* [build.sh](../../build.sh) and [package.py](../../tools/package.py) include the score. [Makefile](../../Makefile) wires in regeneration, test, listening, UI fixture and Brick pack targets. [ui.c](../../tests/ui.c) tests file ID mapping, loading, playback and captions. [screens.py](../../tests/screens.py) exports the captures.
* The song is a 364,439-byte TUMBLEFLY 7 file using M57 capacity. No engine, record, version, DSP, allocation or threading change. **v0.10.0 rejects phrase or chain IDs ≥128.** The tagged reader returned exit 1 on line 335, `chain 8 0 128`. WINTER cannot fall back to partial playback on that reader.
* [tests/winter.c](../../tests/winter.c) checks generation against the shipped bytes and canonical save against the generated body. It computes sample boundaries with integer tempo carry, renders up to each onset and inspects the next sample. The serial delta must match the whole simultaneous group. It checks track, lane, pitch, level, gate, instrument, orchestral data and actual bow continuity. Direct starts cover A–O. Queued jumps from A cover both later movement starts. Full playback covers the transitions, final stop and release.
* The [ledger](../../build/m56d/winter.events) starts from 6,801 note entries after tie merging. Seven written notes become 110 trill dispatches. Playback matched 2,106 main solo notes, 45 extra stops, 1,455 first violins, 1,415 second violins, 887 viola, 886 cello, 110 trill notes, 886 organ bass, 242 violone and 210 right-hand notes. Total **8,242**, including 829 nonzero offsets and 770 successful bow links.
* A desktop build from archived `ecb2e3d` and the updated binary rendered all 14 prior built-ins, both fixtures and two constructed BRICKSYNTH 1 and 3 probes. [All 105 files](../../build/m56d/compat.log) matched byte for byte at 24 bits, including DEMO and stems. The legacy probes exercise the available formats. No external owner files were supplied for comparison.

### Test runs

| Check | Result |
| --- | --- |
| [make test](../../build/final.log) | Passed including regeneration, ledger, round trip, Vary, legacy tests and existing goldens |
| [make sanitize](../../build/checked.log) | Passed with AddressSanitizer and UndefinedBehaviorSanitizer |
| [make ui-test](../../build/ui-sizes.log) | Passed with dummy SDL drivers, existing screenshot checks and nine new captures |
| [make winter-listen](../../build/listen3.log) | Passed, both 24-bit masters and all six pairs of stems identical |
| make readme-check | Passed, 17 song and fixture links |
| [make brick-bench-pack](../../build/pack4.log) | Passed, archived WINTER compared equal to the shipped file |
| [Brick build](../../build/a53.log) · [desktop build](../../build/x64.log) · [package checks](../../build/package2.log) | Passed |

Normal and sanitized suites ran in separate local build directories to keep test outputs apart. I reused engine objects compiled once per flag set, rebuilding engine.c with the tutorial hook for tutorial tests. The UI suite used the desktop Docker image. Initial runs exposed stale load-list counts and a missing tutorial hook in my local build shortcut. I corrected both before repeating the suites. Interrupted runs were repeated through completion.

## CPU and build evidence

[Desktop baseline](../../build/before.log) and [repeat](../../build/after.log) use `tests/budget.c` at 256 frames, GCC -O3 -fno-math-errno -ffp-contract=off on an Intel Core Ultra 9 285HX. The two test executables compare byte for byte. Other tests were active during the first repeat. I ran the same binary [again](../../build/repeat.log) with less contention to check the slowdown. All three runs had zero late callbacks and zero recording drops.

| Desktop case | Before | After | Repeat |
| --- | ---: | ---: | ---: |
| Owner four tools, × real time | 116.76 | 101.51 | 110.87 |
| DEMO, × real time | 126.15 | 116.25 | 127.50 |
| Eight tracks + REC + monitor, × real time | 45.15 | 41.57 | 45.06 |
| Full FX + Motion + 32 granular voices with REC, × real time | 26.73 | 25.34 | 26.61 |
| Eight tracks + REC, VIEW on, two means in µs | 115.87 / 116.02 | 127.61 / 126.26 | 118.09 / 117.03 |
| Largest callback in those two runs, ms | 0.325 | 0.151 | 0.148 |
| RimeFade VIEW on, mean / p95 in µs | 52.01 / 79.00 | 53.87 / 81.21 | 51.86 / 78.45 |

### WINTER by scene

[The song probe](../../tests/winter.c) times the actual loaded song offline, 256 frames per call. [Desktop log](../../build/m56d/bench.log). The A53 projection adds 450 µs per block plus 73 µs per active solo lane, 70 per violin section lane, 46 per viola or bass lane and a 60 µs allowance per organ lane. It uses the supplied Brick bow anchors, charges the section rate for rain and counts release voices at block ends. It assigns a boundary block to the scene in which it began. The p95 is the percentile of those block cost estimates. Dispatch spikes, thermal changes, UI contention and driver scheduling require device measurements.

| Scene | Peak voices | Desktop mean / p95 µs | Projected A53 mean / p95 ms |
| --- | ---: | ---: | ---: |
| A | 8 | 22.1 / 35.3 | 0.720 / 0.935 |
| B | 9 | 22.7 / 38.3 | 0.734 / 0.981 |
| C | 13 | 25.9 / 38.1 | 0.794 / 0.967 |
| D | 12 | 27.6 / 39.9 | 0.831 / 0.981 |
| E | 9 | 32.5 / 35.6 | 0.912 / 0.935 |
| F | 9 | 31.7 / 35.7 | 0.899 / 0.935 |
| G | 5 | 17.2 / 18.6 | 0.627 / 0.629 |
| H | 6 | 25.8 / 29.3 | 0.799 / 0.815 |
| I | 8 | 22.4 / 31.3 | 0.744 / 0.935 |
| J | 6 | 23.5 / 26.5 | 0.769 / 0.815 |
| K | 8 | 21.7 / 28.1 | 0.716 / 0.815 |
| L | 6 | 17.0 / 29.6 | 0.622 / 0.815 |
| M | 6 | 16.2 / 22.7 | 0.629 / 0.709 |
| N | 9 | 24.2 / 36.7 | 0.752 / 0.935 |
| O | 9 | 34.0 / 40.5 | 0.912 / 0.981 |

Every projection is below 1.76 ms mean and 2.55 ms p95. C reaches 13 occupied voices. The desktop probe recorded zero late blocks in 93,514 calls. `make brick-bench-pack` includes the shipped song and `winter-budget-aarch64` in [brick-bench.tar.gz](../../build/brick-bench.tar.gz). Run `./winter-budget-aarch64` from the unpacked brick-bench directory. It prints mean, p95 and max, blocks over the 5.33 ms period, occupancy and projections for every scene. Check the maximum separately against the 2.55 ms callback target.

Both `./build.sh` and `./build.sh desktop` completed without warnings. The Brick executable and song probe require at most GLIBC_2.29. The application needs only libSDL2-2.0.so.0, libm.so.6 and libc.so.6. The probe needs libm and libc. Running `python3 tools/package.py` and `python3 tests/packages.py` verified all three release payloads, factory assets, fake launches and upgrades. The optional shellcheck command in the packages wrapper was unavailable.

### Screenshots

| Existing screen | 1024 × 768 | Small | Square |
| --- | --- | --- | --- |
| Load Song | [WINTER](../../build/winter-load.png) | [Small](../../build/small-winter-load.png) | [Square](../../build/square-winter-load.png) |
| PLAY | [Opening pulse](../../build/winter-play.png) | [Small](../../build/small-winter-play.png) | [Square](../../build/square-winter-play.png) |
| VIEW | [Opening caption](../../build/winter-view.png) | [Small](../../build/small-winter-view.png) | [Square](../../build/square-winter-view.png) |

### Device checks still open

No device access or real audio endpoints were used. On Brick, check the mean, p95 and maximum of the supplied probe, then play through all cuts with VIEW and REC, watching for late blocks and drops. In particular, listen for a second attack across the two rows of H, judge the rain and long closing trill of II at low volume, and check that the 16′ support in O leaves room for the repeated bows. The release decision and physical loudspeaker balance remain with the owner.
