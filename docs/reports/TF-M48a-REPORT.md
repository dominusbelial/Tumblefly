<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M48a · Preset levels and per-sound TRIM

2026-12-16 · `tf-m48a` · baseline `662ac3a`

**147 of 147 fresh presets pass** at track volume 80. The largest miss is
1.04 LU on Shut hat. All 21 kicks and basses clear the small-speaker
floor, with Byte bass lowest at −23.48 LUFS. All seven kit renders pass.
The before/after comparison matched **25 masters and 69 stems** byte for
byte. All existing audio and UI goldens passed unchanged.

**Hold the weather sounds.** Rainfall and Strong wind both reach −20 LUFS
over the recording. The wind is still very quiet on a short tap. The
original 880 setting was release in milliseconds. The low-pass was already
at 16,000 Hz. The recordings have substantial changes in level over time.
For example, the first half-second of wind measures about −61 dBFS RMS
and the fifth half-second about −17. The pack builder caps peaks and only
uses the RMS target as an upper bound on sustained sounds. I kept the
original WAVs and the swell. Advancing the attack into the recording
would require a different sample start or asset.

## Controls and compatibility

Open **SOUND → All Settings → TRIM**, directly below **GAIN %**. Left/right
adjusts 1 dB, A + up/down adjusts 10 dB, Select + B resets to 0 and Y
opens help. The range is −12 to +24 dB. Start small for quiet recordings.
The largest boost multiplies amplitude by about 15.85. Stems can exceed
unity before master processing. Track volume mixes all instruments on the
track. Input Gain and Auto Level retain their recording functions.

The gain coefficient uses the existing modulated, clamped gain multiplied
by `10^(dB/20)` before pan, dry mix and sends. Zero bypasses the multiply
and power function. This runs at coefficient updates, outside the sample
loop, with no new allocation, locks or per-frame processing. All 20
engines share the path. Notes take the setting at attack. Running LOOP
refreshes its copy and ramps at the next control boundary.

No version bump. Song and scene instruments keep the original 58-field
`inst` and fixed-width `#tf-sound` records. A nonzero value writes
`#tf-trim scene instrument dB` after the instrument and its sound extension.
Scene −1 denotes the base song. The reader checks scope, presence of the
instrument, duplicates, field count and range. Omission defaults to zero.
Earlier builds ignore this comment and lose the setting on resave.
Loading a pack reference restores its slots while leaving saved levels
alone. Factory names continue to match across gain and trim edits.
Older versions of patches with other changed controls may show the engine
name instead. Their saved parameters still play.

My Sounds retains the 77 original fields in TFSOUND 1 and 2 and adds a
`trim dB` line before `slices` only when needed. It also works for
auto-sampled instrument folders. Older builds skip a standalone .tfs
containing this extra line. A song embeds the complete instrument and
does not depend on importing its .tfs.

| Screen | NORMAL | SMALL |
| --- | --- | --- |
| Level edit | [1024×768](../../build/sound-trim.png) | [640×480](../../build/small-sound-trim.png) |
| Parameter help | [1024×768](../../build/sound-trim-help.png) | [640×480](../../build/small-sound-trim-help.png) |

## How the levels were chosen

Run `make levels`, then `build/levels --check --require-pack --kits`.
The meter starts from Claude’s 48 kHz K weighting. It sums stereo energy
in 400 ms windows every 50 ms, with the −0.691 offset. Peak is the largest
absolute master sample over the full render, including release. HP150
uses a first-order 150 Hz high-pass before the same K weighting. It
approximates low-end loss. The Brick response, enclosure resonances and
listening level remain unmeasured.

One note at level 100, volume 80, sends off. Bass uses C2. Everything
else uses C4, including the 808 kit, matching the kit auditions and
the Sounds pattern. Standard notes hold 0.8 s in a two-second render.
Pads hold three seconds and only windows wholly in seconds 1.5–3 count.
Pack textures hold seven seconds so the meter hears the gust and rain
swell. The two builds use the same WAVs, notes and windows. The original
short test is included separately below.

| Sound | Target LUFS | Reason |
| --- | ---: | --- |
| Bass and kicks | −16 | Keep a strong foundation. Require at least −24 LUFS after HP150 so the filtered signal stays within 8 LU of the nominal target. |
| Leads, keys, plucks, mallets, strings, brass, choir | −18 | Give pitched sounds comparable presence. Melodic bells play the mallet role. |
| Snares, claps, toms | −19 | Keep the backbeat close behind the kick. |
| Pads, textures and FX | −20 | Leave space for foreground notes over sustained layers. |
| Rims, kit bells, crash and open hats | −22 | Let bright accents cut through without dominating. |
| Closed hats | −24 | Repeated subdivisions leave room for the backbeat. |
| Whole kit pattern | −15 | A modest increase over an isolated kick allows for overlapping hits. |

All targets allow ±1.5 LU. The HP150 floor is absolute. Before the
pass, 45 presets met their full-band target and 17 kicks or basses
missed the HP150 floor. The full-band extremes narrowed from
−36.96…−14.11 to −25.04…−15.31 LUFS. I used GAIN first. Where more
level was needed, I used whole dB of TRIM and adjusted GAIN for the
fractional part. 85 presets use positive trim.

### Changes beyond level

I compared the original 77 parameter values of every generated patch
against the new bank. These are all changes beyond gain and trim.

