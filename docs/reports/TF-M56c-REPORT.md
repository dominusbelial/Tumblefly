<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56c · Plucked strings, keyboards and percussion

17 December 2026 · `tf-m56c` from `ec53e44`

**15 new factory sounds, 218 built in.** [Bright Calls](../../app/songs/bright-calls.tfly) is the fourteenth built-in song. The [listening guide](TF-M56c-LISTEN.md) covers [44 editable studies with WAVs](../../build/m56c/listen.tar.gz), including the Winter registration decision. No optional samples are needed. The two Bright Calls scenes project at **0.958 and 0.960 ms mean** per 256 frames on the A53. Hardware timing and listening remain open.

## Playing the instruments

Choose **SOUND → Preset**. The existing picker shows the family and a playing hint. Scroll below **All Settings** for the selected model. Hold **A** and move left/right for fine adjustments or up/down for coarse changes. **Select + B** resets a control, **X** previews and **Y** opens help. Use **Save As My Sound** for an edited patch. Simple mode has no additional controls.

| Group | Presets | Controls and performance |
|---|---|---|
| Mallet | Timpani, Timpani Soft, Timpani Hard | Note sets pitch, Strike sets mallet edge, Damping reduces ring. Alternate lanes with X2/X3 and a Level ramp. For a sudden stop use the study's second slot with Release at 18 ms. Omit RTR. |
| Keys | Fortepiano, Grand | Hammer, Unison, Board, Damping. Level changes the attack spectrum. Rotate lanes and overlap GAT for a sustained broken chord. OFF releases each key. |
| Pluck | Mandolin, Theorbo, Archlute | Course, Split, Pick, Palm, Ring. Course at zero selects one string. Split is the first paired MIDI key, respectively 0, 52 and 43. X2/X3 on one lane gives alternating mandolin picks. |
| Pluck | Harp | Moon harp delay and stretch with revised damping and release. Use separate lanes to let a sweep ring. |
| Keys | Gedackt 8′, Principal 4′, Fifteenth 2′, Chamber Plenum | Harmonics 1/2/3/4/6 are 96/0/14/0/0, 0/95/0/0/27, 0/0/0/96/0 and 96/58/14/32/0. Click and Rotary are zero. Attack 14 ms, Release 80 ms. |
| Mallet | Celesta, Glockenspiel | Hardness and Ring on Vibes and Crystal. Celesta uses a 125 ms release, Glockenspiel 640 ms. |

### Sound and state

* **Kettle** uses the Membrane resonators at 1, 1.5, 2 and 2.5 times the tuned frequency. Higher modes decay faster. Attack, Strike, Level and the low-pass shape the mallet. Tension stays at 50 for fallback. A same-pitch re-hit retains 0.54 times the previous complex state scaled by its envelope. The impulse adds 0.58 of the initial fundamental and 0.78 of the upper excitation on that lane. Carry is bounded even before modal loss. The strongest ringing hand on that track supplies the fundamental phase, with less drive as hands overlap. A 96-frame restart blend smooths the join. This fixed an early fast-roll case where the fifth overtook the tonic. A separate Roll preset would duplicate the sound. The tracker supplies the rhythm, dynamics and damping.
* **Hammer and Courses** reuse the two M54 keyboard phases in one voice. They use band-limited pick differences, separate string decay and deterministic impact noise. Neither uses a jack, key return or tangent pressure. The piano adds a slightly stretched third partial where bandwidth allows, a unison from C2 and a board filter. Higher keys lose brightness and sustain faster. Fortepiano is shorter and harder than Grand. There is no sympathetic pedal. Courses delay the second attack by 138 or 78 frames depending on pick direction and fade it in over 64 frames. Single basses decay more slowly. Direction alternates per track and resets on stop.
* Voice and Instrument remain 8,968 and 408 bytes on this host. Song stays 3,303,768 bytes. Engine grows by eight direction flags to 9,232,256 bytes. Each pitch still takes one allocator voice. The new render paths use fixed storage and introduce no allocation, file access or locks.

## Scores and listening

**Menu → Load Song → BRIGHT CALLS** is seven steps right from slot 16, after BACH WTC and before DIALOGUE. The new file ID is 29. A display-order mapping keeps all previous built-in IDs. Press **A** twice, enable captions and press **Start**. Allow about two seconds for the upbeat.

