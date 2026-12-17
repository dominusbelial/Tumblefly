<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M53 · Rock presets

Branch `tf-m53`, base `746c75f`. **Five Pluck/AMP pairs and 13 Kit Rock sounds** bring the built-in total to 171. All use the existing Pluck, Drum and track AMP settings. No changes to synthesis, the render path, the file format or device setup. I kept the five requested tones and left out the optional Fuzz and Blues.

**Start quietly.** [Listening ZIP](../../build/TF-M53-listening.zip) · [Play the 32-second rock excerpt](../../build/m53/rock.wav) · [Listening order](TF-M53-LISTEN.md) · [Groove](../../build/m53/groove.wav) · [Mono with low cut](../../build/m53/groove-mono150.wav) · [Kit alone](../../build/m53/kit.wav). The files are generated locally by `make rock-listen`. No real audio endpoint or handheld was used. Tone and balance still need owner listening.

## Play and edit

Load **KIT DEMO** and start at M in ARRANGE. M plays four bars of 4/4 at 120 BPM. The bass and Crunch follow E–G–A–E, Classic Lead answers, the hats give way to ride, and all six toms descend in the last bar. N gives each sound two bars alone in the order below. A separate scene lets T8 switch from crashes to Power Chord so each player has an independent insert. The full demo now runs 66 bars, 92.87 seconds plus release.

Choose **SOUND → Pluck** for guitar or **SOUND → Bass** for Bass Grit. On **FX → AMP → Preset**, tap **A** to browse or hold **A + left/right** to cycle. **A** accepts, **B** cancels. From Off, **A + right** on Drive loads the match for the track's main sound. **Select + B** on Preset resets to Off. Changing the instrument leaves the track amp alone.

| Sound and comparison | Pick / Palm | Drive / Tight Hz | Bass / Mid / Treble | Voicing / Presence | Cab / Output dB |
|---|---|---|---|---|---|
| Crunch [dry](../../build/m53/1-dry.wav) · [amp](../../build/m53/1-amp.wav) | 19 / 14 | 27 / 66 | 47 / 57 / 53 | 68 / 49 | Open Back / −9 |
| Classic Lead [dry](../../build/m53/2-dry.wav) · [amp](../../build/m53/2-amp.wav) | 14 / 0 | 61 / 82 | 45 / 60 / 55 | 73 / 62 | Closed 4×12 / −15 |
| Clean Chime [dry](../../build/m53/3-dry.wav) · [amp](../../build/m53/3-amp.wav) | 8 / 0 | 9 / 48 | 50 / 50 / 62 | 53 / 57 | Open Back / −1 |
| Power Chord [dry](../../build/m53/4-dry.wav) · [amp](../../build/m53/4-amp.wav) | 16 / 42 | 46 / 98 | 49 / 51 / 55 | 50 / 53 | Closed 4×12 / −11 |
| Bass Grit [dry](../../build/m53/5-dry.wav) · [amp](../../build/m53/5-amp.wav) | 20 / 12 | 19 / 30 | 57 / 57 / 51 | 61 / 43 | Closed 4×12 / −4 |

Crunch moves from soft to hard chords. Classic Lead uses damping 8 and sustain 97. At 600–700 ms its amplified C4 measures **6.32 dB above Crunch**. Its solo includes a two-semitone slide and held E5. Clean Chime spreads overlapping notes, Power Chord damps low fifths and Bass Grit reaches E1. The maximum dry pitch error over nine patches at MIDI 33, 35, 38, 40 and 88 was 0.0635 cents. The test also checks live bends.

### Kit Rock

The first five browser positions stay aligned across kits. From any later hit, moving to another kit starts at its kick. M uses C4 and the existing multi-track pad layout.

