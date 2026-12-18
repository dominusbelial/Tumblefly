<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M67c · Second Llanos study

Start quietly. Keep the same volume between takes. The instruments and
notes are synthesized from original Tracker grids. Each stereo 48 kHz
WAV has an editable song with the same stem. No sample pack is needed.

1. Play [extras.wav](../../build/m67c/extras.wav) or load
   [extras.tfly](../../build/m67c/extras.tfly) in a spare user slot.
   Each bar lasts a second. T1 Requinto calls, T2 Bandola Andina answers.
   Then T3 Furruco, T4 Carraca, T5 Tambora and T6 Classical Guitar each
   get a bar. At 6 s listen for the rubbed bass under the drum.
   The leads return at 8 s. T6 changes to Tiple at 9 s. Can you still
   hear the scrape and the last stopped chord on the small speaker?
2. Compare [Requinto](../../build/m67c/requinto.wav) with
   [Tiple](../../build/m67c/tiple.wav), then
   [Andina](../../build/m67c/andina.wav) with
   [Mandolin](../../build/m67c/mandolin.wav). Same eight notes at
   Level 85, repeated at 2 s with Snap raised from 0 to 76. Listen for
   the octave colour on the low D of Tiple and the attack on the upper B.
   [Six courses](../../build/m67c/six.wav) walks the Andina open strings
   four times, then sweeps them down and up over 16 ms.
3. Try the three drum takes. Each repeats the same bar at Level 40,
   70 and 100. Two taps on MIDI 60 precede a longer hold on 61.
   On [Furruco](../../build/m67c/furruco.wav) listen for the change in
   grip and whether the low pulse survives at arm’s length.
   On [Carraca](../../build/m67c/carraca.wav) compare the loose teeth
   after the knock to the accelerating contacts across the three scrapes.
   On [Tambora](../../build/m67c/tambora.wav) listen for the contrast
   between the two head strokes and the last wooden aro.

Run `make extras-listen` to recreate `build/m67c/listen.tar.gz`.
`probes.tsv` lists duration, peak dBFS, maximum momentary LUFS before
and after a 150 Hz high-pass, attacks and peak lanes. The filter is a
speaker approximation. `takes.sha256` covers the audio and grids.
