<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M52a · Instruments and KIT DEMO

**Ready for owner listening.** Branch `tf-m52`, base `f9d721e`. The implementation adds 30 built-in sounds, six cymbal models, articulation controls and one optional stereo amp on each of eight tracks. [KIT DEMO](../../app/songs/kit-demo.tfly) uses the base distribution. Tutorial 3 remains unwritten.

**Start quietly.** [Listening order](../../build/m52a/LISTEN.md) · [All takes and levels](../../build/m52a/probes.tsv) · [WAV hashes](../../build/m52a/waves.sha256). On the Brick choose **Menu → Load Song → KIT DEMO**, press **A** twice and **Start**. From DEMO press Left seven times, or from slot 16 press Right three times. Use ARRANGE to start at a specific group. Save edits in 01–16.

| Listen for | Before | After |
|---|---|---|
| Feet and snare at 220 | [Stock blast](../../build/m52a/blast-before-220.wav) | [Triggered kit](../../build/m52a/blast-after-220.wav) |
| Definition at 240 | [Stock blast](../../build/m52a/blast-before-240.wav) | [Triggered kit](../../build/m52a/blast-after-240.wav) · [Mono HP150](../../build/m52a/blast-after-240-mono150.wav) |
| Tom roll, 14 attacks | [Transposed Ember](../../build/m52a/toms-before.wav) | [Octoban through Floor 18](../../build/m52a/toms-after.wav) |
| Crashes | [Free](../../build/m52a/crashes-free.wav) · [Grouped](../../build/m52a/crashes-choke.wav) | [Blast and fill across all six](../../build/m52a/six-crash-fill.wav) |
| 220 BPM band | [Extensions off](../../build/m52a/band-before.wav) | [Full mix](../../build/m52a/band-after.wav) · [Mono HP150](../../build/m52a/band-after-mono150.wav) |

The host completed every measured callback before the 5.333 ms deadline. Isolated blocks exceeded the Brick's **2.55 ms** target in the baseline and the new build. Device timing, listening on headphones and the handheld speaker, and the musical choice of tones remain open. No device or real audio endpoint was accessed.

## KIT DEMO and pad map

[Generator](../../tools/kitdemo.c) · [Load](../../build/metal-load.png) · [Playback](../../build/metal-play.png). Twelve captioned scenes in 4/4 run for 52 bars, about 64.9 seconds before the tail. A–K each repeat two bars twice. A alternates feet, B compares Alloy 14 and Dry 13, C descends through the toms, D switches hats, E moves between ride zones, F moves from small to large crashes and G plays china, splashes and stack. H–K play the four pairs below in order. C, F, G and K run at 150 BPM. The rest run at 220. L repeats a two-bar full-band loop four times and stops. KIT DEMO is load-only, after TUTORIAL 2 and before DIALOGUE. DEMO remains the startup song.

All drum pads play C4. The eight pads select instruments. The sequencer still has six simultaneous lanes on each track.

| Pad | T1 feet and effects | T2 shells | T3 timekeeping | T8 accents |
|---|---|---|---|---|
| 1 | Twin kick L | Alloy 14 | Shut hat | Ice crash |
| 2 | Twin kick R | Rack 8 | Open hat | Thin crash |
| 3 | Dry 13 | Rack 10 | X-hat | Mist crash |
| 4 | Octoban | Rack 12 | Dark bow | Rain crash |
| 5 | Pin splash | Rack 14 | Dark bell | Dusk crash |
| 6 | Rain splash | Floor 16 | Ping bow | Deep crash |
| 7 | Low splash | Floor 18 | Ping bell | Dark china |
| 8 | Short stack | Dry 13 | Dark china | Short stack |

L uses dry Palm bass on T4, two Cold Tremolo takes on T5/T6 at pan −100/+100 with pick 6/9 and differing levels, and Violas plus Open ah on T7. Track volumes are 78, 70, 64, 73, 80, 80, 57 and 65. The snare gives way to six tom lanes. Bell and bow have separate lanes. The six crash lanes let earlier plates ring through the fill.

## Playing and sound design

