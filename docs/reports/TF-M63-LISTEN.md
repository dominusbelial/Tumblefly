<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M63 · Listening to Horn Rondo

[Full stereo WAV](../../build/m63/horn-rondo.wav) · [Editable song](../../app/songs/horn-rondo.tfly) · [Track guide](../MANUAL.md#horn-rondo) · [Report](TF-M63-REPORT.md)

In **Menu → Load Song**, go **Right** once from WINTER, press **A** twice and press **Start**. For the two-line cues, turn on **System → Captions** and tap **L** from PLAY. Use ARRANGE to start at a letter. The times below are for continuous playback. Bar 0 contains the upbeat. Bars 1–205 count from the first full downbeat.

| Scene | WAV start | Score bars | What to follow |
| --- | ---: | ---: | --- |
| A | 0:00.000 | 0–15 | The first horn note comes at 0:00.893. Count six pulses on the same pitch. At 0:09.643 the violins take up the rhythm and the two pairs of winds join. |
| B | 0:17.143 | 16–37 | The orchestra finishes its answer. Listen for the pickup into the first solo episode and the short string strokes under the climb. |
| C | 0:40.714 | 38–54 | T7 holds B♭ under the broken chords. Listen for two rising horn runs after the sudden loud answers. |
| D | 0:58.929 | 55–67 | Follow T4 and T5 up and back down against the long bass note. T1 gives the pickup to the next refrain. |
| E | 1:12.857 | 68–82 | The hunting call returns. Compare the little flick up before the fourth eighth in bar 74 with bar 7. |
| F | 1:28.929 | 83–101 | Listen for the darker turn in the solo. T6 divides under the answering strings. |
| G | 1:49.286 | 102–112 | The first violins leap up while T1 rests. The horn comes back in long notes. |
| H | 2:01.071 | 113–127 | The familiar six pulses come back over the alternating bass. T2 and T3 fill in the harmony. |
| I | 2:17.143 | 128–144 | The opening of B returns, then the harmony changes to E♭ minor in bar 133. Listen for the oboes doubling the bass figure at 2:33.214. |
| J | 2:35.357 | 145–160 | T1 drops to low E♭. Listen for the tiny repeated notes in bars 149–152 and the rising horn in bar 155. |
| K | 2:52.500 | 161–169 | The orchestra repeats its answer. The solo descends in separated calls. |
| L | 3:02.143 | 170–182 | A held chord, then the last return. The solo hands the tune to the oboes and violins at 3:10.714. |
| M | 3:16.071 | 183–188 | T4 and T5 play rapid repeated bows while the horns sustain. Listen for the register rising in stages. |
| N | 3:22.500 | 189–205 | The coda starts quietly after the high chord. Compare the two downward sweeps with the final descent and the three closing chords. |

The last bar ends at 3:40.714. The export continues to **3:44.714** for release. To rebuild the 48 kHz, 24-bit WAV and seven isolated tracks, run `./build.sh desktop` and `make horn-rondo-listen`. The target renders twice and compares each pair.

Try the [solo](../../build/m63/horn-rondo-T1.wav) at 0:02.143 to compare the covered D4 with the next open F4. Then compare the [oboes](../../build/m63/horn-rondo-T2.wav) with the [ripieno horns](../../build/m63/horn-rondo-T3.wav) at 0:09.643. For a balance check, mute T7 in the song and bring it back during the minor episode.
