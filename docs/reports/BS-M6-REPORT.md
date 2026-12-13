# BS-M6 recording report

Implemented in `bs-m6` from `ebbb589`. Changes are uncommitted for review.
The three recording workflows are available from both modes. The 15-second
Simple desktop run produced **720,384 frames (15.008 s)** with **zero callback
overruns and zero dropped blocks**. The 24-voice benchmark reached **28.41×**
and **28.59× with REC and monitoring**. Both builds had zero warnings. The
highest ARM glibc requirement is **2.29**.

Workstation tests used synthetic inputs, a FIFO and virtual audio. The Brick,
the piano, real sound devices and physical controls remain untested. No changes
to `proto/`, `src/platform/setup.c`, `app/buttons.cfg`, demo assets or the main
checkout. No deployment, system installs, new device libraries or remote operations.

## Controls

Tap **Menu** in either mode. Up/down moves through the list and wraps, left/right
changes column, A selects, B or Menu closes. Hold Menu for a second to quit.
Release Menu after a shortcut. Gold menu items are shared recording controls.
The original three Simple and eight Advanced shoulder pages stay in place.

| Action | Simple | Advanced |
| --- | --- | --- |
| Choose a track | PLAY D-pad selects the tile. X cycles to Tracker. | Song, Source or FX left/right selects a track. On Source set type to Phrases for note recording. |
| Start or finish a master WAV | Menu + Start or Menu → Rec Jam WAV / Stop Rec WAV | Same, including during live FX |
| Open capture and MIDI settings | Menu → Input | Same |
| Open the playable layout | Menu → Keys | Same, shows PLAY while retaining Advanced mode |
| Back to regular controls | Menu → Leave Keys or select a page | Leave Keys returns to Song, or select a page |
| Start / stop song | Start on PLAY, INPUT or Keys plays from the top or stops | Start on Song, INPUT or Keys plays from the selected row or stops |
| Arm / finish notes during song playback | Select in Keys or Menu → Record Notes / End Notes | Same. Use full song playback outside phrase loop. |
| Undo | Menu → Undo Note Take | Same. Inspect notes, GAT and TICK on Phrase. |
| Review a saved recording | SOUND → Preset, left/right to Rec N | Inspect the assigned patch and sample slot. Keys and MIDI use the same main sound as Simple. |

### Jam WAV

Start REC independently of playback. The red banner shows minutes, seconds
and the filename. Start alone can stop and restart the arrangement during REC.
The tap is after all synth processing, live effects, mutes and the stereo
monitor mix. The WAV includes live playing even with the transport stopped.
The Simple holds remain L for repeat, R for sweep, B for tape stop and Select
for throw. In Advanced hold X on FX for the existing performance layer.

Files are stereo 48 kHz PCM16, about 11 MiB/minute. The output callback copies
float blocks into a preallocated 512 × 256-frame ring (about 2.73 seconds).
An SDL thread converts and streams them to the first free
`exports/jam-NNNN.wav.tmp`. It checkpoints the header and calls fdatasync every
two seconds of audio. A reserved chunk allows an in-place switch to RF64 when
RIFF overflows. The filesystem must support the resulting file size.
Stop or normal quit drains the ring, finalises and renames the file in place.
A short write stops REC and attempts to save through the last whole frame.
Check the UI and log for write errors and dropped blocks. Dropped blocks are
omitted from the file. After a crash preserve the temporary file, copy it with
a WAV extension and read through the header's declared data size. Extra bytes
can follow the last checkpoint. No guarantee against storage or power failure.

### INPUT and sample editor

The app enumerates SDL capture devices at startup and on INPUT entry. The
no-device message reads “No audio input. Connect a USB audio device or the
piano over USB.” MIDI and note settings still work. B returns to PLAY or Song.

| INPUT control | Action |
| --- | --- |
| Up/down, left/right | Select a row, then decrease/increase or cycle. A advances a value or toggles a switch. |
| Device | Left/right cycles the numbered SDL names. A rescans. A missing preferred device allows a temporary fallback. |
| Monitor / Monitor Gain | Enable stereo monitoring and set 0–200% in steps of 5. Monitoring starts off and turns off on disconnect. The raw meter and sampling are independent of monitor gain. |
| Start Level | 0 disables threshold start. 1–100% waits for either channel to reach that level and includes the crossing frame. |
| Count In | 0–8 beats at the current BPM when armed, before the threshold wait. Visual countdown, no click. |
| Max Length | 1–30 seconds, up to 5,760,000 bytes of PCM per take |
| MIDI Channel | Omni or 1–16 |
| Note Grid | Off, 1/16 or 1/8 |
| Note Take | 1–16 bars or Until Stop |
| X | Arm sampling on the current track. X again finishes early or cancels if no frames arrived. Without a device X rescans. |
| Y | Reopen the latest captured sample for editing during this session. |
| Start | Play / stop song. The sampling clock runs independently. |