**SOUND → All Settings.** On Pluck, continue below Stretch to Palm Mute, 0–100. The symmetric loss filter and lower feedback shorten the ringing string while retaining the pick excitation. Zero runs the original calculation. The measured A1 tail from 125–250 ms fell 20.12 dB with Low A Chug at 82 compared with 0. The largest fundamental error across all four dry patches at MIDI 33, 35, 38, 40 and 88 was 0.0635 cents. The test also checks a live upward semitone bend. Six-string standard spans E2–E6 with 24 frets, drop D starts at D2, seven-string standard starts at B1 and drop A at A1. No global retuning.

**FX → AMP.** From Mix use Select + Left. Left/right selects the track, A + direction changes the preset or value, Select + B resets and Y opens help. Choose the matching SOUND and FX presets independently. A sound change preserves track processing. Drive 0 clears the insert. With drive enabled, level and pan feed distortion. Use Output for attenuation after the cab.

| Pair | Pick / Palm | Tight Hz / Drive | Bass / Mid / Treble | Voicing / Presence | Cab / Output dB | Listen |
|---|---|---|---|---|---|---|
| Cold Tremolo | 6 / 5 | 145 / 82 | 25 / 42 / 74 | 32 / 72 | Closed 4×12 / −15 | [Dry](../../build/m52a/amp-1-dry.wav) · [Wet](../../build/m52a/amp-1-wet.wav) |
| Tight Rhythm | 13 / 68 | 92 / 72 | 51 / 58 / 62 | 63 / 57 | Closed 4×12 / −13 | [Dry](../../build/m52a/amp-2-dry.wav) · [Wet](../../build/m52a/amp-2-wet.wav) |
| Low A Chug | 10 / 82 | 80 / 68 | 44 / 61 / 58 | 70 / 60 | Closed 4×12 / −13 | [Dry](../../build/m52a/amp-3-dry.wav) · [Wet](../../build/m52a/amp-3-wet.wav) |
| Glass Clean | 26 / 0 | 42 / 14 | 50 / 54 / 59 | 55 / 43 | Open Back / −4 | [Dry](../../build/m52a/amp-4-dry.wav) · [Wet](../../build/m52a/amp-4-wet.wav) |

Sequenced notes, LOOP, auditions and live voices sum before each amp. The result feeds the stem, sends, ducking and fade mix. Outgoing audio has separate filter history. Stopping clears it. The amp skips bypassed and drained paths, processes identical stereo input once until it diverges and leaves a silent side idle. It drains for 200 ms after input ends. Changes crossfade complete paths for 256 frames, with further changes coalesced. The code preallocates state, calculates coefficients on configuration changes and uses no heap, locks or file I/O in rendering.

- Tight is a 30–160 Hz second-order high-pass. Two differently driven asymmetric saturation stages with opposite bias run at 96 kHz inside a pair of half-band FIR filters. DC removal sits between stages and after decimation. The FIR pair contributes five samples of delay.
- Bass and Treble use bells at 110 Hz and 3 kHz. Voicing moves the Mid bell from 500 to 950 Hz while shifting its gain from −6 through 0 to +5 dB. Each tone control adds up to ±9 dB. Presence is a separate 4 kHz shelf with ±6 dB range. The neutral settings are 50.
- Closed 4×12 emphasizes 100 Hz and 2.85 kHz, dips at 385 Hz and rolls off above 5.5 kHz at sixth order. Open Back softens the peaks, lifts the lower mids and rolls off above 6.8 kHz at fourth order. Output applies 0–24 dB attenuation after the calibrated cab gain.
- Against an offline 8× windowed-sinc reference, time-aligned RMS residuals were −73.83 dB for a low fifth, −50.44 dB for E6 and −41.01 dB for a 55–2655 Hz sweep. This includes phase and passband error along with aliasing. Absolute mean was at most 0.00252. [Test results](../../build/metal-final.log).

**Drum.** Tap A on Model for the grid. Below Length, Choke is available on all models. Continue down for the selected articulation.

