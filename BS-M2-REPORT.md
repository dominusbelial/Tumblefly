# BS-M2 implementation report

Completed in the `bs-m2` worktree on 2026-12-12. Both app folders are staged locally.
The changes are uncommitted for review. No device access, deployment or hardware testing
was performed.

## Deliverables by file

| Files | Work |
| --- | --- |
| `src/engine/engine.h`, `engine.c` | Independent C11 engines, four tracks, 16 song rows, 128 chains with 16 positions each, 128 sixteen-step phrases and 64 instruments. Sample-clock transport, phrase loop, six effects, five oscillator waveforms, two-operator FM, interpolated sample voices, ADSR, resonant state-variable low-pass filters, pan, track levels and master soft clipping. |
| `src/engine/song.c` | Defaults, range checks, versioned sparse text records, transactional loading and temporary-file saves. |
| `src/engine/wav.c` | Bounded mono/stereo PCM16 reader with RIFF chunk checks and stereo offline export. |
| `src/main.c` | CLI, executable-relative sample bank and startup song selection. Offline mode bypasses SDL video and audio initialization. |
| `src/platform/app.h`, `app.c`, `queue.h` | SDL window, float stereo callback, render-time counters, playback position, autosave and a lock-free C11 SPSC ring. The UI publishes song snapshots on edits. Only the callback modifies the live engine. The bank is read-only during playback. |
| `src/platform/input.h`, `input.c`, `app/buttons.cfg` | Configurable keys, hat 0 and button indices. Raw index and unmapped status remain visible. Desktop joystick initialization is opt-in. |
| `src/ui/ui.h`, `editor.c`, `draw.c`, `font.h` | Song, Chain, Phrase and Instrument screens, help, playback markers, audition and slot selection. Original 5×7 bitmap glyphs with CC0 dedication. Removed both files under `app/fonts/` and the font library dependency. |
| `tools/demo.py`, `app/songs/demo.bsong`, `app/samples/00.wav`, `01.wav` | Reproducible original eight-bar composition Night Relay at 124 BPM, using every sound source, plus synthesized 24 kHz mono kick and stereo snare. |
| `Makefile`, `build.sh`, `docker/Dockerfile`, `docker/Dockerfile.desktop` | Native engine tests, sanitizer and UI targets, Docker builds and non-destructive staging of numbered songs. |
| `app/config.json`, `app/launch.sh` | Updated description and launcher license header. |
| `tests/test.c`, `tests/ui.c`, `README.md` | Engine and editor tests, build instructions, controls, formats, timing, license and credits. |

## Controls

| Function | Handheld | Keyboard |
| --- | --- | --- |
| Move | D-pad | Arrows |
| Edit by one / coarse | A + left-right / up-down | Z + left-right / up-down |
| Follow a link or go back | Select + right / left | Space + right / left |
| Reset, or insert OFF on an empty note | B | X |
| Hold to audition | X | C |
| Toggle help | Y | H |
| Play from selected row or stop | Start | Enter |
| Loop selected phrase when stopped | A + Start | Z + Enter |
| Save / load | Select + Y / B | Space + H / X |
| Hold one second to exit | Menu or Select + Start | Esc or Space + Enter |

Select FILE above the Song grid to choose 01–16, DEMO or NEW. The latter two are
load-only. Loading replaces unsaved edits. Interactive exit writes `songs/autosave.bsong`
and the next normal launch restores it. The timed demo leaves autosave alone.

## Verification

### Engine and UI

Both `make test` and `make sanitize` passed with host GCC 15.2.0. The latter used
`-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`.
There were no sanitizer findings. Engine tests require no SDL.

