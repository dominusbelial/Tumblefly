<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF82 · DNA

## Playing it

Load [DNA](../../app/songs/dna.tfly), fourteen places right of 16. It runs for 20 bars at
120 BPM in D minor pentatonic, with seed 174. On T1, E joins D on the same Moon harp
about 15 seconds in. T2 plays a slower, narrower collagen figure on marimba. Both patches
have their own pan and send levels. No pack is needed. Save edits in a numbered slot.

I put DNA in **Write** on page five because the sequence supplies the score. Every triplet
has a fixed reading until a letter changes. Simple SOUND offers DNA, Speed and Mutation.
[The manual](../MANUAL.md#play-a-gene) covers the other settings, the stick and button
controls, privacy and file limits.

## Implementation choices

- Source 33, fields 346–355 and inputs 698–713 append to the existing tables.
  `#tf-dna` and `#tf-dna-mod` are a new family. The previous Weather record keeps its width.
  The unmodified reader loaded and rendered the example, ignoring the new comments.
- The track grid supplies six instants per codon. A one-base shift takes two, a half step
  takes three. Both heads use the same packed letters, including the one or two bases
  read ahead. D starts at 390. E starts at 568, exactly 59 codons and a base later, and
  ends at 843. It never gets a separate copy. Selecting E and advancing to G leaves G
  solo. The optional +1 and +2 readings elsewhere are labelled musical.
- The sketch's standard code, Kyte–Doolittle order and playing groups feed
  `generate_note`. A five-note scale with the default range gives 13 scale positions.
  Very wide custom tunings reserve space for both voices in the 0–127 note range.
  The shared engine supplies instruments, lock, harmony follow, arpeggiation, note takes,
  phrase capture, MIDI and stems. Harmony reads the progression or preview. There is no
  source-to-chord input, so DNA does not propose chords from letter counts.
- Mutation uses the track's seeded stream and a packed XOR mask. Each visited letter
  gets one chance per pass. A new stop cannot truncate the first quarter of the selected
  window. E has its own protected first quarter. An actual stop plays low and long, then
  leaves a codon free. A short loop or a stretch with no stop wraps immediately.
  Silent means unchanged amino acid in the main frame. The other frame may hear a change.
- Button calls travel through the TF81 command queue with track and tool guards.
  A flick uses the shared pad mechanism. Neither gesture writes a counter into a song.
  Edits use the usual scene and undo paths. The stored sequence, settings and seed
  reproduce a pass. Save a note take to keep live interventions.
- File browsing and reading run on the UI side. A directory scan finds the adjacent
  filename, so there is no file list in the audio engine. Input is bounded to a 1 MiB
  regular file, validates ASCII and keeps at most 30,000 usable letters. It tests the
  three forward frames within each record, ties going to the first completed reading.
  With no complete reading it uses whole triplets of the first nonempty record.
- A song owns a bank of up to 16 distinct sequences shared by tracks and scenes. This bounds memory and avoids copying 30,000 letters into
  every track of every scene. Only referenced slots are emitted, including references in
  inactive settings. `#tf-bases` holds up to 96 packed bytes per line as hex. Offsets,
  lengths, padding and references are checked before replacing the open song. The file
  contains the selected reading, without headers, filenames or other FASTA records.
  Songs and backups containing private data must stay private.

## Sequence checks and listening copies

`python3 tools/dna.py | cmp - src/engine/dna_data.h` passed with the supplied local
downloads. The generator checks the FASTA accession and feature intervals for D, E, G
and J, the CDS accessions and gene names, complete reading boundaries, the collagen
triplets and HBB codon 7. The exact intervals are beside the packed arrays. The silk
excerpt uses codons 1–72 of the partial M92913.1 CDS. All 36 triplets of codons in
COL1A1 positions 182–289 begin with glycine. The terminal repeat is specified directly.

I rendered the candidates for 30 seconds before finalising the set. The numbers below
use the same patch and tempo. Rests count prolines on head one. Intervals are mean
absolute semitone distances, and repeats are consecutive equal attacks across voices.
The deliberately regular two-note chromosome end has no consecutive unisons.

| Reading | Notes/s | Rests | Interval | Repeats |
| --- | ---: | ---: | ---: | ---: |
| D with E | 6.10 | 5 | 13.45 | 8.8% |
| G | 4.13 | 7 | 9.45 | 21.1% |
| J | 3.90 | 9 | 10.98 | 28.4% |
| Silk | 3.77 | 23 | 2.89 | 59.8% |
| Collagen | 3.07 | 32 | 9.23 | 12.1% |
| GFP | 3.97 | 6 | 10.57 | 15.3% |
| HBB GAG | 4.03 | 5 | 10.99 | 18.3% |
| HBB GTG | 4.03 | 5 | 11.16 | 17.5% |
| INS | 4.10 | 6 | 9.27 | 21.3% |
| TTAGGG | 4.00 | 0 | 10.00 | 0.0% |

Silk has the most repeated notes, collagen the most rests and the two overlapping
heads the largest jumps. I kept both additional virus readings. The two HBB passes
have the same attack count and different intervals, as expected for a single pitch edit.

`make dna-listen` writes 12 stereo 48 kHz PCM16 files and `listen/LIST.md` outside
version control. The other two takes are a 32-second mutation ramp and the 40-second
example. All samples checked finite, with peak magnitudes 0.389–0.690 and RMS
0.106–0.151. **Nobody has listened to these renders yet.**

## Screens

I inspected each of the nine TOOL panels and PLAY tiles in both SDL software layouts.
The sheets follow menu order, left to right and top to bottom. D shows both heads,
G the long phenylalanine label, collagen a rest and GFP the green strands. The small
PLAY tile uses a smaller font for long names.

[Full TOOL panels](TF82-tool.png) · [Small TOOL panels](TF82-tool-small.png) ·
[PLAY tiles](TF82-play.png) · [Small PLAY tiles](TF82-play-small.png)

![The HBB switch changes the middle letter and the pitch](TF82-hbb.png)
![A silent TTA to CTA change keeps leucine on F5](TF82-silent.png)

The renderer reuses the span batches for each colour. The example peaked at 87
draw calls over 257 NORMAL frames and 82 in SMALL. Software drawing took 375.7
and 213.2 microseconds per frame respectively on this host.

## Checks against d5143d0

I used separate build trees, reusing engine objects compiled once per flag set.
Tutorial targets rebuilt the instrumented engine translation unit. The complete
`make test` and `make sanitize` runs passed. ASan and UBSan ran with leak detection
off. A final seeded fuzz run replayed and saved 696 damaged songs and rejected 1,104.
The three requested builds emitted no compiler warnings.
The SDL platform and UI code used `-O2` and the release engine used `-O3`.
The separate `sanitize-ui` run also passed the smoke checks and stopped at
`view-eq.bmp`. That extra build produced a format-truncation warning at
`src/ui/auto_sample.c` line 47 under the sanitizer flags, reproduced by
compiling that file from the untouched base. I left it unchanged.

- The 36 pre-existing factory files and two fixtures were exported whole, at 48 kHz
  and 24 bits with stems and the same bundled samples. All 236 WAV files matched
  the base by SHA-256, including their headers. Existing shipped songs were untouched.
- The source suite exercised split renders, parameter limits, arpeggiator input,
  MIDI packets, note takes and undo. The 22-scale and chord sweeps passed, as did
  all 600 generator/instrument pairs. DNA produced identical PCM with 1- and
  509-frame blocks, 32 frame-exact triggers and 19 recorded notes. At 300 BPM with 4× track speed, 95% mutation
  and second voice enabled, 600 seconds produced 21,071 notes. Signal and finite
  audio checks passed. Each head has a 32 attacks/s cap. Left and right Steer
  each changed 64 of 600 dry blocks relative to neutral.
- DNA-specific tests cover exact E entry and stop, the breath, both HBB settings,
  frame offsets, high roots in 24 EDO, single-codon files, seed repeatability,
  accumulated and silent changes, early stops, restore, file limits, CR/LF/CRLF,
  scenes, malformed records and identical playback after removing the original file.
- `make ui-test` passed the UI smoke checks, 8,947 label layers with no collisions
  or overflows, and example comparisons. It stopped at the stored `view-eq.bmp`
  hash on this host, as did the untouched base. I continued the screen checks with
  hash mismatches logged in a scratch copy. Both builds had the same 23 mismatches.
  The subsequent audio, MIDI device and draw-call recipes passed separately.
  No stored hashes changed.
- Of 1,438 old BMPs, 29 differed in the final comparison. Two runs of the base also
  differed on 24 of these. The remaining transient difference was the percentage and
  bar in `small-progress`. **Intentional changes** are `tools-5`, `small-tools-5`,
  `stick-tracker` and `small-stick-tracker`. Page five gains DNA and the last
  tool in the stick sweep is now DNA. The new `dna-*` and `small-dna-*` captures
  cover load, picker, sound, file, silent, HBB GTG and both views of all nine choices.

## Cost

The packed built-ins total 799 bytes. Each file slot is 7,502 bytes. Each generator
keeps a bounded mask in the existing state union. No allocation, file I/O or locking
was added to rendering. Disabled tracks use the existing skip path.

| Host bytes | Base | TF82 |
| --- | ---: | ---: |
| Song | 3,477,032 | 3,602,504 |
| Engine | 9,522,200 | 9,684,088 |
| Generator | 5,888 | 10,392 |
| Scene for display | 1,320 | 1,320 |
| Queue | 80,585,016 | 83,047,960 |
| UI | 4,386,752 | 4,575,008 |

I ran `tests/budget.c` on the base before development and repeated it in pairs
with the final engine. The table gives the median throughput across four paired runs,
swapping disjoint CPU sets between runs. Both used the same host GCC flags
(`-O3 -fno-math-errno -ffp-contract=off`) and the bundled samples.
This shared machine was also running other tests. The two builds ran at the same
time to reduce the effect of load changes. These are multiples of real time.

| Eight tracks with recording and monitoring | Base | TF82 |
| --- | ---: | ---: |
| Original stress case | 34.84× | 35.01× |
| Models, full FX and granular | 22.91× | 22.85× |
| Weather with sounds, full FX and granular | 16.09× | 16.10× |
| Weather notes only, full FX and granular | 22.26× | 22.48× |
| DNA, full FX and granular | — | 22.44× |

The DNA case alternates D and silk at 240 BPM, eight codons per beat, second
voices on, 80% mutation and a modulation route per track. Each pass played 5,829
notes in 20 seconds, with 3,737 full polyphony blocks and no recording drops.
The range was 22.40–22.76×. The four final pairs had no late tutorial blocks. The small change on Models is within the spread of
the paired runs. The host measurements cannot establish the handheld CPU share.

## Open questions

- Listen for the balance of the upper voice, whether the silk stretch needs more
  contrast and whether the mutation ramp stays useful near the top.
- Check the smallest PLAY labels, controller feel and CPU on the handheld. This
  machine had no audio output, physical display, Docker or handheld. The reviewer
  still needs to run the container picture comparison and GCC 10 device build.
