<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M52b · Rime Meridian

[Master WAV](../../build/tutorial3.wav) · [Song](../../app/songs/tutorial3.tfly) · [Tutorial 3](../TUTORIAL.md#tutorial-3) · [Score and plan](../plans/TF-M52-PLAN.md) · [ARM benchmark with inputs](../../build/TF-M52b-benchmark.zip)

**3:25.576 including release · −10.34 LUFS integrated · −1.76 dBTP · 9.16 LU range.**
Original instrumental in E minor. Worktree `tf-m52b`, base `746c75f`. All sounds are built in. Both guitar takes use AMP, with at most two inserts and no fades in the score. No engine or format change. Physical listening and timing on the Brick remain open.

Use **Menu → Load Song → TUTORIAL 3**, then **A** twice and **Start**. From 16 go Right three times. From DEMO go Left eight times because KIT DEMO is between this lesson and DIALOGUE. The new file is ID 19. Save edits to an unused numbered slot. The three lessons are Left ten, nine and eight from DEMO in lesson order. KIT DEMO stays Left seven.

## Listening map and render

Keep playback level fixed. Listen first for *Frost Signal* (E4 up to B4, down to F4). B turns the F into the penultimate note of *Undertow*. C sequences a rising third over A, with paired kicks and an octave voice on the second pass. Its D♯ resolves into the first complete *Crown of Ice* on both guitars. E reharmonizes the middle bars. The slow choir takes the opening four pitches in double time values across two bars of six. H hands them to bowed strings. I brings the leap back over an E pedal. J builds across two rows. K combines the complete octave melody, brass answers on beat two and a low Frost answer in bars 5 and 9. L lets the last F fall to E over tonic harmony.

The table uses first audio frames, 48 kHz, zero based. Level is integrated stereo LUFS over each letter, TP is the 4× estimate in dBTP, GR is maximum compressor reduction in dB. All letters use captured sounds, Tracker at 1×, Cut and End Stop after L. C, H and J ramp over four incoming bars.

| Scene | Row | Start | Frame | Bars | Meter | BPM | Level | TP | GR |
|---|---|---:|---:|---:|---|---|---:|---:|---:|
| A Frost line | 00 | 0:00.000 | 0 | 8 | 7/8 | 112 | −16.46 | −5.42 | 0.05 |
| B Fault | 01 | 0:15.000 | 720000 | 8 | 5/4 | 150 | −11.90 | −2.25 | 1.43 |
| C Flint | 02 | 0:31.000 | 1488000 | 8 | 4/4 | 150→180 | −9.70 | −2.07 | 2.22 |
| D Teeth | 03 | 0:42.169 | 2024102 | 16 | 4/4 | 220 | −8.07 | −2.55 | 1.66 |
| E Arch | 04 | 0:59.623 | 2861920 | 16 | 4/4 | 220 | −7.82 | −2.70 | 1.96 |
| F Tilt | 05 | 1:17.078 | 3699738 | 8 | 5/4 | 132 | −12.31 | −2.47 | 1.61 |
| G Vault | 06 | 1:35.260 | 4572466 | 12 | 6/8 | 90 | −17.28 | −8.75 | 0.04 |
| H Procession | 07 | 1:59.260 | 5724465 | 8 | 6/8 | 90→144 | −11.34 | −3.19 | 1.51 |
| I Black ice | 08 | 2:10.530 | 6265437 | 8 | 7/8 | 168 | −10.57 | −4.17 | 0.74 |
| J Ascent | 09→0A | 2:20.530 | 6745437 | 24 | 4/4 | 168→208 | −8.62 | −1.76 | 2.40 |
| K Crown | 0B | 2:48.734 | 8099223 | 16 | 4/4 | 228 | −7.76 | −2.85 | 2.06 |
| L Remnant | 0C | 3:05.576 | 8907644 | 8 | 6/8 | 90 | −15.17 | −6.46 | 1.42 |

- **J9** begins at 7213069 (2:30.272) with the blast and choir. **J17** begins at 7656146 (2:39.503). Row 0A changes to sixteenth-note kicks and ride. The FX pass writes zero at step 0 and −38, −30, −22, −14, −7, 0 at 256, 280, 304, 328, 352, 376. Only J reaches these steps. The neutral comparison nulls up to J17. J's difference is −33.8 dBFS RMS with residuals below −133 dBFS in K/L. No percussion or low guitar starts in the last quarter. Both D♯ voices continue.
- **140 bars** give 9,675,643 music frames. The Hall release adds 192,000, including the final 9,600-frame fade. Tail alone measured −36.70 LUFS. Whole export is 9,867,643 frames of stereo 24-bit PCM. The arranged and plain clocks were tested separately. The 120 BPM dry base repeats after 270 seconds.
- **13 rows, 52 chains, 121 phrase IDs** including waiting link 7E. The [row diagram](../TUTORIAL.md#find-the-parts) and [generator](../../tools/tutorial3.c) use the revision 2 link key, including the borrowed phrase slots. At 16 steps per link this is 135 time slots, 2,160 sixteenths. Sustained notes keep their original gates across links. B/F share the written parts. T3 uses 14% sixteenth Swing and 2 ms Timing. Backbeat 20 moves from step 12 to 8 as 3+2 becomes 2+3. T4 alone follows chords there. Phrase Lock, automatic harmony, roles and arps stay off. Root 52, A440, 12-TET, seed 5203.

## Sound and balance

[Stem hashes](../../build/render.sha256) · [Full per-letter starts, RMS, mute differences and meters](../../build/test-final.log)

| Post-insert stem | Sound key in hex | Peak amplitude | Voice starts on lanes 1–6 |
|---|---|---:|---|
| [T1](../../build/tutorial3-T1.wav) | Twin kick 00/01 | .3833 | 496 496 0 0 0 0 |
| [T2](../../build/tutorial3-T2.wav) | Alloy 14 08, six toms 09–0E, kettle 19 | .7944 | 677 42 12 12 4 4 |
| [T3](../../build/tutorial3-T3.wav) | Hats 10/11, bow 13, bell 14, china 17, splash 04, crashes from 3A–3F | .5923 | 480 180 268 21 19 0 |
| [T4](../../build/tutorial3-T4.wav) | Palm bass 18, Pick 25, Brightness 58 | .2748 | 856 0 0 0 0 0 |
| [T5](../../build/tutorial3-T5.wav) | Left 20/21/22 | .9976 | 1256 152 32 32 0 0 |
| [T6](../../build/tutorial3-T6.wav) | Right 28/29/2A | .9396 | 1256 152 32 32 0 0 |
| [T7](../../build/tutorial3-T7.wav) | Violas 30, Chapel 31, Jet flute 32 | .4769 | 256 108 108 60 0 0 |
| [T8](../../build/tutorial3-T8.wav) | Open ah or Rosin 38, Fanfare 39 | .4903 | 284 16 0 0 0 0 |

The M52a kit replaces the plan's preliminary drum patches. T1, T2, T3 and T8 keep KIT DEMO pad order. T8 maps its six crashes to 3A–3F and reuses 17 and 07 for china and stack. This leaves 38/39 for pitched parts. T3 borrows plates and a splash through step instruments. The two hats share choke 1. The two crash lanes in each swell ring independently with gates to the cut. The kettle is Palm drum on 19 because 0A is Rack 10. Its tension, damping, strike and release are 50, 10, 95 and 680 ms.

The guitars are hard left and right with no sends. Right Pick is three points higher, some weak picks one tick later. Glass Clean in A/B/F changes to Tight Rhythm with Palm Mute 32 in I. Low A Chug in C/J plays gated three-on, one-off figures. Cold Tremolo in D/E/K plays every pick of Crown. Each scene selects the corresponding main patches. Final AMP Output attenuation in dB is 2 in A, 0 in B/F, 7 in C, 6 in D/E/K, 10 in I and 5 in J. T5's dry peak is close to unity. Check stem headroom again after changing drive, output or notes.

The planned first balance gave excessive low peaks and limiter activity. Final T1/T4 volumes are 49/45. In C/D/E/J/K the other six are 98/95, 70/67 and 100/100. The dry base keeps the plan's starting levels. The stereo mix uses a fixed Hall, Size 55, Pre-Delay 20 ms, Damping 64, Decay 46, Reverb Out 28. No delay return, feedback, pump, duck or glue. EQ 0/+2/−1 dB and Warmth **55** (initially 14) soften coincident peaks while keeping the theme forward. Compressor −9 dBFS, 2:1, 6/65 ms, Auto off and zero Makeup. **Zero limiter frames** through release. No gain applied after export.

The meter uses K-weighted 400 ms windows every 100 ms, −70 LUFS absolute and −10 LU relative gating. Range uses 3 s windows at one-second intervals. The 32-tap true-peak estimate crosses scene boundaries. Sample peak −1.85 dBFS. [FFmpeg ebur128](../../build/ebu.log) independently gives −10.3 LUFS, 9.1 LU and −1.8 dBTP. The integrated level sits between Slip Angle (−9.01) and Low Water (−11.86). G to K spans 9.52 LU with the same master.

### Separate listening checks

[Measurements](../../build/mono.log) use the average of the channels with a first-order 150 Hz high-pass as a speaker proxy. Whole mono proxy −14.9 LUFS and −0.9 dBTP. A [two-pole comparison](../../build/bands.log) reached +0.2 dBTP after filtering. These are offline filters that can create new peaks. Neither is a measurement of the Brick. Keep playback volume conservative.

- [B dry](../../build/B-dry.wav) versus [B with pitch motion](../../build/B-mod.wav) on T6 at 0.52 Hz, amount 1. The mono proxy lost 1.7 LU (−16.1 to −17.8). Keep both takes dry.
- [D dry bass](../../build/D-dry.wav) versus [D with the proposed bass insert](../../build/D-grit.wav). The proxy changed only 0.1 LU (−12.6 to −12.5). Keep T4 dry to reserve CPU. Across D/E, cascaded high/low passes at 35–90 and 100–300 Hz give T1 −21.46/−23.47 and T4 −22.93/−27.97 dBFS RMS. The bands overlap in their slopes.
- Only Here on row 03 T5, first link of 43, isolates 47 into 45 → 4F. Medium seeds 1, 11 and 5203 change 4, 6 and 4 pitches. Each whole render measured −10.34 LUFS and −1.76 dBTP to two decimals. Seed 52 left the notes unchanged. The UI exercise confirms preview, Keep, the title and undo. X tries another seed.

## Caption audit

The 23 cards retain the approved text. Maximum line length 38. The shortest card has 7.5 seconds for two 3.6-second lines. [Caption export](../../build/tutorial3-captions.txt) is checked by SHA-256 as well as whole-file regeneration.

| Local bar | Checked against the score and controls |
|---|---|
| A1, A5, B1, F1, G1 | SONG → Rhythm → A exposes Meter, Groups and per-track Swing. L/R selects T3. The 7/8, two 5/4 groupings and 6/8 are in the scene snapshots. |
| B5, F5 | Chords → A shows NOW for Em7. Lane 1 on 0A falls from F to E across the link to 0B. TOOL shows Follow set to Chord on T4. |
| C1, E1, I1 | T5 main instrument 22 exposes Palm Mute under SOUND → All Settings. FX → AMP shows Voicing and Drive on the selected T5 or T6. |
| D1, D9 | Row 03 opens with 07 against 17. T5 starts 47 again at bar 9. Select + Y opens Vary on PHRASE. |
| E9 | 2B lane 1 step 00 triggers Dark bell. Select + X opens its sound. Model shows the bell. |
| G5, G9, H1 | Row 06 T8 uses 72. FX → Space → Reverb is Hall. H's BPM Ramp is four bars. |
| J1, J9, J17 | At 0E compare 16's FX RTR Value 03 at J4/J8 with 18's Select + A → Ratchet X2, Velocity Ramp Up at J12/J16. FX PASS counts seven moves. |
| K1, K9, L1, L5 | Row 0B pairs T5 43 with T8 76. Row 0C uses T8 77. The final E begins at step 04 of 79. |

## Desktop CPU

Intel Core Ultra 9 285HX, 48 kHz stereo, 256 frames, GCC C11 `-O3 -fno-math-errno -ffp-contract=off`. The [baseline](../../build/before-idle.log) and [final run](../../build/after-idle.log) used the same CPU affinity (14), assets and engine objects. Only the benchmark source changes. VIEW means in the first two rows average the two passes. No late callbacks or REC drops in that pair.

| Workload | 746c75f | M52b |
|---|---:|---:|
| Eight heavy + REC/monitor, VIEW off, mean / worst µs | 153.28 / 371 | 146.96 / 183 |
| Same with VIEW on, mean / worst µs | 153.41 / 185 | 147.49 / 235 |
| Eight heavy + REC/monitor | 33.79× | 35.07× |
| Plus eight live layers | 33.37× | 34.38× |
| Full FX + Motion + 32 Granular | 22.27× | 23.31× |
| Slip Angle, VIEW on mean µs | 51.85 | 52.07 |
| Low Water, VIEW on mean µs | 35.52 | 35.57 |
| Low Water held Fill, VIEW on mean µs | 35.43 | 35.65 |

These timings include scheduler noise. A separate [baseline under contention](../../build/before-pin.log) had up to four late blocks in one heavy pass. A [different run](../../build/after-pin.log) reached 3.49 ms for the edited fade take. The stock audio path is unchanged. The differences between runs are larger than the small shifts on the older tutorials.

**Rime** uses synthetic REC and monitor input throughout. Completion is asserted at 37,796 blocks within the 210-second buffer. Columns below give callback times in µs. Voices are peak concurrent sequenced slots. The full run with VIEW off/on averaged 73.46/73.88 µs with worst 195.60/167.11 µs. No steals in the frame trace, no late blocks or drops in either pass.

| Letter | Mean off | Mean on | p95 on | Worst on | Entry on | Voices |
|---|---:|---:|---:|---:|---:|---:|
| A | 60.29 | 61.02 | 65.12 | 113.07 | 90.29 | 9 |
| B | 95.14 | 95.61 | 116.55 | 139.16 | 103.01 | 21 |
| C | 81.38 | 82.21 | 96.05 | 135.64 | 135.64 | 16 |
| D | 75.28 | 75.72 | 81.27 | 108.19 | 94.57 | 12 |
| E | 96.73 | 97.44 | 113.04 | 139.71 | 95.41 | 17 |
| F | 95.18 | 96.10 | 117.42 | 167.11 | 110.96 | 21 |
| G | 37.32 | 37.76 | 40.48 | 75.38 | 75.38 | 5 |
| H | 42.94 | 43.27 | 45.99 | 65.34 | 65.34 | 7 |
| I | 58.74 | 58.87 | 63.73 | 87.69 | 87.69 | 10 |
| J | 88.32 | 88.72 | 104.74 | 124.67 | 113.22 | 18 |
| K | 100.04 | 99.91 | 112.26 | 124.62 | 108.70 | 18 |
| L | 37.27 | 36.94 | 39.57 | 99.15 | 99.15 | 5 |

**RimeFade** changes only the H exit in memory to a one-bar fade into I. There are no outgoing amps on H. I reaches 15 voices instead of 10. VIEW on at I averaged 60.97 µs, with a 145.80 µs entry. Whole mean off/on 73.95/74.52 µs, zero late blocks and drops. The release file always cuts. Desktop times do not establish the requested ARM mean below 1.6 ms per scene.

## Files and verification

- [tools/tutorial3.c](../../tools/tutorial3.c) writes [app/songs/tutorial3.tfly](../../app/songs/tutorial3.tfly) with the existing writer and a comment sound key. Rebuild with `make tutorial3-test`. The generated file SHA-256 is `d0d1468554a1074e5a35635bda939855380dbff7f2cee257d6eb2020bfaca36f`.
- `src/ui/ui.h`, `editor.c`, `draw.c` and `view_draw.h` add the load-only choice, path used by load and original lookup, Vary title, long SEQUENCE label and compact WATERFALL heading. The new scrollbar interval keeps the existing lesson and kit positions. DEMO startup, autosave, 01–16, controls and Simple mode are unchanged.
- `Makefile`, `build.sh` and `tools/package.py` include the song in regeneration, fixture checks and distribution. `README.md` and `docs/TUTORIAL.md` update navigation, listening and editing guidance.
- `tests/tutorial3.c` checks reload, the grid, scene timing, chords and accents, guitar parts, ratchets, FX isolation, stem and master PCM, the limiter, matched mutes, unarranged playback and Only Here. `tests/tutorial_meter.h` extracts the existing K weighting, true peak, range and calibration from `tests/tutorial2.c` for both lessons. `tests/budget.c` adds Rime and RimeFade. `tests/ui.c`, `tests/screens.py` and `tests/draw_calls.c` cover navigation, all captions on the real transport, Vary, drawing and screenshots.
- TUMBLEFLY 7 uses the existing optional records. It needs no new fallback. [Comparison driver](../../build/compat.c) against an archive of the base engine matched [before](../../build/compat-old.sha256) and [after](../../build/compat-new.sha256) for the ten prior songs, two fixtures, generated BRICKSYNTH versions 1–8 and the new lesson itself. The two sets of SHA-256 manifests are retained in place of duplicate audio files. This covers 21 canonical resaves, 21 masters, 80 enabled stems and [split-block float hashes](../../build/compat-new/log). That includes 72 pre-existing stems. The M52a engine reads the new file directly. The stock tutorial generators, KIT DEMO and previous goldens are unchanged.
- [Native suite](../../build/test-final.log) passed. The test compares all nine 24-bit streams sample by sample against a one-frame replay including the fade. A separate export matched every file byte for byte. Master SHA-256 `3571ead2eb4813b9ba8799eb90d050e913f95ce8a0b82646ea43ec7bd209cbea`. The built-in levels and [optional bank checks](../../build/pack.log) passed for 153 and 177 presets respectively plus the amp pairs and kits.
- [`make sanitize`](../../build/sanitize-final.log) passed under ASan and UBSan in a separate build copy. The sanitized master and eight stems matched the native export byte for byte. Both `make test` and `make sanitize` reused GCC engine objects compiled separately per flag set, including the instrumented tutorial build. The UI and release builds used the stock container commands.
- [UI suite](../../build/ui-verified.log) passed with dummy SDL and fakes. It covered busy messages, help, REC, selected-letter preview, expiry, captions off and fullscreen. 5,199 label layers, zero collisions or overflows. PLAY made 244 stopped and 256 playing draw calls, SMALL peaked at 150 on both pages. The 21 new image checks cover three layouts.
- [ARM](../../build/arm.log), [desktop](../../build/desktop.log) and [benchmark](../../build/bench-arm.log) builds completed with no compiler warnings. [Package checks](../../build/packages-final.log) passed on all three ZIPs with matching ARM payloads, upgrades and launcher tests. Highest glibc 2.29. Shared libraries remain SDL2, libc and libm. ShellCheck ran from the existing container image.

### Screenshots

| Screen | Normal | Small | Square |
|---|---|---|---|
| load | [PNG](../../build/caption-rime-load.png) | [PNG](../../build/small-caption-rime-load.png) | [PNG](../../build/square-caption-rime-load.png) |
| file | [PNG](../../build/caption-rime-file.png) | [PNG](../../build/small-caption-rime-file.png) | [PNG](../../build/square-caption-rime-file.png) |
| waterfall | [PNG](../../build/caption-rime-waterfall.png) | [PNG](../../build/small-caption-rime-waterfall.png) | [PNG](../../build/square-caption-rime-waterfall.png) |
| play | [PNG](../../build/caption-rime-play.png) | [PNG](../../build/small-caption-rime-play.png) | [PNG](../../build/square-caption-rime-play.png) |
| tip | [PNG](../../build/caption-rime-tip.png) | [PNG](../../build/small-caption-rime-tip.png) | [PNG](../../build/square-caption-rime-tip.png) |
| pass | [PNG](../../build/caption-rime-pass.png) | [PNG](../../build/small-caption-rime-pass.png) | [PNG](../../build/square-caption-rime-pass.png) |
| preview | [PNG](../../build/caption-rime-preview.png) | [PNG](../../build/small-caption-rime-preview.png) | [PNG](../../build/square-caption-rime-preview.png) |

## Brick checks still open

The [benchmark ZIP](../../build/TF-M52b-benchmark.zip) contains `build/budget-aarch64`, the fixtures, both factory WAVs, all three lessons and a writable fixture directory. Run from the extracted root. Check the Rime means for every letter against 1.6 ms and inspect B/F's 21 voices, E/K's double kick and choir, J17's sweep and the separate RimeFade transition. Check real REC, monitor and VIEW together for maximum callback time below 2.55 ms, no overruns or drops, audio around 33% of one core and UI around 7–16%.

On headphones check the dry left/right attacks and the bell through the choir. On the handheld speaker check E1 against both feet, snare fatigue, the string line under the dark filter and the last quarter of J before K. Check whether the first four choir notes still sound like the guitar hook. These are listening questions. No device, real audio endpoint or subjective listening test was used here.
