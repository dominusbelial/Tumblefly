# BS-M3 implementation report

Completed on 2026-12-12 in the `bs-m3` worktree, starting at `f8fb959`. Changes are
uncommitted for review. All requested host checks passed. The optimized 24-voice
stress run reached **31.52× real time**. The 18-second desktop demo logged **zero
callback deadline misses**. The ARM executable requires at most **glibc 2.29**.

No device access, deployment or hardware testing took place. The main checkout and
`proto/` remain unchanged. No packages were installed. Build products and logs are
local under the ignored `build/` directory.

## Changes by file

| File | Work |
| --- | --- |
| `src/engine/engine.h` | Song, source, voice, scene, LFO and take state. Four tracks, 256 order rows, 128 chains of 16 positions, 128 phrases of 16 steps, six note lanes per step and 64 instruments. |
| `src/engine/engine.c` | Sample-clock scheduling, per-track voice pools, independent phrase lanes and gates, recording, pitch, filter and stereo coefficient ramps. Generated notes take a free voice or steal the oldest by trigger serial. Each phrase lane retriggers its own voice. |
| `src/engine/generators.c` | Ten scales, seeded drops, collisions, quantization, RK4 orbits, melody, bass, twins, LFOs and matrix. Pure C called by the same render loop for live and offline audio. |
| `src/engine/song.c` | v1 migration, checked v2 parsing and saving, defaults, and all-or-nothing take insertion into unused storage. |
| `src/platform/queue.h`, `src/platform/app.c` | Audio-to-editor single-producer/single-consumer snapshot ring with acquire/release atomics, 8-bit order position, independent completed-take mailbox, recording command and preview release by voice serial. The audio thread skips visual frames if the ring fills. No render-path allocation, file I/O or locks in app code. |
| `src/ui/ui.h`, `src/ui/editor.c`, `src/ui/draw.c` | Source and Mods pages, projected rotating trails, flashing walls, live signals, take progress, six editable lanes, paged order, shortcuts and help. The editor checks command capacity without waiting for audio and reserves space for a preview release. |
| `tools/demo.py`, `app/songs/demo.bsong` | Original eight-bar **Prism Drift**, 112 BPM in D Dorian. T1 twin saw lead with wing bass, T2 FM bells on thirty-seconds, T3 sample drums and noise, T4 syncopated chords. T1 Y moves T4 cutoff, LFO 1 moves T2 spin, LFO 2 moves T2 pan and T1 Z moves T1 resonance. Regenerating the percussion left the shipped WAVs byte-identical. |
| `Makefile`, `tests/test.c`, `tests/budget.c` | Engine regressions, demo golden, wall-clock benchmark and disabled floating-point contraction to reduce differences between builds. |
| `tests/ui.c`, `tests/screens.py` | Editor, synthetic input and snapshot tests. Python standard-library PNG output. The UI target uses the desktop Docker image when host SDL2 headers are absent. |
| `README.md` | Controls, recording, axis setup, playback and song documentation. |

The guided setup and input implementation, default button map, launcher, WAV loader
and CLI are unchanged. New source files carry GPL-3.0-or-later SPDX headers.

## Controls and behavior

Hold Select on handheld or Space on keyboard for navigation. Use A or Z with
left/right for fine edits and up/down for larger edits. B or X resets. Y or H
shows help. Start or Enter plays from the selected row or stops.

| Action | Controls |
| --- | --- |
| Open Source | Select + left from Song, or Select + up from Song, Chain, Patch or Mods |
| Open Mods or edit a generator patch | Select + left from Source for Mods, then left again with Select for Patch |
| Return from Source to Song | Select + right |
| Choose track and parameter | On Source use left/right for track, up/down for parameter |
| Edit the matrix | Up/down selects eight routes then two LFOs. Left/right chooses a field. Amount zero mutes. Sync zero uses free Hz. |
| Record | Set Rec Steps to 1–256, play the full song and press Select + down on Source. Stop cancels an incomplete take. |
| Change phrase lane | Select + up/down on Phrase. Mint marks the current lane and gold marks other populated lanes. |
| Hear a take | Set that track to Phrases for song playback, or use A + Start on the linked phrase while stopped to loop it in isolation. |
| Save or load | Select + Y or Select + B. A completed take is an in-memory song edit. Normal exit still autosaves. |