The opening of BWV 1047 I runs at quarter = 104, F major, Vallotti C, A4 = 415 Hz. Scene A keeps the M56b pickup and eight complete bars. B reuses chains 0–7 and the same 72 phrase slots. T8 replaces Harpsichord 8′ with **Theorbo**, keeping the notes, gates and pan. I chose it for the sustained single bass below E3. The captions call out the winds and answers in A, the longer bass and editorial substitution in B. Both scenes use a silent lead-in. The old single-scene study remains available.

The playback ledger checked 867 events twice, including offsets, gates, slots, articulations and the two T8 banks. Direct cue to B, save/load, split rendering and the generated song comparison passed. Peak occupancy was 14 with no steals or limiter reduction. Two whole-song exports matched byte for byte. The first 996,924 frames of the master and all eight 24-bit stems match the prior scene A. Music lasts 1,993,847 frames. [Whole Song](../../build/m56c/score/bright.wav) adds four seconds for 2,185,847 frames at 48 kHz (45.538 s). [EBU R128](../../build/m56c/score/meter.log) measured −16.0 LUFS integrated, −6.4 dBTP, −16.1 LUFS in compensated mono and −17.5 LUFS through a 150 Hz high-pass.

**Winter** uses the first eight bars of RV 297 I, quarter = 76. The [credited part](../../CREDITS) gives 64 eighths on F3 with E natural in bar 5. The figures are left unrealized. Compare [Harpsichord 8′](../../build/m56c/bass-quill.tfly) with [Gedackt 8′ and cello](../../build/m56c/bass-organ-cello.tfly). The exposed quill is raised to 74. In [the full quill study](../../build/m56c/winter-quill.tfly) and [the full organ study](../../build/m56c/winter-organ.tfly), the same five string tracks play and only the T6 patch changes, at volume 29. Exposed pairs measure −19.62 / −19.27 LUFS momentary maximum, full pairs −14.63 / −14.94.

`make struck-listen` saves and reloads the songs, meters unnormalized audio and writes 48 kHz stereo PCM16 excerpts. [Measurements](../../build/m56c/probes.tsv) include all 14 plan A/B pairs. All [88 file hashes](../../build/m56c/takes.sha256) verified after extraction and matched a sanitized generation. The hottest sample was −4.93 dBFS. The four-lane roll-B reached −11.70 LUFS momentary. Start quietly. The dedicated 76 and 156 BPM studies use track volumes 54 and 43 to match the swells at −18.21 / −18.22 LUFS.

## Format and compatibility

No version bump. Existing v7/v8 banks store the ordinary sound first, then an optional comment in the same bank.

```text
#tf-orch-struck target instrument model 0 p1 p2 p3 p4 p5 0
```

Target −1 selects the base, otherwise the current zero-based scene. Model 5 uses Membrane and all five parameters are zero. Model 6 uses Pluck and the four Hammer controls in table order, then zero. Model 7 uses Pluck and all five Courses controls. Active fields are 0–100. The all-zero model is neutral. Ordinary patches, Harp, organ and bars need no new record. The parser accepts the base orchestra tag too and checks scope, kind, count, bounds, reserved zeros, duplicate records and Piece conflicts. Writing the distinct suffix allows readers that reject unknown base models to ignore it. Those versions lose the detail on resave. My Sounds uses the common `orch` payload. Older standalone readers skip unknown models.