- Twin kick uses a short body with Trigger 72. A fixed two-frequency click decays over 6 ms independent of nonzero velocity. Body level still follows velocity. Both feet alternate the same patch on two lanes. Alloy 14 adds two pitched shell modes, Rimshot 76 and Trigger 47. Dry 13 uses a higher, shorter response, Rimshot 18 and Trigger 0.
- Octoban and the six controlled toms reuse the tom model. Tuning falls through 100, 79, 59, 43, 30, 17 and 6 as Length rises from 22 to 40.
- Crash, Ride Bow, Ride Bell, China, Splash and Stack share eight bounded inharmonic resonators, strike-seeded excitation, filtered noise and a faster high-frequency decay. Brightness sets the upper balance and Size shifts the cluster. The ride bell emphasizes a high mode, the crash blooms and the china bends. Stack is a sixth choice sharing that code with a short, noise-heavy envelope and rough modulation. It costs one voice and needs no second plate allocation or sample. X-hat uses the existing closed model.
- The six crashes use Size 9/25/41/58/76/93, Brightness 68/53/39/49/32/24 and Length 33/39/47/54/61/71. Dark and Ping rides use Size 76 and 36 respectively. The three splashes use 17/46/68.
- Choke Off leaves tails independent. Groups 1–4 cut older members on the same track over 144 frames, including live notes. Last dispatch wins a tie. Main hats share group 1 in the demo. X-hat stays independent. Opted-in drum replacement on the same lane carries a 96-frame residual. Reservation retains the 32-voice limit per engine and the separate live pool. A forced 33rd voice caused one counted steal.

## Listening and levels

`make metal-listen` renders 107 takes including mono folds plus 28 stems at 48 kHz stereo PCM16. The second render matched every SHA-256. [Guide](TF-M52a-LISTEN.md) · [Checks](../../build/m52a/check.log) · [Stem peaks](../../build/m52a/stems.log). Solo comparisons use attenuation only toward −25 maximum momentary LUFS. Kicks, chokes, blasts, the fill and the band keep engine levels. The TSV records the unscaled meters and the exact listening gain. Starts count voice starts. The HP150 mono copies approximate a small speaker.

| BPM | Stock / body / triggered gap dB | Stock / body / triggered attack dB |
|---|---|---|
| 180 | 10.78 / 13.06 / 13.06 | 13.68 / 12.97 / 15.96 |
| 220 | 3.85 / 9.54 / 9.62 | 12.97 / 11.89 / 14.96 |
| 240 | 12.29 / 10.22 / 10.28 | 9.61 / 14.14 / 17.16 |

Each kick take has 32 starts. Gap compares the first and last 8 ms of each sixteenth. Attack compares 0–4 ms with 16–20 ms after a 2.5 kHz high-pass. The table gives median energy differences. At 240 the stock kick has more overall gap and the trigger gives greater attack contrast. Both effects are worth checking on the speaker.

| Blast, 134 starts each | T1 / T2 / T3 peak amplitude | T1 gap / attack dB | Master peak dBFS | Mono150 LUFS |
|---|---|---|---|---|
| 220 before | .435 / .356 / .205 | 3.85 / 12.97 | −2.65 | −14.60 |
| 220 after | .626 / .376 / .207 | 9.65 / 15.94 | −1.18 | −13.53 |
| 240 before | .435 / .395 / .199 | 12.25 / 9.61 | −2.38 | −14.82 |
| 240 after | .628 / .358 / .209 | 10.31 / 18.09 | −1.26 | −13.35 |

The band has 322 starts in each four-bar take. Master peaks were −0.75 / −0.69 dBFS before / after. After processing, stem peaks T1–T8 were .626, .376, .216, .414, .355, .340, .213 and .216. The mono HP150 fold peaked at −0.42 dBFS. The separate E1 Palm bass experiment measured −24.13 HP150 dry and −26.35 with the experimental grit setting. Both fall below the −24 preset threshold in that phrase. This uses an existing preset at a low register. Keep T4 dry and check low-note audibility on the Brick.

### Preset gates

