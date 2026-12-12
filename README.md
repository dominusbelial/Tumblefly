# BrickSynth

BrickSynth is a four-track synthesizer and tracker for the TrimUI Brick Pro and desktop Linux.
Each track plays one voice. Chain and phrase numbers are shared, so editing a repeated phrase
changes every occurrence. The original eight-bar demo **Night Relay** uses all seven sound sources.

## Build and play

Run these commands from the checkout. Docker supplies both compiler environments and SDL2 headers.
The tests only need a Linux C11 compiler, Make, pthreads and libm.

```sh
make test
make sanitize
./build.sh desktop
build/desktop/bricksynth
```

Press **Enter** to start the song, **H** for controls, and hold **Esc** for one second to quit.
The x86-64 build uses the host SDL2 runtime. Use `--joystick` to enable joystick input on desktop.
The handheld build enables it by default.

```sh
./build.sh
```

The aarch64 app folder is `build/BrickSynth/`. It contains the executable, launcher, configuration,
samples and songs. The launcher writes `log.txt`. Both build modes create missing Docker images
automatically. To refresh the images after changing the recipes, run

```sh
docker build -t bricksynth-toolchain docker/
docker build -t bricksynth-desktop -f docker/Dockerfile.desktop docker/
```

Rebuilding refreshes the shipped configuration, demo and two samples. Keep custom bindings in
`app/buttons.cfg` and use other sample slots for your own material. Numbered songs and autosave
survive rebuilds. To exercise the editor and capture test screens in `build/`, run

```sh
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/src" bricksynth-desktop make ui-test
```

## Controls

Hold the modifier first. Arrows repeat when held. The mint highlight marks the cursor and the
gold arrow follows playback.

| Action | Handheld | Keyboard |
| --- | --- | --- |
| Move between rows and columns | D-pad | Arrows |
| Decrease / increase by one | A + left / right | Z + left / right |
| Increase / decrease by a larger amount | A + up / down | Z + up / down |
| Previous / next screen | Select + left / right | Space + left / right |
| Reset a field, clear a link or clear a note | B | X |
| Insert note-off in an empty note cell | B | X |
| Audition the selected step while held | X | C |
| Show or close help | Y | H |
| Play from the selected song row or stop | Start | Enter |
| Loop the selected phrase from stopped | A + Start | Z + Enter |
| Save to the selected file slot | Select + Y | Space + H |
| Load the selected slot, demo or new song | Select + B | Space + X |
| Exit after one second | Menu or Select + Start | Esc or Space + Enter |

### Write a pattern

1. On **Song**, go up three rows from row 00 to FILE. Choose NEW with A and the D-pad,
   then Select + B. Loading replaces unsaved edits. Pick a numbered file slot for the next save.
2. Move down to row 00, track 1. A + right links chain 00. Select + right opens **Chain**.
3. A + right links phrase 00. Select + right opens **Phrase**. A + right in an empty note
   cell inserts C4. Subsequent left/right edits change semitones and up/down changes octaves.
4. Move across to choose instrument, note volume, effect and value. Select + right opens
   **Instrument** for that step. Edit the sound, then hold X to preview. Preview uses the
   selected track, playing C4 for empty or off cells. Patch changes apply on the next trigger.
5. A + Start loops this phrase in isolation. Stop, then Start plays the full arrangement.
   Edit track volumes on MIX and starting tempo on BPM above the Song grid.

The first normal launch opens the demo. Later launches restore `songs/autosave.bsong`, written
on normal exit. Numbered slots use `songs/01.bsong` through `songs/16.bsong` and saving replaces
the selected slot. DEMO and NEW are load-only choices. Writes use a temporary file and rename.
A load error leaves the edited song intact. If startup rejects a damaged autosave, preserve it
under a different name to reopen the demo.

### Remap input

Edit `buttons.cfg` beside the executable and restart. Each non-comment line contains the action,
decimal joystick button (0–255), hat 0 direction (`up down left right`) and SDL key name. Use
`-` to disable a binding. Include all eleven actions once. The default Brick Pro button numbers
are **provisional**. The footer shows the last raw button, flags unmapped presses and displays
the hat bit mask.

## Playback and offline export

```sh
build/desktop/bricksynth --demo 16
build/desktop/bricksynth --render app/songs/demo.bsong build/night-relay.wav 16
```

