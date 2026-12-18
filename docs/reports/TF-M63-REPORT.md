<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M63 · Horn Rondo

[Song](../../app/songs/horn-rondo.tfly) · [Listening guide with times and bars](TF-M63-LISTEN.md) · [Stereo master](../../build/m63/horn-rondo.wav) · [Brick bench pack](../../build/brick-bench.tar.gz)

Mozart’s Horn Concerto No. 4 in E♭, K. 495, III. Rondo, Allegro vivace, runs **3:44.714** including release. The master measures **−16.0 LUFS integrated, 4.6 LU LRA and −2.5 dBTP**. Playback dispatched all 4,678 attacks with zero steals and zero limiter reduction. The highest projected scene mean on Cortex-A53 is 1.075 ms and the highest projected p95 is 1.296 ms. Hardware measurements remain open.

## Playing the song

In **Menu → Load Song**, press **Right** once from WINTER or **Left** seven times from DEMO. Press **A** twice and **Start**. Turn on **System → Captions** and tap **L** from PLAY. Each cue describes what to listen for on the first line and locates it on the second. Save edits to a numbered slot.

In ARRANGE, A, E, H and L carry the hunting call. Try I for the E♭ minor episode, J for the low calls, M for the repeated bows and N for the coda. All 14 scenes recall their sounds and use Cut. End is Stop. There are 18 cues, at most two per scene. B takes sequence rows 01 and 02 to fit 22 bars. The other scenes use one row each.

## Source and second reading