One track records at a time. The next N sixteenth boundaries close the capture bins,
including triggers on the boundary. Each note retains its voice lane, pitch, instrument,
velocity and gate. A second trigger of the same voice in one bin replaces the first.
A take uses the first free order cell on that track from the selected row, wrapping
at FF, one unlinked empty chain and as many unlinked empty phrases as needed. Partial
final phrases are padded with rests. If storage is full the song stays intact and
the editor reports the failure. Recording leaves the generator selected. A take
does not contain automation, twin panning, or the continuous orbit-driven timbre.

The engine uses 48 kHz, six ticks per sixteenth and 24 voices total. Starting playback
resets generators, LFOs and random streams. Generators continue across order wraps.
The order still follows linked chains, including stored takes. Phrase loop silences
the generators. Phrase lock snaps note and arpeggio pitches on playback, leaving
the stored data intact. Ties go to the lower in-range note.

Tumbler advances every 100 frames at 480 Hz with radius 300, ball radius 14,
restitution 0.82, tangential retention 0.97, equal-mass collision response and a
29-physics-step cooldown per ball and wall. Harder hits increase level according to
sensitivity. Quantized triggers wait for the next tick 0 or next tick 0/3, keeping
the six most recent hits if more arrive together.

Butterfly advances every 64 frames at 750 Hz using RK4, sigma 10 and beta 8/3.
It starts at (1, 1, 20). Twin starts 0.00001 farther along X. Twin streams use
opposing pan offsets of 70 points. X chooses the degree above the root octave, Y
sweeps cutoff and Z controls velocity and FM depth. Low Z skips alternate melody
opportunities. Density applies to the melody. Wing bass uses the root or snapped
fifth below the melody. Bass gates last 24 ticks, melody gates one note period and
Tumbler gates six ticks. The instrument envelope supplies the release tail.

## Song format v2

Songs are text, one record per line, decimal integers, zero-based indices, case
sensitive keywords, spaces or tabs as separators, up to 255 bytes before newline.
Blank lines and lines beginning with a hash after whitespace are ignored. Start with
`BRICKSYNTH 2`, include `mix` and `key`, and finish with `end`. Repeated data records
update the same fields in file order. Invalid records, arity, numeric ranges, NULs,
overlong lines, missing required records or data after the end fail with a line
number. Loading commits only a fully parsed song. Saving uses a temporary file and
rename.

```text
BRICKSYNTH 2
mix 120 80 80 80 80
key 50 3 1
source 0 2 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0
lfo 0 0 100 16
mod 0 0 0 0 25
end
```

| Record | Fields in file order |
| --- | --- |
| `mix` | BPM 40–300, four track levels 0–100 |
| `key` | MIDI root 0–127, scale 0–9, seed 1–20000 |
| `order` | row 0–255, track 0–3, chain 0–127 |
| `chain` | chain 0–127, position 0–15, phrase 0–127 |
| `step` | phrase 0–127, step 0–15, note −1 empty / 0–127 MIDI / 128 off, instrument 0–63, level 0–100, effect 0–7, value. Addresses lane 0. |
| `lane` | phrase, step, lane 1–5, then the same five note fields |
| `inst` | ID 0–63, type 0–6, gain 0–100, pan −100–100, attack and decay 0–5000 ms, sustain 0–100, release 0–5000 ms, cutoff 30–20000 Hz, resonance 0–100, width 1–99, FM ratio 1–16, FM index 0–100 in tenths, sample slot 0–63 |
| `source` | track 0–3, type 0 phrases / 1 Tumbler / 2 Butterfly, instrument 0–63, phrase lock 0/1, then all eight Tumbler and seven Butterfly values below, even when inactive |
| `lfo` | ID 0–1, shape 0 sine / 1 triangle / 2 saw / 3 square / 4 sample-and-hold, free rate 1–2000 in hundredths of Hz, sync length 0 free / 1–64 sixteenths per cycle |
| `mod` | slot 0–7, source 0–25, target track 0–3, destination 0–10, amount −100–100 |

