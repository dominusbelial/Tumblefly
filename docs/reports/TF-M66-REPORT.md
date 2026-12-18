<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M66 · Courante on 11-string guitar

[Song](../../app/songs/courante.tfly) · [Master](../../build/m66/courante.wav) · [Listening guide and A/B](TF-M66-LISTEN.md) · [Player guide](../MANUAL.md#courante) · [Sources](../../CREDITS)

Bach’s **Courante from Cello Suite No. 2 in D minor, BWV 1008**, with both halves repeated, runs **1:50.667** including the export tail. T1 carries the cello part up one octave. T2 adds 24 bass plucks across the four passes. Mute T2 to hear the source line alone.

From **Menu → Load Song**, press **Right** once from WINTER, nine times from slot 16, or **Left** seven times from DEMO. Press **A** twice and **Start**. Enable captions and tap **L** from PLAY to see both lines. Save edits to a numbered slot. The guitar presets are under **SOUND → Pluck**. Simple mode has no new controls.

## Reading and decisions

I used the complete public-domain PDFs identified by URL, scan ID, page and SHA-256 in [CREDITS](../../CREDITS). The first reading was from Anna Magdalena Bach’s manuscript P 269, starting on the sixth staff of PDF p. 12 and ending on the second staff of p. 13. I made a separate bar-by-bar entry from Dörffel’s 1879 Bach-Gesellschaft print, p. 66, then compared the entries and revisited the images. I also consulted Johann Peter Kellner’s P 804 for variants. No modern score, arrangement, MIDI or recording supplied pitches.

This was a second reading by the same transcriber. The [manuscript draft](../../build/m66/proof/first) is rough, especially the octave shorthand and staff positions on the sloping page. Both pickups agreed. **All 32 bar strings differed** before reconciliation, counting even chord order and signs. That count includes transcription errors and differences in notation. The [independent print draft](../../build/m66/proof/second) also needed corrections. The [comparison](../../build/m66/proof/comparison.txt) puts the two drafts alongside the final T1 attacks at cello pitch in MIDI numbers. Use [the checked table](../../tools/courante.c) for regeneration.

* In 1 the second beat runs D–F–G–A. In 7 the returning bass is B♭2 with a dip to A2. In 8 the low ledger note is E2. In 9 the upper line reaches D4 over the F. The opening of 16’s second beat is A2, followed by C sharp, E and G sharp. These fix staff or register errors in the drafts.
* At 2, 6, 18 and 22 I interpret the short curves as common-tone ties on C♯, C, D and D respectively. Other chord tones release separately. The closely spaced ledger lines in 18 are especially hard to read. I used the print’s closing F–D–A–C, including the C natural.
* The two small boxes at the Cs in 16 are similar to the mark before G sharp. P 804 also repeats the sharp, so I retained it through the arpeggio. At 19 I initially took the first B as flat. Magnification separates a key flat from a second sign with a descending stroke. I read both Bs as natural with Dörffel and moved the editorial B♭ bass to 30. At 21 P 269 has a single A on the top line. I restored it after checking the enlarged image against the print’s F with a small A. These two bars deserve another reader’s attention.
* P 269 groups the rising notes in 4 under a long curve. Kellner breaks the system after the fourth note without a continuous slur. In 29–31 P 269 and P 804 differ in where the arcs end relative to the returning D. The print clarifies the high turns and leading C sharps. The repeated G in 25 sits above the moving notes. The sixth attack of 27 is the high G4. I used the curves as phrasing cues, with lighter inner attacks in 13–15 and separate plucks for moving notes. I adapted the bow marks for plucked strings.

## Arrangement and sound

Each of scenes A–D has 192 sixteenths at quarter = 108. A/B play 1–16 and C/D play 17–32. A sixteenth pickup, 15 full 3/4 bars and an eleven-sixteenth ending make exactly 16 tracker bars per pass. The first downbeat is step 1, counting from zero. This preserves the short final bars without padding or duplicating a pickup. The repeats ease back five Level units in their first eight bars. The tempo leaves about 139 ms per moving note, enough for the bass answers to register.

I recommend **A440 equal temperament** for this modern fretted instrument. The same fret spacing works on all the courses, open strings line up with fretted unisons, and the bow comparison keeps the same reference. T1 spans C3–G5, up twelve semitones, with the highest note at fret 12 on G4. The upper six open strings are G2 C3 F3 A3 D4 G4. T1 reserves lanes 4–6 for A3, D4 and G4 in the running line, with a 13-tick gate against a six-tick sixteenth. A rotating three-lane group handles stopped notes and the written chords.

T2 uses a separate table of open B♭1, C2, D2, E2 and F2, with gates of 18–55 ticks. The low Ds at the end sound together in octaves. These basses and the fretboard layout are editorial choices. This is not a physical string allocator or a verified fingering chart.

Both patches use the existing Courses model with Course 0, Pick 53, Palm 10, a 4 ms onset, the model’s board smoothing and a slightly resonant 4.2 kHz low-pass. The alto uses Split 43, Ring 89 and 405 ms release. Classical Guitar uses 40, 78 and 280 ms. **With Course at zero, Split cannot change decay or add a second string.** Long low notes come from the existing low-register response, Ring, release and gates. Split sets where pairing would start if the player raised Course. There is no new DSP, audio-thread work, allocation or locking.

### Levels and listening

| Signal | Integrated LUFS | LRA LU | dBTP |
| --- | ---: | ---: | ---: |
| Master | −15.9 | 2.1 | −5.9 |
| Compensated half-sum mono | −16.0 | 2.1 | −5.9 |
| 150 Hz high-pass | −16.2 | 2.2 | −6.6 |
| T1 | −16.0 | 2.1 | −7.1 |
| T2 | −28.6 | 9.1 | −16.0 |
| Guitar A, T1 only | −16.0 | 1.8 | −7.4 |
| Cello A, original register | −16.1 | 1.7 | −5.2 |

[FFmpeg EBU R128 log](../../build/m66/listen-final.log) · [WAV hashes](../../build/m66/takes.sha256). The master has 5,120,000 music frames and 192,000 release frames. The two 1,472,000-frame comparisons use factory sounds at track volumes 86 and 94. I checked mono previews of the opening six seconds of each, the first repeat boundary, the B naturals in 19 and the ending from 1:39. The pluck leaves clearer gaps than the sustained bow. The last pair of low Ds stands out in mono. Full stereo and speaker listening remain open.

| Factory ID and name | MIDI sweep | Minimum fundamental energy fraction | Largest adjacent RMS change | M48a LUFS momentary / HP150 |
| --- | --- | ---: | ---: | ---: |
| 218 · 11-String Guitar | 34–91 | 0.9366 | 0.27 dB | −18.01 / −19.21 |
| 219 · Classical Guitar | 40–84 | 0.9340 | 0.26 dB | −17.93 / −19.13 |

[Dry sweeps](../../build/m66/struck.log) cover every semitone at Levels 40, 70 and 100. The [factory check](../../build/m66/factory.tsv) also measured the alto at C2, −16.36 LUFS and −23.75 after HP150, close to the −24 floor. Check that note on the Brick speaker. The optional sound pack was absent.

## Changes by file

| Files | Work |
| --- | --- |
| `tools/courante.c`, `app/songs/courante.tfly` | Score, tie and stop readings, independent bass layer, voicing, dynamics, 12 captions, comparisons and event export. |
| `src/engine/presets.h`, `presets.c` | Append the two factory patches before the optional sample bank. |
| `src/ui/ui.h`, `editor.c`, `draw.c` | Preserve earlier file IDs, add ID 31 after WINTER in display order, adjust scrollbar, picker width and playing hint. |
| `tests/courante.c`, `tests/struck.c`, `tools/levels.c` | Playback ledger, deterministic audio, cost probe, dry register and split tests, low note checks. |
| `tests/ui.c`, `tests/screens.py` | Navigation, loading, preset names, playback, captions and 12 captures. The M56c picker snapshot alone uses the old list length via a test wrapper. The current picker has its own capture and full walk. |
| `Makefile`, `tools/courante_listen.sh`, `build.sh`, `tools/package.py` | Regeneration, comparisons, metering, bench pack, UI fixtures, build and release assets. |
| `README.md`, `docs/MANUAL.md`, `docs/TUTORIAL.md`, `CREDITS`, both M66 reports | Generated 220-preset catalogue, song table, navigation, performance, proof and listening notes. |

The requested TF-M60 report was absent from this worktree and its available history. I used the M60 brief, M56c report and Courses implementation. No sibling worktree was used.

## Compatibility and checks

The 39,826-byte TUMBLEFLY 7 song uses 96 phrases, eight chains, four rows, four Cut scenes with sound recall and End Stop. No format change. Builds without the two factory names but with Courses support can read the saved patch values. Optional sample lookup remains slot-based. Startup is unchanged.

* [make test](../../build/m66/test-final.log) passed. Regeneration matches the shipped file including its SPDX line, and save/load matches the generated body. The [ledger](../../build/courante.events) checks 740 T1 and 24 T2 attacks. The test renders to the exact sample of each sixteenth, checks serial changes, voice, lane, patch, pitch, gate and level, verifies repeat pitches and gates, direct starts, final stop and tail. Rendering 256 frames versus 19 + 237 matched master samples and block-end stems. Peak six voices, zero steals, limiter armed with zero reduction.
* All `make sanitize` checks passed across two runs with ASan and UBSan in a separate build copy. The [first run](../../build/m66/sanitize-final.log) completed all prerequisites and reached the source tests before termination (exit 143). After the pitch corrections I [resumed](../../build/m66/sanitize-resume.log) with the unaffected prerequisites marked complete, rerunning Courante, Vary and the full main test recipe through auto-sampling. Neither run reported a sanitizer finding. The normal and sanitized suites used a [local GCC driver](../../build/m66/cc) to reuse engine objects by compiler flags. The release builds used the stock build scripts.
* `make courante-listen` reproduced the 24-bit master and both complete stems twice byte for byte. The final desktop render of 15 prior songs, two fixtures and constructed nonempty BRICKSYNTH v1, v2 and v4 probes matched the 09f1620 build on **112 WAVs**. The Prism Drift fixture covers v3. [Baseline](../../build/m66/baseline.sha) and [final](../../build/m66/final.sha) manifests hash to `ee6872e667556a8c13fd036f4d7d00b81d0bbd82b9d16d74463efea0b9c6b49a`. An early comparison lacked samples next to the copied baseline binary. I restored the same factory samples and reran every input. Goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`.
* [make ui-test](../../build/m66/ui4.log) passed via the desktop container with dummy SDL, fakes and PTYs. 5,382 label layers, zero collisions or overflows, prior goldens unchanged. `make readme-update` and `make readme-check` passed with 18 song and fixture links.
* [Brick](../../build/m66/brick-final.log) and [desktop](../../build/m66/desktop-final.log) builds completed without warnings. [ELF inspection](../../build/m66/elf.log) found GLIBC_2.29 maximum on the AArch64 app and probe. The app needs SDL2, libm and libc. The probe needs libm and libc. [All three ZIP payloads](../../build/m66/zip.log) passed the Python package checks.

## Desktop timing and Brick projection

I built `tests/budget.c` directly from 09f1620 and from this tree with GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, on an Intel Core Ultra 9 285HX. Both pairs ran consecutively on CPU 6 with simulated recording. Pair 1 ran the baseline first. Pair 2 reversed the order. Other host activity and CPU frequency were uncontrolled.

| Workload | [Before 1](../../build/m66/pinned-base.log) | [After 1](../../build/m66/pinned-after.log) | [Before 2](../../build/m66/reverse-base.log) | [After 2](../../build/m66/reverse-after.log) |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools, × real time | 104.94 | 102.54 | 117.93 | 104.94 |
| Demo benchmark, × real time | 115.57 | 108.02 | 125.40 | 123.85 |
| Eight-track worst + REC + monitor, × real time | 40.44 | 37.14 | 44.47 | 44.08 |
| Full FX + Motion + 32 granular voices + REC, × real time | 24.52 | 22.71 | 25.46 | 25.86 |
| First REC VIEW off / on, mean µs | 129.06 / 128.82 | 137.32 / 137.43 | 116.99 / 117.20 | 118.56 / 118.61 |
| Largest of four REC VIEW maxima, ms | 0.152 | 0.163 | 0.151 | 0.152 |
| RimeFade VIEW on, mean / p95 µs | 60.53 / 91.64 | 59.23 / 89.54 | 53.01 / 80.60 | 53.19 / 80.42 |

The eight-track throughput loss was 8.2% in the first pair and 0.9% in the second. The owner case remained slower in both. No late callbacks or recording drops in either pair. I found no change to the render loop beyond a relocated call to `group_start` in the disassembly. The spread between runs limits conclusions about small regressions. Device timing remains necessary.

The [song benchmark](../../build/m66/bench.log) plays the loaded arrangement in 20,000 blocks of 256 frames at 48 kHz. Each scene spans exactly 5,000 blocks. The projection uses the [M56c](TF-M56c-REPORT.md) allowance of 450 µs per callback plus 60 µs per active Courses lane at the end of the block, including releases. M56c’s desktop Theorbo restart cost of 3.461 µs scaled by the Solo Violin restart ratio 56.457 / 3.895 gives about 50.2 µs per voice. I kept the larger allowance. The p95 is the percentile of the estimates.

| Scene | Peak voices | Desktop mean / p95 / max µs | Projected A53 mean / p95 ms |
| --- | ---: | ---: | ---: |
| A | 6 | 14.3 / 17.7 / 140.2 | 0.664 / 0.750 |
| B | 6 | 14.4 / 17.7 / 27.8 | 0.664 / 0.750 |
| C | 6 | 14.2 / 17.7 / 20.6 | 0.661 / 0.750 |
| D | 6 | 14.3 / 17.7 / 21.8 | 0.661 / 0.750 |

Zero late blocks. The highest modeled cost is 0.810 ms. Dispatch, driver scheduling, thermal changes and UI contention can affect real maxima. [make brick-bench-pack](../../build/m66/pack2.log) includes the [archive](../../build/brick-bench.tar.gz) with the verified song and `courante-budget-aarch64`.

## Screenshots

These are captures of existing screens from `make ui-test`. The Pluck picker makes room for the full guitar names when their rows are visible.

| Screen | 1024 × 768 | 640 × 480 | 720 × 720 |
| --- | --- | --- | --- |
| Load Song | [Normal](../../build/courante-load.png) | [Small](../../build/small-courante-load.png) | [Square](../../build/square-courante-load.png) |
| PLAY | [Normal](../../build/courante-play.png) | [Small](../../build/small-courante-play.png) | [Square](../../build/square-courante-play.png) |
| VIEW | [Normal](../../build/courante-view.png) | [Small](../../build/small-courante-view.png) | [Square](../../build/square-courante-view.png) |
| Pluck | [Normal](../../build/courante-guitars.png) | [Small](../../build/small-courante-guitars.png) | [Square](../../build/square-courante-guitars.png) |

## Device checks still open

No device, live audio endpoint or physical controls were used. From the unpacked `brick-bench/` directory, run `./courante-budget-aarch64`. Check mean against 1.76 ms and p95 and maximum separately against 2.55 ms. Then try both repeat boundaries with VIEW and REC, measuring UI load against 7–16%, callback overruns beyond 5.33 ms, steals and drops. On headphones and the speaker, does the low B♭ in bar 30 carry without obscuring the high turns? Does the final low D speak clearly with T2 enabled?