I hand-entered the third movement from the [1881 Breitkopf & Härtel score, IMSLP #01494](https://s9.imslp.org/files/imglnks/usimg/a/a5/IMSLP01494-Mozart_-_Horn_Concerto_No.4.pdf#page=13), from the second system of page 13 through page 20. [CREDITS](../../CREDITS) identifies the Alte Mozart-Ausgabe volume, editor, plate and SHA-256 of the complete PDF. This public-domain scan was the only musical source. No MIDI, recording or modern edition supplied notes.

[The table](../../tools/k495.txt) follows the print by page, bar and written part. The two pairs of winds have separate entries for each player. The clef offsets put uppercase C at C4 for the treble parts and C3 for viola and bass. Accidentals apply per note. All three horns in Es transpose down nine semitones on entry into the song. Bar 0 has five eighth rests and written G4, sounding B♭3 at 0:00.893. Bar 1 starts the first six E♭4 pulses. The final chord leaves four eighths of rest in bar 205.

For the second reading I returned to the embedded page images and read horizontal staff strips, enlarging disputed figures. A separate pass located staves and matched noteheads directly against scan pixels without consulting the first table. Its pitch candidates provided an independent check on line, space and octave. Open heads, ledger lines, shared stems and ink noise gave misses and false matches. I checked the music visually, including durations and accidentals, and made corrections by hand. I performed both readings. There was no second musician or independent end-to-end encoding of the rhythms.

The [first table](../../build/m63/first.txt) and [raw pitch candidates](../../build/m63/reading/sec) are local proof materials. The [local comparison](../../build/m63/corrections.tsv) records bar, part, first draft and final token after expanding repetitions. Of 1,854 part-bars, 242 tokens changed, including incomplete draft bars, propagated repeats and editorial ornament choices. The solo line accounts for 31 changes. These counts include multiple consequences of individual edits.

| Bars | Corrections and points for further review |
| --- | --- |
| 1–15 | Restored B♭–E♭ in viola 1, E♭–C in bass 3 and the high oboe C in 12. Check the lower stems below the oboe line. The small figures in 7 and 15 and their returns at 74/82 and 119/127 divide the third eighth into two sixteenths. |
| 22–65 | The solo ends 22 on written C5 and drops to B4 in 29. Restored A4–D5 in 45, the C4–E4–G4–C5–E5 ascents in 48 and 54 and the E5 ending in 65. Check the lower notes of the string chords in 46–48 and 52–54. |
| 91–96 | Separated the viola voices and rechecked chromatic notes against the alto clef. Shared stems here deserve another look. |
| 145–170 | Lengthened the E in 145. Read the low C repetitions in 149–152 with ties and short beams, including 32nds three ticks apart. Corrected written F♮ in 166. In 160 the small written E5 takes a sixteenth from the following D5. The fermata in 170 stays in time. |
| 180–205 | Checked the high register and interpreted the slashed violin stems in 183–188 as six strokes per dotted quarter. Replaced two erroneous direct refrain copies in 192 and 196 with the varied coda figure. |

A final inspection of the enlarged solo staff joined same-pitch ties in 18, 22, 32, 49, 55–57, 85, 98, 130 and 193. In 104–105 and 108–109 the arcs connect different pitches. The playback checks below verify the transcription as encoded. The remaining musical uncertainties are principally the small ornaments, beams, chord bottoms, accidentals and slur boundaries.

## Arrangement and sound

I chose **quarter = 168** in 6/8, giving two dotted beats at 112 per minute. This keeps the repeated call moving and leaves room to hear the little low notes. **Young 1799, A4 = 430 Hz**, with the engine’s default C reference, gives a pure E♭–B♭ fifth and slightly narrower fifths along C–G–D–A–E–B–F♯. These are editorial choices. No claim is made for the original performance pitch or temperament.

| Track | Sound, placement and articulation | Attacks |
| --- | --- | ---: |
| T1 | Natural Horn, centre. Open 00, covered 07, linked 09 | 655 |
| T2 | Oboe I and II, pan −14, tongued on lanes 1 and 2 | 159 + 158 |
| T3 | Ripieno Natural Horn I and II, pan +18 on two lanes | 181 + 176 |
| T4 | Violin Section I, pan −36 | 865 |
| T5 | Violin Section II, pan +30 | 871 |
| T6 | Viola, pan −9, extra lanes for chords | 715 |
| T7 | Cello and Violone 16′, pan +12. Slot 08 doubles each bass note an octave lower, 13 level points quieter | 449 + 449 |
| T8 | Spare, disabled | 0 |

The bowed patches have Rosin reduced by ten points. Offbeat eighths sound for seven of twelve ticks and stronger eighths for nine. Repeated violin sixteenths in M sound for five of six ticks. Dynamics, short upbeats, slurs and the balance between solo and tutti are editorial. On T1 a one-tick overlap into slot 09 connects 115 open-note changes inside beats. Repeated pitches rearticulate. A second lane places the intervening 32nds three ticks after the tracker step.

For a covered colour I used the existing Lip controls. Slot 07 changes Bell from 27 to 6 and Bloom from 89 to 100. Tongue and Settle stay at 42 and 72. I used written C2 as the fundamental for selecting open pitches. I also covered notes near the markedly displaced 11th and 13th partials. This is an audible approximation of hand stopping, with concert pitch retained throughout.

| Written solo | A4 | B4 | C♯5 | D♯5 | F5 | F♯5 | A♭5 | A5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Sounding | C4 | D4 | E4 | F♯4 | A♭4 | A4 | B4 | C5 |
| Slot 07 attacks | 10 | 31 | 9 | 10 | 30 | 14 | 1 | 2 |

## Files and compatibility

* `tools/k495.txt` and `tools/horn_rondo.c` supply the score and offline generator. It checks page boundaries, one complete 72-tick bar per part, tie continuity, scene bounds and lane collisions. It writes the song and a separate event ledger.
* `app/songs/horn-rondo.tfly` uses ordinary TUMBLEFLY 7 data, 230,234 bytes including the licence line, 1,120 phrases, 105 chains and 15 sequence rows. It requires M57 capacity. Version 0.10.0 rejects phrase IDs above 127. The engine, DSP, file format, presets, startup DEMO and old songs are unchanged. No sample pack is required.
* `src/ui/ui.h` adds file ID 31, preserving prior song IDs. The display order is WINTER, HORN RONDO, DIALOGUE. `src/ui/editor.c` resolves the load path. `src/ui/draw.c` and `src/ui/view_draw.h` handle the label in the existing screens. No controls or screens were added.
* `build.sh` and `tools/package.py` include the song. `Makefile` integrates regeneration, tests, listening renders, UI fixtures, cleanup and the AArch64 probe.
* `tests/horn_rondo.c` checks timing, playback and cost. `tests/ui.c` and `tests/screens.py` cover navigation, load, playback, captions and screenshots. `tools/horn_rondo_listen.sh` compares the two exports and meters each file.
* `README.md`, `docs/MANUAL.md` and `docs/TUTORIAL.md` update the catalogue, playing instructions and selection distances. `CREDITS` records provenance and licence. `docs/reports/TF-M63-LISTEN.md` maps all 14 scenes to WAV times and score bars.

## Playback and listening checks

* `make horn-rondo-listen` passed [regeneration and round-trip comparisons](../../build/rondo.log). Adding the SPDX line to the generated file reproduces the built-in byte for byte. Saving the loaded song reproduces the raw generator output.
* 4,123 note entries yield 4,678 attacks after realizing repeated bows and doubling the bass. The test independently converts scene ticks to sample times with carried fractions. At each onset it renders to the preceding sample, verifies the serial count, advances one sample and checks the whole group against [the ledger](../../build/horn-rondo.events). It checks pitch, gate, level, lane, patch, scene, the 115 links, the 107 covered attacks and octave doubling. It also tests every direct scene start and every subsequent queued entry through its first bar.
* Continuous playback takes 10,594,286 frames. The 48 kHz, 24-bit stereo WAV adds 192,000 release frames, for 10,786,286 total. Each of two desktop renders produced the same master and seven stems by `cmp`. [Hashes](../../build/m63/takes.sha256) · [FFmpeg EBU R128 and true peak](../../build/m63/horn-rondo.log). Master SHA-256 is `a855ab6b1fdc768c5071a978053874d945076c701cdd2e9c3cf976e5d3ff7bd3`.
* The solo stem measures −19.5 LUFS and the bass pair −22.7 LUFS. I listened to the whole master in nine-second segments downmixed to mono at 22.05 kHz and checked the opening solo stem separately. I could follow the call through the orchestral entries. The low horn blends into the bass around 2:40, and the repeated bows are clear just before the coda. Full stereo listening, the covered/open contrast on small speakers and the final bass balance still need review.
* For compatibility, a desktop binary built before the edits at `09f1620` and the new desktop binary exported whole songs with the same sample data and 24-bit settings. [All 112 WAV comparisons](../../build/compat.log) passed, covering 19 masters and 93 stems. These were the 15 pre-existing built-ins including DEMO, both repository fixtures including BRICKSYNTH 3, a synthetic BRICKSYNTH 1 example and the supplied `startup-2026-12-12.bsong`. The comparison resumed at WINTER after an interruption.

## Song callback budget

[Desktop run](../../build/m63/bench.log), 48 kHz and 256 frames per call. The probe ran 41,384 blocks with at most 14 active voices, 0 steals and 0 blocks beyond the 5.333 ms deadline. The maximum observed desktop time was 0.065 ms. A block crossing a boundary belongs to the scene where it began.

For each block the model counts occupied lanes including releases at the end of the block. It charges 450 µs fixed plus 65 µs per brass or reed lane following [M56b](TF-M56b-REPORT.md). The string costs use the median of three supplied Brick runs in `tumblefly-inputs/logs/brick-bench-bow.log`. Violin Section 184 under pressure at 32 voices measured 70.175 µs per voice, rounded to 71. Viola 185 static at 32 voices gave 45.783, rounded to 46. Cello 186 static at one voice gave 45.981 and Violone 187 playing 32nds at 32 voices gave 56.222. Both bass lanes use 57. Each scene’s p95 comes from sorting the block estimates.

| Scene | Peak voices | Desktop mean / p95 µs | Projected A53 mean / p95 ms |
| --- | ---: | ---: | ---: |
| A | 11 | 29.3 / 46.0 | 0.836 / 1.077 |
| B | 12 | 25.3 / 40.2 | 0.767 / 1.012 |
| C | 14 | 27.5 / 52.3 | 0.819 / 1.296 |
| D | 6 | 23.9 / 30.2 | 0.738 / 0.817 |
| E | 11 | 30.3 / 44.6 | 0.861 / 1.077 |
| F | 12 | 24.2 / 34.3 | 0.741 / 0.863 |
| G | 6 | 20.8 / 26.4 | 0.696 / 0.771 |
| H | 11 | 30.6 / 45.5 | 0.861 / 1.077 |
| I | 12 | 26.9 / 42.9 | 0.796 / 1.012 |
| J | 14 | 27.2 / 42.1 | 0.816 / 1.101 |
| K | 14 | 23.2 / 52.1 | 0.731 / 1.296 |
| L | 12 | 28.3 / 45.9 | 0.820 / 1.219 |
| M | 10 | 42.9 / 45.6 | 1.075 / 1.077 |
| N | 14 | 31.0 / 49.5 | 0.888 / 1.219 |

Every scene passes the 1.76 ms mean and 2.55 ms p95 projection limits. M has the highest sustained cost. C and K tie for the highest projected p95. This occupancy model cannot bound dispatch spikes, scheduling stalls or thermal throttling.

## Desktop budget before and after

I ran the full `tests/budget.c` at baseline and after integration. The [initial baseline](../../build/before.log) and [full test run](../../build/final.log) varied under concurrent work. For example the eight-track case went from 41.64× to 35.73×. A further [unpinned run](../../build/after.log) gave 30.81×. The executables compared byte-identical, SHA-256 `be317043010af0b4aba7928e553ae4a357c7dca769c6072624788349cf5aebdb`. I repeated both full runs consecutively with CPU affinity set to core 6. The numbers below are from that pair. Timing variation remains possible on the shared host.

| Workload | [Before](../../build/pinned-before.log) | [After](../../build/pinned-after.log) |
| --- | ---: | ---: |
| Owner 4 tools | 117.76× | 113.89× |
| Demo workload | 125.64× | 124.98× |
| Eight-track worst + REC + monitor | 44.43× | 44.19× |
| Full FX + Motion + Granular 32 voices + eight-track worst + REC + monitor | 25.72× | 26.13× |
| Eight-track REC + monitor, VIEW on, two means (µs) | 116.858 / 116.528 | 121.452 / 120.589 |
| Higher of those two maxima (ms) | 0.140 | 0.153 |
| RimeFade VIEW on, mean / p95 (µs) | 53.063 / 81.671 | 53.654 / 81.465 |
| Reported late callbacks / recording drops | 0 / 0 | 0 / 0 |

## Verification and build evidence

| Check | Result |
| --- | --- |
| [`make test`](../../build/latest-test.log) | Passed, including the new song, Vary checks, existing goldens and budget. |
| [`make sanitize`](../../build/sanitized2.log) | Passed the full ASan and UBSan suite. The final solo edits also passed the two song-dependent checks under both sanitizers. |
| [`make ui-test`](../../build/sizes.log) | Passed in the desktop container with dummy audio/video, fake devices and PTYs. File selection round-trips, the load path, opening caption and read-only fixture comparison passed. Existing goldens are unchanged. |
| `make readme-check` | Passed. Preset catalogue matched, 322 local links including 251 anchors and 18 song files checked. |
| [`./build.sh`](../../build/a53.log) and [`./build.sh desktop`](../../build/desktop.log) | Passed with zero compiler warnings. AArch64 application requires at most GLIBC_2.29 and uses SDL2, libc and libm. |
| [`make brick-bench-pack`](../../build/brick.log) | Passed. The tarball includes the matching song and `horn-rondo-budget-aarch64` built for Cortex-A53, GLIBC_2.29 maximum, libc and libm only. |
| [`python3 tools/package.py` and `python3 tests/packages.py`](../../build/packages.log) | Passed for all three ZIP trees, identical AArch64 payloads, virtual launcher and upgrade tests. |

For the full native test and sanitizer suites I used an ignored local GCC wrapper to reuse engine objects compiled once per flag set. It compiles the tutorial-specific engine with its test define. The full sanitizer run used an isolated copy inside `build/safe`. After the last solo tie and grace-note edits I repeated [the playback test and Vary checks for Horn Rondo](../../build/final-san-song.log) with the same ASan and UBSan flags in `build/latest`. I also reran the full native tests, UI suite, listening target, builds and packaging on the revised song. Earlier runs were interrupted and one retry encountered leftover temporary tutorial WAVs. The dedicated listening target and both application builds used the regular compilers.

### Screenshots

| Size | Load Song | PLAY | VIEW with captions |
| --- | --- | --- | --- |
| 1024 × 768 | [Load](../../build/rondo-load.png) | [Play](../../build/rondo-play.png) | [View](../../build/rondo-view.png) |
| 640 × 480 | [Load](../../build/small-rondo-load.png) | [Play](../../build/small-rondo-play.png) | [View](../../build/small-rondo-view.png) |
| 720 × 720 | [Load](../../build/square-rondo-load.png) | [Play](../../build/square-rondo-play.png) | [View](../../build/square-rondo-view.png) |

## Open device checks

No device or physical audio interface was used. For the orchestrator’s Brick session, run `./horn-rondo-budget-aarch64` from the extracted writable `brick-bench/` directory. Compare every scene’s actual mean and p95 with the table and inspect the separate 2.55 ms reference maximum and 5.333 ms deadline. Recheck C, K and M after warm-up. With VIEW and recording active, check for scheduling spikes, overruns, steals, REC drops and UI CPU share against 7–16%. Listen for the low horn repetitions, the distinction between 00 and 07, oboe audibility in the tutti and bass weight on the speaker and headphones.