The capture callback fills a UI-allocated buffer. On stop, cap or unplug the
UI consumes the completed frames, writes a new `samples/HH.wav` and assigns a
fresh patch to the target track. Shared links are isolated. This changes
the sound of existing notes using the main instrument on that track.
The first two slots stay reserved for shipped percussion. Populated slots
02–3F, including imported WAVs and tapes, use stable **Rec 1–62** labels
(slot number minus one). Earlier custom patches stay in the song.

The editor opens on capture. Up/down selects a row, left/right edits.

- Trim Start / End moves in 10 ms steps. Hold Select for 1 ms.
- Normalise scales each output independently using its stereo peak.
- Slice Mode selects equal parts or transient detection. Slice Count sets
  1–8 parts or the maximum for transient mode. The waveform and gold cuts
  show the actual result. The detector uses a decaying peak with a 40 ms
  minimum separation. Soft or closely spaced attacks may be missed.
- A saves the result to new slots and patches. B backs out without changing
  the raw WAV. One result is a pitched sample. Multiple results form a pad
  map on the selected track. Use Menu → Keys to play. A different SOUND
  preset clears that map. Save the song to retain the assignment. Files
  remain shared across songs. Insufficient slots, patches or pattern space
  reject the edit. Failed batches remove their newly created files.

### Keys, MIDI and overdubs

| Pad | Up | Down | Left | Right | A | B | X | Y |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Scale degree from the song root | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| Slice when mapped | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| Corresponding MIDI slice key | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 |

Hold for duration. L/R shifts pitched pads down/up by octaves, with page
changes suspended. The hint bar follows the scale and octave. Mapped pads
trigger their own patch at C4. Unmapped pads play scale degrees. External
notes outside the slice map retain their incoming pitch for live playing.
Existing phrase lock applies on tracker replay of pitched notes.

MIDI works without opening Keys. The first readable `/dev/snd/midiC*D*` is
opened read-only and nonblocking. The reader scans every two seconds when
disconnected. Unplug releases sustained MIDI voices and clears pedal and
bend. PLAY shows the node and last accepted note. Velocity drives level,
CC64 holds until pedal up, and bend spans about ±2 semitones. Realtime
clock, start and stop are parsed and ignored. Transport uses the internal
clock. `BRICKSYNTH_MIDI_GLOB` overrides discovery, with relative paths resolved
from the app directory on normal launches.

The engine mixes six independent live voices through track processing.
The armed track remains the recording destination through a take. Playing
responds immediately. At completion the editor rounds note starts and ends
to the chosen grid, or to one engine tick (1/24 beat) with grid off.
GAT records note-off timing including pedal holds. Bend is audible in REC
and is outside the note data. A held note closes at take end or voice theft.
Stop, Select or End Notes closes a take early. A take holds up to 4096 note
starts. Fixed lengths count tempo units through tempo changes.

Overdubs use free lanes across each note's duration and preserve existing
notes. The editor creates missing chains and phrases and isolates repeated
occurrences. Existing songs wrap with the transport. A blank order grows a
chain of up to 16 bars before looping. Full lanes skip events with a count.
Insufficient storage rejects the transaction. Undo restores one completed
take while the pattern and link data remain unchanged, keeping unrelated
mix and patch changes. Song replacement clears undo history.

## Persistence

`settings.cfg.tmp` is written and renamed to `settings.cfg` beside the app.
An M5 mode-only file remains valid. Missing values take these defaults.

| Key | Default | Values |
| --- | --- | --- |
| mode | simple | simple / advanced |
| device | empty | SDL device name, remainder of the line including spaces |
| gain | 75 | 0–200 percent |
| channel | 0 | 0 omni, 1–16 |
| quantise | 1 | 0 off, 1 sixteenth, 2 eighth |
| count | 0 | 0–8 beats |
| threshold | 0 | 0–100 percent |
| seconds | 10 | 1–30 |
| bars | 4 | 0 until stopped, 1–16 |

Song saves remain v3 when possible. Pad maps, nonzero offsets or gates
above 255 require v4. Each v4 step or lane appends the tick offset 0–5.
Tempo requires offset zero. GAT can hold up to 65,535 ticks. The optional
`pads` record has a track number then 1–8 instrument numbers. Old songs
load with zero offsets and empty maps. All indices in files are decimal.
M5 binaries cannot read v4 files. Preserve an older copy for downgrade.

