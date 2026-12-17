<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M57 · Song capacity

Worktree `tf-m57`, baseline `c722271` including TF-M56a. **2,048 phrases, 256 chains, 256 sequence rows**. Even if all 1,194 links in the [Winter layout](../plans/TF-M56-PLAN.md) need distinct phrases, that leaves 854 phrases and 166 chains after its 90 chains. Its 15 planned rows fit easily. This is a storage result. The score, its sound and its real-time performance remain future work. No song or instrument ships with this change.

## Representation and files

* `src/engine/engine.h` defines the limits and an eight-byte Step with an asserted size. `make_step`, `step_fields` and `step_from_fields` keep the editor and file order separate from storage order. All six fields use ordinary integer accesses. The 5-byte StepRule is unchanged. A complete phrase including rules takes 1,248 bytes, down from 2,784.
* `src/engine/song.c` checks the parsed integers **before** narrowing and explicitly supplies zero offset for versions 1–3. The writer reconstructs the logical fields. The song hash still follows canonical text.
* `src/engine/engine.c` covers dispatch, timing, repeats, fills, preview and audition. Chance and density keep the original 128-phrase stride for legacy IDs. Higher IDs use separate stream numbers from 1,024 onward. `arpeggiator.c`, `duet.c`, `forces.c`, `generators.c`, `models.c`, `motion.c` and `tools.c` read or construct named fields. `notes.c` and `wav.c` use the same cells for recording, free-space checks and export.
* `src/engine/vary.c` preserves groove stream IDs 128–135 for tracks and skips them when assigning streams to new phrases. Only Here first searches the original 16 IDs on that track, then the shared extension starting at hex 80. It reserves links, unlinked music and rules and requires room for the complete copy. The existing full-storage prompt offers Everywhere or cancel. `tools/vary.c` accepts three hex digits for phrase scope and checks the value.
* `src/platform/queue.h` limits audio-side copies on ordinary edits as described below. `src/main.c` gives the startup Song static storage. `src/ui/editor.c` initializes the UI in place, edits through full-width integers and writes validated fields back. `draw.c` widens three-digit link cells and allocates the temporary picker example at setup. `simple.c`, `jobs.c` and `library.c` use compact fields for track, recording and browser operations.
* `tools/bach.c`, `bow_listen.c`, `bow_texture.h`, `kitdemo.c`, `metal_listen.c`, `sounds.c` and the three tutorial generators now construct compact cells. `Makefile` adds the capacity test, cleanup and A53 probe. README edits cover linking, scoped copies and the file ranges.

| Logical field | Storage | Accepted values |
| --- | --- | --- |
| Note | int16_t | −1 empty, 0–127 MIDI, 128 off |
| Instrument | uint8_t | 0–63 |
| Level | uint8_t | 0–100 |
| Effect | uint8_t | 0–7, version 1 excludes gate |
| Value | uint16_t | Gate 0–65,535 from v4, up to 255 in v2/v3. Tempo 40–300. Others 0–255 |
| Offset | uint8_t | 0–5, always 0 for tempo |

A signed byte cannot represent both note sentinels. The two 16-bit fields sit together and four bytes follow without padding. The complete grid takes 2,555,904 bytes. A power of two above 2,048 would put the Song past the existing 16-bit history chunk index. This size needs 51,622 chunks and fits the existing journal.

## Controls and compatibility

No new screen, control or Simple mode choice. Hold **A** and use left/right for one link ID or up/down for 16. **Select + B** unlinks. Rows and chains show 00–FF, phrases 00–7FF. The existing hint bar, help and pickers still apply. The grid widens above FF. The phrase editor, step overlay and scoped Vary retain the full ID.

Saves remain decimal `TUMBLEFLY 7` or `8` with the same records, including `#tf-step` and the Vary recipe. Both readers in M57 (TUMBLEFLY and BRICKSYNTH headers) accept the expanded ranges for versions 7–8. Versions 1–6 keep the old 0–127 IDs. No new record or version is needed because a reader that enforces the previous ranges fails explicitly.

The actual TF-M56a executable rejected a high chain in order, a high chain definition, a high phrase link, a step, a lane and a rule, each isolated on line 4. It also rejected files whose only high ID was the saved phrase or chain scope on line 58. The dense v7 and v8 probes failed at line 1,032. The CLI exits 1 with `Invalid song at line N`. Loading is transactional. There is no partial playback or truncation. Startup selects an existing autosave before demo and exits on a load error. Back it up before downgrading. Sharing with that build requires every serialized ID below 128, including unlinked cells, rules and recipe targets. [Reader trials](../../build/m57/reader.log) and [v8](../../build/m57/reader8.log) cover this specific baseline.

