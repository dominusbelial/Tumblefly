<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M68 · Guaracha from sketch to USB

**Owner review · 18 December 2026 · `tf-m68` at `d5943ff`**

**Ship the export work first.** Give any song an opt-in USB WAV preset and keep today's Export defaults. Then ship a four-bar starter and an original tutorial using existing synthesis. The main musical change worth making is where the bass stops. The main engineering work is getting the right bars out, with the first kick intact, predictable length and a name that survives transfer.

[Eight-bar trial](../../build/m68/pulse.wav) · [Editable grid](../../build/m68/pulse.tfly) · [Listening ZIP with comparisons and stems](../../build/m68/listen.zip) · [Timing pack](../../build/m68/bench.tar.gz)

These links point to disposable local probes under `build/m68/`. Listen for the gap at **3.721 s** and the return at **7.442 s**. The mix measures **−16.0 LUFS integrated, −2.3 dBTP**. The sub share moves from **−31.5 dB** in the break to **−3.0 dB** in the drop. I recommend **zero new voices or factory patches** pending listening.

The use case is Colombian club guaracha, aleteo and zapateo. Keep a straight 129 BPM pulse, let short syncopations move around it and leave space for the next track. The one 172 reading is insufficient reason to change tempo. The supplied measurements are directional. No reference audio was sought or used. The new material uses original notes, no recordings and no optional pack. The product ends at portable files. Mixing, cue preparation and playback belong to the user's existing setup.

## 1 · What works today

| Path | Current behavior | Missing for this workflow |
|---|---|---|
| **Menu → Export**, then **Start** | Stops playback, renders a song copy on a worker with progress. New song defaults to Song, 48 kHz, 16-bit, stems off. Saved songs can override these. First free `exports/0001.wav` through `9999.wav` with corresponding stem checks. | No named delivery preset, free-space estimate, musical filename, club pass or selectable intro/outro. |
| Desktop `--render song.tfly out.wav` | Explicit paths relative to caller. Defaults to Whole and master only, inherits song depth/rate. `--bits 16\|24`, `--rate 44100\|48000`, `--stems`. No audio device. | CLI caller must manage names. Final rename can replace an existing destination. No range start, scene occurrence, isolated event or track filter. |
| **Song / Bars / Seconds / Score** | Plain Song takes one grid cycle with tempo commands. Arranged Song follows one order including repeats, meter and ramps, one bar per Hold, then **4 s** release with up to **200 ms** fade. Bars (1–20,000) or Seconds start at the top and wrap as needed. Score fits bars and a release to time using a tempo range. Six hours and 32-bit RIFF sizes bound export. | Bars gives a prefix. No arbitrary bar interval, letter, seam treatment or beat extension. Score can change the groove. A live cue or phrase loop does not select export bounds. |
| **Stems** | Same pass, clock, rate, frame count and final fade as master. `-T1.wav`…`-T8.wav` for enabled tracks, union over ordered scenes. Includes patch, level, pan, AMP, track gating, transitions, Duck and Pump. Taken before shared returns, master filter, performance FX, compressor and limiter. | Per-track files already exist. No solo file selection, groups or wet return. Enabled tracks without notes can yield silent files. Hot stems clamp at integer conversion. Their sum generally differs from the processed master. |
| **Menu + Start** jam REC | Live stereo PCM16/48 kHz in `exports/jam-0001.wav` and up. Includes sounding layers, auditions and monitor, click if set to record. Temporary file, periodic header checkpoints, RIFF with reserved space, RF64 for long takes. | Captures what happened, including mistakes and possible drops. No stem set, exact end, mastering or portable long-file guarantee. Note takes in Keys write tracker data separately. |
| **Menu → Looper** | Input layers on next downbeat, 1/2/4/8/16 **whole bars** or Free rounded to bars. Up to eight layers within pool. Bounce writes level/mute mix before master as stereo PCM16/48 kHz to the sample bank. | Layers are temporary. Bounce and assign to a LOOP track for offline rendering. Neither layer files nor a DJ loop are exported automatically. |
| **SAMPLE → RECORD / EDIT / USE**, FX tape | Input PCM16/48 kHz, mono or stereo, silence trim, threshold/count-in, manual edits to new WAV, slices and fixed-pitch One-shot. Shared `samples/02.wav`…`3F.wav` in hex. 8 MiB each, up to 87 s mono or ~43.69 s stereo. Master resample on next bar for 1–7 bars subject to cap. | Raw hits are downloadable. No export of a triggered synth/edited slice by name. Resampling cannot directly request 8/16 bars. Saving a song keeps references, so keep the user's WAV too. |
| **LOOP** track | Plays an existing region with Trim, Stretch or Repitch, tempo detection, half-bar through 16-bar options and 1–10 ms playback crossfade. | Playback fitting does not write that region. Sample loader accepts PCM16 mono/stereo up to 384 kHz within cap. A 24-bit master cannot go straight back into it. |