The timed demo opens the window and audio stream, plays automatically and skips autosave.
The exit log counts callbacks exceeding their frame budget. Check backend error counters
separately for scheduling or output underruns. Offline export opens no window or sound device.
Both file arguments use the caller's working directory. Duration defaults to 30 seconds and
accepts whole seconds from 1 through 21600. Output is 48 kHz stereo 16-bit PCM.

The sequencer advances six ticks per step, four steps per beat. An integer accumulator carries
the fractional time between frames. Each song row spans its longest chain through the last
linked phrase. Interior gaps take time and an absent phrase releases that track. After the
last linked song row playback returns to row 00. Voices have individual ADSR envelopes,
resonant low-pass filters and stereo balance. A soft clipper bounds the master output.

## File formats

### Samples

Place files in `samples/` beside the binary as `00.wav` through `3F.wav` (uppercase hex digits).
Restart to reload the bank. Each file may be up to 8 MiB, little-endian RIFF/WAVE, integer
PCM format 1, 16-bit mono or stereo, up to 384 kHz. Samples play once at their native pitch
on C4 and use linear interpolation for rate and note changes. Missing or rejected slots are
silent and marked MISSING on sample instruments.

### Songs

A `.bsong` is a text file with one record per line. All file numbers are **decimal**.
The UI uses hexadecimal for row, chain, phrase, instrument and sample indices, and effect
values except tempo. Lines may contain up to 255 bytes before newline. Blank lines and lines
starting with `#` are ignored. Start with `BRICKSYNTH 1`, include a mix record and finish with
`end`. This minimal song plays middle C and releases it four steps later.

```text
BRICKSYNTH 1
mix 120 80 80 80 80
order 0 0 0
chain 0 0 0
step 0 0 60 0 90 0 0
step 0 4 128 0 100 0 0
end
```

| Record | Fields in order |
| --- | --- |
| `mix` | BPM 40–300, four track levels 0–100 |
| `order` | song row 0–15, track 0–3, chain 0–127 |
| `chain` | chain 0–127, position 0–15, phrase 0–127 |
| `step` | phrase 0–127, position 0–15, MIDI note 0–127 (−1 empty, 128 off), instrument 0–63, volume 0–100, effect ID, value |
| `inst` | instrument 0–63, type, gain, pan, attack, decay, sustain, release, cutoff, resonance, pulse width, FM ratio, FM index, sample slot |

Omitted links are empty. Omitted steps keep the voice playing. Empty notes can still apply
effects. Omitted instruments use the parameters `0 70 0 5 140 60 180 12000 10 50 2 25 0`.
Types 0–6 are sine, variable-width square, saw, triangle, noise, two-operator FM and sample.
Gain, sustain and resonance run 0–100. Pan runs −100 (left) to 100 (right). Envelope times
are 0–5000 ms, cutoff 30–20000 Hz, pulse width 1–99%, FM ratio 1–16, FM index 0–100
in tenths, and sample slot 0–63.

| ID | Command | Value and timing |
| --- | --- | --- |
| 0 | None | No effect |
| 1 | ARP | Hex XY cycles root, +X and +Y semitones every three ticks |
| 2 | PIT | Add signed cents on ticks 1–5, cumulative limit ±48 semitones |
| 3 | VOL | Add signed volume points on ticks 1–5, clamped to 0–100 |
| 4 | RTR | Restart on multiples of the interval 1–5 within this step |
| 5 | CUT | Silence immediately at tick 0–5 |
| 6 | BPM | Set tempo at tick 0, decimal 40–300 |

Non-tempo values occupy one byte (0–255). Signed slides use two's complement, so
`FC` on screen is 252 in the file and subtracts four per tick. For simultaneous tempo
commands the highest track number wins.

## Code and credits

The C11 engine in `src/engine/` owns the audio clock and voice state. SDL2 code in
`src/platform/` consumes a lock-free single-producer/single-consumer queue from the editor
in `src/ui/`. Only the audio thread mutates the running engine. Samples are immutable during
playback. The callback performs no file access, heap allocation or locking in application code.

BrickSynth is licensed under GPL-3.0-or-later. See [LICENSE](LICENSE). The original 5×7 glyphs
in [font.h](src/ui/font.h) are also dedicated to the public domain under CC0 1.0.
Night Relay, the mono kick and stereo snare were created for BrickSynth and ship under the
project license. Run `python3 tools/demo.py` from the root to regenerate them using the Python
standard library. SDL2 is dynamically linked. No external fonts are needed.
