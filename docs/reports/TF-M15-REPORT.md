<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M15 · SAMPLE in Simple mode

Implemented in the `tf-m15` worktree from `871767c`. **Tap L from PLAY to
record.** The new take is selected in LIBRARY. Use **Select + right** for
EDIT, then again for USE. Recording, duplicating and applying edits leave
the song alone until you assign a sound.

The desktop controller test recorded two bars at 120 BPM into exactly
**192,000 stereo frames**. All four shipped songs and two fixtures matched
the starting revision byte for byte in whole-song exports. The slowest
SAMPLE view averaged **315.0 µs/frame** on the workstation. Both release
builds require at most glibc 2.29. Handheld behavior remains unverified.

## Controls

| Where | Gamepad action |
| --- | --- |
| Simple | Tap L/R to cycle PLAY, SOUND, SONG and SAMPLE. Menu → Sample also opens RECORD. |
| Advanced | Menu → Sample jumps to LIBRARY. B from RECORD or LIBRARY and shoulder taps return to the previous Advanced page. The eight-page shoulder cycle is unchanged. |
| Both modes | Menu → Input opens RECORD. Select + left/right cycles RECORD, LIBRARY, EDIT, USE. Start toggles song playback outside dialogs. Menu + Start toggles jam REC. |
| RECORD | Up/down selects a row. Left/right changes it. A on the large control or X on any row starts a take. A or X finishes early. Y opens the selected WAV in EDIT. |
| Source | Left/right cycles SDL devices and RESAMPLE TUMBLEFLY. A rescans physical inputs. The on-board codec reads BUILT-IN MIC. Monitor starts off and switches off for resampling. Use headphones for mic monitoring. |
| Mic / USB | AUTO, LEFT, RIGHT or STEREO. M identifies the selected mono side. CLIP holds for 1.2 s. Input gain is −24 to +12 dB. A on Auto Level listens for three seconds and targets −6 dBFS. X cancels. Mic takes retain optional −12 dB song ducking. |
| Start Mode | Immediate, On Sound or Count In. Start Level sets 0–100% after input gain. Count In sets 0–8 beats. Set both rows to count first, then wait for sound. Max Length is 1–30 seconds. Monitor gain, MIDI channel, note grid and note take remain accessible. |
| Resample | Choose 1–7 bars. Start the song, then arm with A on RECORD or X. Capture starts on the next bar after master FX, before monitoring and library preview. A or stopping playback cancels an incomplete pass. Advanced FX keeps Select + up to arm and Select + X to audition its free patch when available. |
| LIBRARY | Up/down chooses a sample. Left/right selects PLAY, RENAME, DUPLICATE or DELETE. A executes. X also previews. B stops a preview, otherwise backs out. |
| Rename | D-pad moves over 40 keys. A types, X or DEL erases, Start or OK saves and B cancels. Up to 12 uppercase letters, digits, spaces and dashes. |
| Delete | A confirms, B cancels. The factory pair and all samples referenced by a current-song instrument are protected. Other saved songs are not scanned. **Deleting a shared WAV can silence another song.** |
| EDIT | Up/down traverses the left column then the right. Left/right moves markers or changes a setting. Hold L or R for one-frame trim or 1 ms fade adjustment. X auditions the marked source. A applies to a new WAV. Y or A on Undo returns to the last source. B returns to LIBRARY. |
| USE | Left/right chooses a mode. Down reaches track choice and, for granular playback, position, size and density. A assigns. X auditions the WAV. Save the song to keep the assignment. |

## Storage, processing and undo

- The bank holds **64 slots, 8 MiB per WAV including headers**. Factory
  slots 00 and 01 are grouped last. User files sort by descending modification
  time, then descending slot. The list shows duration, channel count,
  cached peaks and current track numbers. Usage includes shared phrases,
  generator patches, zones, legacy pads and disabled tracks. Unassigned
  patches can still reserve a slot.