Code checked in [CLI](../../src/main.c), [jobs](../../src/ui/jobs.c), [WAV](../../src/engine/wav.c), [scene timing](../../src/engine/arrangement.c), [bus](../../src/engine/bus.c), [master](../../src/engine/master.c), [jam](../../src/engine/jam.c), [callback](../../src/platform/queue.h), [looper](../../src/engine/looper.c), [LOOP](../../src/engine/loop.c), [capture](../../src/engine/capture.c), [sampler](../../src/ui/sampler.c) and [library](../../src/ui/library.c).

**Where files land.** Interactive paths start at the app directory or `TUMBLEFLY_DATA`. On the stock card look under `Apps/Tumblefly/exports/` and `Apps/Tumblefly/samples/`. The [ports launcher](../../packaging/portmaster/Tumblefly.sh) uses its game directory's `data/`. The [alternate launcher](../../packaging/nextui/launch.sh) uses `$USERDATA_PATH/Tumblefly/` or local `data/`. [Transfer](../../src/ui/transfer.c) lists flat WAV leaves in Exports for download only. Samples is separate and writable. A nested export tree would be invisible.

**Desktop evidence.** [Dummy UI run](../../build/m68/ui.log) exercised the actual worker (6 s Score, 288,000 frames), injected capture (25,600 frames), edit (24,640), two-second jam PCM comparison, overdub and bounce (96,000 frames at 120), LOOP assignment and next-bar tape (102,858 frames at 112). [Assertions](../../tests/ui.c) use fakes and pipes. The transfer suite exercised PIN, listing, ranges and downloads locally. No physical input, network handoff or player was tested.

### Render measurements

[Frame counts](../../build/m68/exports.log) · [Meters](../../build/m68/meter.log) · [Header checks](../../build/m68/stats.log). Desktop release renderer, bundled data, complete files including tails unless indicated. Run `build/desktop/tumblefly --render app/songs/tutorial.tfly build/m68/tutorial.wav --stems`, then `ffmpeg -nostats -i build/m68/tutorial.wav -af ebur128=peak=true -f null -`. Read Summary integrated and True peak. These are file measurements, separate from the short patch meter below.

| Render | kHz / bits | Frames per file | LUFS I | dBTP |
|---|---:|---:|---:|---:|
| Startup | 48 / 16 | 102,857 | −15.2 | −2.5 |
| Tutorial 1, master + 8 stems | 48 / 24 | 8,456,739 | −9.0 | −1.4 |
| Same master | 44.1 / 16 | 7,769,629 | −9.1 | −1.9 |
| Same first 8 bars, master + 8 stems | 44.1 / 16 | 661,500 | −9.6 | −1.9 |
| Tutorial 2 | 48 / 24 | 9,396,948 | −11.9 | −1.3 |
| Tutorial 3 | 48 / 24 | 9,867,643 | −10.3 | −1.8 |
| M67b full song | 48 / 24 | 6,116,572 | −16.1 | −2.3 |
| M67b 16-bar starter + 4 stems | 48 / 24 | 658,286 | −19.7 | −4.9 |

For each of the three sets above, all stem headers matched their master in channels, rate, depth and length. Tutorial 1 T1/T3 measured −13.7/−18.3 LUFS I and −5.0/−3.8 dBTP. Its 92 bars take 172.182 s before tail. The 128 → 130 → 128 ramps in E/F make a single 128 tag misleading. The exporter has a 44-byte RIFF PCM header, stereo little-endian integers, no tags or dither. The 48 kHz engine uses a shared 32-tap, 147-phase converter for 44.1. The optional 0.95 sample ceiling and post-conversion clamp cannot guarantee a true peak. **There is no universal −16 starting level.**

## 2 · Proposed USB export

### What the receiving end accepts

Use **stereo linear PCM, WAV format code 1, 16-bit, 44.1 kHz** for the new preset. Both checked standalone manuals accept uncompressed WAV at 16/24 bits and 44.1/48 kHz and list FAT32. See [USB media and audio tables, pp. 9–10][unit1] and [supported media, formats and tags][unit2]. Keep 48 kHz as the native-rate choice and 24-bit available for further production. 16/44.1 saves space, plays back in our sample loader within its size limit and is a conservative common choice. The tables do not establish universal compatibility or any need to downsample every export.

One desktop suite [lists WAV][files] and its [analysis troubleshooting guide][analysis] specifies PCM and rejects files at or above 2 GB. A [second library manual][library] also lists WAV. For USB mode require **each complete file <2,000,000,000 bytes**, ordinary RIFF, no float, RF64, compressed payload or proprietary database. At 176,400 bytes/s a three-minute master is 31,752,044 bytes, or about 286 MB with eight tracks. Preflight the entire set, temporary space and margin. Explain oversize, insufficient space or missing media before starting. Leave standard export available.

### Interaction and file contract