| Track and pads | Sound and treatment |
|---|---|
| T1 1–2 | Natural Kick on both feet. Trigger 0, Click 12 and Length 49, compared with 72, 63 and 12 on Twin kick. |
| T2 1 | Rock Snare uses Body 63, Length 78, Rimshot 83 and Trigger 0. The longer shell decay supplies the space with no send. |
| T2 2–7 | Six new Rock toms, 8 through 18. Same tuning ladder as M52a. Each adds 12 Length points, lowers the cutoff and click and raises Body. |
| T3 1–2, 4 | Rock Pedal and Rock Open share choke group 1. Bright Ride uses bow, Brightness 71 and Length 82, up from 26 and 56 on Dark bow. |
| T8 1–2 | Bright Crash 1 and 2 ring independently. Size 32/63, Brightness 85/74, Length 78/90. |
| T4–T6 | Bass Grit centred, Crunch and Classic Lead panned −22/+22. In N, T7 plays Clean Chime and T8 plays Power Chord. |

In [one-second C4 probes](../../build/m53/hits.log), the share of energy remaining after 100 ms rose by 11.46 dB for Natural Kick versus Twin kick, 4.08 dB for Rock Snare versus Alloy 14 and 2.22–4.18 dB across the toms. Against Mist crash, Dusk crash and Dark bow respectively, the new plates gained 1.79, 1.82 and 3.19 dB in relative 4 kHz high-passed energy. All three also retained a greater share of energy after 400 ms.

## Levels and listening checks

[Built-ins](../../build/m53/builtin.tsv) · [With CC0 bank](../../build/m53/levels.tsv) · [Phrase meters](../../build/m53/probes.tsv) · [Stem peaks](../../build/m53/stems.log). The 171 built-ins, 195 with the pack, nine amp pairs and eight or nine kit patterns passed. The M48a probe uses velocity 100, volume 80, no sends and maximum 400 ms K-weighted loudness. Targets allow ±1.5 LU. HP150 must reach −24 for bass and kick. Each row below is a single dry note unless marked AMP or pattern.

| Sound | Target | LUFS | HP150 | Peak dBFS |
|---|---:|---:|---:|---:|
| Crunch AMP | -18 | -17.54 | -18.46 | -10.78 |
| Crunch | -18 | -17.83 | -18.79 | -10.83 |
| Classic Lead AMP | -18 | -17.96 | -18.74 | -13.77 |
| Classic Lead | -18 | -17.63 | -18.54 | -12.73 |
| Clean Chime AMP | -18 | -18.05 | -18.86 | -9.62 |
| Clean Chime | -18 | -17.59 | -18.39 | -11.45 |
| Power Chord AMP | -18 | -17.68 | -18.63 | -12.05 |
| Power Chord | -18 | -17.50 | -18.47 | -7.82 |
| Bass Grit AMP | -16 | -15.54 | -20.60 | -7.85 |
| Bass Grit | -16 | -15.99 | -21.21 | -6.80 |
| Natural Kick | -16 | -16.10 | -22.12 | -6.61 |
| Rock Snare | -19 | -19.04 | -19.71 | -5.54 |
| Rock Pedal | -24 | -23.88 | -23.91 | -4.08 |
| Rock 12 | -19 | -18.69 | -20.85 | -7.07 |
| Bright Crash 1 | -22 | -22.05 | -22.09 | -15.43 |
| Rock Open | -22 | -22.00 | -22.04 | -10.19 |
| Rock 8 | -19 | -18.83 | -19.94 | -7.24 |
| Rock 10 | -19 | -18.73 | -20.30 | -7.24 |
| Rock 14 | -19 | -18.72 | -21.61 | -7.37 |
| Rock 16 | -19 | -18.92 | -22.95 | -7.55 |
| Rock 18 | -19 | -19.40 | -24.93 | -7.44 |
| Bright Crash 2 | -22 | -22.07 | -22.12 | -15.89 |
| Bright Ride | -24 | -23.97 | -24.03 | -10.73 |
| Kit Rock pattern | -15 | -14.24 | -17.34 | -3.52 |

