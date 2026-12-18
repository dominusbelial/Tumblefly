<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-SONGS-1 · Built-in song integration

The `tf-songs` worktree now has **20 built-in songs**. All **148 desktop masters and stems** in the integration comparison matched their reference builds byte for byte. **All 427 screenshot goldens passed unchanged.** The work is uncommitted on top of `baa0625`.

## Playing the six pieces

Open **Menu → Load Song**. Count **Right** from slot 16 or **Left** from DEMO. Press **A** twice, then **Start**. Enable Captions and tap **L** from PLAY for both lines in VIEW. Save edits to a numbered slot. DIALOGUE follows HORN RONDO.

| Load Song | File ID | Right | Left | Source | Master and stems matched |
| --- | ---: | ---: | ---: | --- | ---: |
| [WINTER](../../app/songs/winter.tfly) | 30 | 8 | 12 | Already on `baa0625` | 7 |
| [KELLNER FANTASIA](../../app/songs/kellner.tfly) | 31 | 9 | 11 | [M60](TF-M60-REPORT.md) · `baa0625` | 3 |
| [LE VERTIGO](../../app/songs/le-vertigo.tfly) | 32 | 10 | 10 | [M59](TF-M59-REPORT.md) · `tf-m59` at `5a8443f` | 3 |
| [RAMEAU PRELUDE](../../app/songs/rameau.tfly) | 33 | 11 | 9 | [M61](TF-M61-REPORT.md) · `tf-m61` at `0d89364` | 3 |
| [BACH FUGUE](../../app/songs/bach-fugue.tfly) | 34 | 12 | 8 | [M62](TF-M62-REPORT.md) · `tf-m62` at `bad324b` | 4 |
| [HORN RONDO](../../app/songs/horn-rondo.tfly) | 35 | 13 | 7 | [M63](TF-M63-REPORT.md) · `tf-m63` at `ad8fde3` | 8 |

## Imports and conflict resolutions

Each branch began at `09f1620` and claimed the same position immediately after WINTER. I copied all 29 branch additions with `git show` and compared each file against its source with `cmp`. [File-by-file results](../../build/integration/imports.log) also cover the 16 pre-existing songs.

| Milestone | Unchanged files in addition to the song and its two historical reports |
| --- | --- |
| M59 | `tools/vertige.c`, `tools/vertige.inc`, `tools/vertige_listen.sh`, `tests/vertige.c` |
| M61 | `tools/rameau.c`, `tools/rameau.inc`, `tools/rameau_play.inc`, `tools/rameau_listen.sh`, `tests/rameau.c` |
| M62 | `tools/fugue.c`, `tools/bwv914.inc`, `tools/fugue_listen.sh`, `tests/fugue.c` |
| M63 | `tools/horn_rondo.c`, `tools/k495.txt`, `tools/horn_rondo_listen.sh`, `tests/horn_rondo.c` |

