<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M67b · Zumba que zumba and three joropo starters

[Song](../../app/songs/zumba.tfly) · [24-bit master](../../build/m67b/zumba.wav) · [Listening guide](TF-M67b-LISTEN.md) · [Listening archive](../../build/m67b/listen.tar.gz) · [Brick benchmark pack](../../build/brick-bench.tar.gz)

**ZUMBA QUE ZUMBA** lasts **2:03.429** plus four seconds of export tail. It stays at quarter = 210 for all 144 bars. The master measures **−16.1 LUFS integrated, −2.3 dBTP**. Desktop playback used at most 12 lanes at block ends with zero steals and zero limiter reduction. Handheld timing and listening remain open.

## Play and edit

Save open work. Choose **Menu → Load Song**, move **Right** once from COURANTE or **Left** ten times from DEMO, press **A** twice and **Start**. With **Menu → System → Captions** on, tap **L** from PLAY for both lines in VIEW. Cue a letter in ARRANGE to start with its own mix and sounds. The three entries immediately after the song are load-only loops. Save changes to slots 01–16. No new screen or Simple control.

| Entry | Key and quarter BPM | Cycle | Count six eighths |
| --- | --- | --- | --- |
| SEIS DERECHO | D major · 180 | D G A7 A7 | Stop and left accent 1/4, bass 3/5 |
| GABAN | D minor · 156 | Dm Dm A7 A7 | Stop and left accent 3/6, bass 1/5 |
| ZUMBA START | D minor · 210 | All 16 bars below | Stop and left accent 3/6, bass 1/5 |