The pattern uses the original Sounds T3 notes and velocities, including the open hat and tom fill. The loudest four-note audition among the additions peaked at .6252 dry (Rock Pedal) and .4442 amplified (Bass Grit). The highest dry peak overall remained Twin kick at .7458. A separate [E1 check](../../build/m53/tone.log) measured HP150 −24.00 dry and −23.02 amplified, a narrow margin compared with the standard C2 gate. HP150 approximates a small speaker.

The four-bar groove peaked at −1.19 dBFS and reached −10.69 LUFS momentary maximum with 134 starts. The isolated kit had 58 starts, −2.30 dBFS peak and −14.98 LUFS. Seven active stems peaked between .161 and .454. The listening pairs use attenuation to −25 LUFS momentary maximum. The song itself retains engine levels. All 21 WAVs passed [format, signal and duration checks](../../build/m53/check.log) and [repeat SHA-256 comparison](../../build/m53/waves.log).

## Compatibility and verification

- The writer still emits TUMBLEFLY 7 for KIT DEMO. Existing patch, piece and amp values travel with the song. The original 153 built-in IDs and first four amp entries are unchanged. Optional samples retain their slots. DEMO stays the startup song.
- Compared `746c75f` and this build on the ten original songs including the original KIT DEMO, both fixtures and generated BRICKSYNTH 1–8. All 20 canonical saves, 20 whole stereo 24-bit exports with tails and 72 enabled-track stems matched byte for byte. [Baseline hashes](../../build/m53/before.sha256) · [Candidate hashes](../../build/m53/after.sha256). Float hashes matched with blocks cycling from 1 to 257 frames. [Driver](../../build/m53/compat.c) · [Baseline](../../build/m53/old.log) · [Candidate](../../build/m53/new.log).
- The intentionally extended KIT DEMO preserves all **3,113,891** musical frames of A–L in the master and eight stems, checked against the old export. M now follows L in place of the old ending tail. Regeneration matches the shipped bytes. Loading, saving and reloading matches the complete Song. Playback checks 256 versus 19 + 237 frames, a forced fade, signal on each intended stem, solo order, finiteness and zero steals.
- [make test](../../build/m53/test.log) passed, including both tutorials' generation checks and startup PCM `63078316`. [Final metal-test, levels and listening targets](../../build/m53/final-check.log) passed. The original metal listening set still validates all 135 WAVs.
- [make sanitize](../../build/m53/sanitize.log) passed with ASan and UBSan in a worktree-local copy using GCC objects cached per flag set. [Sanitized metal-test](../../build/m53/metal-san.log) and the final built-in level check passed separately.
- [make ui-test](../../build/m53/ui.log) passed with dummy SDL, 4,912 label layers and zero collisions or overflows. All existing hashes are intact. For the original category and delete-dialog screenshots a test-only linker wrapper reproduces the previous catalog. Separate current captures and hashes check the additional row, including the 20-category view with pack, instruments and user sounds. Navigation exercises the full bank.
- [./build.sh](../../build/m53/arm.log) and [./build.sh desktop](../../build/m53/desktop.log) passed with zero compiler warnings. [ELF inspection](../../build/m53/abi.log) shows AArch64 and x86-64, highest glibc 2.29 and only SDL2, libc and libm. [make packages](../../build/m53/packages.log) passed all three layouts and launcher and upgrade tests with ShellCheck unpacked locally.

| Screen | Normal | Small | Square |
|---|---|---|---|
| AMP list | [PNG](../../build/rock-amps.png) | [PNG](../../build/small-rock-amps.png) | [PNG](../../build/square-rock-amps.png) |
| Kit Rock | [PNG](../../build/rock-kit.png) | [PNG](../../build/small-rock-kit.png) | [PNG](../../build/square-rock-kit.png) |
| Kit Rock scrolled | [PNG](../../build/rock-plates.png) | [PNG](../../build/small-rock-plates.png) | [PNG](../../build/square-rock-plates.png) |

## Desktop budget

