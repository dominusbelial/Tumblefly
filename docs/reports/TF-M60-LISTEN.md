<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Listening to Kellner’s D major Fantasia

[Full performance](../../build/m60/kellner.wav) · [Six upper courses](../../build/m60/kellner-T1.wav) · [Four bass courses](../../build/m60/kellner-T2.wav) · [Editable song](../../app/songs/kellner.tfly)

Open **Menu → Load Song** and move right once from WINTER to **KELLNER FANTASIA**. Press **A** twice and **Start**. With Captions enabled, tap **L** from PLAY to see both lines in VIEW. The two tracks are the hands’ work on a single lute. A bass figure can cross between tracks when the thumb reaches the sixth course.

## Follow the strings

Times refer to the 48 kHz, 24-bit stereo master. Bar numbers count the 50 measures across the four printed pages.

| Time | Scene · bar | Listen for |
| --- | --- | --- |
| 0:00.000 | A · 1 | Low D, then a second D an octave up. The line climbs to F♯ and folds back down the same strings. |
| 0:12.500 | A · 6 | The bass climbs from D to E to F♯. Listen for G, G♯ and A as the upper notes keep turning in pairs. Solo T2, then bring T1 back for the crossing. |
| 0:18.750 | A · 8 | A little space around the spread chord before the short descending run. |
| 0:27.500 | B · 12 | Count three large beats. The shape of the rising and falling figure stays almost the same while the bass changes. |
| 0:40.671 | C · 18 | The fast single notes give way to repeated chords. Listen for the lower string sounding just before its neighbours on the stronger strokes. |
| 0:59.132 | C · 22 | The top A stays put while the note just below it changes. The chords thin out to descending pairs at 1:08.363. |
| 1:12.978 | D · 25 | A long–short pattern starts the Arioso. Short bursts of fast notes follow, with audible gaps between them. |
| 1:58.496 | D · 36 | Compare the flourish here with its return at 2:06.772. Listen for the little upper note on the following B each time, then the change in the length of the last bass note. |
| 2:15.047 | E · 40 | The Vivace moves the fast notes across strings again. Follow the treble through the higher frets at 2:23.619. |
| 2:27.905 | E · 46 | A bell-like pattern floats above D, E, F♯ and G. T2 alone gives the staircase of four bass notes. |
| 2:34.333 | E · 49 | Two strings play D4 in unison above D3. The last descent echoes the opening, easing back into the low D. |
| 2:38.619 | End | Transport stops. The WAV includes four more seconds for release, ending at 2:42.619. |

## Compare the opening

These are the same 27.5 seconds with unchanged notes, levels, pan and room send. Start at low volume. The takes have no separate loudness normalisation.

| Both tracks or split | LUFS | dBTP |
| --- | ---: | ---: |
| [Archlute on both](../../build/m60/archlute.wav) | −15.0 | −2.6 |
| [Theorbo on both](../../build/m60/theorbo.wav) | −14.4 | −3.4 |
| [Archlute above, Theorbo below](../../build/m60/split.wav) | −14.8 | −2.4 |

At 0:12–0:19 compare the length of the low notes and how clearly the higher pairs separate. The third take is the registration in the song. The full master measures −16.2 LUFS, 5.7 LU range and −2.3 dBTP.

Run `./build.sh desktop` followed by `make kellner-listen` to rebuild all six WAVs in `build/m60/`. The target compares two full exports including stems and writes [checksums](../../build/m60/takes.sha256). See the [report](TF-M60-REPORT.md) for the score readings and hardware checks.