Each has four enabled tracks with T1 empty and ready for a harp line. The 12-step bars begin at link/step 1/00, 1/0C, 2/08 and 3/04, then repeat every three links. Every link has a separate phrase, including the rests. [First exercise](../TUTORIAL.md#start-a-joropo) · [Manual](../MANUAL.md#zumba-que-zumba)

## Written sources and score

I followed the minor cycle printed twice in the [Universidad Distrital thesis, p. 14](https://repository.udistrital.edu.co/server/api/core/bitstreams/d984c865-2aa1-47b8-bb50-d9a445156582/content#page=14) and [p. 43](https://repository.udistrital.edu.co/server/api/core/bitstreams/d984c865-2aa1-47b8-bb50-d9a445156582/content#page=43). [TuCuatro’s theory lesson](https://tucuatro.com/aprende/topico/zumba-que-zumba-teoria/) gives a 15-symbol inline progression with only two consecutive iv chords and V7 after II7. Its D minor example has a four-by-four grid. I chose the thesis’s explicit 16 bars, keeping three Gm bars for the long answer and a plain A after E7 so the last A7 stands out. The first two starters use [table 1, p. 20](https://repository.udistrital.edu.co/server/api/core/bitstreams/605262e5-8ef3-4914-aaa1-7704d6e49faa/content#page=20). The por corrido and derecho counts follow the [project convention](../plans/TF-M67-PLAN.md#4--the-rhythm-fits-now).

| Bars | First | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| 1–4 | Dm | Dm | A7 | Dm |
| 5–8 | Dm | D7 | D7 | Gm |
| 9–12 | Gm | Gm | E7 | A |
| 13–16 | Gm | Dm | A7 | Dm |

D minor gives the cuatro open A and D strings to work with, and puts the harp call around D5 with room to climb. I used equal temperament at A440. F♯ on D7, G♯ and B natural on E7, and C♯ on the dominants of D are written pitches. The tracker can change those pitches freely. The part makes no claim about fingering every accidental on a fixed diatonic harp. All melodies, replies, bass parts, ornaments, voicings and arrangement are original. I used only written references for the tradition and no external audio or performance data.

Each cycle has a SEQUENCE row and six chains of 12 links. B, C and F each cross into a second row to vary their return. All six scenes use Sounds on, Cut, straight time at 1×, zero ramp and End Stop. Sixteen timed caption pairs cover all the parts. The longest line has 36 characters.

| Scene | Start · row | Musical change | Integrated LUFS / dBTP |
| --- | --- | --- | --- |
| A Llamado | 0:00.000 · 00 | T2 cuatro alternates down and up, with T3 left accents on both stops. The stroke grows every four bars. | −22.4 / −6.5 |
| B Entra el arpa | 0:13.714 · 01 | T1’s D, rest, A–F–E–D call gets a higher reply. T4 alternates roots and fifths. | −16.4 / −3.9 |
| C Subida | 0:41.143 · 03 | Sixteenths rotate across three harp lanes. The right hand sweeps while the left marks 3/6. | −15.6 / −2.7 |
| D Carraspeo | 1:08.571 · 05 | T5 takes the foreground with Trim +4 and Snap 86. T4 leaves every third bar of four open. | −15.9 / −3.4 |
| E Respiro | 1:22.286 · 06 | The rhythm drops to T2. Two bars of harp alternate with two of T6 bandola, Snap 72. | −18.5 / −7.5 |
| F Remate | 1:36.000 · 07 | Low harp at Snap 100, three bursts at 35.7 ms spacing, a break on A7, then one stopped Dm. | −14.4 / −2.3 |

The bass leaves space for the runs. I kept the maracas as the only percussion and used separate tracks for both harp hands and the bandola so all three have independent stems. On PLAY, the panned harp and cuatro can show the generic Pluck name. Their patch pans are −12 and +16. The factory presets stay unchanged.

## Timing, mix and exports

A tick lasts 11.905 ms. Only these four scores use the tighter 6 ms spread. All 857 strokes start their four strings at frames 0, 96, 192 and 288, reversed on upstrokes. The last string gets 17.81 ms before the common GAT 2 release. Stop applies Palm 96 and 17 ms release. Open GAT 8 lasts 95.24 ms. The next eighth is 142.86 ms away.

In the first 142 bars, all 284 regular stops on the T2 stem were digital silence from 65–120 ms after onset. All 568 open strokes still sounded in that window, median −26.55 dBFS. Median first 25 ms RMS was −22.31 stopped and −23.54 open. [Window measurements](../../build/m67b/stops.log) · [6 ms cycle](../../build/m67b/zumba-start.wav) · [9 ms control](../../build/m67b/zumba-nine.wav). The timing and damping checks support one compact gesture. A listener still needs to judge the impression of a single stroke.

`./build.sh desktop` then `make zumba-listen` renders two complete passes and byte-compares masters and stems. The WAVs use 48 kHz, 24-bit PCM, 5,924,572 music frames plus 192,000 tail frames. Mono uses a half-sum and dual-mono loudness metering. HP150 is stereo. No normalization. I eased the two harp parts on E7 in F after the final ornaments raised the peak above target. [Meter log](../../build/m67b/listen-final.log) · [Scene measurements](../../build/m67b/scenes.log) · [Hashes](../../build/m67b/takes.sha256)

| Signal | LUFS integrated | LRA LU | dBTP |
| --- | ---: | ---: | ---: |
| Master | −16.1 | 6.7 | −2.3 |
| [Mono](../../build/m67b/zumba-mono.wav) | −16.1 | 6.7 | −2.4 |
| [HP150](../../build/m67b/zumba-hp150.wav) | −17.2 | 6.1 | −2.3 |
| T1 arpa | −18.6 | 5.5 | −8.1 |
| T2 cuatro | −24.2 | 3.5 | −11.8 |
| T3 maracas | −25.5 | 0.9 | −8.0 |
| T4 bajo | −22.8 | 4.4 | −10.9 |
| T5 bordoneo | −21.1 | 5.8 | −10.5 |
| T6 bandola | −19.4 | 3.8 | −10.1 |

The backing loops leave room for a new lead. Seis Derecho measured −20.2 LUFS / −6.0 dBTP, Gaban −21.0 / −6.6 and Zumba Start −19.7 / −4.9. At 9 ms the last loop measured −19.8 / −6.2.

## Files and compatibility

| Files | Work |
| --- | --- |
| `tools/zumba.c`, `app/songs/{zumba,seis-derecho,gaban,zumba-start}.tfly` | Shared cycle writer, score, snapshots, captions and attack ledger. |
| `src/ui/ui.h`, `editor.c`, `draw.c`, `view_draw.h` | Append file IDs 38–41 after COURANTE, load paths, labels and space for long names. Earlier built-in IDs and startup DEMO stay fixed. |
| `tests/zumba.c`, `tools/zumba_listen.sh` | Timing, loops, audio, callback probe, repeated exports, meter gate and spread control. |
| `tests/ui.c`, `tests/screens.py` | Navigate both ways, load and play, check the opening cue and panned starter patch, save three layouts. |
| `Makefile`, `build.sh`, `tools/package.py` | Test, listening, bench, clean, UI fixture, both builds and all release packages. |
| `README.md`, `docs/MANUAL.md`, `docs/TUTORIAL.md`, `CREDITS`, both TF-M67b reports | Navigation counts, exercise, playing guide, sources, listening and verification. |

No engine, audio-thread, preset, control or format changes. Standard TUMBLEFLY 7, 205,692 bytes, 54 chains and 648 phrase IDs for the full piece. The starters use 12, 12 and 48 phrases. The full song exceeds the pre-expansion limit of 128. Readers without the M67a optional extensions lose the gestures and shaker sound. The load-only files keep the normal numbered-copy workflow.

Against b6f23d1, all 22 prior built-ins, both fixtures and eight nonempty BRICKSYNTH v1–8 probes matched across **149/149** whole-song 24-bit WAVs including stems. [Baseline](../../build/m67b/base/hashes) · [Candidate](../../build/m67b/current/hashes). Both manifests hash to `f0be15679a2769fbb75a9d8bd303ca47b8e6d399e9055950c740639cc763e2be`. The 33 canonical saves including an extra pack exercise matched. Float hashes matched for the first 1,500 blocks of each case with the [pack absent](../../build/m67b/current/float-absent) and [synthetic slots](../../build/m67b/current/float-mock). Each compared 256 frames with 19 + 237. The distributed optional bank was unavailable. Existing goldens stayed at `c29d9a0b`, `d8ff59a9` and startup `63078316`.

## Checks

- [make test](../../build/m67b/test.log) passed including factory levels and kits. [make zumba-test](../../build/m67b/test1) regenerates all four files, compares shipped bytes including SPDX and checks canonical round trips. The [ledger](../../build/zumba.events) matched all 5,364 starts at the expected sample, track, lane, pitch, level and gate. Tests cover both accent patterns, four-note voicings, silent lead tracks, 286 stops including the last downstroke, nine offset notes, all six direct entries, queued jumps, full playback, split-block master and block-end stems, final stop and release.
- [make sanitize](../../build/m67b/sanitize.log) passed under ASan and UBSan in a separate build copy inside the worktree. Both test suites reused engine objects via a [local GCC wrapper](../../build/m67b/cc) keyed by compiler flags. The release builds used the stock toolchains.
- [make ui-test](../../build/m67b/ui-final.log) passed with dummy SDL, fake audio and PTYs. 5,553 label layers, zero collisions or overflows, prior pixel goldens unchanged. The first run assumed the harp was centred. I corrected the test to expect the written pan. A subsequent run exposed missing square captures and I added all four entries to the capture list. `make readme-check` verified 402 links and 28 song/fixture files.
- [Brick](../../build/m67b/brick.log) and [desktop](../../build/m67b/desktop.log) builds via `./build.sh` and `./build.sh desktop` passed without warnings. [ELF inspection](../../build/m67b/elf.log) found GLIBC 2.29 maximum for both apps and the AArch64 song probe. Apps need SDL2, libm and libc, the probe only libm and libc. [All three ZIP checks](../../build/m67b/packages.log) passed with identical payloads, fake launches and upgrades. [make brick-bench-pack](../../build/m67b/pack.log) includes the full song and probe.
- [18 PNGs](../../build/m67b/screens.tar.gz) cover Load Song, PLAY, VIEW and each starter in standard, small and square layouts. [Load](../../build/zumba-load.png) · [PLAY](../../build/zumba-play.png) · [Small VIEW](../../build/small-zumba-view.png) · [Square starter](../../build/square-zumba-start-load.png)

## Desktop cost and device handoff

`tests/budget.c`, pinned to CPU 7, GCC -O3 -fno-math-errno -ffp-contract=off, 48 kHz, 256 frames. The before and after binaries compare byte for byte. Other tests were running during the later measurements. The eight-track result fell about 3.6% on the first repeat. These differences reflect run variability with identical executable code. All four REC + monitor checks per run had zero late callbacks and drops.

| Desktop workload | [Before](../../build/m67b/before) | [After](../../build/m67b/after) | [Repeat](../../build/m67b/repeat) |
| --- | ---: | ---: | ---: |
| Four-tool fixture | 119.87× | 110.79× | 114.85× |
| Demo fixture | 132.75× | 127.40× | 127.72× |
| Eight heavy tracks + REC + monitor | 44.51× | 42.93× | 42.62× |
| Full FX + Motion + 32 granular voices + REC | 26.89× | 25.23× | 24.95× |
| First REC VIEW off / on mean µs | 116.37 / 117.80 | 119.82 / 118.89 | 122.21 / 124.82 |
| Largest REC VIEW max ms | 0.348 | 0.489 | 0.481 |
| RimeFade VIEW on mean / p95 / max µs | 52.32 / 79.04 / 297 | 77.77 / 129.38 / 2,282 | 54.41 / 81.81 / 510 |

[Full loaded song](../../build/m67b/bench), 23,143 callbacks per pass. Times in µs per callback. REC uses simulated input and a drained jam queue. The table charges each boundary block to the scene where it starts. The probe also reports the first block after each direct start. No late callbacks, steals or drops.

| Scene | Peak lanes | VIEW and REC off mean / p95 / max | Both on mean / p95 / max |
| --- | ---: | ---: | ---: |
| A | 5 | 17.03 / 22.14 / 238.64 | 17.06 / 21.95 / 97.28 |
| B | 9 | 27.39 / 34.51 / 67.97 | 26.27 / 32.27 / 364.65 |
| C | 10 | 28.41 / 35.40 / 232.13 | 27.04 / 32.69 / 362.53 |
| D | 11 | 30.10 / 38.52 / 392.29 | 28.48 / 36.76 / 349.26 |
| E | 8 | 22.26 / 28.00 / 32.63 | 21.54 / 26.73 / 30.21 |
| F | 12 | 29.62 / 37.59 / 259.25 | 29.18 / 36.68 / 257.99 |

The A53 planning allowance of 450 µs fixed plus 60 µs per occupied lane gives **1.17 ms** at the observed peak, or 1.23 ms for all 13 potentially overlapping lanes in F. This leaves 0.53 ms to the 1.76 ms mean budget at 13 lanes. It cannot predict callback maxima.

**Still open on the Brick.** From the unpacked `brick-bench/` directory the orchestrator can run `./zumba-budget-aarch64` and `./budget-aarch64`. Check the 1.76 ms mean, 2.55 ms p95 and max, zero 5.333 ms overruns, drops and steals, and UI load around 7–16%. Play each cut and direct cue with VIEW and REC. Does the 6 ms stroke read as one motion at 210? Do both maraca accents survive the sweep? Can the speaker separate T5 from T4 in D and F and the bandola from the harp in E?

No handheld or real audio endpoint was accessed. Hardware timing, physical controls, speaker balance and subjective listening remain unverified. Work is local to `tf-m67` and uncommitted.
