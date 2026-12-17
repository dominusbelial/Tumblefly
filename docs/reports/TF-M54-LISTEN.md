<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Listening to the Baroque keyboards

All examples use A4 at 415 Hz. Keep playback gain constant for the
comparisons. Takes 01–10 use equal temperament. The dry examples leave
a short gap after each key release. Listen on headphones for the jack.

| WAV | What to listen for |
| --- | --- |
| 01-single | One 8′ choir, C major scale and triad. |
| 02-double | Same notes with the second 8′ at +4 cents, 3 ms late. Listen to the long chord. |
| 03-octave | The second choir is a quieter, brighter 4′. |
| 04-lute | The buff stop removes high partials and shortens the decay. |
| 05-clavichord | Tangent attack, quick drop into sustain and abrupt damping. |
| 06-bebung | The same scale and chord with pressure applied. |
| 07-spinet | Single choir with a pick close to the nut. |
| 08-virginal | Pick nearer the middle for a rounder sound. |
| 09-jacks | Six short Cs, C2 through C7. Listen just after each key comes up. |
| 10-touch | E4 at level 35, then 100, then 100 with Bebung. |
| 11-thirds | C major then F♯ major on one 8′. Each pair lasts 2.25 seconds. The order is equal, Werckmeister III, Kirnberger III, Vallotti, Young 1799. |
| bach | BWV 807, A minor. Listen at 2m29s for the 4′ return. The four-bar clavichord comparison begins around 3m44s. |
| bach-wtc | BWV 875, D minor, Prelude alone. The 4′ enters at about 1m06s. |

The Bach masters include four seconds to let the room die away.
The matching T1 and T2 files are isolated track exports. The suite
uses one track with independent note lanes. The D minor Prelude
splits the main lines between two tracks. See CREDITS in the repository
for the scores. Run `./build.sh desktop` and `make baroque-listen`
from the project root to regenerate this folder.