[Built-ins](../../build/m52a/builtin.tsv) and [with optional bank](../../build/m52a/levels.tsv) passed the ±1.5 LU gates for 153 and 177 presets respectively, plus the four amp pairs. Kick and bass require HP150 ≥ −24. All four-note audition peaks were below .75, highest new dry .7458 on Twin kick. Wet peaks in pair order were .3332, .3504, .3690 and .3249. The new Sounds T3 kit measured −14.11 LUFS, −1.92 dBFS peak against −15 ±1.5 and <0 dBFS. All earlier kit checks remain separate. These figures use the preset test sequence. The loud band and blast recordings above serve a different listening purpose.

| ID | Sound | Gain / Trim | Peak dBFS | LUFS | HP150 | Target |
|---|---|---|---|---|---|---|
| amp | Cold Tremolo | - / - | -11.00 | -18.18 | -18.58 | -18 |
| 123 | Cold Tremolo | 88 / 0 | -11.03 | -17.47 | -18.30 | -18 |
| amp | Tight Rhythm | - / - | -9.50 | -17.00 | -17.77 | -18 |
| 124 | Tight Rhythm | 100 / 7 | -5.16 | -17.60 | -18.57 | -18 |
| amp | Low A Chug | - / - | -9.46 | -18.64 | -19.40 | -18 |
| 125 | Low A Chug | 100 / 8 | -4.62 | -18.04 | -18.99 | -18 |
| amp | Glass Clean | - / - | -10.94 | -18.37 | -19.31 | -18 |
| 126 | Glass Clean | 91 / 1 | -11.61 | -17.66 | -18.63 | -18 |
| 127 | Twin kick | 91 / 4 | -2.60 | -16.24 | -21.21 | -16 |
| 128 | Alloy 14 | 95 / 1 | -5.06 | -18.92 | -19.25 | -19 |
| 129 | Dry 13 | 98 / 4 | -3.05 | -19.43 | -19.79 | -19 |
| 130 | Octoban | 99 / 0 | -7.16 | -19.73 | -20.52 | -19 |
| 131 | Rack 8 | 99 / 0 | -6.89 | -19.54 | -20.60 | -19 |
| 132 | Rack 10 | 99 / 0 | -6.89 | -19.35 | -20.85 | -19 |
| 133 | Rack 12 | 99 / 0 | -6.71 | -19.22 | -21.29 | -19 |
| 134 | Rack 14 | 99 / 0 | -6.96 | -19.17 | -21.97 | -19 |
| 135 | Floor 16 | 99 / 0 | -7.33 | -19.29 | -23.21 | -19 |
| 136 | Floor 18 | 99 / 0 | -7.16 | -19.68 | -25.10 | -19 |
| 137 | X-hat | 88 / 5 | -3.81 | -24.59 | -24.63 | -24 |
| 138 | Ice crash | 94 / 0 | -10.51 | -22.13 | -22.20 | -22 |
| 139 | Thin crash | 90 / 0 | -13.45 | -21.97 | -22.05 | -22 |
| 140 | Mist crash | 80 / 0 | -14.49 | -22.30 | -22.38 | -22 |
| 141 | Rain crash | 80 / 0 | -13.93 | -21.52 | -21.60 | -22 |
| 142 | Dusk crash | 80 / 0 | -14.44 | -21.84 | -21.94 | -22 |
| 143 | Deep crash | 80 / 0 | -14.90 | -21.35 | -21.47 | -22 |
| 144 | Dark bow | 99 / 1 | -11.08 | -23.69 | -23.82 | -24 |
| 145 | Dark bell | 92 / 0 | -11.23 | -21.90 | -21.95 | -22 |
| 146 | Ping bow | 99 / 1 | -9.96 | -23.91 | -23.97 | -24 |
| 147 | Ping bell | 80 / 0 | -9.50 | -22.48 | -22.50 | -22 |
| 148 | Dark china | 92 / 0 | -9.95 | -22.04 | -22.14 | -22 |
| 149 | Pin splash | 100 / 5 | -3.15 | -21.69 | -21.73 | -22 |
| 150 | Rain splash | 100 / 4 | -6.43 | -22.13 | -22.19 | -22 |
| 151 | Low splash | 100 / 4 | -6.03 | -21.49 | -21.56 | -22 |
| 152 | Short stack | 100 / 4 | -2.28 | -22.52 | -22.57 | -22 |