| Test group | Result |
| --- | --- |
| Timing and transport | Passed 129 consecutive step boundaries per tempo at 40, 97, 120, 137, 299 and 300 BPM, including the frames immediately before transitions. Checked chain and song movement, phrase looping, stop and separate engines. |
| Envelopes and effects | Passed attack, decay, sustain, release and zero-duration cases. Checked arpeggio, pitch and volume slides, repeated retriggers, exact-tick cut and tempo change. |
| WAV and mixer | Passed mono and stereo loading, every truncation of a small fixture, corrupt headers, interpolation, hard pan, all seven sources, extreme cutoff and resonance, four-track output bounds and mute. |
| Song I/O | Passed full round trip and rejection of bad versions, missing records, incorrect arity, invalid numbers, negative links, out-of-range parameters and effect values. Failed loads preserve the existing song. |
| Queue | Passed full-ring handling, snapshot isolation, transport and FIFO wraparound with a concurrent producer and 100,000 commands. |
| Golden offline WAV | One second, 48,000 stereo frames. PCM word hash `d45d7889` matched in optimized and sanitized builds. |
| Docker `make ui-test` | Passed with SDL dummy video and a software renderer. Captured all screens and help. Exercised synthetic key, hat and unmapped button 255 events, link creation, note/off, patch editing, preview, loop, stop and file save/load. |
| Autosave smoke test | In a separate copy under `build/smoke/`, SDL dummy drivers and a timed termination triggered normal exit. Autosave rendered identically to the demo. After changing the saved tempo to 138, reopening and exiting preserved 138. |
| CLI | With both SDL driver names set to invalid values, `--render app/songs/demo.bsong build/demo-final.wav 16` wrote 3,072,044 bytes, stereo PCM16 at 48 kHz. SHA-256 `f70fbb0c2bb07893b59ccbb4e6fc9cc7664600805dce78beb7c4126d33d91cf5`. A malformed song produced a line 3 error and nonzero exit. |

### Builds

Both commands exited successfully with `-O2 -std=c11 -Wall -Wextra`. Compiler logs
`build/arm.log` and `build/desktop.log` contain zero warnings. A fresh build of the
updated cross Dockerfile tagged `bricksynth-m2-cross` also produced a byte-identical ARM
executable compared with the existing `bricksynth-toolchain` image.

| Command | Staging directory | ELF | Bytes | Required glibc versions from `objdump -T` |
| --- | --- | --- | ---: | --- |
| `./build.sh` | `build/BrickSynth/` | aarch64 | 52,144 | 2.17, 2.29 |
| `./build.sh desktop` | `build/desktop/` | x86-64 | 50,440 | 2.2.5, 2.3, 2.7, 2.14, 2.29 |

The ARM maximum of 2.29 is below the 2.31 limit. For each executable, `readelf -d`
listed only `libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` as direct dependencies.
Both directories contain the binary, config.json, launch.sh, buttons.cfg, the two sample
files and songs/demo.bsong. Build artifacts and logs are local and ignored by Git.

### Desktop playback

Ran the final staged binary with the host SDL2 runtime and real X11 and PipeWire backends.

```sh
SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=pipewire LIBGL_ALWAYS_SOFTWARE=1 \
    build/desktop/bricksynth --demo 16
```

The first 14-second run passed after Mesa reported a graphics driver fallback. The final
run explicitly selected software GL. During playback, `xwininfo -name BrickSynth` reported
`Map State: IsViewable`. In `pw-top -b -n 13`, all 12 active readings for stream 79 and
HDMI output 72 showed ERR 0 at 512 frames and 48 kHz. The program exited with status 0.

```text
video=x11 audio=pipewire hz=48000 channels=2 buffer=512 demo=16s
elapsed=16002ms frames=766464 peak=0.4373 callback_underruns=0 (render deadline misses) max_callback=0.163ms
```

This represents 15.968 seconds of rendered audio. **Zero underruns observed.** The
application measures callback workload against the 10.67 ms buffer duration. PipeWire
provided the independent stream and output error counters. The logs are in
`build/final-run.log`, `build/window.log` and `build/final-pw.log`. Speaker output and
subjective sound quality were not independently verified.

## Remaining device questions and limits

- Are A/B/X/Y really 0/1/2/3, Select/Start/Menu 6/7/8 and the D-pad hat 0? All are provisional.
  Confirm diagonals, simultaneous modifiers and the exit hold using the raw footer.
- Does fullscreen 1024×768 render correctly and does the launcher reach the intended audio
  backend? Verify normal shutdown, writable song storage and autosave on the handheld.
- Is the requested 512-frame buffer stable with acceptable end-to-end latency? Compare 256
  and 512 frames on hardware and check output underruns as well as callback time.
- What are CPU load and playback headroom with four active tracks, high resonance, FM,
  sample interpolation and continuous editing? Workstation results cannot establish these.
- Each track is monophonic. Audition takes over that track. Sample slots use fixed hexadecimal
  names and an 8 MiB per-file limit. The whole bank loads at startup. Actual memory use with
  a large user bank remains unmeasured.

The staged builds and host checks are complete. Physical controls, handheld performance
and deployment remain with the orchestrator.
