# BS-M4 implementation report

Completed in the `bs-m4` worktree from `7f3b726` on 2026-12-12. The work is
uncommitted for review. All requested workstation checks passed. The 24-voice
stress run reached **29.06× real time**. The 18-second desktop demo logged **zero
callback overruns** at 256 frames. The ARM executable requires **glibc 2.29** at
most. The example score and its four stems each contain **7,555,200 stereo
frames**, exactly 157.40 seconds at 48 kHz.

No device access, deployment, package installation or changes to the main checkout,
`proto/`, guided setup or `app/buttons.cfg`. Builds, screenshots, renders and logs
are local under the ignored `build/` directory.

## Changes by file

| Files | Changes |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Per-engine DSP storage, performance and tape state, post-track stereo taps, transport events, capture boundaries, score tempo lock and release handling. |
| `src/engine/bus.c` | New pure C bus, stereo filtered delay, original four-line feedback delay network, master LP/HP, soft limiter, performance effects, pass capture and replay. |
| `src/engine/generators.c` | Global destinations combine routes into a common bus. Sends retain track targeting. |
| `src/engine/song.c` | v3 defaults, sparse records, strict validation and migration, order length helpers. |
| `src/engine/wav.c` | Exclusive tape writes, grid duration planner, score search, 16/24-bit stereo, 147-phase windowed-sinc rate conversion, shared-pass stem and master export with temporary files. |
| `src/main.c` | CLI options and validation, plan printing, compatibility with positional seconds. |
| `src/platform/app.c`, `app.h`, `queue.h` | 256-frame request, lock-free live controls, snapshots and completion mailboxes, audio-owned copy of bank metadata, export stop acknowledgment and shutdown. |
| `src/platform/input.c` | Unassigned axis 0 sweep, dead zone, keyboard fallback and focus reset. Preserves button, hat and axis-direction mappings. |
| `src/ui/ui.h`, `editor.c`, `draw.c` | FX, performance layer, tape controls, export plan and progress, new mod destinations, second help screen and live indicators. |
| `src/ui/jobs.c` | UI-side buffer allocation, slot and patch selection, WAV persistence, sample installation, SDL worker startup, progress and join. |
| `tools/demo.py`, `app/songs/demo.bsong` | Prism Drift v3 with track sends, modulated room send, delay throw at steps 28–29, repeat at 60–63 and low-pass sweep at 122–125. Regenerated percussion is byte-identical. |
| `Makefile`, `tests/test.c`, `tests/performance.c`, `tests/budget.c` | Added engine coverage and stress load, revised interpolation expectation and golden PCM hashes for the unity region of the limiter. |
| `tests/ui.c`, `tests/screens.py` | Live controls, automation, tape handoff, worker export, progress and four more PNGs. |
| `README.md` | Playing, recording, resampling, rendering, stem convention and song records. |

## Playing and recording

From Song use **Select + down** to reach FX. Left/right chooses a track and up/down
chooses a parameter. A + arrows edits, B resets. Select + right opens Export.
Select + left from FX returns to Song. Select is Space on keyboard. The original
Song, Source, Mods and pattern navigation shortcuts still work.

Hold **X on FX** (C on keyboard) before the second control. This page-specific
modifier works with the existing guided map without reserving a trigger. Release
X to return to editing. Y opens help and left/right switches help pages.

| With X held | With C held | Result |
| --- | --- | --- |
| Left, up, right, down | Same arrows | Quarter, eighth, sixteenth, thirty-second repeat |
| A | Z | Tape stop over one beat, silence at rest, release to resume in sync |
| B | X | Quantize to 1/64 amplitude increments and hold each point for eight frames |
| Y | H | Full delay send and unity filtered feedback. Return level follows DELAY OUT |
| Stick horizontal | Left / right bracket | LP left, HP right. Keyboard uses ±70 |
| Start | Enter | Toggle mute on selected track |
| Select | Space | Toggle solo on selected track. Multiple solos allowed, mute wins |