Intel Core Ultra 9 285HX, GCC 15.2, C11, `-O3 -fno-math-errno -ffp-contract=off`. [tests/budget.c](../../tests/budget.c) used 48 kHz, 256 frames, synthetic input, identical factory bank and no optional pack. Each pair ran concurrently on separate cores. The second pair swapped cores 5 and 6. Each VIEW figure averages the two passes in that run. Maxima are the larger of the two. [Base 1](../../build/m53/baseline1.log) · [M53 1](../../build/m53/candidate1.log) · [Base 2](../../build/m53/baseline2.log) · [M53 2](../../build/m53/candidate2.log).

| Workload | Base 1 | M53 1 | Base 2 | M53 2 |
|---|---:|---:|---:|---:|
| Eight heavy tracks + REC + monitor | 35.24× | 37.23× | 38.39× | 38.39× |
| With eight live layers | 36.88× | 36.82× | 37.40× | 37.41× |
| VIEW off mean / worst µs | 136.97 / 160 | 136.88 / 257 | 134.70 / 602 | 134.75 / 473 |
| VIEW on mean / worst µs | 136.61 / 264 | 136.69 / 270 | 133.76 / 369 | 133.55 / 456 |
| Slip Angle VIEW on mean µs | 45.52 | 45.54 | 43.63 | 43.84 |
| Low Water VIEW on mean µs | 32.19 | 32.16 | 30.92 | 31.11 |

No late blocks or recording drops in either pair. The heavy VIEW-on means differ by at most 0.21 µs. An earlier pair run at different times on core 2 was inconsistent. [Base](../../build/m53/before.log) ran at 44.81×, [M53](../../build/m53/after.log) at 19.33× with three blocks past the 5.33 ms deadline, one each in the heavy, Slip Angle and Low Water VIEW-on passes. The worst was 7.18 ms. The timing logs cannot establish the cause. The regular release suite and both simultaneous comparisons did not reproduce these misses.

[Scene and stress benchmark](../../build/m53/rock-budget.log) includes VIEW, REC and monitor. M with three amps peaked at 11 sequenced voices and took 76.28 µs mean, 90.43 p95, 137.61 worst. N had five inserts configured with one player at a time, six peak voices, 22.64 µs mean, 30.41 p95 and 88.63 worst. No steals, late blocks or recording drops in the demo or stress cases.

## File map

- `src/engine/presets.h`, `presets.c` append the patches, articulations, Kit Rock group and sound-to-amp lookup. `engine.h` and `amp.c` expand only the preset count and table.
- `src/ui/editor.c` handles the wider cycle, picker, main-patch match and leaving the long kit safely. `src/ui/draw.c` and `small.h` render the existing FX picker with drive and cab labels. The kit list fits both crash names and shows hat grouping.
- `tools/kitdemo.c` and `app/songs/kit-demo.tfly` add scenes M and N. `tools/levels.c` checks the added categories and wet bass floor. `tools/metal_listen.c` reuses the meters and stem writer for the reloaded demo. `Makefile` adds `rock-listen` and the test fixture wrapper.
- `tests/metal.c` checks presets, pad assignments, scene playback, the solo order and lead sustain. `tests/metal_budget.c` measures the longer arrangement and counts enabled inserts. `tests/ui.c` and `tests/screens.py` cover browsing, selection, reset, matching, screenshots and unchanged goldens.
- `README.md` lists the sounds, controls, pad layout and contrast with the metal settings. `docs/reports/TF-M52a-LISTEN.md` points past L to `TF-M53-LISTEN.md`, which is copied beside the WAVs.

## Device and listening questions

- Does E1 keep its weight on headphones and enough attack beside Natural Kick on the Brick speaker? Compare the mono fold and T1/T4 stems.
- Can the listener distinguish the soft and hard Crunch attacks, hear the held lead over the ride, and pick out both crash sizes without fatigue?
- Check the real callback maximum against 2.55 ms, overruns, REC drops and UI cost during L → M → N with VIEW and monitoring. Desktop timings and the speaker proxy leave these checks open.
