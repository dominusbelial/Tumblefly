<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M68a · Portable USB WAV

19 December 2026 · `tf-m68` from `e67531c`

**Menu → Export** opens in **Standard**. On **Preset**, press **A**, choose **USB WAV** and confirm with **A**. The preview shows the full song at Original level, duration, number of files, total decimal MB and the proposed master filename. **Start** confirms the labels and renders. The handheld writes to its usual `exports/` folder. Use **Menu → Transfer** to download finished files, then copy them to the USB drive.

[Controls](../MANUAL.md#export-a-song-or-score-a-video) · [CLI](../MANUAL.md#playback-and-offline-export) · [Demo master](../../build/m68a/verified/demo/DEMO%20112.wav) · [Screenshots](../../build/m68a/screens.tar.gz)

## Controls and file contract

- **Up/Down** moves between rows. **A** opens the title keyboard or a picker. **B** backs out. **Y** shows help. On Title use **A** to type, **X** to erase and **Start** or OK to accept. The suggestion uses the variation title, built-in label or `Idea NN` from the slot, falling back to 01. The keyboard uses the sample editor’s uppercase alphabet. CLI titles retain case.
- **BPM** defaults to Auto. A tick-zero tracker command can establish a different steady tempo. Scene order, ramps and later tracker commands can make tempo variable. Auto omits a changing tempo and flags it. Choose Omit or a label of 40–300. **X** jumps to the effective BPM or the current song BPM for a variable piece. Left/right jump ten. The label leaves audio timing alone.
- **Key** starts at Omit. The picker spells out major, minor and flats. Files use short forms such as `Am` and `Bbm`. The preview warns about nonstandard tuning, Lift and scene root or scale differences. There is no pitch inference. **Stems** starts off. Turn it on to include the usual dry taps, one per enabled track across the order. **L/R** steps through the actual proposed leaves. **B** during a USB job requests cancellation.
- Each visit starts a fresh request. Standard keeps the saved `Song.output` controls, numbered names and `-Tn.wav` stems. USB never changes those fields or `Song.title`. Simple mode, global shortcuts, song records, version, REC and live DSP are unchanged. Full uses the existing one-cycle or one-order clock including the arranged release. No range, loop, hit, beat extension, loudness pass or new music is included.
- The CLI takes an **existing directory** for USB. For example, `build/desktop/tumblefly --render app/songs/demo.tfly build/ --usb --title "First-Take A" --key Bbm --stems` writes `First-Take A 112 Bbm.wav` and three aligned tracks. Use `--bpm omit` or an integer to override Auto. USB rejects Standard length, depth, rate and score options. Interrupt and termination signals use the same cancellation path.

## Implementation by file

| Files | Change |
|---|---|
| `src/engine/usb.h`, `usb.c` | Share request, set plan, title validation, flat key labels, asset checks, free-space check, take choice, temporary file ownership and publication across CLI and UI. |
| `src/engine/engine.h`, `wav.c` | Accept local planning settings, track effective tempo, share the existing WAV stream and converter, poll cancellation off the audio callback and roll back newly published Standard stems on a later failure. |
| `src/main.c`, `src/engine/bank.c` | Parse USB options before loading, scan samples without persisting slot assignments in USB mode, print planned leaves and size, report failures and handle cancellation. |
| `src/ui/ui.h`, `editor.c`, `jobs.c` | Share the built-in label lookup and title suggestion, keep temporary choices on the job, preview against the pre-scene base, check again at Start, wait for stop acknowledgment, render the snapshot on the worker and refresh the proposed take. |
| `src/ui/library.c`, `draw.c`, `small.h` | Reuse the name editor with separate buffers and length limits. Add the preset, USB preview, scrolling choices, help, hints, progress and errors. |
| `src/ui/transfer.c` | Supply a quoted download filename on full and ranged export responses. Retain flat read-only exports, the existing path filter and the browser’s URL encoding. |
| `Makefile`, `tests/usb.c`, `tests/usb_cli.py` | Add `usb-test` to the engine suite and `usb-cli-test` for the built desktop application. |
| `tests/ui.c`, `tests/screens.py`, `tests/transfer.py` | Drive real controls and worker, capture all layouts and verify loopback listing, GET, ranges and browser filename header. |
| `README.md`, `docs/MANUAL.md`, this report | Document controls, defaults, storage, names, recovery, CLI and verification. |

## Storage and failure handling

Every USB file has a canonical 44-byte RIFF/WAVE header, format 1, two channels, 44,100 frames/s, 16 bits, four bytes/frame and no extra chunks. File length is strictly below 2,000,000,000 bytes. The free-space check reserves the entire set twice plus 4 MiB for allocation rounding and directory growth. It uses available blocks on the destination filesystem. Missing referenced samples, maps or packs block USB export. This check covers stored instrument banks, including inactive patches. Standard retains its existing fallback behavior.

Titles allow ASCII letters, digits, spaces and hyphens. Separator runs collapse, outer separators drop out, and empty and DOS device names fail. The 43-character limit reserves space for ` 300 Bbm 9999 T8.wav` within 63 bytes. A single scan marks occupied takes case-insensitively, including stale temporary names. A stem conflict also advances the master. A changed name, mask or total at Start requires review before writing.

The worker opens temporary leaves exclusively relative to one directory descriptor, checks stream errors, flushes, syncs and closes, rechecks case aliases and uses Linux no-replace renames, master last. It checks file identity before rollback. Cancellation or a handled write or publish error removes the job’s temporaries and previously published parts. Standard keeps explicit CLI overwrites and rolls back newly created stems. A directory of separate files has no all-or-nothing power-loss guarantee. Sudden removal or power loss may leave partial parts or temporary files. The next job skips occupied names. On a case-sensitive filesystem a separate writer could still add a differently cased alias between the final scan and rename.

## Screenshots

The UI harness produced 36 PNGs under `build/`. The square layout uses a letterboxed canvas.

| View | Normal 1024 × 768 | Small 640 × 480 | Square 720 × 720 |
|---|---|---|---|
| Standard | [Normal](../../build/usb-standard.png) | [Small](../../build/small-usb-standard.png) | [Square](../../build/square-usb-standard.png) |
| Preset | [Normal](../../build/usb-preset.png) | [Small](../../build/small-usb-preset.png) | [Square](../../build/square-usb-preset.png) |
| Title | [Normal](../../build/usb-title.png) | [Small](../../build/small-usb-title.png) | [Square](../../build/square-usb-title.png) |
| BPM | [Normal](../../build/usb-bpm.png) | [Small](../../build/small-usb-bpm.png) | [Square](../../build/square-usb-bpm.png) |
| Key | [Normal](../../build/usb-key.png) | [Small](../../build/small-usb-key.png) | [Square](../../build/square-usb-key.png) |
| Stems | [Normal](../../build/usb-stems.png) | [Small](../../build/small-usb-stems.png) | [Square](../../build/square-usb-stems.png) |
| Master preview | [Normal](../../build/usb-plan.png) | [Small](../../build/small-usb-plan.png) | [Square](../../build/square-usb-plan.png) |
| Stem preview | [Normal](../../build/usb-track.png) | [Small](../../build/small-usb-track.png) | [Square](../../build/square-usb-track.png) |
| Tempo and key warnings | [Normal](../../build/usb-variable.png) | [Small](../../build/small-usb-variable.png) | [Square](../../build/square-usb-variable.png) |
| Oversize | [Normal](../../build/usb-limit.png) | [Small](../../build/small-usb-limit.png) | [Square](../../build/square-usb-limit.png) |
| Rendering | [Normal](../../build/usb-progress.png) | [Small](../../build/small-usb-progress.png) | [Square](../../build/square-usb-progress.png) |
| Help | [Normal](../../build/usb-help.png) | [Small](../../build/small-usb-help.png) | [Square](../../build/square-usb-help.png) |

## Verification

[make test](../../build/m68a/test-final.log), [make sanitize](../../build/m68a/sanitize.log), [make ui-test](../../build/m68a/ui-final.log), [make sanitize-ui](../../build/m68a/sanitize-ui.log), [make usb-cli-test](../../build/m68a/cli-final.log) and [make readme-check](../../build/m68a/readme.log) passed. The optional external sound pack was absent. The core sanitizer run began before the last publication refinements, so I also reran the final USB and Standard rollback tests under ASan and UBSan.

**Compatibility.** I built the unmodified desktop application before editing and rendered all 26 bundled songs, both fixtures and eight generated BRICKSYNTH v1–8 exercises, whole song with stems and inherited rate/depth. **171/171 Standard files** matched SHA-256 including startup. PCM goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`. [Baseline manifest](../../build/m68a/original.sha) · [Final manifest](../../build/m68a/current.sha) · [Inputs and commands](../../build/m68a/compare.sh)

**USB.** I repeated all 36 inputs and compared **171/171 files** byte for byte with Standard forced to 44.1 kHz and 16 bits, including the full headers. The demo produces 94,500 frames versus 102,857 at 48 kHz. The tutorial produces 7,769,629 versus 8,456,739 and correctly drops the automatic BPM. FFmpeg, libsndfile and Python wave decoded the same demo PCM. [Per-song results](../../build/m68a/verified.log) · [USB hashes](../../build/m68a/usb.sha) · [Comparison program](../../build/m68a/verify.py)

- [Engine suite](../../build/m68a/test-final.log) and [USB sanitizer repeat](../../build/m68a/usb-sanitize.log) cover a first-step tempo override, changes, scene ramps and Lift, missing assets and directory, 2 GB boundary, whole-set free space via injected `fstatvfs`, a 1 KiB file limit for write failure, stale temporary ownership, cancellation, and late conflicts at every publish position including the master. The Standard master failure also rolls back newly created parts. An [additional stress run](../../build/m68a/takes.log) filled 9,998 takes with mixed-case stem and temporary names, checked the last 63-byte leaf, then verified exhaustion.
- [CLI checks](../../build/m68a/cli-final.log) cover invalid combinations and names, absence of slot-file writes, auto and omitted labels, flat minor key, shared take suffixes, exact PCM, and a termination signal while the tutorial is writing.
- [UI suite](../../build/m68a/ui-final.log) used dummy SDL audio/video, fake inputs and pipes. It exercised all new rows, worker completion and cancellation, scene-base timing, stem alignment, oversize warnings and unchanged song state. **5,589 label layers, zero collisions or overflows.** The first new test compared a different fixture with the demo’s frame count. I moved it to the demo fixture and reran it. Existing pixel goldens were retained. [README check](../../build/m68a/readme.log)
- [Browser download](../../build/m68a/browser.log) used Chrome 159 headless, a fresh temporary profile and the loopback-only Transfer test server. I opened the PIN fragment, selected the real Exports link and verified the saved name `First-Take A 112 Bbm T3.wav` and all 378,044 bytes. The local Chrome sandbox helper was unavailable, so this isolated check used Chrome’s no-sandbox option with external host resolution blocked. The normal HTTP suite also exercises range responses and rejects writes into Exports.
- [Brick build](../../build/m68a/brick.log) and [desktop build](../../build/m68a/desktop.log) used the stock `./build.sh` and `./build.sh desktop` toolchains with zero compiler warnings. [ELF checks](../../build/m68a/elf.log) show AArch64 and x86-64 PIE, maximum GLIBC 2.29 on both, with only SDL2, libm and libc. No audio callback sources changed. File I/O, allocation and cancellation checks are outside the live render path.
- [Sanitized UI suite](../../build/m68a/sanitize-ui.log) passed with ASan and UBSan. The engine suites used a [local GCC wrapper](../../build/m68a/cc) to reuse objects keyed by engine sources, headers and compiler flags. The repeat release suite and sanitized UI ran in separate copies under this worktree to avoid sharing test outputs. The isolated USB sanitizer repeat includes the final sync and Standard rollback checks.

## Desktop budget

Intel Core Ultra 9 285HX, GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, 48 kHz, 256 frames. I compiled [tests/budget.c](../../tests/budget.c) before and after the change. An initial serial run overlapped changing build and test loads. The [serial results](../../build/m68a/stats.log) varied widely, including late blocks on both builds. I repeated four simultaneous baseline/candidate pairs on CPUs 6 and 7, swapping cores after each pair, with separate recording directories. [Paired measurements](../../build/m68a/paired-stats.log) · [Runner](../../build/m68a/paired.sh)

| Workload | e67531c | TF-M68a |
|---|---:|---:|
| Owner fixture, median × real time | 116.15 | 115.92 |
| Prism Drift, median × real time | 130.98 | 131.53 |
| Eight-track worst + REC + monitor, median × real time | 43.83 | 43.88 |
| Full FX + Motion + Granular 32 + REC + monitor, median × real time | 26.02 | 25.86 |
| REC + monitor, VIEW off, median mean / worst maximum µs | 116.87 / 151 | 117.26 / 155 |
| REC + monitor, VIEW on, median mean / worst maximum µs | 116.70 / 173 | 117.23 / 152 |

Each VIEW state has eight measurements per build. The paired runs had zero late blocks and zero recording drops. Median changes were below 1% across these workloads. These are desktop measurements. They do not establish the device budget.

## Device handoff

- Does the actual card support exclusive creation, file sync and no-replace rename? Check a nearly full card, a stale temporary, a differently cased stem, cancellation on a long arrangement and retry. Verify the next take, free-space warning, master-last visibility and cleanup.
- Check a 63-byte name on the handheld, then retrieve a master and stem over physical Wi-Fi. Do the target DJ libraries and USB player show the expected names, duration, first attack and release? Verify ramps do not gain a spurious BPM label.
- Repeat eight-track REC and VIEW on the Brick. Check mean load near one third of a core, callback maximum near 2.55 ms, no overruns and UI load around 7–16%. Check responsiveness while scanning a crowded exports directory.

No device, real sound endpoint, physical USB media, hardware player or commercial DJ library was used. No subjective listening or hardware performance claim is made. Work remains uncommitted in the requested worktree.
