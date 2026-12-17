<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56a · Bowed strings

Worktree `tf-m56a` at `091c9f7`. The ten new Strings sounds use an opt-in bow over Ensemble. The [listening guide](TF-M56a-LISTEN.md) covers the [40 WAVs and five editable studies](../../build/m56a/listen.tar.gz). The [Brick benchmark pack](../../build/brick-bench.tar.gz) includes the new sweep. The desktop checks support moving to a listening and timing pass on the Brick. Neither sound quality by ear nor A53 performance has been verified here.

## Memory first

The bow needs eight bytes per instrument. With the base bank and sixteen scene banks this adds 8,704 bytes per Song. The former 101 images alone would occupy 110,698,424 bytes, over the 110,000,000 byte test. This triggered the brief's history step.

* `src/ui/history.c` keeps the current image and up to 100 edits. Before allocating it counts History itself, the current image, each dense Song and each changed 64-byte chunk plus its two-byte index. It evicts the oldest edits until the new entry fits within 64 MiB plus one Song. Allocator metadata is outside the count. The current image stays resident. Swapping for undo/redo, gesture joins, labels and redo invalidation use the existing journal.
* `tests/ui.c` retained all 100 tempo changes at 1,107,448 bytes against a 68,204,888 byte limit. The dense test checks the bound after every change. After 101 changes the last 61 fit, undo reaches state 40 and redo returns to 101. `tests/metal.c` allows exactly the eight additional instrument bytes.
* Native sizes in bytes went from 400 to 408 for Instrument, 36,208 to 36,720 for the scene state, 1,087,320 to 1,096,024 for Song, 8,960 to 8,968 for Voice and 6,994,440 to 7,004,152 for Engine. Bow state fits the existing voice union. Phrase and chain limits, step representation and full scenes stay as before. The rest of the capacity work belongs to M57.

The shared Git index was read-only when staging the first step. All changes remain uncommitted in this worktree.

## Implementation and controls

* `src/engine/engine.h`, `sound.h` and `sound.c` add a model byte and seven controls separately from Piece. The oscillator blends phase-aligned band-limited odd and saw tables. The band selection covers the higher of current and target pitch with 1.6% margin for detune and vibrato. Note level drives gain, a short high-passed hair noise burst and opening brightness. Position changes the blend and brightness. Rosin scales friction. The song seed, track and event serial make attacks repeatable. The model has no friction delay loop.
* Two damped modes use fixed centre frequencies and bandwidths per body at attack. Cello and bass get extra low-register weight below 180 Hz. Ring adds narrow D4 and A4 modes relative to the song's A reference, with an equal-tempered fifth. Bow drive lifts over the first 35 ms of release and the amplitude envelope bounds the sympathetic tail. One to three internal players share a lane, with separate phases, stagger up to 4 ms, independent noise draws and outer detuning up to about ±6 cents from Spread. The sum goes through the existing filter and pan.
* `src/engine/engine.c` handles slurs, pressure and restart smoothing. `arrangement.c` preserves the active Bow state for outgoing fades. Coefficients are set at attack or on the 64-frame control clock with pitch and filter ramps and per-frame pressure smoothing. The renderer uses fixed storage with no allocations, locks or file operations.
* `src/engine/presets.c` and `presets.h` append 179–188, preserving earlier built-in IDs and kit order. Pizzicato 57 changes only factory gain from 99 to 86, down 1.22 LU in the paired probe. Songs carry their own patch values. `src/engine/vary.c` includes Position and Rosin in tone variation.
* `src/ui/editor.c`, `draw.c`, `ui.h` and `README.md` cover the Strings picker, All Settings rows, hints, Keys and help. The new rows appear only for a bow patch. Spread is shared with Ensemble. Simple mode keeps its existing controls.

| Body | Low mode Hz / bandwidth Hz | High mode Hz / bandwidth Hz |
|---|---:|---:|
| Violin | 465 / 125 | 2750 / 910 |
| Viola | 360 / 105 | 2110 / 740 |
| Cello | 185 / 90 | 1140 / 425 |
| Bass | 121 / 74 | 695 / 280 |