| Preset | Edit | Listening intent |
| --- | --- | --- |
| Stick rim | Length 32 → 48 | Spread the attack energy over a slightly longer ring. |
| 808 bloom | Sub 100 → 65, Drive 39 → 67 | Carry some of the drop in upper partials. |
| Dub step | Sub 80 → 55, Drive 19 → 39 | Retain the low note while making its pitch easier to follow. |
| Log tap | Damping 68 → 28 | Let the short membrane ring enough to avoid boosting the peak alone. |
| 808 kick | Click 13 → 40 | Add an attack cue while keeping sweep and body. |
| Room kick | Damping 49 → 29 | Give the drum more tail and lower the peak needed for the target. |
| Dust tom | Damping 69 → 49 | Keep the fill audible without excessive attack peaks. |
| Zap rim | Decay 73 → 133 ms | Lengthen the pulse behind the initial hit. |
| Rainfall | LP 16 kHz → HP 60 Hz | Keep the high-frequency detail and reduce rumble. |
| Strong wind | LP 16 kHz → HP 150 Hz | Reduce low gust energy to bring out the hiss. |

### Kit pattern

The tool solos T3 of `app/songs/sounds.tfly`, the eight-bar, 106 BPM
regression song. It replaces the instruments in memory, sets volume
80 and zeros sends. The original velocities, overlaps and pitched tom
fills remain. Both Drums combinations use Open hat, Stick rim and Ember
tom. The five-part kits use their hat for both hat lanes and their accent
for the rim lane. Each row links to the local test WAV. The spread
between pattern maxima fell from 6.97 to 1.48 LU.

| Kit | Peak before → after, dBFS | LUFS before → after | HP150 before → after |
| --- | ---: | ---: | ---: |
| [Drums · Kick](../../build/kit-0.wav) | -8.28 → -1.94 | -17.26 → -13.97 | -20.28 → -17.17 |
| [Drums · Clay kick](../../build/kit-1.wav) | -6.94 → -3.44 | -15.47 → -14.71 | -19.36 → -17.93 |
| [Kit 808](../../build/kit-2.wav) | -4.82 → -3.66 | -14.12 → -14.92 | -18.33 → -18.05 |
| [Kit Room](../../build/kit-3.wav) | -8.79 → -3.00 | -19.01 → -14.38 | -19.49 → -17.16 |
| [Kit Lo-fi](../../build/kit-4.wav) | -12.06 → -5.00 | -21.09 → -15.45 | -23.94 → -17.58 |
| [Kit Glitch](../../build/kit-5.wav) | -8.12 → -4.39 | -18.43 → -14.54 | -21.08 → -16.60 |
| [Kit Live](../../build/kit-6.wav) | -9.78 → -1.06 | -19.78 → -14.67 | -20.57 → -18.34 |

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test-final.log) | Passed with the 75 pack WAVs. All 123 built-in four-note auditions stayed under 0.75, highest 0.7234. |
| [make sanitize](../../build/sanitize.log) | Passed with ASan and UBSan, including levels and kit renders. |
| [make ui-test](../../build/ui-final.log) | Passed using dummy SDL. 4,367 label layers, zero collisions or overflows. Four new RGB hashes. All 141 previous hashes retained. |
| [make levels](../../build/levels-build.log) | Standalone build and `--check --require-pack --kits` passed. The old bank failed the meter. A separate absent-pack run passed for 123 built-ins. Required and incomplete banks failed as expected. |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 1,080,632 bytes, zero warnings. |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 1,143,376 bytes, zero warnings. |
| [ELF inspection](../../build/elf.log) | Both top out at GLIBC_2.29 and directly require only SDL2, libm and libc. |
| Pack generator and diff | Regenerated the index with `python3 tools/soundpack.py --update`. Offline metadata, field rejection and `git diff --check` passed. |

The native suites reused separate engine objects built with each target’s
flags. The final optimized run used a separate scratch build under this
worktree. The pack came from the existing CC0 ZIP, SHA-256
`990cb532ddb7ca787ca41e9b15ba1a89b26f45719b9223bee6c5da8534093a4c`.
No download or source audio rebuild was needed. Normal tests stay offline.
A missing optional bank omits 24 pack presets and Kit Live, with a
diagnostic. `make soundpack` requires the full level check.

- A [negative test](../../build/guard.log) restored only 808 bloom’s
  original Sub and Drive in a scratch build. It passed the full-band
  target at −15.25 LUFS and correctly failed HP150 at −24.60 LUFS.
- Dry stems matched the expected −12, 0, +12 and +24 dB ratios within
  0.000002 absolute amplitude across all 20 engines and LOOP. A live LOOP
  edit returned to unity. Tests cover old defaults, trim-only patches,
  positive and negative scene values, saved sounds, pack sounds, maps,
  bounds and UI edits. A separate reader check rejected eight malformed,
  duplicate or out-of-scope tags.
- A one-second full-scale square WAV with +24 dB TRIM, Gain and Volume
  100, both sends and returns 100, feedback 95 and maximum decay drove a
  7.132 dry stem. The 20 ms delay and Room peaked at 0.9963 with soft
  clipping. Ping-pong and Hall peaked at 0.9967. Both limited at 0.9500.
  All samples stayed finite. The last second of a 12-second render
  peaked at 0.0000002 and 0.0000292 respectively.
- [Baseline](../../build/base.sha) and [updated](../../build/desktop.sha)
  desktop `--whole --stems` renders cover all seven shipped songs, both
  fixtures and generated BRICKSYNTH 1–8. [Eight more](../../build/base-extra.sha)
  [comparisons](../../build/desktop-extra.sha) cover rolls, old-pads,
  mixed-pads, pass, sticks, arpeg, pump and clip. All 94 WAVs matched
  including headers. Demo master SHA-256 remains
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  Native hashes remain `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`.
- The original desktop binary read [new v7 and v8 songs](../../build/more.log)
  containing trimmed pack patches and scenes, with slices also in v8.
  Its master and stem bytes matched the new reader with trim comments
  stripped. With the comments present, the new reader produced different
  audio as expected.