## Memory and the callback

Bytes from [size symbols](../../build/m57/sizes.c) compiled in both build images and measured with `nm -S`. Both ABIs gave the same layouts. History limits are calculated from those sizes. Subcomponents in the table overlap their enclosing structures.

| Bytes | x86-64 before | x86-64 M57 | AArch64 before | AArch64 M57 |
| --- | ---: | ---: | ---: | ---: |
| Step | 24 | 8 | 24 | 8 |
| Song | 1,096,024 | 3,303,768 | 1,096,024 | 3,303,768 |
| Engine including Song | 7,004,152 | 9,232,248 | 7,004,152 | 9,232,248 |
| Engine pass counters | 4,096 | 65,536 | 4,096 | 65,536 |
| Recording | 36,880 | 12,304 | 36,880 | 12,304 |
| SceneState | 36,720 | 36,720 | 36,720 | 36,720 |
| SongScene | 37,112 | 37,112 | 37,112 | 37,112 |
| Arrangement | 594,000 | 594,000 | 594,000 | 594,000 |
| Queue, 16 scene states | 587,520 | 587,520 | 587,520 | 587,520 |
| Queue, 16 Song snapshots | 17,536,384 | 52,860,288 | 17,536,384 | 52,860,288 |
| Queue, extra Vary image | 1,096,024 | 3,303,768 | 1,096,024 | 3,303,768 |
| Entire Queue including audition and outgoing engines | 34,947,280 | 76,910,688 | 34,947,280 | 76,910,688 |
| UI including inline History | 1,991,424 | 4,199,168 | 1,991,424 | 4,199,168 |
| History metadata | 4,824 | 4,824 | 4,824 | 4,824 |
| History hard limit including current image | 68,204,888 | 70,412,632 | 68,204,888 | 70,412,632 |
| Full-image edits plus current and metadata | 67,958,312 | 69,383,952 | 67,958,312 | 69,383,952 |

**Undo verified.** TF-M56a's `src/ui/history.c` is unchanged. It counts 66 bytes per changed 64-byte chunk, or one actual Song for a dense edit, plus metadata and the current Song. Allocator overhead is outside this bound. In `tests/ui.c`, 107 tempo edits retained the latest 100 at 3,315,192 bytes (previously 1,107,448). Undo stopped after the first seven and redo returned to 107. The dense test checks the limit after every edit including the final partial chunk. Of 101 dense edits, 20 fit versus 61 before. Undo reaches state 81 and redo reaches 101.

**Estimated Brick residency.** The fixed Queue, live Engine, UI, startup Song and 21,104-byte Bank total 89.3 MiB assuming every page is touched, up from 43.0 MiB. Full history adds up to 67.1 MiB excluding its inline metadata, bringing this to 156.5 MiB. Allowing two recording undo images, two Vary images and two export engines together gives 186.7 MiB. With an estimated 16–32 MiB for runtime, stacks, temporary storage and display resources, plan for **203–219 MiB** with a full song and history before external PCM. Opening the live looper can add about 52 MiB for its 13,600,000 stereo frames. External WAVs, maps, packs, OS and filesystem cache need their own space. This estimate does not guarantee that every optional bank can be filled simultaneously on 1 GB. Actual Brick RSS is unmeasured. A53 GCC stack reports show 4,199,776 bytes in `run_app` and 400 in `ui_init`. Check the launcher stack limit on device.

**Edit traffic.** The UI still publishes a complete snapshot in order, 2,709,768 bytes without arrangement or 3,303,768 with it. Before reuse it compares the last published grid in 64 pages of 32 phrases. Audio never writes the ring's grid. A 64-bit mask tells audio which pages to apply. For an unarranged edit the former fixed 502,024-byte audio copy becomes 153,860 bytes plus 39,936 per changed page, typically 193,796 for one note. Add 594,000 for an arrangement or to clear a previous one. First sync, a sync after Vary preview and all-page changes can copy the whole grid. Browse freezes the selected track's reachable phrases and isolated loop. Fades still copy reachable and delayed phrases. Large Vary swaps, fully linked fades, full publication and UI history scans warrant on-device timing. No allocation or lock was added to rendering.

## Compatibility evidence