## CPU measurements

Intel Core Ultra 9 285HX, GCC 15.2, C11, `-O3 -fno-math-errno -ffp-contract=off`. Three alternating pinned runs per build with the same bundled bank, no optional pack, 48 kHz and 256 frames. Reported means, p95s and entries are medians of the runs. Maxima are the single worst observed blocks. VIEW on/off has two passes per run. All REC and monitor input was synthetic. The desktop timings include host scheduling.

| Stock workload | M51 | M52a |
|---|---|---|
| Eight heavy tracks + REC + monitor | 43.59× | 43.15× |
| Same plus eight live layers | 42.84× | 41.81× |
| Full FX + Motion + 32 Granular | 24.83× | 25.09×¹ |
| Full FX + Tracker Ladder Off / X4 | 36.99× / 36.45× | 37.52× / 37.21× |
| Eight tracks VIEW off, mean / worst µs | 120.34 / 490 | 119.67 / 443 |
| Eight tracks VIEW on, mean / worst µs | 121.39 / 503 | 119.89 / 439 |
| Slip Angle VIEW on, mean / p95 / worst µs | 40.06 / 56.17 / 379 | 41.30 / 57.18 / 4080 |
| Low Water VIEW on, mean / p95 / worst µs | 28.72 / 43.01 / 3841 | 29.59 / 44.26 / 2634 |
| Held VIEW on, mean / p95 / worst µs | 28.74 / 43.13 / 4085 | 29.47 / 43.89 / 4428 |

¹ The stock benchmark selects expensive kinds dynamically. The third M52a pass selected Drum at 28.42×, so the Granular result uses the two matching runs. The heavy eight-track median fell 1.0%, with ranges 43.24–44.04× and 42.50–44.26×. The VIEW-on callback mean improved by 1.50 µs. No late callbacks or REC drops in the paired runs. Stock scene logs include individual entries and before-entry times for both VIEW settings.

[M51 runs 1](../../build/base/matched1.log) · [2](../../build/base/matched2.log) · [3](../../build/base/matched3.log) · [M52a runs 1](../../build/m52a/final1.log) · [2](../../build/m52a/final2.log) · [3](../../build/m52a/final3.log)

### Inserts, scenes and stress

[Benchmark](../../tests/metal_budget.c) · [Run 1](../../build/m52a/metal1.log) · [Run 2](../../build/m52a/metal2.log) · [Run 3](../../build/m52a/metal3.log). Run `make metal-budget` on the host. The clock covers the callback with queue publication, VIEW, REC, monitor and any live key starts. Feeding capture and draining the queues happen outside the timer. Entry is the first timed block assigned to the scene. Voices count peak sequenced slots across both engines during fades, excluding live Keys.

**Per active insert**, subtracting bypass from the eight-insert X2 run and dividing by eight, centred audio costs **5.04 / 4.74 µs** per 256 frames at 220 / 240 BPM. Two distinct channels cost approximately **9.61 / 9.47 µs** per insert, including the pan change. These are 0.09–0.10 and 0.18 percentage points of one host core. The single centred insert delta is 5.24 / 4.95 µs. Two inserts add 11.59 / 10.02 µs total, three add 17.74 / 16.17 µs. Switching the cab and moving Voicing every 12 blocks with live Keys added 17.58 / 20.47 µs to the eight-channel stereo case.

X2 plays four-note chords on all eight tracks with two hits per sixteenth. Stereo pans to +20. Switch, X4 and the forced one-bar fade add Keys. X4 uses four hits per sixteenth. Sustain and sparse compare held chords to short gates. All cases recorded **zero steals, zero late blocks and zero REC drops**. The demo peaked at 21 sequenced voices. The highest new-case block was 4148 µs in I, followed by 4091 µs with three amps at 240. Peaks also exceeded 2550 µs with two and three amps at 220, and stereo and moving controls at 240. The forced fade peaked at 821 µs. The elapsed timings alone cannot establish the cause of individual spikes.

