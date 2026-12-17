<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56r · README, songs and instruments

The player guide now opens with the live GIF, download and install links, eight feature groups, seven unreleased changes and a contents list. The release boundary is `v0.9.0` at `b69a140` (Tutorial 2). This pass covers M51 through M56a on `tf-m56r`, based on `c722271`.

## Where to find things

- `README.md` went from 3,122 to 348 lines. It keeps installation, first play, shortcuts, the full song table, the generated instrument catalogue and short guides for each activity. The release notes cover scoped Vary, track amps and metal instruments, Tutorial 3, rock sounds, Baroque keyboards and tunings, amp performance and Fade, bowed strings and the undo budget.
- `docs/MANUAL.md` holds the detailed button tables, song and kit walkthroughs, instrument controls, sequencing, performance, sampling, transfer, builds, export and text file reference. Its contents list links back to the two catalogues. Old README headings lead to summaries with links into the manual. The former song format destination at `#songs` starts with links to the records and captions.
- `docs/TUTORIAL.md` corrects all three Load Song shortcuts and links directly to the caption records.
- `tools/readme_presets.c` asks the engine for each category with and without the pack. It uses the real picker order, preset names and AMP mapping. There are 189 built-ins across 18 categories including five kits, 24 optional sounds including Kit Live, and nine AMP choices besides Off. The metal kit pieces are in Drums.
- `Makefile` provides `make readme-update` to replace only the marked block and `make readme-check` to verify it. The latter also runs in `make ui-test`. The helper is rebuilt for each environment so a newer host libc cannot break a subsequent desktop container run.
- `tests/readme.py` compares the generated block, checks the song table against both directories and validates local inline Markdown links, images and fragments in the README, manual, tutorial and porting guide. It also checks incoming README links in Markdown under `docs/`, `app/` and `tools/`. Historical report links to local build artifacts are outside that scope.
- `tests/screens.py` reads the steering table from the manual. The comparison, screenshot checks and goldens stay intact.

## Controls and limits

No controls changed. I checked the guides against the editor, menu labels, picker, engine constants, file readers and writers, and UI tests. Examples of corrections include opening the Baroque browser with **A** on SOUND → Preset, resetting tuning with **Select + B** then **A**, and distinguishing the nine SONG rows from four-row shoulder jumps. The sampler allows up to 87 seconds in mono. An 8 MiB playable sample holds about 43.69 seconds in stereo at 48 kHz.

The guides distinguish eight tracks with six lanes each, 32 shared sequencer voices, six live voices and independent LOOP players. They cover 256 sequence rows, 128 chains, 128 phrases, 64 instruments, 16 scenes and 48 blocks. Undo retains up to 100 edits within 64 MiB plus one current Song. Dense edits can evict older history. The AMP guidance counts muted enabled tracks, gives the warning threshold of five and explains the 12 ms handoff on amplified Fade tracks.

I compared the 13 label, filename and Left-count combinations against the file enum, `file_label`, `song_path` and picker wrap. From DEMO, SOUNDS is one step left. BACH WTC, BACH and KIT DEMO take seven, eight and nine. Tutorials 3, 2 and 1 take ten, eleven and twelve. The two fixtures have no menu entry.

## Whole-song measurements and compatibility

I rendered each file in `app/songs/` and `tests/fixtures/` before and after the edits, without the optional pack. The command for each file was

```sh
build/desktop/tumblefly --render "$file" "$output" --whole --bits 24 --rate 48000 --stems
```

I checked each master WAV header and divided its frame count by 48,000, rounding to milliseconds. Arrangements include the four-second release. A looping song exports one order cycle. DEMO's generators continue across cycles during live playback.

