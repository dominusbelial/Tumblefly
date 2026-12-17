<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M50 · Low Water

[Master](../../build/tutorial2.wav) · [Held Fill](../../build/tutorial2-held.wav) · [Song](../../app/songs/tutorial2.tfly) · [Walkthrough](../TUTORIAL.md#tutorial-20) · [Approved plan](../plans/TF-M50-PLAN.md)

**3:15.770 · −11.86 LUFS integrated · −1.28 dBTP · 8.94 LU range.**
Peak compressor reduction was 1.443 dB. The limiter stayed idle through
the entire release. The performed version with ten extra snare strikes
also meets every limit. Slip Angle, including its generator and captions,
is unchanged. DEMO still starts a fresh install.

**Menu → Load Song → TUTORIAL 2**, then A twice and Start. From DEMO,
Left seven times finds Low Water and eight finds Slip Angle. From 16,
Right once finds Slip Angle and twice finds Low Water. Save a copy in
an unused slot 01–16 before editing. Captions remain optional under
Menu → System. The final line points to Vary (TF-M49, merged before this landed): “Try SONG > Vary for new versions”.
Rebased by Claude onto TF-M49 (2f7e8ed) after implementation; conflicts in shared lists resolved by keeping both sides.

## Score and mix

G Dorian, MIDI 55, 12-TET at 440 Hz, 4/4, seed 5007. One pass of twelve
eight-bar letters, End Stop. E ramps from 120 to 122 BPM in four bars,
F returns to 120 in two. Every time below comes from the first rendered
frame of the new letter. I's one-bar Fade overlaps J for 96,000 frames.
E's automatic Fill brakes the last 23,607 frames of the build.
The export runs 9,204,948 music frames plus 192,000 release frames with
the usual final 200 ms fade. Metering includes that fade.

Each row resets its loudness meter. The whole-file meter runs continuously.
GR is maximum compressor reduction in dB before makeup. Limiter activity
in **every** row, including the tail and the whole file, is 0 frames,
0 ms, 0%, longest run 0, maximum reduction 0 dB.

| Section | Frame | Time | Bars | Rows | LUFS-I | Peak dBFS | dBTP | GR |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A Jetty | 0 | 0:00.000 | 1–8 | 00 | -13.33 | -5.50 | -5.11 | 0.286 |
| B Undertow | 768000 | 0:16.000 | 9–16 | 01 | -10.63 | -2.01 | -1.97 | 1.362 |
| C Sounding | 1536000 | 0:32.000 | 17–24 | 02 | -10.30 | -1.44 | -1.44 | 1.368 |
| D Wake | 2304000 | 0:48.000 | 25–32 | 03 | -10.46 | -1.60 | -1.57 | 1.354 |
| E Draw | 3072000 | 1:04.000 | 33–40 | 04→05 | -10.65 | -1.61 | -1.47 | 1.443 |
| F Float | 3830545 | 1:19.803 | 41–48 | 06 | -19.01 | -7.73 | -7.73 | 0.008 |
| G Flood | 4596948 | 1:35.770 | 49–56 | 07→08 | -10.30 | -1.74 | -1.62 | 1.354 |
| H Crosswind | 5364948 | 1:51.770 | 57–64 | 09 | -10.41 | -1.28 | -1.28 | 1.409 |
| I High water | 6132948 | 2:07.770 | 65–72 | 0A | -20.00 | -8.25 | -8.25 | 0.058 |
| J Ripple | 6900948 | 2:23.770 | 73–80 | 0B→0C | -15.74 | -4.43 | -4.42 | 0.044 |
| K Spring tide | 7668948 | 2:39.770 | 81–88 | 0D→0E | -10.45 | -1.49 | -1.28 | 1.394 |
| L Mooring | 8436948 | 2:55.770 | 89–96 | 0F | -13.47 | -5.67 | -5.19 | 0.248 |
| Release | 9204948 | 3:11.770 | – | – | -41.18 | -24.49 | -24.49 | 0.003 |
| Master | 0 | 0:00.000 | 96 | 00–0F | −11.86 | −1.28 | −1.28 | 1.443 |

**Listening guide.** Count A's four dry quarters against two hats.
In B, separate the rolling fifths from the tumbling hand drum. C's
organ lands on 01, then repeats left and right at quarter-note intervals
before the quieter 0B strike. D replaces it with two independent dips.
E adds the roll and filtered noise at 1:11.934. In F, follow the exposed
E natural of C7. In G compare the same harmony with short gates. At
1:43.770 listen for the new bass answer. In H follow the descending
bass and the displaced accents. I shifts that progression up an octave.
At J's entrance listen for the outgoing glints under the new percussion.
Try the Fill, then compare K with G at the same playback volume. K's
answer changes at 2:47.770. In L tap A on T3 on PLAY to bring back the
two written bass hits per bar. A second tap restores the dry outro.

**Track balance.** The first bounce was about −12.5 LUFS. Its snare
roll hit the limiter and H had a high intersample peak. I kept the
approved master fixed. The main changes from the starting mix were
Keel Trim +4, Drive 100, Click 26, Length 62, Tick and Air attacks
3/2 ms and lengths 80/48, and Brush Trim −6. Roll retains Gain 98,
Trim +5 and sub 28. I used 19/260/95/60 ADSR and drive 77, easing the
early bass attack under the chord. The five main velocities are
66/65/77/96/67, with 53 on the alternate upper root. The lead chord
attacks take 27 ms. Longer sustains and higher sustained-part levels
bring the quiet scenes up without changing master gain. F and I finish
within 0.02 LU of the plan. G and K are about 0.8 and 1.1 LU quieter
than the initial scene goals to preserve peak margin.

Base T1–T8 volumes are 94/82/81/79/71/65/70/52. The organ is 78 in F,
the keys 65 in H/K and 58 in I. T3 is 80 in G/K. In J the hats, pluck,
wood and noise are 75/90/90/95, Wood Trim +4. L takes Keel to 92 and
closes all sends. The per-letter values are in the generator.

**One master.** Low/Mid/High 0/+1/0 dB, Glue 0, Warmth 16, compressor
−7 dBFS at 2:1, attack/release 12/150 ms, Auto Makeup off, manual
0 dB, limiter on. K peaks at 1.394 dB reduction, a little above the
0.5–1.2 aim and below the 2 dB limit. Slip Angle holds a denser floor
at −9.01 LUFS and 4.7 LU range. The [comparison](../TUTORIAL.md#two-ways-to-finish-a-mix)
gives both complete settings. Here the contrast comes from missing
low parts, longer gates and space between events.

**Measurements.** The test weights both channels at 48 kHz, sums 400 ms
windows every 100 ms, gates at −70 LUFS and 10 LU below the surviving
mean and checks unrounded values. True peak uses original samples plus
three fractional phases of a 32-tap Blackman-windowed sinc across scene
edges. [FFmpeg ebur128 with true peak](../../build/ebur2.log) independently
measured **−11.9 LUFS, −1.3 dBTP, 9.0 LU** on the exported 24-bit WAV.
The short-term test uses 3 s windows every second, an absolute −70 LUFS
gate and a relative −20 LU gate. Calibration produced 0.00 LU on a
steady tone and 12.04 LU with a fourfold amplitude change.

| Take | Frames | Relative gate LUFS | Absolute / relative survivors | P10 | P95 | LRA |
| --- | --- | --- | --- | --- | --- | --- |
| Ordinary | 9204948 | -31.93 | 189 / 189 | -19.17 | -10.23 | 8.94 |
| Ordinary | 9396948 | -32.00 | 193 / 192 | -19.17 | -10.23 | 8.94 |
| Held | 9204948 | -31.93 | 189 / 189 | -19.17 | -10.23 | 8.94 |
| Held | 9396948 | -31.99 | 193 / 192 | -19.17 | -10.23 | 8.94 |

### Small-speaker proxy

The built-in level and kit checks passed. With the same 400 ms maximum,
volume 80, velocity 100 and no sends as tools/levels.c, edited Keel at
MIDI 60 measured −13.01 / −19.68 LUFS full / HP150 and Roll at 36
measured −8.39 / −15.13. Both clear the −24 floor. At actual pitches
Keel 58 measured −13.56 / −20.69, Roll 43 measured −6.70 / −11.72.
Across Roll's written pitches the high-passed maximums ran from −12.71
to −6.33. These are sustained solo probes. The arrangement uses
short gates, lower velocities and kick-triggered gain changes.

The table gives mono RMS dBFS at 35–90 Hz / 100–300 Hz / upper minus
lower in dB. Each complete section was folded to (L+R)/2, then passed
through two-pole high and low cuts. Filter skirts overlap.

| Letter | T1 kick | T3 bass | Master |
| --- | --- | --- | --- |
| B | -14.29 / -21.13 / -6.84 | -18.93 / -18.0 / 0.93 | -13.36 / -16.62 / -3.26 |
| C | -14.29 / -21.13 / -6.84 | -20.76 / -16.91 / 3.85 | -14.03 / -15.76 / -1.73 |
| G | -14.29 / -21.13 / -6.84 | -20.87 / -17.02 / 3.85 | -14.06 / -15.88 / -1.81 |
| K | -14.29 / -21.13 / -6.84 | -19.33 / -17.87 / 1.46 | -13.77 / -16.3 / -2.53 |

T3 has more energy in the upper band in all four sections. A Hann
projection of the first kick from 100–350 ms gives −7.24 dB at 49 Hz
and −27.64 dB at 147 Hz. The third harmonic survives the bass cut.
[Mono HP150 master](../../build/tutorial2-mono.wav) ·
[Kick](../../build/tutorial2-T1-mono.wav) · [Bass](../../build/tutorial2-T3-mono.wav).
I checked the signals numerically and reviewed the screens. I did not
audition audio through a speaker or headphones. Balance by ear and
Brick audibility remain open.

## SEQUENCE and sound coverage

Each number is a hexadecimal chain. A dot leaves the cell empty. Tools
substitute for the written reply in their scene. The first row for
each letter is its Start row. The second row in E/G/J/K advances
without recalling a scene. L uses Previous with enabled mask 07 and
mute 04. A and the base enable all eight Trackers.

| Row | Local bars | T1 | T2 | T3 | T4 | T5 | T6 | T7 | T8 |
|---|---|---|---|---|---|---|---|---|---|
| 00 | A 1–8 | 00 | 10 | . | . | . | . | . | . |
| 01 | B 1–8 | 00 | 11 | 20 | . | . | 50 | . | . |
| 02 | C 1–8 | 00 | 11 | 21 | 30 | . | 50 | . | . |
| 03 | D 1–8 | 00 | 11 | 20 | . | . | 50 | 60 | 70 |
| 04 | E 1–4 | 01 | 12 | 22 | . | . | 51 | . | . |
| 05 | E 5–8 | 02 | 13 | 23 | . | . | 51 | . | 71 |
| 06 | F 1–8 | . | . | . | 31 | . | 50 | 61 | . |
| 07 | G 1–4 | 01 | 14 | 24 | 32 | 40 | 51 | . | . |
| 08 | G 5–8 | 01 | 15 | 25 | 33 | 41 | 51 | . | . |
| 09 | H 1–8 | 00 | 16 | 26 | 34 | 42 | . | 62 | 70 |
| 0A | I 1–8 | . | . | . | 35 | . | 50 | 62 | . |
| 0B | J 1–4 | . | 17 | . | . | 40 | 51 | . | . |
| 0C | J 5–8 | . | 18 | . | . | 41 | 51 | . | 71 |
| 0D | K 1–4 | 01 | 15 | 27 | 36 | 40 | . | 63 | . |
| 0E | K 5–8 | 01 | 14 | 28 | 37 | 41 | . | 64 | . |
| 0F | L 1–8 | 00 | 10 | 29 | . | . | . | . | . |

Row mask FFFF. Chains per track 3/9/10/8/3/2/5/2. The 42 distinct
chains have 240 links to 53 phrases, including blank continuation 73.
47 phrases appear repeatedly, giving 187 links beyond first use.
Internal row advances occur at frames 3,452,840 / 4,980,948 /
7,284,948 / 8,052,948. The separate plain run played all cells and
wrapped after 9,216,000 frames at 120 BPM. See the [roll diagram and
plain-loop instructions](../TUTORIAL.md#follow-the-roll-through-the-grid).

**Dry stems** · [T1](../../build/tutorial2-T1.wav) · [T2](../../build/tutorial2-T2.wav) · [T3](../../build/tutorial2-T3.wav) · [T4](../../build/tutorial2-T4.wav) · [T5](../../build/tutorial2-T5.wav) · [T6](../../build/tutorial2-T6.wav) · [T7](../../build/tutorial2-T7.wav) · [T8](../../build/tutorial2-T8.wav)

The table lists every intended sounding part. The two chain entries
follow the two rows in order. Attacks count new, nonzero primary-engine
voices after conditions, excluding muted tracks, empty cells and old
tails. Repeats are included in attacks. RMS and peak are stereo stem
dBFS over the whole letter. Δ is the RMS dBFS of the sample-by-sample
master difference when that track is muted in a matched run. It
includes the changes to effects and sidechains. These differences
cannot be summed as track levels. The meters include overlap and
release sound within the letter. Silent tracks and L's muted T3
were checked separately after the 256-frame transition.

| Letter | Track | Row | Chain | Kind | Source | Attacks | Repeats | RMS | Peak | Δ |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A | T1 | 00 | 00 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -12.70 |
| A | T2 | 00 | 10 | Drum | Tracker | 64 | 0 | -31.06 | -12.69 | -31.00 |
| B | T1 | 01 | 00 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.15 |
| B | T2 | 01 | 11 | Drum | Tracker | 96 | 0 | -30.32 | -12.23 | -30.78 |
| B | T3 | 01 | 20 | Analog | Tracker | 40 | 0 | -14.63 | -5.41 | -15.33 |
| B | T6 | 01 | 50 | Membrane | Bouncing Ball | 56 | 0 | -34.27 | -12.52 | -34.55 |
| C | T1 | 02 | 00 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.16 |
| C | T2 | 02 | 11 | Drum | Tracker | 96 | 0 | -30.32 | -12.23 | -30.80 |
| C | T3 | 02 | 21 | Analog | Tracker | 40 | 0 | -14.61 | -5.41 | -15.15 |
| C | T4 | 02 | 30 | Organ | Tracker | 64 | 0 | -26.62 | -8.89 | -26.56 |
| C | T6 | 02 | 50 | Mallet | Rings | 24 | 0 | -29.06 | -13.31 | -29.11 |
| D | T1 | 03 | 00 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.32 |
| D | T2 | 03 | 11 | Drum | Tracker | 96 | 0 | -30.32 | -12.23 | -30.88 |
| D | T3 | 03 | 20 | Analog | Tracker | 40 | 0 | -14.63 | -5.41 | -15.41 |
| D | T6 | 03 | 50 | Sine | Pendulums | 76 | 0 | -26.38 | -7.20 | -26.71 |
| D | T7 | 03 | 60 | Ensemble | Tracker | 8 | 0 | -28.03 | -18.25 | -28.36 |
| D | T8 | 03 | 70 | Sample | Tracker | 16 | 0 | -37.11 | -10.14 | -37.35 |
| E | T1 | 04→05 | 01/02 | Drum | Tracker | 31 | 0 | -12.58 | -5.54 | -13.27 |
| E | T2 | 04→05 | 12/13 | Drum | Tracker | 89 | 6 | -29.31 | -8.52 | -29.76 |
| E | T3 | 04→05 | 22/23 | Analog | Tracker | 37 | 0 | -14.88 | -5.41 | -15.45 |
| E | T6 | 04→05 | 51/51 | Pluck | Orrery | 40 | 0 | -29.20 | -12.87 | -29.50 |
| E | T8 | 04→05 | ·/71 | Noise | Tracker | 1 | 0 | -38.39 | -20.25 | -38.49 |
| F | T4 | 06 | 31 | Organ | Tracker | 32 | 0 | -24.64 | -10.40 | -23.75 |
| F | T6 | 06 | 50 | Triangle | Rain | 91 | 0 | -31.37 | -16.44 | -30.70 |
| F | T7 | 06 | 61 | Voice | Tracker | 8 | 0 | -28.62 | -17.34 | -27.79 |
| G | T1 | 07→08 | 01/01 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.18 |
| G | T2 | 07→08 | 14/15 | Drum | Tracker | 124 | 0 | -29.64 | -7.94 | -30.12 |
| G | T3 | 07→08 | 24/25 | Analog | Tracker | 40 | 0 | -14.72 | -5.51 | -15.27 |
| G | T4 | 07→08 | 32/33 | Organ | Tracker | 64 | 0 | -26.62 | -8.89 | -26.60 |
| G | T5 | 07→08 | 40/41 | Pluck | Tracker | 15 | 0 | -32.94 | -15.81 | -32.75 |
| G | T6 | 07→08 | 51/51 | FM | Magnet Pendulum | 18 | 0 | -29.63 | -17.20 | -29.74 |
| H | T1 | 09 | 00 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.26 |
| H | T2 | 09 | 16 | Drum | Tracker | 114 | 0 | -29.88 | -8.46 | -30.42 |
| H | T3 | 09 | 26 | Analog | Tracker | 40 | 0 | -14.63 | -5.40 | -15.30 |
| H | T4 | 09 | 34 | Wavetable | Tracker | 64 | 0 | -25.14 | -8.07 | -25.45 |
| H | T5 | 09 | 42 | Pipe | Logistic Map | 32 | 0 | -31.79 | -22.57 | -32.16 |
| H | T7 | 09 | 62 | Ensemble | Tracker | 8 | 0 | -27.42 | -18.25 | -27.66 |
| H | T8 | 09 | 70 | Sample | Tracker | 16 | 0 | -37.11 | -10.14 | -37.23 |
| I | T4 | 0A | 35 | Wavetable | Tracker | 32 | 0 | -24.62 | -10.64 | -23.89 |
| I | T6 | 0A | 50 | Sine | Fireflies | 26 | 0 | -32.32 | -11.86 | -31.52 |
| I | T7 | 0A | 62 | Ensemble | Tracker | 8 | 0 | -30.41 | -21.40 | -29.66 |
| J | T2 | 0B→0C | 17/18 | Drum | Tracker | 36 | 0 | -38.13 | -9.53 | -37.71 |
| J | T5 | 0B→0C | 40/41 | Pluck | Tracker | 15 | 0 | -31.35 | -14.55 | -30.54 |
| J | T6 | 0B→0C | 51/51 | Mallet | 1D Automaton | 64 | 0 | -19.82 | -8.04 | -19.10 |
| J | T8 | 0B→0C | ·/71 | Noise | Tracker | 1 | 0 | -32.23 | -14.14 | -31.63 |
| K | T1 | 0D→0E | 01/01 | Drum | Tracker | 32 | 0 | -12.50 | -5.54 | -13.21 |
| K | T2 | 0D→0E | 15/14 | Drum | Tracker | 124 | 0 | -29.65 | -8.14 | -30.15 |
| K | T3 | 0D→0E | 27/28 | Analog | Tracker | 40 | 0 | -14.73 | -5.51 | -15.39 |
| K | T4 | 0D→0E | 36/37 | Wavetable | Tracker | 64 | 0 | -25.14 | -8.07 | -25.42 |
| K | T5 | 0D→0E | 40/41 | Pluck | Tracker | 15 | 0 | -32.93 | -15.81 | -32.75 |
| K | T7 | 0D→0E | 63/64 | Ensemble | Tracker | 8 | 0 | -27.71 | -18.26 | -27.95 |
| L | T1 | 0F | 00 | Drum | Tracker | 32 | 0 | -12.69 | -5.72 | -12.85 |
| L | T2 | 0F | 10 | Drum | Tracker | 64 | 0 | -31.06 | -12.69 | -30.98 |

### Totals and event checks

**15 kinds, 9 tools plus Tracker, 2,333 audible attacks.** Each event
counts once in each column pair. Tracker supplies the written lanes.

| Kind | Attacks | Source | Attacks |
| --- | --- | --- | --- |
| Sine | 102 | Tracker | 1906 |
| Triangle | 91 | Orrery | 40 |
| Noise | 2 | Fireflies | 26 |
| FM | 18 | Pendulums | 76 |
| Sample | 32 | Rain | 91 |
| Pluck | 85 | Rings | 24 |
| Drum | 1190 | Bouncing Ball | 56 |
| Wavetable | 160 | Logistic Map | 32 |
| Organ | 160 | 1D Automaton | 64 |
| Mallet | 88 | Magnet Pendulum | 18 |
| Ensemble | 32 |  |  |
| Voice | 8 |  |  |
| Pipe | 32 |  |  |
| Membrane | 56 |  |  |
| Analog | 277 |  |  |

- LP / HP / BP attacks were 1,442 / 889 / 2. The four kit lanes
  contributed 562 closed, 301 open, 14 rim and 26 snare attacks.
  In paired plain-grid probes, silencing the individual patch gave
  stem / master difference RMS of −37.64/−37.80, −32.14/−32.02,
  −41.27/−40.75 and −37.68/−38.02 dBFS respectively.
- T4 sounds all four written tones per strike. C/F/G alternate
  Gm7–C7–Dm7–C7, H/I/K use B♭maj7–Am7–Fmaj7–Gm7. Each slot lasts
  two bars. B/D/E/J hold Gm7. Chords are off in A/L. T4 and active
  T5/T6 replies follow chord changes. T3 and T7 keep their written
  pitches. No arp, extra harmony voices, role changes, retuning or
  performance pass. The lesson uses GATE and ordinary attacks, with
  conditional steps and rolls below.
- A/L are straight. Else song Swing is 12%, T1 0%, T2 24% with
  3 ms and 7% variation, T3 8%, T4 inherits with 2 ms and 4%.
  T2 is straight and unjittered in J. All three MODS routes were
  active on sounding notes. Synced triangle 64 steps → T3 Cutoff +12,
  sine 32 steps → T4 Pan +10, Magnet Speed → T6 Room Send +14.
- The highest audio-rate occupancy was 12 per engine in G/H.
  Rain can occupy six T6 lanes. Tracking occupied lanes and fresh
  serials found no forced replacement by a generator and the 32-voice
  pool never filled. During I → J the outgoing mask stayed 68 hex,
  Fireflies remained selected, outgoing peak was five voices and
  combined peak six. No low notes leaked into the overlap.
- C uses a quarter-note ping-pong tap, feedback 45, tone 49, Delay Out
  39. Room has Decay 43 and Reverb Out 32. In paired four-second C
  renders, removing T4's send gave 891.68 summed absolute stereo
  difference. Then removing Delay Out with only Wood sending gave
  468.13. In I removing Reverb Out gave 1,199.14. Dry stems matched
  exactly in all three probes.
- D uses T1 Note Pump on T3 at 42%, linear eighth recovery. Duck
  Trigger T8 acts on T7 at 40%, 3/240 ms. Bypassing Pump changed
  only the bass of that pair (3,044.15 summed absolute difference).
  Muting T1 left the bass identical. Bypassing dynamics changed
  only strings (315.12). Muting T8 produced the same string change
  and zero fresh duck depth. The two trigger depths were 1.000 and
  0.703. In L, T3 was silent after the cut. Unmuting it gave
  19,876.57 summed absolute stem difference in four seconds.

### Fill and release

E's X2 and X3 Up snare rolls add six repeat attacks. Its automatic
Exit Fill leaves the live flag alone. In J use **Menu + A** with
menus closed from bar 5 through the kick return. Either release
order clears Fill. The first changed PCM frame was 7,542,948
(2:37.145), 1.775 s after the second PLAY line appears on an
uninterrupted visit. The ten replacements span only bars 7 and 8.
At 0B the snare doubles Up, at 0E it triples Down.

| J take | NO_FILL rim | ON_FILL snare | Extra repeats Up / Down beyond E |
|---|---|---|---|
| Unattended | 4 | 0 | 0 / 0 |
| Held | 0 | 10 | 2 / 4 |
| Release before bar 8 | 2 | 5 | 1 / 2 |

The complete held pass measured −11.85 LUFS, −1.28 dBFS, −1.24 dBTP,
1.443 dB peak compressor reduction, zero limiter frames. J alone was
−15.72 LUFS, −4.86 dBFS, −4.76 dBTP and 0.041 dB reduction. K alone
was −10.42 LUFS, −1.47 dBFS, −1.24 dBTP and 1.388 dB reduction.
The third pass ends at K's entrance. The separate held WAV was
made with the live flag in a local render harness. The standard
export intentionally clears that flag.

## Caption script

The 24 records match the approved list byte for byte. Cards at bars
1 and 5 use printable ASCII and one separator, at most 40 characters
per line. PLAY shows each line for 3.6 seconds of available time.
VIEW shows both in the window, ARRANGE previews the selected block.
The code checks cover SOUND's All Settings, FX groups and labels,
SONG's NOW indicator and track Swing, ARRANGE rows, VIEW modes,
Menu + A and PLAY mute. The step rule names on screen are Fill and
Not Fill. Numbers after T use PLAY's one-based track numbering.

```text
#tf-caption 0 1 Welcome to Low Water! Count the kicks|T1 on PLAY, then SOUND > VOLUME
#tf-caption 0 5 Both hats share one track, T2|SOUND > VOLUME sets both together
#tf-caption 1 1 T3 bass rolls between the kicks|SOUND > ALL SETTINGS > GAIN % per sound
#tf-caption 1 5 T3 bass has a little extra weight|SOUND > TRIM adds dB after GAIN %
#tf-caption 2 1 T4 chords send out a long echo|FX > MIX > To Delay sets the T4 send
#tf-caption 2 5 Chords and wood taps share an echo|FX > MIX > Delay Out sets both echoes
#tf-caption 3 1 T3 bass dips on each kick note|FX > PUMP > Mode is set to Note
#tf-caption 3 5 T7 strings dip with the snare sound|FX > DYNAMICS > Duck Trigger is T8
#tf-caption 4 1 The beat speeds up under the plucks|ARRANGE > E > BPM Ramp
#tf-caption 4 5 New row! T2 starts a snare roll|SEQUENCE row 05 > T2 > CHAIN 13
#tf-caption 5 1 The kick and bass fall away|On VIEW find EQ and watch the left bars
#tf-caption 5 5 Soft chords hang in the break|On VIEW use Right to find SCOPE
#tf-caption 6 1 The kick cuts through the chords|Compare the beat in VIEW > SCOPE
#tf-caption 6 5 The bass rolls under the kick|VIEW > EQ shows more bass than the break
#tf-caption 7 1 The chords take a different path|SONG > Chords > A then watch NOW
#tf-caption 7 5 The hats swing against a steady kick|SONG > Rhythm > A > T2 Swing
#tf-caption 8 1 The chords float an octave higher|ARRANGE > I > Lift
#tf-caption 8 5 The chords leave a short Room tail|FX > SPACE > Reverb. Slip Angle has Hall
#tf-caption 9 1 Hats slip in as the chord fades|ARRANGE > I > Exit shows Fade
#tf-caption 9 5 T2 leaves space for your snare fill|Hold Menu + A now until the kick returns
#tf-caption 10 1 The full mix keeps its sharp attacks|FX > COMP > Reduction barely moves
#tf-caption 10 5 The kick lands with room to spare|FX > COMP > Makeup at 0 leaves headroom
#tf-caption 11 1 The bass drops out under the drums|On PLAY tap A on T3 to hear it
#tf-caption 11 5 The last hats tick between kicks|Try SONG > Vary for new versions
```

## Desktop performance

GCC 15.2, -O3 -fno-math-errno -ffp-contract=off, factory samples,
fake input, monitoring and REC. Each callback covers 256 frames at
48 kHz, a 5,333 µs deadline. The tutorial benchmark drains the rings
outside the timed callback. These are desktop measurements.
The heavy 20 s case excludes writer wait. Three runs in each group.
Before and after medians and the slowest observations follow.

Eight heavy tracks + REC + monitor ran at **45.97× → 45.78×** real time (slowest 45.04× → 44.50×), with no drops.

| Song | VIEW | Blocks | Mean µs | p95 µs | Median max µs | Worst max µs |
| --- | --- | --- | --- | --- | --- | --- |
| Slip Angle before | Off | 32285 | 37.420 | 52.125 | 392.472 | 1802.621 |
| Slip Angle before | On | 32285 | 37.541 | 52.249 | 392.549 | 418.613 |
| Slip Angle after | Off | 32285 | 37.516 | 52.202 | 400.136 | 562.802 |
| Slip Angle after | On | 32285 | 37.503 | 52.195 | 396.607 | 398.562 |
| Low Water | Off | 35957 | 26.928 | 40.107 | 329.178 | 429.560 |
| Low Water | On | 35957 | 26.889 | 40.077 | 343.990 | 374.475 |
| Low Water held | Off | 35957 | 26.931 | 40.158 | 336.178 | 351.349 |
| Low Water held | On | 35957 | 26.990 | 40.215 | 362.506 | 367.328 |

All scenes and all three runs had zero late callbacks and zero drops.
The following tables show median mean, p95 and maximum, worst observed
maximum and median time immediately before / at entry, all in µs.
The block containing an entrance belongs to the new letter. A has
no previous callback. Voice counts sample the end of each callback
and include outgoing voices. Playback finishes after 35,957 callbacks.

### Unattended · VIEW off

| Scene | Blocks | Voices | Mean | p95 | Max | Worst | Before / entry |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | 3000 | 3 | 20.730 | 22.203 | 227.632 | 329.178 | – / 31.261 |
| B | 3000 | 9 | 28.097 | 34.712 | 62.129 | 258.065 | 19.013 / 35.921 |
| C | 3000 | 9 | 29.893 | 42.510 | 54.078 | 74.004 | 21.252 / 36.199 |
| D | 3000 | 9 | 29.353 | 32.592 | 64.504 | 244.401 | 21.960 / 53.283 |
| E | 2963 | 8 | 27.402 | 31.408 | 261.589 | 429.560 | 23.639 / 44.920 |
| F | 2993 | 11 | 27.569 | 32.907 | 61.807 | 249.088 | 20.848 / 56.233 |
| G | 3000 | 12 | 32.723 | 46.046 | 90.970 | 334.382 | 14.935 / 35.193 |
| H | 3000 | 12 | 34.269 | 41.932 | 52.818 | 61.588 | 29.853 / 48.218 |
| I | 3000 | 9 | 20.932 | 23.327 | 39.368 | 322.748 | 24.890 / 39.368 |
| J | 3000 | 6 | 18.144 | 22.142 | 64.884 | 72.153 | 14.622 / 64.884 |
| K | 3000 | 11 | 33.128 | 40.877 | 281.087 | 377.573 | 19.922 / 38.671 |
| L | 3001 | 4 | 20.808 | 24.288 | 170.212 | 227.985 | 26.803 / 38.708 |

### Unattended · VIEW on

| Scene | Blocks | Voices | Mean | p95 | Max | Worst | Before / entry |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | 3000 | 3 | 20.659 | 22.209 | 237.503 | 322.030 | – / 26.435 |
| B | 3000 | 9 | 28.024 | 34.611 | 55.359 | 239.837 | 19.053 / 33.966 |
| C | 3000 | 9 | 30.078 | 42.688 | 55.722 | 374.475 | 21.287 / 36.786 |
| D | 3000 | 9 | 29.629 | 32.778 | 54.109 | 249.466 | 21.888 / 54.109 |
| E | 2963 | 8 | 27.365 | 31.402 | 54.026 | 238.105 | 23.737 / 46.303 |
| F | 2993 | 11 | 27.339 | 32.649 | 120.469 | 229.539 | 20.656 / 50.474 |
| G | 3000 | 12 | 32.706 | 45.985 | 54.483 | 343.990 | 14.978 / 35.430 |
| H | 3000 | 12 | 34.424 | 42.019 | 75.923 | 261.621 | 29.607 / 65.068 |
| I | 3000 | 9 | 20.934 | 23.406 | 43.975 | 330.255 | 25.061 / 40.346 |
| J | 3000 | 6 | 18.137 | 22.252 | 66.775 | 67.864 | 14.645 / 66.775 |
| K | 3000 | 11 | 33.122 | 40.656 | 51.089 | 253.928 | 19.687 / 39.078 |
| L | 3001 | 4 | 20.970 | 24.451 | 222.437 | 249.614 | 26.811 / 38.684 |

### Held Fill · VIEW off

| Scene | Blocks | Voices | Mean | p95 | Max | Worst | Before / entry |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | 3000 | 3 | 20.681 | 22.137 | 234.258 | 251.005 | – / 33.918 |
| B | 3000 | 9 | 28.185 | 34.854 | 258.264 | 336.178 | 19.104 / 36.340 |
| C | 3000 | 9 | 29.969 | 42.706 | 60.189 | 298.412 | 21.304 / 36.300 |
| D | 3000 | 9 | 29.428 | 32.768 | 52.968 | 65.823 | 21.814 / 52.968 |
| E | 2963 | 8 | 27.397 | 31.457 | 68.168 | 204.646 | 23.751 / 46.033 |
| F | 2993 | 11 | 27.708 | 32.851 | 256.242 | 317.780 | 20.700 / 56.895 |
| G | 3000 | 12 | 33.078 | 46.122 | 277.593 | 331.721 | 15.021 / 54.601 |
| H | 3000 | 12 | 34.340 | 42.007 | 50.923 | 58.686 | 29.676 / 48.996 |
| I | 3000 | 9 | 21.034 | 23.939 | 53.890 | 351.349 | 25.257 / 40.163 |
| J | 3000 | 6 | 18.091 | 22.203 | 66.124 | 70.038 | 14.534 / 66.124 |
| K | 3000 | 11 | 33.105 | 40.615 | 51.851 | 300.735 | 20.219 / 38.576 |
| L | 3001 | 4 | 20.576 | 24.404 | 38.658 | 238.264 | 26.666 / 37.540 |

### Held Fill · VIEW on

| Scene | Blocks | Voices | Mean | p95 | Max | Worst | Before / entry |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A | 3000 | 3 | 20.805 | 22.310 | 240.360 | 348.966 | – / 26.877 |
| B | 3000 | 9 | 28.326 | 34.887 | 360.234 | 367.328 | 19.229 / 37.413 |
| C | 3000 | 9 | 30.102 | 42.734 | 213.091 | 251.084 | 21.291 / 37.732 |
| D | 3000 | 9 | 29.460 | 32.768 | 54.492 | 226.600 | 21.939 / 54.492 |
| E | 2963 | 8 | 27.171 | 31.417 | 50.303 | 338.357 | 23.712 / 45.876 |
| F | 2993 | 11 | 27.486 | 33.054 | 233.978 | 248.877 | 20.670 / 55.642 |
| G | 3000 | 12 | 32.946 | 46.190 | 259.888 | 281.139 | 15.027 / 36.518 |
| H | 3000 | 12 | 34.585 | 42.237 | 259.290 | 362.506 | 29.818 / 48.683 |
| I | 3000 | 9 | 20.900 | 23.433 | 42.224 | 51.906 | 25.033 / 41.090 |
| J | 3000 | 6 | 18.150 | 22.265 | 69.022 | 315.990 | 14.603 / 68.961 |
| K | 3000 | 11 | 33.269 | 41.018 | 56.519 | 70.908 | 20.301 / 39.884 |
| L | 3001 | 4 | 20.575 | 24.367 | 42.267 | 111.546 | 26.772 / 37.581 |

### Drawing

Dummy SDL software rendering, 257 PLAY frames. NORMAL peaked at 256
calls and averaged 955.2 µs/frame. SMALL pages 1/2 peaked at 150 calls
and averaged 208.6/208.5 µs. The separate VIEW loops each cover 256
frames divided between window and fullscreen. Draw time below is the
total less analysis, rounded to 0.1 µs.

| Output | Mode | Peak calls | Analysis µs | Draw µs | Total µs |
| --- | --- | --- | --- | --- | --- |
| 1024x768 | EQ | 57 | 11.9 | 459.3 | 471.2 |
| 1024x768 | SCOPE | 86 | 12.9 | 512.5 | 525.4 |
| 640x480 | EQ | 55 | 11.5 | 204.2 | 215.7 |
| 640x480 | SCOPE | 84 | 12.7 | 245.0 | 257.7 |
| 720x720 | EQ | 55 | 11.5 | 244.6 | 256.1 |
| 720x720 | SCOPE | 84 | 12.8 | 307.4 | 320.2 |

## Display evidence

Reviewed 11 screens in all three layouts. NORMAL scales the new grid
name to 2× in the existing highlight. SMALL and square also needed the
selected highlight narrowed so it cleared BPM. WATERFALL removes the
spaces around the slash for this name only. The 40-character live
instruction fits. The EQ images show the low bins returning in G.
SCOPE scales its trace, so compare shape and timing.

| Screen | NORMAL | SMALL | Square |
| --- | --- | --- | --- |
| load | [PNG](../../build/caption-low-load.png) | [PNG](../../build/small-caption-low-load.png) | [PNG](../../build/square-caption-low-load.png) |
| file | [PNG](../../build/caption-low-file.png) | [PNG](../../build/small-caption-low-file.png) | [PNG](../../build/square-caption-low-file.png) |
| waterfall | [PNG](../../build/caption-low-waterfall.png) | [PNG](../../build/small-caption-low-waterfall.png) | [PNG](../../build/square-caption-low-waterfall.png) |
| play | [PNG](../../build/caption-low-play.png) | [PNG](../../build/small-caption-low-play.png) | [PNG](../../build/square-caption-low-play.png) |
| tip | [PNG](../../build/caption-low-tip.png) | [PNG](../../build/small-caption-low-tip.png) | [PNG](../../build/square-caption-low-tip.png) |
| f-eq | [PNG](../../build/caption-low-f-eq.png) | [PNG](../../build/small-caption-low-f-eq.png) | [PNG](../../build/square-caption-low-f-eq.png) |
| f-scope | [PNG](../../build/caption-low-f-scope.png) | [PNG](../../build/small-caption-low-f-scope.png) | [PNG](../../build/square-caption-low-f-scope.png) |
| g-scope | [PNG](../../build/caption-low-g-scope.png) | [PNG](../../build/small-caption-low-g-scope.png) | [PNG](../../build/square-caption-low-g-scope.png) |
| g-eq | [PNG](../../build/caption-low-g-eq.png) | [PNG](../../build/small-caption-low-g-eq.png) | [PNG](../../build/square-caption-low-g-eq.png) |
| fill | [PNG](../../build/caption-low-fill.png) | [PNG](../../build/small-caption-low-fill.png) | [PNG](../../build/square-caption-low-fill.png) |
| preview | [PNG](../../build/caption-low-preview.png) | [PNG](../../build/small-caption-low-preview.png) | [PNG](../../build/square-caption-low-preview.png) |

## Changes and compatibility

Worktree `tf-m50`, base `e443c8ef8e7b22160e96f443e5d07006213e3506`.

| Files | Change |
|---|---|
| [tools/tutorial2.c](../../tools/tutorial2.c), [app/songs/tutorial2.tfly](../../app/songs/tutorial2.tfly) | Generate one fixed score using the factory preset bank, shared song writer and existing snapshots. The distributed comments carry the sound key. Only the bundled 01.wav is needed. |
| [src/ui/ui.h](../../src/ui/ui.h), [editor.c](../../src/ui/editor.c) | Load ID 18 immediately after 17 and before Dialogue. Map to songs/tutorial2.tfly. Existing save boundary and startup paths stay in place. |
| [draw.c](../../src/ui/draw.c), [view_draw.h](../../src/ui/view_draw.h) | File label, SEQUENCE sizing and WATERFALL title. |
| [Makefile](../../Makefile), [build.sh](../../build.sh), [tools/package.py](../../tools/package.py) | Independent regeneration and render target, clean and UI fixture lists, both builds and all three package payloads. |
| [tests/tutorial2.c](../../tests/tutorial2.c) | Round trip, score, attacks and mutes, exported audio, meters, calibration, plain cycle, live takes, FX probes. |
| [tests/ui.c](../../tests/ui.c), [screens.py](../../tests/screens.py) | Adjust original load navigation, exercise the new song and add 33 RGB goldens. |
| [tests/budget.c](../../tests/budget.c), [draw_calls.c](../../tests/draw_calls.c) | Extend the tutorial capture capacity to 210 seconds plus one block. Benchmark ordinary and held playback, PLAY and VIEW. |
| [README](../../README.md), [docs/TUTORIAL.md](../TUTORIAL.md) | Load and copy paths, edit exercises, sound key, grid diagram, comparison, regeneration and benchmark inputs. |

The song uses **TUMBLEFLY 7** with existing `#tf-row`, `#tf-caption`,
`#tf-trim` and related extensions. No new records, settings, controls,
DSP, engine allocations or locks. A build predating M48 can skip the
row and caption comments and will lose the intended scene starts and
lessons. Existing files use their original readers. No changes to
platform, capture, launch, setup, device controls, proto or TF-M49.
At merge time keep both additions to any shared lists.

### Regression evidence

- I froze hashes of shipped songs, generators, fixtures and screen tests
  before editing. The original eight songs, both fixtures, old generators
  and all previous screen hashes match. The only changes to the screen
  hash list are the 33 additions. [Original file checks](../../build/final-unchanged.log).
  Slip Angle SHA-256 is
  `d62bb4671078b08d801a76ab480bc40a30b8683723e84f60d148fdb6a0a8f72b`.
- With the same bank and compiler flags, fresh engines played each old
  song, both fixtures and generated BRICKSYNTH versions 1–8 for eight
  seconds and again for the complete grid cycle or arrangement with
  tail. The concatenated float masters and eight stereo stem channels
  per song matched byte for byte, 1,806,951,384 bytes, SHA-256
  `957a2fb87c4cb8f7a78ce5c719b9a6e711bd456ab019f3b5d2501a31f1b9b65b`.
- A second comparison compiled the engine from a local archive of
  e443c8e and compared canonical saves and whole-song WAV exports
  against this worktree. **18 saves, 18 masters and 56 enabled stems**
  matched byte for byte. [Export and resave hashes](../../build/compat-wav.sha).
  Startup WAV SHA-256 is
  `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
- Low Water regenerates all 90,624 bytes. The test compares the full
  reloaded Song after a second save, then compares two full renders
  frame by frame and every exported 24-bit PCM sample on all nine
  outputs. Samples were finite, stems below unity. [WAV hashes](../../build/low-water.sha).
  The master WAV
  SHA-256 is `cfd32314dd5ab138e98f3b752acd1cfb8f158d126dfacdc431ed30dcd2d0675c`.
- [Native make test](../../build/test.log) passed with stock GCC 15.2
  commands in an isolated copy under build. This includes both tutorial
  checks and the existing rejection tests in tests/arrangement.c for
  invalid characters, widths, separators, bar IDs, duplicates and excess
  cards. The checked caption digest is the hash of the approved 24 lines.
- [Native make sanitize](../../build/san4.log) passed in full with
  ASan and UBSan, GCC 15.2, four make jobs and a local compiler wrapper
  reusing engine objects with identical flags and source hashes. The
  instrumented tutorial hook has its own build. All nine Low Water
  WAVs were byte-identical to the native optimized outputs.
- The first two host sanitizer launches ended with exit code 143. As a
  cross-check I also ran ASan/UBSan with GCC 10 in the Bullseye desktop
  image. Both tutorials passed there. The older startup PCM test at
  tests/test.c:911 then failed in that environment. The [same check
  on a clean archive of e443c8e](../../build/bull-baseline.log) reproduced
  the failure. I kept the golden intact. The native run reports
  63078316 for startup and d8ff59a9 for Prism Drift.
- [make ui-test](../../build/ui2.log) passed under dummy SDL with
  4,731 layers and zero collisions or overflows. Checks cover both
  navigation directions and wrap, confirmation and cancel, all save
  slots, saving a copy and comparing both originals, first and later
  visits, line change, expiry, busy errors, REC, Captions Off, fullscreen,
  all 24 cards on PLAY, VIEW and ARRANGE and both Fill release orders.
- [Brick build](../../build/brick.log) and [desktop build](../../build/desktop.log)
  passed without compiler warnings. Both contain identical copies of all
  nine shipped songs. The AArch64 ELF requires at most GLIBC_2.29.
  Both builds depend on libSDL2-2.0.so.0, libm.so.6 and libc.so.6.
  `python3 tools/package.py` and `python3 tests/packages.py` passed
  the TrimUI, NextUI and PortMaster archive, binary, asset and fake
  launcher checks.

## Device handoff

[Cross-built budget](../../build/budget-aarch64) from
`make budget-aarch64`. Run it in a test directory containing
`tests/fixtures/{prism-drift,owner-4tools}.tfly`, both
`app/samples/{00,01}.wav`, `app/songs/{tutorial,tutorial2}.tfly` and a
writable `build/record-fixture/`. Compare LowWater and Held for each
letter with VIEW 0/1. Check the real callback telemetry separately on
hardware during REC with monitoring, especially H and the I → J Fade.
Aim for about 33% of one audio core, max 2.55 ms, no overruns or
drops and roughly 7–16% UI. Check that J's prompt is early enough
while playing, that the ten snares come through above the mallet,
and that the unfilled version still leads into K. Check whether the
kick's upper harmonics and moving bass survive the small speaker,
whether C's echoes remain distinct and whether the F/I breaks hold
attention at a fixed volume. The Brick, physical sound devices and
owner audition were outside this run.