Performance states are sampled on sixteenths. Hold through a grid line. Repeat
captures a subdivision starting at the next matching boundary and plays it on
subsequent boundaries, including mid-step thirty-seconds. The transport continues
through repeat and tape stop. Wet changes and mutes use 256-frame ramps, repeat
seams use a decaying correction, and filter coefficients slew. The stick uses
axis 0 only when it has no guided binding, with a 4096-unit center dead zone.
Track toggles persist until toggled again or transport stop.

**Select + down on FX** starts a replacement performance pass at row 00. Start
ends it early. Otherwise it closes at the order wrap. The editor receives the
completed pass as a song edit. Save the song to retain it. Live effects combine
with recorded flags, active repeat and sweep override their recorded fields,
and track toggles invert recorded bits. Isolated phrase loop skips song automation.

**Select + up on FX** while playing arms the next bar for 1–7 bars of stereo
master output. The engine counts tempo units, including changes during capture.
The UI allocates up to 2,016,000 frames, **8,064,000 bytes** per capture
(42 seconds at 40 BPM). Stop cancels an unfinished tape. The UI writes a new
PCM16 file in `samples/`, keeps its buffer in the bank, and configures an
unlinked default patch. **Select + X** on FX previews the latest patch on C4.
Save the song to keep that instrument assignment. Files remain in the shared
bank across songs. The 64 slots and 8 MiB per sample file limit still apply.
A full bank, no free patch or failed write reports an error.

The live engine owns its delay, room, repeat and tape-stop buffers. The UI and
worker handle allocation and file operations. One atomic word carries current
controls independently of the edit queue. The callback publishes tape and pass
results independently of visual snapshots. PCM becomes immutable on handoff.
No application locks, allocation or disk access run in the audio callback.

## Export and score

On Export choose Song, Bars, Seconds or Score, format and optional stems. TIME
uses A + left/right for hundredths, A + up/down for seconds and unmodified
left/right for minutes. Start stops playback. The worker begins after audio
acknowledges the stop and writes to the next free `exports/NNNN.wav` beside the
executable. The UI shows progress, blocks edits until completion and joins the
worker on shutdown.

```sh
build/desktop/bricksynth --render app/songs/demo.bsong build/cli-video.wav \
    --score-to 157.40 --tempo-min 105 --tempo-max 119 --stems --bits 24 --rate 48000
```

The default CLI length is one whole order cycle. `--whole`, `--bars N`,
`--seconds S` and `--score-to S` are mutually exclusive. Positional seconds still
work. The CLI uses the song's bit depth, rate and tempo limits unless overridden.
Stems require `--stems`. The output and input paths are relative to the caller.
Maximum duration is 21600 seconds, further limited by 32-bit RIFF size per file.

- Whole and bar planning follows the last populated row, interior rests, longest
  chain, simultaneous BPM command priority and fractional clock carry. The
  engine loops the order as needed. Seconds and score round to the nearest
  output frame. The synth runs at 48 kHz for both output rates.
- Score searches integer BPM in range for whole bars, minimizing deviation from
  the desired tail (15% of duration up to 1.5 s) plus 0.035 seconds per BPM away
  from the song tempo. It locks that tempo across phrase BPM commands. A target
  too short for a bar plus release uses a partial bar at the range maximum.
  Voices release and effects decay. The final fade lasts up to 200 ms and ends
  at zero. The example chose **117 BPM, 76 bars, 1.502563 s tail**.
- The master and `-T1.wav` through `-T4.wav` come from one pass. Each stem is
  stereo, after voice processing, track mix and mute/solo, before sends and
  master performance processing. All share the same conversion phase and fade.
  Clean sums match within PCM rounding below the 0.75 limiter knee. Above the
  knee the master is nonlinear. A hot dry stem can exceed PCM full scale.
  Temporary files are renamed individually, so a filesystem failure during
  the final renames can leave a partial set.

## Song format v3