| File | Frames | Minutes and seconds |
| --- | ---: | ---: |
| demo.tfly | 102,857 | 0:02.143 |
| sounds.tfly | 869,434 | 0:18.113 |
| tools.tfly | 1,440,000 | 0:30.000 |
| motion.tfly | 1,440,000 | 0:30.000 |
| models.tfly | 1,234,286 | 0:25.714 |
| forces.tfly | 1,329,231 | 0:27.692 |
| dialogue.tfly | 1,234,286 | 0:25.714 |
| bach-wtc.tfly | 4,918,693 | 1:42.473 |
| bach.tfly | 11,232,205 | 3:54.004 |
| kit-demo.tfly | 4,649,891 | 1:36.873 |
| tutorial3.tfly | 9,867,643 | 3:25.576 |
| tutorial2.tfly | 9,396,948 | 3:15.770 |
| tutorial.tfly | 8,456,739 | 2:56.182 |
| owner-4tools.tfly | 102,857 | 0:02.143 |
| prism-drift.tfly | 822,857 | 0:17.143 |

All 15 masters and 75 stems matched byte for byte by SHA-256. Both sorted manifests hashed to `52151aa3a120ddc7ca966177a78a3bdaba735de16b9c9c73fdd86965ff5c1e30`. Startup PCM stayed `63078316` and the v3 demo stayed `d8ff59a9`. No changes to runtime source, assets, songs, file versions, defaults or packaging. Legacy coverage is limited to the repository files and regression cases.

## Documentation checks

`make readme-check` printed

```text
Preset catalogue matches the engine.
Checked 296 local links including 236 anchors and 15 song files.
```

The original README had 55 anchors. All 55 are present among the current 67, including explicit targets for renamed or moved sections. Regeneration preserved the README checksum. In a temporary copy, changing a preset name, breaking an image path, changing a fragment and removing a song link each failed the check independently.

## Desktop timing

I ran `tests/budget.c` with the release optimization flags before and after editing. The audio deadline is 5.33 ms for 256 frames at 48 kHz.

| Case | Before | After |
| --- | ---: | ---: |
| Owner fixture | 115.32× real time | 111.81× real time |
| Benchmark demo (Prism Drift) | 134.08× | 126.17× |
| Eight-track worst case with REC and monitor | 45.96× | 44.34× |
| REC and monitor, VIEW off, mean / max | 115.048 µs / 0.476 ms | 116.696 µs / 0.432 ms |
| REC and monitor, VIEW on, mean / max | 114.176 µs / 0.135 ms | 117.115 µs / 0.456 ms |
| Rime with VIEW, mean / p95 | 51.687 / 77.943 µs | 52.770 / 79.253 µs |

The REC rows average the two means and take the larger maximum. Both runs reported zero late callbacks and zero drops in these cases. Other tests overlapped the second run. The executable comparison below makes host timing variation the likely explanation for the differences.

## Builds, screens and remaining checks

- `make test` and `make sanitize` passed. I reused engine objects compiled separately for each flag set and kept `engine.c` in each target compilation for test defines. Sanitizers ran in an isolated copy under `build/`. The first copy lacked the sound pack credits required by the pack check. I restored that input and reran the suite.
- `make ui-test` passed with dummy SDL audio and video, fake devices and pipes. The layout check covered 5,268 label layers with zero collisions or overflows. Existing PNG checks used `build/`. No new screens. The README retains the live GIF and identifies the eight-track PNG as an earlier PLAY layout with current shortcuts in the caption.
- `./build.sh` and `./build.sh desktop` completed without warnings. Before and after executables compared byte-identically on both targets. AArch64 was 1,202,480 bytes and x86-64 was 1,277,152 bytes. Both required at most GLIBC_2.29 and only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`.
- I kept exact in-app song names, platform labels and archive paths for navigation. The alternate packages include the README alone, so it points ZIP readers to the online repository for linked material. External URLs and package installs were not tested.
- No handheld, real audio hardware or external MIDI equipment was used. The device pass can confirm readability of the shortcuts on the small display and measure callback headroom under eight-track recording. The desktop tests cannot establish those device results.