Scale IDs in order are chromatic, major, natural minor, Dorian, Phrygian, Lydian,
major pentatonic, minor pentatonic, hirajoshi and whole tone. Instrument types in
order are sine, pulse, saw, triangle, noise, FM and sample. Effects in order are
none, ARP, PIT, VOL, RTR, CUT, BPM and GAT. Values are 0–255 except BPM 40–300.
GAT releases after the given number of ticks. Zero disables the gate.

| Source block | Values in order |
| --- | --- |
| Tumbler | sides 3–8, spin −40–40 in tenths of rad/s, gravity 0–2500, balls 0–12, threshold 0–1500, velocity sensitivity 0–100, octave spread 1–4, timing 0 free / 1 sixteenth / 2 thirty-second |
| Butterfly | rho 10–45, speed 1–30 in tenths, note rate 0 quarter / 1 eighth / 2 sixteenth, octave range 1–4, density 0–100, wing bass 0/1, twin 0/1 |

Mod sources 0 and 1 are LFOs. IDs `2 + 6 * track + axis` use axis 0–2 for the
main X/Y/Z and 3–5 for twin X/Y/Z. Inactive sources give zero. Orbits map to
bipolar signals using X/20, Y/27 and Z/25 − 1, clamped to ±1.

Destination IDs in order are cutoff, resonance, gain, pan, pitch, FM index,
pulse width, spin, gravity, chaos and speed. Full-scale offsets are respectively
5 octaves, 100 points, 100 points, 100 points, 1200 cents, 100 index units,
100 percentage points, 4 rad/s, 2500 gravity units, 35 rho units and 3 speed
units. Routes add per track and destination, clamp to ±1 and move one eighth
of the remaining distance per control tick. Voice coefficients ramp across the
next 64 frames. Feedback into an orbit uses the prior control interval.
Tempo sync integrates BPM per audio frame.

Omitted links are empty. Default step fields are `-1 0 100 0 0`. Default patch
fields are `0 70 0 5 140 60 180 12000 10 50 2 25 0`. Default source fields
after track are `0 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0`. LFO defaults
are `0 100 0` and routes default to zero. A `BRICKSYNTH 1` file retains its
original 16-row range and effect IDs 0–6, loads into lane 0 with phrase sources,
key `50 0 1`, no phrase lock and silent routes. The next save writes v2.

## Verification

Host GCC 15.2.0 passed `make test` and `make sanitize`. The latter used ASan and
UBSan at O1 with recovery disabled. No findings. Logs are `build/test.log` and
`build/sanitize.log`.

| Check | Result |
| --- | --- |
| M2 regressions | Passed transport and tick boundaries at six tempos, effects, envelopes, independent engines, mono/stereo WAV validation, sample interpolation, all seven instrument types, filter extremes, clipping, mute and 100,000 threaded queue commands. |
| Physics and timing | Passed repeat-seed frame, note and velocity hashes at 137 BPM, different-seed check, restart with 317-frame chunks, stop, and exact free / sixteenth / thirty-second timing. Seed 333 hashes were `a5ba084e`, `a3e62f09`, `dc75667e`. |
| Lorenz | Passed independent vector RK4 comparisons at every one of 1,500 steps, tolerance 1e−9. At rho 28 and h 0.002 the final XYZ was (−8.237743318, −4.103156728, 31.406810148). Passed rates, twin separation, opposing pans, density and wing bass. |
| Key and polyphony | Passed all ten scales, phrase lock opt-in, free-slot reuse and oldest-voice stealing. |
| Modulation | Passed all five LFO shapes, phase across a mid-block tempo change, signed routing, twin signals, spin, smoothing and removal of a route. |
| Recording and snapshots | Passed a 17-step twin capture across two phrases, lane retention, replay, unlinked material protection and no mutation on full order. A saturated visual ring still delivered a Tumbler take. |
| Files | Passed v2 round-trip with row 255, last lane and negative amount, v1 migration, malformed records and transactional failure. Also exported three seconds from the original M2 demo through the desktop CLI. |
| Golden WAVs | Passed the one-second phrase fixture `e8399277` and eight-second v2 demo `8209197c` in optimized and sanitized builds. These are FNV-style hashes over PCM words. The M2 fixture hash changed with filter coefficient and gain arithmetic. |
| UI | `make ui-test` passed using `bricksynth-desktop` and SDL dummy video. Also passed a separate ASan/UBSan UI build. Covered navigation, source and route editing, LFO settings, recording through the command and snapshot queues, lanes, preview, loop, save/load, key, hat, unmapped button and synthetic `a5+` save/load and press/release. Logs are `build/ui.log` and `build/ui-sanitize.log`. |