* **`src/ui/ui.h`**. Preserved every song ID through KELLNER_FILE. Appended VERTIGE_FILE, RAMEAU_FILE, FUGUE_FILE and RONDO_FILE. The NEW_FILE sentinel is now 36. Kept Kellner’s inverse `file_index` and `file_at` mappings. They place CALLS through RONDO between WTC and DIALOGUE without hard-coding the size of that group.
* **`src/ui/editor.c`, `draw.c`, `view_draw.h`**. Added the four paths and labels. The printed name LE VERTIGO maps to `songs/le-vertigo.tfly`. M59's internal names and listening filenames retain `vertige`. Kellner keeps its short FILE and VIEW label. The existing scrollbar formula divides the interval before FORCES across eight choices including DIALOGUE. Kept the wide SEQUENCE cells from M61–M63 and the M63 Waterfall spacing for HORN RONDO.
* **`Makefile`**. Combined test dependencies, fixture copies and read-only comparisons, cleanup, listen targets and cross-build targets. Added all four songs and matching probes to the benchmark archive. Kept the distinct generator output names, benchmark defines and underscored source paths. Test generators write only to `build/`. All six generated bodies and round trips matched.
* **`build.sh`, `tools/package.py`**. Added the four files to both explicit distribution lists. No change to startup, user slots or samples.
* **`tests/ui.c`, `tests/screens.py`**. Replaced competing single-song checks with one ordered table. Seven Left presses from DEMO reach HORN RONDO. Checking backward through WINTER captures each label. The playback pass advances one Right per song from BRIGHT CALLS and checks ID, scene count, audible output, cue and caption. The three tutorial tests and KIT DEMO derive their Left counts from the end of the list. All six pieces use the current category set and all three capture sizes.
* **`README.md`, `docs/MANUAL.md`, `docs/TUTORIAL.md`**. Ordered the catalogue by Right, included both directions, merged the individual playing guides and expanded the capacity note. The manual lists all six test, listen and device commands. Tutorials now take 19, 18 and 17 Left presses. A [separate check](../../build/integration/order.log) compared the compiled navigation mapping, labels and filenames with every README row.
* **`CREDITS`**. Added BWV 914 to the existing Bach sources and retained all Kellner, Royer, Rameau and Mozart edition, attribution and licensing details. The imported milestone reports and listening guides retain their original branch-specific directions and spelling. Use the [current catalogue](../../README.md#songs) for navigation.

All four files use TUMBLEFLY 7. No music, format, controls, DSP, render allocation, locking, platform or device setup changes. No changes to `proto/`.

## Compatibility and verification

Built desktop players from read-only Git archives in `build/integration/` using each snapshot’s own `./build.sh desktop`. Each executable had the two identical factory samples beside it. The [comparison script](../../build/integration/compat.py) used whole-song 48 kHz 24-bit WAV export with stems, checked output names and ran `cmp` on every file including its header.

| Reference | Inputs | Masters | Stems |
| --- | --- | ---: | ---: |
| `baa0625` | 16 built-ins, both fixtures, four single-note BRICKSYNTH 1–4 probes, incoming owner and startup files | 24 | 106 |
| Four source branch players | One imported piece per player | 4 | 14 |
| Total | [Comparison log](../../build/integration/compat.log) | 28 | 120 |

The [reference](../../build/integration/before.sha) and [integrated](../../build/integration/after.sha) manifests both hash to `b2aa43522d8841ba071cc047290ce551b2efc481ee5d043191c3bffe47ff7623` (SHA-256). Separately, the [original baseline comparison](../../build/integration/legacy.log) against a fresh `09f1620` build matched all 114 outputs for its 15 built-ins, both fixtures and four probes. This is overlapping coverage. The PCM goldens remain `c29d9a0b`, BRICKSYNTH 3 demo `d8ff59a9` and startup DEMO `63078316`.

* [make test](../../build/integration/test.log) passed. Includes score checks, Vary across the full catalogue, audio, recording and budget tests.
* [make sanitize](../../build/integration/san-parallel.log) passed the full suite with ASan and UBSan. The [first run](../../build/integration/sanitize.log) received SIGTERM during Tutorial 2. I restarted the entire target with eight parallel jobs in an isolated copy under `build/integration/san/` and a 32 MiB ASan quarantine. The instrumented song tests saw maxima above 2.55 ms in WINTER, LE VERTIGO and HORN RONDO, peaking at 4.595 ms in HORN RONDO. All stayed within the 5.333 ms period. Both normal and sanitized tests used a [local GCC driver](../../build/integration/fastgcc) to reuse engine objects by compiler flags, including separate tutorial hooks. Release builds used the standard scripts.
* [make ui-test](../../build/integration/ui.log) passed with dummy SDL, fake audio endpoints and PTYs. Checked 5,427 label layers with zero collisions or overflows.
* [make readme-check](../../build/integration/readme.log) matched the preset catalogue and checked 353 local links including 264 anchors and 22 song files.
* All six [listen targets](../../build/integration/listen.log) passed repeat render comparisons and [36 WAV checksums](../../build/integration/listen-check.log) verified. The master files for the new pieces also match the comparison manifests.
* [Brick](../../build/integration/brick-final.log) and [desktop](../../build/integration/desktop-final.log) release scripts and [make brick-bench-pack](../../build/integration/pack.log) built without warnings. Rebuilding after merging credits produced identical executables. [ELF inspection](../../build/integration/elf.log) found AArch64 and at most GLIBC_2.29 in the app and all 12 probes. The app requires SDL2, libm and libc. The probes use libm and libc, plus libpthread for the general budget test.
* [Archive checks](../../build/integration/payload.log) matched all 26 regular files in [brick-bench.tar.gz](../../build/brick-bench.tar.gz) and verified both builds’ songs and credits. [Package and upgrade tests](../../build/integration/packages.log) via `python3 tools/package.py` and `python3 tests/packages.py` passed for TrimUI, NextUI and PortMaster. ShellCheck was unavailable.

## Screens and hashes

No checked-in golden hash changed. The [PNG comparison](../../build/integration/screens.log) found 1,119 files, up from 1,083. The 36 additions are the four new songs on three screens at three sizes. All 427 stored RGB hashes passed.

Five **non-golden** Load Song captures moved the scrollbar thumb within a four-pixel-wide strip. WINTER went from one quarter to one eighth of the interval after BRIGHT CALLS, and KELLNER from one half to one quarter. Normal WINTER rounds to the same pixel. The [pixel bounds](../../build/integration/areas.log) show the thumb changes in small and square WINTER and all three KELLNER sizes. Of the other 25 differences in PNGs outside the golden set, 24 also varied between two runs of the unchanged baseline. The remaining small export capture shows 24% progress instead of 22% while the export worker runs.

I also ran the UI suite on each incoming branch. [All 24 PLAY and VIEW comparisons](../../build/integration/song-screens.log) were pixel-identical. For Load Song, BACH FUGUE matched, and LE VERTIGO and HORN RONDO differed only at the scrollbar. M61 took the RAMEAU PRELUDE capture over the previous WINTER performance. Here all six menu captures share the same stopped starting screen. None of these new captures has a stored golden.

| Piece | Load Song | PLAY | VIEW |
| --- | --- | --- | --- |
| Winter | [Normal](../../build/winter-load.png) · [Small](../../build/small-winter-load.png) · [Square](../../build/square-winter-load.png) | [Normal](../../build/winter-play.png) · [Small](../../build/small-winter-play.png) · [Square](../../build/square-winter-play.png) | [Normal](../../build/winter-view.png) · [Small](../../build/small-winter-view.png) · [Square](../../build/square-winter-view.png) |
| Kellner Fantasia | [Normal](../../build/kellner-load.png) · [Small](../../build/small-kellner-load.png) · [Square](../../build/square-kellner-load.png) | [Normal](../../build/kellner-play.png) · [Small](../../build/small-kellner-play.png) · [Square](../../build/square-kellner-play.png) | [Normal](../../build/kellner-view.png) · [Small](../../build/small-kellner-view.png) · [Square](../../build/square-kellner-view.png) |
| Le Vertigo | [Normal](../../build/vertige-load.png) · [Small](../../build/small-vertige-load.png) · [Square](../../build/square-vertige-load.png) | [Normal](../../build/vertige-play.png) · [Small](../../build/small-vertige-play.png) · [Square](../../build/square-vertige-play.png) | [Normal](../../build/vertige-view.png) · [Small](../../build/small-vertige-view.png) · [Square](../../build/square-vertige-view.png) |
| Rameau Prelude | [Normal](../../build/rameau-load.png) · [Small](../../build/small-rameau-load.png) · [Square](../../build/square-rameau-load.png) | [Normal](../../build/rameau-play.png) · [Small](../../build/small-rameau-play.png) · [Square](../../build/square-rameau-play.png) | [Normal](../../build/rameau-view.png) · [Small](../../build/small-rameau-view.png) · [Square](../../build/square-rameau-view.png) |
| Bach Fugue | [Normal](../../build/fugue-load.png) · [Small](../../build/small-fugue-load.png) · [Square](../../build/square-fugue-load.png) | [Normal](../../build/fugue-play.png) · [Small](../../build/small-fugue-play.png) · [Square](../../build/square-fugue-play.png) | [Normal](../../build/fugue-view.png) · [Small](../../build/small-fugue-view.png) · [Square](../../build/square-fugue-view.png) |
| Horn Rondo | [Normal](../../build/rondo-load.png) · [Small](../../build/small-rondo-load.png) · [Square](../../build/square-rondo-load.png) | [Normal](../../build/rondo-play.png) · [Small](../../build/small-rondo-play.png) · [Square](../../build/square-rondo-play.png) | [Normal](../../build/rondo-view.png) · [Small](../../build/small-rondo-view.png) · [Square](../../build/square-rondo-view.png) |

## Desktop budget

Intel Core Ultra 9 285HX, CPU 6, GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`. The [baseline](../../build/integration/baa0625/before.log) and [integrated](../../build/integration/after.log) measurements used separate builds of `tests/budget.c`. An initial baseline launch lacked `build/record-fixture/`. I created that directory and reran the whole benchmark. The last two columns are a consecutive [before](../../build/integration/repeat-before.log) and [after](../../build/integration/repeat-after.log) pair.

| Workload | Before | After | Repeat before | Repeat after |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools, × real time | 119.71 | 83.35 | 97.27 | 95.46 |
| Demo benchmark, × real time | 126.86 | 122.05 | 109.01 | 92.89 |
| Eight tracks + REC + monitor, × real time | 44.75 | 43.76 | 37.83 | 30.03 |
| Full FX + Motion + 32 granular voices + REC, × real time | 26.93 | 25.19 | 22.89 | 20.31 |
| Eight tracks + REC, VIEW on, means in µs | 116.26 / 116.54 | 122.60 / 121.95 | 137.71 / 137.59 | 159.51 / 159.54 |
| Largest of four VIEW off/on maxima, ms | 0.368 | 0.360 | 0.167 | 0.189 |

All four runs recorded zero late blocks and zero REC drops. The after runs were slower on this shared host while other jobs ran. The two budget executables compared byte for byte equal, SHA-256 `be317043010af0b4aba7928e553ae4a357c7dca769c6072624788349cf5aebdb`. These figures show run-to-run variability in the same code. They do not measure UI cost.

The optimized song tests timed 256-frame blocks. Each row gives the largest per-scene mean, p95 and maximum independently, in microseconds. All six had zero late blocks.

| Song | Blocks | Peak voices | Highest mean | Highest p95 | Maximum |
| --- | ---: | ---: | ---: | ---: | ---: |
| Winter | 93,514 | 13 | 35.3 | 42.5 | 1,056.6 |
| Kellner Fantasia | 29,742 | 6 | 15.5 | 19.7 | 215.2 |
| Le Vertigo | 50,326 | 8 | 37.5 | 43.8 | 376.8 |
| Rameau Prelude | 18,975 | 9 | 19.1 | 28.8 | 820.2 |
| Bach Fugue | 27,000 | 8 | 16.9 | 25.6 | 370.8 |
| Horn Rondo | 41,384 | 14 | 42.7 | 52.1 | 62.3 |

## Checks for the device

Run the six [song probes](../MANUAL.md#code-and-credits) from the writable extracted `brick-bench/` directory. Check direct scene starts and full playback with REC, monitoring and VIEW, especially Horn Rondo’s 14-voice passages. Does audio stay near 33% of a core, with a 1.76 ms mean, maximum at or below 2.55 ms, no late callbacks or drops and UI around 7–16%? Check the closely spaced scrollbar positions and long labels on the physical display.

No device, live sound device, physical controls or listening evaluation were used. Hardware timing and speaker balance remain unverified. Evidence under `build/` is local.
