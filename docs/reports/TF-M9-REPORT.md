<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M9 sound pack

Implemented on `tf-m9` from `d330d8b`, uncommitted for review. All requested
workstation checks passed. **Seven new engines**, including Granular, bring
the total to 14. **52 presets** include the original 15. The existing
eight-track stress case ran at **40.03×** real time and 32 Granular voices
ran at **31.22×**, both with REC, monitoring and zero drops. The Brick still
needs a measurement.

[Listen to Sounds](../../build/sounds.wav) · [Preset WAVs](../../build/presets/) ·
[Handheld ZIP](../../build/Tumblefly-M9.zip) · [ARM benchmark](../../build/budget-aarch64)

## Playing the pack

- **Menu → Load Song** then left from Demo selects **Sounds**. Press A twice,
  then Start. Both modes can load the song. Demo and Sounds are read-only
  choices. Save edits to a numbered slot.
- **Y on PLAY** opens SOUND at Preset. Go up to Category. Left/right on
  Category loads the first sound in the selected group. Left/right on
  Preset cycles within it. The top right shows the engine. Tone remains
  independent of preset recognition. Populated bank slots 02–3F add a
  Recordings category. Choosing another sound clears a slice pad map.
- **Advanced Song → Menu → Patch** edits the assigned instrument, including
  an INPUT take. From Phrase use Select + right to edit a step's instrument.
  Hold A with left/right for fine edits or up/down for larger changes.
  B resets a field and X previews. Patch edits affect subsequent triggers.
  Mods can change sounding voices.
- [Sounds](../../app/songs/sounds.tfly) is an original eight-bar piece at
  106 BPM in D Hirajoshi. T1 Koto and T2 Hill bell trade figures over
  T3 synthesized percussion and T4 Palm bass. T5 Porch keys and T6 Warm
  mist widen the second half. T7 Frost dust and T8 Ember use independent
  synced sweeps of grain and wavetable position. The last bell rings into
  the repeat. One cycle is 869,434 frames, about 18.11 seconds.
  Rebuilding with [tools/sounds.c](../../tools/sounds.c) reproduced the file
  byte for byte. The startup song and the two existing WAVs are unchanged.

## Engines and controls

All sources use the existing envelope, filter, track levels, pan, sends,
live input and sequencer voice budget. The engine owns its tables and
per-voice state. The new render code allocates no heap memory, takes no
locks and opens no files. On the host a voice occupies 8,672 bytes including
the union for the string delay, a complete engine 2,732,560 bytes and a
song 351,916 bytes. Each engine initializes its own tables before playback.

| TYPE | Technique and patch controls | Track modulation |
| --- | --- | --- |
| 7 Pluck | Karplus–Strong with triangular string displacement at the pick position and comb-filtered noise. Damping sets loop loss. Brightness shapes the burst and a symmetric low-pass. Stretch changes allpass dispersion. A second allpass compensates phase at the fundamental. Very low notes run a quarter-rate delay with interpolated output to fit 2,048 cells. | Brightness, damping |
| 8 Drum | Note-scaled oscillators, high-passed noise, separate transient and body envelopes. Kick, snare and tom use pitch sweep. The hats mix filtered noise and multiplied oscillators with short or long decay. Clap uses four bursts. Rim and cowbell use different oscillator ratios. Click, drive, body and length shape the hits. | Drive, body |
| 9 Wavetable | Position interpolates between five generated spectra from sine through a three-partial tone, odd harmonics, saw and a bright sparse spectrum. Seven 512-point mip levels cap the Fourier sum at 1–64 harmonics. Phase interpolation and a 64-frame position ramp smooth sweeps. | Wave position |
| 10 Supersaw | One center saw and up to six offset saws with deterministic starting phases. Uses the band-limited saw levels, allowing for detune. Saws caps the oscillator count at 1–7. Mix sets the detuned contribution and stereo spread controls crossfeed. | Detune, saw mix |
| 11 Organ | Independently leveled harmonics 1, 2, 3, 4 and 6 with high partials attenuated toward Nyquist. Optional short noise key click. Rotary controls speed and depth of a stereo amplitude sweep. | Rotary |
| 12 Mallet | A strike initializes four damped complex resonators. Material selects frequency ratios and losses for marimba, vibraphone, glass or bell. Hardness raises upper modes and Ring sets decay. | Hardness |
| 13 Granular | Reads mono or stereo from the selected sample slot. Root note and ±24 semitones set pitch. Grain size is 10–250 ms. Density sets overlap, capped at three parabolic windows. Position and deterministic spray set grain starts. | Grain position, density |

