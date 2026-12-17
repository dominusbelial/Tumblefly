<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# KIT DEMO · Rock

Run `make rock-listen` from the repository root. Start quietly with
`build/m53/rock.wav`. The band and stems play at engine level and can
be much louder than the comparison pairs. All WAVs are stereo PCM16 at
48 kHz. On the handheld open KIT DEMO and start at M in ARRANGE.

| Start in rock.wav | Listen for | Separate files |
|---|---|---|
| 0 s · M | The E–G–A–E groove, with the ride taking over from the hats and a six-tom fill. | `groove.wav`, `kit.wav` |
| 8 s · N | Crunch chords, played softly and then harder. | `1-dry.wav`, `1-amp.wav` |
| 12 s | Classic Lead bends up a tone, then holds a high E. | `2-dry.wav`, `2-amp.wav` |
| 16 s | Clean Chime lets the picked strings overlap. | `3-dry.wav`, `3-amp.wav` |
| 20 s | Power Chord alternates low fifths with rests. | `4-dry.wav`, `4-amp.wav` |
| 24 s | Bass Grit plays down to E1. Check the pick attack and weight of the low notes. | `5-dry.wav`, `5-amp.wav` |

Compare `groove.wav` with `groove-mono150.wav` for kick and bass definition.
The mono copy rolls off lows at 150 Hz as a rough small-speaker check.
Use the `groove-T*.wav` stems to isolate feet (1), snare and toms (2),
hats and ride (3), bass (4), rhythm (5), lead (6) and crashes (8).
The open hat at the end of bar one closes on the next downbeat.

The numbered pairs use the same two-bar performance with AMP off and on,
attenuated separately to −25 LUFS maximum momentary. `probes.tsv` gives
unscaled peak dBFS, full and high-passed loudness, starts, frames and
listening gain in dB. The continuous export includes four seconds for
release. Check repeat renders with `sha256sum -c waves.sha256` in the folder.
