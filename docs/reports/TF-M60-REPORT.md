<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M60 · Kellner Fantasia

[Song](../../app/songs/kellner.tfly) · [Listening guide](TF-M60-LISTEN.md) · [Stereo master](../../build/m60/kellner.wav) · [Player guide](../MANUAL.md#kellner-fantasia)

David Kellner’s complete **II. Phantasia in D major** runs **2:42.619** including the release. The master measures **−16.2 LUFS, 5.7 LU LRA and −2.3 dBTP**. Six voices at peak, zero steals, zero limiter reduction. This work is on `tf-m60` from `09f1620`. The parallel M59 worktree and the device were left alone.

## How to play it

Choose **Menu → Load Song → KELLNER FANTASIA**, one step right of WINTER, nine right from slot 16 or seven left from DEMO. Press **A** twice and **Start**. Turn on Captions and tap **L** from PLAY for the second line in VIEW. The shorter FILE and VIEW labels say KELLNER. The song stops after E. Save edits in a numbered slot. No optional pack or new controls.

## Reading the print

The sole note source was the [1747 Brandt print, Hamburg](https://imslp.org/wiki/Auserlesene_Lauten-St%C3%BCcke_%28Kellner%2C_David%29), complete tablature scan **IMSLP 375016**. The title is on PDF leaf 1. Printed pp. 4–7 are leaves 5–8. The [credits](../../CREDITS) include the PDF URL and full SHA-256. I read the page images by hand, without a MIDI file, recording or modern transcription.

[The bar table](../../tools/kellner.inc) counts 11 + 13 + 15 + 11 bars. Each pair names a course and fret. The top line is 1, the bottom 6, and below the staff 7, 8, 9 and X have zero through three slashes. The letters a through g add zero through six semitones. I read the r-shaped sign as c. Joined pairs are one vertical attack. A number following a slash sets the spacing until the next flag within that bar. A dash reserves time. These are distances to the next column, independent of the gate on each string.

| Courses | Open notes, high to low | Sounding MIDI keys at fret a | Track |
| --- | --- | --- | --- |
| 1–6 | F4 D4 A3 F3 D3 A2 | 65 62 57 53 50 45 | T1 lanes 1–6 |
| 7–10 | G2 F♯2 E2 D2 | 43 42 40 38 | T2 lanes 1–4 |

I used the D minor lute accord with the eighth course raised for D major. For example, 8c and 7c give G♯2 and A2 in the rising bass. A 13-course instrument could continue C♯2 B1 A1. No notes from 11–13 were needed. This is a tuning inference. The four pages give the key and stops. The [Lute Society’s guide to Baroque tablature](https://www.lutesociety.org/pages/beginners-lesson-60) describes the D minor instruments and bass convention. Equal temperament at A4 = 415 Hz keeps the same semitone distance across each tied fret, including the D4 unison between open 2 and fret f on 3. Pitch standard and temperament are editorial.

### Independent check

After entering the [first reading](../../build/m60/proof/first.txt), I rendered the four leaves again at a different size and read them in reverse page order without referring to the first table during entry. I entered [sounding note numbers, chords, rests and flag durations](../../build/m60/proof/second.txt). This was a second pass by the same reader. It independently checks the attacks and spacing within the assumed tuning. It cannot rule out a shared misreading or certify every fret.

The [initial comparison](../../build/m60/proof/diff.log) disagreed in bars 9, 32 and 38. Both passes counted only 90 ticks in bar 8. Checking the enlargements led to [five changes](../../build/m60/proof/corrections.txt) from the first table.

| Bar | Resolution and uncertainty |
| --- | --- |
| 8 | Both readings left a sixteenth missing. I give the four-note chord a dotted eighth before the five descending sixteenths. The dark mark below the run is unclear. I have not inferred another attack. |
| 9 | Read the first eight positions as sixteenths. Eighths made a 144-tick bar. The dotted chord and five short notes after the system break complete 96 ticks. |
| 11 | On enlargement the third line of the dense chord looks like a, matching the open A3, in place of my initial d. G3 on course 4 resolves to F♯3. |
| 32 | Read the sign beside the barline as c on course 3, B3. The first pass had b, A♯3. Compare the return to B in the following runs. |
| 38 | Give G4 over E2 an eighth and a sixteenth rest where bar 36 has a dotted eighth. The following attack stays in place. |

Other places worth checking against the print are the heavily inked opening of 6, the stacked frets and slashes in 19, the low loop under the first note of 25, and the long f signs and final bass slashes in 44–50. I kept the written descent to low D. A [separate comparison](../../build/m60/proof/check.py) applied the two remaining corrections in 8 and 11 to the second reading, allowed for performance offsets and graces, and [matched](../../build/m60/proof/check.log) all 707 ledger pitches and times, including duplicate pitches.

## Performance and files

* [tools/kellner.c](../../tools/kellner.c) turns the course table into ordinary tracker steps. The Allegro uses quarter 96. The 3/2 measures use half 82, one half per tracker beat in 3/4. Adagio uses quarter 52. Arioso uses quarter 58 with two tracker bars at 116 for each measure, giving each thirty-second its own step on a single lane. Vivace uses quarter 112. A–E start on rows 00, 01, 02, 03 and 05. D spans two rows. The last bass figure falls progressively behind the grid by up to four ticks.
* I interpret holds by leaving a course ringing under later attacks. Bass changes damp previous diapasons. Replucking a course replaces its note and semitone neighbours shorten the old gate. The repeated strokes have a dynamic contour, and the thumb leads selected chords. Small dots and right-hand marks inform emphasis without adding attacks. Slur groups get lighter attacks selectively. I take the commas at 37 and 39 as upper graces, adding two short C♯4s. Other signs have no separate ornament dispatch. This is a selective realization of the player’s marks.
* I compared existing Archlute and Theorbo on the same notes. In the downmixed previews the former gave the middle register a clearer paired attack and the latter held the low notes longer. T1 uses Archlute, Split 43, Ring 61, Release 238 ms. T2 uses Theorbo, Split 52, Ring 92, Release 495 ms. Pan is +6 and −9 respectively. This approximates a single lute using detuned pairs above and long single basses below. There is no physical octave string model or sympathetic resonance. No additional preset or DSP was needed. Existing factory sweeps passed on MIDI 33–84 and 24–79 respectively, with M48a maxima −18.02 and −18.01 LUFS.
* [app/songs/kellner.tfly](../../app/songs/kellner.tfly) is 40,319 bytes, TUMBLEFLY 7, with 128 phrase links in 12 chains, 65 tracker bars and 11 captions, at most three in a scene. All five cuts share a base bank. The highest phrase ID is 127. No engine, real-time work, format, threading or allocation changes. The baseline desktop player rendered this file to identical PCM24 WAV bytes. Earlier readers without Courses may lose the paired sound.
* `src/ui/ui.h`, `editor.c` and `draw.c` append ID 31 and group the newer songs between BACH WTC and DIALOGUE in display order. All prior built-in IDs stay fixed. `build.sh` and `tools/package.py` include the asset. `Makefile` adds the UI fixture, regeneration, test, listening and cross-bench targets. `tests/ui.c` checks navigation, loading, playback and caption display. `tests/screens.py` exports the captures. README, MANUAL, TUTORIAL and CREDITS cover the catalogue, playing instructions, changed distances and edition. At merge reconcile IDs, display order and lists with M59.

## Verification

[tests/kellner.c](../../tests/kellner.c) calculates the sample of each attack from integer tempo carry. It renders up to that sample and checks the dispatch count, note, lane, track, level, full gate and Courses patch on the next frame. Tests include a direct cue to every scene, full traversal and stop. A–E have 164, 70, 148, 179 and 146 attacks. Of 707 total, 110 are on T2 and 48 have nonzero offsets. An additional [single-frame run](../../build/m60/frame.log) checked all 7,805,703 frames for steals, occupancy and limiter reduction.

[tools/kellner_listen.sh](../../tools/kellner_listen.sh) compared two whole-song renders including both stems byte for byte. Music takes 7,613,703 frames plus 192,000 for release. [FFmpeg EBU R128 results](../../build/m60/audio.log) give −16.2 LUFS and −2.5 dBTP for the compensated half-sum and −17.9 LUFS and −3.0 dBTP for a 150 Hz high-pass. The latter is a monitor check only. [Hashes](../../build/m60/takes.sha256) verified for all six WAVs.

For compatibility I rendered all 15 prior built-ins, both fixtures including BRICKSYNTH 3, and nonempty BRICKSYNTH 1, 2 and 4 probes with the desktop binaries before and after the change. The first baseline copy lacked the samples directory and gave differences in sample tracks. Repeating with both factory WAVs beside each executable matched **112 of 112** masters and stems. The [old](../../build/m60/old.sha) and [final](../../build/m60/final.sha) manifest SHA-256 is `b9bd42cc63d6bc1a5ef69ba3112f105744448f9abe5e1557ce9f30f820cd9b1f`. Goldens stayed `c29d9a0b`, `d8ff59a9` and startup DEMO `63078316`. No external owner library was available.

## Desktop and Brick budget

Intel Core Ultra 9 285HX, GCC 15.2, O3, no math errno, FP contraction off, CPU 6. [Baseline](../../build/m60/before.log) and [after](../../build/m60/after.log) ran at different stages of the work. I repeated them [before](../../build/m60/paired-before.log) and [after](../../build/m60/paired-after.log) consecutively. Other jobs were active. Both builds of `tests/budget.c` have identical executable bytes. Throughput fell on the later runs, including the consecutive pair. These runs show host variability with the same executable and cannot establish hardware performance.

| Desktop workload | Before | After | Repeat before | Repeat after |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools, × real time | 120.61 | 102.75 | 113.39 | 106.77 |
| Demo benchmark, × real time | 126.36 | 108.24 | 121.38 | 112.73 |
| Eight tracks + REC + monitor, × real time | 44.00 | 38.67 | 43.00 | 39.45 |
| Full FX + Motion + 32 granular voices + REC, × real time | 26.59 | 23.46 | 25.14 | 24.48 |
| Eight tracks + REC, VIEW on, two means in µs | 117.73 / 117.75 | 137.19 / 134.87 | 125.34 / 122.09 | 131.91 / 132.16 |
| Largest of four VIEW off/on maxima, ms | 0.282 | 1.473 | 0.275 | 0.318 |

Zero late blocks and REC drops in these budget runs. RimeFade K reached 3.093 ms in the repeat baseline. An instrumented sanitizer pass through Kellner E reached 4.145 ms, then 0.533 ms on repeat. Both excursions exceeded the 2.55 ms reference maximum and stayed inside the 5.333 ms period.

### Kellner by scene

[The offline song probe](../../build/m60/bench.log) measured 29,742 blocks of 256 frames, with zero late blocks. Each block belongs to its starting scene. The model counts occupied lanes including releases at block end and adds 450 µs fixed overhead. From [M56c](TF-M56c-REPORT.md), Archlute and Theorbo at 32 voices cost 3.044 and 3.154 µs per held lane, 3.391 and 3.461 µs with thirty-second restarts. Scaling by the supplied `brick-bench-bow.log` Solo Violin ratios 45.810 / 3.122 and 56.457 / 3.895 gives about 44.7 and 46.3 µs held, 49.2 and 50.2 µs restarting. I kept the M56c allowance of **60 µs per lane** for both tracks.

| Scene | Peak voices | Desktop mean / p95 / max µs | A53 projection mean / p95 ms |
| --- | ---: | ---: | ---: |
| A | 6 | 15.1 / 19.7 / 152.8 | 0.652 / 0.750 |
| B | 5 | 15.4 / 18.0 / 21.1 | 0.662 / 0.690 |
| C | 5 | 14.6 / 19.1 / 123.2 | 0.640 / 0.750 |
| D | 5 | 12.2 / 16.5 / 23.0 | 0.597 / 0.690 |
| E | 6 | 16.4 / 20.0 / 22.8 | 0.681 / 0.750 |

The largest modelled block is 0.810 ms. The projection is below the 1.76 ms mean budget throughout. It cannot predict scene entry spikes, UI contention, thermal effects or scheduler delays.

## Builds and screens

* [make test](../../build/m60/test.log) and [make kellner-listen](../../build/m60/listen.log) passed. Regeneration including the license header and canonical round trip of the body matched byte for byte. The Vary suite also exercised the new file.
* The ASan and UBSan tests passed in stages. The isolated [make sanitize run](../../build/m60/san.log) lacked CREDITS-SOUNDPACK.md. I restored it and [resumed](../../build/m60/san-resume.log), reusing successful prerequisites and rerunning the Kellner test. The process received SIGTERM during budget and again on retry. The [same sanitized budget binary](../../build/m60/san-budget.log) completed on CPU 6 with ASan quarantine set to 32 MB. The [last three tests](../../build/m60/san-final.log) passed using the remaining commands from the same Makefile. There was no uninterrupted sanitizer run. Both normal and sanitized suites used a build-local GCC driver to reuse engine objects for their respective flags, with a separate tutorial hook object. The release builds used the standard scripts.
* [make ui-test](../../build/m60/ui.log) passed with dummy SDL, simulated audio devices and PTYs. An initial failure identified stale tutorial navigation counts. The final run covered 5,379 label layers with zero collisions or overflows. [make readme-check](../../build/m60/readme.log) matched the generated catalogue and checked 323 links and 18 song files.
* [Brick](../../build/m60/brick.log), [desktop](../../build/m60/desktop.log) and [make brick-bench-pack](../../build/m60/pack.log) built without warnings. [ELF inspection](../../build/m60/elf.log) found GLIBC_2.29 at most on both AArch64 binaries. The app needs SDL2, libm and libc. The probe needs libm and libc. Both archived probe and song matched their inputs. [Packaging and upgrade checks](../../build/m60/packages.log) passed for all three ZIPs via `python3 tools/package.py` and `python3 tests/packages.py`. ShellCheck was unavailable.

No new screen. The following captures show the existing screens with the new song.

| Screen | Normal | Small | Square |
| --- | --- | --- | --- |
| Load Song | [Normal](../../build/kellner-load.png) | [Small](../../build/small-kellner-load.png) | [Square](../../build/square-kellner-load.png) |
| PLAY | [Normal](../../build/kellner-play.png) | [Small](../../build/small-kellner-play.png) | [Square](../../build/square-kellner-play.png) |
| VIEW | [Normal](../../build/kellner-view.png) | [Small](../../build/small-kellner-view.png) | [Square](../../build/square-kellner-view.png) |

## Open checks

Extract [brick-bench.tar.gz](../../build/brick-bench.tar.gz) and run `./kellner-budget-aarch64` from the writable `brick-bench/` directory. Check mean, p95 and maximum separately. Then test continuous playback and direct scene starts under REC, monitor and VIEW. Check audio against 1.76 ms mean and 2.55 ms maximum, zero late callbacks, steals and drops, and UI against 7–16%. Does low D remain audible on the small speaker? Do the repeated chords and the two unison strings near the end sound like one instrument?

I auditioned downmixed excerpts. Full stereo listening, hardware performance, physical display and controls, live audio endpoints and an independent human reading of the print remain unverified. All files under `build/` are local evidence.