## Files changed

| Files | Changes |
| --- | --- |
| `src/engine/audio_io.h`, `jam.c`, `capture.c` | SPSC recording and monitor rings, WAV/RF64, short writes and checkpoints, meter, threshold, countdown, trim, normalisation and cuts |
| `src/engine/midi.h`, `midi.c` | SDL-independent byte parser and events |
| `src/engine/engine.h`, `engine.c`, `notes.c` | Live voices, sustain and bend, tempo timestamps, delayed triggers, scale pads, quantisation, copy-on-write overdub and undo |
| `src/engine/song.c` | Conditional v4 saves, pad maps and timing validation, legacy loading |
| `src/platform/devices.h`, `devices.c` | SDL capture adapter and nonblocking raw MIDI worker, glob override, disconnect and retry |
| `src/platform/queue.h` | Editor commands, dedicated MIDI SPSC lane, note completion mailbox, shared output block path |
| `src/platform/app.c`, `input.c` | Startup, timed REC demo option, common callback, shutdown and capture removal |
| `src/ui/ui.h`, `editor.c`, `draw.c` | Input and Keys states, two-column menu, shortcut handling, timing column, meters, waveform, indicators and hints |
| `src/ui/record.c`, `sampler.c` | Atomic settings, writer lifetime, live routing, arm/undo, device selection, sample handoff and transactional batch installation |
| `src/ui/simple.c`, `jobs.c` | Bank presets, isolated fresh instruments, pad-aware patch allocation and job cleanup |
| `Makefile`, `tests/record.c`, `tests/budget.c` | Pure C tests, short-write and long-stream fixtures, concurrent REC and monitor benchmark |
| `tests/ui.c`, `tests/screens.py` | Virtual capture, MIDI FIFO, controls, quit, WAV and screenshot checks |
| `README.md` | Performance guide, settings access and song compatibility |

## Verification

All required commands passed. Evidence and screenshots are in ignored
`build/` in this worktree. The original engine tests retain phrase PCM
`c29d9a0b` and demo PCM `d8ff59a9`.

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log) | Both passed. ASan and UBSan with recovery disabled. Includes M2–M5 timing, effects, mixing, generators, modulation, songs, queues, performance, tape and export. |
| MIDI and notes | Passed running status, interleaved clock/start/stop, zero velocity, SysEx, CC64, bend, velocity, all ten scales, one-bar automatic end, two-bar blank chain, tick playback and release, both grids, overdub isolation, capacity failure and undo. |
| Format and sampling | Passed v1–v3 migration and errors, v4 round trip and transactional malformed input, one beat at 120 BPM, threshold on right channel, length cap, monitor gain, trim, normalise, equal and transient cuts. |
| Streamer | 65.536 seconds retained. Consumer deliberately stalled 13 blocks on each of 24 wraps. Exactly 312 drops, every retained PCM sample checked, valid checkpoint and final size, atomic rename and sparse 4 GiB RF64 transition. An imposed file-size limit caused a partial write. The WAV recovered to the last complete stereo frame. |
| [make ui-test](../../build/ui.log) | M5 tests plus absent and present INPUT, SDL removal and page reopen, monitor, injected capture, trim, four slices, pad audio, preset cycle, Keys and undo, channel-filtered FIFO chord, note take, unplug release and rescan, Advanced access, settings reload, REC start/stop and quit. Two seconds yielded exactly 96,000 frames. Compared a recorded block against output during tape stop and monitoring. |
| [Additional sanitized UI](../../build/ui-sanitize.log) | Passed with ASan/UBSan and `-no-pie`. One [PIE invocation](../../build/ui-pie.log) exited with repeated DEADLYSIGNAL before test output and no diagnostic stack. The [unchanged executable](../../build/ui-pie-retry.log) passed on retry. The cause of that isolated failure is unconfirmed. |

### Real-time budget

Each workload renders 20 s at 48 kHz in 256-frame blocks. Stress uses
the same M5 generators, routes, voices, sends and live effects. All 24
sequencer voices were active in 3,638 of 3,750 blocks, with 2,602 triggers.
The third pass also injects stereo input, mixes at 80%, copies REC blocks
and runs a concurrent disk writer. Timing covers rendering and ring work,
excluding final join. The small difference between stress passes is within
run variation.

