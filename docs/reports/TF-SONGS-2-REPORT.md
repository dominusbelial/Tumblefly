<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-SONGS-2 · Goldberg Var. 1 and Courante

The `tf-songs2` worktree now has **22 built-in songs and 220 factory presets**. All **154 WAVs** matched their references byte for byte, including startup DEMO, both new masters and all four new stems. All **427 screenshot goldens** passed unchanged. Integration is uncommitted on `2ab9d12`.

## Playing the new songs

Open **Menu → Load Song**. Both choices follow HORN RONDO and precede DIALOGUE. Press **A** twice and **Start**. Turn on **System → Captions** and tap **L** from PLAY to see both lines in VIEW. Save edits in a numbered slot.

| Load Song | File ID | Right from 16 | Left from DEMO | Desktop master | Try this |
| --- | ---: | ---: | ---: | --- | --- |
| [GOLDBERG VAR. 1](../../app/songs/goldberg-1.tfly) | 36 | 14 | 8 | [1:40.000](../../build/m65/goldberg-1.wav) | Follow the hands on T1 and T2. Compare the sustained B in C with the shake in D. |
| [COURANTE](../../app/songs/courante.tfly) | 37 | 15 | 7 | [1:50.667](../../build/m66/courante.wav) | Mute T2 to hear the cello line alone, one octave up on 11-String Guitar. |

Under **SOUND → Pluck**, compare **11-String Guitar** (218) with **Classical Guitar** (219). Both use the existing Courses model with Course at zero. The classical preset has a shorter release. The picker shows a Pick and Ring hint. Simple mode, controls and help are unchanged.

## Files and integration decisions

Both branches started at `09f1620` and used file ID 31. KELLNER FANTASIA keeps 31. LE VERTIGO, RAMEAU PRELUDE, BACH FUGUE and HORN RONDO keep 32–35. The NEW_FILE sentinel moves to 38.

