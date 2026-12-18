<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Listen to Goldberg Var. 1

[Master](../../build/m65/goldberg-1.wav) · [Right hand](../../build/m65/goldberg-1-T1.wav) · [Left hand](../../build/m65/goldberg-1-T2.wav) · [Player guide](../MANUAL.md#goldberg-var-1) · [Report](TF-M65-REPORT.md)

Run `./build.sh desktop` and `make goldberg-listen` to regenerate these
48 kHz, 24-bit files. The music lasts 96 seconds. The export leaves
four more seconds for release. Each printed bar lasts 1.5 seconds.

In **Load Song**, go **Right** once from WINTER, press **A** twice
and **Start**. Enable captions and tap **L** from PLAY to follow both
lines. Use ARRANGE to start at A, B, C or D.

| Time | Scene and printed bar | What to follow |
| --- | --- | --- |
| 0:00 | A · 1 | T1 curls around G. T2 answers with its own short figure while the G holds. |
| 0:06 | A · 5 | Listen for the same rhythm low down. T2 now carries the sixteenths. |
| 0:12 | A · 9 | T1 traces wide arches above an even left hand. |
| 0:18 | A · 13 | The low repeated F♯ and G belong to the right hand. Solo T1 to hear it leap under the left. |
| 0:24 | B · 1 | The first half returns with the same gates and pitches. Follow the bass to D this time. |
| 0:48 | C · 17 | A high answer starts the second half over the low D. |
| 0:53 | C · 20, beat 2 | T1 holds B as T2 climbs. Listen for the hands trading octaves in the next two bars. |
| 1:00 | C · 25 | The left hand runs for two bars, then yields to the right. |
| 1:12 | D · 17 | The second half returns. |
| 1:17 | D · 20, beat 2 | Compare 0:53. A brief C–B–C–B shake leads into the held note. This is the one editorial addition on the repeats. |
| 1:30 | D · 29 | The rising line leads to a high D. Follow both parts to the same G at 1:35.5. |

In the mono previews the low leaps in bars 13–14 came through as
short replies to the higher line. The shake was easiest to pick out
by alternating 0:53 and 1:17. The single 8′ keeps a similar attack
on both sides of the exchanges. The last unison sounds much more
exposed than the preceding runs.

| Signal | Integrated LUFS | LRA in LU | dBTP |
| --- | ---: | ---: | ---: |
| Master | −15.9 | 1.0 | −6.8 |
| T1 | −19.0 | 2.0 | −10.2 |
| T2 | −19.1 | 1.4 | −12.4 |
| Half-sum mono with dual-mono compensation | −15.9 | 1.0 | −6.8 |
| Master through 150 Hz high-pass | −16.8 | 1.6 | −8.3 |

[Meter log](../../build/final-listen.log) · [WAV hashes](../../build/m65/takes.sha256).
The mono sum and high-pass are monitoring checks only. On the Brick,
check whether the low D at the midpoint still has a clear attack and
whether the high notes near the end become tiring on the second pass.
