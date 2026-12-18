<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M61 · Rameau Prelude

[Song](../../app/songs/rameau.tfly) · [Stereo WAV](../../build/m61/rameau.wav) · [Listening guide and stems](TF-M61-LISTEN.md) · [Manual](../MANUAL.md#rameau-prelude)

**RAMEAU PRELUDE** plays Jean-Philippe Rameau’s complete 1706 A minor Prélude once, in 1:45.200 including the release. The last free chord rings across the start of 12/8. Peak occupancy was nine voices, with zero steals and zero limiter reduction. The 24-bit master measured **−16.2 LUFS, 4.2 LU LRA and −2.7 dBTP**.

In **Menu → Load Song**, go **Right** once from WINTER, nine times from slot 16 or **Left** seven times from DEMO. Press **A** twice and **Start**. With **Menu → System → Captions** on, tap **L** from PLAY for the two-line cues in VIEW. Save edits to a numbered slot. These picker distances apply to the `tf-m61` branch based on `09f1620`. Recheck them when merging the other keyboard songs.

## Source and second reading

I transcribed the notes by hand from the public-domain first edition of *Premier livre de pièces de clavecin*, Paris, l’Auteur, Roussel, Foucaut, 1706, no. 1, RCT 1.01. The [BnF scan](https://gallica.bnf.fr/ark:/12148/btv1b55008221g) is Gallica btv1b55008221g. The [colour PDF, IMSLP 348040](https://vmirror.imslp.org/files/imglnks/usimg/3/39/IMSLP348040-PMLP18869-Rameau_-_Premier_Livre_%28Colour%29.pdf) has 31 pages. The title is PDF page 9, the music printed pages 1–2 (PDF 10–11), and the ornament examples printed page 12 (PDF 21). [CREDITS](../../CREDITS) records the edition, links and PDF SHA-256 `3112eb020bd3116673277921a0488458a40886d3f9476a1de74c002d82f2e57d`. No MIDI, recording, modern edition or digital score supplied notes.

The [proof directory](../../build/m61/proof/) holds the PDF, enlarged systems and two scratch readings. I wrote [the first](../../build/m61/proof/first.txt) in pitch names, then read [the second](../../build/m61/proof/second.txt) from fresh renders by counting staff steps from the bottom line without looking up the first entries. I worked back through the systems on page 2 and checked the first measured bar separately. I compared the readings and revisited disagreements at higher magnification. Both passes are mine. The second checks pitch placement independently. I checked rhythm, ties and voice assignment visually and counted each measured voice in code. There was no second human proofreader or second complete duration encoding.

The shorthand has omissions, slips and different ordering of simultaneous heads. [Reconciliation notes](../../build/m61/proof/corrections.txt) and the [final score table](../../tools/rameau.inc) give the decisions. The most consequential corrections were these.

| Place | Reading after comparison |
| --- | --- |
| Page 1, systems 1–2 | Tie repeated A endpoints. Read B4 in the descending run, E3 under B3 and D4, then A3–B3–G3 in the answer. |
| Systems 3–4 | D♯4 at the start of system 3, D♯5 after C♯5 and F5 above D3. Recount from the new G clef to A5 and B5. Distinguish D♯5 against F♯3 from D5 over E3 and G♯3. |
| Measured bars 1–8 | Tie the high A into bar 1. Separate shared stems in 3–4. Follow the third-line C clef in 5–8, keeping A under B in 7 and D♯ and C♯ in 8. |
| 9–16 | Read the two bass figures in 9 alike. The last sharp in 11 belongs to F5. Carry F♯5 in 13. Rejoin bar 14 across systems. The high bass notes in 15–16 are E4 and D4. |
| 17–24 | Follow the descending sequence through the F♯4 in 17. Read the two B4–E5–C5–E5 groups alike and the displaced bass sharp in 22 as G♯. Include B3 with the second E3 of 24. |
| 25–27 | Follow the mid-bar C clef in 25 and the low F clef in 26. The upper run reaches D3. Close with A1, C2, E2, A2 under C3, E3, A3. |

For another reading, scrutinize the short ledger lines and ends of overlapping arcs on page 1, system 2, the high F before the G clef, and the tiny approach notes in system 4. On page 2 check the shared beams and ties in 3–8, repeated ledger notes and carried accidentals in 12–16, the offset sharp in 22 and the final clef changes. I interpreted the dots at the change of meter as a division and played through once. I found no matching end repeat. The ledger tests below establish what the transcription plays. They cannot resolve ambiguous engraving.

## From print to performance

[tools/rameau.inc](../../tools/rameau.inc) keeps 22 free gestures in reading order. Each column can hold both staves, separated by `/`. White heads are the default, `:` marks black heads, `?` small notes, `[]` arcs, `=` repeated tied endpoints, and parentheses, `~` and `^` ornament and spread signs. The measured table has 27 bars with independent upper, lower and extra voices. Each pitch or rest advances an eighth, each dash continues it and each line must total 12. Sharps are explicit on the heads where they apply. There are 640 head entries, 603 notes after joining ties and 683 attacks after ornamentation.

[tools/rameau_play.inc](../../tools/rameau_play.inc) assigns a gap to each free column, a hold to each head and delays within chords. The first five columns, for example, advance by 12, 8, 6, 7 and 23 ticks while the first A lasts 53 ticks including its turn. The keys accumulate and the harmony has room to settle. I treated arcs over broken chords as directions to sustain, gave beamed runs shorter gaps, and let the last notes of figures broaden. The gaps include breaths. The exact holds, overlaps, pauses and rubato are editorial and deterministic. The distinction between sustained and moving figures draws on [French prelude slurring practice](https://publish.iupress.indiana.edu/read/jean-henry-d-anglebert-and-the-seventeenth-century-clavecin-school/section/0bee1e78-8efc-4d77-a941-67609b66f9a0) and [d’Anglebert’s mixed notation](https://www.musicandpractice.org/volume-5/transcribing-couperins-preludes-a-la-danglebert/).

The [table on page 12](../../build/m61/proof/table-21.png) supplies the patterns. A pincé alternates main and lower twice and settles on the main note. A port de voix leans up from below and can precede the pincé. The cadence (tremblement) begins above, alternates for six attacks and ends on the written note. The appuyée lengthens the first upper note. I used the two directions of arpègement and treated the small descending approaches in system 4 as coulés by convention. The table has no separate coulé example. The performance file anchors turns by gesture and head, or by measured bar and eighth. Auxiliary intervals, speeds and preparation lengths are editorial.

| Scene and row | Start | Score and registration | Cues |
| --- | ---: | --- | ---: |
| A · 00 | 0:00.000 | Free opening, two 8′ choirs. Thirteen 4/4 bars at 100 BPM store the 25 ms ticks. | 4 |
| B · 01 | 0:31.200 | Last free chord on both choirs, followed by bars 1–8 on one 8′. | 3 |
| C · 02 | 0:53.700 | Bars 9–18, single 8′, moving bass and high treble. | 2 |
| D · 03 | 1:18.700 | Bars 19–27, single 8′ through the final seven keys. | 3 |

B keeps the last free chord and the first measured bars in a single scene to preserve ties across the double bar. At B ticks 0 and 2 the bass plays the octave. The upper hand rolls down at ticks 4, 7, 10 and 13. Bar 1 starts at tick 144 (0:33.700). A5 lasts through tick 156 and both bass As to tick 432. The ordinary measured attacks use 12 ticks per eighth at quarter = 144, or dotted quarter = 96. I released ordinary unornamented measured notes one tick early for separation, with full values at the close.

Slots 00–01 give the free harmonies resonance, with −3 dB trim on the join. Slots 02–03 give the measured lines a clearer attack. The first mix peaked at about −0.4 dBTP at 1:38.700. Slots 04–05 copy the single 8′ with −5 dB trim for that chord alone, preserving all seven simultaneous attacks. Each staff has six lanes. The generator chooses the longest unused available lane and rejects key overlaps, occupied cells and notes running past a cut.

I chose the existing **Vallotti, reference C, A415** for the contrast between the C–E third (about 392 cents) and the brighter E–G♯ dominant third (about 404 cents). The tuning and pitch are performance choices. A French *tempérament ordinaire* with purer thirds in common keys could suit this music better and merits a listening comparison. [French tuning practice](https://www.simpk.de/forschung/publikationen/online-publikationen/mark-lindley-valuable-nuances-of-tuning-for-bachs-wtc-i/6-the-french-background.html) and [Rameau’s later 1726 description](https://www.hpschd.nu/tech/tmp/rameau.html) leave the precise 1706 tuning open. No new temperament was added.

## Files, format and controls

- [tools/rameau.c](../../tools/rameau.c) reads the two tables, realizes ornaments and ties, assigns lanes and writes the song and [attack ledger](../../build/rameau.events). The offline generator also places 12 captions about the sound, clock and editor locations.
- [app/songs/rameau.tfly](../../app/songs/rameau.tfly) uses TUMBLEFLY 7, 112 ordinary phrases, eight chains, four sequence rows and four scenes with sound recall, Cut transitions and End Stop. The existing keyboard, well temperament and caption records suffice. No changes to the loader, audio engine, defaults, startup demo or render path.
- [src/ui/ui.h](../../src/ui/ui.h) appends factory ID 31 and maps the group after BACH WTC in picker order. Existing song IDs stay fixed. [editor.c](../../src/ui/editor.c) resolves the load path and [draw.c](../../src/ui/draw.c) fits the full label and scroll position. The picker, buttons and help are unchanged.
- [build.sh](../../build.sh) and [tools/package.py](../../tools/package.py) install the song. The [Makefile](../../Makefile) adds the regression, listening and A53 targets, UI fixture, cleanup and benchmark archive entries.
- [tests/rameau.c](../../tests/rameau.c) checks playback and times the song. [tools/rameau_listen.sh](../../tools/rameau_listen.sh) compares two exports and meters the master. [tests/ui.c](../../tests/ui.c) and [tests/screens.py](../../tests/screens.py) cover navigation, load, playback, captions and captures.
- [README](../../README.md#songs) adds the song table entry and playing notes. The [manual](../MANUAL.md#rameau-prelude), [tutorial](../TUTORIAL.md), credits and listening guide cover playing, menu distances, source and editorial choices.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test-final.log) | Passed, including `rameau-test`, existing audio goldens and Vary checks on the new song. |
| [make sanitize](../../build/san-final.log) | Passed on rerun with ASan and UBSan. The first run was interrupted. |
| [make ui-test](../../build/ui-redo.log) | Passed with dummy SDL drivers and test endpoints. Existing screenshot hashes unchanged. The factory song remained byte-identical. |
| [make readme-check](../../build/readme.log) | Passed. 326 local links, 253 anchors, 18 song files including two fixtures. |
| [make rameau-listen](../../build/listen-final.log) | Passed, including byte comparisons of the regenerated song, canonical save, two masters and both pairs of stems. |
| [./build.sh](../../build/a53.log) and [./build.sh desktop](../../build/desktop.log) | Passed with zero compiler warnings. Both installed the exact song and credits. |
| [make brick-bench-pack](../../build/pack.log) | Passed. Extracted song and benchmark match their inputs byte for byte. |
| [Package checks](../../build/packages.log) | `python3 tools/package.py` and `python3 tests/packages.py` passed all three archive layouts, launchers and upgrades. |

The full test runs used four make jobs and a local GCC wrapper to reuse unchanged engine objects within each flag set. The sanitizer tree was isolated in `build/san` with separate ASan/UBSan objects. The standalone listening target and both app builds compiled directly. `readelf` reports GLIBC **2.29** as the highest required version for both AArch64 executables. The app needs only libSDL2-2.0.so.0, libm.so.6 and libc.so.6. The probe needs libm and libc.

The ledger records scene, local tick, track, lane, pitch, instrument, gate and score location. The test computes sample positions from the clock, steps through each first sample and checks simultaneous voice dispatch, pitch, gate, level, registration and serial counts, including silence between attacks. It checks each scene from a direct start and the entire arrangement through Stop. Independent expectations cover the opening pincé and the six attacks and release times across the double bar. Scene totals were 250, 115, 177 and 141. There were 256 free and 427 measured attacks, 454 on T1 and 229 on T2, with 220 nonzero offsets.

The [meter log](../../build/m61/meter.log) uses FFmpeg EBU R128 with true peak enabled. Each stereo export is 5,049,600 frames at 48 kHz and 24 bits, comprising 4,857,600 music frames and four seconds of tail. FFprobe checked the format and exact length on all three files. [T1](../../build/m61/meter-T1.log) measured −17.8 LUFS and −5.4 dBTP, [T2](../../build/m61/meter-T2.log) −20.4 LUFS and −5.8 dBTP. The [SHA-256 list](../../build/m61/takes.sha256) includes both stems and master `9b3ffb819a03b6a9376432a066beba48ef3c6489aaf2a8f3b3c579dc6f271d0f`.

**Backward compatibility.** I rendered all 15 previous built-ins including DEMO, both test fixtures and four constructed single-note BRICKSYNTH 1–4 files with the baseline binary and with the updated desktop build. I used the same app data, `--whole --bits 24 --stems`. All **114** master and stem files compared equal. The [before](../../build/old.sha) and [after](../../build/new.sha) manifests have SHA-256 `431dd5ee53d3cfffab0e88c3e97c92e8feb2daf089bb05a0317429cae213e238`. The legacy coverage consists of those probes and repository tests. I had no external user song archive.

### Screenshots

| Size | Load Song | PLAY | VIEW |
| --- | --- | --- | --- |
| 1024 × 768 | [Picker](../../build/rameau-load.png) | [Playing](../../build/rameau-play.png) | [Cues](../../build/rameau-view.png) |
| 640 × 480 | [Picker](../../build/small-rameau-load.png) | [Playing](../../build/small-rameau-play.png) | [Cues](../../build/small-rameau-view.png) |
| 720 × 720 | [Picker](../../build/square-rameau-load.png) | [Playing](../../build/square-rameau-play.png) | [Cues](../../build/square-rameau-view.png) |

## Performance

[tests/budget.c](../../tests/budget.c) ran on desktop at `-O3 -fno-math-errno -ffp-contract=off`. The two VIEW rows use the first off/on pair. Worst and Motion rows show multiples of real time for 20 seconds of music.

| Workload | [Before](../../build/before.log) | [After](../../build/after.log) | [Repeat](../../build/repeat.log) |
| --- | ---: | ---: | ---: |
| Owner four tools | 115.63× | 100.92× | 108.61× |
| DEMO | 125.21× | 114.73× | 113.09× |
| Eight tracks, REC + monitor, VIEW off, mean / max µs | 118.3 / 844 | 127.0 / 677 | 129.2 / 738 |
| Same, VIEW on, mean / max µs | 117.5 / 187 | 124.5 / 317 | 129.6 / 291 |
| Eight-track worst + REC + monitor | 44.65× | 41.75× | 40.59× |
| Full FX + Motion + Granular, 32 voices, same load | 26.68× | 24.78× | 24.37× |
| RimeFade VIEW on, mean / p95 µs | 53.17 / 80.12 | 53.83 / 80.91 | 55.67 / 84.12 |

Both later runs were slower on average. The benchmark executables compared byte-identically, SHA-256 `be317043010af0b4aba7928e553ae4a357c7dca769c6072624788349cf5aebdb`. The host was shared with other checks. These measurements show run-to-run variability with unchanged DSP. There were zero late callbacks or drops in the REC and VIEW probes.

### Rameau by scene

The [song benchmark](../../tests/rameau.c) times 256-frame calls at 48 kHz. The [desktop run](../../build/listen.log) had zero late calls in 18,975 blocks. Peak counts include release stages sampled at block ends.

| Scene | Blocks | Peak voices | Desktop mean / p95 / max µs | Estimated A53 mean / p95 ms |
| --- | ---: | ---: | ---: | ---: |
| A | 5,850 | 6 | 21.2 / 29.0 / 194.1 | 0.752 / 0.900 |
| B | 4,219 | 6 | 17.7 / 32.1 / 282.3 | 0.689 / 0.990 |
| C | 4,688 | 5 | 13.3 / 19.3 / 25.2 | 0.591 / 0.710 |
| D | 4,218 | 9 | 15.2 / 26.1 / 224.9 | 0.635 / 0.905 |

I used the [M56d](TF-M56d-REPORT.md) allowance of 450 µs per block plus 90 µs per active double or 65 µs per active single voice. Those rates round up 20 times the [M54](TF-M54-REPORT.md) eight-voice desktop costs of 35.1 and 25.0 µs divided by eight. The multiplier is a planning margin. Estimated means stay below 1.76 ms, about 33% of one core. A projected p95 cannot establish a device maximum.

## Still to verify on Brick

I used no handheld or real audio endpoint. I verified the exports numerically and did no headphone or speaker audition. The [listening guide](TF-M61-LISTEN.md) marks the passages to compare.

- From the unpacked [brick-bench](../../build/brick-bench.tar.gz) directory run `./rameau-budget-aarch64`. Check actual mean, p95, maximum and late counts, especially at the change into B and the seven-key close.
- Under sustained playback with VIEW, captions and REC, check the 2.55 ms callback maximum, zero overruns and drops, UI load around 7–16% and thermal behavior. Repeat the eight-track recording stress case.
- Check label and cue legibility on the panel. Listen for a gap or new attack on the tied As at 0:33.700, excessive treble in the running sequences and bass masking the closing upper notes at 1:38.700.
