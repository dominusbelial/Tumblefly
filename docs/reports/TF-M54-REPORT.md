<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M54 · Baroque keyboards

Worktree `tf-m54`, baseline `0818d9b`. The two load-only songs and all
eight sounds run without a sound pack. [Listening notes](TF-M54-LISTEN.md)
cover the 16 WAVs in [build/m54](../../build/m54/). Use
`./build.sh desktop` then `make baroque-listen` to rebuild them.

## Playing

Open SOUND above All Settings and press X. Move left/right to Baroque,
up/down to a sound and A to load it. Below All Settings, adjust Pick
Position, Palm Mute, Register and Vel Sens. Changing between tangent and
quill resets sensitivity to 100 or 0 respectively. Zero fixes the attack
level of sounding notes. A silent step remains silent. Lute uses 57%
Palm Mute. Spinet and Virginal move the pick toward the end and the
middle respectively. Stretch belongs to ordinary Pluck.

In Keys, hold a pad and raise the left stick. Pressure affects the held
clavichord pads even with transport stopped. The plain stop starts at
rest. Bebung starts at 55% depth. In MODS, send a positive LFO to the
track's Bright destination for pressure on sequenced notes. Use the
plain stop when the low part of a modulation cycle should remove all
vibrato. This is shared pad pressure, with no MIDI aftertouch dependency.

Open SONG → Scale with A, press X, then highlight a well temperament.
L from 440 sets Baroque 415 in one step. R from 415 selects 432.
X on these rows changes the reference note from C through B. A applies
the three choices. The same controls work on a scene's scale. The
reference rotates the pattern of fifths independently of the song key.
The actual A4 frequency stays fixed.

From slot 16 in Menu → Load Song, five presses of Right reach BACH,
six reach BACH WTC. Press A twice and Start. Turn on Captions for the
registration and tuning cues. Save edits to a numbered slot.

## Scores and editorial decisions

Both works and both scans are public domain. The notes come from manual
reading of the printed Bach-Gesellschaft Ausgabe on IMSLP. I used
enlargements and local notehead/staff position estimates to check the
reading. There was no external digital encoding, recording or modern
performance edition. [CREDITS](../../CREDITS) accompanies the builds.

