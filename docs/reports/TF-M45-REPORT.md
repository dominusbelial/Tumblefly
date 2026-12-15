<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M45 · VIEW

2026-12-15 · Worktree and branch `tf-m45` · Baseline `856209e`

Tap **L** on PLAY to watch the final stereo output. VIEW has four
read-only modes, fullscreen and live input monitoring. The desktop
comparison matched **25 masters and 69 dry stems byte for byte** on
each of two runtimes. The slowest measured VIEW mode averaged **467 µs
per frame** on desktop. The Brick still needs a hardware run.

## Screenshots

The columns are NORMAL 1024×768, SMALL 640×480 and square 720×720.
Square AUTO uses the shared centred SMALL canvas. The sheets preserve
the native output pixels. Each mode shows the same synthetic stereo
history at bar 3, beat 1.

![EQ, WATERFALL, SCOPE and ORBIT with status and controls](TF-M45-modes.png)

![Fullscreen EQ, WATERFALL, SCOPE and ORBIT with the music readout](TF-M45-fullscreen.png)

![Idle prompt and Menu with VIEW selected at all three sizes](TF-M45-idle-menu.png)

[Normal help](../../build/help-view.png) · [Small help](../../build/small-help-view.png)

## Playing and watching

- The existing circular tab order now ends in MODS, FX, VIEW. L from
  PLAY goes to VIEW. R from VIEW wraps to PLAY. B also returns to PLAY.
  In Menu → Pages the eleven-row window scrolls near the end to reveal
  VIEW below FX. Select + Left/Right keeps its existing behaviour.
- Start plays or stops. Left/Right cycles the picture. X toggles
  fullscreen, retaining song or slot, transport, BPM, bar.beat, chord,
  scene and key/scale. Another button briefly restores the controls for
  2.4 seconds, except for X, Start and Left/Right. A is a convenient
  way to peek without changing anything. Y opens ten rows of help.
- The selected track keeps both performance sticks, latches, Menu + X
  for FX/STEER, Menu + Y for Moves and Menu + L/R for virtual sticks.
  The shared Menu shortcuts for click, tap tempo, undo, redo, Fill and
  jam recording remain available. No cursor or editing rows are drawn.
- In normal view the shared header retains recording and looper badge
  priority, CPU and callback telemetry, the scene and chord line and
  stick mode. If NEXT occupies the chord slot, the chord moves beside
  bar.beat. The footer reserves the message band above two hint rows.
- The only saved choice is `view_mode` in `settings.cfg`, with EQ as
  the default when absent or invalid. Fullscreen resets on entry.
  The readout follows successful saves and loads independently of the
  file picker. At launch it distinguishes DEMO from AUTOSAVE.

## Signal and rendering

The callback copies the final interleaved output after master FX,
monitor mixing, the looper and click handling. This includes monitored
mic, USB and line input even while stopped. No second capture reader
competes with the monitor. The tap is downstream of recording and does
not change what goes into a jam or an export.

An atomic flag enables the tap only on an unobscured, active VIEW.
The audio writer reserves space in a fixed 8,192-frame stereo ring,
copies at most two contiguous spans and publishes the head with release
ordering. The UI acquires the head, keeps the latest 2,048 frames and
releases the tail. A full ring drops incoming visual blocks. The writer
never waits or overwrites unread storage. The tap adds no allocation,
mutex, syscall or clock read. Hidden and idle views do no FFT work.
Playback, count-in, monitor, loop activity or live track peaks wake the
picture. After the peaks settle, the existing 250 ms idle interval
animates the floor and PRESS START.

The UI runs one radix-2 FFT per new active frame at the existing
roughly 30 fps cap. The 2,048-sample periodic Hann window covers
42.7 ms at 48 kHz. Packing L and R into the real and imaginary parts
and adding the powers of opposite bins preserves anti-phase material.
A full-scale stereo sine centred on a bin reads 0 dB. The display
floor is −72 dB. Narrow bands interpolate between FFT bins. Wide bands
retain the strongest line. The 23.44 Hz bin spacing limits bass
resolution, so the lowest columns are correlated.