| Case | Amps | BPM | Scene | Mean µs | p95 µs | Worst µs | Entry µs | Voices |
|---|---|---|---|---|---|---|---|---|
| kit | 0 | 220 | A | 13.26 | 14.56 | 72.42 | 67.11 | 2 |
| kit | 0 | 220 | B | 12.26 | 15.47 | 218.02 | 35.53 | 2 |
| kit | 0 | 150 | C | 26.18 | 30.47 | 1359.12 | 39.89 | 7 |
| kit | 0 | 220 | D | 10.32 | 13.35 | 28.90 | 28.82 | 3 |
| kit | 0 | 220 | E | 16.75 | 18.18 | 38.61 | 37.52 | 3 |
| kit | 0 | 150 | F | 19.30 | 25.29 | 219.59 | 44.08 | 5 |
| kit | 0 | 150 | G | 8.71 | 13.36 | 28.11 | 27.98 | 2 |
| kit | 1 | 220 | H | 13.44 | 15.85 | 103.57 | 20.08 | 2 |
| kit | 1 | 220 | I | 13.12 | 15.60 | 4148.38 | 42.20 | 2 |
| kit | 1 | 220 | J | 13.10 | 15.81 | 46.91 | 46.61 | 2 |
| kit | 1 | 150 | K | 17.60 | 19.01 | 180.73 | 47.17 | 3 |
| kit | 2 | 220 | L | 85.80 | 102.87 | 457.83 | 65.77 | 21 |
| x2 | 0 | 220 | A | 92.64 | 137.90 | 408.90 | 134.78 | 32 |
| x2 | 1 | 220 | A | 97.88 | 143.70 | 398.53 | 138.99 | 32 |
| x2 | 2 | 220 | A | 104.23 | 149.55 | 3956.46 | 143.59 | 32 |
| x2 | 3 | 220 | A | 110.38 | 152.71 | 3962.80 | 149.40 | 32 |
| x2 | 8 | 220 | A | 132.95 | 176.23 | 335.19 | 170.89 | 32 |
| stereo | 8 | 220 | A | 169.55 | 212.43 | 461.01 | 223.83 | 32 |
| switch | 8 | 220 | A | 187.13 | 258.96 | 511.25 | 210.91 | 32 |
| x4 | 8 | 220 | A | 187.51 | 226.99 | 382.84 | 204.46 | 32 |
| fade | 8 | 220 | A | 303.81 | 438.22 | 670.30 | 214.36 | 64 |
| fade | 8 | 220 | B | 364.84 | 443.52 | 754.86 | 402.60 | 64 |
| sustain | 8 | 220 | A | 125.88 | 135.12 | 409.14 | 184.66 | 32 |
| sparse | 8 | 220 | A | 34.81 | 131.53 | 496.52 | 175.53 | 32 |
| x2 | 0 | 240 | A | 94.00 | 139.52 | 430.24 | 132.62 | 32 |
| x2 | 1 | 240 | A | 98.95 | 144.20 | 432.97 | 151.09 | 32 |
| x2 | 2 | 240 | A | 104.02 | 148.90 | 326.40 | 153.76 | 32 |
| x2 | 3 | 240 | A | 110.17 | 152.31 | 4091.13 | 152.40 | 32 |
| x2 | 8 | 240 | A | 131.95 | 174.29 | 340.71 | 174.65 | 32 |
| stereo | 8 | 240 | A | 169.76 | 209.97 | 3020.80 | 216.28 | 32 |
| switch | 8 | 240 | A | 190.23 | 259.28 | 3654.05 | 205.13 | 32 |
| x4 | 8 | 240 | A | 186.62 | 225.86 | 389.34 | 209.37 | 32 |
| fade | 8 | 240 | A | 309.04 | 435.18 | 702.82 | 210.33 | 64 |
| fade | 8 | 240 | B | 364.12 | 440.47 | 821.17 | 408.15 | 64 |
| sustain | 8 | 240 | A | 125.79 | 133.71 | 424.59 | 174.91 | 32 |
| sparse | 8 | 240 | A | 37.15 | 130.77 | 363.19 | 174.43 | 32 |