- Keep **Menu → Export** and **Start**. Add a preset row defaulting to Standard. **USB WAV** opens with Full, Original level, no extensions, master only. Preview filename, duration, output count and space. **A** opens a choice, **B** backs out, **Y** explains and the hint bar shows Start. Use the existing picker for lists over six. Put range, parts, gain and naming under export details. Keep Simple and all global shortcuts unchanged.
- Keep a job-local request separate from saved `Song.output`. Populate the same request from proposed CLI options such as `--usb --from-bar 17 --bars 8 --loop --tracks 1,3`. Validate combinations before touching disk. No new song record or version. Standard bypasses all new DSP and naming. Carry the scene base through planning and snapshot exactly as today. Stop, wait for acknowledgment, then work off the callback with bounded buffers. No render-path locks, allocations or I/O.
- Suggest an editable title from an existing variation title, built-in label or `Idea 03`. Reuse the sample name editor. Never write into `Song.title` for this purpose since it carries variation history. Preview **`Pulso 129 Am.wav`**, `Pulso 129 Am D01 8bar.wav`, `Pulso 129 Am T3.wav` and `Pulso Clap 01.wav`. Use the effective BPM and confirmed sounding key. Offer a numeric harmonic wheel later (Am → 8A). Prefer flats for accidentals as Transfer rejects `#`. Omit unknown key, modal ambiguity and percussion-only tags unless confirmed. Flag tempo, tuning, Lift or key changes and offer manual labels or `Var`. Never infer key from the loudest note.
- Short ASCII letters, digits, spaces and hyphens, trim and collapse separators, reserve suffix room, reject empty/reserved names, keep leaves under 64 bytes including extension and fit every path buffer. Check case-insensitive collisions for the **whole set** and add one shared take number. Use exclusive temporary files, close and check every write, publish without replacement, master last. Clean only this job's files on failure. Test partial rename, full disk, stale temporary files and cancellation. Today's reverse renames can leave earlier stems behind.
- Filename first. A general tag claim does not establish WAV BPM/key interoperability. Defer embedded metadata. If cross-reader tests justify it, add optional padded RIFF LIST/INFO INAM for title. Trial ID3 TIT2/TBPM/TKEY in WAV only behind reader tests. Keep canonical 44-byte output by default. No dependence on cue, loop or beat-grid tags.

### One clock for the master and parts

1. **Full** takes one order. **Range** chooses a 1-based start bar and count or an order occurrence with letter and bar offset. Distinguish repeated letters. Derive boundaries from the same tick carry, tempo commands, meter, ramps and Hold rules as the player. Render from zero and discard the prefix to preserve seeded events, sidechain, automation, previous sounds, fades and effect history. Include converter context. Reject out-of-range selections. Variable-time songs keep Full/Range with honest labels. Restrict grid loops and beat extensions initially to stable 4/4 with fixed effective tempo and finite lengths.
2. **Grid** uses 64-bit absolute musical time. For 129 in 4/4, boundary `B(k) = round(k × 240 × output_rate / 129)`. Use consecutive boundary differences inside a continuous file. Rebase a standalone N-bar loop at zero for exactly `B(N)` frames, with the same fractional source phase on every stem. The first output frame is the downbeat, with converter and limiter delays compensated. Never multiply a rounded bar length. Test against the engine's first sample at or after a tick, allowing the single-frame quantization distinction. Current arranged timing rounds up at 48 kHz before converting. Avoid that double rounding in USB mode.

   I tested the [same grid, with and without a scene](../../build/m68/grid.c) at 129 BPM. The [planner and two CLI renders](../../build/m68/grid.log) gave **328,187** frames for four arranged bars at 44.1 kHz and **328,186** for plain Bars. The first 328,186 master frames matched byte for byte. At 16 bars the planner gave 1,312,745 vs 1,312,744. Require the shorter, nearest-duration result in both USB paths and preserve each existing count in Standard.