### Desktop budget

Intel Core Ultra 9 285HX, CPUs 2 and 4, GCC 15.2.0, `-O3 -fno-math-errno
-ffp-contract=off`. Three runs each of [tests/budget.c](../../tests/budget.c).
Throughput shows the median and range in multiples of real time, 20 seconds
at 48 kHz in 256-frame blocks. Some trials overlapped other tests.

| Workload | [Before](../../build/before.log) · [2](../../build/base-2.log) · [3](../../build/base-3.log) | [After](../../build/after.log) · [2](../../build/final-2.log) · [3](../../build/final-3.log) |
| --- | ---: | ---: |
| Owner as saved | 117.78× (114.23–119.28) | 116.08× (115.06–117.21) |
| Prism Drift | 131.98× (131.84–136.05) | 131.47× (126.54–131.56) |
| Eight heavy tracks + REC + monitor | 44.95× (44.19–45.32) | 44.18× (43.75–45.00) |
| Same plus eight live layers | 44.06× (43.39–44.82) | 43.08× (42.92–44.13) |
| Full FX + Motion + 32 Granular voices + REC | 26.22× (26.12–26.66) | 25.97× (25.97–25.97) |
| CC0 pack + full FX + Motion + 32 Sample voices | 52.70× (50.57–53.26) | 51.78× (50.96–51.79) |
| Full FX + Dialogue + 32 Granular voices + REC | 27.14× (26.88–27.83) | 26.94× (26.92–27.06) |
| Owner arrangement FADE + FX + ramp | 52.80× (52.65–54.44) | 52.74× (52.16–52.88) |

Median of 12 VIEW trial means per build was **117.346 → 117.177 µs**
per callback. The trial ranges were 114.389–120.408 and
115.319–122.542 µs. Largest blocks were 0.480 → 0.467 ms, with zero
late blocks or drops. Callback change is within run variation. Throughput
medians were a little lower, including 2.22% → 2.26% of one core for eight
heavy tracks. Desktop results exclude UI and cannot establish device cost.

## Files

| Files | Work |
| --- | --- |
| `tools/levels.c`, `Makefile` | Standalone meter, optional bank handling, level checks, kit pattern and WAVs. |
| `src/engine/presets.c`, `presets.h` | Factory adjustments, trim data and level-independent name matching. |
| `tools/soundpack.json`, `tools/soundpack.py`, `src/engine/soundpack.inc` | Validated per-patch levels and high-pass options, generated index with unchanged slots. |
| `src/engine/engine.h`, `engine.c`, `song.c` | Parameter bounds, gain coefficient, live LOOP refresh and compatible song extension. |
| `src/ui/editor.c`, `draw.c`, `my_sounds.c` | Row order, value, hints, parameter help, scrollbar based on selectable rows and standalone sound storage. |
| `tests/sounds.c`, `tests/auto_sample.c`, `tests/soundpack.py` | Gain, FX safety, format, instrument folders and manifest checks. Existing engine sweeps retain their original parameter range. |
| `tests/ui.c`, `tests/screens.py`, `README.md` | Button tests, screenshots, four new goldens, controls, format and measurement guide. |

## Brick listening and timing checklist

1. Start at low playback volume. Compare Log tap (+18.04 LU), Dust snare
   (+13.32), Hat (+12.92), Live kick (+12.61), Dust tom (+10.98),
   Pizzicato (+10.53), Room kick (+10.42) and Room rim (+10.41).
   Also check Reed bass, Orch strings, Shut hat, Zap rim and Jet flute.
2. Compare all seven kit WAVs above. Check hat definition, rim length,
   tom fills and the Live kick transient. Try the 808 kick at C4 and C2.
   Claude’s C2 test gives −25.7 → −26.1 LUFS. Its fundamental at that
   pitch sits very low. Prefer the kit’s C4 for the balance comparison.
   Check 808 bloom, Dub step, Deep bass and Byte bass on speaker and
   headphones. Is there enough pitch definition at C2?
3. Hold Strong wind and Rainfall through the swell and a loop. Claude’s
   short 0.8 s test still gives −58.2 and −30.9 LUFS respectively. Would
   a separate instant-on recording be useful? Check pad attacks as well
   as their sustained chord level. Try a quiet recorded instrument with
   Trim and listen for excess echo, room sound or master pumping.
4. Measure eight heavy tracks + REC on hardware against the post-M13
   reference of about 33% audio, 7–16% UI, 2.55 ms max and zero overruns.
   Include a modulated patch with positive trim and running LOOP edits.

No device contact, physical listening, real audio input or output,
cross-architecture render comparison or test of private historical songs.
ARM was built and inspected only. No changes to shipped songs, samples,
protected platform or capture files, launcher, mappings or `proto/`.

## All 147 presets

[Before TSV](../../build/before.tsv) · [After TSV](../../build/after.tsv).
**Original** is Claude’s supplied short-test LUFS from `sorted.tsv`.
The paired values are before → after under the common protocol above.
Gain is percent, Trim is the new dB value (all were zero), peak is
sample dBFS, and both loudness columns and goal are in LUFS.

