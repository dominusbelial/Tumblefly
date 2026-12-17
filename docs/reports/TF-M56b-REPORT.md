<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56b · Winds and brass

Worktree `tf-m56b`, baseline `ca10d51`. **14 new presets, three shared renderers, 48 listening studies.** Start with the [listening guide](TF-M56b-LISTEN.md), [pack](../../build/m56b/listen.tar.gz), [Bright Calls WAV](../../build/m56b/bright-calls.wav) and [editable scene A](../../build/m56b/bright-calls.tfly). The [Brick benchmark archive](../../build/brick-bench.tar.gz) includes the new sweep. Hardware timing and listening remain open.

## Design and controls

* `src/engine/engine.h`, `sound.c`, `engine.c` and `arrangement.c` share the existing orchestra payload, phase, previous pitch, body modes, link and pressure state. Wind state fits in the existing voice union. Instrument remains 408 bytes, Voice 8,968, Song 3,303,768 and Engine 9,232,248 on this desktop. A fade or offset join copies the active state, including the delay only for the jet. Each pitch consumes one lane. No locks, file operations or allocations were added to rendering.
* **Air jet** keeps a periodic sine jet, seeded breath and linear fractional round trip over a 512-sample buffer. Feedback is 0.58. A direct path preserves the fundamental. Register, Overblow, level and pressure set the octave mix, which rolls off before Nyquist. The jet uses the Pipe fallback with its original controls intact.
* **Reed** blends phase-aligned odd and full band-limited tables into a low-pass and two damped bore modes. Bore raises their centres from 210–960 and 620–2,770 Hz and narrows both bands. Reed changes edge and Air adds breath. Break 0 selects double reed. Clarinet gradually adds even harmonics from F4 to B4 using a smooth cubic curve. The contrabassoon uses the bassoon settings with Bore 6 instead of 26 and a lower filter. Low reeds and brass get extra weight below the first resonance.
* **Lip** reuses the reed source and modes. Bell moves the resonances and opens the high band with level. Bloom delays its rise. Settle controls the initial pitch dip and recovery. Natural and modern pairs use different settings. Enter sounding pitch, with no automatic restriction to natural partials.
* **Performance.** Attack Type is Tongued or Slurred, and Tongue sets pulse strength. Use two slots, GAT 7 then a slurred sixteenth. The one-tick overlap, paired offset lanes, serial and MIDI handoff follow M56a. Model, fallback type, first and fourth timbre fields must match. Ordinary joins crossfade sources and levels for 144 frames without restarting tongue or envelope. A nonzero Slide on linked brass instead requests a glide of 3 ms per unit. PITCH on continuation steps works separately. Repeated hits and missed joins attack afresh.
* **Expression.** The larger positive input from Keys left stick up or MODS → Bright is smoothed into intensity and a 5.5 Hz vibrato. Flute, oboe and horn default to ±8.6, ±7.6 and ±7.6 cents at full pressure. Clarinet stays centred. Vibrato 100 gives ±20 cents. `src/engine/vary.c` varies the edge control and Tongue while retaining the link fields.
* `src/engine/presets.c` and `presets.h` append IDs 189–202. **Winds** before Kit 808 keeps the nine recorders, flutes and reeds together and the kit range contiguous. The five lip presets follow the six existing **Brass** sounds. Concert Piccolo distinguishes the new jet from Lead → Piccolo. With optional content, LIP and PACK distinguish Trumpet and Trombone. Built-in IDs 0–188, kit order, optional sample slots and song files are unchanged.
* `src/ui/editor.c` and `draw.c` add model labels to the existing picker, conditional All Settings rows, hints and contextual help. No new Simple controls. **A + direction** edits, **Select + B** resets, **X** previews and **Y** shows help. Reset uses the selected factory sound or matches the remaining controls after reload. `README.md` and [the manual](../MANUAL.md#winds-and-brass) cover playing and editing.

## Format and old audio

`src/engine/song.c` retains versions 7/8, the eight-byte model payload and the original bow syntax. An important compatibility detail is that **the M56a and v0.10.0 readers reject unknown model IDs on the literal `#tf-orch` tag**. The new reader accepts IDs 2–4 on that tag. To let both earlier readers play the fallbacks, the writer uses this optional spelling for those IDs only.

```
#tf-orch-wind target instrument model attack p1 p2 tongue p4 p5 vibrato
```

Target −1 is the base, otherwise the current scene. A matching `#tf-sound` is required, including on Saw and Pulse. Attack 0/1 means tongued/slurred. Other controls run 0–100. All-zero payloads stay neutral. Duplicate, conflicting, out-of-range and mis-scoped records fail. The existing My Sounds `orch` record starts at model. An older song resave drops the unfamiliar comment. Older standalone sound readers skip the new sounds.

| Model | Fallback | p1 | p2 | p4 | p5 |
|---|---|---|---|---|---|
| 2 Jet | Pipe | Breath | Overblow | Register | Reserved zero |
| 3 Reed | Saw or Pulse | Bore | Reed | Break | Air |
| 4 Lip | Ensemble | Bell | Bloom | Settle | Slide |

* [Old](../../build/m56b/old.sha) and [new](../../build/m56b/new.sha) manifests matched across **121 whole-song 24-bit masters and stems**. The 23 inputs were all 13 shipped songs, both fixtures, BRICKSYNTH 1, 2 and 4 probes and five M56a studies generated by the baseline. SHA-256 of each manifest was `2b2b9526f4566180ce8f7adc23e7a51220705915750d64d2c2050099dd8b829b`. Canonical saves matched byte for byte. [Baseline](../../build/m56b/before-float.log) and [current](../../build/m56b/after-float.log) full-duration float hashes matched, including block-end dry stems, with 256 versus 19 + 237 frame splits. PCM goldens remained `c29d9a0b`, `d8ff59a9` and startup `63078316`.
* `tests/wind_fallback.sh` tested binaries built from local archives of M56a `c722271` and v0.10.0 `c63be3d`. Both matched the current reader with just the wind comments removed on [all 34 extended files](../../build/m56b/reader-final.log), including mixed bow and wind scene banks. Each comparison used a whole 24-bit render.
* `tests/wind.c` checks model bounds and unused fields, targets, duplicate comments, neutral and alternate syntax, scenes, Vary, fallback and individual control differences on dry stems. It exercises stick and Bright isolation, pitch depth, fresh and connected attacks, explicit slide and PITCH, register spectra and the score. `tests/bow.c` bounds its bow sweep at the new first wind ID. `tests/my_sounds.c` verifies every new standalone patch through save and rescan.

## Levels and listening

`tools/levels.c` adds C2 checks for Bassoon, Contrabassoon and Trombone even though they are filed by family. [Factory run](../../build/m56b/factory.tsv) passed 203 built-ins, nine paired amps and eight kits. The optional pack was absent. C4 was held for 0.8 s at level 100, track 80, dry. Full and HP150 are maximum momentary LUFS. The last columns measure [each semitone](../../build/m56b/wind-test.log) at level 80, 440 Hz reference, after 250 ms of settling. Fundamental is the minimum fraction of dry stem power in the expected fundamental. Step is the largest adjacent RMS change in dB.

| ID | Preset | Peak dBFS | Full | HP150 | Keys | Fundamental | Step |
|---:|---|---:|---:|---:|---|---:|---:|
| 189 | Sopranino Recorder | -15.37 | -18.07 | -19.18 | 77..103 | 0.910 | 0.10 |
| 190 | Alto Recorder | -16.21 | -17.96 | -19.17 | 65..91 | 0.985 | 0.03 |
| 191 | Traverso | -16.03 | -17.96 | -19.18 | 62..88 | 0.994 | 0.07 |
| 192 | Flute | -15.96 | -17.93 | -19.12 | 59..96 | 0.970 | 0.05 |
| 193 | Concert Piccolo | -14.83 | -18.07 | -19.12 | 74..108 | 0.858 | 0.22 |
| 194 | Oboe | -12.83 | -17.95 | -18.65 | 58..91 | 0.594 | 1.55 |
| 195 | Bassoon | -11.66 | -18.10 | -18.80 | 34..75 | 0.577 | 0.55 |
| 196 | Clarinet | -15.77 | -18.08 | -18.90 | 48..94 | 0.702 | 1.36 |
| 197 | Contrabassoon | -12.45 | -17.72 | -18.55 | 22..58 | 0.530 | 0.40 |
| 198 | Natural Trumpet | -13.73 | -18.00 | -18.69 | 53..86 | 0.626 | 0.49 |
| 199 | Natural Horn | -15.47 | -17.91 | -18.89 | 34..77 | 0.615 | 0.39 |
| 200 | Trumpet | -13.69 | -17.94 | -18.61 | 54..86 | 0.626 | 0.51 |
| 201 | Horn | -14.96 | -17.96 | -18.85 | 34..77 | 0.619 | 0.40 |
| 202 | Trombone | -14.83 | -18.07 | -18.87 | 40..72 | 0.622 | 0.43 |

C2 full / HP150 was −15.31 / −18.30 for Bassoon, −16.29 / −18.93 for Contrabassoon and −16.19 / −20.08 for Trombone. Worst settled oscillator error across the sweeps was 0.0005 cent. **Contrabassoon passed down to sounding B♭0** (MIDI 22). No range reduction. The dry stem test also bounds DC offset and checks weak versus strong second harmonic across the clarinet break. These measurements do not establish how clearly a speaker reproduces the low notes.

`tools/wind_listen.c` and `tools/wind_ranges.h` generate the 14 A/B pairs, 14 register, articulation and swell lines, five additional exercises and one score study. Each editable file is saved and reloaded before rendering. `make wind-listen` includes the guide, credits, [meter readings](../../build/m56b/probes.tsv) and hashes. All [96 files verified after extraction](../../build/m56b/extract.log). A sides use the plan's recipes. The natural calls use a reconstructed triad figure and contra adds a lower Reed bass example. No original probe audio was used. Compare at a low level first, especially bassoon A at −11.49 LUFS.

### Brandenburg study

`tools/bright_calls.h` and `CREDITS` record the hand reading of Bach-Gesellschaft XIX, Rust, Leipzig 1871, IMSLP 02040, printed p. 33 with continuation checked on p. 34 (PDF 3–4). Full PDF SHA-256 `ae3d2ca305f8cbc78f60ae98c3a586324f348f4cc55d8711278035352b0f1156`. No MIDI, recording or machine-readable score was imported.

* Scene A alone, row 00, chains 0–7, 72 ordinary phrases. Nine 4/4 bars include the lead-in with pickup on the last eighth. The cadence is on beat three of m. 8. I left out the lead into the solo and let the tutti chord speak for the quarter. The F tromba sounds a fourth above written. Trills start above, with alternating offsets 0/3 and one-tick overlaps. The long trill spans the tie across mm. 3–4.
* T1–4 natural trumpet, alto recorder, oboe, solo violin. T5 two ripieno violin lanes, T6 viola, T7 cello and violone an octave lower, T8 printed bass in unison on Harpsichord 8′. Editorial levels, pans and gates, Room send 16, quarter 104, F major, A415 Vallotti C. No built-in entry. The labelled lute repeat remains for M56c.
* The test checks the written event ledger against reloaded playback including rests, onset, key, slot, gate, track, lane and continuity, with a block shorter than one tick. **867 events, 996,924 music frames, 14 peak active lanes**, zero steals and zero limiter reduction. Masters and block-end stems agreed across split renders. The proof checks playback against the transcription. An independent human proof of the printed pitches remains open.
* [Whole 48 kHz 24-bit export](../../build/m56b/scene24.log) with eight stems, 1,188,924 frames including four seconds of tail. FFmpeg EBU R128 measured **−16.0 integrated LUFS, −6.4 dBTP**, [mono fold](../../build/m56b/mono.log) −16.1 LUFS with dual-mono compensation. The 23-second listening WAV has the same integrated loudness and peak.

## Desktop cost and A53 projection

Intel Core Ultra 9 285HX, GCC 15.2, O3, no math errno, FP contraction off. Two full pairs of `tests/budget.c` with simulated capture. Pair two ran in reverse order pinned to CPU 6. Other builds and tests overlapped. The demo label here is Prism Drift. Higher realtime multiples are faster.

| Measure | [Before](../../build/m56b/before.log) | [After](../../build/m56b/after.log) | [Before 2](../../build/m56b/before2.log) | [After 2](../../build/m56b/after2.log) |
|---|---:|---:|---:|---:|
| Owner four tools × realtime | 118.37 | 115.70 | 116.19 | 121.20 |
| Demo fixture × realtime | 133.91 | 128.30 | 123.90 | 133.06 |
| Eight heavy + REC + monitor × realtime | 45.66 | 44.62 | 44.72 | 43.47 |
| First VIEW on mean µs | 115.010 | 115.321 | 116.249 | 116.812 |
| Largest VIEW on/off maximum ms | 0.214 | 0.450 | 0.153 | 0.150 |
| Legacy Pipe ns/voice/sample | 10.03 | 10.63 | 9.79 | 10.15 |
| Legacy Ensemble ns/voice/sample | 13.22 | 13.77 | 13.23 | 13.24 |

The full runs showed a 2–3% throughput dip on the heavy case and some higher isolated Pipe costs. I repeated the first four trials of the same workload five times per build, alternating order on CPU 6 with the unrelated instrument and song sweeps omitted. [Repeat log](../../build/m56b/repeat.log) gives median heavy **44.58× → 44.62×**, VIEW on **116.464 → 116.344 µs**, VIEW off **116.598 → 116.396 µs**. No late blocks or drops in these VIEW runs. The small heavy-mix difference did not repeat consistently. Check Pipe and the mix on hardware.

`tests/voice_budget.h` factors the paired timing loop out of `tests/bow_budget.c`. `tests/wind_budget.c` runs all 14 presets static, five representative patches under stress and the complete opening with synthetic input, VIEW and REC. `Makefile` adds wind-test, wind-listen, wind-budget and wind-budget-aarch64, integrates tests and packages the sweep. Numbers below are the median of three **µs per voice per 256 frames at 48 kHz** after subtraction of the playing empty engine. Each isolated pass runs 750 blocks. The [bow sweep](../../build/m56b/bow-budget.log) also passed after moving the common timing code. The pressure case routes Bright. Restarts are X2. The moving pitch case uses PITCH. The contra starts at B♭0.

[CPU 6 sweep](../../build/m56b/paired.log) · [Unpinned sweep](../../build/m56b/wind-budget.log)

| Patch | Static | Slurred | Pressure | Restarts | Moving pitch | Release |
|---|---:|---:|---:|---:|---:|---:|
| Sopranino Recorder | 2.729 | — | — | — | — | — |
| Alto Recorder | 2.732 | 2.742 | 3.298 | 2.950 | 2.937 | 2.560 |
| Traverso | 2.735 | — | — | — | — | — |
| Flute | 2.739 | — | — | — | — | — |
| Concert Piccolo | 2.725 | — | — | — | — | — |
| Oboe | 3.266 | 3.192 | 3.844 | 3.349 | 3.302 | 2.938 |
| Bassoon | 3.142 | — | — | — | — | — |
| Clarinet | 3.150 | — | — | — | — | — |
| Contrabassoon | 3.203 | 3.237 | 3.825 | 3.326 | 3.266 | 3.085 |
| Natural Trumpet | 3.344 | 3.325 | 4.083 | 3.652 | 3.521 | 3.219 |
| Natural Horn | 3.359 | — | — | — | — | — |
| Trumpet | 3.315 | — | — | — | — | — |
| Horn | 3.358 | — | — | — | — | — |
| Trombone | 3.308 | 3.312 | 3.994 | 3.613 | 3.437 | 3.314 |

The table above uses 32 voices. Pressure across all five loads follows. A dash above marks a case covered by a representative of the family.

| Patch | 1 | 8 | 16 | 24 | 32 |
|---|---:|---:|---:|---:|---:|
| Alto Recorder | 3.550 | 3.333 | 3.313 | 3.327 | 3.298 |
| Oboe | 4.050 | 3.843 | 3.824 | 3.856 | 3.844 |
| Contrabassoon | 3.911 | 3.875 | 3.840 | 3.832 | 3.825 |
| Natural Trumpet | 4.212 | 4.015 | 4.008 | 3.998 | 4.083 |
| Trombone | 4.173 | 4.014 | 3.982 | 3.969 | 3.994 |

Across the 588 loaded runs on CPU 6 the largest callback p95 was 146.392 µs, maximum 338.735 µs, zero steals, late blocks or REC drops. Bright Calls ran for 4,000 blocks per pass, median whole mean 34.591 µs, largest p95 43.170 µs, maximum 56.339 µs. The unpinned scene median was 37.827 µs.

**Projection only.** At 32 voices, scaling the jet pressure case by the M55 Pipe ratio gives 3.298 × 39.42 / (9.79 × 0.256) ≈ 52 µs. Scaling the highest reed and lip pressure costs by the two-formant comparison with M55 Voice gives 3.844 and 4.083 × 42.29 / (13.00 × 0.256) ≈ 49 and 52 µs. These are near the 55 µs target. A different anchor matters. Using Ensemble for lip gives about 58 µs, and the one-voice jet estimate reaches 56 µs. Only the device sweep can establish compliance. For the score, even allowing **65 µs for each of 14 occupied lanes** and 450 µs for the rest gives **1.360 ms** against the 1.76 ms mean budget. That allowance does not bound an individual callback.

## Verification

* [make test](../../build/m56b/test-final.log) passed. [make sanitize](../../build/m56b/sanitize.log) passed with ASan and UBSan. Suites ran in isolated copies under build with a local compiler wrapper reusing engine objects by flag set. The sanitizer suite began before the final all-zero wind reader adjustment and added control checks. The [final wind test](../../build/m56b/asan-wind.log) and [listening generator](../../build/m56b/asan-pack.log) passed separately under both sanitizers. All 96 hashes and the meter TSV agreed with optimized output.
* [make ui-test](../../build/m56b/ui-final.log) passed using dummy SDL, fakes and virtual ports. `tests/ui.c` covers all controls, undo, redo and reset. `tests/screens.py` adds 21 hashes. Historical picker captures use their existing catalogue fixtures, with Winds enabled in the new captures and navigation tests. No old hashes changed. The bounds check found zero collisions or overflows across 5,301 label layers.
* `make readme-update` regenerated 203 presets in 19 categories and [make readme-check](../../build/m56b/readme.log) passed. `build/levels --check --kits` passed. [Brick](../../build/m56b/brick-final.log), [desktop](../../build/m56b/desktop-final.log) and [benchmark pack](../../build/m56b/pack-final.log) builds succeeded without compiler warnings. [ELF inspection](../../build/m56b/elf.log) showed AArch64 and maximum GLIBC_2.29 throughout. App dependencies remain SDL2, libm and libc. The new probe needs libm and libc. All five packaged probes matched their builds. [Inventory](../../build/m56b/pack-files.log)

| Screen | Normal | Small | Square |
|---|---|---|---|
| Winds | [PNG](../../build/wind-presets.png) | [PNG](../../build/small-wind-presets.png) | [PNG](../../build/square-wind-presets.png) |
| Brass | [PNG](../../build/wind-brass.png) | [PNG](../../build/small-wind-brass.png) | [PNG](../../build/square-wind-brass.png) |
| Air jet | [PNG](../../build/wind-jet.png) | [PNG](../../build/small-wind-jet.png) | [PNG](../../build/square-wind-jet.png) |
| Reed | [PNG](../../build/wind-reed.png) | [PNG](../../build/small-wind-reed.png) | [PNG](../../build/square-wind-reed.png) |
| Lip | [PNG](../../build/wind-lip.png) | [PNG](../../build/small-wind-lip.png) | [PNG](../../build/square-wind-lip.png) |
| Help | [PNG](../../build/wind-help.png) | [PNG](../../build/small-wind-help.png) | [PNG](../../build/square-wind-help.png) |
| Keys | [PNG](../../build/wind-keys.png) | [PNG](../../build/small-wind-keys.png) | [PNG](../../build/square-wind-keys.png) |

## Device pass

1. From the extracted writable `brick-bench/` directory run `./wind-budget-aarch64` alongside the existing budget, bow, metal and capacity probes. Check 55 µs per voice, 1.76 ms mean, 2.55 ms p95 and the separate 2.55 ms reference maximum. Record peaks against the 5.333 ms deadline, UI share against 7–16%, steals, drops and overruns. Pay particular attention to pressure, simultaneous restarts, the low register and the high trill.
2. On headphones and speaker, can recorder, oboe and trumpet be followed in the trio and tutti? Check the perceived octave of the piccolo, the clarinet transition in each direction, the soft horn answer, the bassoon gaps and whether the low contra remains identifiable on the speaker.
3. Verify physical pressure travel, slide timing and the scene cut. Keep the keyboard unison as the reference for the future labelled lute repeat.

No device was accessed, no physical controls or real audio endpoints were used, and no subjective listening or on-device CPU claims are made. Generated packs, screenshots and logs remain local under `build/`.