### Sample instruments

SAMPLE retains one-shot playback with C4 as the default root and 100% key
tracking. A recorded single take starts with these settings. Set Root Note
to the recorded pitch, then play Keys or MIDI. At 50% tracking an octave
on the keyboard transposes by six semitones. At zero the note selects a
zone without transposing its sample.

I chose **four contiguous zones**. The lowest uses the original slot and
root. Each additional zone has an inclusive From note, a slot and its own
root. Splits stay strictly ascending even when zones are disabled. The
trigger locks in the zone before pitch changes. Tape and INPUT allocation
reserve referenced sample slots. Missing samples are silent.

Loop Start and End are common to all zones, in 0.1% of each recording.
Playback begins at frame zero. At the end it wraps to the start with
fractional overshoot preserved. A fade of up to 4 ms or a quarter of the
loop blends toward the pre-roll, reflecting at frame zero to preserve the
period. Loops shorter than four source frames have no room for this fade.
Very short source files can also wrap inside a grain.

## Presets and audition files

[make test](../../build/test.log) regenerates all 52 stereo PCM16 WAVs at
48 kHz. Each plays MIDI 50, 53, 57 and 62 for half a second each at level
100 and default track volume 80, followed by two seconds for releases.
The links give the exact filenames. The maximum absolute peak was **0.5101**
for Deep bass. All files were audible by level and below the 0.75 knee.
The first 15 IDs retain the original names and sound settings.

