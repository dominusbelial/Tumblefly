<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M67a · Llanos instruments

Six factory patches, one-step strums, live chord takes and a Level-sensitive string attack. The factory song list and the startup song are unchanged. All performance figures below are desktop measurements. Handheld timing and listening remain open.

- [Listening guide](TF-M67a-LISTEN.md) · [37 stereo WAVs and 36 editable songs](../../build/m67a/listen.tar.gz) · [Meters and attack counts](../../build/m67a/probes.tsv)
- [Eight-bar study](../../build/m67a/corrido.tfly) · [Alternative accents](../../build/m67a/derecho.tfly) · [Controls and shapes](../MANUAL.md#llanos-instruments)
- [Device benchmark archive](../../build/brick-bench.tar.gz)

The two load-only exercises use original material, phrase IDs 0–85, and no samples. The harp opens, the bass hand answers, then the bandola and tiple enter. Each study lasts eight seconds, has 302 attacks and reaches 12 active lanes. Peak levels are −5.89 and −5.67 dBFS. Use a spare user song slot. No starter, arrangement of the featured piece or commercial recording was used.

## Playing

| SOUND family | New sound | Starting point |
|---|---|---|
| Pluck | Arpa Llanera | Rotate three treble lanes. Use a separate Trim +4 dB copy for bordoneo. The study sets Snap to 86 on that copy. |
| Pluck | Cuatro | A3 D4 F♯4 B3 in physical order. D doubles D4 on lanes 2 and 4. |
| Pluck | Tiple | Four triple courses, 12 wires in four voices. Course 54, Trim +2 dB. |
| Pluck | Bandola Llanera | A2 D3 A3 E4, single course. Shorten the louder jalao answer and try Snap 70–90. |
| Drums | Maracas | Both hands in one slot. Seeds 60, Shell 48, Drag 55, Contrast 20, Trim +3 dB. |
| Bass | Bajo Llanero | Short gated answers, Trim +7 dB. Leave space for the low harp. |

**Tiple tuning.** The D4 in the brief is the pitch of the outside wires. A [technical study, tuning discussion](https://repository.udistrital.edu.co/server/api/core/bitstreams/d6d71d7a-0306-4b3d-8592-8dc943bb7556/content#page=20) and the [written course table](https://en.wikipedia.org/wiki/Tiple#Colombian_tiple) support the modern sounding layout below. The frets add semitones to each whole course in the default tuning. Individual presets leave song tuning alone.

| Lane | Wires | Stored middle pitch |
|---|---|---|
| 1 | D4 D3 D4 | D3, MIDI 50 |
| 2 | G4 G3 G4 | G3, MIDI 55 |
| 3 | B4 B3 B4 | B3, MIDI 59 |
| 4 | E4 E4 E4 | E4, MIDI 64 |

A strum uses physical course indices even when a condition removes strings. Outside a gesture there is no fretboard position in a single note. The patch treats E4 and above as the unison course and lower notes as octave courses. This is an approximation for high frets on low strings. MIDI sends one note per course. The two additional wires are internal synthesis.

**Snap.** In SOUND → All Settings, change Snap below Palm Mute or Ring. Zero is neutral on every patch. Up to Level 45 the extra signal is exactly off. A harder pull raises tension briefly, then decays. Plain Pluck uses a retreating fractional delay tap and Courses shifts the oscillator increments. String displacement crossing a threshold excites a short, differentiated contact noise. Its strength follows the pull. The delay loop stays tuned. The buzz state is flushed near silence to avoid subnormal arithmetic.

**Strum.** In Advanced PHRASE press Select + A, Up from the first row, then A. Up/Down chooses Shape, Direction, Spread or Stop. Left/Right changes it. Hold X to preview, Y for help, A to apply, B to cancel. Confirm pitch replacement before writing. Select + B removes just the stroke. D, G, A7, Dm, Gm, Em, Am and Open show pitches and frets. Custom reads up to six occupied lanes in order, with their own gates. Changing Stop sets GAT 2 or 8. All changes form one undo. The manual lists both fret tables.

**Live.** Set Track Keys to Strum in SOUND → All Settings on a plucked track. This is a per-track session preference. Menu → Keys shows the selected shape and four directions. L/R swaps banks. A/B plays Down/Up and X/Y plays stopped Down/Up. Menu + Y opens help. Select toggles a take. Menu → Leave Keys releases the group. Switch Track Keys back to Notes for ordinary pads. Held MIDI and pedal voices remain reserved. Fewer than four free voices produces a busy message. A new stroke replaces the group, and changing the shape while holding a stroke affects the next one.

**Maracas.** Up, Down, Left, Right send 60–63 for right down/up and left down/up. A/B send 64/65 for accents and X/Y send 66/67 for sweeps, right then left. Other notes use the right dry hit. No kit is installed. Keep each hand on its own lane to overlap a sweep and a hit. Short gates give a swish. X2/X3 gives repeated hits. The hand codes survive octave shifts, transposition, pitch lock, Follow, steering, recording and recall. The seeded two-band shaker varies the rate of individual impacts and their spectral balance. One hand chokes only itself on the same track and slot.

## Implementation by file

| Files | Change |
|---|---|
| `src/engine/presets.c`, `presets.h` | Append IDs 220–225 in existing families. Existing built-ins keep their IDs. Optional patches still resolve by sample slot. |
| `src/engine/engine.h`, `strum.c` | Patch, voice and take state, packed gesture byte, hand names, fret tables and a shared applicability check. |
| `src/engine/sound.c` | Snap, three-wire Courses with opposed detuning and octave-aware band limiting, shaker excitation and resonances. |
| `src/engine/engine.c`, `arpeggiator.c`, `arrangement.c` | Deadline dispatch, pick direction, stop damping, group reservation, fixed hand codes, preview and outgoing-scene isolation. |
| `src/engine/midi_out.c`, `midi_out.h` | Timestamp notes at attack. Balance repeated wire note-ons at the last release of a strummed unison. |
| `src/engine/notes.c`, `vary.c`, `src/ui/simple.c` | Quantize a group once, preserve gestures when isolating linked phrases, roll back the entire conflicting group, keep the shaker out of pitched variation. |
| `src/engine/song.c`, `src/ui/my_sounds.c` | Optional records, validation, fallback and patch round trips. |
| `src/platform/queue.h` | Publish changed gesture pages with the note grid, pass grouped commands, report a busy pool and map the hands. |
| `src/ui/editor.c`, `draw.c`, `record.c`, `ui.h` | Advanced step editor, patch fields, live pad mode, help and hints. Existing Simple editing flow remains intact. |
| `tools/levels.c`, `llanos.h`, `llanos_listen.c` | Factory meter gates, original grids, listening matrix and separate contact experiment. |
| `tests/llanos.c`, `llanos_budget.c`, `metal.c`, `my_sounds.c`, `ui.c`, `screens.py` | Timing, audio, storage, memory, controller and screen coverage, callback bench. |
| `Makefile`, `README.md`, `docs/MANUAL.md`, both M67a reports | Targets, catalogue, playing instructions, file format, listening and device handoff. |

### Scheduling and boundaries

One position holds one gesture alongside ordinary cells. All sounding lanes need the same slot and offset, positive GAT, and plain Pluck or Courses. Ratchets, RTR, mixed rows, an active arpeggiator, added harmony or role and incompatible patches use the ordinary path. The editor explains the conflict and marks saved gestures BYPASS. Gate duration still counts from the grid attack. Independent conditions thin the stroke. Matching Fill conditions keep it together.

The common tick runs after swing and timing. For N accepted strings, rank j starts at `round(j × span / (N−1))` frames. One survivor starts immediately. The 9 ms default gives frames 0, 144, 288 and 432 at 48 kHz. The 1–24 ms span contracts before the next step or shortest gate, including delayed ticks and tempo changes. Each pending start lives on its lane, separate from repeats. It retains pitch, slot, Level, course and direction while the earlier string rings. The renderer splits at deadlines. OFF, replacement, stealing, live release and transport resets cancel starts. An outgoing fade owns a private copy. Rendering adds no allocations, locks or file reads.

Stop damps ringing strings of the same part and applies Palm 96, Attack 1 ms and Release 17 ms locally. A listening-only wrapper adds one seeded 6 ms differentiated burst on the first string in `contact.wav`. Its difference from Palm alone peaks at −33.56 dBFS. The player ships Palm alone pending a listening preference. The live take records one timestamp and a physical note list, reserves a contiguous span and checks linked copies before committing. The rollback copy is used off the audio thread. A conflict counts once. Preview is excluded from recording.

### Storage and fallback

No file version change. The writer emits ordinary notes, levels, offsets and GAT before `#tf-strum phrase position direction ms stop`. Phrase is 0–2047, position 0–15. Direction and stop are flags. Bits 0–4 hold ms, bit 5 Up, bit 6 Stop. Bit 7 is unused. Zero means Off. Shapes are the cells themselves. A linked phrase carries its gesture.

After the sound record, `#tf-strings target slot snap fret` stores 0–100 pull and 0 standard, 1 Cuatro or 2 Tiple. Special fingerings require Courses. `#tf-shaker target slot seeds shell drag contrast` uses four 0–100 controls over centred Noise, BP 5700, ADSR 3/60/0/28. Target −1 selects the base bank or use the current zero-based scene. My Sounds uses `strings` and `shaker` without target or slot. Absent records are neutral. Validation rejects bad counts, scopes, orphaned or duplicate records and invalid values transactionally.

Older comment-skipping readers hear simultaneous chords, short gates, ordinary Courses or Pluck and short Noise hits. Direction, stop damping, the third wire, Snap and the moving brush disappear. Resaving in an older version loses these extensions. The studies use the legacy phrase range.

## Verification

### Levels and stems

Factory settings use Level 100, track volume 80, no sends, 0.8 seconds held in two seconds. Targets allow ±1.5 LU. Bass also needs HP150 ≥ −24 and all peaks below 0 dBFS. [Factory log](../../build/m67a/logs/levels-final)

| Patch or probe | Full | HP150 | Peak dBFS |
|---|---:|---:|---:|
| Arpa C4 | −17.88 | −18.82 | −11.94 |
| Arpa C2, Trim +4 | −15.69 | −20.49 | −6.87 |
| Cuatro | −17.61 | −18.81 | −9.38 |
| Tiple | −18.47 | −19.31 | −11.41 |
| Bandola | −17.66 | −18.85 | −10.51 |
| Bajo C2 | −15.69 | −21.37 | −4.78 |
| Maracas right down | −23.88 | −23.89 | −9.08 |
| Right sweep and left accent | −19.24 | −19.24 | −6.33 |

Ordinary hits measured −24.81 to −23.88 against −24. Accents and sweeps measured −22.15 to −21.78 against −22. For the simultaneous probe I used −19, the power sum of two independent −22 signals. All eight pre-existing kit checks passed.

Dry stem checks at Levels 40, 70 and 100 covered Arpa 36–91, Cuatro 57–78, Tiple 50–76, Bandola 45–76 and Bajo 28–55. Minimum fundamental energy fraction was 0.534, largest adjacent RMS change 0.84 dB, largest absolute sample 0.595 and largest successive difference 0.110. Stereo was finite and centred. These check pitch strength, discontinuities and headroom. A listening check for clicks and realism remains open.

The 18 hard-pull files cover C2, E2 and A1 for each patch at each Level and Snap 0, 50 and 90. At Level 40 all three WAVs per instrument are identical. At Level 100 the RMS of successive sample differences over the first 10 ms of all three notes rises from −32.4 to −31.1 to −28.2 dBFS for the bass harp, and −51.5 to −42.1 to −37.1 for Bandola. This measures attack edge. The low Bandola probe deliberately goes below its usual register. The reply pair tests normal pitches too.

### Regression checks

The baseline was 57becb2. I used the 22 factory songs including `demo.tfly`, both fixtures, and generated nonempty BRICKSYNTH inputs for versions 1 through 8. Each migration file contained a linked sounding step.

| Comparison | Result |
|---|---|
| Canonical saves | All 32 byte-identical. An extra exercise with all 24 optional patches also matched. |
| Whole 24-bit master and stem files without the bank | 149 of 149 SHA-256 matches. [Before](../../build/m67a/base/hashes) · [After](../../build/m67a/release/hashes) |
| Complete synthetic bank | 158 of 158 SHA-256 matches including the extra exercise. [Before](../../build/m67a/mock/base/hashes) · [After](../../build/m67a/mock/release/hashes) |
| Float rendering | Compared 256 against 19 + 237 for 1,500 blocks per file. Every sample matched within each build. Old and new hashes matched for all 33 inputs [without the bank](../../build/m67a/release/float-absent) and [with it](../../build/m67a/release/float-mock). |
| Earlier reader | All 36 generated songs rendered identically at 24 bits on the old reader and the candidate with only the three new comment types stripped. [Render log](../../build/m67a/logs/fallback4) |

The distributed optional recordings were unavailable. I generated distinct 44.1 kHz tones for all 75 slots to exercise the complete-bank path, including the moved in-memory preset indices. The extra exercise changed sound between absent and present banks, as expected. This verifies lookup and compatibility with populated slots. It cannot establish loudness or sound quality for the distributed bank.

- `make test` and `make sanitize` passed the full engine suite. [Release log](../../build/m67a/logs/test4) · [Address and undefined behavior sanitizers](../../build/m67a/logs/san4). I used a local compiler wrapper to reuse engine objects with matching flags. The sanitizer build ran in a separate copy under this worktree to isolate the generated fixtures.
- `make llanos-test` checks the fret tables, pitch classes, physical order and unisons, MIDI onsets and final offs, interrupted ranks, fill and repeat precedence, one-tick gates, tempo, jitter, step 0F wrap, six lanes, stealing, cue, cut, fade, preview, sustained MIDI, linked overdub, undo, full tables, format rejection and dry stems. It checks all eight shaker gestures through transposition with split renders, hand overlap, repeated attacks, held energy and all four controls. A separate [144-case sweep](../../build/m67a/sweep.c) combined quadruple speed, three tempos, swing, timing variation, offsets 0–5 and gates 1 and 8. [Results](../../build/m67a/logs/sweep) showed no split-render drift or missing groups.
- `make ui-test` passed with dummy audio and display, virtual controls and fakes. Historical picker captures keep the original catalogue fixture and selected row. The new captures and picker walk use the expanded list. No existing screen or PCM golden changed. The PCM checks returned `c29d9a0b` and `d8ff59a9` for the main and v3 demo fixtures. `make readme-check` verified the catalogue and 379 local links.
- `make llanos-listen` reproduced the same SHA-256 manifest on consecutive runs. The manifest covers all 73 audio and grid files. The contact trial exists only in the listening executable.
- `./build.sh` and `./build.sh desktop` built without warnings. [AArch64](../../build/m67a/logs/brick4) · [Desktop](../../build/m67a/logs/desktop4). Both executables require only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6`. The AArch64 bench needs only libm and libc. Highest GLIBC version from `readelf -V` is 2.29 on all three.
- `make brick-bench-pack` includes `llanos-budget-aarch64` and `build/m67a/corrido.tfly` alongside the existing probes. [Pack build](../../build/m67a/logs/pack4)

### Memory and editing

On the desktop Step remains 8 bytes and StepRule 5. The gesture grid adds 32,768 bytes. The 412-byte Instrument adds 4 bytes in each base and scene slot. Song grew from 3,303,768 to 3,340,888 bytes, or 52,202 history chunks of 64 bytes, within the 16-bit index. Voice is 9,008 bytes, Engine 9,272,224 and Queue 77,660,024. A 100-edit tempo journal used 3,352,312 bytes with a 70,449,752-byte limit. Dense eviction, undo and redo passed. The last gesture page sets dirty bit 63. Host compiler stack estimates were 4,256 bytes for engine_render, 624 bounded for strokes, 256 bounded for voice_tick and 160 for live_strum. These figures describe individual frames. Whole-thread peaks on the device remain unmeasured.

### Desktop callback cost

The new benchmark covers 119 cases per run at 48 kHz, 256 frames. Held and repeated series use 1, 8, 16, 24 and 32 voices, E1 on the two low patches, X3 on Bandola and X2 elsewhere. The loaded exercise includes cold entry and separate cue runs with scene cuts and fades. REC feeds zeros through the capture ring and drains the recording ring. VIEW reads the normal display tap. Each stress row runs 750 blocks and each study row runs 3,000. The peak column counts current engine lanes.

Three runs pinned to CPU 7. Times in µs are the median of run means, worst p95, maximum and largest first block. [Run 1](../../build/m67a/logs/idle1) · [Run 2](../../build/m67a/logs/idle2) · [Run 3](../../build/m67a/logs/idle3)

| Case | Mean | p95 | Max | Entry | Peak |
|---|---:|---:|---:|---:|---:|
| Arpa X2, Snap 0 | 97.43 | 188.10 | 199.94 | 195.65 | 32 |
| Arpa X2, Snap 90 | 141.24 | 223.38 | 250.70 | 239.26 | 32 |
| Tiple X2, Snap 0 | 150.06 | 156.14 | 164.75 | 164.75 | 32 |
| Tiple X2, Snap 90 | 175.19 | 184.32 | 200.84 | 200.84 | 32 |
| Bandola X3, Snap 90 | 130.10 | 138.83 | 163.41 | 163.41 | 32 |
| Shaker X2 | 116.75 | 125.86 | 132.85 | 126.13 | 32 |
| Tiple open | 21.83 | 23.07 | 30.50 | 20.28 | 4 |
| Tiple stops | 12.85 | 22.56 | 26.08 | 16.68 | 4 |
| Six-string open | 21.05 | 22.62 | 24.59 | 17.73 | 6 |
| Six-string stops | 12.44 | 21.74 | 25.02 | 15.60 | 6 |
| Two sweeps | 10.32 | 11.56 | 21.43 | 18.01 | 2 |
| Loaded study | 26.96 | 36.95 | 62.24 | 60.89 | 12 |
| Study + REC/VIEW | 27.23 | 37.20 | 62.14 | 55.89 | 12 |
| Cues | 31.77 | 58.46 | 315.88 | 31.87 | 9 |
| Cues + REC/VIEW | 31.91 | 58.62 | 99.85 | 35.96 | 9 |

Across these three runs there were zero steals, late blocks or drops. The largest block across all cases was 701.831 µs. An earlier [contended run](../../build/m67a/logs/bench-release) had nine late blocks while I had both benchmarks pinned to CPU 6. I separated those jobs for the reported measurements.

### Existing budget suite

`tests/budget.c`, Linux x86-64, CPU 7, identical optimization flags and inputs, three sequential pairs with the order reversed for the second pair. Numbers are medians. Higher realtime multiples are faster. For the monitor rows each run supplies two trials per VIEW state. [Baseline 1](../../build/m67a/logs/baseline1) · [2](../../build/m67a/logs/baseline2) · [3](../../build/m67a/logs/baseline3) · [Candidate 1](../../build/m67a/logs/current1) · [2](../../build/m67a/logs/current2) · [3](../../build/m67a/logs/current3)

| Workload | 57becb2 | Candidate |
|---|---:|---:|
| Four-tool fixture | 118.06× | 117.74× |
| Startup demo | 127.51× | 133.22× |
| Eight-track worst + REC + monitor | 44.52× | 44.89× |
| Full FX + Motion + Granular 32 + REC + monitor | 26.43× | 26.19× |
| Eight-track monitor VIEW off, µs | 116.61 | 116.24 |
| Eight-track monitor VIEW on, µs | 116.67 | 116.12 |
| RimeFade VIEW on, mean / p95 / max µs | 52.69 / 79.71 / 402.61 | 52.75 / 79.28 / 411.96 |

No recording drops. One candidate VIEW-off callback took 6.120 ms in run 3 and missed its deadline. The cause is unverified. I repeated the same `view_budget` loop ten times on CPU 6 with fake capture, comparing PCM every trial. The [75,000-block follow-up](../../build/m67a/logs/viewcheck) had zero late blocks and drops, with maxima of 0.482 ms off and 0.469 ms on. The paired medians show mixed small changes across the heavy cases. Device timing remains a release check.

### Screen checks

[All 45 PNGs](../../build/m67a/screens.tar.gz) · [UI test log](../../build/m67a/logs/ui7). The 15 views have standard, small and square captures. The controller tests covered applying and undoing a stroke, the replacement prompt and cancellation, removing only the gesture, changing a held shape, leaving Keys mid-stroke, and all eight hand codes. The layout check covered 5,499 label layers with zero overlaps or overflows.

| Area | Captures |
|---|---|
| SOUND | [Presets](../../build/llanos-presets.png) · [Snap](../../build/llanos-snap.png) · [Track Keys](../../build/llanos-track.png) |
| PHRASE | [Step](../../build/llanos-step.png) · [Shape](../../build/llanos-strum.png) · [Custom](../../build/llanos-custom.png) · [Help](../../build/llanos-strum-help.png) |
| Editing | [Replace](../../build/llanos-replace.png) · [Bypass](../../build/llanos-bypass.png) |
| Live | [Shape pads](../../build/llanos-keys.png) · [Keys help](../../build/llanos-keys-help.png) |
| Maracas | [Settings](../../build/llanos-shaker.png) · [Help](../../build/llanos-shaker-help.png) · [Hand pads](../../build/llanos-hands.png) · [Step label](../../build/llanos-hand-step.png) |

## Device handoff

From the extracted `brick-bench/` directory run `./llanos-budget-aarch64`. Keep its relative path to `build/m67a/corrido.tfly`. Run the existing `./budget-aarch64` separately and compare with the earlier device baseline. The new probe prints the preset ID, case, Snap, voice request, REC/VIEW flag, mean, p95, max, first block, peak occupancy, steals, late blocks and drops. IDs 220–225 follow the table above, 219 is the six-string guitar, and −1 denotes the study.

1. Check the loaded mix and cues against 1.76 ms mean and 2.55 ms p95 and max, no missed 5.333 ms deadline, steals or drops. Measure UI usage during playback and REC against the 7–16% reference. Inspect the dense 32-voice Tiple and hard pulls separately.
2. Compare low Arpa at Snap 50 and 90 with the bass present. Does the hard pull carry on the small speaker without masking the note? Is the high Bandola answer distinct enough?
3. Try 4, 9 and 24 ms against the simultaneous chord. Does the stopped stroke need the trial burst? Check whether the high E unison stays clear and whether the left accent comes through a right sweep.
4. Compare the two attack patterns and the shortened lateral brush with the held sweep. The featured song belongs to the next milestone.

No handheld, hardware MIDI, physical audio device, speaker or subjective listening test was used here. The source changes are uncommitted in the supplied worktree. Its Git metadata is read-only.