* [Baseline](../../build/m56c/old.sha) and [current](../../build/m56c/new.sha) full 24-bit master and stem manifests matched for **226 WAVs from 71 inputs**. These covered all 13 earlier built-ins including DEMO, both fixtures, three nonempty BRICKSYNTH v1/2/4 probes and all 5 M56a and 48 M56b studies. The v3 fixture is included. Both manifests hash to `bc8d2800796ea41e328f552aa0672bf85bea0ba1c31f092576ad10e8d9add4a4`.
* The same inputs produced byte-identical canonical saves and matching float hashes for stereo masters and block-end stems in [the baseline](../../build/m56c/float-prior.log) and [this build](../../build/m56c/float-current.log), both 256 frames and 19 + 237. The original study generators also [reproduced](../../build/m56c/rebuild-ab.log) every earlier song and listening WAV byte for byte.
* [Fallback comparison](../../build/m56c/reader.log) rendered all 44 studies on both `ec53e44` and v0.10.0 (`c63be3d`). All 88 whole-song masters matched current playback with the unsupported tag removed. For v0.10.0 this also removes the wind tag. Goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`.

## Register, level and cost results

[Factory levels](../../build/m56c/factory.tsv) use the M48a meter. Level columns are maximum momentary LUFS and the 150 Hz high-pass result. Each dry sweep covers every semitone at Levels 40, 70 and 100. Rank is the smallest fraction of window energy measured at the intended pitch, 2× for Principal and 4× for Fifteenth. Step is the largest adjacent RMS change in dB. The last columns give desktop µs/voice per 256-frame block at 32 voices.

| ID | Factory sound | MIDI | Rank | Step | Full | HP150 | Held | 32nds |
|---|---|---|---|---|---|---|---|---|
| 203 | Timpani | 32–57 | 0.7903 | 0.32 | -18.04 | -19.17 | 2.428 | 2.659 |
| 204 | Timpani Soft | 32–57 | 0.9131 | 0.33 | -18.13 | -19.33 | 2.430 | 2.656 |
| 205 | Timpani Hard | 32–57 | 0.6315 | 0.33 | -18.00 | -19.03 | 2.432 | 2.668 |
| 206 | Fortepiano | 29–96 | 0.7487 | 1.63 | -17.99 | -19.13 | 3.412 | 3.907 |
| 207 | Grand | 21–108 | 0.7989 | 1.74 | -18.05 | -19.26 | 3.458 | 3.889 |
| 208 | Mandolin | 55–96 | 0.6423 | 0.21 | -18.01 | -19.19 | 3.173 | 3.550 |
| 209 | Theorbo | 24–79 | 0.9005 | 0.53 | -18.01 | -19.20 | 3.154 | 3.461 |
| 210 | Archlute | 33–84 | 0.7823 | 2.67 | -18.02 | -19.21 | 3.044 | 3.391 |
| 211 | Harp | 24–96 | 0.9204 | 0.57 | -18.25 | -19.43 | 2.154 | 2.355 |
| 212 | Gedackt 8' | 24–108 | 0.9421 | 0.37 | -18.00 | -19.20 | 3.565 | 3.926 |
| 213 | Principal 4' | 24–108 | 0.8903 | 0.94 | -18.06 | -18.37 | 3.650 | 3.928 |
| 214 | Fifteenth 2' | 24–108 | 0.9621 | 2.46 | -18.04 | -18.13 | 3.652 | 3.929 |
| 215 | Chamber Plenum | 24–108 | 0.6385 | 0.40 | -17.98 | -18.85 | 3.654 | 3.930 |
| 216 | Celesta | 60–108 | 0.9467 | 0.19 | -18.03 | -19.22 | 2.296 | 2.524 |
| 217 | Glockenspiel | 72–108 | 0.7022 | 0.08 | -17.98 | -18.89 | 2.308 | 2.531 |

All 218 built-ins, nine amp pairings and eight kit checks passed. Additional C2 checks target −16 LUFS. Timpani, Soft, Hard and Theorbo measured −15.74, −15.93, −15.48 and −15.33. Their high-passed results fell to −22.91, −23.62, −22.02 and −22.65. Check bass audibility on the small speaker. The optional pack was absent.

* [Dry stem tests](../../tests/struck.c) also check control effects against the model and fallback, faster upper-mode loss, bounded re-excitation, phase continuity, exact repeat counts, alternating picks, split point, note off, and split versus contiguous rendering. The isolated 2′ rank fades out between MIDI 113 and 114. Celesta and Glockenspiel also have editable C4–C8 whole-step studies.
* Normalized first-difference energy over the first 100 ms at C4 rose with Level 40/70/100 from 0.00135 through 0.00187 to 0.00318 on Fortepiano and 0.00122 through 0.00136 to 0.00174 on Grand. Grand retained over twice the energy from 750–1,000 ms. Mandolin delivered 8, 12 and 16 starts per second.
* The X3 regression checks the tonic and fifth against the upper mode and nearby frequencies at both tempi, including a short-release tonic. A [separate scan](../../build/m56c/rolls.log) of the actual WAVs in 0.25 Hz increments over 50–165 Hz found **82.75, 123.75, 82.75 Hz** in bars 2–4 at both speeds under Vallotti A415. PCM was zero 50–80 ms after the last gate.

## Desktop timing and Brick projection

Intel Core Ultra 9 285HX, GCC 15.2, O3, no math errno, FP contraction off, 48 kHz. The [before](../../build/m56c/baseline.log) and [after](../../build/m56c/current.log) runs of `tests/budget.c` ran consecutively on CPU 6 with fake capture. Higher throughput and shorter callback times are better.

| Workload | ec53e44 | M56c |
|---|---:|---:|
| Owner four tools | 117.49× | 119.33× |
| Fixture labelled demo (Prism Drift) | 130.39× | 127.72× |
| Eight tracks worst + REC + monitor | 45.10× | 44.96× |
| First VIEW off / on means, µs | 120.311 / 116.004 | 116.361 / 116.036 |
| Largest of four REC + monitor VIEW maxima, ms | 0.148 | 0.137 |
| Late / drops in those four runs | 0 / 0 | 0 / 0 |

The eight-track difference is about 0.3%. In a second pair under more load, [baseline](../../build/m56c/before2.log) and [current](../../build/m56c/after-final.log) gave 41.85× and 40.49×. Frequency and other jobs were uncontrolled. [Metal stress](../../build/m56c/metal.log) included 220/240 BPM X2, switches and fades. Across 62 rows the highest p95 was 298.10 µs, maximum 388.17 µs, zero steals, late blocks or drops.

`make struck-budget` runs 750 blocks per voice case and subtracts the playing empty mean before dividing by voices. [Raw sweep](../../build/m56c/struck-cost.log) gives three paired runs, medians, gross mean, p95, maximum, entry time, occupancy, steals, late and drops. The 32-voice low-note restart cases cost 2.666 µs for Timpani (MIDI 32), 3.176 for Grand (21), 2.783 for Theorbo (24) and 2.648 for Harp (24).

| X3 with ramps, µs/voice | 1 | 8 | 16 | 24 | 32 |
|---|---:|---:|---:|---:|---:|
| Timpani roll | 3.073 | 2.635 | 2.545 | 2.605 | 2.584 |
| Mandolin tremolo | 3.725 | 3.936 | 3.697 | 3.619 | 3.572 |

Rolls alternate adjacent hands above one voice. Tremolo repeats on each lane. All 546 loaded rows reached expected occupancy with zero steals, late blocks or drops. Highest p95 was 208.333 µs. Maximum was 1,244.832 µs during 32-voice Fortepiano restarts. Rows −1 and −2 run each Bright Calls scene separately for 4,000 blocks with VIEW, simulated input and REC. A and B had median whole means 44.105 and 43.805 µs, highest p95 55.741 and 54.947 µs, maxima 71.225 and 69.024 µs.

A [separate desktop check](../../build/m56c/scene.log) timed the uninterrupted A → B cut and a direct start at B with simulated capture, REC and VIEW off/on, three runs each. The six transition callbacks took 24.126–41.462 µs. Across all twelve runs the highest p95 was 46.008 µs and maximum 1,607.484 µs during a B-only run. Steals, late blocks and drops were zero.

**Excursions.** Under contention an [earlier struck run](../../build/m56c/paired.log) had 225 rows with maxima over 2.55 ms, worst 4.097 ms. The [bow comparison](../../build/m56c/bow-cost.log) had 305 such rows, worst 6.120 ms and 10 late blocks. The sequential CPU 6 repeats above and [bow repeat](../../build/m56c/bow-final.log) had no such excursions. Concurrent suite runs also exceeded the reference maximum in LowWater J (4.166 ms), Held D (3.794), Rime K (2.610) and an [earlier run](../../build/m56c/test.log) of RimeFade D/E (4.557/2.573), all within the 5.333 ms deadline. The instrumented sanitizer run reached 3.229 ms in Rime E, also with zero late blocks. The consecutive budget runs stayed below 0.34 ms across these scenes. Host scheduling is a possible contributor. No device timing conclusion follows from these maxima.

### A53 estimates

The owner's measured bow run gives Solo Violin 45.810 µs static and 56.457 with 32nd restarts at 32 voices. Corresponding desktop costs are 3.122 and 3.895. Scaling by those ratios puts the highest new static and restart medians at 32 voices around 53.6 and 57.0 µs, roll around 37.5 and tremolo 51.8. This is a rough CPU comparison. At eight voices, scaling the 4.271 µs Fortepiano restart result by the same-load Solo Violin ratio (56.188 / 3.830) gives 62.7 µs. Two more paired sweeps gave 3.205 and 3.239 µs for Fortepiano, implying 54.5 and 54.6 µs against [bow run 2](../../build/m56c/bow-extra1.log) and [bow run 3](../../build/m56c/bow-extra2.log). Both [repeat 2](../../build/m56c/struck-extra1.log) and [repeat 3](../../build/m56c/struck-extra2.log) finished with zero late blocks, steals or drops. The **≤60 µs/voice** target needs direct testing, particularly piano restarts and organ. A full 32-voice bank at 60 µs plus 450 µs overhead would take 2.37 ms.

For the [scene calculation](../../build/m56c/projection.log), count occupied lanes at each 256-frame boundary including release, reserve 450 µs every block, and charge 73 µs for each solo violin, 70 for ripieno, 46 for viola, cello and violone, and 60 for each wind or continuo. This uses the measured string ranges including pressure/restarts. The owner's earlier six-track, 11-lane bow example measured 0.67 ms mean and 0.83 ms p95. No desktop-to-Brick factor was applied to whole scenes.

| Scene | Mean lanes | Peak | Projected mean | Highest modeled block |
|---|---:|---:|---:|---:|
| A · harpsichord | 8.609 | 14 | 0.958 ms | 1.304 ms |
| B · theorbo | 8.630 | 14 | 0.960 ms | 1.304 ms |

Both estimates are below 1.76 ms mean. Charging all 14 occupied lanes at 73 µs for the entire scene still gives 1.472 ms including the allowance. This calculation cannot predict scheduler stalls, UI load or transition maxima.

## Changes by file

| Files | Change |
|---|---|
| `src/engine/engine.h`, `engine.c`, `sound.c` | Model IDs, shared keyboard state, pitched excitation, pick direction, voice start and rendering. Restrict bow and wind link, pressure and crossfade access to their own models. |
| `src/engine/arrangement.c`, `vary.c` | Preserve the correct union member and pick state during scene overlap. Keep Kettle pitched and vary appropriate controls. |
| `src/engine/presets.h`, `presets.c`, `song.c` | Append factory IDs 203–217, classify edited sounds, validate and serialize bank and standalone detail. |
| `src/ui/editor.c`, `draw.c`, `ui.h`, `view_draw.h` | Settings rows, reset, picker, hints, help, load order, path, captions and compact VIEW label. |
| `tools/bright_calls.h`, `app/songs/bright-calls.tfly` | Generate both scenes from the original single-scene transcription. |
| `tools/study.h`, `winter_opening.h`, `bow_listen.c`, `wind_listen.c`, `struck_listen.c` | Share the study writer, meter, grid and Winter notes. Add new exercises, comparisons and regeneration. |
| `tools/levels.c`, `wind_ranges.h`, `tests/wind_budget.c` | Add C2 checks and keep the wind sweep bounded at Trombone. |
| `tests/struck.c`, `struck_fallback.sh`, `my_sounds.c`, `wind.c` | Format, malformed data, variation, dry audio, register, repeats, old binaries, patch round trips and playable score ledger. |
| `tests/ui.c`, `screens.py` | Controller editing, undo, redo, reset, loading and 51 new PNG checks. Existing image hashes retained. |
| `tests/voice_budget.h`, `struck_budget.c` | Low keys, rolls, tremolo, both scenes and incremental costs. |
| `Makefile`, `build.sh`, `tools/package.py` | Test, listening and benchmark targets, song regeneration check, UI fixtures, desktop, Brick and ZIP contents. |
| `README.md`, `docs/MANUAL.md`, `CREDITS`, `docs/reports/TF-M56c-{LISTEN,REPORT}.md` | Generated catalogue, song navigation, playing guide, file format, sources, listening index and evidence. |

## Checks and build evidence

* [make test](../../build/m56c/test-final.log) passed. [make ui-test](../../build/m56c/ui-verified.log) passed with dummy SDL, mock devices and PTYs. The bounds check covered 5,355 label layers with zero collisions or overflows. `make readme-update` and `make readme-check` matched the engine catalogue and checked 311 links. `git diff --check` passed.
* [make sanitize](../../build/m56c/sanitize-final.log) passed with ASan and UBSan in a separate build-local copy. Normal and sanitizer test runs used a local GCC driver caching engine objects by source, headers and compiler flags. Release builds used the standard scripts.
* [./build.sh](../../build/m56c/brick.log), [./build.sh desktop](../../build/m56c/desktop.log) and [make brick-bench-pack](../../build/m56c/pack.log) built with zero compiler warnings. [ELF inspection](../../build/m56c/elf.log) found GLIBC_2.29 at most on the AArch64 app and all six probes. The app needs SDL2, libm and libc. The new probe needs libm and libc. No new shared libraries. Extracted binaries matched the cross-builds. [Package tests](../../build/m56c/packages.log) verified the three ZIP trees, AArch64 payloads, launchers and upgrades.

### Screenshots

Each link opens the checked PNG in the local build. Recreate them with `make ui-test`.

| Screen | Normal | Small | Square |
|---|---|---|---|
| Timpani picker | [normal](../../build/struck-kettle-list.png) | [small](../../build/small-struck-kettle-list.png) | [square](../../build/square-struck-kettle-list.png) |
| Timpani | [normal](../../build/struck-kettle.png) | [small](../../build/small-struck-kettle.png) | [square](../../build/square-struck-kettle.png) |
| Timpani help | [normal](../../build/struck-kettle-help.png) | [small](../../build/small-struck-kettle-help.png) | [square](../../build/square-struck-kettle-help.png) |
| Piano picker | [normal](../../build/struck-hammer-list.png) | [small](../../build/small-struck-hammer-list.png) | [square](../../build/square-struck-hammer-list.png) |
| Piano | [normal](../../build/struck-hammer.png) | [small](../../build/small-struck-hammer.png) | [square](../../build/square-struck-hammer.png) |
| Piano help | [normal](../../build/struck-hammer-help.png) | [small](../../build/small-struck-hammer-help.png) | [square](../../build/square-struck-hammer-help.png) |
| Courses picker | [normal](../../build/struck-courses-list.png) | [small](../../build/small-struck-courses-list.png) | [square](../../build/square-struck-courses-list.png) |
| Courses | [normal](../../build/struck-courses.png) | [small](../../build/small-struck-courses.png) | [square](../../build/square-struck-courses.png) |
| Courses help | [normal](../../build/struck-courses-help.png) | [small](../../build/small-struck-courses-help.png) | [square](../../build/square-struck-courses-help.png) |
| Harp | [normal](../../build/struck-harp.png) | [small](../../build/small-struck-harp.png) | [square](../../build/square-struck-harp.png) |
| Harp help | [normal](../../build/struck-harp-help.png) | [small](../../build/small-struck-harp-help.png) | [square](../../build/square-struck-harp-help.png) |
| Organ | [normal](../../build/struck-organ.png) | [small](../../build/small-struck-organ.png) | [square](../../build/square-struck-organ.png) |
| Organ help | [normal](../../build/struck-organ-help.png) | [small](../../build/small-struck-organ-help.png) | [square](../../build/square-struck-organ-help.png) |
| Mallet bars | [normal](../../build/struck-bars.png) | [small](../../build/small-struck-bars.png) | [square](../../build/square-struck-bars.png) |
| Mallet bars help | [normal](../../build/struck-bars-help.png) | [small](../../build/small-struck-bars-help.png) | [square](../../build/square-struck-bars-help.png) |
| Bright Calls load | [normal](../../build/struck-load.png) | [small](../../build/small-struck-load.png) | [square](../../build/square-struck-load.png) |
| Bright Calls playback | [normal](../../build/struck-play.png) | [small](../../build/small-struck-play.png) | [square](../../build/square-struck-play.png) |

## Checks left for the Brick and owner

1. Extract the [bench pack](../../build/brick-bench.tar.gz) on a writable volume and run `./struck-budget-aarch64` from `brick-bench/` alongside the bow, wind, metal and standard budget probes. Which cases exceed 60 µs/voice? Check both Bright Calls scenes, the cut and a direct jump to B. Measure REC with monitor and VIEW off/on. Compare 1.76 ms mean, 2.55 ms p95 and the separate 2.55 ms reference maximum. Record every excursion, overrun past 5.333 ms, steal and REC drop. Check UI against 7–16%.
2. On speaker and headphones, does the tonic remain clear during both rolls and does the abrupt damper stop cleanly? Check soft versus hard mallets, Grand bass overlap, course beating, treble bars and the isolated 2′ stop.
3. Can the T8 change be heard under the tutti without masking the cello? Which Winter registration leaves the best space for the violin entrance? The two exposed studies and two full mixes keep that choice open.

No physical device, live audio, real capture, control feel, hardware UI percentage or subjective listening was tested. The built-in checks used no optional sound pack. Files under `build/` are local generated evidence.