3. **Intro / Outro** independently Off, 4, 8, 16 or 32 bars. Select a clean one-, two- or four-bar source and confirm a drum mask. Repeat its prepared beat on the common timeline. Offer audition and reject silent selections. Use isolated post-track drum taps, suppress shared tails, keep all other parts silent there. Give the body its normal start state and preserve its full bar count. Smooth outgoing audio just inside the boundary, never delay or fade away the incoming kick. Print all extensions before the optional club pass. No four-second tail in grid files. Offer natural tail only on unrestricted Full. Show added bars to avoid doubling an authored intro.
4. **Parts** defaults to existing per-track taps with optional subset. Run every track so a deselected kick still drives Pump. Later allow disjoint Drums, Bass, Hook, Vocal groups, show unassigned tracks and sum in float before quantization. Use one shared attenuation if any part would clip and report it. Preserve relative gains, leading silence, extension padding and final frame count. Separate WAVs for editing, with master for playback. Test clean unity reconstruction below the 0.75 knee to rounding tolerance and document why wet mastering differs.
5. **Loop** offers 1, 2, 4, 8, 16 bars. [Measured prefix exports](../../build/m68/cut.log) already give **82,047 / 164,093 / 328,186 / 656,372 / 1,312,744** frames at 44.1. Sixteen copies of the rounded first bar overshoot by eight frames. At the eight-bar join the largest channel jump was **1,086 PCM16 counts**. Correct duration alone cannot assure a clean seam. Render the selected pattern over repeated passes with surrounding samples for the filter. Take a stable interior cycle, check both channels and adjacent slopes against a continuous reference. For sustained tails blend the last 2–5 ms toward the pre-roll immediately preceding the retained head, using complementary gains and the same windows on parts. Keep frame zero intact. Avoid a doubled kick or shortened period. Provide raw cut, repeated audition and a warning for nonperiodic material, chance or changing tails. Test 64 wraps and compare drift to the quantized file length. A single integer-frame loop cannot represent fractional samples forever.
6. **Hit** starts at a chosen tracker attack or edited sample boundary. For a synth, isolate the chosen lane, patch, note, Level and gate, render its release without retriggering the next note. For samples respect the marked frames. Default dry, trim excess silence, protect the attack, short fade at the end, warn on capped release. No bar padding, Club or automatic BPM for hits. A raw user take can already travel via Samples.

### Club is an opt-in full-master setting

Aim for **−11 LUFS I** and allow a quieter result. Design for **−1.5 dBTP**, verify the delivered PCM stays **≤−1.0 dBTP**. These are proposed listening targets. [BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I%21%21PDF-E.pdf) provides the measurement method. The standard does not prescribe this mix level.

Measure the finished timeline after rate conversion in float. Use gated integrated loudness and at least 4× interpolated peak detection. Re-render deterministically with gain capped at +6 dB, no positive gain above target, linked stereo lookahead around 5 ms and release around 100 ms. Limit on the oversampled signal, compensate latency and flush to exact length. Back off drive if reduction exceeds ~4 dB or sustained pumping spoils the kick. Dither once at final 16-bit quantization, re-meter the actual file and attenuate/retry or fail closed on overshoot. Report achieved LUFS, peak and reduction. Skip silence and very short material. Keep Original, live playback, REC, samples, loops and stems untouched.

[External trial](../../build/m68/club.sh) · [Results](../../build/m68/club.log). A +5.1 dB trial at 4× with linked limiting took the quieter-clap study from −16.1/−3.0 to **−11.4/−1.5** and M67b from −16.1/−2.3 to **−11.5/−1.5** (LUFS I/dBTP). The study's loudness range fell from 6.7 to 6.1 LU. The external conversion produced **656,373** frames, one too many for eight bars. Use this for listening only. No runtime dependency. Compare matched-loudness playback for transient damage before approval.

## 3 · A small sound set, tested first

[Probe writer](../../build/m68/probe.c) · [Single notes](../../build/m68/notes.log) · [First mixes](../../build/m68/stats.log) · [Break edit](../../build/m68/refine.sh) · [Final balance](../../build/m68/last.sh) · [Final measurements](../../build/m68/last.log)

Use the existing [factory meter](../../tools/levels.c) as in [M67a](../reports/TF-M67a-REPORT.md). Level 100, volume 80, no sends, 0.8 s hold in 2 s, C2 for bass and C4 otherwise. Full and HP150 are maximum 400 ms momentary LUFS, with a 150 Hz high-pass as a small-speaker proxy. Peak here is sample dBFS. Last columns are the median net desktop cost in µs per voice per 256-frame block at 8 and 32 simultaneous voices. IDs identify existing presets unambiguously.

| Use · ID | Full | HP150 | Peak | 8 | 32 |
|---|---:|---:|---:|---:|---:|
| **Clay kick · 39** | −15.99 | −22.01 | −8.34 | 4.54 | 4.41 |
| Natural Kick · 158 | −16.10 | −22.12 | −6.61 | 4.47 | 4.51 |
| Twin kick · 127 | −16.24 | −21.21 | −2.60 | 4.89 | 4.91 |
| Deep bass · 1 | −15.31 | −23.26 | −10.00 | 0.33 | 0.31 |
| **Rubber bass · 2** | −15.98 | −20.62 | −5.87 | 0.45 | 0.43 |
| Port bass · 73 | −15.98 | −21.76 | −7.81 | 4.89 | 4.87 |
| Dub step · 74 | −15.79 | −23.14 | −6.41 | 3.57 | 3.55 |
| **Ember tom · 43** | −19.02 | −22.04 | −7.55 | 4.72 | 4.69 |
| Floor 16 · 135 | −19.29 | −23.21 | −7.33 | 5.36 | 5.34 |
| **Hand clap · 44** | −18.97 | −19.01 | −2.92 | 3.94 | 3.92 |
| **Short stab · 68** | −17.96 | −18.83 | −9.04 | 5.04 | 5.07 |
| **Gliss · 83** | −18.04 | −19.16 | −16.00 | 4.87 | 4.87 |
| Beacon · 48 | −20.05 | −20.78 | −12.02 | 0.33 | 0.32 |
| **Old radio · 92** | −19.95 | −20.01 | −12.89 | 1.42 | 1.42 |