| Category | Preset | Engine | Peak | WAV |
| --- | --- | --- | ---: | --- |
| Bass | Reed bass | Saw | 0.1902 | [00-Reed-bass.wav](../../build/presets/00-Reed-bass.wav) |
| Bass | Deep bass | Sine | 0.5101 | [01-Deep-bass.wav](../../build/presets/01-Deep-bass.wav) |
| Bass | Rubber bass | FM | 0.2693 | [02-Rubber-bass.wav](../../build/presets/02-Rubber-bass.wav) |
| Bass | Palm bass | Pluck | 0.2382 | [15-Palm-bass.wav](../../build/presets/15-Palm-bass.wav) |
| Bass | Tide bass | Wavetable | 0.3833 | [16-Tide-bass.wav](../../build/presets/16-Tide-bass.wav) |
| Bass | Wire bass | Supersaw | 0.2512 | [17-Wire-bass.wav](../../build/presets/17-Wire-bass.wav) |
| Lead | Arc lead | Pulse | 0.2310 | [03-Arc-lead.wav](../../build/presets/03-Arc-lead.wav) |
| Lead | Air lead | Triangle | 0.3954 | [04-Air-lead.wav](../../build/presets/04-Air-lead.wav) |
| Lead | Ember | Wavetable | 0.2608 | [18-Ember.wav](../../build/presets/18-Ember.wav) |
| Lead | Brass wing | Supersaw | 0.2730 | [19-Brass-wing.wav](../../build/presets/19-Brass-wing.wav) |
| Lead | Sea reed | Organ | 0.4087 | [20-Sea-reed.wav](../../build/presets/20-Sea-reed.wav) |
| Lead | Sunbeam | Supersaw | 0.3049 | [21-Sunbeam.wav](../../build/presets/21-Sunbeam.wav) |
| Pad | Dusk pad | Pulse | 0.1771 | [05-Dusk-pad.wav](../../build/presets/05-Dusk-pad.wav) |
| Pad | Haze pad | Saw | 0.1696 | [06-Haze-pad.wav](../../build/presets/06-Haze-pad.wav) |
| Pad | Rain silk | Wavetable | 0.2970 | [22-Rain-silk.wav](../../build/presets/22-Rain-silk.wav) |
| Pad | Warm mist | Supersaw | 0.2235 | [23-Warm-mist.wav](../../build/presets/23-Warm-mist.wav) |
| Pad | Slow air | Organ | 0.4407 | [24-Slow-air.wav](../../build/presets/24-Slow-air.wav) |
| Pad | North star | Wavetable | 0.2878 | [25-North-star.wav](../../build/presets/25-North-star.wav) |
| Keys | Soft keys | FM | 0.2465 | [10-Soft-keys.wav](../../build/presets/10-Soft-keys.wav) |
| Keys | Porch keys | Organ | 0.4489 | [26-Porch-keys.wav](../../build/presets/26-Porch-keys.wav) |
| Keys | Chapel | Organ | 0.3754 | [27-Chapel.wav](../../build/presets/27-Chapel.wav) |
| Keys | Tin pipes | Organ | 0.3839 | [28-Tin-pipes.wav](../../build/presets/28-Tin-pipes.wav) |
| Keys | Rose keys | Wavetable | 0.3055 | [29-Rose-keys.wav](../../build/presets/29-Rose-keys.wav) |
| Pluck | Oak pluck | Triangle | 0.2975 | [09-Oak-pluck.wav](../../build/presets/09-Oak-pluck.wav) |
| Pluck | Fir guitar | Pluck | 0.3062 | [30-Fir-guitar.wav](../../build/presets/30-Fir-guitar.wav) |
| Pluck | Moon harp | Pluck | 0.3612 | [31-Moon-harp.wav](../../build/presets/31-Moon-harp.wav) |
| Pluck | Koto | Pluck | 0.3684 | [32-Koto.wav](../../build/presets/32-Koto.wav) |
| Pluck | Mute wire | Pluck | 0.3003 | [33-Mute-wire.wav](../../build/presets/33-Mute-wire.wav) |
| Mallet | Sun bell | FM | 0.2916 | [07-Sun-bell.wav](../../build/presets/07-Sun-bell.wav) |
| Mallet | Ice bell | FM | 0.1897 | [08-Ice-bell.wav](../../build/presets/08-Ice-bell.wav) |
| Mallet | Marimba | Sine | 0.3015 | [11-Marimba.wav](../../build/presets/11-Marimba.wav) |
| Mallet | Wood rain | Mallet | 0.3275 | [34-Wood-rain.wav](../../build/presets/34-Wood-rain.wav) |
| Mallet | Still pool | Mallet | 0.2725 | [35-Still-pool.wav](../../build/presets/35-Still-pool.wav) |
| Mallet | Glass drop | Mallet | 0.3541 | [36-Glass-drop.wav](../../build/presets/36-Glass-drop.wav) |
| Mallet | Hill bell | Mallet | 0.3703 | [37-Hill-bell.wav](../../build/presets/37-Hill-bell.wav) |
| Mallet | Warm bars | Mallet | 0.2751 | [38-Warm-bars.wav](../../build/presets/38-Warm-bars.wav) |
| Drums | Kick | Sample | 0.3399 | [12-Kick.wav](../../build/presets/12-Kick.wav) |
| Drums | Snare | Sample | 0.2849 | [13-Snare.wav](../../build/presets/13-Snare.wav) |
| Drums | Hat | Noise | 0.0994 | [14-Hat.wav](../../build/presets/14-Hat.wav) |
| Drums | Clay kick | Drum | 0.3916 | [39-Clay-kick.wav](../../build/presets/39-Clay-kick.wav) |
| Drums | Ash snare | Drum | 0.3579 | [40-Ash-snare.wav](../../build/presets/40-Ash-snare.wav) |
| Drums | Shut hat | Drum | 0.2463 | [41-Shut-hat.wav](../../build/presets/41-Shut-hat.wav) |
| Drums | Open hat | Drum | 0.2444 | [42-Open-hat.wav](../../build/presets/42-Open-hat.wav) |
| Drums | Ember tom | Drum | 0.3837 | [43-Ember-tom.wav](../../build/presets/43-Ember-tom.wav) |
| Drums | Hand clap | Drum | 0.3056 | [44-Hand-clap.wav](../../build/presets/44-Hand-clap.wav) |
| Drums | Stick rim | Drum | 0.3879 | [45-Stick-rim.wav](../../build/presets/45-Stick-rim.wav) |
| Drums | Yard bell | Drum | 0.2752 | [46-Yard-bell.wav](../../build/presets/46-Yard-bell.wav) |
| FX | Bent tine | Pluck | 0.4017 | [47-Bent-tine.wav](../../build/presets/47-Bent-tine.wav) |
| FX | Beacon | Wavetable | 0.3122 | [48-Beacon.wav](../../build/presets/48-Beacon.wav) |
| FX | Jet stream | Supersaw | 0.3215 | [49-Jet-stream.wav](../../build/presets/49-Jet-stream.wav) |
| FX | Frost dust | Granular | 0.1331 | [50-Frost-dust.wav](../../build/presets/50-Frost-dust.wav) |
| FX | Undertow | Granular | 0.2593 | [51-Undertow.wav](../../build/presets/51-Undertow.wav) |

