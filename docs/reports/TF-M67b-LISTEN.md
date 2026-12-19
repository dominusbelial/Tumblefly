<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Zumba que zumba · listening guide

[Master](../../build/m67b/zumba.wav) · [Mono](../../build/m67b/zumba-mono.wav) · [150 Hz high-pass](../../build/m67b/zumba-hp150.wav) · [Editable song](../../app/songs/zumba.tfly)

Start quietly and keep one volume. Each turn of the D minor cycle lasts 13.714 seconds. Count six even eighths while tapping three quarter notes on 1, 3 and 5. Turn on **Menu → System → Captions**, then tap **L** during PLAY. Use ARRANGE to start directly at a letter.

| Start | Bars | Listen for |
| --- | --- | --- |
| 0:00.000 | 1–16 · A Llamado | [T2 Cuatro](../../build/m67b/zumba-T2.wav) and [T3 Maracas](../../build/m67b/zumba-T3.wav) alone. Can you hear one short downstroke on 3 and an upstroke on 6? The left hand hits both. |
| 0:13.714 | 17–48 · B Entra el arpa | [T1 Arpa](../../build/m67b/zumba-T1.wav) starts on D, leaves a space and springs back up from A. [T4 Bajo](../../build/m67b/zumba-T4.wav) lands on 1 and 5. Listen for the higher answer at 0:27.429. |
| 0:41.143 | 49–80 · C Subida | Follow the climbing harp. At 0:47.143 the right maraca sweeps under two separate left accents. At 0:54.857 the runs fill more of the bar. Keep tapping at the same speed. |
| 1:08.571 | 81–96 · D Carraspeo | [T5 Bordoneo](../../build/m67b/zumba-T5.wav) comes forward. Compare its short, hard attacks with T4. The bass sits out the third bar of each four to give the harp room. |
| 1:22.286 | 97–112 · E Respiro | Only cuatro stays under the conversation. [T6 Bandola](../../build/m67b/zumba-T6.wav) takes the first reply at 1:24.000. Listen for its shorter, stronger returning strokes. |
| 1:36.000 | 113–144 · F Remate | T5 returns with Snap at 100. From 1:49.714 catch three bursts of thirty-seconds in the harp. A7 breaks off early before a single stopped D minor at 2:02.571. |

Music ends at 2:03.429. The export holds four more seconds for decay. Compare the low attacks in D and F on the high-pass version and the dry T5 stem. Does the bass still leave room for the snap on a small speaker?

For the two feels side by side, try [Seis Derecho](../../build/m67b/seis-derecho.wav) with stops on 1 and 4, then [Gaban](../../build/m67b/gaban.wav) with stops on 3 and 6. [Zumba Start](../../build/m67b/zumba-start.wav) gives one full turn at 210 with T1 empty. Compare it with [the same backing at 9 ms](../../build/m67b/zumba-nine.wav). Do the four strings still register as one stroke at each width? [Playing guide](../MANUAL.md#zumba-que-zumba) · [Sources](../../CREDITS)

Run `./build.sh desktop` and `make zumba-listen` with FFmpeg available to regenerate the local WAVs and [hashes](../../build/m67b/takes.sha256).