| ID | Preset | Group | Engine | Original | Gain | Trim | Peak | LUFS | HP150 | Goal |
| ---: | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | Reed bass | Bass | Saw | -25.9 | 46 → 91 | 4 | -15.47 → -5.54 | -25.94 → -16.02 | -29.98 → -20.05 | -16 |
| 1 | Deep bass | Bass | Sine | -15.3 | 88 → 88 | 0 | -10.00 → -10.00 | -15.31 → -15.31 | -23.26 → -23.26 | -16 |
| 2 | Rubber bass | Bass | FM | -23.3 | 65 → 95 | 4 | -13.16 → -5.87 | -23.27 → -15.98 | -27.91 → -20.62 | -16 |
| 3 | Arc lead | Lead | Pulse | -18.6 | 42 → 45 | 0 | -16.08 → -15.48 | -18.63 → -18.04 | -19.59 → -18.99 | -18 |
| 4 | Air lead | Lead | Triangle | -16.5 | 72 → 60 | 0 | -12.06 → -13.64 | -16.48 → -18.07 | -17.70 → -19.29 | -18 |
| 5 | Dusk pad | Pad | Pulse | -21.3 | 34 → 64 | 0 | -17.77 → -12.27 | -25.46 → -19.96 | -26.47 → -20.98 | -20 |
| 6 | Haze pad | Pad | Saw | -23.7 | 38 → 91 | 1 | -18.37 → -9.79 | -28.63 → -20.05 | -29.56 → -20.98 | -20 |
| 7 | Sun bell | Mallet | FM | -19.1 | 58 → 66 | 0 | -13.68 → -12.55 | -19.11 → -17.98 | -19.49 → -18.37 | -18 |
| 8 | Ice bell | Mallet | FM | -19.8 | 45 → 55 | 0 | -15.90 → -14.15 | -19.78 → -18.03 | -19.84 → -18.09 | -18 |
| 9 | Oak pluck | Pluck | Triangle | -21.1 | 80 → 90 | 2 | -11.09 → -8.07 | -21.07 → -18.04 | -22.28 → -19.26 | -18 |
| 10 | Soft keys | Keys | FM | -17.0 | 54 → 48 | 0 | -14.24 → -15.26 | -17.04 → -18.06 | -18.21 → -19.23 | -18 |
| 11 | Marimba | Mallet | Sine | -19.3 | 79 → 91 | 0 | -11.00 → -9.77 | -19.26 → -18.03 | -20.49 → -19.27 | -18 |
| 12 | Kick | Drums | Sample | -22.2 | 100 → 91 | 7 | -9.38 → -3.20 | -22.22 → -16.04 | -26.27 → -20.09 | -16 |
| 13 | Snare | Drums | Sample | -27.0 | 94 → 95 | 8 | -10.87 → -2.78 | -27.05 → -18.96 | -27.40 → -19.31 | -19 |
| 14 | Hat | Drums | Noise | -37.0 | 30 → 94 | 3 | -20.05 → -7.13 | -36.96 → -24.04 | -37.00 → -24.08 | -24 |
| 15 | Palm bass | Bass | Pluck | -23.3 | 97 → 100 | 7 | -12.97 → -5.70 | -23.27 → -16.01 | -30.19 → -22.92 | -16 |
| 16 | Tide bass | Bass | Wavetable | -16.8 | 82 → 90 | 0 | -12.28 → -11.47 | -16.84 → -16.04 | -22.79 → -21.98 | -16 |
| 17 | Wire bass | Bass | Supersaw | -23.7 | 84 → 91 | 7 | -14.34 → -6.65 | -23.72 → -16.03 | -26.53 → -18.83 | -16 |
| 18 | Ember | Lead | Wavetable | -19.2 | 65 → 75 | 0 | -15.80 → -14.56 | -19.21 → -17.97 | -20.07 → -18.83 | -18 |
| 19 | Brass wing | Lead | Supersaw | -20.7 | 85 → 92 | 2 | -15.56 → -12.88 | -20.73 → -18.05 | -21.39 → -18.71 | -18 |
| 20 | Sea reed | Lead | Organ | -16.1 | 82 → 66 | 0 | -12.30 → -14.19 | -16.14 → -18.03 | -16.85 → -18.74 | -18 |
| 21 | Sunbeam | Lead | Supersaw | -20.6 | 92 → 99 | 2 | -13.91 → -11.28 | -20.62 → -17.99 | -21.44 → -18.81 | -18 |
| 22 | Rain silk | Pad | Wavetable | -19.3 | 59 → 74 | 0 | -15.05 → -13.08 | -21.95 → -19.98 | -22.85 → -20.89 | -20 |
| 23 | Warm mist | Pad | Supersaw | -22.7 | 84 → 94 | 1 | -15.86 → -13.88 | -22.01 → -20.03 | -22.94 → -20.96 | -20 |
| 24 | Slow air | Pad | Organ | -17.7 | 64 → 67 | 0 | -12.54 → -12.14 | -20.42 → -20.02 | -21.14 → -20.74 | -20 |
| 25 | North star | Pad | Wavetable | -17.7 | 50 → 50 | 0 | -17.29 → -17.29 | -20.02 → -20.02 | -20.95 → -20.95 | -20 |
| 26 | Porch keys | Keys | Organ | -16.5 | 78 → 66 | 0 | -10.10 → -11.55 | -16.49 → -17.94 | -17.23 → -18.68 | -18 |
| 27 | Chapel | Keys | Organ | -17.2 | 70 → 64 | 0 | -13.32 → -14.10 | -17.16 → -17.94 | -17.68 → -18.46 | -18 |
| 28 | Tin pipes | Keys | Organ | -18.3 | 76 → 79 | 0 | -10.38 → -10.04 | -18.34 → -18.00 | -18.67 → -18.33 | -18 |
| 29 | Rose keys | Keys | Wavetable | -16.8 | 74 → 64 | 0 | -11.93 → -13.19 | -16.78 → -18.04 | -17.83 → -19.09 | -18 |
| 30 | Fir guitar | Pluck | Pluck | -18.8 | 94 → 91 | 1 | -12.30 → -11.58 | -18.76 → -18.04 | -19.77 → -19.05 | -18 |
| 31 | Moon harp | Pluck | Pluck | -17.9 | 95 → 93 | 0 | -13.60 → -13.79 | -17.85 → -18.04 | -19.03 → -19.22 | -18 |
| 32 | Koto | Pluck | Pluck | -18.8 | 85 → 93 | 0 | -10.17 → -9.39 | -18.82 → -18.03 | -19.66 → -18.88 | -18 |
| 33 | Mute wire | Pluck | Pluck | -24.0 | 99 → 99 | 6 | -11.34 → -5.34 | -23.98 → -17.98 | -24.90 → -18.90 | -18 |
| 34 | Wood rain | Mallet | Mallet | -21.4 | 85 → 100 | 2 | -9.88 → -6.46 | -21.41 → -18.00 | -22.45 → -19.04 | -18 |
| 35 | Still pool | Mallet | Mallet | -17.7 | 84 → 82 | 0 | -13.39 → -13.60 | -17.75 → -17.96 | -18.89 → -19.10 | -18 |
| 36 | Glass drop | Mallet | Mallet | -19.7 | 70 → 85 | 0 | -9.92 → -8.23 | -19.66 → -17.97 | -20.61 → -18.92 | -18 |
| 37 | Hill bell | Mallet | Mallet | -17.7 | 68 → 66 | 0 | -11.10 → -11.36 | -17.71 → -17.97 | -18.73 → -18.99 | -18 |
| 38 | Warm bars | Mallet | Mallet | -20.0 | 92 → 92 | 2 | -11.81 → -9.81 | -20.04 → -18.04 | -21.23 → -19.23 | -18 |
| 39 | Clay kick | Drums | Drum | -16.3 | 86 → 89 | 0 | -8.64 → -8.34 | -16.29 → -15.99 | -22.31 → -22.01 | -16 |
| 40 | Ash snare | Drums | Drum | -23.2 | 76 → 97 | 2 | -9.02 → -4.91 | -23.15 → -19.03 | -23.43 → -19.31 | -19 |
| 41 | Shut hat | Drums | Drum | -34.4 | 59 → 97 | 5 | -13.58 → -4.26 | -34.36 → -25.04 | -34.39 → -25.07 | -24 |
| 42 | Open hat | Drums | Drum | -26.6 | 50 → 85 | 0 | -13.17 → -8.57 | -26.59 → -21.98 | -26.64 → -22.03 | -22 |
| 43 | Ember tom | Drums | Drum | -19.8 | 80 → 88 | 0 | -8.38 → -7.55 | -19.84 → -19.02 | -22.87 → -22.04 | -19 |
| 44 | Hand clap | Drums | Drum | -26.4 | 81 → 95 | 6 | -10.31 → -2.92 | -26.35 → -18.97 | -26.39 → -19.01 | -19 |
| 45 | Stick rim | Drums | Drum | -29.6 | 72 → 94 | 3 | -8.84 → -3.48 | -29.55 → -22.86 | -29.70 → -23.00 | -22 |
| 46 | Yard bell | Drums | Drum | -20.7 | 69 → 59 | 0 | -11.27 → -12.63 | -20.69 → -22.05 | -20.95 → -22.31 | -22 |
| 47 | Bent tine | FX | Pluck | -17.9 | 87 → 69 | 0 | -9.80 → -11.82 | -17.93 → -19.95 | -18.70 → -20.71 | -20 |
| 48 | Beacon | FX | Wavetable | -20.2 | 69 → 70 | 0 | -12.14 → -12.02 | -20.17 → -20.05 | -20.91 → -20.78 | -20 |
| 49 | Jet stream | FX | Supersaw | -20.8 | 94 → 92 | 1 | -13.41 → -12.59 | -20.77 → -19.95 | -21.54 → -20.73 | -20 |
| 50 | Frost dust | FX | Granular | -28.9 | 94 → 93 | 9 | -20.01 → -11.10 | -28.87 → -19.96 | -29.11 → -20.20 | -20 |
| 51 | Undertow | FX | Granular | -27.3 | 97 → 100 | 7 | -15.70 → -8.43 | -27.26 → -20.00 | -37.22 → -29.96 | -20 |
| 52 | Violas | Strings | Ensemble | -16.9 | 77 → 68 | 0 | -15.19 → -16.26 | -16.91 → -17.99 | -17.97 → -19.05 | -18 |
| 53 | Cello dark | Strings | Ensemble | -19.0 | 86 → 96 | 0 | -15.90 → -14.94 | -18.97 → -18.02 | -20.08 → -19.12 | -18 |
| 54 | High silk | Strings | Ensemble | -21.0 | 78 → 98 | 1 | -9.24 → -6.26 | -21.01 → -18.03 | -21.57 → -18.58 | -18 |
| 55 | Rosin | Strings | Ensemble | -18.0 | 82 → 82 | 0 | -14.93 → -14.93 | -17.98 → -17.98 | -19.07 → -19.07 | -18 |
| 56 | Wide swell | Strings | Ensemble | -16.9 | 90 → 79 | 0 | -12.05 → -13.18 | -16.91 → -18.04 | -17.89 → -19.02 | -18 |
| 57 | Pizzicato | Strings | Pluck | -28.5 | 83 → 99 | 9 | -17.00 → -6.47 | -28.54 → -18.01 | -29.60 → -19.07 | -18 |
| 58 | String box | Strings | Supersaw | -25.2 | 80 → 92 | 6 | -14.30 → -7.09 | -25.18 → -17.96 | -25.65 → -18.43 | -18 |
| 59 | Open ah | Choir | Voice | -22.8 | 76 → 93 | 3 | -14.86 → -10.11 | -22.77 → -18.01 | -23.03 → -18.27 | -18 |
| 60 | Evening | Choir | Voice | -22.0 | 81 → 91 | 3 | -17.07 → -13.06 | -22.02 → -18.01 | -22.40 → -18.39 | -18 |
| 61 | Silver ee | Choir | Voice | -20.2 | 78 → 100 | 0 | -13.25 → -11.09 | -20.16 → -18.00 | -21.21 → -19.05 | -18 |
| 62 | Round oh | Choir | Voice | -20.6 | 72 → 97 | 0 | -15.72 → -13.13 | -20.63 → -18.04 | -21.00 → -18.41 | -18 |
| 63 | Low oo | Choir | Voice | -22.8 | 84 → 92 | 4 | -16.66 → -11.87 | -22.78 → -17.99 | -23.80 → -19.01 | -18 |
| 64 | Whisper | Choir | Voice | -27.3 | 80 → 93 | 8 | -19.18 → -9.87 | -27.29 → -17.99 | -27.40 → -18.09 | -18 |
| 65 | Vespers | Choir | Voice | -23.6 | 85 → 91 | 5 | -16.79 → -11.19 | -23.59 → -18.00 | -24.25 → -18.66 | -18 |
| 66 | Fanfare | Brass | Ensemble | -16.9 | 81 → 72 | 0 | -14.72 → -15.75 | -16.94 → -17.97 | -17.97 → -18.99 | -18 |
| 67 | Velvet horn | Brass | Ensemble | -19.8 | 85 → 93 | 1 | -17.24 → -15.46 | -19.78 → -18.00 | -20.97 → -19.19 | -18 |
| 68 | Short stab | Brass | Ensemble | -25.3 | 90 → 94 | 7 | -16.41 → -9.04 | -25.34 → -17.96 | -26.21 → -18.83 | -18 |
| 69 | Cup mute | Brass | Ensemble | -26.3 | 94 → 97 | 8 | -17.06 → -8.79 | -26.29 → -18.02 | -26.50 → -18.23 | -18 |
| 70 | Tuba | Brass | Ensemble | -18.7 | 89 → 96 | 0 | -15.03 → -14.37 | -18.69 → -18.03 | -19.85 → -19.19 | -18 |
| 71 | Parade | Brass | Supersaw | -24.7 | 85 → 93 | 6 | -17.40 → -10.62 | -24.75 → -17.97 | -25.36 → -18.58 | -18 |
| 72 | 808 bloom | Bass | Analog | -20.8 | 95 → 90 | 6 | -12.90 → -7.55 | -20.78 → -15.64 | -30.13 → -23.44 | -16 |
| 73 | Port bass | Bass | Analog | -24.9 | 79 → 99 | 7 | -16.77 → -7.81 | -24.94 → -15.98 | -30.72 → -21.76 | -16 |
| 74 | Dub step | Bass | Analog | -21.9 | 84 → 98 | 4 | -11.58 → -6.41 | -21.89 → -15.79 | -31.92 → -23.14 | -16 |
| 75 | Hot wire | Bass | Analog | -24.3 | 71 → 93 | 6 | -14.52 → -6.18 | -24.34 → -16.00 | -29.04 → -20.70 | -16 |
| 76 | Byte bass | Bass | Chip | -18.2 | 89 → 91 | 2 | -10.58 → -8.38 | -18.23 → -16.03 | -25.67 → -23.48 | -16 |
| 77 | Coin slot | Bass | Chip | -24.3 | 91 → 94 | 8 | -14.42 → -6.14 | -24.30 → -16.02 | -28.09 → -19.81 | -16 |
| 78 | Reef | Bass | Wavetable | -22.6 | 80 → 97 | 5 | -12.84 → -6.17 | -22.64 → -15.97 | -26.60 → -19.92 | -16 |
| 79 | Jet flute | Lead | Pipe | -14.1 | 85 → 54 | 0 | -12.22 → -16.16 | -14.11 → -18.05 | -15.32 → -19.27 | -18 |
| 80 | Bamboo | Lead | Pipe | -16.7 | 81 → 70 | 0 | -12.87 → -14.14 | -16.72 → -17.99 | -17.88 → -19.15 | -18 |
| 81 | Piccolo | Lead | Pipe | -17.2 | 76 → 69 | 0 | -13.42 → -14.26 | -17.17 → -18.01 | -17.53 → -18.37 | -18 |
| 82 | Clay pipe | Lead | Pipe | -16.9 | 89 → 78 | 0 | -15.35 → -16.50 | -16.90 → -18.04 | -18.10 → -19.24 | -18 |
| 83 | Gliss | Lead | Analog | -19.2 | 66 → 75 | 0 | -17.11 → -16.00 | -19.15 → -18.04 | -20.27 → -19.16 | -18 |
| 84 | Orbit lead | Lead | Analog | -16.8 | 70 → 61 | 0 | -12.62 → -13.81 | -16.76 → -17.95 | -18.03 → -19.22 | -18 |
| 85 | Star jump | Lead | Chip | -21.8 | 82 → 90 | 3 | -11.77 → -7.97 | -21.81 → -18.00 | -22.18 → -18.37 | -18 |
| 86 | Bit sprint | Lead | Chip | -17.0 | 78 → 70 | 0 | -16.88 → -17.82 | -17.02 → -17.96 | -18.00 → -18.94 | -18 |
| 87 | Save point | Lead | Chip | -27.1 | 95 → 96 | 9 | -15.20 → -6.10 | -27.07 → -17.98 | -27.26 → -18.17 | -18 |
| 88 | Cloud bank | Texture | Voice | -27.2 | 80 → 91 | 6 | -19.57 → -12.45 | -27.15 → -20.03 | -27.36 → -20.24 | -20 |
| 89 | Steam | Texture | Pipe | -19.9 | 88 → 87 | 0 | -13.23 → -13.33 | -19.88 → -19.98 | -20.25 → -20.35 | -20 |
| 90 | Ice shelf | Texture | Ensemble | -24.8 | 89 → 97 | 4 | -14.30 → -9.55 | -24.75 → -20.00 | -24.87 → -20.13 | -20 |
| 91 | Dark stars | Texture | Wavetable | -17.3 | 78 → 57 | 0 | -11.44 → -14.17 | -17.26 → -19.98 | -17.81 → -20.53 | -20 |
| 92 | Old radio | Texture | Noise | -23.1 | 68 → 98 | 0 | -16.07 → -12.89 | -23.13 → -19.95 | -23.18 → -20.01 | -20 |
| 93 | Tin ocean | Texture | Chip | -19.5 | 65 → 61 | 0 | -11.20 → -11.75 | -19.46 → -20.01 | -19.90 → -20.45 | -20 |
| 94 | Dust halo | Texture | Granular | -28.3 | 96 → 100 | 8 | -19.51 → -11.15 | -28.34 → -19.99 | -38.55 → -30.20 | -20 |
| 95 | Soft prism | Texture | Organ | -19.1 | 78 → 71 | 0 | -13.25 → -14.07 | -19.13 → -19.95 | -19.80 → -20.62 | -20 |
| 96 | Palm drum | Mallet | Membrane | -22.6 | 91 → 98 | 4 | -9.18 → -4.53 | -22.60 → -17.96 | -24.34 → -19.69 | -18 |
| 97 | Tabla | Mallet | Membrane | -21.9 | 84 → 93 | 3 | -8.92 → -5.04 | -21.92 → -18.04 | -22.49 → -18.61 | -18 |
| 98 | Frame drum | Mallet | Membrane | -24.0 | 86 → 96 | 5 | -15.67 → -9.71 | -23.99 → -18.03 | -26.78 → -20.83 | -18 |
| 99 | Log tap | Mallet | Membrane | -36.8 | 98 → 96 | 14 | -18.19 → -3.82 | -36.77 → -18.73 | -37.49 → -19.43 | -18 |
| 100 | 808 kick | Kit 808 | Drum | -25.7 | 89 → 85 | 0 | -7.00 → -7.13 | -15.07 → -15.47 | -21.66 → -22.07 | -16 |
| 101 | 808 snare | Kit 808 | Drum | -24.2 | 73 → 100 | 1 | -9.16 → -5.43 | -22.75 → -19.01 | -23.73 → -20.00 | -19 |
| 102 | 808 hat | Kit 808 | Drum | -32.4 | 63 → 94 | 4 | -12.64 → -5.17 | -31.50 → -24.02 | -31.50 → -24.02 | -24 |
| 103 | 808 tom | Kit 808 | Drum | -23.7 | 79 → 66 | 0 | -8.37 → -9.93 | -17.47 → -19.03 | -20.78 → -22.34 | -19 |
| 104 | 808 clap | Kit 808 | Drum | -22.2 | 78 → 99 | 0 | -6.34 → -4.27 | -21.09 → -19.02 | -21.09 → -19.02 | -19 |
| 105 | Room kick | Kit Room | Membrane | -26.8 | 94 → 97 | 8 | -11.79 → -3.37 | -26.77 → -16.35 | -31.83 → -21.38 | -16 |
| 106 | Room snare | Kit Room | Drum | -20.2 | 78 → 89 | 0 | -6.83 → -5.68 | -20.15 → -19.01 | -20.25 → -19.10 | -19 |
| 107 | Room hat | Kit Room | Noise | -25.8 | 53 → 65 | 0 | -13.32 → -11.55 | -25.76 → -23.99 | -25.76 → -23.99 | -24 |
| 108 | Room tom | Kit Room | Membrane | -23.3 | 81 → 95 | 3 | -9.53 → -5.14 | -23.34 → -18.95 | -25.24 → -20.86 | -19 |
| 109 | Room rim | Kit Room | Drum | -33.0 | 72 → 95 | 8 | -13.69 → -3.28 | -33.02 → -22.61 | -33.11 → -22.70 | -22 |
| 110 | Dust kick | Kit Lo-fi | Drum | -21.5 | 83 → 99 | 4 | -14.18 → -8.65 | -21.54 → -16.01 | -28.63 → -23.10 | -16 |
| 111 | Dust snare | Kit Lo-fi | Drum | -32.4 | 79 → 92 | 12 | -17.38 → -4.06 | -32.35 → -19.03 | -32.43 → -19.10 | -19 |
| 112 | Dust hat | Kit Lo-fi | Chip | -28.0 | 63 → 99 | 0 | -14.20 → -10.27 | -27.95 → -24.02 | -27.97 → -24.04 | -24 |
| 113 | Dust tom | Kit Lo-fi | Membrane | -30.3 | 90 → 99 | 8 | -12.24 → -3.35 | -30.35 → -19.37 | -31.62 → -20.61 | -19 |
| 114 | Dust bell | Kit Lo-fi | Drum | -22.9 | 68 → 75 | 0 | -13.14 → -12.29 | -22.86 → -22.01 | -23.10 → -22.25 | -22 |
| 115 | Zap kick | Kit Glitch | Drum | -18.7 | 85 → 92 | 2 | -9.77 → -7.08 | -18.71 → -16.02 | -24.48 → -21.79 | -16 |
| 116 | Zap snare | Kit Glitch | Chip | -23.6 | 71 → 96 | 2 | -10.78 → -6.16 | -23.61 → -18.99 | -24.15 → -19.53 | -19 |
| 117 | Zap hat | Kit Glitch | Drum | -24.6 | 68 → 92 | 0 | -12.31 → -9.68 | -24.63 → -22.01 | -24.63 → -22.01 | -22 |
| 118 | Zap tom | Kit Glitch | Membrane | -25.3 | 95 → 98 | 6 | -9.51 → -3.24 | -25.29 → -19.02 | -25.83 → -19.56 | -19 |
| 119 | Zap rim | Kit Glitch | Chip | -31.6 | 84 → 92 | 6 | -9.69 → -2.87 | -31.59 → -22.27 | -31.67 → -22.35 | -22 |
| 120 | Arpeg bells | Mallet | Mallet | -19.2 | 76 → 88 | 0 | -10.41 → -9.14 | -19.24 → -17.97 | -20.27 → -19.00 | -18 |
| 121 | Chip arpeg | Lead | Chip | -24.3 | 53 → 97 | 1 | -16.89 → -10.64 | -24.25 → -18.00 | -24.95 → -18.70 | -18 |
| 122 | Pluck cascade | Pluck | Pluck | -18.7 | 93 → 90 | 1 | -11.39 → -10.67 | -18.71 → -18.00 | -19.72 → -19.01 | -18 |
| 123 | Orch strings | Strings | Sample | -27.7 | 82 → 99 | 8 | -18.92 → -9.28 | -27.65 → -18.02 | -27.92 → -18.28 | -18 |
| 124 | Solo violin | Strings | Sample | -21.4 | 82 → 96 | 2 | -16.24 → -12.87 | -21.39 → -18.02 | -21.44 → -18.07 | -18 |
| 125 | Solo cello | Strings | Sample | -22.8 | 82 → 90 | 4 | -15.27 → -10.46 | -22.80 → -18.00 | -23.13 → -18.32 | -18 |
| 126 | French horn | Brass | Sample | -23.4 | 82 → 96 | 4 | -18.81 → -13.45 | -23.37 → -18.00 | -23.92 → -18.55 | -18 |
| 127 | Trumpet | Brass | Sample | -23.3 | 82 → 96 | 4 | -14.52 → -9.15 | -23.35 → -17.98 | -23.64 → -18.28 | -18 |
| 128 | Trombone | Brass | Sample | -24.6 | 82 → 98 | 5 | -18.79 → -12.24 | -24.57 → -18.03 | -24.89 → -18.35 | -18 |
| 129 | Brass section | Brass | Sample | -22.8 | 82 → 89 | 4 | -16.43 → -11.71 | -22.76 → -18.05 | -23.23 → -18.51 | -18 |
| 130 | Air flute | Lead | Sample | -25.5 | 82 → 97 | 6 | -16.96 → -9.50 | -25.50 → -18.05 | -26.05 → -18.59 | -18 |
| 131 | Clarinet | Lead | Sample | -25.5 | 82 → 97 | 6 | -21.19 → -13.73 | -25.46 → -18.00 | -26.64 → -19.18 | -18 |
| 132 | Oboe | Lead | Sample | -24.2 | 82 → 94 | 5 | -20.36 → -14.17 | -24.16 → -17.97 | -24.25 → -18.06 | -18 |
| 133 | KW upright | Keys | Sample | -21.9 | 82 → 91 | 3 | -12.77 → -8.86 | -21.88 → -17.97 | -22.80 → -18.90 | -18 |
| 134 | Concert harp | Pluck | Sample | -17.9 | 82 → 81 | 0 | -12.76 → -12.87 | -17.93 → -18.04 | -19.13 → -19.23 | -18 |
| 135 | Wood marimba | Mallet | Sample | -19.2 | 82 → 95 | 0 | -12.91 → -11.63 | -19.25 → -17.97 | -20.32 → -19.04 | -18 |
| 136 | Xylophone | Mallet | Sample | -25.9 | 82 → 90 | 7 | -12.85 → -5.04 | -25.85 → -18.04 | -25.98 → -18.17 | -18 |
| 137 | Tubular bells | Mallet | Sample | -21.8 | 82 → 90 | 3 | -12.79 → -8.98 | -21.82 → -18.02 | -21.87 → -18.06 | -18 |
| 138 | Clean guitar | Pluck | Sample | -19.9 | 82 → 91 | 1 | -12.77 → -10.87 | -19.90 → -18.00 | -20.33 → -18.42 | -18 |
| 139 | Lately bass | Bass | Sample | -19.3 | 82 → 96 | 2 | -12.76 → -9.39 | -19.33 → -15.96 | -24.70 → -21.33 | -16 |
| 140 | Rainfall | Texture | Sample | -39.7 | 82 → 90 | 8 | -13.55 → -5.06 | -28.84 → -19.99 | -29.10 → -20.18 | -20 |
| 141 | Strong wind | Texture | Sample | -63.2 | 82 → 96 | 6 | -12.76 → -9.19 | -24.40 → -20.00 | -26.08 → -21.02 | -20 |
| 142 | Live kick | Kit Live | Sample | -29.5 | 82 → 100 | 11 | -12.78 → -1.17 | -29.55 → -16.94 | -33.54 → -20.93 | -16 |
| 143 | Live snare | Kit Live | Sample | -25.3 | 82 → 95 | 5 | -12.90 → -6.63 | -25.27 → -19.00 | -26.29 → -20.01 | -19 |
| 144 | Live hat | Kit Live | Sample | -23.9 | 82 → 81 | 0 | -13.76 → -13.86 | -23.86 → -23.96 | -23.90 → -24.01 | -24 |
| 145 | Live tom | Kit Live | Sample | -24.3 | 82 → 95 | 4 | -12.85 → -7.57 | -24.30 → -19.02 | -29.16 → -23.88 | -19 |
| 146 | Live crash | Kit Live | Sample | -19.3 | 82 → 60 | 0 | -13.90 → -16.61 | -19.30 → -22.02 | -19.31 → -22.03 | -22 |