- **EQ** uses 28 third-octave centres, 31.25 Hz to 16 kHz inclusive.
  Attack and release are exponential. Caps hold for 320 ms and then
  accelerate down. The reflection compresses and dims the lit rows.
  The gradient runs from the first enabled track at the bass end to
  the last at the treble end. Existing peak meters brighten each stop
  without per-track transforms or assumptions about instrument roles.
- **WATERFALL** retains 144 rows of 217 log-frequency samples. Newest
  sound enters at the bottom. Both EQ and WATERFALL use one reusable
  SDL streaming texture. EQ draws its gaps and caps in two batches.
- **SCOPE** triggers near a rising mid-channel crossing and shows five
  fading traces. The left panel plots L and R. The right panel uses
  horizontal (R−L)/2 and vertical (L+R)/2 with common gain.
- **ORBIT** mirrors the spectrum around a central light. Each enabled
  track has a moving point and trail on a ring in its PLAY colour.
  Peak level changes radius and brightness. All four modes take their
  pulse from the transport's tempo clock and meter, with a stronger
  downbeat. Bar count follows the current scene.

## Changes by file

| File | Change |
| --- | --- |
| `src/platform/view_tap.h`, `src/platform/queue.h` | Stereo SPSC buffer, post-mix copy and snapshot tempo clock. |
| `src/main.c`, `src/platform/app.h`, `src/platform/app.c` | Pass startup file identity, wake for monitored sound and analyse once per drawn VIEW frame. |
| `src/ui/view.h`, `src/ui/view.c` | Fixed analysis state, FFT, dB levels, envelopes, peak caps, spectrogram history and stereo traces. |
| `src/ui/ui.h`, `src/ui/editor.c`, `src/ui/sticks.c` | Tab, controls, file identity, visibility, timing, fullscreen reveal and performance routing. |
| `src/ui/record.c` | Validate, load and save the mode preference. |
| `src/ui/draw.c`, `src/ui/view_draw.h` | Menu, strip, status, help, hints, music overlay, all modes and idle drawing. |
| `Makefile`, `tests/view.c`, `tests/looper.c` | Signal and ring tests, plus guarded live callbacks and exact copy checks. |
| `tests/budget.c`, `tests/draw_calls.c` | Paired callback timing, float comparisons and per-mode draw/analysis budgets. |
| `tests/ui.c`, `tests/screens.py` | Controls, monitored input, geometry, fixed-clock captures, native PNGs and RGB hashes. |
| `README.md`, `docs/reports/TF-M45-*.png` | Playing guide and three contact sheets. |

## Verification and compatibility

No engine, song format, sample, factory song or export code changed.
The setup wizard, launcher, mappings, realtime scheduling and default
capture-device handling are untouched.

| Check | Desktop result |
| --- | --- |
| [make test](../../build/test.log) | Passed, including startup PCM `63078316`, signal tests, guarded callbacks, exports and budget. |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan. |
| [make ui-test](../../build/ui.log) | Passed. 4,294 label layers, zero collisions or overflows. All 123 RGB checks passed. |
| [make sanitize-ui](../../build/sanitize-ui.log) | Passed under ASan and UBSan with the same geometry and image checks. |
| [./build.sh](../../build/arm.log) | AArch64 PIE, 1,067,416 bytes, zero warnings. |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 1,134,776 bytes, zero warnings. |
| [ELF inspection](../../build/elf.log) | Both applications top out at GLIBC_2.29 and depend directly on SDL2, libm and libc only. |
| [make budget-aarch64](../../build/arm-budget.log) | Built the ARM benchmark, GLIBC_2.29. |
| `git diff --check` | Passed. |