| Work | Edition and source | SHA-256 of original PDF |
| --- | --- | --- |
| English Suite No. 2 in A minor, BWV 807, Prélude | [IMSLP #02095](https://vmirror.imslp.org/files/imglnks/usimg/a/a8/IMSLP02095-BWV0807.pdf), Ernst Naumann, Band 45.1, Breitkopf und Härtel, Leipzig 1895, pp. 16–21 of 16–29 | `0acf0e64b5f30e5fc4f354a11864f033f3e6a061bffbbb81b02f2c881464cee9` |
| Well-Tempered Clavier II, No. 6 in D minor, BWV 875, Prelude | [IMSLP #02183](https://vmirror.imslp.org/files/imglnks/usimg/7/74/IMSLP02183-BWV0875.pdf), Franz Kroll, Band 14, Breitkopf und Härtel, Leipzig 1866, pp. 112–113 of 112–115 | `85c602afbbdfca5c71f3ef81a263b084a0d7fdcb56c1b10dc3fbf48d9a70b8e5` |

* **BWV 807** has 164 bars of 3/4 in A minor. The first bar includes
  the opening rest. No repeat signs. The written return starts in
  m. 110. The table shares mm. 2–53 with mm. 111–162 and spells out
  the approach and ending. A–K cover the movement. L adds mm. 1–4 on
  Clavichord Bebung with varying touch. I recommend keeping this
  separately captioned comparison in the same file so the owner can
  jump between A and L without changing tuning or mix. Stop after K
  for Bach alone.
* **BWV 875** has 61 bars of 3/4 in D minor, one flat, no repeat.
  The final D major chord ends the file. T1 and T2 carry the upper
  and lower lines, with additional lanes for held notes. Voices
  follow the beaming through changes of staff, particularly around
  mm. 34–39 and 52–53. There is no fugue.
* A dash joins a printed continuation to the previous gate. Slurs
  between distinct attacks keep those attacks. Accidentals that
  continue through a measure are repeated explicitly in the data.
  The WTC table assumes B-flat unless cancelled. The staff changes,
  ledger notes in the suite's bass sequence, overlapping stems and
  the inner parts at cadences deserve a second reader's attention.
* I realized ornaments on the beat. Short turns and mordents use
  paired thirty-seconds, including the parenthesized figure in
  BWV 807 m. 94 and the opening bass ornament of BWV 875. In the
  suite, m. 108 dips to the lower neighbour and m. 109 alternates
  D and C before returning to C. The offset attacks use lane 5
  (zero-based). These timings and auxiliary pitches are editorial.
* The numeric tempi are my choices from the written pulse and the
  density of sixteenths. I used no recording or historical metronome
  attribution. The suite moves at 132 quarter notes/min, about 8.8
  sixteenths/s. The denser two-part prelude runs at 112, about 7.5/s.
  The last four bars ramp to 108 and 98 respectively. Timing adds up
  to 8 ms of seeded delay in the approach to the suite return, the
  WTC section ending at m. 26 and the closing sections. The coda
  starts at 124.

Each section has one SEQUENCE row with chains of 16-step phrases and
an ARRANGE scene that recalls its sounds. Both songs use Werckmeister
III at 415 Hz with C as reference. In A minor this gives the related
C and G tonalities gentler major thirds. In D minor it contrasts a
narrow D–A with a pure F–C. This is a musical choice, with no claim
that Bach used this tuning or pitch for either work.

| Stop | BWV 807 bars | BWV 875 bars | Purpose |
| --- | --- | --- | --- |
| 8′+8′ | 1–35, 68–83, 145–164 | 1–17, 27–33, 53–61 | Weight in the opening, bass patterns and final answers |
| 8′ | 36–67, 84–109 | 18–26, 34–41 | Separate inner voices and leave space for the running bass |
| 8′+4′ | 110–144 | 42–52 | Bring out the return and the ascending sequences |
| Clavichord Bebung | 165–168 only | — | Compare touch and pressure after the movement |

## Design and changes by file

* `src/engine/engine.h`, `sound.c` and `engine.c` add a Pluck mode.
  The existing string delay line would need a second independently
  tuned delay for two choirs. These stops use two phase accumulators
  in the existing voice union, one lane and one filter per key.
  Differences of band-limited saw tables cancel harmonics at pick
  nodes. The attack band dies faster than the fundamental. A gentle
  low shelf gives the board some warmth. The second choir enters
  after 144 frames, at +4 cents or an octave up with lower gain.
  Palm Mute reduces brightness and ring time. Release adds a short
  jack noise and a roughly 155 Hz key return. Same-lane starts fade
  the previous output over 96 samples.
* The tangent is a fixed speaking endpoint while held, modeled by
  the harmonic spectrum with a weak fifth partial and a fast-decaying
  impact. Touch scales level and the bright band. Smoothed pressure
  raises the pitch centre and excites 5.5 Hz vibrato. Listing cloth
  suppresses the tail. This is a spectral approximation of the string
  and contact, without a mechanical force simulation.
* `presets.[ch]` append IDs 171–178 and put Baroque before the kits.
  `tuning.[ch]` walk the circle of fifths using exact comma fractions.
  Werckmeister divides the Pythagorean comma among C–G, G–D, D–A and
  B–F♯. Kirnberger splits the syntonic comma among C through E and
  places the schisma at F♯–C♯. Vallotti narrows six fifths from F,
  Young's second method from C. For the cent comparisons see
  [the published A-relative tables](https://www.hpschd.nu/tech/tun/cents.html)
  and [the Young II offsets](https://my.ptg.org/discussion/young-2-temperament).
  The two Young schemes are distinguished in
  [Young's 1799 letter](https://harpsichords.pbworks.com/f/Young.html).
* `song.c` keeps the format version and the existing Scala ID 13.
  Optional `#tf-well target id hz reference` uses IDs 14–17.
  `#tf-keyboard target instrument stop palm 0 [sensitivity]` uses
  Piece variants 7–11. Missing records retain existing behavior.
  Old readers skip both records and play ordinary Pluck in standard
  tuning. No heap allocation or lock was added to rendering.
* `src/platform/queue.h` and `src/ui/sticks.c` pass Keys pressure
  through a relaxed atomic separate from tracker steering.
  `src/ui/ui.h`, `editor.c`, `draw.c` and `small.h` cover the song
  list, tuning overlay, preset selection, controls, hints and help.
  `README.md` documents playing and file records.
* `tools/bach.c`, `tools/bwv807.inc` and `tools/bwv875.inc` generate
  `app/songs/bach.tfly` and `app/songs/bach-wtc.tfly`. `Makefile`
  adds the regeneration, listening and regression targets.
  `build.sh`, `tools/package.py` and `tests/packages.py` include and
  verify the songs and score credits. `tests/baroque.c` renders the
  comparisons and tests the synthesis, tuning, playback and cost.
  `tests/ui.c` and `tests/screens.py` add navigation and image tests.

## Verification

[Full test log](../../build/m54-logs/test-final.log) ·
[ASan and UBSan](../../build/m54-logs/san3.log) ·
[Final sanitized Bach tests](../../build/m54-logs/san-bach.log) ·
[UI](../../build/m54-logs/ui-final.log) ·
[Listening renders](../../build/m54-logs/listen.log)

* `make test`, `make sanitize`, `make ui-test` and `make baroque-listen`
  passed. I used GCC with the Makefile flags and reused engine objects
  per flag set for the full test and sanitizer runs. The normal run
  used a copy under this worktree's build directory to isolate the
  shared output names. Two initial sanitizer jobs terminated before
  completion. The full rerun passed. I reran the sanitized Baroque
  target after the last transcription and listening changes.
* The pitch sweep renders MIDI 29–89 on both mechanisms in equal and
  all four well temperaments, including all 12 reference rotations.
  The test reads the primary oscillator's phase advance over 512
  frames, checks for audible stem output and enforces ±1 cent. Each
  table is also checked against published whole-cent offsets. The
  deliberate pressure excursion measured −5.98 to +13.91 cents.
* The tests compare fixed-touch output bitwise at levels 25 and 100.
  They check second-choir entry and pitch, velocity-dependent energy
  and normalized first-difference energy, pressure from Keys and a
  sequenced LFO, and idle voices within 50 ms for quills and 16 ms
  for tangents. The tests cover the default releases. All eight met
  the M48a built-in level check without a clavichord exception.

| Preset | LUFS momentary | Peak dBFS |
| --- | ---: | ---: |
| Harpsichord 8′ | −17.70 | −10.51 |
| Harpsichord 8′+8′ | −18.34 | −10.67 |
| Harpsichord 8′+4′ | −18.29 | −11.88 |
| Harpsichord Lute | −18.54 | −8.22 |
| Clavichord | −18.28 | −9.72 |
| Clavichord Bebung | −18.28 | −9.72 |
| Spinet | −18.24 | −9.47 |
| Virginal | −17.91 | −13.61 |

### Music

The generator checks every voice's bar length and rejects overlapping
cells or gates that would be truncated by a scene. The test loads the
shipped songs and observes each new voice serial during actual playback
in 256-frame blocks. It compares note, global onset tick, gate ticks,
track and lane with the bar tables, consuming each expectation once.
The longest allowed timing delay plus a block is shorter than a tick.
Duration here means the sequencer gate, separate from the release tail.
Both songs regenerated byte for byte. Two engine passes matched on
stereo output and stem state, with no voice steals or limiter reduction.
Two independent desktop exports also matched on all five WAV files.

| Song | Bars | Attacks | Event mismatches | Music | Integrated | LRA | True peak |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [BACH](../../build/m54/bach.wav) | 164 + 4 | 3,143 including coda | 0 | 230.004 s | −16.0 LUFS | 2.7 LU | −3.4 dBTP |
| [BACH WTC](../../build/m54/bach-wtc.wav) | 61 | 1,080 | 0 | 98.473 s | −15.9 LUFS | 3.0 LU | −5.1 dBTP |

[FFmpeg EBU R128](../../build/m54-logs/meter.log) measured the complete
48 kHz, 24-bit exports including four seconds of room tail. The event
comparison establishes fidelity to the transcription. It cannot prove
that every hand-entered note matches the scan. I did not have an
independent licensed encoding or a second human proofreader.

### Performance

[Baseline](../../build/m54-logs/base.log) and
[after](../../build/m54-logs/test-final.log) are desktop runs of
`tests/budget.c`. A block of 256 frames at 48 kHz has 5.333 ms.

| Probe | 0818d9b | TF-M54 |
| --- | ---: | ---: |
| Owner 4 tools, 20 s | 115.00× | 110.55× |
| DEMO, 20 s | 133.76× | 131.26× |
| 8-track worst + REC + monitor | 46.22× | 45.57× |
| 8-track REC + monitor, VIEW off, two means | 113.899 / 113.956 µs | 116.294 / 115.311 µs |
| Same with VIEW on | 113.628 / 113.523 µs | 115.934 / 115.364 µs |
| Largest of those four maxima | 0.470 ms | 0.219 ms |
| Late / dropped | 0 / 0 | 0 / 0 |

The average callback was about 2% slower on this host. Other tests
were running at the same time. I would recheck that small difference
on the handheld. In the dedicated eight-note test, the mean cost of
a 256-frame block was 25.0 µs for 8′, 35.1 µs for 8′+8′ and 35.2 µs
for 8′+4′. Two choirs therefore add about 41% to that whole render.
The actual octave passages reached four active notes in the suite
and three in the WTC. In the listening run they averaged 14.4 and
14.6 µs with 25.2 and 19.8 µs maxima over 8,949 and 3,315 blocks
respectively. These desktop results leave ample callback time.
The device's 2.55 ms reference maximum remains to be measured.

### Compatibility, builds and screens

* Before and after SHA-256 manifests for 85 masters and stems from
  the 11 pre-existing songs and two fixtures match, including DEMO and
  all tutorials. Both [baseline](../../build/m54-logs/old.sha) and
  [current](../../build/m54-logs/new.sha) manifests hash to
  `84d2b1fd67fd630713fb19e3bcdc9265d0746ca78a1955097d4ce9c12a217a0a`.
  Representative BRICKSYNTH 2, 3 and 4 exports also matched. A fresh
  build of 0818d9b opened and rendered both new files with the expected
  fallback sounds.
* [./build.sh](../../build/m54-logs/brick.log) and
  [./build.sh desktop](../../build/m54-logs/desktop.log) passed with
  zero compiler warnings. The AArch64 ELF requires at most GLIBC_2.29
  and only libSDL2-2.0.so.0, libm.so.6 and libc.so.6.
  [make packages](../../build/m54-logs/packages.log) passed for all
  three archives, including credits, launchers and upgrade checks.
  ShellCheck was absent from PATH. I used the hash-verified Ubuntu
  package extracted locally under build, with no system installation.
* UI tests used dummy SDL and fake devices. All previous golden hashes
  remain unchanged. As with Kit Rock, legacy capture fixtures omit
  the additional category when drawing old catalog views. Navigation
  tests and the new preset capture exercise the full catalog.
  There are 27 new goldens, with normal, `small-` and `square-` PNGs
  for each of [presets](../../build/baroque-presets.png),
  [stops](../../build/baroque-register.png), [help](../../build/baroque-help.png),
  [Keys](../../build/baroque-keys.png), [tuning](../../build/baroque-tuning.png),
  [BACH load](../../build/baroque-bach.png), [BACH play](../../build/baroque-bach-play.png),
  [WTC load](../../build/baroque-wtc.png) and [WTC play](../../build/baroque-wtc-play.png).

## Handheld checks still open

No device, physical controls, audio hardware or listening session was
used. Please check whether the low-register board warmth and key return
are audible on the Brick speakers, whether the 4′ is too bright there,
and whether the calibrated left-stick range gives enough control over
Bebung. Measure callback maxima, drops and UI load with REC and VIEW
during H–I in BACH and F in BACH WTC. A second score reading would be
the most useful musical check before treating the tables as an edition.
