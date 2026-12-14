<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# TF-M27 · Optional CC0 sound pack

2026-12-13 · `tf-m27` · baseline `7bf4b52` (TF-M26)

[Download the sound pack](../../build/Tumblefly-SoundPack-CC0.zip) ·
[Listen to all 24 previews](../../build/TF-M27-listening.zip) ·
[Individual WAVs](../../build/soundpack-preview/) ·
[Source credits](../../CREDITS-SOUNDPACK.md)

The **33,542,952-byte ZIP** contains 75 PCM16 WAVs, the manifest and the credits.
Its SHA-256 is `990cb532ddb7ca787ca41e9b15ba1a89b26f45719b9223bee6c5da8534093a4c`.
The fresh download and cached builds matched. The 120 built-in presets and all
62 user recording slots remain available.

## Install and play

Quit Tumblefly and unzip the archive beside the executable. The resulting
folder is `Apps/Tumblefly/soundpack/` on stock TrimUI, `Tools/tg5040/Tumblefly.pak/soundpack/`
on NextUI, `ports/tumblefly/soundpack/` on PortMaster and
`build/desktop/soundpack/` for the desktop build. Restart to load or remove sounds.

* Press **Y** on PLAY, then **A** on Preset. Left/right changes category.
  Up/down highlights a sound, **A** loads it and **B** cancels. The installed
  sounds show **PACK**. In Advanced, press **A** on Patch → Type and **X** for presets.
* Strings contains the section, solo violin and solo cello. Brass includes a
  section, horn, trumpet and trombone. Find flute, clarinet and oboe under Lead.
  Look in Keys for the upright piano, Pluck for harp and electric guitar, Mallet
  for marimba, xylophone and tubular bells, and Bass for Lately Bass.
* Texture adds rain and wind. Kit Live has kick, snare, hat, low tom and crash
  in the same part order as the four existing kits. Each part loads separately.
  Hits and textures start at native pitch. The 17 melodic instruments each use
  four roots, with splits halfway between adjacent roots.
* Edit level, tone, envelope, roots, split points and loops in Patch. Sample slots
  and zone count are fixed for pack patches. Changing the engine detaches the pack.

## Source and build design

I checked the pinned VSCO license and Readme, the four FreePats instrument
sections and each of the 11 selected Freesound pages. The [credits](../../CREDITS-SOUNDPACK.md)
give authors, URLs and the exact dedication labels. The guitar page and archive
identify the FreePats project without naming an individual recordist. Freesound
supplies the public HQ MP3 previews of smoseson's four bowed notes, johnnydekk's
five acoustic hits and the two weather recordings. VSCO supplies ensemble
cellos and violins, solo violin, brass, woodwinds and pitched percussion.
The pack is free. Please honour the VSCO request to keep raw samples off sale.

| Files | Implementation |
| --- | --- |
| [tools/soundpack.json](../../tools/soundpack.json), [tools/soundpack.py](../../tools/soundpack.py) | The manifest links each take to its source, archive member where applicable, URL, SHA-256 and license evidence. The builder validates the evidence and allowed URLs before downloading. It verifies all 59 files on every run, including cache hits. |
| [src/engine/soundpack.inc](../../src/engine/soundpack.inc), CREDITS-SOUNDPACK.md | Generated from the manifest with `python3 tools/soundpack.py --update`. Preserve the slot numbers when maintaining the bank. The default build rejects stale metadata. |
| Makefile, .github/workflows/handhelds.yml | Added the build, offline checks and reproducibility test. CI installs Python 3 for the offline tests. The optional downloads and upload stay manual. |
| src/engine/engine.h, bank.c, wav.c, src/main.c | Load the read-only upper bank from the executable directory before audio starts. The ordinary sample loader, user filenames and slot maps keep their original bounds. Only the owning bank frees the PCM. |
| src/engine/presets.c and presets.h | Append 24 presets. The existing SAMPLE engine interpolates and loops the selected zone. The factory order and randomisation pool are unchanged. |
| src/engine/song.c | Validate and round-trip the optional pack tag for song and scene patches. Detect dependencies even if only a scene uses pack sounds. |
| src/ui/editor.c, simple.c, draw.c, small.h, library.c and ui.h | Filter the picker and quick cycle by availability. Show pack names, hints, help, slot status and missing warnings. Keep pack thumbnails available for LOOP while excluding the audio from library edits and deletion. |
| README.md | Installation, controls, categories, recovery, file format and build instructions. |

