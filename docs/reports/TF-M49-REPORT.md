<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M49 · Vary a song

2026-12-16 · branch `tf-m49` · baseline `e443c8e`

**Try [Slip Angle v6](../../build/variations/tutorial-v6.wav) and
[v7](../../build/variations/tutorial-v7.wav) at the break, 1:07.211.**
The first keeps the opening A minor and adds sevenths. The second
starts on C and changes D minor to D major halfway through the break.
[Ten songs and WAVs](../../build/variations/variations.md) are in
`build/variations/`. No song or device files were installed.

The 20 Medium renders measured **−10.23 to −9.90 LUFS**, against
−9.01 for the original. The highest estimated true peak was **−1.20
dBTP**, seed 7. Every expected part and all 20 instrument kinds and
19 generators sounded. Timing and listening on the Brick remain open.

## Playing and keeping a variation

Open **Menu → SONG**, press **Up** from Tempo, **A** on Vary.
Up/Down selects rows. L/R jumps eight rows. Left/Right edits.
Key and Tempo start locked, the other eight groups on, Amount Medium.
A advances the seed and previews, or previews the number just edited.
X always advances. Y opens ten lines of help. On a stopped song
preview starts playback. On a running song the initial switch and Again
wait for the next bar or arranged scene. In a held scene use Select
twice to request the version at a bar without waiting for the scene to end.

- **Select** compares the two versions at bar boundaries. **B** cancels
  the pending or audible version and restores the open song. Playback
  started by the picker stops on cancellation.
- **Keep → A** puts the last preview in the editor and creates one
  named VARY history entry. Save Song writes the chosen slot. The normal
  exit autosave still applies. Kept titles appear on VIEW and in Vary.
  The original format had slot labels, so the title uses the source
  name, e.g. `Slip Angle v17`, with a generic name for a new song.
- Choose Auto, Locked or Drums on each track. Drums explicitly treats
  pitched engines as percussion. Locking a track also locks any linked
  phrase and patch shared with another track. Song-wide key, tempo,
  progression and master processing can still affect the result.
- **Group Seeds → A** opens separate fields below the track list.
  Set the main seed to 17 and Sounds to 42 to hear the groove from 17
  with the patches from 42. Edits to the main number leave explicit
  overrides alone. Return a field to the main number to link it again.
- **From Original + Seed → A** uses the displayed settings and finds
  the matching canonical base in memory or in the built-in and numbered
  files. It checks the order and track layout before a live rebuild.
  A missing original gives an explanation. A seed cannot reconstruct
  a missing starting song or supply its sample files.

## Implementation by file