* **[M65](TF-M65-REPORT.md) · `tf-m65` at `bdcf72a`** supplied `app/songs/goldberg-1.tfly`, `tools/goldberg.c`, `tools/goldberg_listen.sh`, `tests/goldberg.c` and the report and [listening guide](TF-M65-LISTEN.md).
* **[M66](TF-M66-REPORT.md) · `tf-m66` at `271464b`** supplied `app/songs/courante.tfly`, `tools/courante.c`, `tools/courante_listen.sh`, `tests/courante.c` and the report and [listening guide](TF-M66-LISTEN.md).
* All [12 imports](../../build/integration/imports.log) match their Git blobs. Historical reports and listening guides retain the original branch directions. Use the [integrated catalogue](../../README.md#songs) for navigation.
* **`src/ui/ui.h`, `editor.c`, `draw.c`, `view_draw.h`** append the IDs, paths and labels. The existing inverse mappings and scrollbar formula handle the longer list. Goldberg uses the wide SEQUENCE cell and tight Waterfall label. The Pluck picker widens names when either guitar is visible.
* **`src/engine/presets.h`, `presets.c`, `tools/levels.c`, `tests/struck.c`** match M66. No intervening presets were added. A [compiled comparison](../../build/integration/check-presets.sh) matched names, categories and instrument data at every prior factory ID 0–217. The optional pack follows the factory table, so its runtime indices advance by two. Its 24 instruments retain their order, settings and sample slots. The tests cover pitch sweeps, single and paired strings, release energy and low C2 level.
* **`Makefile`, `build.sh`, `tools/package.py`** include both releases, UI fixture copies and comparisons, regeneration, round trips, listening renders, cleanup, AArch64 probes and archive contents.
* **`tests/ui.c`, `tests/screens.py`** extend the ordered menu test. It walks back from DEMO, then loads each piece going forward from BRIGHT CALLS and checks the ID, scene count, audio, cue and caption. Courante also checks T1’s preset. As in M66, a test-only wrapper hides the two guitars just for the historical M56c picker capture. The full picker walk and new captures use the current catalogue.
* **`README.md`, `docs/MANUAL.md`, `docs/TUTORIAL.md`, `CREDITS`** update the song table, guides, counts, probe commands and score provenance. Tutorial Left counts are now 21, 20 and 19. A [compiled menu check](../../build/integration/order.log) matched all 22 labels, paths and both directions against the README.

Both songs use **TUMBLEFLY 7** with 96 phrases, eight chains and four 16-bar scenes each. Courante saves the guitar parameters in existing records. Both [older players](../../build/integration/older.log) at `2ab9d12` and `09f1620` rendered all six new WAVs identically. No new music, format, DSP, audio-thread allocation or locking changes. Startup, platform and capture code, launch scripts, device settings and `proto/` are untouched.

## Audio comparisons

I built each reference from a [read-only snapshot](../../build/integration/snap.py) using its own `./build.sh desktop` and the same two factory samples. The [comparison script](../../build/integration/compat.py) checked input bytes, exported whole songs at 48 kHz and 24 bits with stems, matched output names and ran `cmp` on each complete WAV.

| Reference | Inputs | Masters | Stems |
| --- | --- | ---: | ---: |
| `2ab9d12` | 20 previous built-ins, both fixtures, BRICKSYNTH 1–4 single-note probes, incoming owner and startup files | 28 | 120 |
| `bdcf72a` | Goldberg Var. 1 | 1 | 2 |
| `271464b` | Courante | 1 | 2 |
| [Total](../../build/integration/compat.log) | | 30 | 124 |

The [reference](../../build/integration/compat-before.sha) and [integrated](../../build/integration/compat-after.sha) manifests both hash to `84bba22b5464dcddc04cec2ffe0e5cdc9edfc7ca8d80da6089f8e47602d2d613` (SHA-256). A separate overlapping comparison against `09f1620` matched 114 WAVs for 15 built-ins, both fixtures and the four probes. PCM goldens remain `c29d9a0b`, BRICKSYNTH 3 demo `d8ff59a9` and startup DEMO `63078316`.

The eight [listen targets](../../build/integration/listen.log) passed repeat comparisons and [44 checksums](../../build/integration/listen-check.log). Both new masters measured −15.9 LUFS integrated. True peaks were −6.8 dBTP for [Goldberg](../../build/m65/goldberg-1.log) and −5.9 dBTP for [Courante](../../build/m66/courante.log). The new score tests checked 1,107 and 764 attacks respectively, direct starts and deterministic rendering. Neither piece had steals or limiter reduction.

## Tests, builds and packaging

* [make test](../../build/integration/test.log) passed, including regeneration, round trips, Vary, level checks, recording and budget tests.
* `make sanitize` passed across two runs in a separate worktree-local build copy. The [first run](../../build/integration/sanitize.log) completed every prerequisite and received SIGTERM during `sourcetest` (exit 143). I checked the copy against the worktree, marked only the completed prerequisites up to date with Make’s `-o` option and [reran the entire main recipe](../../build/integration/sanitize-resume.log) through auto-sampling. Neither run reported an ASan or UBSan finding. Normal and sanitized engine tests used a [local GCC driver](../../build/integration/fastgcc) to reuse objects compiled with the same flags in separate build directories. ASan used a 32 MiB quarantine. Release builds used the stock scripts.
* [make ui-test](../../build/integration/ui.log) passed using dummy SDL drivers, fakes and PTYs. It checked 5,454 label layers with zero collisions or overflows. [make sanitize-ui](../../build/integration/san-ui.log) passed the same UI suite under ASan and UBSan.
* [make readme-update](../../build/integration/update.log) regenerated the catalogue. [make readme-check](../../build/integration/readme.log) verified the result and 371 local links, including 273 anchors and 24 song files.
* [./build.sh](../../build/integration/brick.log), [./build.sh desktop](../../build/integration/desktop.log) and [make brick-bench-pack](../../build/integration/pack.log) passed with zero warnings. [Binary and payload checks](../../build/integration/verify.log) found at most GLIBC_2.29 in the AArch64 app and all 14 probes. Both apps require only SDL2, libm and libc. The probes use libm and libc, plus libpthread for the general budget probe. Both builds contain the correct songs, samples and credits. All 30 regular files in [brick-bench.tar.gz](../../build/brick-bench.tar.gz) matched their sources.
* [Python package and upgrade tests](../../build/integration/packages.log) passed for TrimUI, NextUI and PortMaster. ShellCheck was unavailable.

## Screenshots

The [PNG comparison](../../build/integration/screens.log) found 1,140 captures, up from 1,119. All 427 stored RGB hashes were unchanged. The 12 new PLAY and VIEW images and three guitar picker images match their source branches. Courante’s Load Song thumb moved. The Goldberg branch opened the menu over WINTER playback state. Here the menu captures share the same stopped starting screen.

Seven prior non-golden menu images changed only within the four-pixel scrollbar strip, covering normal WINTER and all sizes of RAMEAU PRELUDE and HORN RONDO. The other 24 differing non-golden images also [varied between two runs of the unchanged baseline](../../build/integration/variation.log).

| Screen | Normal | Small | Square |
| --- | --- | --- | --- |
| Goldberg Load Song | [PNG](../../build/goldberg-load.png) | [PNG](../../build/small-goldberg-load.png) | [PNG](../../build/square-goldberg-load.png) |
| Goldberg PLAY | [PNG](../../build/goldberg-play.png) | [PNG](../../build/small-goldberg-play.png) | [PNG](../../build/square-goldberg-play.png) |
| Goldberg VIEW | [PNG](../../build/goldberg-view.png) | [PNG](../../build/small-goldberg-view.png) | [PNG](../../build/square-goldberg-view.png) |
| Courante Load Song | [PNG](../../build/courante-load.png) | [PNG](../../build/small-courante-load.png) | [PNG](../../build/square-courante-load.png) |
| Courante PLAY | [PNG](../../build/courante-play.png) | [PNG](../../build/small-courante-play.png) | [PNG](../../build/square-courante-play.png) |
| Courante VIEW | [PNG](../../build/courante-view.png) | [PNG](../../build/small-courante-view.png) | [PNG](../../build/square-courante-view.png) |
| Courante Pluck picker | [PNG](../../build/courante-guitars.png) | [PNG](../../build/small-courante-guitars.png) | [PNG](../../build/square-courante-guitars.png) |

## Desktop CPU budget

I built `tests/budget.c` separately at `2ab9d12` and after integration with GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off` and pinned both to CPU 6 on an Intel Core Ultra 9 285HX. Runs alternated before and after. All four reported zero late blocks and zero recording drops.

| Case | [Before](../../build/integration/2ab9d12-1.log) | [After](../../build/integration/after-1.log) | [Before again](../../build/integration/2ab9d12-2.log) | [After again](../../build/integration/after-2.log) |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools, × real time | 106.92 | 117.94 | 120.75 | 120.05 |
| Demo benchmark, × real time | 113.21 | 123.25 | 126.65 | 126.77 |
| Eight tracks + REC + monitor, × real time | 40.04 | 44.82 | 44.72 | 44.27 |
| Full FX + Motion + 32 granular voices + REC, × real time | 24.59 | 26.47 | 26.57 | 25.84 |
| Eight tracks + REC + monitor, VIEW on, two means in µs | 130.412 / 129.886 | 116.063 / 116.363 | 116.883 / 116.819 | 116.937 / 117.065 |
| Largest of four VIEW on/off maxima, ms | 0.156 | 0.149 | 0.467 | 0.355 |

On the repeat, the two VIEW-on means averaged 116.85 µs before and 117.00 µs after. The small throughput differences changed direction between runs on this shared host. These timings measure the render callback with VIEW data collection. They exclude display drawing.

I also ran the [eight optimized score probes](../../build/integration/song-timings.log) sequentially on CPU 5 at 48 kHz. Each row gives the largest scene mean, p95 and maximum independently, in microseconds per 256-frame block. No blocks missed the 5.333 ms period.

| Piece | Blocks | Peak voices | Mean | p95 | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: |
| Winter | 93,514 | 13 | 35.3 | 42.4 | 70.3 |
| Kellner Fantasia | 29,742 | 6 | 16.5 | 20.1 | 55.3 |
| Le Vertigo | 50,326 | 8 | 35.8 | 41.8 | 59.9 |
| Rameau Prelude | 18,975 | 9 | 19.7 | 29.4 | 34.8 |
| Bach Fugue | 27,000 | 8 | 17.7 | 27.4 | 65.1 |
| Horn Rondo | 41,384 | 14 | 42.5 | 53.0 | 76.0 |
| Goldberg Var. 1 | 18,000 | 3 | 11.6 | 12.6 | 55.8 |
| Courante | 20,000 | 6 | 14.4 | 17.8 | 27.0 |

During parallel testing, optimized maxima exceeded 2.55 ms in WINTER (2.574 ms) and BACH FUGUE (3.735 ms). Instrumented peaks above that threshold occurred in KELLNER FANTASIA (2.557 ms), LE VERTIGO (2.722 ms) and HORN RONDO (4.226 ms). All stayed within one block period. Use the device probes for hardware timing.

## Device checks still open

From a writable extracted `brick-bench/`, run `./goldberg-budget-aarch64` and `./courante-budget-aarch64`. Try direct scene starts, repeats and playback with REC, monitoring and VIEW. Does audio stay near 33% of a core with a mean near 1.76 ms, maximum at or below 2.55 ms, zero overruns or drops and UI around 7–16%? Check the Goldberg label in SEQUENCE and Waterfall, the closely spaced menu positions and the two long Pluck names. Can the speaker reproduce Courante’s low B♭ and final D without masking the running line?

No hardware, physical controls, live audio endpoints or listening evaluation were used. The optional sample pack was absent. The legacy probes cover representative versions. Arbitrary external songs and releases older than the tested builds remain unverified. Evidence under `build/` is local.
