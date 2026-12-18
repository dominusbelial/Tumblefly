<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Courante · Listening guide

J. S. Bach, Cello Suite No. 2 in D minor, BWV 1008, III. Courante.
[Play the arrangement](../../build/m66/courante.wav) or open **Menu → Load Song → COURANTE**, one step right of WINTER. Press **A** twice and **Start**. With captions on, tap **L** from PLAY to follow both lines in VIEW.

## Hear the change of instrument

Compare the same sixteen bars at quarter = 108 and A440, with no added basses. Both excerpts include the pickup and four seconds for release.

| Take | What to follow | LUFS | dBTP |
| --- | --- | ---: | ---: |
| [11-String Guitar](../../build/m66/courante-guitar.wav) | The opening D twice, then the space between attacks as the notes fall away | −16.0 | −7.4 |
| [Cello](../../build/m66/courante-cello.wav) | The original register, an octave lower. Listen for the bow sustaining the first chord | −16.1 | −5.2 |

The tracks use different gates, register and mix levels. Neither excerpt has been normalized. For a second comparison, play the [full mix](../../build/m66/courante.wav) and mute T2 in the [song](../../app/songs/courante.tfly), or compare the [T1 cello line on guitar](../../build/m66/courante-T1.wav) with the [T2 open basses](../../build/m66/courante-T2.wav). T2 has long silences. Keep the same volume when returning to the full mix.

## Follow the repeats

| Time | Scene | Listen for |
| --- | --- | --- |
| 0:00.000 | A · 1–16 | The first low D enters just after the pickup. At 0:13.47 the upper notes climb while F keeps returning below. |
| 0:26.667 | B · 1–16 | A lighter return. At 0:36.81 listen for the repeated low B♭ between the changing notes. |
| 0:53.333 | C · 17–32 | E starts the second half. The bass answers on D and C. Around 1:06.81 the repeated G is the upper voice. |
| 1:20.000 | D · 17–32 | At 1:36.81 the line leaps up to the high G. The closing low D at 1:46.25 has an extra D an octave below. |
| 1:46.667 | Stop | The export runs through 1:50.667 to include the release. |

The full master measures −15.9 LUFS integrated and −5.9 dBTP. All WAVs are 48 kHz, 24-bit stereo. Rebuild with `./build.sh desktop` and `make courante-listen`. [Hashes](../../build/m66/takes.sha256) · [Score and test notes](TF-M66-REPORT.md) · [Sources](../../CREDITS)