- New WAVs use exclusive creation at the first free `samples/HH.wav` in
  02–3F. The reader also accepts other regular PCM16 WAV filenames on
  startup. `samples/slots.cfg` maps those filenames to stable slots.
  Numbered names have priority. Invalid and excess files are logged.
  `samples/names.cfg` stores display names as two hex digits, one space,
  the name and a newline, for example `02 VOICE-1`. A temporary file is
  renamed into place. Renaming keeps the WAV path and slot unchanged.
  Move both sidecars with the WAVs when copying a library.
- A sample worker scans each loaded thumbnail once on first library access
  and computes new thumbnails at write time. Each has 88 peaks. The 480-bin
  zoom display and transient cuts use a separate worker snapshot. The UI
  coalesces changes during analysis and draws cached bins in batches.
  The progress bar reads an atomic percentage. Conversion, calibration,
  edits, duplication and WAV writing run off the render thread.
- The master tap uses the existing transport clock. A separate preview
  voice reads immutable PCM at its native rate, before monitoring and jam
  capture. Deletion clears the audio slot and stops residual voices by
  command. The UI reclaims PCM after the audio thread acknowledges removal.
  No render-path heap allocation, file operations or locks were added.
- Start is inclusive and end exclusive. Zoom is 1–1024× around the last
  marker selected. A 10 ms step at 1× shrinks with zoom. APPLY copies
  the region, optionally reverses frames while retaining stereo pairs,
  normalises against a shared peak, applies −48 to +24 dB and linear
  fades of 1–5,000 ms, then saturates to PCM16. The new slot becomes
  selected. One session-local undo restores the previous WAV selection.
  Both files remain available. Undo does not roll back track assignments.
- Equal cuts divide the selected interval into 2, 4, 8 or 16 parts.
  Transient mode uses that count as a ceiling and compares the louder
  side with a decaying envelope 2 ms earlier, with 40 ms minimum spacing
  at the source rate. Sensitivity changes the floor and rise ratio. A
  test caught a missed sixth attack near a zero crossing with an
  instantaneous envelope. The delayed comparison detects all six.
  USE can take the markers directly. APPLY recalculates them on the copy.

## Instrument behavior

USE preserves the generator and isolates shared tracker links using the
Simple instrument editor. PLAY and SOUND show the REC label. The standard
M9 instrument fields still carry slot, envelope, tuning, zones, loop and
grain settings. Songs reference the shared WAV by slot.

| Mode | Result |
| --- | --- |
| ONE-SHOT | One full-file interval at fixed pitch. A note-off lets it finish. |
| PITCHED | C4 root, 100% key tracking. Root detection is omitted. |
| LOOPED | Pitched, starting from frame zero. Markers round outwards to the existing 0.1% loop grid. The M9 seam blend spans up to 4 ms or a quarter loop. Loops under four frames have no blend. |
| GRANULAR | M9 Granular, position 0–100, size 10–250 ms, density 0–100. |
| SLICES | One instrument and one WAV for up to 16 fixed-pitch hits. C3 (MIDI 48) selects the first, chromatically up to D#4 for the sixteenth. Other notes wrap. Keys uses L/R for banks of eight. Tracker bypasses scale snapping for these notes. MIDI and generators use the same boundaries. |

Saves with one-shot or slice intervals use **TUMBLEFLY 8**. The added
`slices` record follows the M9 `inst` record and contains the instrument
number and 2–17 strictly increasing decimal frame boundaries. A single
interval denotes a one-shot. This preserves exact cuts without using
extra patches or files. Changing Type, Slot, Zones or Loop in Advanced
clears the map. Other saves retain v7. The loader accepts v1–v8.
Earlier builds cannot open v8 songs.

## Changes by file