On **SOUND**, press **A** on Preset and choose **Strings**. In All Settings use **A + left/right** for fine adjustments, **A + up/down** for larger steps, **Select + B** to reset, **X** to preview and **Y** for help. Use sounding pitches for Violone 16′. In **Keys**, left stick up applies pressure to held pads. For sequence control route a slow LFO to **Bright** in MODS. The larger positive input drives 5.5 Hz vibrato from rest up to ±20 cents scaled by Vibrato. Section starts with two players at about ±3 cents and 35% vibrato depth. Bebung keeps its own raised centre and minimum.

In **PHRASE** use the instrument column for separate stroke slots and **Select + X** to edit a slot. This leaves offset and GAT available together.

* Try GAT 4–5 for détaché, 2–3 for spiccato. Sautillé alternates weight and rebound by event serial, so intervening events can affect the alternation. Bridge emphasizes upper harmonics. X2 re-attacks. Ordinary bow restarts fade a residual over 96 frames.
* For adjacent sixteenths use GAT 7 on the predecessor and a Legato slot on arrival. Exactly one tick of overlap is consumed. The Tracker prefers the same lane. For offset ornaments it can also take the partner of 1/2, 3/4 or 5/6. A trill uses offsets 0 and 3 with GAT 4. Reserve independent pairs for double stops, for example lanes 1 and 3.
* Body, Players and Ring on/off must match. Released, stolen, harmony-owned, arpeggiated and just-started voices cannot donate. A cut, rest or failed match gives a fresh attack. A successful arrival keeps phase, noise, envelope, vibration and filter state with a new event serial and MIDI identity. Pitch sources and level crossfade for 144 frames (3 ms) without a second bow transient. Use PITCH on a continuation cell for a slide.

## Files and compatibility

`src/engine/song.c` saves an optional comment after the corresponding Ensemble sound in v7/v8. No version bump is needed.

```
#tf-orch target instrument model stroke position rosin body players vibrato ring
```

Target −1 is the base bank, otherwise the current zero-based scene. Model 1 selects the bow. Strokes 0–4 are détaché, spiccato, sautillé, legato and bridge. Bodies 0–3 follow the table above. Players is 1–3 and the remaining controls are percentages. Missing and all-zero payloads keep legacy behaviour and are omitted on save. Validation covers count, ranges, model, duplicates, target, ordering, engine and incompatible Piece data. Older readers play the Ensemble fallback and lose the extension on resave. `src/ui/my_sounds.c` stores the same payload starting with model on an optional `orch` line before `slices`. Older standalone sound readers skip files with this new line.

* Compared against a desktop build of `091c9f7` from a local archive. All shipped songs and both fixtures, including the BRICKSYNTH 3 startup `demo.tfly` and Prism Drift, yielded identical 24-bit whole-song masters and stems, 90 WAVs. The [old](../../build/m56a/old.sha) and [new](../../build/m56a/new.sha) manifests both hash to `52151aa3a120ddc7ca966177a78a3bdaba735de16b9c9c73fdd86965ff5c1e30` with SHA-256.
* With additional BRICKSYNTH 1, 2 and 4 examples, all 18 canonical saves matched byte for byte. Whole-duration float output and stem state at block ends matched for 256 versus 19+237 frame rendering. The [baseline](../../build/m56a/old-full.compat) and [current](../../build/m56a/new-full.compat) song and audio hash lists agree. The first extended run had concurrent writers to the synthetic inputs. Regenerating those inputs once before both reads resolved it.
* `sh tests/bow_fallback.sh build/base/build/desktop/tumblefly` passed on the five studies and a scene fixture. The real old reader rendered each extended file byte-identically to the current reader with the comments stripped, at 24 bits over the whole song. [Reader log](../../build/m56a/reader.log)

## Levels and listening