The desktop CLI rendered eight seconds with invalid SDL video and audio driver
names. `cmp` found `build/demo-cli.wav` and `build/prism.wav` identical. SHA-256
was `39a7cfcafa8a02997592548ca6efc9410f992ae9328687e863af08e72a430bf2`
in `build/hashes.log`.

### CPU proxy

Each run rendered 20 seconds at 48 kHz in 256-frame blocks, checked output bounds
and counted active voices. Wall time excludes sample loading and file writing.
The stress song ran at 240 BPM with two eight-sided, 12-ball Tumblers, two
twin Butterflies with bass, eight active slots and FM instruments with 3 s
releases. All 24 voices were active at the end of 3,638 of 3,750 blocks.

| Workload | Triggers | Optimized time | Optimized factor | Sanitized factor |
| --- | ---: | ---: | ---: | ---: |
| Demo | 486 | 0.1934 s | 103.41× | 29.08× |
| Stress | 2,602 | 0.6346 s | 31.52× | 13.38× |

### Builds and playback

Both Docker builds exited successfully with `-O2 -std=c11 -Wall -Wextra -ffp-contract=off`.
There were zero warnings in `build/arm.log` and `build/desktop.log`. The ELF checks in
`build/elf.log` used `file`, `stat`, `readelf -d` and `objdump -T`. Both binaries
directly depend on SDL2, libm and libc.

| Command | Output | Bytes | Required glibc versions |
| --- | --- | ---: | --- |
| `./build.sh` | `build/BrickSynth/bricksynth`, aarch64 | 87,552 | 2.17, 2.27, 2.29 |
| `./build.sh desktop` | `build/desktop/bricksynth`, x86-64 | 93,304 | 2.2.5, 2.3, 2.7, 2.14, 2.27, 2.29 |

The following desktop run exited 0. The log is `build/run.log`.

```sh
SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=pipewire LIBGL_ALWAYS_SOFTWARE=1 \
    build/desktop/bricksynth --demo 18
```

```text
video=x11 audio=pipewire hz=48000 channels=2 buffer=512 demo=18s
elapsed=18004ms frames=862720 peak=0.3979 callback_underruns=0 (render deadline misses) max_callback=0.529ms
```

This represents 17.973 seconds of rendered audio. The callback budget was 10.67 ms.
The counter measures callback workload. Backend scheduling, speaker output and
subjective audio quality were not independently verified.

### Screenshots

The UI test captured eight 1024×768 PNGs under `build/`. The generator images
use live engine snapshots after 1,750 blocks of 512 frames.

- [Butterfly and twin](../../build/butterfly.png), [Tumbler with wall flashes](../../build/tumbler.png), [Mods](../../build/mods.png)
- [Song](../../build/song.png), [Chain](../../build/chain.png), [Phrase](../../build/phrase.png), [Patch](../../build/patch.png), [Help](../../build/help.png)

## Open hardware questions

- Does guided setup capture and release each physical button, hat and analog trigger
  reliably, including modifier combinations? Only synthetic bindings were tested.
- Is the 512-frame buffer stable with acceptable latency under sustained recording,
  edits and 24 voices? Compare 256 frames and measure output underruns on hardware.
- How smoothly do the trails and flashing polygon redraw at 1024×768? Check display
  contrast and whether six lanes and matrix values are easy to read.
- Verify ARM playback, storage persistence, memory headroom with a large sample bank
  and long-run thermal behavior. ARM execution and cross-architecture PCM equality
  remain unverified. The host proxy cannot establish handheld performance.