## Persistence and compatibility

Saves and autosaves use **TUMBLEFLY 5**, with an eight-level mix, explicit
enabled mask and full patches. A nondefault `inst` contains an index and
58 integers. The original 13 are followed by 15 sample controls and the
Pluck, Drum, Wavetable, Supersaw, Organ, Mallet and Granular groups in
that order. The [format reference](../../README.md#songs) lists their
ranges and defaults. Inactive fields survive a type change and reload.
Preset names are derived from the patch. No preset index or PCM is embedded.

Mod destinations 20–30 follow the track modulation column above in order.
The seven shared bus destinations stay at 13–19. Versions 1–4 retain their
original patch width, type limits, modulation IDs, track inference and
four/eight-level mix rules. Older builds cannot read v5. Keep pre-upgrade
copies for downgrade. Bad records, out-of-range parameters, duplicate v5
instruments, crossed splits and empty or reversed loops fail with a line
number and leave the current song intact.

### Audio regression

Before editing, I built [the starting desktop revision](../../build/baseline.log)
and rendered the full songs in stereo at 48 kHz, PCM16. [Byte comparison
and SHA-256](../../build/compare.log) agreed after the change.

| Song | Frames | SHA-256 before and after |
| --- | ---: | --- |
| Demo | 102,857 | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` |
| Prism Drift | 822,857 | `d6cfeaf0dcac4104b8695a8aa7e015f46358aba05f500f2ffed542acb0e7e401` |

The original PCM tests still give `c29d9a0b` for the phrase, `d8ff59a9` for
eight seconds of Prism Drift and `63078316` for the startup demo.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed on GCC 15.2.0. The first ASan run exceeded the test stack with
  three enlarged engines in the timing test. Moving the independent pair
  to static test storage fixed it. ASan and UBSan then passed with recovery
  disabled. The app already allocates its engines before playback.
- Each new type and SAMPLE ran 12 seconds at each parameter extreme with
  maximal resonance, low/high cutoff and MIDI 0/127. Independently started
  renders matched bit for bit across 256 versus 127+129 frame calls. Output
  was finite and bounded, with no subnormal output or sampled stem values.
  The all-zero organ has every drawbar and the click at zero. The synthetic
  maximum drum case drove the limiter. Preset tests stayed below its knee.
- Pitch measurement projected two Hann-windowed audio segments onto the
  fundamental and checked adjacent frequency bins at **every MIDI note
  0–127**. The pluck used maximum stretch and minimum damping, the seven
  saws zero detune and SAMPLE a looped A4 recording. There is no single
  steady pitch target for drums or a sprayed cloud.
- All eight drum models attacked and decayed. Seven unison counts were
  exercised. A 20 Hz square LFO swept the complete wavetable range with
  maximum adjacent step **0.03412** at MIDI 24. All eleven new matrix
  destinations changed audio on T8, including Butterfly to wave position.
- Tests covered all 128 sample zone selections, full, half and zero
  tracking, per-zone roots, a single-frame loop with large increments and
  repeated stereo seams with peak step **0.001756**. All 52 unique patches
  and a song with maximum field values round-tripped. Invalid records were
  rejected transactionally.
- [make ui-test](../../build/ui.log) and an extra [sanitized UI run](../../build/ui-sanitize.log)
  passed with dummy SDL drivers, a virtual pad and local MIDI glob. The
  scripted UI loaded Sounds through the menu, visited every preset, edited
  every engine's controls, checked capture defaults and exercised a new
  mod destination. PLAY still took 542 stopped and 842 playing draw calls.
- A [20-second desktop run](../../build/showcase.log) used an isolated
  build folder with Sounds as its timed fixture, dummy video and audio,
  a local MIDI glob and REC. It wrote 984,064 frames with zero drops or
  deadline misses. Maximum callback was 0.498 ms against 5.33 ms. The
  first full cycle matched offline PCM exactly. The app log reports
  the positive peak 0.6320. The absolute peak was **0.6780**.

| Engine | Maximum pitch error in cents | Low extreme peak | High extreme peak |
| --- | ---: | ---: | ---: |
| Sample | 0.2224 | 0.13806 | 0.32651 |
| Pluck | 0.0887 | 0.46653 | 0.32568 |
| Drum | — | 0.02734 | 0.85442 |
| Wavetable | 0.0444 | 0.44080 | 0.27990 |
| Supersaw | 0.0431 | 0.65825 | 0.18590 |
| Organ | 0.0991 | 0 | 0.60887 |
| Mallet | 0.0116 | 0.13475 | 0.31849 |
| Granular | — | 0.06767 | 0.26666 |

## CPU measurements

[tests/budget.c](../../tests/budget.c) subtracts an idle eight-track run
from four seconds of 32 sustained voices retriggered every 64 ms. These
are incremental nanoseconds per voice per 48 kHz frame, including the
envelope, filter and trigger work. SAMPLE loops slot 01, Supersaw runs
seven oscillators and Granular uses stereo slot 01 with 10 ms grains and
maximum density. The most expensive measured new source is selected at
runtime for the last stress pass. Both runs selected Granular.

| Type | Optimized ns | Sanitized ns |
| --- | ---: | ---: |
| Sine | 8.60 | 46.05 |
| Pulse | 5.17 | 40.05 |
| Saw | 4.69 | 39.16 |
| Triangle | 4.74 | 39.50 |
| Noise | 5.08 | 39.35 |
| FM | 14.03 | 58.75 |
| Sample | 7.80 | 52.00 |
| Pluck | 9.06 | 58.66 |
| Drum | 17.77 | 56.93 |
| Wavetable | 7.49 | 47.29 |
| Supersaw | 14.05 | 70.57 |
| Organ | 13.16 | 62.06 |
| Mallet | 8.47 | 56.34 |
| Granular | 18.28 | 77.60 |

All stress passes render 20 seconds in 3,750 blocks of 256 frames. Full
blocks ended at the voice limit of 18, 24 or 32 for three, four or eight
tracks. Each monitored run wrote 960,000 frames with zero drops. The
benchmark's demo line uses Prism Drift.

| Case | Seconds | Real-time factor | Full blocks | Notes | Sanitized seconds | Sanitized factor |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| demo | 0.1575 | 126.99× | 0 | 486 | 0.8184 | 24.44× |
| worst | 0.3717 | 53.81× | 3638 | 2602 | 1.5490 | 12.91× |
| worst + REC + monitor | 0.3719 | 53.78× | 3638 | 2602 | 1.5526 | 12.88× |
| 8-track worst + REC + monitor | 0.4996 | 40.03× | 3650 | 5263 | 2.1419 | 9.34× |
| 3-track worst + REC + monitor | 0.2893 | 69.13× | 3638 | 2024 | 1.1964 | 16.72× |
| Granular 32 voices + 8-track worst + REC + monitor | 0.6407 | 31.22× | 3650 | 5263 | 2.7590 | 7.25× |

Both optimized eight-track results cleared the requested 23× proxy. The
brief's approximate 11× slowdown suggests 3.64× and 2.84× respectively.
These projections depend on the instruction mix, memory access and device
clock. The 2× device goal requires an actual ARM run.

## Builds and artifacts

[ELF inspection](../../build/elf.log) found the same three direct app
dependencies on both targets, `libSDL2-2.0.so.0`, `libm.so.6` and
`libc.so.6`. The standalone benchmark uses pthreads for the REC writer.

| Command | Target | Executable bytes | Warnings | Highest glibc |
| --- | --- | ---: | ---: | --- |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 224,456 | 0 | 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 228,016 | 0 | 2.29 |
| [Standalone benchmark](../../build/budget-aarch64) | AArch64 Cortex-A53 | 95,728 | 0 | 2.29 |

The [package check](../../build/packaging.log) counted nine files per app,
**297,507 bytes** for the handheld and 301,067 for desktop. The handheld
ZIP is **177,160 bytes**. The optional extra samples were skipped. Frost
dust and Undertow use the existing original snare and kick. The preset WAVs
are separate listening artifacts. All linked build outputs remain in this
worktree's ignored `build/` directory.

The UI suite generated 41 PNGs at 1024 × 768, including
[Simple SOUND](../../build/sound.png) and Advanced PATCH for
[Sample zones](../../build/patch-sample.png),
[Pluck](../../build/patch-pluck.png),
[Drum](../../build/patch-drum.png),
[Wavetable](../../build/patch-wavetable.png),
[Supersaw](../../build/patch-supersaw.png),
[Organ](../../build/patch-organ.png),
[Mallet](../../build/patch-mallet.png) and
[Granular](../../build/patch-granular.png).

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Instrument and route IDs, engine tables, voice storage, trigger, pitch changes, mixing and tail handling. |
| `src/engine/sound.h`, `sound.c` | Internal DSP interface, startup table generation and seven engines. |
| `src/engine/sample.c`, `song.c` | Pitched and looping playback, zone selection and reservations, patch ranges and defaults, v5 save/load and legacy validation. |
| `src/engine/generators.c` | Separate track and bus targets while retaining old IDs. |
| `src/engine/presets.h`, `presets.c` | Shared preset definitions, categories and patch recognition. |
| `src/ui/ui.h`, `simple.c` | Category and preset navigation, starter, randomisation and recording selection. |
| `src/ui/editor.c`, `draw.c` | Sounds load choice and save guard, engine-specific rows, bounds, labels, zone scrolling and matrix display. |
| `src/ui/sampler.c`, `jobs.c` | Pitched INPUT defaults and sample reservations for INPUT and tape. |
| `tools/sounds.c`, `app/songs/sounds.tfly`, `build.sh` | Original composition, reproducible score and staging in both builds. |
| `tests/sounds.c`, `test.c`, `budget.c` | New DSP, preset, format and render checks, test fixture storage and CPU measurements. |
| `tests/ui.c`, `screens.py`, `Makefile` | Controller coverage, screenshots, menu fixture, test and WAV generation. |
| `README.md` | Playing, editing, integration with recordings and complete v5 field reference. |

## Open device checks

1. Does the warmed A53 maintain at least 2× in both eight-track cases?
   Check long-run thermals, storage drops, callback deadlines and six
   live notes over the dense sequencer workload. The ARM benchmark needs
   the Prism Drift fixture, app samples and a writable `build/record-fixture/`.
2. How do bass levels, metallic partials, pick transients, hats, stereo
   motion and grain textures translate to the speaker and headphones?
   Listen for artifacts at loop points, pitch bends and dense retriggers.
3. Are category changes, zone scrolling, root selection and mod labels
   comfortable on the handheld? Try an unsliced INPUT recording, a
   four-zone split and a Butterfly sweep with real MIDI and audio input.

No device access, ARM execution, hardware listening, real MIDI or sound
nodes were used. Instrument balance and musical quality still need human
listening. The main checkout, setup code, button mappings, startup song,
samples, `proto/` and remotes were left untouched.