- **Punch and space.** C4 on 39 bends down toward 55 Hz. Its measured strongest bin was 55.7 Hz, with 20–60 Hz share −2.13 dB versus −6.47 for 127. Start here and audition the harder attack of 127 at matched level. Avoid stacking two long kicks. For more edge try a song-local Click adjustment and re-meter before adding a preset.
- **Bass.** In the first drop comparison 73 put the bass stem's largest bin near 26 Hz. Switching to 2 gave a 55.7 Hz maximum and more 60–150 Hz energy in the mix (−5.79 vs −8.55 dB share). It also won the HP150 comparison. **FX → Pump**, Note T1 → T3 only, depth 70%, linear eighth release (~233 ms). [On](../../build/m68/cut-T3.wav) vs [off](../../build/m68/dry-T3.wav) reduced 30 ms RMS by 3.1 dB at 120 ms and 9.0 dB at 470 ms, back to equality at 250 ms. Use actual rests for the break. Muted Note triggers still pump.
- **Drums and build.** Pitch one tom around the backbeat, leave hats out. The clap has little peak headroom at full level. Trial volume 60 with softer Level 40 ratchets. Use Gliss low–high–low for the siren and a long filtered noise swell for the rise. The recorded low-pass move opens to neutral before the kick. The [no-sweep control](../../build/m68/flat.wav) peaked at −9.35 dBFS in bar four vs −11.27 with the sweep in the [quieter-clap version](../../build/m68/cut.wav). Check how clearly the rise reads on speakers. The noise and siren are separate editable parts.
- **Shout.** Leave T8 enabled with empty phrases and no assigned recording or hard-coded user slot. Silence is intentional. A user may add their own one-shot after saving a copy. Exclude this track from a parts request until used. No supplied performance, imitation or extra acoustic kit.

### Why the last two hits matter

[Band analysis](../../build/m68/check.py) sums squared stereo spectra, 16,384-frame Hann windows, 50% overlap, zero-padded section edges, 48 kHz. Entries are 10 log₁₀ of band power over total power in that section. The owner's windows and normalization are unknown, so compare the direction of the change. These are relative shares, not absolute SPL or listener ratings.

| Final trial | 20–60 Hz | 60–150 Hz | 150 Hz–5 kHz | 5–11 kHz |
|---|---:|---:|---:|---:|
| Groove, bars 1–2 | −2.44 | −5.54 | −8.63 | −19.41 |
| Break, bars 3–4 | −31.49 | −34.41 | −0.13 | −15.96 |
| Drop, bars 5–8 | −3.02 | −5.86 | −6.41 | −19.57 |

The [first version](../../build/m68/study.wav) still measured −16.61 dB sub in the full break despite a clean centre. [Changing bass alone](../../build/m68/fm.wav) reached −29.73 sub but left −19.81 in 60–150. Resting T3 step 0E and T4 step 0F immediately before the cut and rebalancing claps brought both bands below −30. The final master and eight stems reproduced byte for byte across two desktop exports, 714,419 frames each. The eighth stem is silent. Test these windows again on the arranged score, including the first beat of the break, low-end mono compatibility and return transient.

## 4 · Five minutes from a blank hook

Add **GUARACHA START** as a load-only song following the [M67b starter pattern](../reports/TF-M67b-REPORT.md). Straight 4/4, 129 BPM, A minor, equal temperament, A440, one SEQUENCE row, four links per track, independent editable phrases even for rests. Use the groove below on T1–T4, T5 ready for a hook and T6–T8 empty. Preload slots 00–06 in track order with IDs 39, 44, 2, 43, 68, 83 and 92. Keep the T8 patch independent, without binding a sample bank number. No arrangement, random hits, pack, active mic, master boost or auto-save over a user slot. Keep T1 and T3 consistent with Tutorial 1.

| Time goal | Action and result |
|---|---|
| 0:00–0:30 | Save open work. **Menu → Load Song**, choose the starter, **A** twice, **Start**. Hear four kicks immediately. Save a copy to a free slot 01–16. |
| 0:30–1:30 | Select T5 on PLAY. **Menu → Keys**, **Select** while playing to take a short answer, or enter the three-note cell below. Leave a gap. |
| 1:30–2:30 | On T3 change only the fourth bar's last note. Toggle **SONG → Pump** twice to hear the attack space. |
| 2:30–3:30 | Add a T2 roll or a personal shout. Keep the straight first bar clean for mixing. |
| 3:30–5:00 | Save. **Menu → Export → USB WAV → Loop**, bars 1–4. Check title, 129, Am and preview the join. **Start**. |

This is a usability target. Time it from open menu to completed file on hardware. Add **Use selection** inside export details to prefill the selected arrangement occurrence or current chain span with a visible start and length. Keep it explicit and reversible. No new pad binding.