| Files | Work |
| --- | --- |
| `src/engine/bank.c`, `src/main.c`, `src/engine/wav.c` | Bank discovery for interactive and offline playback, filename mapping, matching read/write size limits. |
| `src/engine/audio_io.h`, `src/engine/capture.c` | Immutable-source editing, native-rate onset detection and peak binning. |
| `src/engine/engine.h`, `engine.c`, `sample.c`, `song.c`, `presets.c` | Frame intervals, note selection, gates, tracker lock, song persistence and recorded granular presets. |
| `src/platform/queue.h` | Preview commands and mixing, opt-in master meter, resample cancellation, deletion acknowledgment. |
| `src/ui/ui.h`, `editor.c`, `record.c` | Panel, cache and job state, page transitions, menu and Keys mapping. |
| `src/ui/sampler.c`, `jobs.c`, `library.c` | Input controls and completion, FX handoff, worker, slot management, names, track usage, dialogs, edit and USE actions. |
| `src/ui/draw.c` | Four views, keyboard, confirmation, labels, hints, progress and batched waveform drawing. |
| `tests/record.c`, `ui.c`, `draw_calls.c`, `screens.py` | Exact audio and persistence checks, controller flows, timing and PNGs. |
| `README.md`, this report | Controls, storage, song compatibility, verification and device checks. |

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Passed, including ASan and UBSan. Exact trim, normalisation, stereo reverse, fades, gain, saturation, peak bins, equal and transient cuts, stable imported slots and invalid slice intervals. Existing sample pitch sweep measured 0.2224 cents maximum error. Stereo loop seam was 0.001756. |
| [make ui-test](../../build/ui.log) and [sanitized controller run](../../build/ui-asan.log) | Passed with SDL dummy drivers, a virtual pad and a local MIDI FIFO. Injected stereo and left-only mic signals, meter, gain, unplug, two-bar master, cached peaks, order, playback and B stop, persisted rename, duplicate, deletion and protection, zoom, single-frame trim, apply, undo, six transients, all five modes and song round trips. Checked all 16 MIDI slice positions, upper Keys bank, locked Tracker, Tumbler triggers, Advanced menu and FX shortcut. |
| [Whole-song comparison](../../build/identity.log) | Starting and final desktop builds rendered Demo, Sounds, Tools, Motion, Prism Drift and owner-4tools as 48 kHz PCM16. All six complete files including headers passed cmp and SHA-256 comparison. PCM goldens remain c29d9a0b, d8ff59a9 and 63078316. The 20-second host owner hash remains 8f244947. |
| [30-second live check](../../build/live.log) | Desktop owner file on PLAY, dummy audio/video, local MIDI glob, normal priority and jam REC. 1,475,072 frames, P50 0.076–0.095 ms, P95 0.118–0.134 ms, maximum 0.299 ms. Zero overruns, skipped timing samples or REC drops. The first isolated launch lacked buttons.cfg. Copying the shipped file into the fixture resolved it. |

### Drawing cost

