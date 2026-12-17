<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56a · Bowed strings listening guide

Start quietly. Use one fixed volume for the first pass. The six-track mix has the highest peak. Each WAV is stereo PCM16 at 48 kHz. The five main studies also come as editable Tumblefly files with an extra bar for release. No sample pack needed.

## First pass

1. **solo-line.wav** and **section-line.wav**, 9 s each. At 0 s listen for separate strokes. At 1 s the bow shortens, then bounces at 1.5 s. At 2 s listen for two connected runs. At 4 s listen for the trill, at 5 s for two strings together, at 5.5 s for the brighter bridge sound and at 6 s for pressure rising and falling through a hold. Same notes, levels and control route. Compare a single centred player with two staggered, slightly detuned players at 35% vibrato depth.
2. **group-A.wav** and **group-B.wav**, 5 s each. Listen for the top two notes above both desks, viola, cello, violone and a four-note double harpsichord. Check for low-mid congestion on the Brick speaker. The keys are the same in both.
3. **winter-I-1-8.wav**, 26 s. Vivaldi, RV 297 I, opening eight bars. Hear the bass first, viola at 3.16 s, second violins at 6.32 s and principal plus first violins at 9.47 s. Listen to the repeated paired eighths and the bass moving down and back. This study ends before the solo runs.
4. **rain-II.wav**, 13 s. An original two-bar E-flat Largo texture. Listen for two quiet alternating pizzicato lines under the bowed line. Check whether the rain still speaks at low volume and whether the cantabile sounds continuous.

## Focused comparisons

Files use the pattern **solo-A.wav** and **solo-B.wav**. A recreates the M56 planning probe. B uses the new settings. These five-second exercises preserve the actual mix levels. For a timbre comparison, compensate by ear or use the difference in the full column in **probes.tsv**. For example, turn solo B down about 4 dB and violone B down about 6 dB. The table reports peak dBFS, maximum momentary LUFS, the same measure after a 150 Hz high-pass, event count and peak lanes observed at block ends.

| Pair | Listen for |
|---|---|
| stock, rosin | Sustained Violas versus Section, then Rosin versus Solo Violin |
| solo, bounce | Quick Rosin versus détaché and spiccato, especially the first four identical notes |
| slur, trill | Repeated bow attacks versus finger changes, with one extra gate tick for each join |
| double | Two simultaneous lines a fifth apart |
| vib, pressure | Ordinary Pitch modulation versus positive Bright modulation driving vibrato. Compare pressure B to solo B on the holds |
| amp | Glass Clean on the old and new solo sounds |
| tutti, viola, cello, violone | Desks and lower strings in their playing registers |
| amore | Long Room-treated Violas versus dry sympathetic strings |
| pizz | Factory level change only. The rain study also lowers the track volumes |

**open-off.wav** and **open-on.wav** isolate Ring on the same viola patch. D4, E-flat4, A4 and B-flat4 begin one second apart. With Ring on, listen for the D and A continuing after the bow lifts. With Ring off the ordinary envelope releases the whole tone.

The first decision is whether the exposed bow needs a more detailed friction model. Listen on headphones and the speaker for a buzzy steady note, an overly sharp attack, missing separation or a section that masks the solo.

## Source and reproduction

The opening uses the five public-domain Le Cène parts, Amsterdam 1725, plate 520, F-Pn scans IMSLP 310709–310713, printed pages 14, 12, 12, 8 and 9 respectively. The harpsichord doubles the written organ and cello line without a chord realization. Articulation, dynamics, quarter = 76 and Vallotti at 415 Hz are editorial. The other exercises are original. The archive includes CREDITS with the PDF digests.

Run `make bow-listen` from the project root to regenerate the pack. Verify the WAVs with `sha256sum -c waves.sha256` in the extracted directory.