Engine suites used native GCC 15.2.0. UI suites used the desktop
container with dummy SDL drivers, virtual pads, fake capture, wrappers,
PTYs and loopback. Engine objects were reused via `ENGINE` with matching
compiler and flags for each suite. Both release builds compiled from
source. The signal tests cover stepped sines across all centres, seeded
pink noise, silence, peak hold and acceleration, and in-phase and
opposite-phase orientation. Ring checks cover counter wrap, split copies,
a stalled consumer, full-buffer rejection and recovery. The looper
harness wraps heap and pthread mutex calls around actual rendering with
the tap enabled and checks every tapped float against the output.

The UI tests feed a synthetic stereo signal with a fixed clock, exercise
both mode directions, persistence, downbeats, queued scenes, fullscreen
and temporary reveal, stick mode, Fill, menu, help, tab wrap and back.
They also feed the stopped monitor through capture and the actual mix.
The M43 crowded-header and M44 hint/help walks include VIEW.

### Audio comparison

Each runtime compared complete WAV files and SHA-256 manifests for
`--whole --stems`. The 25 inputs were seven shipped songs, both fixtures,
eight generated one-note BRICKSYNTH songs covering versions 1–8 and
the test songs rolls, old-pads, mixed-pads, pass, sticks, arpeg, pump and
clip. All 94 files matched within each runtime. The demo has 102,857
frames. Its existing runtime-dependent hash difference is unchanged.

| Runtime | Demo SHA-256 before and after | Manifests |
| --- | --- | --- |
| Desktop container | `f36c9a9360493f6c5016e8120517dabfab444c06feaf1bee4845c7506abaf722` | [Before](../../build/before.sha) · [After](../../build/desktop.sha) |
| Host | `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342` | [Before](../../build/host-old.sha) · [After](../../build/host-new.sha) |

### Golden changes

Added 24 checks across NORMAL and SMALL for the tab, help, menu, idle
and all four modes with controls visible and hidden. These seven existing
captures alone changed. Hashes are RGB SHA-256 prefixes.

| Image | Previous | Current | Reason |
| --- | --- | --- | --- |
| tab-chain | `ab35c82747` | `dcacfbc938` | The right arrow now indicates VIEW beyond FX. |
| tab-phrase | `bc897f1ed0` | `3c60e87126` | The last seven tabs now end with VIEW. |
| tab-mods | `2cc59ae312` | `e0e099efc5` | The last seven tabs now end with VIEW. |
| tab-fx | `d57d149706` | `c80d8d590e` | The last seven tabs now end with VIEW. |
| small-tab-phrase | `639a3a4796` | `6f783dd6d9` | The right arrow now indicates VIEW beyond FX. |
| small-tab-mods | `57b27e180d` | `7aa99f029a` | The last five tabs now end with VIEW. |
| small-tab-fx | `4c74be72b7` | `21b39b21f1` | The last five tabs now end with VIEW. |

## Desktop performance

Intel Core Ultra 9 285HX, GCC 15.2.0, `-O3 -fno-math-errno
-ffp-contract=off`. The [original benchmark](../../build/before.log)
and [final test run](../../build/test.log) each rendered 20 seconds
per workload. To check host variation I repeated them side by side
with isolated files, then swapped CPUs. The last two columns average
[baseline CPU 2](../../build/prior-2.log) and [CPU 4](../../build/prior-4.log),
and [final CPU 2](../../build/final-2.log) and [CPU 4](../../build/final-4.log).
Values are multiples of realtime. Higher is faster.

| Engine workload | Before | After | Pinned before | Pinned after |
| --- | ---: | ---: | ---: | ---: |
| Prism Drift, benchmark “demo” | 135.60 | 134.93 | 134.60 | 134.95 |
| Owner, four tools | 115.50 | 116.59 | 117.60 | 118.11 |
| Eight heavy tracks + REC + monitor | 46.96 | 45.73 | 45.24 | 45.03 |
| Same plus eight live layers | 46.41 | 43.97 | 44.35 | 44.21 |
| Full FX + Motion + 32 Granular voices + REC | 27.71 | 27.24 | 26.47 | — |
| Full FX + Dialogue + 32 Granular voices + REC | 28.81 | 28.44 | 27.16 | 27.21 |
| Owner arrangement FADE + FX + ramp | 55.18 | 54.17 | 53.48 | 54.27 |