Built the baseline from an archive of `c722271` inside this worktree. Compared all 13 shipped songs including the BRICKSYNTH 3 demo, both fixtures and three explicit BRICKSYNTH probes. These cover v1 four-track migration and v2/v4 lane 5, chain and phrase 127, gate 255 and the v4 offset 5. The [render script](../../build/m57/render.sh) used whole-song 48 kHz 24-bit WAV export with stems on both desktop binaries. The [float harness](../../build/m57/compat.c) also ran two offline engines per song through the full plan, including arranged tails. It compared every stereo float in 256-frame blocks against 19 + 237 splits, shortening blocks at boundaries, and compared each block's final dry stem state. WAV comparisons cover every exported stem frame.

| Result | SHA-256 of identical before and after evidence |
| --- | --- |
| [96 master and stem WAV hashes](../../build/m57/new.sha) | `d6bcf3994bac96ca2aba165ee2b1f659db0ffea783389f6ff97621cc526891cc` |
| [18 canonical save hashes](../../build/m57/new.canonical) | `1f93abd3e50245a444b68df434a33ad96125e2eaf410f4347d3d10a55535d864` |
| [18 song hashes, frame counts, float and stem hashes](../../build/m57/new.compat) | `d478ab22e294674ff7c452391031378808c4ba4a8a70d51e56beba8478bbefad` |

The matching baseline files use `old` in place of `new`. Startup demo PCM is still `63078316`. The existing owner 107 + 149 split check also passes. [54 CLI Vary saves](../../build/m57/vary-cmp.log) matched the old tool byte for byte across the same corpus with seeds 1, 1972 and 20261217. M57 also accepted `phrase:7FF` and `chain:FF` and rejected `phrase:800` and `chain:100`.

## Capacity and regression tests

* `tests/capacity.c` generates [build/capacity.tfly](../../build/capacity.tfly) only in the test workspace. All 256 × 8 order cells, 4,096 links, 196,608 lane cells and their rules are occupied. T1 plays at 300 BPM. The test compares the loaded Song in memory and the Make target compares canonical saves. It plays the final row through 1,536 attacks ending at MIDI 127 on lane six, loops 7FF, and exports the final phrase as a 38,400-frame master and stem. A separate [whole-file render](../../build/m57/full.log) produced exactly 157,286,400 stereo frames, 4,096 bars or 54 min 36.8 s. The synthetic fixture exercises storage and addressing, with the multi-track CPU load covered separately.
* The same test forces track, phrase and chain Only Here into the last free IDs, checks rule copying and replay after save/load, inserts a recording into row FF, and checks full storage and malformed input leave the destination intact. `tests/test.c` adds queue wrap, last-page rule edit and clear, preview invalidation and isolated loop audition. `tests/midi_out.c` runs MIDI dispatch through FF and 7FF. `tests/vary.c` fills the extended pool before checking exhaustion.
* `tests/ui.c` exercises high links, 65,535 gate, offset 5, step picker, clear, undo, sync and scoped Vary. Serial tests reuse a reset Queue and large fixtures live off the stack. `tests/screens.py` checks the twelve additional captures. Existing goldens are unchanged. **5,280 label layers, zero collisions or overflows.**
* `tests/metal.c` keeps the previous memory guard outside the resized arrays. The budget, metal_budget and bow_budget drivers, amp, arpeggiator, arrangement, baroque, bow, harmony, looper, master, performance, ratchets, record, rhythm, soundpack, sources, sticks, tuning and tutorial2/3 tests use the new representation or storage duration.

| Screen | Standard | Small | Square |
| --- | --- | --- | --- |
| Chain | [PNG](../../build/capacity-chain.png) | [PNG](../../build/small-capacity-chain.png) | [PNG](../../build/square-capacity-chain.png) |
| Phrase | [PNG](../../build/capacity-phrase.png) | [PNG](../../build/small-capacity-phrase.png) | [PNG](../../build/square-capacity-phrase.png) |
| Step | [PNG](../../build/capacity-step.png) | [PNG](../../build/small-capacity-step.png) | [PNG](../../build/square-capacity-step.png) |
| Vary | [PNG](../../build/capacity-vary.png) | [PNG](../../build/small-capacity-vary.png) | [PNG](../../build/square-capacity-vary.png) |

## Timing

Desktop Intel Core Ultra 9 285HX, GCC 15.2.0, C11, `-O3 -fno-math-errno -ffp-contract=off`, pinned to CPU 6. Other tests were running on the host. The two paired budget runs used old, new, new, old order. Values below average the run results and use the largest reported maximum. [Before](../../build/m57/budget-old3.log), [after](../../build/m57/budget-new3.log), [repeat after](../../build/m57/budget-new4.log), [repeat before](../../build/m57/budget-old4.log).

