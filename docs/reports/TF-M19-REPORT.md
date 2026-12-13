<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M19 · Arrangement scenes and key changes

2026-12-13 · `tf-m19` · baseline `4009afb`

The song can now play up to 16 scene snapshots in a 48-block order. Live cues land on a bar line. The desktop builds rendered all four shipped songs, both fixtures and six generated BRICKSYNTH examples byte for byte identically to the baseline. Hardware timing and listening remain open.

[Example song](../../build/example.tfly) · [Master WAV](../../build/example.wav) · [Arrangement controls](../../README.md#arrange-a-song)

The example uses **A A B A C**. A is one bar with T2 muted and a one-bar crossfade out. B changes to 7/8, 40% swing and T2 at 3/2×, ramps to 128 BPM and exits with tape stop. C brings in a LOOP on T4 and lifts the key two semitones. Its seven bars and four-second tail total 835,455 frames at 48 kHz. The mix matched a second render without stems. SHA-256 is `5d89ad42098e6ddafd5f792df3477019807dae96b1871d3b30fe802b0ee0cf2b`. All WAVs, PNGs, binaries and logs linked here are local outputs in the ignored `build/` directory.

## Controls and screenshots

1. Open [SONG → Arrange](../../build/arrange-song.png) with **A**, or use **Select + A** on Advanced Song. Press **X** on the [empty timeline](../../build/arrange-empty.png) to append a scene. **Y** repeats the block and **Select + Y** removes it while stopped. Removing the last occurrence of a letter frees that scene. Removing the final block clears the arrangement.
2. On [Arrange](../../build/arrange.png), use left/right on the timeline or **L/R** to select a block. Up/down visits the settings down the left column, then the right. Left/right changes a value. **A** opens the [scene](../../build/arrange-pick.png), [transition](../../build/arrange-exit.png) and [scale](../../build/arrange-scale.png) pickers. Choose with the D-pad and **A**. **B / Menu** returns. A scene edit affects all uses of that letter.
3. **Start** plays from the first block or stops. **A** on the stopped timeline recalls the complete snapshot into the editor. **Select + X** replaces a snapshot with current settings, folding Lift into the captured key. Set Sounds to **Captured** to switch sources and instruments on playback. **Previous** is the default. Save to retain the arrangement.
4. From the top row of [PLAY](../../build/arrange-play.png), press **up** for [Scene](../../build/arrange-live.png). The next block is preselected. Press **A** while playing to cue it, or choose another block. The most recent cue wins. **X** also captures here. The [performance help](../../build/help-fx.png) and hint bars cover the shortcuts.

## Playback and export decisions

- Each snapshot stores track enable and mute masks, volume, both sends, key, scale, progression, harmony, BPM and all Rhythm and Feel fields. This includes meter, grouping, swing and its grid, accents, click, speed, per-track swing and humanize. A live solo becomes mute exclusions. Live mute overrides clear at scene changes. Stop restores the base settings. Capture or update to retain live edits.
- All scenes retain complete source settings, including LOOP region, fit, length, restart, follow, chance, skip, fade and join. **Captured** restores those settings, seed, instrument bank, slices and pad mappings. **Previous** inherits them from the actual preceding playback state, initially the base song. All scenes share sample PCM, patterns, modulation, master bus parameters and performance automation.
- Length is 1–64 bars or Hold. End selects Stop or Loop. A cue can leave Hold or override the order at the next bar. The incoming scene starts its progression, local clocks, generators, clips and tracker from the top. The engine keeps fractional-frame overshoot and the master FX history. Note takes finish at a scene switch. Advanced phrase audition bypasses arrangement playback.
- The engine applies each scene before its first attacks. Lift is relative to the captured root, from −12 to +12 semitones. It also changes pitched Tracker notes, leaving drum instruments and slice numbers intact. The new key and scale feed generators, chord roles and LOOP key following.
- CUT uses the existing 256-frame smoothing convention. FADE continues the outgoing voices, generators and LOOP players on their old clock. A linear dry crossfade and the two sets of sends feed one delay and room. Fade time uses 1–16 incoming bars and fits the receiving scene. FILL uses the existing tape stop on the last quarter of the outgoing bar. A late cue can shorten it.
- Tempo ramps interpolate integer BPM at 24 ticks per quarter over up to 16 incoming bars, capped to a finite scene. The player and duration planner use the same interpolation and integer clock carry. Arranged playback takes tempo from the scenes. Tracker tempo remains active in unarranged songs. Score retains its tempo lock.
- Simple Export Song and Advanced Song / CLI `--whole` render one order pass, regardless of Loop. An offline Hold contributes one bar. The four-second release lets the sends decay, then fades the final 200 ms to zero. Long feedback can outlast the fixed tail. Stems use the union of enabled tracks across ordered scenes. Bars and Seconds repeat the arrangement to the requested length.

## Files and format

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `arrangement.c` | Scene data, capture, recall, order, cues, musical clock, ramp planning and outgoing state |
| `src/engine/engine.c`, `bus.c` | Bar-boundary dispatch, transpose, voice release, dual dry rendering, mutes, sends, fills and crossfades |
| `src/engine/song.c`, `wav.c` | Transactional scene parsing, writing, sample reservations, frame counts, stem selection and export tail |
| `src/platform/queue.h` | Audio commands, revision and transport checks, scene notifications and private fade engine |
| `src/ui/ui.h`, `editor.c`, `draw.c`, `simple.c` | Gamepad controls, timeline, pickers, live feedback, base state, help and hints |
| `src/ui/jobs.c`, `library.c` | Whole-song export, safe stem filenames, tape allocation and base sample protection |
| `tests/arrangement.c`, `budget.c`, `ui.c`, `screens.py`, `Makefile` | Timing, format, PCM, UI, screenshots, benchmark and test targets |
| `README.md` | Controls, timing, inheritance, export and record definitions |

No version bump. TUMBLEFLY 7/8 files use `#tf-scene` for each letter's metadata, `#tf-s` for scoped settings using existing record validators, and `#tf-order` for loop mode and zero-based references. The loader checks lengths, masks, bounds and references before replacing the destination. Unarranged songs emit none of these records. Older readers skip them and discard the arrangement on resave.

The render path uses fixed storage and no new locks or allocations. On x86-64 a scene state is 23,832 bytes, Song is 741,884 bytes, Engine is 6,314,776 bytes and Queue is 26,385,272 bytes including the audition and outgoing engines. The UI prepares the fade engine before audio starts. Offline export obtains its own scratch engine before rendering. Direct engine clients need to supply an initialized `outgoing` engine for FADE. Without it the engine uses CUT. Full instrument snapshots and a second running transport trade memory and fade CPU for independent sounds and sustained outgoing playback.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed, including the new arrangement suite and benchmark |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan in a separate build directory using the same source files |
| [make ui-test](../../build/ui.log) | Passed, dummy SDL, virtual pad, fake inputs, PNGs and draw checks |
| [make sanitize-ui](../../build/sanitize-ui.log) | Passed under ASan and UBSan |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 555,344 bytes, zero warnings |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 593,176 bytes, zero warnings |
| [make budget-aarch64](../../build/arm-budget.log) | Cross-built the extended benchmark |
| [ELF inspection](../../build/elf.log) | Both apps require at most GLIBC 2.29 and directly link only SDL2, libm and libc |

- All six outgoing meters switched at the first sample of the next bar at 137 BPM. Tests cover mixed meters, changed track clocks, cueing after Hold, loop and natural stop, progression reset and pitched Tracker notes. Rings attacked the new minor third on the first tick. A 96 → 192 → 96 BPM test checked every tick and the exact frame count.
- A two-bar stereo LOOP crossfade compared equal in 256 and 79+177 frame splits. The [outgoing](../../build/arranged-T1.wav) and [incoming](../../build/arranged-T2.wav) stems followed the expected gains within three PCM16 counts away from the clip seams. The largest summed adjacent step on the tested left channels was 44 counts. The [master](../../build/arranged.wav) had 126,757 nonzero left samples beyond the dry smoothing interval and ended at stereo zero. These numerical checks cover the fixture, with listening still pending.
- All 16 scenes and 48 order entries round-tripped, including LOOP, patch 63 with slice markers, disabled tracks, custom feel, pads, chords and masks. Invalid scene data and references left the destination intact. UI tests cover capture during play, repeat, pickers, queued entry, mute reset, stopped recall, deletion and export.
- [Desktop comparisons](../../build/compare.log) used complete WAV files from the same sample bank and both executables. Demo, Motion, Sounds, Tools, owner-4tools, prism-drift and generated BRICKSYNTH 1–6 files passed `cmp`. The old binary rendered the tagged example identically to the new binary with scene records stripped. Demo stayed at 102,857 frames and SHA-256 `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`. PCM goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`. No comparison covers private songs outside this worktree.
- During development, the new benchmark initially ran from the recording fixture directory and could not find the owner song. It now returns to the project directory. GCC 10 also warned about a null argument on an inlined pad command. Queue handling now separates commands that carry a song before accessing the snapshot. The affected engine queue tests passed again with `-Werror` in [optimized](../../build/queue-fast.log) and [sanitized](../../build/queue-san.log) builds.

## Desktop performance

[Budget medians](../../build/medians.log) come from three alternating runs of each binary after the test and build jobs finished. Both used native GCC 15.2, `-O3 -fno-math-errno -ffp-contract=off`, CPUs 2 and 4, and 256-frame blocks. Values are multiples of real time, higher is faster. Each case renders 20 seconds. The baseline executable was built from the untouched worktree. The added CUT and FADE rows use the same owner file and alternate keys every bar. All benchmark REC workloads reported zero drops.

| Workload | Before × | After × |
| --- | ---: | ---: |
| Owner four tools | 121.51 | 121.51 |
| Stopped | 424,196 | 473,810 |
| Owner + REC | 123.16 | 123.07 |
| Owner + REC, preview T2 | 114.36 | 114.04 |
| Demo benchmark (Prism Drift) | 130.37 | 131.02 |
| Worst | 60.72 | 60.66 |
| Worst + REC and monitor | 60.17 | 60.07 |
| Eight tracks + REC and monitor | 44.65 | 44.39 |
| Three tracks + REC and monitor | 78.06 | 77.71 |
| Eight tracks + REC and monitor, 32 granular voices | 30.38 | 29.97 |
| Same with new sources | 30.29 | 30.24 |
| Same with motion | 29.59 | 29.29 |
| Eight stereo LOOP Stretch tracks with sends | 164.89 | 163.00 |
| Owner with one-bar CUT | — | 132.96 |
| Owner with continuous one-bar FADE | — | 61.56 |

The eight-track recording result was 0.58% lower. The largest playing throughput decrease was 1.35% on the granular stress case. The earlier [concurrent measurements](../../build/loaded/medians.log) varied with build load. The stopped run is particularly sensitive to timer noise. Continuous FADE takes roughly twice the CUT render time because two sets of sequencers and voices run together. The largest observed desktop render block in the three FADE runs was 0.197 ms. The UI draw test measured 715.4 µs per playing owner frame and a peak of 248 draw calls.

The [18-second desktop demo](../../build/live.log) used the example arrangement in a private app directory with dummy SDL audio and video and a local MIDI glob. Across 890,368 frames, callback P95 was 0.127 and 0.106 ms in the two windows, the maximum was 0.442 ms and there were zero deadline misses or skipped measurements.

## Device questions

No handheld, real sound device or physical controller was accessed. The ARM binaries were cross-built and inspected only. The protected setup, realtime, launcher, mappings, capture-device selection, shipped songs and `proto/` are unchanged.

- How do CPU use, P95, maximum callback time, overruns and REC drops compare to the device baseline with eight heavy tracks? Repeat during a long fade that includes stereo Stretch and changing tempo.
- Is there enough free memory during playback, simultaneous preview and an eight-stem export with a populated sample bank?
- Are the timeline, queued block and small meter labels legible on the Brick? Does the top-row shortcut feel natural when performing live?
- Listen across a held-scene jump, a tape stop, a LOOP crossfade and the end of a high-feedback song. Is the fixed four-second export tail long enough?

Changes are in the `tf-m19` worktree and remain uncommitted.