## 5 · Proposed tutorial chapter · Pulso

Add `app/songs/tutorial4.tfly`, `app/songs/guaracha-start.tfly` and a chapter in [TUTORIAL.md](../TUTORIAL.md). Leave [Tutorial 1](../../app/songs/tutorial.tfly) and its chapter intact. Borrow its progression from phrase to chain to row to letter, T1 pulse, T3 pump comparison, E build, F space, G return and L mixing lesson. Use a fresh melody, different percussion, fixed tempo and written breaks. The [probe](../../build/m68/pulse.tfly) is an eight-bar exercise. The proposed finished song has 48 bars.

1. **Find the pulse.** Load the starter and save to a free slot. In SEQUENCE row 00 choose T1, **Select + Right** through CHAIN into PHRASE, **A + Start** to audition. Hex steps 00, 04, 08, 0C play C4, Level 100, GAT 18. Count four. Stop before replaying the song. Use **A + D-pad** to edit. T1–T7 volumes in the study are 64, 60, 59, 45, 47, 43, 42.
2. **Leave the top open.** T2 clap C4 at 04 and 0C, Levels 85 and 93. T4 tom on 03, 07, 0A, 0F plays F4, C4, G4, C4, Levels 70, 85, 72, 92, GAT 6. Remove the last tom before the break. Compare one bar with only T1 and T2.
3. **Roll around the kick.** T3 steps 01, 03, 06, 09, 0B, 0E play A1, E2, A1, A1, C2, A1. GAT 8, 4, 8, 8, 4, 8. Level 97 except 74 on the two short answers. Compare Pump off/on and restore it. End the pre-break phrase on 0B. Give that bar its own phrase so the drop survives editing.
4. **Write the call.** T5 E5, C5, A4 at 02, 05, 08 with gates 7, 5, 10. Answer with D5 at 0D on even bars. T6 A4 → A5 → A4 at 00, 04, 08 with long overlapping gate settings on the same lane for the sliding warning call. Leave alternate bars open.
5. **Make space.** In the break remove kick, bass and tom notes. Keep T5, thin the answer and bring the T6 call forward. Optional T8 on a personal copy only. In **SAMPLE → RECORD** choose input, set mono and gain, leave Monitor off, choose On Sound, **X** to arm/stop. Audition in LIBRARY, trim in EDIT and apply to a fresh WAV. **USE → One-shot → T8**, **A**, trigger once in the gap. Save and keep that sample. Check the target scene's slot and levels after reload. Skip this entire step without an input.
6. **Build, then release.** On the last break bar start T7 at C4, GAT 84. In T2 **PHRASE → Select + A** set 08/0A to ×2 and 0C/0E to ×4 with Ramp Up. Keep 0F empty. These are written hits so export needs no held Fill. Open the low-pass sweep from −68 toward centre every two steps and reset at 0F. Use a saved `move` lane in the example. On a spare copy try the replacement FX pass (**Select + Down** on FX, **X** with horizontal stick). Keep a button-only path through the supplied moves and note edits. A replacement pass overwrites earlier moves.
7. **Arrange the return.** Extend the starter with independent chains. One link per bar, eight links per row, distinct phrase IDs for altered endings. **X** on ARRANGE captures each letter. Set Start row, bars, Sounds on, Cut, zero ramp and End Stop. In the finished example enable captions, **L** from PLAY to VIEW and **A** on an ARRANGE block during playback to cue it next bar.

| Letter · row | Body bars | What to hear or change |
|---|---|---|
| A · 00 | 1–8 | T1/T2 first, then tom and bass. Keep the first two bars clean as the beat source. |
| B · 01 | 9–16 | Full groove. Bring in the three-note hook and change the last answer. |
| C · 02, 03 | 17–32 | Eight bars of buildup, then eight with the low end gone. Let the mids answer. Final bar has the roll, noise and sweep. |
| D · 04 | 33–40 | Bring back T1 on 00, T3 on 01. Hook answers a bar later. Export this eight-bar drop too. |
| E · 05 | 41–48 | Vary the bass answer, leave space after the last hook and clear the noise before the mix-out. |

Place the shared move lane at **local bar 16** of C (steps 240–255), since it restarts on scene entry. Only C reaches it. Verify by direct cue and in order. Give each teaching change a short two-line caption. For example, “Count four kicks” / “Follow T3 between them”, then “Low end out” / “T5 answers alone”. Reserve CHAIN 24 for D's bass with eight links to PHRASE 040–047. In SEQUENCE row 04, T3 press **Select + Right**, choose link eight, **Select + Right** again to 047. Change step 0B from C2 to E2. Earlier answers should stay intact.