| tests/budget.c | Before | M57 |
| --- | ---: | ---: |
| Owner four tools, × real time | 107.91 | 119.03 |
| Demo, × real time | 122.83 | 133.16 |
| Worst eight tracks + REC + monitor, × real time | 39.94 | 44.56 |
| Same load VIEW off, mean / max µs | 126.60 / 475 | 116.45 / 450 |
| Same load VIEW on, mean / max µs | 126.47 / 449 | 116.01 / 445 |
| Owner FADE, × real time / max µs | 59.35 / 466 | 62.79 / 450 |
| Owner FADE + FX + ramp, × real time / max µs | 51.08 / 486 | 54.46 / 473 |

Metal results are medians of six runs per build, eight amps at 240 BPM. Each pair shows mean / p95 in µs per 256 frames. [Summary](../../build/m57/timings.txt) and raw `build/m57/metal_budget-{old,new}{3..8}.log` include the other speeds and loads.

| tests/metal_budget.c | Before | M57 |
| --- | ---: | ---: |
| x2 | 91.17 / 130.92 | 90.72 / 129.34 |
| x4 | 119.59 / 153.57 | 120.33 / 154.42 |
| Switch | 123.66 / 238.52 | 124.86 / 241.50 |
| Fade B | 120.47 / 155.61 | 120.38 / 155.01 |
| Sustain | 81.68 / 88.01 | 81.48 / 87.22 |

Zero late blocks and zero drops in the paired recording measurements and all 372 metal cases per build. No consistent steady-state slowdown emerged. The small x4 and switch increases fall inside the run spread. Scene entry deserves a separate check. Median switch entry rose from 154 to 169 µs and fade B from 266 to 285 µs. The largest single metal callback increased from 647 µs to **4,249 µs** in [stereo, six amps, 220 BPM](../../build/m57/metal_budget-new3.log), below the 5,333 µs deadline. That spike did not recur in five more passes. Its cause is unverified. Desktop means cannot establish the A53 maximum.

**Load and save estimate.** The file with a full grid and rules is 12,159,582 bytes, about 11.6 MiB. [Five warm desktop trials](../../build/m57/io.log) gave median load 107 ms (104–114) and save 77 ms (76–78). For planning, assume 10–20× CPU time around the prior Ensemble ratio of roughly 14× and 10–30 MiB/s effective sequential SD throughput. Adding 0.39–1.16 s of I/O gives **1.5–3.3 s to load and 1.2–2.7 s to save** on the Brick. This is a rough projection across different workloads. Caching, optional metadata, sample loading and SD stalls can change it. Save measures close and rename without an explicit fsync.

## Builds and handoff

* [make test](../../build/m57/test-final.log), [make sanitize](../../build/m57/sanitize2.log) with ASan and UBSan, and [make ui-test](../../build/m57/ui-final.log) passed. Test and sanitizer builds used a local GCC wrapper to reuse engine objects per flag set. Sanitizers ran in an isolated build copy. An earlier interrupted run was retried. The [sanitized prerequisites](../../build/m57/san-extra.log) were repeated after final cleanup. The additional audition assertion passed [optimized](../../build/m57/audition.log) and [sanitized](../../build/m57/audition-san.log). The PNG checks passed again after adding the new hashes. Tests used dummy SDL, fakes and pipes.
* [./build.sh](../../build/m57/brick.log), [./build.sh desktop](../../build/m57/desktop.log) and [make brick-bench-pack](../../build/m57/pack.log) built without warnings. The [ELF inspection](../../build/m57/elf.log) found AArch64 and a maximum GLIBC requirement of 2.29 in the app and all four probes. The app needs SDL2, libm and libc. The probes need libm and libc, plus libpthread for budget. No new shared library.
* The [Brick benchmark pack](../../build/brick-bench.tar.gz) was unpacked and all four executables matched the build outputs byte for byte. SHA-256 of this archive is `3fe244cb0843161765e450f016f43a95bccb4680c99077559463ccdb64ea16ef`. Build artifacts and logs are local to this worktree. Source changes are uncommitted.

### Open device checks

From the writable unpacked `brick-bench/` directory, run `./capacity-aarch64`, `./budget-aarch64`, `./metal-budget-aarch64` and `./bow-budget-aarch64`. The first creates the dense fixture and its copy in `build/` and prints save/load times. Compare the two files, repeat cold and warm, then check RSS and stack headroom in the application with history filled. Time ordinary step edits, load, undo, preview, Vary and a fully linked scene fade during playback. Check eight heavy tracks with REC and VIEW against the prior roughly 1.76 ms mean, 2.55 ms maximum and 7–16% UI load, with zero overruns and drops. Check high IDs on the physical display. No device, real audio or MIDI hardware, SD timing, physical display inspection or listening test was used here.