The builder uses the upstream SFZ maps and selected dynamic layers recorded in
the manifest. I checked the pitches against the recordings, including the
xylophone's sounding octave. The string section changes registers from cellos
to violins. Each brass section zone mixes two transposed brass takes. The harp
uses its SFZ tuning offsets. The builder trims silence, preserves a short attack
margin, limits peaks to 78% of full scale and targets 16% RMS on sustained
voices. It collapses near-identical channels and leaves true stereo intact.
One-shots fade out. Sustains blend into the pre-roll of the 30–100% loop for
up to 200 ms before the existing SAMPLE crossfade.

The 23 mono and 52 stereo files use 44.1 kHz and occupy 38,637,442 PCM bytes
(36.85 MiB) once loaded. The startup loader checks WAV structure, rate,
individual size and a 64 MiB aggregate PCM limit. Download checksums are
verified at build time. The app does not hash installed audio. The audio
callback shares the loaded PCM with the UI and offline export. Rendering
requires no new allocation, locking, file access or shared libraries.

### Missing files and compatibility

There is no version bump. The v7/v8 writer emits a Triangle fallback in the
normal 58-field instrument record, then any `#tf-sound` controls, then
`#tf-pack scene instrument first`. The song uses scene −1. Scene blocks use
their zero-based index. The first pack WAV is a decimal offset, displayed in
hex on Patch. Only a known start with a matching zone count is valid.
Loading reconstructs the slot assignments while retaining patch edits.
**Re-saving in a pre-M27 build loses the pack selection.**

An absent or incomplete bank falls back as a unit. All pack slots borrow a
single 128,000-byte triangle buffer played at rates derived from their roots.
This keeps notes and LOOP audible. The UI announces the substitution at startup
and on load, and PLAY marks affected main patches **NO PACK**. CLI renders
warn on stderr. Saving in M27 preserves the reference even while missing.
I verified the old reader, the absent bank, a partial install with only
`00.wav`, and the complete bank with separate data and executable directories.
The two fallback renders matched and installing the pack changed the audio
without editing the song. [CLI evidence](../../build/cli.log)

## Desktop measurements

Intel Core Ultra 9 285HX, x86-64, GCC 15.2, CPUs 2 and 4, `-O3 -fno-math-errno -ffp-contract=off`.
Values are multiples of realtime over 20 seconds. Each stress pass includes
recording and monitoring. [Before](../../build/before.log) · [After](../../build/after.log) ·
[Repeat before](../../build/repeat-before.log) · [Repeat after](../../build/repeat-after.log)

| Workload | M26 | M27 | M26 repeat | M27 repeat |
| --- | ---: | ---: | ---: | ---: |
| Owner four tools | 120.26× | 120.50× | 120.44× | 119.61× |
| Eight tracks | 46.01× | 46.21× | 45.94× | 46.04× |
| Eight tracks, 32 Granular | 29.62× | 29.28× | 29.39× | 29.60× |
| Full FX, Motion, 32 Granular | 27.63× | 27.47× | 27.49× | 27.49× |
| Full FX, Motion, 32 Voice, Ladder | 30.19× | 30.19× | 30.13× | 30.10× |
| Full FX, Motion, eight pack patches | — | 55.49× | — | 55.93× |

[tests/budget.c](../../tests/budget.c) uses the first eight pack instruments
with 3 s releases. Both runs reached 32 voices in 3,735 of 3,750 blocks, with
7,067 triggers and zero recording drops. The existing SAMPLE measurement
was 8.14 → 8.13 ns per voice per sample and 8.24 → 8.17 on repeat.

A [12-second SDL dummy run](../../build/live.log) used the extracted ZIP,
eight Tracker tracks with four lanes each, sends and jam recording. At 48 kHz
and 256 frames, the first 10 seconds measured p50 0.082 ms and p95 0.152 ms.
The maximum was 0.335 ms with zero deadline misses and zero recording drops.
These are desktop timings.

## Verification