`tools/levels.c` adds the C2 gates and extends its meter buffer for the 26-second excerpt. `build/levels --check --kits` passed all 189 built-ins, nine paired amps and eight kits. The optional sample pack was absent. The [M48a measurements](../../build/m56a/factory.tsv) give peaks in dBFS and maximum momentary loudness in LUFS, full band and after the 150 Hz high-pass.

| ID | Strings | Peak | Full | HP150 |
|---:|---|---:|---:|---:|
| 57 | Pizzicato | −7.70 | −19.23 | −20.29 |
| 179 | Solo Violin | −13.39 | −18.01 | −18.89 |
| 180 | Violin Spiccato | −11.94 | −17.96 | −18.81 |
| 181 | Violin Sautille | −11.78 | −17.99 | −18.84 |
| 182 | Violin Legato | −13.39 | −18.01 | −18.89 |
| 183 | Violin Bridge | −11.88 | −18.06 | −18.68 |
| 184 | Violin Section | −15.28 | −18.02 | −19.05 |
| 185 | Viola | −13.23 | −18.10 | −19.05 |
| 186 | Cello | −15.36 | −18.01 | −18.95 |
| 187 | Violone 16′ | −14.45 | −18.05 | −18.88 |
| 188 | Viola d'amore | −13.20 | −18.02 | −19.00 |
| 186 | Cello at C2 | −9.58 | −16.00 | −19.72 |
| 187 | Violone at C2 | −8.28 | −15.22 | −19.31 |

`make bow-listen` runs `tools/bow_listen.c` with the factory meter. `tools/bow_texture.h` supplies the same six-track music to the benchmark. All 17 A sides matched the original M56 probe WAVs byte for byte. B retains the double harpsichord in the group, adds the one-tick overlaps for slurs and trills, and uses dry Ring for d'amore. Compare at the actual mix levels first, then match loudness using [probes.tsv](../../build/m56a/probes.tsv). The group moves from −13.32 to −11.71 LUFS. All 40 checksums passed after extraction.

| Study | Seconds | Events | Peak lanes at block ends | Peak dBFS | LUFS |
|---|---:|---:|---:|---:|---:|
| [Solo](../../build/m56a/solo-line.wav) | 9 | 65 | 3 | −9.01 | −16.35 |
| [Section](../../build/m56a/section-line.wav) | 9 | 65 | 3 | −10.45 | −16.57 |
| [Six tracks](../../build/m56a/group-B.wav) | 5 | 150 | 11 | −1.85 | −11.71 |
| [Winter I, bars 1–8](../../build/m56a/winter-I-1-8.wav) | 26 | 312 | 6 | −4.93 | −14.63 |
| [Largo texture](../../build/m56a/rain-II.wav) | 13 | 53 | 6 | −10.62 | −17.57 |

The Winter table is a hand reading of Le Cène plate 520, F-Pn scans IMSLP 310709–310713, printed pages 14, 12, 12, 8 and 9. `CREDITS` records all five source digests. The organ and cello line is doubled on the existing 8′ harpsichord without realizing the figures. Short alternating weights, quarter = 76 and Vallotti at A = 415 Hz are editorial. The rain study is an original two-bar E-flat texture. Full score proofing, continuo realization and the second demo remain later work.

## Desktop cost

Intel Core Ultra 9 285HX, GCC 15.2, C11, O3, no math errno, FP contraction off. Two runs of `tests/budget.c` with simulated capture. The second pair ran in reverse order pinned to CPU 6. Other test work overlapped. Higher realtime multiples are faster. The benchmark's demo label is Prism Drift. Startup demo compatibility was checked separately above.