**Drawing.** In the dummy SDL tests at 1024×768, VIEW analysis took 11.6–13.1 µs and total frame times ranged from 217.3 to 534.4 µs across EQ, Waterfall, Scope and Orbit. Peak draw calls across the two passes were 57, 54, 86 and 378 respectively. The ordinary stopped / playing PLAY test counted 211 / 502 calls. The two previous tutorial screens each counted 245 / 256. [UI evidence](../../build/ui-final.log).

**Device decisions.** The desktop results do not certify the Brick targets of about 33% of one audio core, 2.55 ms maximum, no overruns or drops and 7–16% UI. The orchestrator has [stock](../../build/budget-aarch64) and [metal](../../build/metal-budget-aarch64) AArch64 benchmarks. Run from a directory containing the relative `app/songs` and `app/samples` trees. Measure the actual app with VIEW and REC separately. If eight inserts cost too much, the demo already keeps both guitars and leaves bass clean. At 240, reducing eight centred inserts to three saves 21.78 µs per host block, to two saves 27.93 µs. Prefer hard-panned guitar takes, shorter overlapping plate tails and cuts at the densest transitions before reconsidering fewer plate modes. Preserve the attack and oversampling. There is no automatic quality change under load.

## Persistence, memory and compatibility

- Keep versions 7/8, existing `inst` fields, model numbers, `#tf-sound`, `#tf-trim` and bank sample slots. New IDs append at 123–152. The old arpeggiator special case ends at Pluck Cascade. Simple keeps its original controls. Scoped FX Vary still affects sends. The new mix and articulation fields survive ordinary variation.
- `#tf-piece scene instrument variant amount group [detail]` follows the patch. Variant 0 means ordinary and 1–6 mean crash, bow, bell, china, splash and stack over an Open Hat fallback. Amount is Palm Mute, kick Trigger, snare Rimshot, tom Tuning or plate Brightness. Group is 0–4 for drums and 0 elsewhere. The optional final byte adds independent snare Trigger or plate Size for the expanded brief. My Sounds keeps its original 77 fields with the analogous optional `piece` before slices. The amp remains on the track.
- `#tf-amp scene track drive tightHz bass mid treble voicing presence cab attenuation` follows mix. Scene −1 denotes the base. Scene and track indices start at zero. Cab 0 is Closed and 1 is Open. A missing record is bypass. The writer omits neutral pieces and off amps. Mix capture and restore include inserts even with Previous sounds. Validation rejects invalid ranges, extra or missing fields, incompatible models, duplicates, missing patches and out-of-scope records.
- M51 [loaded, rendered and resaved KIT DEMO](../../build/compat-kit/log). The older output uses dry guitars and fallback patches. Its resave drops both new tags. Retain the original for later editing.
- The patch uses the three bytes recovered from the folder buffer, still allowing 12 characters plus NUL. Three-byte Chord values save 2448 bytes across 17 progressions. Nine bytes × eight tracks × 17 states add 1224. Song shrank from 1,088,544 to **1,087,320 bytes**. Engine is 6,994,424 bytes on this host. The UI reported a 109,824,144-byte history limit including overhead, 175,856 below the ceiling. A hundred tempo edits used 1,098,744 bytes. No additional command slot.
- Compared the base build and this engine over all nine previously shipped songs including DEMO, both fixtures and generated BRICKSYNTH 1–8. All 19 canonical resaves, 19 whole 24-bit masters with tails, 64 enabled-track stems and split-block float hashes matched. [Comparison driver](../../build/compat.c) · [Before](../../build/compat-before/log) · [After](../../build/compat-after/log). The split run varies from 1 to 257 frames. The new demo test additionally compares 256 against 19 + 237 frames through a forced fade and checks final stem values and audio across all 12 scenes.

## Verification and files