| Workload | Optimised seconds | Factor | Sanitised factor |
| --- | ---: | ---: | ---: |
| Demo | 0.2239 | 89.33× | 22.65× |
| M5 stress | 0.7041 | 28.41× | 11.51× |
| Stress with REC and monitor, zero drops | 0.6995 | 28.59× | 11.46× |

The [local baseline](../../build/baseline.log) was 29.94×. The M5 report gave
29.99×. The 90% floor is 26.991×. The new stress result is 5.3% below
the reported M5 factor. These are host results.

### Builds and desktop

Both build logs use `-O2 -std=c11 -Wall -Wextra -ffp-contract=off`.
[ELF evidence](../../build/elf.log) from file, stat and readelf shows exactly
`libSDL2-2.0.so.0`, `libm.so.6` and `libc.so.6` as direct dependencies.

| Command | ELF | Bytes | Warnings | GLIBC requirements |
| --- | --- | ---: | ---: | --- |
| [./build.sh](../../build/arm.log) | aarch64 | 185424 | 0 | 2.17, 2.27, 2.29 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 189296 | 0 | 2.2.5, 2.3, 2.7, 2.14, 2.27, 2.29 |

[Simple desktop run](../../build/run.log) used X11 and a private PipeWire graph
with just a clock driver and stereo null sink. See the local
[launcher](../../build/pw/run.sh) and [configuration](../../build/pw/bs.conf).
`BRICKSYNTH_DEMO_REC=1` enabled REC for `--demo 15`. MIDI was restricted
to a worktree glob. The app logged 15,032 ms through shutdown, 720,384
frames, peak 0.6651, maximum callback 0.514 ms against 5.33 ms, zero
overruns and zero drops. The earlier [dummy run](../../build/dummy.log) also
had zero overruns and drops but its simulated clock ran about 3% fast.

[WAV and crash checks](../../build/check.log) verified the [normal WAV](../../build/desktop/exports/jam-0003.wav)
with Python wave. A separate dummy process was killed after 3.2 seconds.
The remaining [temporary file](../../build/desktop/exports/jam-0004.wav.tmp)
exposed the last checkpoint, exactly 96,000 readable frames.

### Screenshots

The UI suite generated 25 PNGs at 1024×768. The new ones show
[REC active](../../build/rec.png), [INPUT with meter](../../build/input.png),
[no input](../../build/no-input.png), [slice editor](../../build/slices.png),
[Keys and hint bar](../../build/keys.png) and [MIDI line](../../build/midi.png).
Also see [Simple menu](../../build/menu.png), [Advanced menu](../../build/advanced-menu.png)
and [Phrase timing](../../build/phrase.png).

## Device checklist for the orchestrator

1. Preserve existing songs, settings, button map and bank. Launch the ARM
   build on the Brick with no USB device. Check Simple PLAY, physical Menu
   + Start without quitting, the two-column menu and INPUT's absent message.
   Verify both shoulder bindings, octave changes and hint legibility.
2. Set the FP-60X USB driver to Generic, connect via USB host and reopen
   INPUT. Check that the piano capture name is selectable, the meter follows
   playing and handheld output remains available. Begin with monitoring off
   and low output volume. Check stereo, latency and clipping as gain rises.
3. Confirm the MIDI node appears within a few seconds. Play soft and loud
   chords on a Tracker tile. Check pedal down/up, release tails, channel
   filter and Omni. Test bend with a controller that transmits it.
4. Arm two bars with Select in Keys. Play a phrase with pedal and pads.
   Check replay, gate lengths, 1/16, 1/8 and Off, a second overdub, undo
   and save/reload. Verify that only the intended occurrence changed.
5. Sample with a four-beat count and nonzero threshold. Check early stop
   and cap, trim, normalise, equal slices and transient cuts on sharp attacks.
   Play the mapped pads and C4 upward. Restart and check device preference,
   gain, MIDI filter, grid, sample files and song pad map.
6. Record a jam with monitoring, MIDI, mutes, repeat, sweep and tape stop.
   Check the saved WAV by listening, elapsed duration, drop count and callback
   log. Quit during REC and verify finalisation. Run a longer session under
   load to check flash throughput, independent clock drift and heat.
7. Disconnect USB while holding a sustained chord and while sampling.
   Verify releases, monitor shutoff, partial sample handling and uninterrupted
   playback. Reconnect, wait for MIDI and re-enter INPUT. Repeat from Advanced.

Physical USB enumeration, SDL/ALSA conversion on TinaLinux, handheld
performance, real-time listening, long-term drift and behaviour on a
genuinely full card remain unverified. The short-write test used a process
limit and the RF64 test used a sparse file. External clock following is
intentionally disabled.