| Measure | [Before](../../build/m56a/before.log) | [After](../../build/m56a/test.log) | [Before 2](../../build/m56a/before2.log) | [After 2](../../build/m56a/after2.log) |
|---|---:|---:|---:|---:|
| Owner four tools × realtime | 116.87 | 117.27 | 121.46 | 121.04 |
| Demo fixture × realtime | 132.52 | 133.53 | 133.48 | 133.57 |
| Eight heavy tracks + REC + monitor × realtime | 45.86 | 45.51 | 44.94 | 44.82 |
| First VIEW on mean µs | 114.440 | 115.322 | 115.524 | 115.300 |
| Worst of four VIEW on/off maxima ms | 0.410 | 0.216 | 0.430 | 0.143 |
| Legacy Ensemble ns/voice/sample | 12.61 | 13.14 | 12.66 | 13.12 |

Zero late blocks or REC drops in the VIEW comparisons. The heavy mix slowed by less than 1% in both pairs. Isolated legacy Ensemble took about 4% longer in both runs. Check that difference on hardware before release.

`Makefile` adds bow-test, bow-listen, bow-budget and the AArch64 sweep to brick-bench-pack. `tests/bow_budget.c` measures 750 blocks per pass at 48 kHz. Each cell is the median of three paired runs in **µs per voice per 256 frames**, subtracting the playing empty engine. [Full sweep](../../build/m56a/bow-budget.log) includes whole callback mean, p95, maximum, entry, peak occupancy, steals, late blocks and drops.

| Patch and case | 1 | 8 | 16 | 24 | 32 |
|---|---:|---:|---:|---:|---:|
| Solo static | 3.423 | 2.566 | 2.540 | 2.545 | 2.557 |
| Solo slurs | 2.554 | 2.571 | 2.545 | 2.554 | 2.545 |
| Solo pressure | 3.254 | 3.188 | 3.164 | 3.157 | 3.162 |
| Solo 32nds | 3.160 | 3.142 | 3.092 | 3.102 | 3.102 |
| Solo slide | 2.583 | 2.676 | 2.668 | 2.694 | 2.718 |
| Solo release | 2.387 | 2.387 | 2.342 | 2.348 | 2.364 |
| Section static | 2.915 | 2.869 | 2.851 | 2.848 | 2.860 |
| Section slurs | 2.910 | 2.862 | 2.850 | 2.863 | 2.862 |
| Section pressure | 3.827 | 3.762 | 3.716 | 3.719 | 3.754 |
| Section 32nds | 3.987 | 3.863 | 3.860 | 3.816 | 3.839 |
| Section slide | 2.940 | 2.947 | 2.953 | 2.969 | 2.989 |
| Section release | 2.935 | 2.874 | 2.840 | 2.822 | 2.824 |

Static at 32 voices, in the same units, gave Spiccato 2.549, Sautille 2.533, Legato 2.542, Bridge 2.537, Viola 2.542, Cello 2.542, Violone 2.550 and d'amore 3.136. Low Violone X2 cost 3.093. Across the 306 measured runs the largest whole-block p95 was 140.497 µs and maximum was 189.891 µs. No steals, late blocks or drops. The six-track exercise with synthetic input, VIEW and REC peaked at 11 lanes. Median whole mean was 38.265 µs, largest p95 47.518 µs and maximum 77.650 µs. The separate [metal and amp sweep](../../build/m56a/metal-budget.log) also ran.

**Projection only.** Scaling the 32-voice Section restarts by the M55 Brick Ensemble anchor gives 3.839 × 48.24 / (12.66 × 0.256) ≈ 57 µs/voice. Architecture differences make this a rough estimate. Using the plan's higher 65 µs allowance and 450 µs reserve gives 1.165 ms for the 11-lane exercise and **1.490 ms for Winter's projected worst scenes D and O** at 16 voices including tails. At 20 voices it reaches 1.750 ms. Long fades or more tails can exceed 1.76 ms. These are mean estimates for planning. The full Winter score has yet to be built and measured.

## Verification and builds