The [software renderer test](../../tests/draw_calls.c) times 257 draws
per view at 1024 × 768, including present. The owner song is playing.
The recording case simulates input state for drawing. Library shows
five rows. Edit and Use have 16 slices. The test excludes worker time.
The [TF-M13 reference](TF-M13-REPORT.md#drawing-cost) was 247 calls and
738.6 µs for four-track PLAY or 343 and 1,078.0 µs for eight tracks.
The fourth tab adds one text submission on PLAY.

| View | Peak calls | Mean CPU µs/frame |
| --- | ---: | ---: |
| RECORD | 74 | 239.7 |
| RESAMPLE | 59 | 200.0 |
| LIBRARY | 89 | 263.4 |
| EDIT | 111 | 295.1 |
| USE | 87 | 281.2 |
| Rename keyboard | 118 | 315.0 |
| Delete confirmation | 31 | 295.9 |
| PLAY four tracks | 248 | 712.6 |
| PLAY eight tracks | 344 | 1,078.6 |

### Audio budget

Release output of the unchanged [tests/budget.c](../../tests/budget.c)
from `make test`. The owner label covers the saved eight-track mask.
These are individual workstation runs. Timing varies with other work.

```text
owner 4 tools 20s in 0.170445s = 117.34x realtime, 1326 notes
stopped 20s in 0.000043s = 467978.61x realtime, 0 notes
Owner + REC, preview off (0 drops) 20s in 0.161214s = 124.06x realtime
Owner + REC, preview T2 (0 drops) 20s in 0.178259s = 112.20x realtime
Sine       1.04 ns/voice/sample
Pulse      4.74 ns/voice/sample
Saw        4.46 ns/voice/sample
Triangle   4.48 ns/voice/sample
Noise      4.74 ns/voice/sample
FM         1.42 ns/voice/sample
Sample     7.22 ns/voice/sample
Pluck      7.98 ns/voice/sample
Drum       14.86 ns/voice/sample
Wavetable  1.06 ns/voice/sample
Supersaw   12.97 ns/voice/sample
Organ      11.82 ns/voice/sample
Mallet     7.57 ns/voice/sample
Granular   19.31 ns/voice/sample
demo 20s in 0.1510s = 132.41x realtime, 0 full blocks, 486 notes
worst 20s in 0.3237s = 61.78x realtime, 3638 full blocks, 2602 notes
worst + REC + monitor (0 drops) 20s in 0.3266s = 61.23x realtime, 3638 full blocks, 2602 notes
8-track worst + REC + monitor (0 drops) 20s in 0.4410s = 45.35x realtime, 3650 full blocks, 5263 notes
3-track worst + REC + monitor (0 drops) 20s in 0.2573s = 77.73x realtime, 3638 full blocks, 2024 notes
Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6575s = 30.42x realtime, 3650 full blocks, 5263 notes
New sources + Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6607s = 30.27x realtime, 3747 full blocks, 20090 notes
Motion + Granular 32 voices + 8-track worst + REC + monitor (0 drops) 20s in 0.6747s = 29.64x realtime, 3735 full blocks, 7067 notes
```

### Builds and screenshots

[ELF inspection](../../build/elf.log) found only `libSDL2-2.0.so.0`,
`libm.so.6` and `libc.so.6` as direct dependencies on both targets.

| Command | Architecture | Bytes | Highest glibc | Warnings |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64, Cortex-A53 | 435,864 | 2.29 | 0 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 458,704 | 2.29 | 0 |

The six PNGs in ignored `build/` regenerate with `make ui-test`.

[RECORD with mono badge and CLIP](../../build/sample-record.png) ·
[LIBRARY](../../build/sample-library.png) ·
[EDIT with cuts](../../build/sample-edit.png) ·
[USE](../../build/sample-use.png) ·
[Rename keyboard](../../build/sample-rename.png) ·
[Delete confirmation](../../build/sample-delete.png)

## Device checklist

1. Confirm panel shortcuts, shoulder tap versus fine trim, text size,
   mono badge, clip hold, keyboard and confirmations on the physical pad.
2. On headphones, test the built-in mic, Auto Level, edge of clipping,
   count-in and threshold, speaker bleed with duck on/off, and USB stereo
   unplug/reconnect. Confirm monitoring stays off after a source switch.
3. Record several bars with FX and jam REC. Audition, edit, undo, name,
   map slices across both Keys banks and trigger a voice take with Tumbler.
   Listen for loop seams, granular artifacts and dropouts.
4. Save and reopen the song after a restart. Check names, imported files,
   track references, read-only protection and the full-bank message.
   Measure memory, UI CPU, audio P95, overruns and drops with long takes
   and the eight-track owner song on device storage.

No device, real audio endpoint or external storage was used. ARM execution,
physical mixer levels, acoustic behavior, hardware timing, storage latency
and cross-architecture PCM identity remain unverified. The setup wizard,
priority code, launcher, button configuration, shipped assets and `proto/`
are unchanged. Work is local and uncommitted in this worktree.
