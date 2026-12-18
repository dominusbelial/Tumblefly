<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M59 · LE VERTIGE

[Song](../../app/songs/le-vertige.tfly) · [Listening guide](TF-M59-LISTEN.md) · [Full WAV](../../build/m59/le-vertige.wav) · [Player guide](../MANUAL.md#le-vertige)

Royer’s G minor rondeau plays for **4:32.402** on two harpsichord tracks. Open **Menu → Load Song**, move right once from WINTER or left seven times from DEMO, press **A** twice, then **Start**. **Menu → System → Captions** enables the prompts. Tap **L** from PLAY for two lines in VIEW. Save edits to a numbered slot.

## Source and returns

I transcribed the [Paris first edition of 1746](https://s9.imslp.org/files/imglnks/usimg/7/7b/IMSLP23997-PMLP54515-b4gj984tsxk5l123vuf.pdf#page=20) by hand. Royer’s *Pièces de clavecin*, Premier livre, prints **Le Vertigo**, *Rondeau*, on pp. 16–17. I retained LE VERTIGE in the picker as requested. [CREDITS](../../CREDITS) records IMSLP #23997, PDF pages 20–21 and the verified SHA-256. The notes come only from that print. No MIDI, MusicXML, modern edition or recording supplied notes.

[The table](../../tools/vertige.inc) numbers 54 measures on p. 16 and 52 on p. 17. The following is my reading of the lettered returns, with the two impressions of the same ending counted as one numbered measure.

* A begins at 1. Play 1–25 through *Lent*, then 26–33 *Vif*. Carry on the sixteenth notes through the shorthand in 28–31, also in 85–88.
* The B after the first ending sends the player back to B at 26. Play 26–33 again, taking the ending marked *Fin*. On the first journey continue into 34–106.
* A at the foot of p. 17 returns to 1. The footnote asks for the first four bars *mollement*, then the usual manner. I resume at the original speed of bar 5, keep the B repeat on this return and stop at *Fin*. The curved links around the two endings and whether to keep that last repeat deserve a player’s review.

That makes 25 + 16 + 73 + 25 + 16 = **155 bars** in 3/4. The print’s A and B are directions within the score. The app uses its own letters for the 18 slots `A B C D E F G H I J K L M N O C D P`.

## Second reading

After the first complete table I read both hands of all 106 bars again from fresh renders, entering a separate pitch, rest and tie sequence without looking up the first entries. I checked rhythm visually and counted every strand in ticks. This was my own independent second pass. There was no second reader or second full encoding of durations.

The [initial comparison](../../build/m59/proof/differences.txt) flagged 47 hand and bar pairs, including shorthand differences and errors in the second pass. I went back to the print for the discrepancies, followed the sequences across systems, and checked beams, octaves and cancellations at higher magnification. Relative to the [first draft](../../build/m59/proof/first.inc), I corrected **65 staff-bars across 51 measures**. Each hand counts once per changed bar, including duration and table syntax repairs. The count excludes spacing, redundant duration marks and an equivalent B-flat spelling in 86. [Second pass](../../build/m59/proof/second.txt) · [Corrections](../../build/m59/proof/corrections.txt) · [Final table](../../build/m59/proof/final.inc)

| Hand | Count | Bars |
| --- | ---: | --- |
| Right | 24 | 10–11, 16, 18, 20, 22, 25, 36, 39, 43, 47, 49–50, 52, 54, 57–58, 61–62, 84, 99, 101, 103, 105 |
| Left | 41 | 5, 7, 16–21, 23, 34–37, 39, 41, 43–61, 67–68, 71–72, 76, 80, 82 |

For another proof, start with the crossing at 10–11, mixed beams and shared noteheads at 18–25, and the little rests in 43 and 47. Check the octave accidentals in 41, 44, 46 and 55, where I carry the alteration to the upper octave. The C clef changes at 48–53 and 62–64, the two tied notes into 49, the crowded bass under 67–73, the low alternating chords at 80 and 82 and the inner notes at 84 and 99–105 also warrant attention. Playback tests can confirm the realization of the table. A score reading can still be wrong.

## Performance decisions

[tools/vertige.c](../../tools/vertige.c) parses one string per hand. Each quarter has 24 ticks, six per sixteenth and three per thirty-second. Accidentals apply to the following pitch, with B flat by default. Each concurrent strand fills 72 ticks. The generator checks ties, gate lengths, overlaps, available lanes, caption lengths and every ornament target. It writes ordinary tracker notes, including offsets within a step. The original table has 2,478 attacks after expanding written subdivisions and merging ties, before the return plan and ornament layer.

Royer’s [Avis](https://s9.imslp.org/files/imglnks/usimg/7/7b/IMSLP23997-PMLP54515-b4gj984tsxk5l123vuf.pdf#page=5) identifies pincés, cadences, suspensions and the lettered returns. For realization I followed [French keyboard conventions](https://pages.stolaf.edu/performinghistory/ornamentation-and-style-in-the-music-of-17th-18th-century-france/). The exact divisions, auxiliary pitches and extra graces are editorial. They live in `grace[]` and `play()`, separate from the score.

* A cadence or tremblement begins on the upper neighbour on the beat and settles on the principal. Short shakes use three-tick subdivisions. Longer ones dwell six ticks on the first auxiliary. Compare the left hand in 6 with the right in 15 and the paired hands in 16.
* The added pincés in 49 and 95 go principal, lower neighbour, principal. The ports de voix in 53 and 106 take three ticks from the arrival for a lower approach. The suspension signs at 19, 21, 23 and 25 delay the upper entry by four ticks.
* T1 is the right hand at pan +10 and T2 the left at −10. Both use fixed quill attacks and reverb send 17. I release a sixteenth one tick early and longer values of at least 12 ticks two ticks early. The rapid three-tick runs keep their full length.
* The [scene map](TF-M59-LISTEN.md#follow-the-score) lists every tempo and stop. Double 8′ gives weight to the hammered figures. Single 8′ exposes the sequences and Lute shortens the quiet replies. The return opens at 78 BPM on one 8′ against 92 on two at the start. The first Vif accelerates from 132 to 136 on its repeat. P substitutes 8′+4′ at 136. I use discrete tempo changes at the section boundaries and no extra ritardando.

### Temperament

I chose **Vallotti, reference C, A4 = 415 Hz** throughout. These intervals in cents come from the [engine tables](../../src/engine/tuning.c).

| Well temperament | G–B♭ | G–D | B♭–D | D–F♯ | G–B |
| --- | ---: | ---: | ---: | ---: | ---: |
| Werckmeister III | 300.00 | 696.09 | 396.09 | 396.09 | 396.09 |
| Kirnberger III | 299.51 | 696.58 | 397.07 | 397.07 | 391.69 |
| Vallotti | 301.96 | 698.04 | 396.09 | 396.09 | 392.18 |
| Young 1799 | 298.04 | 698.04 | 400.00 | 392.18 | 392.18 |

Vallotti gives the widest tonic minor third of these four and shares the least narrowed G–D fifth. B♭–D and the dominant D–F♯ have equal sizes, while the turn to B natural at 34 gives a sweeter G major third. That balance matters in the repeated full chords. This is an editorial choice for the existing instrument. I see no clear advantage here that warrants proposing a particular French *tempérament ordinaire*. No tuning was added.

## Integration and compatibility

* [ui.h](../../src/ui/ui.h) appends the built-in ID and maps display order separately. [editor.c](../../src/ui/editor.c) resolves the path and [draw.c](../../src/ui/draw.c) handles the label and scrollbar. All previous song IDs stay fixed, DEMO remains the startup choice and LE VERTIGE is load-only. No new controls or screen.
* [README](../../README.md#le-vertige), [MANUAL](../MANUAL.md#le-vertige) and [TUTORIAL](../TUTORIAL.md) cover the song and navigation counts. [build.sh](../../build.sh) and [package.py](../../tools/package.py) ship the song. [Makefile](../../Makefile) integrates generation, ledger verification, listening renders, the UI fixture, cleanup and the Brick probe.
* The 162,045-byte song uses TUMBLEFLY 7, 226 phrases, 32 chains and 16 SEQUENCE rows. All 16 scenes recall sounds with Cut. C and D each play twice. P ends with Stop. The 22 two-line cues have at most three per scene. No engine, DSP, render allocation, lock, record or version changes. Like WINTER the song needs M57 capacity. A reader limited to 128 phrases, including v0.10.0, cannot address the whole piece. A [desktop build of the v0.10.0 tag](../../build/m59/old-reader.log) returned exit 1 on line 224, `chain 17 3 128`.
* I compared the pre-change desktop executable from 09f1620 and the new one on all 15 previous songs, both fixtures and constructed BRICKSYNTH 1–4 probes. The first run had a missing samples directory beside the saved executable and differed on sample tracks. After supplying identical factory samples, SHA-256 matched for **all 114 24-bit masters and stems**, including DEMO. [Baseline](../../build/m59/matched.sha) · [Updated](../../build/m59/new.sha) · [Probe script](../../build/m59/compat.sh). No external legacy collection was available.

## Playback and export

[tests/vertige.c](../../tests/vertige.c) independently computes slot boundaries with integer tempo carry, checks the registered sounds and tuning, and verifies every first bar from a direct start. For the full pass it stops immediately before each group of simultaneous entries and inspects the next sample. Pitch, hand, lane, gate, instrument, register, level and the total number of new voices must agree. It also checks the stop and release. The [ledger](../../build/vertige.events) contains 3,753 entries for the stored scenes. Playback matched **4,183 attacks** with a peak of **eight active voices**, zero steals and zero limiter reduction. The peak check counts active voices immediately after each group, including releases.

[tools/vertige_listen.sh](../../tools/vertige_listen.sh) renders twice and compares the master and each hand byte for byte. Run `./build.sh desktop` then `make vertige-listen`. Music occupies 12,883,272 frames. The four-second release brings the export to 13,075,272 stereo frames at 48 kHz and 24 bits. [SHA-256 manifest](../../build/m59/takes.sha256) · [FFmpeg EBU R128 meter](../../build/m59/meter.log) · [Monitor and stem checks](../../build/m59/monitoring.log)

| Signal | Integrated LUFS | LRA LU | True peak dBTP |
| --- | ---: | ---: | ---: |
| Master | −16.1 | 6.7 | −2.3 |
| Mono half-sum with dual-mono compensation | −16.1 | 6.7 | −2.4 |
| 150 Hz high-pass monitor | −17.1 | 6.8 | −2.5 |
| T1 stem | −17.8 | 7.4 | −1.7 |
| T2 stem | −20.2 | 6.9 | −3.4 |

The high-pass filter is only a monitor check. The isolated right hand peaks higher than the complete mix. The −2 dBTP target applies to the master. G measures −19.8 LUFS and E and P both measure −13.5 LUFS in the [section checks](../../build/m59/scenes.log). Compare the two Vif repeats at the same volume.

## CPU and Brick projection

I ran [tests/budget.c](../../tests/budget.c) on desktop [before](../../build/m59/before.log) and [after](../../build/m59/after.log), with GCC at `-O3 -fno-math-errno -ffp-contract=off`. The two benchmark executables matched byte for byte. The second run overlapped sanitizer work. Average REC callback time increased about 4% across the four passes. The same executable also averaged about 138 µs during a busier [suite run](../../build/m59/test2.log). These differences reflect host timing variability. They do not establish device performance.

| Case | Before | After |
| --- | ---: | ---: |
| Owner four tools, 20 s | 112.04× | 101.01× |
| DEMO, 20 s | 126.02× | 109.48× |
| Eight tracks worst + REC + monitor | 44.76× | 42.18× |
| Full FX, Motion, Granular, 32 voices + REC | 26.65× | 24.81× |
| REC + monitor, VIEW off, two means in µs | 117.416 / 116.257 | 122.088 / 120.282 |
| REC + monitor, VIEW on, two means in µs | 116.344 / 116.225 | 122.949 / 120.878 |
| Largest REC callback across those four runs | 0.692 ms | 0.482 ms |
| RimeFade VIEW on, mean / p95 / max in µs | 52.371 / 79.366 / 489.863 | 57.737 / 87.068 / 306.701 |
| Late blocks / drops in those probes | 0 / 0 | 0 / 0 |

The [song bench](../../build/m59/bench.log) renders 50,326 blocks of 256 frames through the end of the music. The mean was about 23.6 µs on desktop with a 210.8 µs maximum and zero late blocks. The table gives the peak occupied lanes sampled at block ends, desktop measurements and **projected** Cortex-A53 times in µs per block. Each block belongs to the slot where it began. C includes the transition into the eight-note attack of D.

[TF-M54](TF-M54-REPORT.md) measured 25.0, 35.1 and 35.2 µs per eight-key block for 8′, 8′+8′ and 8′+4′. As a cross-CPU estimate I divided by eight and multiplied by the matched Solo Violin eight-voice thirty-second restart ratio, 56.188 / 3.830, from the supplied `brick-bench-bow.log` (median 179) and [TF-M56c](TF-M56c-REPORT.md). This gives about 46, 64 and 65 µs per voice. I kept the M56c 60 µs continuo allowance for single 8′ and muted Lute, rounded both combined stops up to 65 and reserved another 450 per block. There are no bowed parts in this song. This conservative estimate includes release voices, uses the current registration and takes p95 across the resulting block costs.

| Slot | Peak | Desktop mean | Desktop p95 | A53 mean | A53 p95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 01 A | 6 | 27.0 | 34.5 | 715.0 | 775 |
| 02 B | 7 | 20.8 | 35.7 | 632.7 | 840 |
| 03 C | 8 | 12.7 | 17.4 | 549.6 | 630 |
| 04 D | 8 | 43.3 | 50.7 | 916.2 | 970 |
| 05 E | 8 | 43.0 | 50.5 | 916.3 | 970 |
| 06 F | 6 | 17.1 | 26.9 | 617.4 | 810 |
| 07 G | 4 | 12.4 | 17.3 | 542.8 | 630 |
| 08 H | 6 | 14.9 | 20.0 | 577.1 | 630 |
| 09 I | 5 | 20.7 | 31.3 | 622.0 | 775 |
| 10 J | 8 | 31.2 | 44.2 | 757.1 | 905 |
| 11 K | 5 | 21.3 | 27.4 | 680.7 | 750 |
| 12 L | 5 | 11.6 | 14.4 | 526.9 | 570 |
| 13 M | 7 | 27.9 | 33.8 | 718.0 | 775 |
| 14 N | 6 | 20.4 | 26.6 | 691.1 | 750 |
| 15 O | 7 | 20.9 | 35.7 | 632.7 | 840 |
| 16 C | 8 | 12.5 | 17.2 | 549.5 | 630 |
| 17 D | 8 | 42.4 | 49.9 | 916.4 | 970 |
| 18 P | 8 | 42.6 | 50.0 | 916.3 | 970 |

The largest projected mean is 0.9164 ms and the highest projected p95 is 0.970 ms, about 17% and 18% of a 5.333 ms block. This model cannot predict driver or UI contention, thermal changes, restart spikes or actual maximum latency.

## Verification

For the full test suites I used separate copies inside this worktree’s build directory and a [GCC wrapper](../../build/m59/cc) to reuse engine objects with the corresponding Makefile flags. The sanitizer copy has its own instrumented objects. I reran the song target under sanitizers after the final score edits and verified that the generated body and ledger matched the normal build.

* [make test](../../build/m59/full.log) passed. The [final song run](../../build/m59/listen.log) checked byte-identical regeneration including the SPDX header, canonical save against the generated body, the playback ledger, the cost model and both exports. The [song sanitizer run](../../build/m59/san-vertige.log) passed with ASan and UBSan.
* [make sanitize](../../build/m59/sanitize2.log) passed the full suite with AddressSanitizer and UndefinedBehaviorSanitizer. Both the startup DEMO and legacy demo PCM goldens passed.
* [make ui-test](../../build/m59/ui3.log) passed with dummy SDL drivers and fake devices. [tests/ui.c](../../tests/ui.c) checks the ID mapping, movement from DEMO and WINTER, actual load, transport and VIEW caption. The fixture compares equal after the session. [tests/screens.py](../../tests/screens.py) exports the nine captures below. Existing goldens are unchanged.
* `make readme-check` matched the preset catalogue and checked 323 local links including 252 anchors and 18 song files.
* [./build.sh](../../build/m59/brick.log) and [./build.sh desktop](../../build/m59/desktop.log) passed with zero warnings. The [release package checks](../../build/m59/packages.log) verified all three ZIP trees, song bytes, launchers and upgrades. AArch64 requires at most GLIBC_2.29, with SDL2, libm and libc. The AArch64 probe requires GLIBC_2.29, libm and libc.
* [make brick-bench-pack](../../build/m59/pack.log) passed. I extracted and byte-compared the song and probe from the [archive](../../build/brick-bench.tar.gz). The probe builds from the same source as the desktop ledger test with `VERTIGE_BENCH` and reads the packaged song directly. It needs no event ledger on the device.

| Size | Load Song | PLAY | VIEW |
| --- | --- | --- | --- |
| 1024×768 | [Picker](../../build/vertige-load.png) | [Hands](../../build/vertige-play.png) | [Caption](../../build/vertige-view.png) |
| 640×480 | [Picker](../../build/small-vertige-load.png) | [Hands](../../build/small-vertige-play.png) | [Caption](../../build/small-vertige-view.png) |
| 720×720 | [Picker](../../build/square-vertige-load.png) | [Hands](../../build/square-vertige-play.png) | [Caption](../../build/square-vertige-view.png) |

## Open checks for the device run

I used offline renders, meters and simulated devices only. I did not audition the mix by ear, access a real audio device or run anything on the Brick. Links under `build/` refer to local artifacts.

1. From the unpacked `brick-bench/` directory, run `./vertige-budget-aarch64`. Compare D, E, J and P with the projection. Check actual mean, p95 and maximum separately against the 1.76 ms mean and 2.55 ms reference maximum. Record every overrun past 5.333 ms.
2. Check direct starts, C → D and D → P with VIEW and REC plus monitor. Watch for steals, drops, UI load outside 7–16% and changes after warm-up.
3. On speakers and headphones compare the bass in F with the Lute in G, the soft entry of N with A, and the final octave with the double 8′ at E. Does the melody remain clear over the repeated low chords? Check caption legibility and the picker position between WINTER and DIALOGUE.