| Files | Change |
|---|---|
| `src/engine/engine.h`, `vary.c` | Public five-argument `song_vary` and extended `song_variation` for masks, overrides and title. Unsigned 32-bit streams keyed by group and object. A disabled group or locked track consumes no randomness belonging to any other object. |
| `src/engine/song.c` | Shared canonical writer for Save and the in-memory hash. Validated optional recipe, no format bump. |
| `src/platform/queue.h`, `src/engine/engine.c`, `arrangement.c` | The editor enqueues a complete image. Audio owns one staging slot. A new request replaces a pending one. The render clock applies it before notes at the boundary. A scene fade first preserves outgoing voices and links. Previous follows the sounding predecessor. No file access, randomization, allocations or locks in the callback. |
| `src/ui/ui.h`, `editor.c`, `simple.c`, `jobs.c` | SONG row and picker state, input, comparison, clean-up, original lookup and commit through the existing undo journal. The journal's canonical image is the comparison source, independent of the current scene overlay. Takes and exports must finish first. Markov input is ignored while comparing. |
| `src/ui/draw.c`, `view_draw.h` | Eight-row SONG window with Vary below MIDI Out, scrolling picker, status, two hint rows, help and kept title. |
| `tools/vary.c`, `tools/variations.sh`, `Makefile` | Same engine for CLI and batch, WAV export, FFmpeg EBU R128 and true peak, changed groups checked individually, listening sheet, `make vary`, `vary-test` and `vary-gates`. |
| `tests/vary.c`, `tutorial.c`, `ui.c`, `screens.py` | Structure, group ownership, masks, music, round trips, full render coverage, controller and clock tests, 18 new RGB goldens. |
| `README.md` | [Vary a song](../../README.md#vary-a-song), batch instructions and file fields. |

### Files and reproducibility

One optional `#tf-vary` line before `end` holds unsigned decimal main seed,
groups, amount (0–2), locks, forced drums, override mask, base hash, ten
individual seeds in the order below and an ASCII title. The base hash
is FNV-1a over the canonical saved musical records, excluding the recipe,
title, free comments and external PCM. It avoids native struct padding
and floating-point representations. The first track and first group are
bit zero. UI numbers wrap at 10,000. The CLI accepts uint32 seeds including
zero. Existing v7/v8 writers omit the line for unvaried songs. Older readers
skip it. The engine's own generator seed, sample assignments and tuning
remain part of the base.

## Ranges and constraints

Numbers separated by slashes are Small, Medium and Wild. All edits
clamp to the song reader's legal ranges. The size multiplier is 1/2/4.

| Group | Changes |
|---|---|
| Key | ±2/3/5 semitones. Major, Lydian and Mixolydian form one family. Minor, Dorian, Phrygian, harmonic, melodic and Hungarian minor form another. Other modes keep their scale until Wild, which can cross families. Degree tunings retain the tuning. Pitched notes transpose and snap, previously chromatic notes transpose literally. |
| Tempo | One shared offset up to ±6/9/12 BPM for the base, scenes and unlocked tempo commands. Intersect all 40–300 BPM limits. Preserve ramp lengths and relative targets. |
| Groove | Nonzero levels ±4/8/16, swing ±3/6/12, timing ±1/2/4, velocity feel ±2/4/8 points. Swap intact hits and their step rules by up to 1/2/4 steps, including soft ghosts. Keep beat positions, effects, note-offs and nominal hit and ratchet counts. In eighth-note meters reserve every even step. |
| Notes | Up to 1/2/4 scale degrees within each lane's register, bounded by adjacent notes. Preserve direction, endpoints of the range, repeated pitches and deliberately chromatic notes. One pass per phrase. The existing follow logic resolves each actual visit against its current chord. |
| Chords | Quality colour, sus2/4, seventh and relative substitutions. Medium adds parallel major/minor. Wild can replace a pair by ii7–V7. Slot and bar counts stay fixed. |
| Sounds | Two kind-specific fields plus cutoff, below. TRIM compensates estimated loudness within −12 to +24 dB. |
| Tools | Typically one unit plus 1/24, 2/24 or 4/24 of the legal span. Ring rotation ±1/2/4 modulo length, accent and arpeggiator gate ±5/10/20. |
| Mods | Rate, sync period and signed depth ±12.5/25/50%, rounded down. Limit sync shortening to keep frequency within +50%. Shape advances 1/2/4 choices at most. Routes and targets remain. Locked targets also freeze their driving LFO. |
| FX | Delay division ±1/2/4 or free ±25/50/100 ms. Feedback, nonzero sends and pump depth ±3/6/12. Room decay and hall size ±4/8/16. Filter and warmth ±2/4/8. Positive high EQ backs off by up to 2/3/5 dB to leave transient room. Ping-pong feedback is capped at 94%, ordinary at 95%. Limiter and compressor settings stay fixed. |
| Moves | Performance and stick points shift ±1/2/4 whole steps. Preserve sub-step offsets, ordering, gesture data and time zero. Reject bar crossings in any scene meter. Mute/solo boundaries affecting locked tracks stay fixed. |

### Sound response and cost

Every kind also gets roughly ±5/10/20% cutoff. The two other fields
below use ±3/5/10 points unless noted. Decay uses ±10/20/40 ms capped
at a quarter of its current value. Chip Crush uses ±1/1/2.

| Kind | Fields | Kind | Fields |
|---|---|---|---|
| Sine | Resonance, decay | Pulse | Width, resonance |
| Saw | Resonance, decay | Triangle | Resonance, decay |
| Noise | Resonance, decay | FM | Index, resonance |
| Sample | Resonance, decay | Pluck | Brightness, pick |
| Drum | Click, body | Wavetable | Position, resonance |
| Supersaw | Detune, saw mix | Organ | Second and third drawbars |
| Mallet | Hardness, ring | Granular | Position, spray |
| Ensemble | Spread, bite | Voice | Air, vowel |
| Pipe | Breath, overblow | Membrane | Tension, strike |
| Analog | Sub level, saturation | Chip | Crush, resonance |

The response table uses M48a's 400 ms stereo K-weighted maximum with
50 ms hops. I probed C4 at velocity 100, track volume 80, cutoff 2600,
resonance 30, 0.8 s hold and factory sample 01 for sample kinds.
The table stores measured changes in hundredths of a LU over two-sided
parameter spans. Integer interpolation and nearest whole dB correction
(up to 2 dB) keep generation independent of a particular bank, libm
or render thread. A compressor with makeup or Auto gets another 1/2/2 dB
of headroom and hats another 1 dB in that mix. The first renders had
intersample peaks above −1 dBTP even with sample peaks below −1 dBFS.
Transient headroom and reducing boosted treble addressed that issue
without moving the limiter ceiling. This is a local estimate. Extreme
resonances and user PCM can differ from the probe. The 20-seed gate
applies to Slip Angle and the default groups.

Cost controls stay at or below the input values. Grain density and size,
unison, choir size, source populations, twin switches, voice caps,
arpeggiator rate, pickup and ring counts, sample fit and filter type
stay fixed. Modulation of grain density cannot deepen. Life and Automaton
may slow their update grids. The existing six voices per track, 32 global
voices and three grains per voice remain the runtime limits. The cost
class is based on those bounds. Actual trigger and overlap counts depend
on the musical result.

| Tool | Fields | Tool | Fields |
|---|---|---|---|
| Tumbler | Spin, gravity | Butterfly | Chaos, speed |
| Orrery | Eccentricity, swing | Fireflies | Coupling, spread |
| Life | Generation period, fill | Pendulums | Amplitude, damping |
| Double | Arm ratio, start angle | Rain | Ripple speed, damping |
| Swarm | Cohesion, speed | Rings | Rotation, accent |
| Loop | Fade, nonzero chance | Bouncing Ball | Restitution, floor tilt |
| Logistic | Map parameter, threshold | Automaton | Nonzero rule, cell rate |
| Spring Chain | Tension, probe | Magnet | Pull, drag |
| Sandpile | Drop position, pitched mapping | Predator-Prey | Birth rate, balance |
| Markov | Temperature, nonzero playback density | Active arp | Gate |

Markov observations, chord degrees and generator pitch ranges are already
root-relative. Changing their stored offsets during a key change would
transpose them twice. Slices and percussion keep their note addresses.
The shared grid has one written key context, so cross-scene reuse keeps
one written variation and relies on live Lift and Follow. A constant
phrase or a line with no legal room between neighbours may stay unchanged.
A shared slot that acts as percussion or a slice in any scene is
conservatively protected from repitching. Silent sends and unused
pristine instrument storage stay untouched.

## Ten Medium versions

Command run from the root was `tools/variations.sh app/songs/tutorial.tfly 10 1`.
The [summary lines](../../build/batch.log) and [listening sheet](../../build/variations/variations.md)
use FFmpeg EBU R128 on the exported 48 kHz, 24-bit WAVs. Each row changed
all eight default groups, including Groove, Notes, Chords,
Sounds, Tools, Mods, FX and Moves. Key and Tempo remained locked.
CPU is process time for offline export as a percentage of the audio
duration on this host.

| Seed / WAV | Key | BPM | LUFS | dBTP | CPU | Changed |
|---|---|---:|---:|---:|---:|---|
| [1](../../build/variations/tutorial-v1.wav) | A minor | 128 | -10.1 | -2.2 | 1.20% | All eight |
| [2](../../build/variations/tutorial-v2.wav) | A minor | 128 | -10.0 | -2.0 | 1.17% | All eight |
| [3](../../build/variations/tutorial-v3.wav) | A minor | 128 | -9.9 | -2.0 | 1.20% | All eight |
| [4](../../build/variations/tutorial-v4.wav) | A minor | 128 | -10.1 | -2.0 | 1.19% | All eight |
| [5](../../build/variations/tutorial-v5.wav) | A minor | 128 | -10.1 | -1.9 | 1.22% | All eight |
| [6](../../build/variations/tutorial-v6.wav) | A minor | 128 | -10.1 | -2.4 | 1.16% | All eight |
| [7](../../build/variations/tutorial-v7.wav) | A minor | 128 | -10.2 | -1.2 | 1.19% | All eight |
| [8](../../build/variations/tutorial-v8.wav) | A minor | 128 | -10.0 | -2.1 | 1.16% | All eight |
| [9](../../build/variations/tutorial-v9.wav) | A minor | 128 | -10.0 | -2.2 | 1.14% | All eight |
| [10](../../build/variations/tutorial-v10.wav) | A minor | 128 | -10.2 | -2.2 | 1.16% | All eight |

### Listening notes

These are time-coded listening cues from the actual scores, measured
audio and stem tests. I could not audition through speakers or headphones.

- **0:00, v6** has the later-pass rim on step 03 instead of 05.
  Compare the second bar with v1. The downbeat kicks are still on the
  grid. Check the space between the soft hat and the rim on the Brick.
- **0:22.5, v1 and v9** start the bass phrase on G and B respectively.
  The original starts on A. Both reach E and return to G before the
  note-off. Listen for how the first bass pickup fits the kick.
- **1:07.211, v6** gives Am7, F, Dm7, Esus4. **v7** gives C, Dm, D,
  G. Each change takes two bars. Compare that D minor to D major change
  against the pipe. The first 14.9 s of F meter at −14.8 LUFS on both,
  against −12.9 on the original. Check whether the pad still carries
  through the reverb.
- **1:37.182, H** measures −9.2 LUFS over its first 14.9 s on both
  v6 and v7. Later in H, v7 moves the throw to step 182 and the tape
  stop to 250. v6 has the throw at 185 and the stop at 251. Compare
  the length of the echoes before the exposed chord in I.

## Verification

| Check | Result |
|---|---|
| [make test](../../build/test-final.log) | Passed. Includes 8 bundled songs and 2 fixtures × 50 seeds × 3 amounts, per-group field isolation, all eight track locks, explicit drums, per-group mixing, range and scale checks, exact repeated saves and metadata round trips. |
| [make sanitize](../../build/sanitize.log) | ASan and UBSan passed in an isolated copy under `build/san`. [Final test additions](../../build/san-final.log) also passed with the same flags. The final test runs reused identical engine objects via a local GCC wrapper. |
| [make ui-test](../../build/ui-final.log) | Passed in the desktop container. 4,486 checked layers, zero overlaps or overflows, all previous goldens unchanged. Dummy SDL, virtual pad and fake MIDI tests cover A, X, individual seeds, locks, B, a live bar boundary, A/B during ARRANGE, next scene, Keep, undo, redo and finding the original after dropping its cached copy. |
| [Tutorial coverage](../../tests/tutorial.c) | Ran the 20 seed cases from `make vary-gates` in parallel. All passed. [Seed 7 trace](../../build/gate-7.log) includes actual triggers, finite stems, part energy, filters, tools, roles, arps, all routes, automation, Fill, tempo, Hall/Room/dry and pump, pad, delay and gesture bypass comparisons. Integrated loudness uses the M48 BS.1770 meter. True peak uses its 4× windowed-sinc estimate. |
| [ARM comparison](../../build/arm-check.log) | 30 identical native and AArch64 saves. All ten inputs and three amounts, seed 4294967295, all groups, T1 and T3 locked, Groove 17 and Sounds 42. Used the Bullseye cross compiler with Cortex-A53 and an unpacked QEMU user binary under build, no system install. |
| [Old saves](../../build/round.log) and [renders](../../build/compat.log) | Compared against e443c8e. Canonical saves matched on eight songs, two fixtures including BRICKSYNTH 3, and a BRICKSYNTH 1 case. Whole 24-bit WAVs matched for all eleven plus tutorial-v1 read by both builds. 12 masters and 57 dry stems were byte-identical. |
| [Brick build](../../build/brick.log) and [desktop build](../../build/desktop.log) | `./build.sh` and `./build.sh desktop` passed without warnings. [ELF inspection](../../build/releases.log) shows PIE AArch64 (1,114,392 bytes) and x86-64 (1,180,904 bytes), both GLIBC 2.29 maximum and only SDL2, libm and libc direct dependencies. |

### Desktop cost

Same native GCC release flags and 256-frame, 48 kHz workload in
[before](../../build/before.log) and [after](../../build/after.log)
runs of `tests/budget.c`. The after column is the standalone run.

| Workload | Before | After |
|---|---:|---:|
| Owner, four tools | 115.79× | 114.34× |
| Eight heavy tracks + REC + monitor | 46.29× | 45.75× |
| Full FX + Motion + Granular 32 + REC | 27.51× | 27.59× |
| Eight tracks + REC + monitor + VIEW, first on pass, mean / max | 114.472 µs / 0.446 ms | 114.569 µs / 0.134 ms |
| Slip Angle VIEW off, mean / p95 / max µs | 37.414 / 52.049 / 406.567 | 37.540 / 52.504 / 407.474 |
| Slip Angle VIEW on, mean / p95 / max µs | 37.527 / 52.242 / 413.077 | 37.546 / 52.611 / 390.090 |

No late callbacks or drops in those runs. A concurrent suite run reached
3.826 ms on the original tutorial with VIEW. A [separate benchmark](../../build/var-budget.log)
used the same tutorial callback harness on seeds 1–20, VIEW off and on,
with capture and REC simulation. Across 40 passes, mean block times
were 36.880–37.353 µs. The single longest block was 4.514 ms.
Zero missed 5.333 ms deadlines and zero drops. Desktop maxima are
sensitive to scheduling. These results do not certify the handheld's
2.55 ms target. A Song image is 1,086,560 bytes on desktop. One extra
image in the audio queue and up to two in the editor keep previews
separate from ordinary undo history.

### Screenshots

| Screen | NORMAL | SMALL | Square |
|---|---|---|---|
| Row | [1024×768](../../build/vary-row.png) | [640×480](../../build/small-vary-row.png) | [720×720](../../build/square-vary-row.png) |
| Panel | [1024×768](../../build/vary-panel.png) | [640×480](../../build/small-vary-panel.png) | [720×720](../../build/square-vary-panel.png) |
| Help | [1024×768](../../build/vary-help.png) | [640×480](../../build/small-vary-help.png) | [720×720](../../build/square-vary-help.png) |
| Tracks | [1024×768](../../build/vary-tracks.png) | [640×480](../../build/small-vary-tracks.png) | [720×720](../../build/square-vary-tracks.png) |
| Seeds | [1024×768](../../build/vary-seeds.png) | [640×480](../../build/small-vary-seeds.png) | [720×720](../../build/square-vary-seeds.png) |
| Queued | [1024×768](../../build/vary-queued.png) | [640×480](../../build/small-vary-queued.png) | [720×720](../../build/square-vary-queued.png) |

### Handheld follow-up

1. Measure callback maxima while rapidly queuing X, comparing through
   a fade, and keeping a version with REC and VIEW active. Check for
   clicks, missed downbeats and any extra scene-entry cost.
2. Compare v6 and v7 at matched levels on the internal speaker. Is the
   low bass clear, and does the first drop recover enough level after F?
3. Check held-direction seed editing, the scroll position on the group
   seed rows, and whether the queued status is readable at normal distance.

No device connection or physical audio input was used. The tutorial
files, parallel worktree and platform setup and capture paths were left
alone.
