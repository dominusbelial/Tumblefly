<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M67c · Llanos extras

18 December 2026 · `tf-m67` from `59d93a7`

**Five new presets bring the built-in count to 231.** Start with the [12-second study](../../build/m67c/extras.wav) or load [extras.tfly](../../build/m67c/extras.tfly) in a spare user slot. The first six bars isolate each track before the ensemble enters. The study is separate from the factory library and the M67a exercises.

[Listening guide](TF-M67c-LISTEN.md) · [Nine WAVs and nine editable songs](../../build/m67c/listen.tar.gz) · [Take measurements](../../build/m67c/probes.tsv) · [Controls](../MANUAL.md#llanos-instruments) · [Brick benchmark pack](../../build/brick-bench.tar.gz)

## Instrument choices

I used written descriptions and tuning tables. All grids are original. No recording supplied notes, audio or model inputs. Pitch labels below use middle C = C4. The patches leave the song’s tuning alone. The exercises use equal temperament at A440.

- **Requinto and bandolín.** The [Colombian instrument catalogue, Bandolín and Requinto entries](https://www.fundacionbat.com.co/instrumentos.php?IDTipoInstrumento=4) identifies a Piedemonte bandolín as the small melodic tiple of Santander and Boyacá. It also describes an eight-string double cuatro and a ten-string requinto. [Regional accounts and the modern re-entrant tuning, figures 5–6](https://repository.udistrital.edu.co/server/api/core/bitstreams/c8fe9fea-8b20-4503-b465-1a7e5bd19251/content#page=49) distinguish several names, tunings and course counts. I chose the modern Colombian **12-wire requinto in C**. Four unison triples sound **D4 G4 B4 E4** (62 67 71 64), with the highest course second from the end. The [pitch table](https://gissimusic.com/herramientas/afinador/tiple-requinto) confirms the octaves. The [university summary](https://repository.unad.edu.co/bitstream/handle/10596/62384/adiazrodri.pdf?sequence=1#page=23) also lists the B♭ alternative C F A D. Use Requinto for that small-tiple sense of bandolín. Compare Mandolin for paired wires. Neither establishes a universal Llanos tuning.
- **Bandola Andina.** The [regional catalogue, Bandolina entry](https://www.fundacionbat.com.co/instrumentos.php?IDTipoInstrumento=4) records 14- and 16-string instruments in Meta. A [technical comparison](https://repository.udistrital.edu.co/server/api/core/bitstreams/b3f9da5f-6286-441e-9b72-7431d7872b41/content#page=9) discusses six double courses. I chose the [16-wire layout with explicit octaves](https://www.labella.com/product/bc100-bandola-de-colombia/). Low to high, **F♯3 B3 E4 A4 D5 G5** (54 59 64 69 74 79) have 2, 2, 3, 3, 3, 3 wires. Named shapes and live Keys use the top four. Custom takes all six. The engine infers the string count from pitch, so even a fretted bass course becomes a triple at E4. It cannot infer a player's exact fingering from a note alone.
- **Guitarra and guitarro.** For guitarra use [Classical Guitar](TF-M66-REPORT.md) with alternating 9 ms strums and every third stroke stopped. I found no basis for a separate clearly different patch. For guitarro accompaniment use [Tiple and its documented open courses](TF-M67a-REPORT.md#playing). The [regional survey and testimony, Annex 1](https://repository.udistrital.edu.co/server/api/core/bitstreams/c8fe9fea-8b20-4503-b465-1a7e5bd19251/content#page=128) supports this role but also records melodic uses of the name in Arauca. T6 switches between these two patches in the study.
- **Bandolón llanero.** That same [survey](https://repository.udistrital.edu.co/server/api/core/bitstreams/c8fe9fea-8b20-4503-b465-1a7e5bd19251/content#page=128) gives conflicting accounts of a melodic tiple, a requinto retuned like a bandola and instruments with eight or ten wires. The [historical account](https://www.bibliotecanacional.gov.co/es-co/colecciones/biblioteca-digital/CDM/acontratiempo/articulo?id=45) distinguishes it from the accompanying guitarro. I found no sufficiently consistent octave and wire assignment to ship a dedicated patch.
- **Bandola casanareña.** A [construction history and photograph, figure 10](https://repository.udistrital.edu.co/server/api/core/bitstreams/f33c6ed0-e5f4-401d-9b8e-d72b94d37bd8/content#page=21) distinguish a long-necked, four-string instrument with a tiple-like body from the short-necked pear-shaped bandola. Accounts of its construction differ and the tuning was left to players. I kept Bandola Llanera under its existing name and skipped a separate tuning.
- **Furruco.** The [membrane and central rod](https://www.fundacionbat.com.co/instrumentos.php?IDTipoInstrumento=4) and [friction technique](https://repositorio.unibague.edu.co/bitstream/20.500.12313/2343/4/Documento.pdf#page=108) informed the excitation. [Teaching notes](https://movil.colombiaaprende.edu.co/sites/default/files/files_public/aprenderencasa/secretos-para-contar/el-hombre-y-su-cultura.pdf#page=122) describe its bass role.
- **Carraca.** The [jawbone description](https://repositorio.unibague.edu.co/bitstream/20.500.12313/2343/4/Documento.pdf#page=65) supports the donkey jaw and loose teeth. A [regional entry](https://www.fundacionbat.com.co/instrumentos.php?IDDepartamento=85) also mentions cattle jaws. The [technique guide](https://www.carnegiehall.org/-/media/CarnegieHall/Files/PDFs/Education/Educators/Musical-Explorers/New-York-City/ME-NYC-Teacher-Guide-2020-2021-v3.pdf#page=83) describes both striking and scraping.
- **Tambora.** I used the [two-skin cylinder](https://repository.udistrital.edu.co/server/api/core/bitstreams/8a39e3ef-bb3d-4886-86f2-44c654231fff/content#page=54) and [head and wood articulation](https://repository.udistrital.edu.co/server/api/core/bitstreams/c278f0bb-3f8c-4062-92b2-b09034c401f2/content#page=85) as a general Colombian model. I found no fixed Llanos tuning for these three percussion instruments. The resonance frequencies, stroke rates and envelopes are synthesis choices.
- **Optional instruments.** [Cirrampla](https://www.radionacional.co/cultura/musica-llanera-la-cirrampla-instrument-ancestral) is a single string with the mouth as resonator. I found no reliable standard tuning and a plain Pluck would omit the mouth coupling. The [leaf reference](https://sired.udenar.edu.co/13785/1/9074.pdf#page=78) did not establish Llanos register or reed behaviour for hoja de limón. I left both out.

## Playing and implementation

**SOUND → Preset → Pluck** offers Requinto and Bandola Andina. In Advanced **PHRASE → Select + A → Strum** choose Open or a chord, try X, then A to write. Select **Track Keys → Strum** under All Settings for live shapes. Snap remains zero on factory sounds. The study gives the Andina answer Snap 65. Requinto keeps the guitar fret offsets and raises the three low courses an octave. New triples use opposed detuning around the written pitch. Tiple alone retains octave doubling.

**SOUND → Preset → Drums**, then **Menu → Keys**. Up, Left, A, X play 60, 62, 64, 66. Down, Right, B, Y play 61, 63, 65, 67. Other notes use the first stroke. Menu + Y shows help. Use Select to record during playback. The map takes one slot and leaves kits alone. No new Simple controls.

| Preset | First / second pad | Excitation |
|---|---|---|
| 228 Furruco | Rub / rub | GAT sets the stroke. Level increases pressure and the slip threshold. Rod strain builds against head motion, breaks away and reloads. Hand speed pulses and grip varies. Release stops the drive and lets the modes decay. |
| 229 Carraca | Strike / scrape | A knock sets off irregular tooth collisions. Holding the scrape repeats weaker contacts with jitter, nominally 10 + 0.32 × Level per second. The saturating response limits coincident impacts. |
| 230 Tambora | Head / aro | Two low resonances stand in for coupled heads with two higher partials. The wood uses a shorter, higher set and more stick noise. Use separate lanes for overlap. |

| Files | Changes |
|---|---|
| `src/engine/presets.h`, `presets.c`, `strum.c` | Append IDs 226–230, patches and physical shape tables. |
| `src/engine/engine.h`, `engine.c`, `sound.c`, `arrangement.c` | Course layouts, fixed gestures, voice-local excitation, shared four-mode rotation and outgoing fade state. |
| `src/engine/arpeggiator.c`, `vary.c`, `src/platform/queue.h` | Keep pad codes through tracker pitch processing, avoid octave expansion and pitched variation, dispatch Keys and MIDI. |
| `src/engine/song.c`, `src/ui/my_sounds.c` | Validate and round-trip patch extensions in songs, scenes and saved sounds. |
| `src/ui/editor.c`, `draw.c` | Keep common fields, skip octave shifts for fixed pads, add picker guidance, step labels, Keys hints and help. |
| `tools/levels.c`, `llanos_extras.c`, `Makefile` | Level targets, study and A/B grids, `make extras-listen`, bundled bench input. |
| `tests/llanos.c`, `llanos_budget.c`, `my_sounds.c`, `ui.c`, `screens.py` | Stems, timing, shapes, pad routing, storage, callback cases, picker fixtures and captures. |
| `README.md`, `docs/MANUAL.md`, both M67c reports | Catalogue, playing instructions, format, sources, listening and handoff. |

Rendering uses no new heap allocation or locks. The existing union holds the resonators. Desktop sizes remain 9,008 bytes per Voice, 412 per Instrument, 3,340,888 per Song and 9,272,224 per Engine.

## Compatibility

No file version change. `#tf-courses scene slot snap fret` accompanies the existing Courses record. Fret 3 selects Requinto, 4 Andina. `#tf-perc scene slot model` follows Noise and selects models 9–11 in table order. Scene −1 is the base bank. My Sounds uses `courses` and `perc` without scope. These separate tags keep older readers from rejecting unknown model or fret numbers. M67a plays the written chords with paired courses and the drums as Noise taps. It loses new layouts, their Snap and special percussion on resave. [All nine fallback exports](../../build/m67c/logs/fallback) matched M67a against this build with just those tags removed.

Built-ins 0–225 and kit positions are unchanged. As in M67a, the optional bank follows the built-ins, moving its transient array positions by five. Saved references resolve by sample slot. The distributed optional bank was unavailable. A synthetic 75-slot bank exercised populated lookup without using recordings.

- All 22 bundled songs, two test fixtures, eight generated BRICKSYNTH v1–8 exercises and 36 M67a grids matched in whole-song 24-bit export. **238/238 masters and stems** matched SHA-256. [Baseline](../../build/m67c/base/hashes) · [Candidate](../../build/m67c/current/hashes)
- With one additional all-pack exercise, **69/69** canonical saves matched. Float hashes also matched in both [absent](../../build/m67c/current/float-absent) and [synthetic](../../build/m67c/current/float-mock) runs, with 1,500 blocks each compared at 256 versus 19 + 237 frames. [Comparison script](../../build/m67c/check.sh) · [Result](../../build/m67c/logs/compat)
- The [M67a manifest](../../build/m67a/takes.sha256) matched its pre-change copy across 73 files. The [new manifest](../../build/m67c/takes.sha256) reproduced on two runs. PCM goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`.

## Levels and verification

`make test`, `make sanitize`, `make ui-test`, `make readme-check`, `make extras-listen`, `make brick-bench-pack`, `./build.sh` and `./build.sh desktop` all passed.

[Factory meter](../../build/m67c/logs/levels) at Level 100, volume 80, dry stereo, 800 ms hold in two seconds. C4 is the test note or first stroke. C♯4 selects the second stroke. Full and HP150 are maximum momentary LUFS over 400 ms windows. All 231 built-ins and eight kit patterns passed. The tolerance is ±1.5 LU, with HP150 ≥ −24 for bass duty and peak below 0 dBFS.

| ID and sound | Target | Full | HP150 | Peak dBFS |
|---|---:|---:|---:|---:|
| 226 Requinto | −18 | −18.10 | −19.26 | −6.99 |
| 227 Bandola Andina | −18 | −17.41 | −18.59 | −9.59 |
| 228 Furruco | −16 | −15.62 | −21.44 | −7.27 |
| 229 Carraca strike | −22 | −22.37 | −22.53 | −7.16 |
| 229 scrape | −22 | −21.80 | −22.00 | −11.23 |
| 230 Tambora head | −19 | −18.93 | −23.13 | −3.96 |
| 230 aro | −22 | −21.82 | −22.12 | −3.89 |

[Dry stem checks](../../build/m67c/logs/llanos) sweep Levels 40, 70 and 100. I used MIDI 62–84 and 54–91 as test windows, starting on the lowest open course and extending through the lead register. These are engineering probes, with no claim of physical upper limits. Requinto and Andina showed adjacent RMS changes up to 0.75 and 2.83 dB and peaks 0.436 and 0.374. Tests check returning pitch order, chord tones, wire phases, Snap threshold, pressure-dependent slip counts, scrape speed, held energy, release, deterministic block splits, all pad codes, transposition, invalid tags, scenes and My Sounds. A [100-repeat check per pad](../../build/m67c/logs/peak) peaked at 0.483 on Carraca and 0.658 on Tambora after taming the jaw strike and extending the drum decay.

The study at 180 BPM in 3/4 has 278 note starts, 14 peak lanes, −6.34 dBFS peak and −16.24 / −17.32 LUFS full / HP150. Each take saves, reloads and renders through the engine. The writer asserts finite levels, no steals and no master reduction. A separate [split-render probe](../../build/m67c/qa.c) rendered 12 seconds of each new song, varying the first split from 1 to 255 frames. All output samples and end-of-block stems matched, all enabled tracks sounded, and [ten additional scene fades](../../build/m67c/logs/qa) matched across the same splits.

- [Release tests](../../build/m67c/logs/test-final), [sanitizers](../../build/m67c/logs/sanitize-final) and [UI tests](../../build/m67c/logs/ui-repeat) use local engine-object caching keyed by compiler flags. The sanitizer run uses a separate source copy under this worktree. The first copy missed a credits file needed by the pack check. I restored it before rerunning. UI tests use dummy audio and video, fakes and virtual input. An interrupted UI repeat was rerun to completion. The controller walk reached all built-ins. No PCM or screen golden changed. The layout check covered 5,523 label layers with zero collisions or overflows. `make readme-check` verified the generated catalogue and 385 links.
- [Brick](../../build/m67c/logs/brick) and [desktop](../../build/m67c/logs/desktop) builds used `./build.sh` and `./build.sh desktop` without warnings. [ELF inspection](../../build/m67c/logs/elf) shows GLIBC 2.29 maximum and only SDL2, libm and libc on both. The AArch64 Llanos benchmark requires only libm and libc. [Pack build](../../build/m67c/logs/pack)
- [24 PNGs](../../build/m67c/screens.tar.gz) cover standard, small and square views. [Pluck picker](../../build/llanos-requinto.png) · [Drums picker](../../build/llanos-drums.png) · [Furruco](../../build/llanos-Furruco.png) and [help](../../build/llanos-Furruco-help.png) · [Carraca](../../build/llanos-Carraca.png) and [help](../../build/llanos-Carraca-help.png) · [Tambora](../../build/llanos-Tambora.png) and [help](../../build/llanos-Tambora-help.png)

## Desktop cost

Linux x86-64, CPU 7, 48 kHz, 256 frames. [Three paired runs](../../build/m67c/logs/stats) of `tests/budget.c` with identical flags, reversing order on the middle pair. Medians below. Each monitor state has six trials. No late blocks or drops in the paired VIEW checks. Host load varied. The four-tool result dipped 2.3%, the two heavy workloads were within 0.5%. Device impact is still open.

| Workload | 59d93a7 | Candidate |
|---|---:|---:|
| Four-tool fixture | 118.91× | 116.15× |
| Demo fixture | 132.40× | 132.88× |
| Eight-track worst + REC + monitor | 44.27× | 44.47× |
| Full FX + Motion + Granular 32 + REC + monitor | 26.50× | 26.48× |
| REC + monitor VIEW off, µs | 117.14 | 117.26 |
| REC + monitor VIEW on, µs | 116.66 | 117.27 |
| RimeFade VIEW on, mean / p95 / max µs | 51.95 / 78.72 / 367.56 | 52.94 / 79.78 / 387.11 |

[Before 1](../../build/m67c/logs/base1) · [2](../../build/m67c/logs/base2) · [3](../../build/m67c/logs/base3) · [After 1](../../build/m67c/logs/current1) · [2](../../build/m67c/logs/current2) · [3](../../build/m67c/logs/current3)

[211 Llanos cases](../../build/m67c/logs/bench), including held and X2 series at 1, 8, 16, 24 and 32 voices. Each stress row uses 750 blocks. The estimate per additional voice is the difference of the 32- and 1-voice means divided by 31. Times are µs per callback. These are desktop costs. The handheld executable measures the same cases.

| X2 case | 1 mean | 32 mean | 32 p95 | 32 max | Added voice |
|---|---:|---:|---:|---:|---:|
| Requinto | 10.71 | 137.91 | 143.93 | 292.87 | 4.10 |
| Requinto Snap 90 | 11.58 | 165.06 | 172.71 | 303.02 | 4.95 |
| Andina | 10.49 | 137.24 | 142.33 | 354.28 | 4.09 |
| Andina Snap 90 | 11.31 | 162.98 | 171.38 | 237.96 | 4.89 |
| Furruco | 8.62 | 79.11 | 84.39 | 213.62 | 2.27 |
| Carraca strike | 9.27 | 83.05 | 88.68 | 184.64 | 2.38 |
| Carraca scrape | 8.82 | 83.28 | 88.97 | 297.60 | 2.40 |
| Tambora head | 8.38 | 71.28 | 76.71 | 164.58 | 2.03 |
| Tambora aro | 8.42 | 71.71 | 77.02 | 193.37 | 2.04 |

No late blocks, drops or steals in this run. Across 3,000 callbacks the extras study measured **15.69 / 37.40 / 142.38 µs** mean / p95 / max, and **15.74 / 37.21 / 117.98 µs** with synthetic REC and VIEW.

## Brick handoff

Extract the archive and run `./llanos-budget-aarch64` from `brick-bench/` with both study paths intact. Compare the `extras` rows, the per-voice slopes for IDs 226–230 and the separate `./budget-aarch64` run against the device baseline. Check for missed 5.333 ms deadlines and drops, heavy REC mean near 1.76 ms, maximum near 2.55 ms and UI load around 7–16%.

Does the Furruco carry on the speaker under the head strokes? Can the player hear the change in scrape rate and the separate aro? Does the selected Requinto layout match the intended local bandolín, and should another documented tuning get its own shape table?

No handheld, hardware MIDI, live audio device or subjective listening was used. Music and timing on hardware remain unverified. Changes are in the supplied worktree, uncommitted.