| Check | Result |
|---|---|
| [make test](../../build/test-recheck.log) and [make sanitize](../../build/sanitize-final.log) | Passed, including regeneration with byte comparison, older tutorials, Vary, arpeggios, voice limits, storage and levels. ASan and UBSan used a separate worktree-local build copy. Repeat suites reused GCC objects per flag set. |
| [make metal-test](../../build/metal-final.log) and [sanitized rerun](../../build/metal-san-final.log) | Passed including the added pitch, palm decay, MIDI bend, paired peaks and offline reference tests. |
| [make ui-test](../../build/ui-final.log) | Passed. 4894 label layers, zero collisions or overflows. Existing hashes preserved, 27 added. KIT DEMO unchanged after use. |
| [make metal-listen](../../build/listen-final.log) | Passed WAV format, frame count, signal, start-count and SHA-256 checks. |
| [./build.sh](../../build/arm.log) · [./build.sh desktop](../../build/desktop.log) · [ARM benchmarks](../../build/bench-arm.log) | Passed with zero compiler warnings. |
| [make packages](../../build/packages.log) | All three ZIP layouts, identical ARM payloads, launchers and upgrade checks passed. Highest glibc 2.29. Dependencies remain SDL2, libc and libm. ShellCheck ran from a local unpacked copy. |

### Screenshots

| Screen | Normal | Small | Square |
|---|---|---|---|
| load | [PNG](../../build/metal-load.png) | [PNG](../../build/small-metal-load.png) | [PNG](../../build/square-metal-load.png) |
| play | [PNG](../../build/metal-play.png) | [PNG](../../build/small-metal-play.png) | [PNG](../../build/square-metal-play.png) |
| model | [PNG](../../build/metal-model.png) | [PNG](../../build/small-metal-model.png) | [PNG](../../build/square-metal-model.png) |
| snare | [PNG](../../build/metal-snare.png) | [PNG](../../build/small-metal-snare.png) | [PNG](../../build/square-metal-snare.png) |
| plate | [PNG](../../build/metal-plate.png) | [PNG](../../build/small-metal-plate.png) | [PNG](../../build/square-metal-plate.png) |
| palm | [PNG](../../build/metal-palm.png) | [PNG](../../build/small-metal-palm.png) | [PNG](../../build/square-metal-palm.png) |
| amp | [PNG](../../build/metal-amp.png) | [PNG](../../build/small-metal-amp.png) | [PNG](../../build/square-metal-amp.png) |
| amp-help | [PNG](../../build/metal-amp-help.png) | [PNG](../../build/small-metal-amp-help.png) | [PNG](../../build/square-metal-amp-help.png) |
| help | [PNG](../../build/metal-help.png) | [PNG](../../build/small-metal-help.png) | [PNG](../../build/square-metal-help.png) |

### Changes by file

- `src/engine/engine.h` holds the compact song fields and DSP state. `sound.c` adds palm loss, shells, trigger and plates. `amp.c` implements the stereo insert and four settings. `engine.c` handles choking, retrigger smoothing, steal counting and insert routing. `arrangement.c` captures mix settings and preserves outgoing state.
- `src/engine/song.c` reads, validates and writes extensions. `presets.c` and `presets.h` define the new sounds and constrain arpeggiator loading.
- `src/ui/ui.h`, `editor.c` and `draw.c` cover controls, help, picker, file navigation and captions. `history.c` labels AMP edits. `my_sounds.c` persists patch controls.
- `tools/levels.c` adds role targets, dry/wet checks and the extra kit. `tools/kitdemo.c` generates `app/songs/kit-demo.tfly`. `tools/metal_listen.c` renders the listening pack. `Makefile`, `build.sh` and `tools/package.py` add builds, checks and distribution.
- `tests/metal.c`, `metal_audio.py` and `metal_budget.c` cover sound, storage, listening files and performance. `tests/arpeggiator.c`, `my_sounds.c`, `ui.c` and `screens.py` extend regression and screen coverage.
- `README.md` documents controls, song and tools. `docs/TUTORIAL.md` corrects the two previous load-list distances. [The listening guide](TF-M52a-LISTEN.md) is copied into the generated pack.

### Owner listening gate

Check whether both feet stay clear against low A on the small speaker, whether Alloy 14 tires the ear over a blast, and whether the bow, bell, splash and stack remain identifiable in the fill. Compare Tight 30/80/110, both cabs at both Voicing extremes, and the clean double with and without modulation. Choose the lead tone over strings and check the mono fold. These are subjective checks. This pass used instrumented renders only. The score and guide for the next tutorial remain deferred.