* [make test](../../build/m56a/test.log) and [make sanitize](../../build/m56a/sanitize.log) exited 0. Both ran in isolated copies under build with a local GCC wrapper reusing engine objects by flag set. The engine sources match this worktree. The PCM golden stays `c29d9a0b`. Reran the final bow and My Sounds tests [optimized](../../build/m56a/focused-test.log) and [with ASan and UBSan](../../build/m56a/focused-sanitize.log). The final level checker and listening generator also produced identical measurement tables under sanitizers.
* `tests/bow.c` checks format round trips and rejection, Vary, voice continuity, MIDI and serial identity, offset handoffs both ways, simultaneous arrivals, unrelated held notes, cuts, fades, attacks, rosin, seed variation, pressure isolation, body registers and tails. The dry stem's largest adjacent sample change was 0.072348 overall and 0.003971 at the two tested joins. Neither join drew new noise. Repeated GAT 4 and X2 GAT 2 notes left silent frames at 76, 120 and 156 BPM. The largest sample change across these timing tests was 0.1281. Split callbacks matched.
* With full Keys pressure, measured extrema were ±19.9990 cents with mean −0.000030 cents over 11 cycles. At rest the phase increment was constant. D4 and A4 tail energy exceeded that of the respective next semitones by 31.3 and 45.3 dB. Compare [Ring off](../../build/m56a/open-off.wav) and [Ring on](../../build/m56a/open-on.wav).
* `tests/my_sounds.c` exercises standalone bow patches and malformed files. [make ui-test](../../build/m56a/ui2.log) passed with dummy SDL audio and video, simulated input and virtual ports. `tests/ui.c` covers bow edits, reset, undo, redo, engine changes and history. The layout check found zero collisions or overflows across 5,268 label layers. `tests/screens.py` adds 12 hashes. Existing goldens remain unchanged. The final screenshot check passed.
* [./build.sh](../../build/m56a/brick.log), [./build.sh desktop](../../build/m56a/desktop.log) and [make brick-bench-pack](../../build/m56a/pack.log) built without warnings. [ELF inspection](../../build/m56a/elf.log) gives AArch64 and maximum GLIBC_2.29 for the application and all three probes. The app uses SDL2, libm and libc. The bow probe uses libm and libc. No new shared libraries. Checked the [archive inventory](../../build/m56a/pack-files.log) and compared the three packed executables byte for byte with the builds.

### Screenshots

| View | Normal | Small | Square |
|---|---|---|---|
| Strings | [Picker](../../build/bow-presets.png) | [Picker](../../build/small-bow-presets.png) | [Picker](../../build/square-bow-presets.png) |
| All Settings | [Controls](../../build/bow-settings.png) | [Controls](../../build/small-bow-settings.png) | [Controls](../../build/square-bow-settings.png) |
| Bow help | [Help](../../build/bow-help.png) | [Help](../../build/small-bow-help.png) | [Help](../../build/square-bow-help.png) |
| Keys | [Pressure](../../build/bow-keys.png) | [Pressure](../../build/small-bow-keys.png) | [Pressure](../../build/square-bow-keys.png) |

## Open questions for the device pass

1. Does the exposed solo sustain and change fingers convincingly on headphones and speaker? Compare the solo and section line, attack bite, rapid repeated notes, trill joins and vibrato at rest. Does the steady tone warrant a friction-loop prototype?
2. Can the solo be heard above two desks, and does Pizzicato still speak quietly under the rain study? Check the bass octave for congestion and D/A tails for excess level.
3. From the unpacked writable `brick-bench/` directory run `./budget-aarch64`, `./metal-budget-aarch64` and `./bow-budget-aarch64`. Compare paired baselines, especially Ensemble, X2 bursts, VIEW and REC, then time the UI separately. Check ≤65 µs/voice, mean ≤1.76 ms, p95 ≤2.55 ms and the separate 2.55 ms reference maximum. Record every excursion, the 5.333 ms deadline, overruns, steals, drops and UI share against 7–16%. Require zero overruns and drops. Repeat under the eventual worst real scenes and transitions before release.

No device access, deployment, real audio I/O or listening evaluation was performed. Generated audio, logs, screenshots and archives are local build artifacts.