8. **Print the mix.** In the proposed USB preset choose Full, 16/44.1, Original, eight bars each side, source A bars 1–2, T1/T2 only. Confirm `Pulso 129 Am.wav`. Expect **64 bars, 119.070 s, 5,250,977 frames**. D starts at file bar 41 (74.419 s). Optionally print Club separately, then Loop D without extensions (656,372 frames) and aligned tracks for editing. Check the first kick, break, drop and last bar before transfer.
9. **Take it to USB.** On a trusted network open **Menu → Transfer**, press **A**, scan the QR or enter the displayed address and six-digit PIN. Download completed WAVs from Exports to the computer. Check sizes and stop Transfer with **A**. It uses plain HTTP. Import into the usual library if needed, analyze at 129, check beat one, key, last downbeat and a repeated loop. Use its library export for managed cues or copy ordinary files for folder browsing. On an already compatible stick, preferably single-partition FAT32, put the master in `Music/Pulso/`, the loop in `Loops/129/`, hits in `Hits/` and optional parts in `Stems/Pulso/`. Leave existing library folders alone. Safely eject, load from the stick and rehearse the bass handoff. A WAV alone cannot promise prepared grids or cues.

## 6 · Cost, compatibility and delivery

### What was measured

[Probe driver](../../build/m68/cost.c) reuses [the voice timing harness](../../tests/voice_budget.h). At 48 kHz on desktop CPU 6, each of three 750-block runs subtracts playing-empty time and divides by occupied voices. Repeated sixteenths with ×2 at the harness tempo stress restarts. All [90 voice trials](../../build/m68/cost.log) reached expected occupancy with zero steals, late blocks or drops. Cached starts make some figures very low. For the actual 129 BPM [final grid](../../build/m68/last.log), three 3,000-block runs with synthetic REC and VIEW gave median mean **19.40 µs**, median p95 **27.18 µs**, largest **72.18 µs**, peak six occupied lanes at block ends and zero steals, late blocks or drops. No disk writer in that timing loop.