Start with `BRICKSYNTH 3`. The [v2 field reference](BS-M3-REPORT.md#song-format-v2)
still specifies the original records, decimal integers, indices and ranges.
`mix`, `key` and `end` are required. Blank lines and leading-hash comments are
allowed. Lines are limited to 255 bytes before newline. Invalid arity, ranges,
unknown records, NULs, extra data after end and missing required records fail with
a line number and preserve the previous song. Except for the ordered move list,
later records replace earlier values for the same fields. Saves use a temporary
file and rename. v1 retains its 16 rows and original effects, and v2 retains
destinations 0–10. Both load with the following new defaults.

| Record | Decimal fields in file order | Default |
| --- | --- | --- |
| `bus` | Sync 0 eighth / 1 dotted eighth / 2 quarter, feedback 0–95, loop tone 0–100, delay output 0–100, room decay 0–100, room output 0–100, filter −100 LP to 0 neutral to +100 HP | `1 42 65 40 60 32 0` |
| `send` | Track 0–3, delay send 0–100, room send 0–100 | Both zero per track |
| `move` | Absolute sixteenth step 0–65535, repeat 0 off / 1–4 quarter through thirty-second, flags 0–7, sweep −100–100, mute mask 0–15, solo mask 0–15 | Empty list |
| `export` | Mode 0 song / 1 bars / 2 seconds / 3 score, bars 1–20000, centiseconds 1–2160000, depth 0 PCM16 / 1 PCM24, rate 0 48000 / 1 44100, stems 0/1, minimum and maximum BPM each 40–300 with min ≤ max | `0 8 15740 0 0 0 100 125` |

Up to 1024 strictly increasing moves store complete states, held until the next
move or order wrap. Step zero starts row 00. Flags use 1 tape stop, 2 crush and
4 delay throw. Track mask bit zero selects T1. Unreached moves stay in the file.

New `mod` destination IDs 11 and 12 address delay and room send on the target
track. IDs 13–19 address global sync, feedback, tone, delay output, room decay,
room output and master filter. The stored target still ranges from 0 to 3.
Global routes sum across all targets. Full-scale modulation offsets sync by two
division indices and the other fields by 100 points, clamped to field ranges.

## Verification

Host GCC 15.2.0 passed `make test` and `make sanitize` with ASan and UBSan,
recovery disabled. The Docker UI test and a separate sanitized UI run passed.
No sanitizer findings. See `build/test.log`, `build/sanitize.log`, `build/ui.log`
and `build/ui-sanitize.log`.

| Check | Observed result |
| --- | --- |
| M2/M3 regressions | Passed timing, transport, ADSR, effects, WAV validation, polyphony, scales, physics and Lorenz determinism, matrix smoothing, generator recording, threaded queues and saturated snapshots. |
| Bus | Passed impulse timing at 15 division/tempo combinations, unity delay throw and filtered second return, 30-second maximum-decay room stability and denormal checks, high input limiter bounds and mod routing. |
| Performance | All four repeat grids passed at 137 BPM. The brake reached the expected lag and returned to the reference stream. Seven engage/release cases on a sustained tone peaked at 0.015625 adjacent-sample change against a 0.05 bound. |
| Tape and replay | Passed next-bar arming, 86,400-frame capture across 120→150 BPM, post-stop preview, two bars at 137 BPM, exclusive WAV write and exact PCM readback. Saved/reloaded moves rendered in 317-frame chunks matched one-frame capture through an order wrap. |
| Files | Passed full v3 round trip, v1/v2 migration, malformed v1/v2 and 14 invalid v3 cases including excess moves and out-of-order timing. |
| Export | Passed five-bar whole-order planning, variable-tempo two bars, fractional seconds, 16-bit stem sum within 3 LSB, score release with nonzero PCM in the tail, exact frame count, final zero and 24-bit 44.1 kHz headers. |
| Golden PCM | Phrase fixture `c29d9a0b`, eight-second v3 demo `d8ff59a9` in both builds. CLI positional render matched the demo fixture byte for byte. |
| UI | Passed existing editor and synthetic key, button, hat and `a5+` binding checks, held FX, toggles, pass capture, resampling to free patch and bank, playback stop, worker completion and progress. |

With invalid SDL driver names, the CLI rendered the eight-bar demo (822,857
frames), three bars (308,571), 4.21045 seconds at 44.1 kHz (185,681) and a
0.444-second partial-bar score (19,580). Python checked WAV headers, file sizes
and score final samples. Seven invalid commands failed. The example 24-bit
video score and all four stems passed exact length checks and matched SHA-256
on repeat render. Master SHA-256 was
`1b5785d26a79c462841f19b41e81c998474a3968ed4a613f0b24679d78dc6679`.
See `build/cli.log`, `build/checksums` and `build/score-repeat.log`.

### CPU proxy

Each run rendered 20 seconds in 256-frame blocks at 48 kHz. The M3 worst case
uses two 12-ball Tumblers, two twin Butterflies with bass, eight active routes
and FM voices with long releases. Both sends are full on every track, room decay
and normal feedback are at maximum, repeat, crush and throw run together, the
filter sweeps and the brake repeatedly re-arms. All 24 voices were active at the
end of 3,638 of 3,750 blocks. Timing excludes disk operations.

| Workload | Triggers | Optimized seconds | Optimized factor | Sanitized factor |
| --- | ---: | ---: | ---: | ---: |
| Demo | 486 | 0.2245 | 89.10× | 23.07× |
| Stress | 2602 | 0.6882 | 29.06× | 11.61× |

### Builds and desktop playback

Both final Docker builds exited 0 with `-O2 -std=c11 -Wall -Wextra -ffp-contract=off`.
Zero warnings in `build/arm.log` and `build/desktop.log`. An earlier cross-compiler
path warning was resolved with an explicit bounded format. `file`, `stat`,
`readelf -d` and `objdump -T` results are in `build/elf.log`. Both executables
directly depend on SDL2, libm and libc.

| Command | Staged executable | ELF | Bytes | GLIBC versions |
| --- | --- | --- | ---: | --- |
| `./build.sh` | `build/BrickSynth/bricksynth` | aarch64 | 118200 | 2.17, 2.27, 2.29 |
| `./build.sh desktop` | `build/desktop/bricksynth` | x86-64 | 123672 | 2.2.5, 2.3, 2.7, 2.14, 2.27, 2.29 |

```sh
SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=pipewire LIBGL_ALWAYS_SOFTWARE=1 \
    build/desktop/bricksynth --demo 18
```

```text
video=x11 audio=pipewire hz=48000 channels=2 buffer=256 demo=18s
elapsed=18009ms frames=863488 peak=0.6651 callback_underruns=0 (render deadline misses) max_callback=0.459ms
```

Exit 0. The callback budget was 5.33 ms. X11 reported IsViewable. Nine active
PipeWire readings each for stream 69 and HDMI output 78 showed ERR 0 at
256/48000. Logs are `build/run.log`, `build/window.log` and `build/pw.log`.
No independent listening test was performed.

### Screenshots

The UI test wrote twelve 1024×768 PNGs using SDL dummy video and software rendering.

- [Live FX](../../build/fx.png), [Score plan](../../build/export.png), [Worker progress](../../build/progress.png), [Performance help](../../build/help-fx.png)
- [Song](../../build/song.png), [Chain](../../build/chain.png), [Phrase](../../build/phrase.png), [Patch](../../build/patch.png), [Edit help](../../build/help.png)
- [Mods](../../build/mods.png), [Butterfly](../../build/butterfly.png), [Tumbler](../../build/tumbler.png)

## Open device checks

- Verify guided bindings, X combinations, trigger releases and whether axis 0 is
  the expected free horizontal stick. Check the dead zone and legibility at 4.6 inches.
- Listen for transition artifacts on real material, including changes between
  repeat divisions. Judge whether sixteenth input timing feels responsive at low BPM.
- Test the 256-frame ALSA deadline under live editing, sustained 24-voice load,
  long tape capture, sample installation and thermal throttling. Host timings
  cannot establish handheld performance.
- Check writable storage, free space for five large files, UI responsiveness
  during tape writes, large-bank memory pressure and persistence after relaunch.
  The ARM binary and cross-architecture PCM equality remain unverified on hardware.
