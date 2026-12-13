<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M24 · Sticks and recorded moves

2026-12-13 · `tf-m24` · baseline `a21cd7e`

**Desktop verification passed.** All 12 comparison masters and 38 dry
stems matched the baseline. Both releases build without warnings. The
eight-track recording benchmark changed from 44.09× to 43.91× real time
on desktop, a 0.41% decrease in throughput. The handheld CPU budget and
physical controls still need a device test.

## Controls

On PLAY, select a track. **Menu + Y** opens Moves and **Y** there opens
help. Press Menu first and tap the other button within one second.
[README instructions](../../README.md#sticks-and-the-same-with-buttons)
include the axis file convention, the force on each source and the
complete editing workflow.

| Action | Stick | Regular controls |
| --- | --- | --- |
| Filter cutoff and resonance | Left X and Y | Menu + L, keep L held and move with the D-pad |
| Echo and reverb sends | Right X and Y | Menu + R, keep R held and move with the D-pad |
| Latch or release | L3 / R3 | A while holding that pad's shoulder |
| Switch FX / Steer | Menu + X | Same combo, also the first row in Moves |
| Edit a value | Circle the right stick | Left/right in Simple and the editors, A + left/right in Advanced |
| Move through lists | Left stick | D-pad |

A gold frame marks a latch. Release the shoulder or centre the stick
for a glide back. Live latches remain on their own tracks across tile
changes. Stop, device removal and focus loss clear them. R alone retains
the master sweep and L alone retains repeat. Echo X moves the track send,
keeping feedback shared and unchanged.

In Moves, **X** replaces that track's pad lane from the top, preserving
master moves and the other lanes. **Start** stops early. A pass also
ends at order wrap, scene restart, end of transport or capacity.
**Point** seeks the lane. Left/right edits values, A centres a selected
axis, and editing a held axis updates its contiguous hold. **Select + X**
clears just this lane. Save the song to persist edits. The original
Advanced FX **Select + down** starts a replacement pass for master FX
and all pad lanes.

## Implementation by file

| Files | Changes |
| --- | --- |
| `src/platform/input.c`, `input.h`, `app.c` | Raw axis and click learning, preservation across button remaps, startup centres, SDL GameController axes and clicks, existing binding priority, disconnect cleanup. The app initializes sticks at startup and after manual setup |
| `src/ui/sticks.c`, `ui.h`, `editor.c` | UI control clock, drift correction, smoothing, angle deltas, cursor repeat, pad and latch state, button chords and Moves editor. Multiple encoder detents in a tick share a final song sync |
| `src/ui/record.c`, `jobs.c` | Local Steer preference, pass completion including pad-only takes, export cleanup |
| `src/ui/draw.c`, `small.h` | Tile plots, header and hints, setup, Moves and help on both canvases. A larger key label buffer avoids a sanitizer-build format warning |
| `src/platform/queue.h` | One lock-free atomic word per track, visual snapshot feedback and single-track recording through the existing FX mailbox |
| `src/engine/engine.h`, `engine.c`, `pads.c` | Packed offsets, fixed-capacity lanes, musical tick recording and seek, live override, smoothing and transport resets |
| `src/engine/bus.c`, `arrangement.c` | Keep existing master automation during a single-lane replacement, interpolate moving sends on the normal mix path, preserve pad state for the outgoing scene |
| `src/engine/generators.c` | Apply pad values to the modulation mixer, tilt Tumbler gravity and perturb Butterfly chaos and speed |
| `src/engine/tools.c` | Scale Orrery inter-pickup intervals, change Fireflies coupling and rate, seed a three-cell cluster in Life |
| `src/engine/motion.c` | Pendulums amplitude and strike level, energy-limited Double Pendulum torque, Rain spawn drift, Swarm target and Rings rotation |
| `src/engine/song.c`, `midi_out.c`, `midi_out.h` | Tagged records, validation, optional routed CC74 and CC71, duplicate suppression and centre on release |
| `tests/sticks.c`, `tests/ui.c`, `tests/screens.py`, `Makefile` | Audio, deterministic replay, input, editing, MIDI and screenshot coverage, including sanitizer runs |
| `README.md` | Controls, mapping, recording, steering and format |

### Input and audio

The optional raw setup is **Menu → Button Setup → X**. This leaves the
owner's button wizard unchanged and avoids new prompts on stickless
devices. Four directions and two clicks write a backward-compatible
`#sticks` comment in the local map. The example `#sticks 1 -2 3 -4 9 10`
uses signed one-based axes and zero-based clicks. A can skip a click.
A mapped controller uses SDL's axis meanings. R3 retains Menu where
that is the existing fallback. The shoulder chord still latches space.

The UI samples at 60 Hz, limits catch-up after stalls, tracks small
centre changes inside a 4,096-unit dead band and rescales each half of
the axis. Both paths approach their target by 36% per UI tick. The
encoder uses the short angular difference across ±π, accumulates
0.22-radian detents, accelerates at two speed thresholds and resets near
centre. Returning to centre rearms controls after a page change.

Four signed seven-bit axes and three flags fit one 32-bit atomic word.
Continuous motion never fills the command ring. The audio thread uses
the existing 750 Hz modulation slew and per-sample filter coefficient
ramps. Steering uses the same 1/8 approach per control interval.
During scene fades the two sides use their own control-rate send gains.
Live input overrides the corresponding recorded pair independently.
There is no new allocation, lock or I/O in rendering. On x86-64 the
song is 811,752 bytes and the engine 6,668,240 bytes. The eight optional
lanes reserve 65,568 bytes per Automation instance even when empty.

### Format and compatibility

No version bump. Versions 7 and 8 accept these optional top-level comments.

- `#tf-pad track tick x y echo room flags` stores the complete resolved
  pad state. Track is 0–7. Ticks are strictly increasing per track in
  0–393215. Each axis is −63…63. Bits 0, 1 and 2 mean left latch, right
  latch and Steer. Each lane holds 1,024 changes. Capturing only changes
  keeps held passages cheap.
- `#tf-pad-cc mask` is a single optional eight-bit track mask. Routed
  tracks send brightness and resonance offsets around CC value 64.
  MIDI CC is off by default. Pitch bend is unchanged.
- Master `move` records retain their old layout. Pad recording monitors
  exactly the quantized input that replay will use, at six ticks per
  sixteenth, with audio-rate smoothing. Lanes follow the tracker order,
  shared across scenes like master automation. Each scene starts at
  tick zero. This permits replay in arrangements and offline export.
  There are no separate takes per scene letter. The live mode choice
  belongs to local settings and each point carries its own destination.

Older readers discard the new comments on save. The baseline executable
successfully rendered [a new tagged song](../../build/sticks.tfly).
No shipped song, fixture, golden, device map, launcher, wizard,
real-time scheduling request, capture-device code or prototype changed.

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed, including ASan and UBSan. Existing PCM hashes remain
  `c29d9a0b`, `d8ff59a9` and `63078316`. The new sustained-note sweep
  measured a peak adjacent-sample change of **0.003110 dry** and
  **0.006221 wet**, within the test limits of 0.02 and 0.04. The other
  dry track stayed byte-identical. These bounds describe this fixture.
- All ten steered sources changed dry audio versus neutral. A recorded
  force sequence gave identical masters and stem samples across 600
  blocks of 317 versus 113 + 204 frames per source. The 49-point FX,
  latch and steering take survived save/load and replayed identically.
  The suite also checks invalid tags, full and single-lane passes, scene
  restart across Fade, CC defaults, routing, duplicate suppression and
  recentering.
- [make ui-test](../../build/ui-final.log) and
  [make sanitize-ui](../../build/san-ui.log) passed. Tests cover raw and
  SDL virtual pads, reversed axes, centre drift, dead zone, spring-back,
  both click latches, all four directions for filter, space and steering,
  angle wrap and acceleration, and manual versus encoder edits in SOUND,
  SONG, Rhythm, FX, Source, MIDI OUT and Patch. Existing RGB goldens pass.
  Dummy SDL, fake MIDI paths and wrapped audio opens kept tests off real
  sound devices.
- [Whole-song comparison](../../build/compare.log) used the baseline
  and new desktop binaries with both factory samples, all four shipped
  songs, both fixtures and generated BRICKSYNTH 1–6 examples. SHA-256
  matched for all 12 whole masters and 38 stems. The startup demo
  remained 102,857 frames.
- [ARM build](../../build/arm.log) and [desktop build](../../build/desktop.log)
  ran `./build.sh` and `./build.sh desktop` in the cached Docker images.
  No compiler warnings. [ELF inspection](../../build/elf.log) shows
  AArch64 and x86-64 PIEs of 697,200 and 738,152 bytes respectively.
  Both require at most glibc 2.29, with only SDL2, libm and libc as
  direct dependencies.

## Desktop budget

[Three alternating runs](../../build/medians.log) of `tests/budget.c`
on a Core Ultra 9 285HX with CPUs 2 and 4, native GCC 15.2,
`-O3 -fno-math-errno -ffp-contract=off`. Values are median multiples
of real time, higher is faster. The existing workloads have neutral
pads. Recording cases had zero drops. The eight-track case retained
3,650 full blocks and 5,263 notes. Host variation overlaps the small
changes in both directions.

| 20 seconds | Before × | After × |
| --- | ---: | ---: |
| Owner as saved | 120.17 | 120.37 |
| Owner + REC | 121.52 | 121.82 |
| Owner + REC + T2 preview | 113.01 | 113.12 |
| Prism Drift | 128.54 | 128.96 |
| Worst | 60.04 | 59.70 |
| Eight tracks + REC + monitor | 44.09 | 43.91 |
| Same with 32 Granular voices | 30.45 | 30.55 |
| Full FX + Motion + Granular + REC + monitor | 28.44 | 28.46 |
| Eight stereo LOOP Stretch tracks | 163.11 | 162.59 |
| Owner CUT / FADE | 131.78 / 63.24 | 131.86 / 63.20 |
| Owner FADE with FX and ramp | 54.70 | 54.75 |

A separate [12-second dummy SDL session](../../build/live.log) used a
[local owner-song copy](../../build/live/songs/demo.tfly) with 96
points on **each** track, alternating filter and steering tracks, both
sends moving, and REC. It wrote 582,144 frames with zero drops and
zero missed callback deadlines. First-window P95 was 0.148 ms and the
maximum was 0.331 ms. Dummy pacing differs from hardware.

Drawing used `tests/draw_calls.c` with software SDL on CPU 6. Median of
three alternating runs' mean µs per playing frame, lower is faster.
[Before sample](../../build/draw-old1.log) · [After sample](../../build/draw-new1.log)

| PLAY | Before µs | After µs |
| --- | ---: | ---: |
| Tools | 667.5 | 666.4 |
| Motion | 847.1 | 844.7 |
| Owner, eight tiles | 1094.4 | 1091.1 |
| Owner, four tiles | 729.5 | 725.2 |
| SMALL Owner page 1 | 294.5 | 293.6 |
| SMALL Owner page 2 | 225.9 | 224.6 |

## Screenshots

The test creates these PNGs and the evidence logs locally under ignored
`build/` in this worktree.

| View | NORMAL | SMALL |
| --- | --- | --- |
| Raw axes | [Setup](../../build/stick-setup.png) | [Setup](../../build/small-stick-setup.png) |
| Click mapping | [L3](../../build/stick-click.png) | [L3](../../build/small-stick-click.png) |
| Filter and latched space | [XY](../../build/stick-xy.png) | [XY](../../build/small-stick-xy.png) |
| Steering | [Steer](../../build/stick-steer.png) | [Steer](../../build/small-stick-steer.png) |
| Button equivalent | [Virtual pad](../../build/stick-buttons.png) | [Virtual pad](../../build/small-stick-buttons.png) |
| Moves and CC | [Editor](../../build/stick-editor.png) | [Editor](../../build/small-stick-editor.png) |
| Help | [Controls](../../build/stick-help.png) | [Controls](../../build/small-stick-help.png) |
| Encoder | [Song](../../build/stick-knob.png) | [Song](../../build/small-stick-knob.png) |

## Open device checks

1. On a stock Brick Pro, confirm raw axis order, signs, centre drift
   after warm-up, full travel and L3/R3 indices. Check setup persistence
   after restart and compare virtual pad speed with physical travel.
2. Check shoulder ergonomics on the regular Brick, R3-as-Menu on mapped
   pads, and readable plots and help on both layouts. Listen for stepping
   at slow tempos and at high resonance. Confirm CC response on an actual
   external instrument.
3. With the same governor, core count and eight-heavy-track song as M13,
   compare idle pads, simultaneous sweeps, steering and encoder turns
   while recording. Check audio near 33% of one core, 2.55 ms peak callback,
   zero overruns and UI around 7–16%. Check scene fades and sustained
   recording for drops and thermal changes.

No handheld, real audio or MIDI hardware, private songs or ARM execution
were tested. No push or deployment was performed.