**Handheld projection only.** Following [M67's method](TF-M67-PLAN.md), divide the [measured bowed reference](../reports/TF-M56c-REPORT.md) restart costs of 56.188/56.457 µs by this run's 3.771/3.740 at 8/32 voices. The rough factors are 14.9/15.1. At eight voices budget about 68 µs for kick, 59 clap, 7 cached bass, 70 tom, 75 stab, 73 glide and 21 noise per occupied lane. Cache misses, different instruction mixes and thermal load limit this comparison. For a conservative planning check allow 80 µs per lane plus the earlier 450 µs fixed reserve. Six lanes suggest 0.93 ms, eight 1.09 ms. Neither estimate is an observed callback maximum.

[Baseline](../../build/m68/before.log) and [repeat](../../build/m68/after.log) used the **same unchanged binary** built from [tests/budget.c](../../tests/budget.c) on CPU 6 with release flags, 256 frames, other jobs running. They show host variation. There is no implemented candidate to compare.

| Desktop workload | Before | Repeat |
|---|---:|---:|
| Four-tool fixture | 112.57× | 101.39× |
| Benchmark demo fixture | 133.20× | 112.99× |
| Eight heavy tracks + REC + monitor | 44.51× | 38.43× |
| Full FX + Motion + 32 granular voices + REC + monitor | 17.99× | 22.85× |
| Heavy REC + monitor, VIEW on, mean of two trials / worst µs | 116.53 / 456 | 137.46 / 296 |
| Tutorial 3 fade stress, VIEW on, mean / p95 / max µs | 52.93 / 79.57 / 434.31 | 61.59 / 93.15 / 312.11 |

Both heavy monitor checks had zero late callbacks and drops. Repeat paired, alternating runs under comparable load for implementation. Following [M12](../reports/TF-M12-REPORT.md), separate render throughput from live callback telemetry, writer drops and UI cost. The orchestrator can unpack the [AArch64 probe](../../build/m68/bench.tar.gz) and run `./build/m68/cost-arm` for the reference and first study, then `./build/m68/cost-arm build/m68/pulse.tfly` for the final grid. Record cold entry, p95, maximum and steals. For eight heavy tracks plus REC preserve ~33% of one core (~1.76 ms mean), max ≤2.55 ms, zero overruns at 5.333 ms, zero drops and UI ~7–16%. Measure export seconds, peak memory, free space, responsiveness and temperature separately with playback stopped.

### Reviewable increments

| Gate | Deliverable and reuse | Acceptance before moving on |
|---|---|---|
| **68a · Portable WAV** | Export preset, title/key confirmation, safe names, size checks, transfer and CLI parity. Extend jobs and WAV planning, enlarge the current 64-byte job path or bound the full relative path. Reuse name editor, picker and transfer roots. | Check header bytes and boundaries, missing assets, collisions, failed writes, interrupted jobs, transfer round-trip and browser filenames. Open the same PCM on two libraries and USB playback hardware. |
| **68b · Musical cuts and parts** | Range and letter selection, exact loops, hits, per-track selection and beat extensions. Add four groups only if wanted. Use current timeline, converter and stem tap. | Compare unprocessed slices to continuous renders, include ramps, Holds, ambiguous letters, silence, tails, hard joins, fades, Pump, missing routes, seeds and all lengths/rates. Verify stem onset indices, silence pads, no clipping, exact last frame and blind seam auditions. |
| **68c · Optional Club** | Offline measurement, bounded gain, limiter, dither, verification and progress. Implement in compact C11 under the project license. | Test known loudness/peak vectors, intersample peaks, silence, quiet and already-hot masters, transient and sub-heavy mixes. Independent file meter within 0.2 LU/0.2 dB of expected, ceiling always respected. Byte-compare unchanged Original and stems. Listen level-matched. |
| **68d · Starter and chapter** | Two load-only songs, original generator, caption schedule and tutorial. Reuse M67b's starter packaging, generation, reload comparisons and scene ledger, M67a/c meter and bench methods. No dependency on their instruments. | Check 129 throughout, notes, ratchet counts, all cuts and cues, no missing samples, empty T8, break/drop bands, complete export and a timed five-minute sketch. Owner rehearses transfer, grid and bass swap. |

For each increment preserve every bundled song (26 here), both fixtures, legacy BRICKSYNTH migrations including nonempty examples, startup and optional pack present/absent behavior. Compare canonical saves, 24-bit masters and stems, split-block float hashes and existing goldens against the base. Keep the existing song version and neutral defaults. Extend `tests/test.c`, arrangement, master, record, looper, transfer and UI tests plus a dedicated generator/render test. Regenerate tutorials and compare byte for byte. Test sample slot exhaustion and song reload with the user's take present and absent. Keep setup, launcher, device mappings, realtime and capture ownership boundaries and `proto/` intact.

Use the M67b file list pattern in `src/ui/ui.h`, `editor.c`, `draw.c`, `view_draw.h`, Makefile, release copy lists, package manifests, README and navigation tests. Preserve old IDs and startup. Update counts, hints, help, manual, credits and tutorial navigation. Require gamepad labels, picker overlays for long lists and PNGs for every new screen in normal, small and square layouts. Run `make test`, `make sanitize`, `make ui-test`, level and README checks, both release builds and paired budgets. Require zero warnings, unchanged goldens, AArch64 glibc ≤2.31 and no extra shared libraries. Record implementation evidence and open hardware checks in each future report.

### This planning pass

Only this plan is proposed for tracking. All measurement tools, logs and listening material are disposable build outputs. There are no new screens or application changes.

- [Desktop](../../build/m68/desktop.log) and [AArch64](../../build/m68/cross.log) builds passed with zero warnings using `./build.sh desktop` and `./build.sh`. [ELF inspection](../../build/m68/elf.log) found glibc 2.29 maximum, the same SDL2, libm and libc dependencies, and only libm and libc for the cross-built probe.
- [Release tests](../../build/m68/test-final.log) and [dummy UI](../../build/m68/ui.log) passed, including the README check, 231 built-ins, kit checks, injected inputs, fake MIDI, transfer on loopback, jam checkpoint and sparse RF64. UI checked 5,553 label layers with zero collisions or overflows. PCM goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`. Optional pack absent.
- [ASan and UBSan](../../build/m68/sanitize-final.log) passed with a separate build-local copy. Both suites reused engine objects compiled with their respective flags. My first cache setup omitted the tutorial attack hook and tripped its coverage assertion. I corrected the build-local wrapper to select the instrumented engine object for `-DTUTORIAL_TEST` and reran `make test` and `make sanitize` successfully. No test or application source changed.
- Listening, physical handheld cost, mic capture, actual wireless transfer, library imports and standalone USB playback remain unverified. File support is documented, and the suggested control flow, names, club settings and full chapter still need owner review.

### Owner decisions

1. Is a full mix plus an eight-bar drop and selectable per-track WAVs enough for first release, or are four named groups needed immediately?
2. For the tutorial, keep **8 + 8** beat bars or use **16 + 16**? The general preset starts with both off.
3. Which feels better at matched level, the [deep kick](../../build/m68/hit39.wav) or [shorter attack](../../build/m68/hit127.wav)? Does the [drop](../../build/m68/pulse.wav) need more attack or a stronger warning call?
4. Does the [louder trial](../../build/m68/cut-5.1.wav) keep enough movement compared with [Original](../../build/m68/cut-0.wav)? Start at low playback gain. Keep Club opt-in and defer wheel labels unless useful.

<a id="sources"></a>Sources are public vendor manuals and support pages, kept out of the repository by name; the orchestrator holds the exact links.

[unit1]: #sources "Standalone two-deck unit, owner manual, USB media and audio format tables, pp. 9-10"
[unit2]: #sources "Standalone two-deck unit, online manual, supported media, formats and tags"
[files]: #sources "Desktop DJ suite, supported file types article"
[analysis]: #sources "Desktop DJ suite, preparing and analyzing files article"
[library]: #sources "Open-source DJ application manual, library chapter"