* [make soundpack-test](../../build/soundpack-test.log) and an [empty cache run](../../build/rebuild.log)
  passed. `tests/soundpack.py` rejects missing or incorrect evidence, non-CC0
  licenses, bad hashes, corrupt cache data and malformed key maps. It verifies
  identical ZIP hashes, CRCs, embedded credits and manifest, PCM16 headers and
  the 8 MiB WAV limit. Reproducibility was tested on one host with Python 3.14.4,
  FFmpeg 8.0.1 and 7-Zip 26.00.
* [make test](../../build/test.log) and [pack-free tests](../../build/test-plain.log)
  passed. `tests/soundpack.c` covers all 128 keys per patch, user slot isolation,
  scene and song persistence, invalid records, fallback playback, restored
  audio, loop wraps, stems and previews. Peak magnitudes were 0.1721–0.2864.
  `tests/sounds.c` keeps the existing factory coverage. Goldens stayed
  `c29d9a0b`, `d8ff59a9` and `63078316`.
* [make sanitize](../../build/sanitize.log) passed under ASan and UBSan in an
  isolated build directory. I fixed two integer absolute-value compiler
  warnings in the new test and reran the [sanitized pack checks](../../build/san-pack.log).
* [make ui-test](../../build/ui.log) passed [with no download too](../../build/ui-plain.log).
  `tests/ui.c` and `tests/screens.py` exercise both layouts, missing state,
  preset and kit selection, quick cycling, fixed slots and changing engines.
  Existing NORMAL screen hashes passed with SDL dummy drivers and fake MIDI.
* I compared baseline and M27 desktop `--whole --stems` renders with the pack
  installed. All **12 masters and 38 stems** matched byte for byte across the
  four shipped songs, two fixtures and generated BRICKSYNTH v1–6 songs.
  The startup master SHA-256 was `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  [Comparison log](../../build/compare.log)
* [./build.sh](../../build/arm.log), [./build.sh desktop](../../build/desktop.log)
  and [make budget-aarch64](../../build/arm-budget.log) compiled without warnings.
  [ELF inspection](../../build/elf.log) showed GLIBC_2.29 at most for all three.
  The AArch64 app is 751,632 bytes, desktop 792,472 bytes, both with SDL2, libm
  and libc. The ARM benchmark is 312,616 bytes with libm, libpthread and libc.
  [Package tests](../../build/packages.log) passed for all three app ZIPs and
  upgrade simulations using `tools/package.py` and `tests/packages.py` directly.
  ShellCheck was unavailable. Launcher scripts are unchanged.

### Screenshots

| View | NORMAL | SMALL |
| --- | --- | --- |
| Pack presets | [1024×768](../../build/pack-picker.png) | [640×480](../../build/small-pack-picker.png) |
| Kit Live | [1024×768](../../build/pack-kit.png) | [640×480](../../build/small-pack-kit.png) |
| Locked sample slot | [1024×768](../../build/pack-patch.png) | [640×480](../../build/small-pack-patch.png) |
| Missing bank | [1024×768](../../build/pack-missing.png) | [640×480](../../build/small-pack-missing.png) |
| Sound help | [1024×768](../../build/sound-help.png) | [640×480](../../build/small-sound-help.png) |

## Release and device handoff

The release workflow has no persistent source cache. Keep the 59 remote
downloads independent of app releases. From the release checkout with the
target tag in `TAG`, the orchestrator can run the following commands.
`make soundpack-test` includes `make soundpack`.

```sh
make soundpack-test
gh release upload "$TAG" build/Tumblefly-SoundPack-CC0.zip
```

No release was uploaded. I did not use a handheld, a real audio device or a
hardware MIDI port. I have not auditioned the previews by ear.

1. On Brick, measure cold start, memory with a full recording bank, exports
   and scene fades. Run the ARM benchmark with the extracted `soundpack/`
   inside its `build/` directory. Compare against 33% of one core for audio,
   2.55 ms maximum callback, zero overruns and 7–16% UI CPU.
2. Listen for loop seams, tuning and balance across splits, particularly
   the short cello bows, layered brass, high xylophone and weather beds.
3. Check the three launcher paths on physical media. Remove and restore
   the pack between launches and check the warning, kit rows and saved edits.

Changes remain uncommitted in `tf-m27`. Git could not create the worktree's
`index.lock` on the read-only Git metadata filesystem. The manifest, credits,
index, new tests, builder and this report are present as untracked source
files. Generated audio and caches remain under the ignored `build/` directory.