One pinned Motion run selected Drum as the most expensive voice, so
I omitted that mixed average. The engine workloads bypass the tap.
The pinned eight-track case varied by about 0.5% between builds.
All benchmark recording workloads reported zero drops.

### Callback cost with VIEW off and on

The new `tests/budget.c` case times the actual `render_block` portion of
the callback, including command polling, eight-track mixing, monitoring,
jam copies, the tap and snapshot publication. It runs 1,875 blocks of
256 stereo frames per trial in off/on/on/off order. Outside the timer,
the harness drains the recording and snapshot queues, consumes the tap
every six blocks and compares every output float with the first pass.
The timer excludes SDL device overhead, callback telemetry and disk I/O.

| Series | Off µs/block | On µs/block | Off max ms | On max ms | Late / drops |
| --- | ---: | ---: | ---: | ---: | ---: |
| Test run | 114.658 | 113.479 | 0.465 | 0.451 | 0 / 0 |
| Four trials per setting across CPUs 2 and 4 | 114.859 | 114.412 | 0.371 | 0.339 | 0 / 0 |

The small difference falls within run-to-run variation. These desktop
measurements show no measurable extra cost from the tap. An additional
[11-second dummy SDL run](../../build/live.log) used a temporary draw
wrapper to inject button events on the owner song. It reached every
mode, toggled fullscreen and stopped. Across 2,115 callbacks the maximum
was 0.448 ms with zero deadline misses or skipped samples. The wrapper
observed eight idle frames after the track meters settled.

### UI cost

The [drawing benchmark](../../build/ui.log) used the eight-track owner
fixture and SDL software rendering. Each row covers 256 frames, half
fullscreen, with six live 256-frame blocks between draws. CPU time
includes the analysis and presentation. Peak calls exclude state changes
and presentation. The existing PLAY ceiling is 842. All modes stayed
below it. The streaming EQ cut NORMAL from 324 peak calls and 2,023 µs
in an intermediate rectangle-based version to 54 and 467 µs.

| Output | Mode | Peak calls | Analysis µs/frame | Total µs/frame |
| --- | --- | ---: | ---: | ---: |
| 1024×768 | EQ | 54 | 11.9 | 466.6 |
| 1024×768 | WATERFALL | 53 | 11.7 | 357.6 |
| 1024×768 | SCOPE | 85 | 13.4 | 351.3 |
| 1024×768 | ORBIT | 378 | 12.0 | 231.6 |
| 640×480 | EQ | 52 | 11.6 | 219.2 |
| 640×480 | WATERFALL | 51 | 11.6 | 188.8 |
| 640×480 | SCOPE | 83 | 12.2 | 200.0 |
| 640×480 | ORBIT | 376 | 11.9 | 140.9 |
| 720×720 | EQ | 52 | 11.5 | 273.1 |
| 720×720 | WATERFALL | 51 | 11.5 | 228.3 |
| 720×720 | SCOPE | 83 | 13.1 | 278.7 |
| 720×720 | ORBIT | 376 | 12.0 | 166.3 |

## Device follow-up

No device, physical audio or MIDI ports were accessed. The ARM binaries
were inspected only. Desktop timing cannot establish the Brick budget.

- With eight heavy tracks and REC running, compare PLAY and all four
  modes on the Brick. Check callback CPU, P95, maximum, overruns, skipped
  entries, recording drops and UI CPU against the M13 reference of about
  33% audio, 2.55 ms maximum, zero overruns and 7–16% UI.
- Check the accelerated SDL texture path, legibility, motion and battery
  use at idle. Try the fullscreen reveal timeout, L/R wrap, sticks and
  Menu chords on the physical controls.
- Check a monitored mic with headphones and a stereo USB piano, both
  stopped and through a running loop. Verify apparent beat alignment,
  input latency, stereo orientation and continuity while changing modes.
