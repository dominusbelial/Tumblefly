<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56c listening guide

[Download the pack](../../build/m56c/listen.tar.gz) or run `make struck-listen`. Each of the 44 stereo WAVs has an editable song with the same stem. For the handheld, copy one song to an unused numbered slot such as `songs/16.tfly`. Save any existing work in that slot first. Use **Menu → Load Song**, choose the slot, press **A** twice and **Start**. No sound pack is needed.

Start quietly. Try the speaker and headphones at a fixed level. The notes use Vallotti, A4 at 415 Hz, reference C. The WAVs are 48 kHz PCM16 excerpts. The tracker exercises can loop. The [meter table](../../build/m56c/probes.tsv) gives peak, maximum momentary LUFS, the same measure through a 150 Hz high-pass, starts and peak occupied lanes. The files are unnormalized. The 2′ organ A example is particularly bright. The four-lane roll-B is the loudest by momentary level (−11.70 LUFS).

## First pass

1. Compare [76 BPM](../../build/m56c/roll-76.wav) and [156 BPM](../../build/m56c/roll-156.wav). Bar 1 alternates soft and hard timpani. Bar 2 rolls on F2 with X2, bar 3 rises a fifth to C3 with X3. Listen for a stable pitch through each swell. Bar 4 returns to F2 and stops abruptly with an 18 ms release. The faster study uses lower track volume to allow for the overlapping hits. In [the slower song](../../build/m56c/roll-76.tfly), inspect the alternating lanes and the level ramps.
2. Play [Fortepiano](../../build/m56c/forte-touch.wav) then [Grand](../../build/m56c/grand-touch.wav). At 0 s listen to the edge at levels 40, 70 and 100. At 2 s hear the repeated key, at 3 s bass octaves. At 4 and 6 s the same broken chord uses six lanes, first with short gates, then held until six OFF cells. Does the low register stay clear?
3. [Mandolin](../../build/m56c/tremolo.wav) plays an original exercise, two seconds each of single strokes, X2 and X3. Compare [Theorbo](../../build/m56c/theorbo-line.wav), [Archlute](../../build/m56c/archlute-line.wav) and [Harp](../../build/m56c/harp-sweep.wav) on the same bass line. At 3 s a six-note sweep is stopped. At 4.5 s it rings across six lanes.
4. [Chamber stops](../../build/m56c/ranks.wav) gives two seconds each to Gedackt 8′, Principal 4′, Fifteenth 2′ and Plenum. Follow the low note, two climbs and high note into the chord. Compare the dampers in [Celesta](../../build/m56c/celesta-line.wav) with the strike and tail in [Glockenspiel](../../build/m56c/glock-line.wav). Both climb C4–C8 by whole steps at levels 40, 70 and 100, starting at 0, 4 and 8 s.
5. [Bright Calls](../../build/m56c/bright-calls.wav) is also built in. Move **Right** seven times from slot 16. The pickup follows about two seconds of silence in each scene. Scene B starts at 20.77 s. Listen to T8 through both cadences. Theorbo is an editorial substitution for the 8′ keyboard. [Open both scenes](../../build/m56c/bright-calls.tfly) and solo T8 to check its release. The listening WAV ends at 43 s. Whole Song export includes the complete four-second tail.

## Choose the Winter continuo

All four files use bars 1–8 of RV 297 I at quarter note 76. The first printed bass part repeats F3 in eighths, moves to E natural for bar 5 and returns to F3. The figures are left unrealized. The repeated eighths alternate weight. See CREDITS for the edition.

| Compare | Harpsichord 8′ | Gedackt 8′ |
|---|---|---|
| Exposed bass | [Quill alone](../../build/m56c/bass-quill.wav) · [song](../../build/m56c/bass-quill.tfly) | [Organ and cello](../../build/m56c/bass-organ-cello.wav) · [song](../../build/m56c/bass-organ-cello.tfly) |
| Same five string tracks | [Quill](../../build/m56c/winter-quill.wav) · [song](../../build/m56c/winter-quill.tfly) | [Organ](../../build/m56c/winter-organ.wav) · [song](../../build/m56c/winter-organ.tfly) |

The exposed quill is raised to volume 74 for this comparison. The full versions keep T5 cello at 56 and T6 keyboard at 29. Only T6 changes sound. Compare the weight under the first violin entry and the space between bow attacks. Mute T5 to isolate the keyboard's contribution.

## Five-second plan comparisons

Play each `-A.wav` recipe followed by its `-B.wav` factory sound. Each pair shares the same keys, levels and gates. The first two seconds use sixteenths, followed by two longer notes. A and B here are file suffixes, independent of the scene letters in Bright Calls.

| File stem | A | B |
|---|---|---|
| timp / roll | Palm drum on F and C, single lane / four rotating lanes with X2 | Timpani with the same pattern |
| forte / grand | Clavichord / Soft keys | Fortepiano / Grand |
| mandolin | Double quill X2 | Mandolin X2 |
| theorbo / archlute | Harpsichord Lute / Fir guitar | Theorbo / Archlute |
| harp | Moon harp | Harp with more damping |
| gedackt / principal / two / organ | Chapel gain with the four plan registrations | Recalibrated chamber stops |
| celesta / glock | Still pool / Glass drop | Celesta / Glockenspiel |

For a second pass, compensate by ear for the difference in level, especially on the isolated organ ranks. Listen for differences in attack, beating and damping after release.
