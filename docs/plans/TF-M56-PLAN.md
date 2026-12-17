<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56 · An orchestra for Winter

**Owner review · tf-m56 at c8f4308 · 17 December 2026**

I recommend **M56a bowed strings first**. Listen to one exposed line, the same line in a section, and the Largo texture before committing to the rest. Keep the M54 keyboard, add three shared wind and brass models in M56b, then finish the continuo, struck instruments and piano in M56c. Aim for **all three movements of RV 297** in M56d. Prove the score fits during M56a. A continuous six-track file needs more phrase storage than the Bach songs did.

This is a plan. All [46 listening probes](../../build/m56/listen.tar.gz) use the shipping engine and original exercises. No Winter notes have been entered. No engine, UI, song, preset, pack or device changes. Sound judgments below come from the signals and the synthesis code. Owner listening and new-model timings are open.

**Start quietly at one volume.** Compare [Violas](../../build/m56/stock.wav), [Rosin](../../build/m56/rosin.wav), [short solo](../../build/m56/solo.wav), [short section](../../build/m56/tutti.wav) and [six tracks](../../build/m56/group.wav). Listen for the front of each note, a bow change versus a reset, and whether the solo stays distinct above the bass. Then compare [alto](../../build/m56/alto.wav), [oboe](../../build/m56/oboe.wav), [clarino](../../build/m56/clarino.wav), [tremolo](../../build/m56/mandolin.wav) and [roll](../../build/m56/roll.wav). The bassoon attempt is especially loud.

## 1 · What the present instruments can do

[Source](../../build/m56/audit.c) · [rebuild script](../../build/m56/run.sh) · [measurements](../../build/m56/probes.tsv) · [WAV hashes](../../build/m56/waves.sha256) · [factory check](../../build/m56/factory.tsv). Run `bash build/m56/run.sh` from the root in this worktree. Everything under `build/m56/` is disposable and local. No optional pack, sample playback, performance data or external audio.

* Each link is five seconds, 48 kHz stereo PCM16. Fresh Tracker, seed 5601, Vallotti at 415 with reference C, 120 quarter notes/minute, volume 80, dry except where indicated. Sixteen sixteenths 125 ms apart, levels 90/75, GAT 4 of 6 ticks, then two 750 ms holds at 2 and 3 s and room for release. First four pitches repeat, then a short turn. MIDI roots below are sounding keys before tuning.
* **Full / HP** gives maximum momentary LUFS with and without low-end loss, in that order, from [the M48a meter](../../tools/levels.c) before quantization. HP applies a 150 Hz high-pass before K weighting. Windows are 400 ms every 50 ms. **Edge** is mono RMS through a one-pole 2.5 kHz high-pass relative to unfiltered mono over seconds 0–2, in dB. Nearer zero means more high-frequency energy. Root and level matter. These are phrase comparisons, separate from the single-note preset gate.
* Every WAV has 240,000 frames. The probes recorded zero steals, finite levels and no clipped master samples. The TSV adds sample peak, attack contrast, late energy, engine starts and peak occupied lanes sampled after blocks of up to 256 frames. The results cannot establish acoustic likeness.

### Bow and section

The seven Strings presets have three mechanisms. Violas, Cello dark, High silk, Rosin and Wide swell are Ensemble with attacks of 108, 69, 240, 28 and 760 ms. Pizzicato is Pluck. String box is a seven-oscillator Supersaw with 180 ms attack. At quarter = 156 a sixteenth lasts 96.15 ms. Even at zero spread and chorus, [section_frame](../../src/engine/sound.c) mixes one odd-harmonic wave and two phase-offset saws.

| Probe · root | Full / HP | Edge | Recipe and verdict |
|---|---:|---:|---|
| [Violas](../../build/m56/stock.wav) · 72 | −17.32 / −17.64 | −11.20 | Stock. Good held bed. The 83 ms gate closes before peak attack. |
| [Rosin](../../build/m56/rosin.wav) · 72 | −18.13 / −18.47 | −11.32 | Stock. Shorter rise, still a 225 ms release. |
| [Détaché](../../build/m56/solo.wav) · 72 | −20.32 / −20.43 | −8.17 | Rosin, 5/38 ms attack/release, spread and chorus 0, Bite 75, LP 3200. Clean gaps, fixed oscillator onset. No bow direction or body. |
| [Spiccato / sautillé](../../build/m56/bounce.wav) · 72 | −20.32 / −20.43 | −8.03 | 2/16 ms, GAT 2. Strong separation, no rebound or variation of contact. |
| [Slur](../../build/m56/slur.wav) · 72 | −19.61 / −19.71 | −8.25 | GAT 6 fills the step. All 18 attacks still restart phase, filter and envelope. |
| [Double stops](../../build/m56/double.wav) · 72 | −16.97 / −17.04 | −7.32 | Fifth on lane two, 36 starts, peak −11.02 dBFS. Keep ordinary polyphony. Independent attacks need coordinated bowing. |
| [Trill](../../build/m56/trill.wav) · 72 | −18.94 / −19.13 | −8.46 | Neighbour +2 on lane two, offset 3, GAT 3. All 32 rapid attacks plus two holds. Works rhythmically, each finger change re-bows. |
| [Pitch](../../build/m56/vib.wav) / [Bright](../../build/m56/pressure.wav) · 72 | −20.32 / −20.43 | −8.17 | 5.5 Hz sine, Pitch +1 gives ±12 cents before smoothing. Bright +100 is byte-identical to dry solo. Keys pressure currently targets tangents. |
| [Clean AMP](../../build/m56/amp.wav) · 72 | −20.12 / −20.22 | −8.44 | Glass Clean shifts edge by −0.27 dB. Colour after the track sum cannot supply separate bow transients. Leave AMP bypassed. |
| [Ripieno](../../build/m56/tutti.wav) · 72 | −17.58 / −17.73 | −10.13 | Solo recipe with spread 32, chorus 14. Useful fast mass, all players start together. |
| [Viola](../../build/m56/viola.wav) · 55 | −18.71 / −19.65 | −14.78 | Violas 9/60 ms. Clear inner pulse, same body in every register. |
| [Cello](../../build/m56/cello.wav) · 43 | −19.25 / −21.99 | −17.74 | Cello dark 12/85 ms, Ladder 1700. Weight, little bow noise. |
| [Violone](../../build/m56/violone.wav) · 31 | −22.40 / −26.94 | −23.07 | Same at 820 Hz, octave down. Weak speaker projection. Restore low mids before adding gain. |
| [Viola d’amore](../../build/m56/amore.wav) · 62 | −18.47 / −19.45 | −13.63 | Violas 9/880 ms, Room send 40. Audible tail, no pitch-selective sympathetic strings. |
| [Pizzicato](../../build/m56/pizz.wav) · 72 | −14.17 / −14.33 | −11.64 | Stock. Useful Largo articulation, 6.15 LU above the solo exercise. Start lower in the mix. |

First 12 ms versus 50–62 ms of the first note gives −18.84 dB for Violas, −12.87 for Rosin, −0.65 for the quick solo and +13.47 for bounce. The last value includes early release. Timing improves dramatically without a new model. The exposed slur, sustained tone and repeated bow remain the reasons to build one.

### Air, reed and lip

| Probe · root | Full / HP | Edge | Recipe and verdict |
|---|---:|---:|---|
| [Sopranino / flautino](../../build/m56/flautino.wav) · 84 | −16.60 / −16.64 | −7.20 | Piccolo Breath 18, Overblow 32. Clear upper whistle. Needs a small tongue transient. |
| [Alto recorder](../../build/m56/alto.wav) · 72 | −18.96 / −19.13 | −12.78 | Jet flute 10/12, attack 11 ms. Round core, little distinction from flute on a hold. |
| [Traverso](../../build/m56/traverso.wav) · 67 | −17.15 / −17.55 | −15.11 | Bamboo 44/9, LP 3300. Softer air, static register. |
| [Concert flute](../../build/m56/flute.wav) · 72 | −18.63 / −18.80 | −12.82 | Jet flute stock. −16.51 dB attack contrast. Keep the jet, speed up tonguing. |
| [Piccolo](../../build/m56/piccolo.wav) · 84 | −14.76 / −14.77 | −4.17 | Stock Overblow 88 heavily favours the octave. Check perceived pitch and loudness high up. |
| [Baroque oboe](../../build/m56/oboe.wav) · 67 | −18.66 / −18.78 | −9.29 | Sea reed bars 2/3 at 65/83, click and rotary off. Nasal harmonics, static organ sustain. |
| [Bassoon](../../build/m56/bassoon.wav) · 46 | −11.49 / −13.15 | −17.66 | Reed bass, cutoff 1450, sustain 75. Strong saw, excessive level, no resonant reed attack. |
| [Clarinet](../../build/m56/clarinet.wav) · 60 | −17.58 / −18.19 | −15.03 | Arc lead pulse width 50, LP 2100. Useful odd partials, no transition to a bright upper register. |
| [Natural trumpet](../../build/m56/clarino.wav) · 72 | −21.20 / −21.34 | −7.86 | Fanfare, 6 ms. Bright high triad calls. Lacks a lip settling into the partial. |
| [Natural horn](../../build/m56/horn.wav) · 48 | −21.29 / −23.43 | −16.16 | Velvet horn, 21 ms. Covered answer, no change of bell colour within the note. |
| [Valved horn](../../build/m56/valve-h.wav) · 53 | −20.67 / −21.53 | −13.78 | Add 800 Hz cutoff. Chromatic line works, same onset on every interval. |
| [Valved trumpet](../../build/m56/valve-t.wav) · 65 | −21.49 / −21.73 | −9.93 | Fanfare +800 Hz. Fast but thin, no level-dependent flare. |
| [Trombone](../../build/m56/bone.wav) · 46 | −21.08 / −22.91 | −18.21 | Tuba, 21 ms. Low weight. Needs a brighter bell and an intentional connected slide. |

All five brass trials remove spread and chorus and use 90 ms release. Natural calls use 0, 4, 7, 12 semitone figures. The tracker already permits any key. No natural-partial fingering constraints exist. Changing a cutoff or transposing a line cannot model valves.

### Courses, stops, hammers and skins

| Probe · root | Full / HP | Edge | Recipe and verdict |
|---|---:|---:|---|
| [Mandolin](../../build/m56/mandolin.wav) · 67 | −14.57 / −15.17 | −12.97 | Double quill, Pick 10, Vel Sens 100, X2. Two courses 3 ms and 4 cents apart in one lane. 34 starts, same pick direction and jack release. |
| [Theorbo](../../build/m56/theorbo.wav) · 43 | −14.03 / −17.48 | −25.60 | Harpsichord Lute, Palm 18, Vel Sens 100. Rounded bass, mechanical stop. Needs longer open basses. |
| [Archlute](../../build/m56/archlute.wav) · 55 | −18.29 / −19.28 | −17.21 | Fir guitar Palm 22. Plausible damped attack, single course only. |
| [Harp](../../build/m56/harp.wav) · 60 | −18.30 / −18.96 | −17.07 | Moon harp. Useful long string. Same-lane replacement cuts the previous note. Rotate lanes. |
| [Fortepiano](../../build/m56/forte.wav) · 60 | −17.48 / −18.37 | −16.74 | Clavichord. Touch changes the edge, immediate tangent damping loses the hammer tail. |
| [Grand](../../build/m56/grand.wav) · 60 | −17.33 / −18.02 | −17.47 | Soft keys FM. Good attack and decay outline, no unison beating or soundboard. |
| [Gedackt 8′](../../build/m56/gedackt.wav) · 60 | −14.73 / −15.37 | −18.20 | Chapel 96/0/14/0/0. Covered fundamental and third. |
| [Principal 4′](../../build/m56/principal.wav) · 60 | −14.70 / −14.85 | −11.82 | 0/95/0/0/27. Octave and its third harmonic. |
| [2′](../../build/m56/two.wav) · 60 | −13.24 / −13.28 | −7.84 | 0/0/0/96/0. Two octaves up, very exposed sine. |
| [Chamber mix](../../build/m56/organ.wav) · 60 | −17.69 / −18.15 | −14.67 | 96/58/14/32/0. Bars 1/2/3/4/6, click and rotary 0, 14/80 ms throughout. Presets suffice for a small organ. |
| [Timpani](../../build/m56/timp.wav) / [roll](../../build/m56/roll.wav) · 41 | −16.50 / −19.70 and −15.31 / −18.79 | −25.50 / −25.07 | Palm drum Tension 50, Damp 10, Strike 95, release 680, Trim 0. Root and fifth. X2 across four rotating steps reaches four lanes and −5.18 dBFS peak. Each second hit resets its lane. |
| [Celesta](../../build/m56/celesta.wav) · 72 | −17.17 / −17.34 | −11.46 | Still pool. Soft pitched modes, long undamped metal tail. |
| [Glockenspiel](../../build/m56/glock.wav) · 84 | −14.47 / −14.50 | −5.96 | Glass drop. Clear bright strike. Check extreme notes for folded or missing partials. |
| [8′](../../build/m56/quill.wav) / [8′+8′](../../build/m56/twin.wav) · 60 | −16.22 / −17.15 and −13.61 / −14.25 | −15.27 / −15.67 | Existing continuo. The second choir costs no extra lane. Lower its mix by roughly 2.6 dB for the first comparison. |

The fixed-frequency bars share one phase. They cannot produce independent chiff, wind sag or a large organ’s 16′ pedal on the same key. Use a lower lane if needed. The four skin ratios today are 1, 1.5933, 2.1355, 2.2954. Tension 50 gives exactly 1× fundamental. That is a useful tuning control even though the other modes suggest a hand drum.

## 2 · Which instruments earn their place

This is a **palette** test for possible future arrangements of public-domain compositions. Only Winter and the short showcase in §5 are proposed for transcription. Scoring references are for forces only. Check the actual printed edition before taking on any later work.

Each letter in an instrument column gives the first acceptable milestone, **0** for current, **a–c** for M56a–c, dot for unused. **Ready** shows cumulative timbral coverage after **a / b / c / d**. A plus means all listed colours are available. It says nothing about file capacity, voice counts, editorial completeness or a finished demo. A tilde means a reduction remains. Grouped columns list the required members in the key below.

| Work or selection | Solo | Str | Quill | Rec | Fl | Ob | Cl | Bn | Hn | Tp | Tb | Tim | Mnd | Harp | Pf | Org | Ready |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|---|
| [Handel · Sarabande, HWV 437](https://imslp.org/wiki/Suite_in_D_minor,_HWV_437_(Handel,_George_Frideric)) | . | . | 0 | . | . | . | . | . | . | . | . | . | . | . | . | . | ++++ |
| Pachelbel · Canon in D | a | a | 0 | . | . | . | . | . | . | . | . | . | . | . | . | . | ++++ |
| Corelli · Christmas Concerto | a | a | 0 | . | . | . | . | . | . | . | . | . | . | . | . | . | ++++ |
| [Winter](https://imslp.org/wiki/Winter_(Vivaldi,_Antonio)) · keyboard realization below | a | a | 0 | . | . | . | . | . | . | . | . | . | . | . | . | . | ++++ |
| [Brandenburg 2](https://imslp.org/wiki/Brandenburg_Concerto_No.2_in_F_major,_BWV_1047_(Bach,_Johann_Sebastian)) | a | a | 0 | b | . | b | . | . | . | b | . | . | . | . | . | . | ·+++ |
| Brandenburg 5 | a | a | 0 | . | b | . | . | . | . | . | . | . | . | . | . | . | ·+++ |
| [Mandolin Concerto RV 425](https://imslp.org/wiki/Mandolin_Concerto_in_C_major,_RV_425_(Vivaldi,_Antonio)) | . | a | 0 | . | . | . | . | . | . | . | . | . | c | . | . | . | ··++ |
| [BWV 565](https://imslp.org/wiki/Toccata_and_Fugue_in_D_minor,_BWV_565_(Bach,_Johann_Sebastian)) · organ | . | . | . | . | . | . | . | . | . | . | . | . | . | . | . | c | ··~~ |
| [Mozart · K.525](https://imslp.org/wiki/Eine_kleine_Nachtmusik_K.525_(Mozart,_Wolfgang_Amadeus)) | . | a | . | . | . | . | . | . | . | . | . | . | . | . | . | . | ++++ |
| [Clarinet Quintet K.581](https://imslp.org/wiki/Clarinet_Quintet_in_A_major,_K.581_(Mozart,_Wolfgang_Amadeus)) | a | a | . | . | . | . | b | . | . | . | . | . | . | . | . | . | ·+++ |
| [Clarinet Concerto K.622](https://en.wikipedia.org/wiki/Clarinet_Concerto_(Mozart)) | . | a | . | . | b | . | b | b | b | . | . | . | . | . | . | . | ·+++ |
| [Flute and Harp K.299](https://en.wikipedia.org/wiki/Concerto_for_Flute,_Harp,_and_Orchestra_(Mozart)) | . | a | . | . | b | b | . | . | b | . | . | . | . | c | . | . | ··++ |
| Mozart · K.331, Turkish March | . | . | . | . | . | . | . | . | . | . | . | . | . | . | c | . | ··++ |
| [Haydn · Surprise](https://en.wikipedia.org/wiki/Symphony_No._94_(Haydn)) | . | a | . | . | b | b | . | b | b | b | . | c | . | . | . | . | ··++ |
| [Beethoven · Fifth](https://en.wikipedia.org/wiki/Symphony_No._5_(Beethoven)) incl. finale | . | a | . | . | b¹ | b | b | b¹ | b | b | b | c | . | . | . | . | ··++¹ |
| [Schubert · Unfinished](https://en.wikipedia.org/wiki/Symphony_No._8_(Schubert)) · two completed movements | . | a | . | . | b | b | b | b | b | b | b | c | . | . | . | . | ··++ |
| [Trout Quintet](https://imslp.org/wiki/Piano_Quintet_'Trout',_D.667_(Schubert)) | a | a | . | . | . | . | . | . | . | . | . | . | . | . | c | . | ··++ |

Solo is exposed violin. Str covers the required subset of ripieno violins, viola, cello and bass, including the cello continuo in the Canon. Quill covers harpsichord or its continuo realization. Rec is recorder, Fl traverso or concert flute, Ob oboe, Cl clarinet including low extension, Bn bassoon, Hn horn, Tp trumpet, Tb trombone, Tim tuned timpani, Mnd mandolin, Pf period piano or grand, Org organ. Use natural brass for the period parts and offer valved colours for later arrangements. ¹ Include piccolo **and contrabassoon** for the finale. Give the latter the bassoon model with a lower bore setting and test it down to sounding B♭0. Without that test count this as a reduction. BWV 565 remains a chamber reduction even with octave pedal doubling.

**5 → 9 → 16 → 16** complete palettes out of 17 on those assumptions, including one already playable with M54. Fourteen use strings. Reeds and traverso unlock chamber and concertante works immediately. Timpani finish three orchestral rows and piano adds two. Give those priority over elaborating the organ. Valved brass, d’amore, flautino, lute courses and metal bars add useful colour at low incremental development cost if they share models. No dedicated symphonic organ, full pedal mechanism or valve simulation is justified by this sample.

## 3 · Instrument design and editing

Use existing kinds as the stored, audible fallback. The new sound selects an opt-in renderer. One sounding pitch normally uses one allocator voice, including multiple players or courses inside it. Independent parts remain independently playable. Put coefficient work at note start or the existing 64-frame control interval, interpolate changes, band-limit for the highest detuned partial and flush inaudible tails. Fixed storage in the Voice union, seeded by song, track and attack serial. No render allocations, file access or locks.

| Family and place in SOUND | Proposed sound and controls | Tracker performance and listening test |
|---|---|---|
| Bow · Strings, over Ensemble | Start with a band-limited saw blended with an odd wave, short filtered friction noise and two damped body resonances. Velocity drives hair noise and opening brightness as well as gain. Position moves from round fingerboard to bright bridge. Body selects violin, viola, cello or 16′ bass resonance tables. Test an actual friction delay loop off-line only if the exposed line still sounds static. | Stroke, Position, Rosin, Body, Players, Spread, Vibrato and Ring. Détaché 4–8 ms bite, gate 4–5/6. Spiccato 2–4 ms, gate 2–3. Sautillé alternates short accents and rebound time deterministically. Compare repeated notes at 76/120/156, 32nds, single bow scales, trills and two-note chords. Check gaps, adjacent-sample jumps and onset variation on stems. |
| Air jet · Winds, over Pipe | Keep the fractional delay, noise and periodic jet. Add a decaying tongue pulse and a pressure-dependent crossfade to the second harmonic. Recorder has a clean stable core, traverso a breathier attack, concert flute a smoother sustain, piccolo a lighter high register. | Breath, Overblow, Tongue and Register. Level opens the jet, short gate tongues it, linked notes preserve air. Play paired alto/flute holds, low/high leaps and a flautino/piccolo scale. Verify the fundamental survives and the delay stays stable at register boundaries. |
| Reed · Winds, over Pulse or Saw | One band-limited source blends odd and full spectra into two bore resonances with a short noisy start. Single reed favours odd harmonics below the break. Double reed has a narrow bright peak for oboe, a lower, broader pair for bassoon and contra. | Bore, Reed, Break, Air and Tongue. Level controls brightness, linked intervals cross the break smoothly, short gates leave breaths. Render same-pitch oboe/clarinet, low register, break crossings both ways, bassoon staccato and quiet sustains. Check output symmetry, spectral balance and register jumps. |
| Lip · Brass, over Ensemble | Reuse the reed source and resonators with a short pitch-settling envelope, a rounded low spectrum and a bright band that swells with level. Clarino locks quickly, horn blooms behind the attack, trombone opens lower. Natural and valved pairs use distinct onset and bell tables. | Bell, Bloom, Tongue, Settle and Slide. Enter concert pitches. Natural calls follow the chosen crook’s partials in the score, no automatic pitch snapping. Use full chromatic lines for valves, connected slide only when requested. Test calls against soft horn replies, a chromatic octave and a trombone glissando. |
| Courses · Pluck | Borrow M54’s two accumulators and pick nodes, independent decay and offset for a double course. Remove jack and key-return components. Mandolin has alternating picks, theorbo a long single bass below a split, archlute shorter paired treble. Keep Moon harp’s existing delay and stretch, adjust damping. | Course, Split, Pick, Palm, Ring. Level affects pick noise. X2/X3 for tremolo, alternating lanes for ringing basses and harp arpeggios, GAT for damping. Test 8/12/16 starts per second, detuned beats, stopped versus open courses, and six-note sweeps. |
| Chamber organ · Keys | Use the measured Organ bar recipes, recalibrate gain, no rotary or click. Offer 8′, 4′, 2′ and mixed presets. | Existing bars and ADSR. Level fixed in authored lines, GAT shapes breath between chords. Render isolated ranks, mixtures, low pedal and top octave. Verify frequency ratios 1/2/4 relative to the key and smooth high-rank suppression. No new record needed. |
| Hammer · Keys, over Pluck | Share M54’s two phases, faster high-band decay, a short hammer impact and board filter. Vary stiffness, small unison offset and tail by register. Fortepiano is shorter and more pointed, grand rounder and longer. No tangent pressure or quill click. | Hammer, Unison, Board, Damping. Velocity changes spectral slope. Gate and rotating lanes approximate pedal overlap, with explicit releases. Test three dynamics, repeated keys, bass octaves and six-lane broken chords. Defer sympathetic pedal simulation. |
| Kettle and bars · Mallet | Keep Membrane’s four resonators. Try tuned modes 1/1.5/2/2.5 with faster loss above the pitch, a soft mallet and a bounded residual on a repeated hit. Tune by note with Tension 50. Use existing Mallet with softer Vibes and shorter dampers for celesta, hard Crystal for glockenspiel. | Strike, Damp and existing Hardness/Ring. Alternate lanes with X2 or X3 and level ramps, never stack RTR. For tightly spaced repeats compare re-excitation against resetting, test tonic/fifth rolls at two tempi and abrupt damping. Sweep metal bars through the treble at three levels. Keep pure preset solutions where they pass. |

**Solo versus section.** One centred pitch with pressure-controlled vibrato for the solo sound, two internal phases at about ±3 cents for light ripieno, optional third at centre with outer players up to ±6 cents. Offset attacks by 0–4 ms and modulate bow noise independently. Sum to mono before track pan. Keep common timing exact on the short unisons. Give d’amore two quiet, pitch-selective sympathetic resonators driven by the bow, decaying after release within a bounded tail. Compare matching and nonmatching notes against the Room-only attempt. Use existing Pizzicato for the rain.

**One cell must still hold GAT and offset.** Use instrument slots as articulation overrides first. Store a family patch and linked, short, bouncing and bridge variants in separate slots, selectable from PHRASE’s instrument column. No new step field or FX code. A linked arrival inherits oscillator, vibrato and filter state from a compatible sounding predecessor on the track. Prefer the same lane, then a designated lane pair for offset ornaments. Hand off exactly once. Keep MIDI note identity and observable event serials. A tick processes a gate release before reading the next cell. Schedule the predecessor one tick past the join and consume that overlap on handoff. Start normally after a rest, incompatible sound, steal or scene cut. Reserve distinct pairs for double stops. Crossfade a finger change over 2–5 ms with no new bow noise. Only an explicit Slide requests portamento. Existing signed PITCH slides occupy the FX slot, so use them on continuation steps. Test that no unrelated held voice is captured.

**Pressure.** Keep M54’s Keys left-stick-up input and positive MODS → Bright depth, including sequenced automation by LFO. Smooth to 0–20 cents of symmetric 5–6 Hz vibrato, starting at rest, with less depth in section presets. A slow LFO can bring it in late. Keys pressure is shared across held pads. Preserve Bebung’s raised pitch centre and minimum depth on that instrument alone. Check flat pitch at zero, no DC pitch bias, phase continuity through links, and no modulation leaking onto another track.

**UI and persistence.** Simple stays unchanged. X on SOUND opens the existing picker. Add instruments to the indicated groups and one Winds group before kits, retaining category range tests and optional bank mapping. Put variant controls under All Settings with A + direction, A picker for lists above six, Select + B reset, Y help, gamepad hints, small and square layouts. No performer, ensemble, maker or brand labels. Append built-in IDs after 178, preserve existing IDs, kit ordering and sample slots. Extend the preset tables, recognition, preview, My Sounds, scene copy, Vary and undo tests together.

* Keep v7/v8. A proposed optional `#tf-orch scene instrument model articulation p1 p2 p3 p4 p5 p6` follows a compatible fallback patch. Base scene −1. One model byte, one articulation byte and six bytes 0–100 for model-specific settings in the order above, using existing controls for shared fields. Mirror it as optional `orch` in My Sounds. Plain preset edits use existing records. Missing or all-zero extension means legacy, omit on write. Reject duplicates, orphan records, incompatible types, invalid values, nonzero unused fields and conflicting Piece modes. Reader skips unknown comments in older builds, so an old resave loses extensions. Test actual fallback playback.
* Piece.variant has four bits, and existing comparisons at QUILL and TANGENT affect velocity, restarts and union access. Keep it separate. Never append those models to the old ranges. Preserve old floating-point order, serials, RNG, file text, preset recognition and disabled paths. Reserve memory before adding bytes to all 1,088 instrument copies. See §5.
* Every preset must pass [M48a](../reports/TF-M48a-REPORT.md) and `build/levels --check --kits`. Pitched Strings, Winds, Brass, Keys, Pluck and Mallet, including tuned timpani, target −18 ±1.5 LUFS at C4, level 100, volume 80, no sends, 0.8 s hold in 2 s. If filed as Bass use C2, −16 ±1.5 and HP150 ≥ −24. Require finite values and sample peak below 0 dBFS. Add the C2 bass check for violone and contra plus actual-register sweeps. Adjust gain, then integer trim and gain, then revisit the spectrum if HP fails. Keep all eight built-in kit checks at −15 ±1.5. The factory run passed for 179 built-ins, nine paired amps and eight kits. It cannot qualify proposed presets.

## 4 · Price the voices on the A53

The reference is the Brick on every feature and song. A faster Android device gets the same sounds and scores. All costs here are **µs per voice per 256 frames at 48 kHz**, unless marked otherwise.

**Measured anchors.** The orchestrator’s `~/Development/tumblefly-inputs/logs/brick-bench-m55.log` includes the isolated [budget.c](../../tests/budget.c) run. Subtracting the playing empty engine is already done there. Multiply ns/voice/sample by 0.256. Ensemble 188.43 → 48.24, Voice 165.21 → 42.29, Pipe 153.97 → 39.42, Pluck 145.77 → 37.32, Organ 174.91 → 44.78, Membrane 154.09 → 39.45, Mallet 153.51 → 39.30. The paired Saw run prices Ladder above LP by 8.66. Different runs vary. Do not divide whole-callback time by peak voices.

**Projected costs.** Start from the nearest measured oscillator or resonator. Allow roughly 5–10 µs for a short excitation or one extra filter, 10–20 for multiple resonators or additional phases. Round up for moving controls. For M54 stops the desktop double/single ratio is 3.747/2.575 ≈ 1.46. The brackets below are engineering allowances, not measured confidence intervals. The middle column is the cost of the *present approximation on this desktop* from [the proxy sweep](../../build/m56/desktop.tsv).

| Proposed instrument | Desktop proxy | Brick estimate | Cost assumption |
|---|---:|---:|---|
| Solo violin, all bow strokes | 3.36 | 50–60 | Voice-like body plus friction and pressure. Double stop 100–120. |
| Violin section I or II | 3.38 | 55–65 | Ensemble plus shared body. One lane per part. |
| Viola / cello / violone | 3.36 / 4.35 / 4.39 | 45–55 each | Solo core with simpler excitation, LP. No internal octave duplication. |
| Viola d’amore | 3.36 | 60–75 | Solo and two sympathetic modes. |
| Pizzicato | 4.01 | 45–55 | Existing delay plus Ladder. |
| Sopranino / alto recorder | 2.69 / 2.55 | 40–50 each | Pipe plus tongue. |
| Traverso / modern flute / piccolo | 2.56 / 2.54 / 2.70 | 40–50 each | Same jet, dynamic overblow. |
| Oboe / bassoon / clarinet / contra | 3.24 / 1.24 / 1.26 / — | 45–55 each | Voice-like two-formant path. Contra is a range extension to test. |
| Natural trumpet / natural horn | 3.38 / 4.36 | 45–55 each | Two resonances plus short pitch envelope. |
| Valved trumpet / valved horn / trombone | 3.37 / 4.36 / 3.34 | 45–55 each | Same model, no per-valve DSP. |
| Harpsichord 8′ / 8′+8′ or 8′+4′ | 2.58 / 3.75 (double) | 40–45 / 55–65 | M54 single and two-choir allowance. |
| Mandolin / theorbo / archlute | 3.75 / 2.58 / 2.06 | 55–65 / 40–45 bass, 55–65 paired / 55–65 | Shared course path. One tremolo lane, measure onset bursts separately. |
| Harp | 2.03 | 35–45 | Ordinary Pluck. |
| Chamber organ, all stops | 3.20–3.21 | 40–50 | Existing five bars, one filter. |
| Fortepiano / grand | 3.14 / 0.37 | 50–60 / 60–75 | One or two courses plus hammer. Cached FM understates the new cost. |
| Timpani / roll | 2.09 per lane | 40–50 / 80–200 total | Same four modes, two to four rolling lanes. |
| Celesta / glockenspiel | 2.09 / 2.09 | 35–45 each | Existing Mallet. |

**Repeatable measurement.** Built [the stock pack](../../build/brick-bench.tar.gz) with `make brick-bench-pack` and a [companion AArch64 probe](../../build/m56/proxy.tar.gz) using the same toolchain, Cortex-A53, C11, O3, no math errno, FP contraction off. The orchestrator can run the two standard binaries in the extracted stock tree, then `./audit-aarch64 bench` from the companion. The latter needs no assets. It uses the current recipes, 750 blocks, 32 notes over eight tracks, 64 ms retriggers, the same MIDI 45+t+5k pitches as the stock test and a paired empty run. It measures raw synth cost, omitting phrase FX, modulation and REC. No ARM binary was timed here.

Replace proxies with each real preset at M56a–c. Measure 1/8/16/24/32 voices, static, slurred, pressure, moving pitches, mass release, 32nd restarts and worst low-note attacks. Alternate dry and loaded runs three times. Log median incremental mean plus whole callback mean/p95/max, worst entry, occupancy, steals, skips, late blocks and REC drops. Include [metal_budget.c](../../tests/metal_budget.c) X2 at 220/240, VIEW off/on, simulated capture, REC, monitor, real scenes, cue jumps and transitions. Preserve the M12 empty-mixer subtraction and separate UI timing. Require paired desktop and on-device evidence before release.

**Guard.** One block lasts 5.333 ms. The M55 Brick X2 220 bypass was 1.453 ms mean, 2.196 p95, 2.745 max with 32 voices. Centred/stereo inserts cost 13.726/25.285 µs per track in batches of eight. One insert can be scalar. The existing eight-track REC + monitor run ranged 1.419–1.425 ms mean, max 5.228 ms with VIEW, zero late blocks. Some X2 amp sweeps already show late blocks. Keep the 1.76 ms mean (33%), 2.55 ms p95 **and** 2.55 ms reference maximum as distinct checks, zero overruns, zero drops and UI around 7–16%. Report every max excursion and repeat against baseline to isolate scheduling. Never claim a max pass from p95.

Reserve **450 µs** for transport, mixer, Room, queues, REC, VIEW and onset uncertainty in the first estimates. This is a planning allowance to replace with measured empty and scene runs. For perspective, 1,453 − 32 × 37.32 ≈ 259 µs on a different Pluck stress pattern. At a 65 µs upper price budget 20 active voices including tails, 17 at 75. A 32-voice all-heavy edit could reach 2.85 ms mean. Keep the existing allocator limit, show an advisory on expensive combinations like M55, leave audio unchanged. Prefer two-player sections, one body pair, LP, shorter damped tails and single choir in dense scenes. Make any lighter setting explicit, saved and identical across devices. Avoid long Fades that can double active engines.

For larger symphonies group related desks on lanes with per-cell instruments and shared mix. If still over budget, prototype reversible offline stem freeze by scene, with source hash, exact frame alignment, dry stems before sends, bounded prefetch, edit invalidation and original notes retained for export. Test loop/jump underruns and storage before depending on it. The 8 MiB sample limit rules out loading an entire stereo concerto as a single sample. Do not ship a slower path or omit a part to get a passing average.

## 5 · The scores, the grid and the mix

### Printed sources

Use the [IMSLP first-edition parts for RV 297](https://imslp.org/wiki/Winter_(Vivaldi,_Antonio)), Op. 8 no. 4, Amsterdam, Michel-Charles Le Cène, 1725, plate 520, F-Pn scans. I inspected the five printed parts and the opening of the showcase score. Pages below are printed numbers. Roman numerals identify movements. Both editions are listed as public domain. Record the PDF hashes, edition, pages and editorial changes in CREDITS with the eventual generator. [Local SHA-256 manifest](../../build/m56/scores.sha256).

| Part | IMSLP scan | I | II | III |
|---|---|---|---|---|
| Violino principale | [310709](https://vmirror.imslp.org/files/imglnks/usimg/4/40/IMSLP310709-PMLP126435-rv_297_violinos.pdf) | 14–15 | 16 | 16–17 |
| Violino primo | [310710](https://vmirror.imslp.org/files/imglnks/usimg/d/d4/IMSLP310710-PMLP126435-rv_297_violino1.pdf) | 12–13 | 13 | 14 |
| Violino secondo | [310711](https://vmirror.imslp.org/files/imglnks/usimg/e/e7/IMSLP310711-PMLP126435-rv_297_violino2.pdf) | 12–13 | 13 | 14 |
| Alto viola | [310712](https://vmirror.imslp.org/files/imglnks/usimg/7/76/IMSLP310712-PMLP126435-rv_297_viola.pdf) | 8 | 8–9 | 9 |
| Organo e violoncello | [310713](https://vmirror.imslp.org/files/imglnks/usimg/a/a2/IMSLP310713-PMLP126435-rv_297_continuo.pdf) | 9 | 10 | 10 |

Stop at the final double bar before Concerto V. The last part is figured bass headed **Organo e Violoncello**. A harpsichord realization and selective 16′ violone doubling are editorial choices. Keep a chamber-organ comparison for owner listening. Do not invent a separate printed cello or violone staff. At *tasto solo* play the bass alone on the keyboard, no added chords. Respect rests and the Largo’s soft bass. Check the old clefs, three-flat F minor notation, accidentals and multibar rests against the other parts.

**Showcase.** Use [IMSLP 02040](https://vmirror.imslp.org/files/imglnks/usimg/5/5d/IMSLP02040-BWV1047.pdf), Brandenburg Concerto 2 in F, BWV 1047, Bach-Gesellschaft XIX, Wilhelm Rust, Leipzig 1871, plate B.W. XIX, [catalogue pp. 31–56](https://imslp.org/wiki/Brandenburg_Concerto_No.2_in_F_major,_BWV_1047_(Bach,_Johann_Sebastian)), **printed pp. 33–34, PDF 3–4**. The opening brings together clarino, recorder, oboe, solo violin and ripieno. This avoids relying on a later concerto edition for a separate mandolin demo. No other season. No recording, MIDI, MusicXML, library transcription or modern edition as a note source for either piece.

### Winter as a complete song

Use [M54’s bar-table method](../../tools/bach.c). Read each part by hand to a common written-bar index, retain staff, page and cue letter, expand counted rests, make accidentals explicit and extend ties without another attack. Keep continuo realization, bow position, dynamics, ornaments, pulse and fermata timing in a separate editorial layer. Verify each part’s tick sum and cadences independently. Compare a second reading of the scans against the table. Agreement between renderer and generator alone cannot detect a misread note.

| Movement | Working length from the parts | Forces and direction |
|---|---|---|
| I · Allegro non molto, F minor | 63 × 4/4, quarter 76, **3:18.95** | Cello and bass pulse, staggered viola and two violin entries, solo joins and breaks free. Short repeated bows with bridge bite, stamping figures, quick slurred runs and chattering double stops. 16′ on weight-bearing tuttis. |
| II · Largo, E-flat major | 18 × 4/4, quarter 40, **1:48.00** | Cantabile solo and delayed vibrato over two distinct pizzicato violin lines, very soft held arco viola, quiet repeating cello and sparse 8′. Rest the violone. |
| III · Allegro, F minor | 153 × 3/8, dotted quarter 52, 19 bars of Lento at 30⅔, **3:11.79** | Solo on ice over a long bass pedal, tentative tutti, falling scales, triplets and cracked-ice rests. Thin to the written Lento, then attack the storm with short bows, running bass and full returns. |

**8:18.74** at these editorial tempi, plus four seconds export tail. Recount and check all joins during entry before freezing the timings. No added interludes or unmarked repeats. The Lento is printed in III. The mm. 101–119 count also agrees with the [study of the lettered cues](https://www.cini.it/wp-content/uploads/2025/03/Studi-vivaldiani-24-%E2%80%93-2024-Corretto.pdf#page=73). Keep this change audible.

**Grid.** I–II use normal 16-step common time. Six ticks per step permit two thirty-seconds at offsets 0/3, or thirds at 0/2/4. Alternate lanes when a cell already has a start. III has no native 3/8. Use one 3/4 tracker bar per printed bar at twice the printed quarter BPM, i.e. **156**, then **92**, then **156**. Each written eighth lasts 24 ticks, sixteenth 12, thirty-second 6 and triplet sixteenth 8. This keeps the 19-bar Lento, scene jumps and final odd bar exact. Caption the conversion. Reject unrepresentable divisions instead of rounding silently. For finer divisions in I, try a double-rate solo track and account for extra links or split the row. Check the fast figures against the printed beams first.

**Registration and stems.** T1 solo centre, T2 violin I −30, T3 violin II +28, T4 viola −12, T5 cello +9 with a separate violone instrument on lane 2 one octave below where playable, T6 keyboard +16. T7 and T8 free for independent bass balance or overflow. Use one internal section voice per pitch. Start from volume 62 solo, 38 per ripieno track, back the pizzicato and double quill down first. Room sends 12–19, no AMP, Pump or Glue, no swing, pitch lock, Follow or random timing. Vallotti A4 415 reference C throughout, root F or E-flat per scene. This is a common tuning choice for the arrangement, without a historical attribution. Compare Werckmeister III in F minor by ear. Aim at −16 ±0.5 integrated LUFS over the complete 48 kHz 24-bit export including tail, ≤ −2 dBTP, limiter armed with zero reduction. Preserve the quieter Largo. Check EBU R128, mono fold, stems and HP150.

The [current six-track exercise](../../build/m56/group.wav) gives **150 starts, 11 peak occupied voices, zero steals, −13.32 LUFS momentary, −3.44 dBFS peak**. Its 2+1+1+1+2+4 allocation includes a double stop and four double-choir keys. A normal single line with both basses and a three-note realization takes nine. Budget **16** including release overlaps and offset ornaments, never over six lanes per track. The 11-place example costs 2×60 + 2×65 + 55 + 2×55 + 4×65 + 450 = **1,125 µs** projected. Confirm actual peaks by event sweep and block instrumentation. A doubled course and full section do not allocate extra notes.

### Proposed ARRANGE entries

One SEQUENCE row per letter, 6 consecutive chain IDs starting at six times the zero-based row, identical link counts per active track. Use explicit empty time where a part rests. Each scene recalls sounds, exits by Cut and has End Stop on the last block. Bar numbers restart per movement. Links count 16-step phrases per track including partial final phrases. Caps include tails. The estimate is 450 + 65 × cap in µs, rounded to ms. It is a screening estimate for the mean, not a bound on callback peaks.

| Row / scene | Bars | Links | Keyboard | Caption cue and CPU risk | Voices / ms |
|---|---|---:|---|---|---:|
| 00 A | I 1–16 | 16 | 8′ | Shivers build from below · first rapid solo entries | 12 / 1.23 |
| 01 B | I 17–32 | 16 | 8′ | Stamping feet · repeated attacks and running solo | 14 / 1.36 |
| 02 C | I 33–48 | 16 | 8′ | Bow pairs and quick replies · check offset bursts | 14 / 1.36 |
| 03 D | I 49–63 | 15 | 8′+8′ | Teeth chatter · double stops and tutti return | 16 / 1.49 |
| 04 E | II 1–9 | 9 | 8′ | Rain on two plucked lines · check overlapping tails | 11 / 1.17 |
| 05 F | II 10–18 | 9 | 8′ | One long bow above the rain · viola ties | 11 / 1.17 |
| 06 G | III 1–20 | 15 | 8′ | Walking on ice · long bass under exposed violin | 6 / 0.84 |
| 07 H | III 21–38 | 14 | 8′ | Careful steps · staggered section entry | 10 / 1.10 |
| 08 I | III 39–55 | 13 | 8′ | Slipping and falling · short releases | 12 / 1.23 |
| 09 J | III 56–72 | 13 | 8′ | Running again · rapid string changes | 12 / 1.23 |
| 10 K | III 73–86 | 11 | 8′ | Triplets on the ice · offsets and chord attacks | 14 / 1.36 |
| 11 L | III 87–100 | 11 | 8′ | The ice breaks · check quiet gaps | 12 / 1.23 |
| 12 M | III 101–119 | 15 | rest | Lento · winds through the doors, written bass rest | 8 / 0.97 |
| 13 N | III 120–136 | 13 | 8′ | North wind · rapid solo and bass replies | 14 / 1.36 |
| 14 O | III 137–153 | 13 | 8′+8′ | Storm at sea · simultaneous restarts and final chord | 16 / 1.49 |

Use up to four captions per scene, two lines of 40 characters each, with a short listening cue and a control or score cue, e.g. `Listen for the rain on T2 and T3` / `SOUND > Strings > Pizzicato`. Add A415, reference and registration on first use. Keep composer names in credits. These are working cuts. Move seams to avoid severing written ties, especially the Largo viola and finale pedal. Use spare scene P and split long rows if needed. If a sustained tie cannot avoid a Cut, test an explicit opt-in continuation across matching consecutive scenes with a normal attack on direct cue, or keep that passage together in one scene spanning rows. Never assume Cut preserves it.

### Storage decision before engraving

[engine.h](../../src/engine/engine.h) allows 256 rows, 128 chains of 16 links, **128 phrases shared globally**, six lanes per step, 64 instruments, 16 scenes of up to 64 bars and 48 order slots. [Layout arithmetic](../../build/m56/layout.py) gives 15 scenes, 90 chains and **1,194 phrase links** at six tracks. Movement I alone has 378 links. Empty time, repeated phrases and identical links can save space. Fitting the full layout in stock storage requires eliminating or reusing at least 1,066 links. No evidence yet that this is possible. The polyphony result does not solve this problem.

1. **Count first.** During M56a build an offline packing test with representative dense, sparse and tied bars. Intern identical phrases including lane choices, gates, offsets and rules. Use an explicit shared blank phrase for held time, since absent links can release a track. Test a layout that combines desk instruments on different lanes where the shared mix is acceptable. Count simultaneous starts per local step, steals, ties and distinct links before deciding. Preserve the independent six-stem version as the reference.
2. **Preferred continuous-file option if needed.** Keep the familiar 128 editable phrases and add optional sparse note storage for additional chain positions. A proposed `#tf-score chain position step lane note instrument level gate offset` represents a GAT cell over a linked blank phrase. Sort by chain, position, step, lane at load. Validate every range, scope, duplicate, empty fallback and capacity. No arbitrary effects, rules or extra clock. Build a fixed index into the sorted cells. Expand just the current step into the normal six lanes with bounded work, no allocations or search over the song per sample. Render, preview, cue, export, MIDI, Vary, undo and save must all see the same events. Display these steps in PHRASE and materialize a normal editable phrase on first edit if space permits. Show a capacity warning before any failed edit. No silent loss, including copy and clear. Keep the first row conventional for old readers. They can play an opening excerpt, then blank time. Prefer an old-readable short order plus optional extended order if blank playback proves confusing. Test on the baseline build.
3. **Fit memory first.** Measured here, Song 1,087,320 B, Engine 6,994,440 B, Instrument 400 B, Voice 8,960 B. [History](../../src/ui/history.c) permits 100 edits and [the test](../../tests/ui.c) requires a worst case below 110,000,000 B. Current 109,824,144 leaves only 1,741 whole bytes of growth per Song. Eight new bytes × 64 × 17 = 8,704. Prototype a compact scene snapshot of the 78 instrument parameters as signed 16-bit values, leaving base and running patches full-width. [All current bounds](../../src/engine/song.c) fit, including 20,000 Hz. Keep slice frames and sample references lossless. Gross saving 156 × 64 × 16 = 159,744 B. Allow 8,704 for timbres, 131,072 for 16,384 eight-byte score events (step, lane, note, instrument, level and offset bytes plus 16-bit gate, chain position implicit), 4,098 for 2,049 16-bit offsets and 256 for the position mask. About 15.6 kB left before alignment and metadata. Measure actual sizes and cost of scene restore, queue copies and history. Test every serializer and snapshot user. Never reduce undo depth or widen legacy IDs to hide overflow.
4. **Bounded alternative if the extension or memory work fails review.** Generate ordinary M54 files per contiguous span of ≤21 links per track, splitting rows at 16 links. Each proposed row already fits alone, at most 96 phrases. Combine neighbouring spans when they fit, e.g. both Largo rows use 108. Provide the complete sequence in numbered parts with explicit continuation instructions and check each cut. This gives up uninterrupted playback. If a single load is essential, hold release for the storage solution. Movement I is the acceptance excerpt, not a presumed fix for capacity.

### Short wind, brass and plucked comparison

Use the opening upbeat and first eight complete bars of BWV 1047 I to the tutti cadence. Check the upbeat into the next phrase at the cut and exclude it. Read the transposing Tromba staff into sounding F against the ripieno. Bar numbers exclude the pickup. Use two nine-bar 4/4 scenes, quarter 104, A415 Vallotti C, F major. In each, put the pickup at the end of a lead-in bar with the earlier beats silent. **41.54 s** including both lead-ins, before tail. Room and master gates as above.

* Row 00, scene A, chains 0–7, nine links each. T1 natural trumpet, T2 alto recorder, T3 oboe, T4 solo violin, T5 ripieno violins in two lanes, T6 viola, T7 separate violone and cello lanes, T8 8′ harpsichord following the printed unison. Caption `Three winds above the strings` / `T1 call   T2 and T3 answer`. Allow 14 voices, 1.36 ms, watch the high trill and simultaneous 16ths.
* Row 01, scene B, reuse the exact eight chains and cell IDs. Override T8 in the snapshot with archlute or theorbo playing the same pitches. Caption `Same bass on plucked strings` / `Listen for the longer low notes`. This is a labelled editorial substitution for the printed keyboard. Allow 16 voices, 1.49 ms. Check bass decay and section balance. No extra score pool, 72 unique phrase slots at most before reuse. Audition the first scene in M56b, both after M56c. Use a separate original tremolo exercise for mandolin.

### Acceptance for both songs

Extend [tests/baroque.c](../../tests/baroque.c) with a generated event ledger for each staff and the editorial realization. Assert no overwritten cells, overflow, missing rests or truncated ties. Compare pitch, track, lane, global onset, local gate, articulation and attack or continuation against playback, including offset events and scene jumps. Observe every dispatch if one block could contain several. Verify total rendered frames, tuning, doubled III pulse, caption bounds and every movement start. Regenerate files and compare bytes. Render twice, compare masters and stems, verify no steals or limiter reduction, then check the integrated master, true peak and tails. Package load-only entries and credits with unchanged DEMO startup. Keep score labels generic in the UI, e.g. WINTER and BRIGHT CALLS.

## 6 · Delivery and owner listening gates

| Milestone | Deliver and demonstrate | Decision after listening on Brick and headphones |
|---|---|---|
| M56a | Reserve snapshot space first. Bow, pressure, stroke slots, d’amore option, pizzicato balance and packing trial. Render solo, section, six tracks, a short printed I entry and II texture. | Can an exposed line sustain, slur and repeat credibly? Does the section leave room for it? Decide whether to test the more expensive bow loop and whether the storage prototype proceeds. |
| M56b | Shared jet, reed and lip paths, all registers, natural and valved presets, bassoon extension. First showcase pass. | Can recorder, oboe and trumpet be followed independently? Check pitch at the extremes and soft horn response. |
| M56c | Tuned rolls and piano first, then paired courses, harp, chamber stops and bars. Finish the comparison and test organ versus quill over the same bass. | Does the roll sustain pitch? Are piano, plucked courses and stops distinct enough in context? Pick the continuo. |
| M56d | Independently proof I, II and III. Finish storage only if required, cue points, captions, master, credits, regression exports, packaging and full device playthrough. | Approve the whole performance after checking the icy opening, quiet rain, Lento, storm, every join and the worst callback. |

At every implementation gate run `make test`, `make sanitize`, `make ui-test`, both release builds, levels, feature-specific stem tests and the paired benchmarks. Keep old goldens, compare all existing masters, individual stems, canonical saves and split-block float hashes including DEMO, both fixtures and legacy BRICKSYNTH probes. Add malformed and round-trip tests, baseline-reader checks, new screenshots in normal/small/square layouts, README, hint and help updates. Require zero compiler warnings, AArch64 GLIBC ≤ 2.31, no new shared libraries, no optional content dependency. Preserve the orchestrator-owned launch, setup, realtime and capture paths.

### Evidence from this planning pass

The [first](../../build/m56/before.log) and [repeat](../../build/m56/after.log) runs use the **same unmodified desktop budget executable** with simulated capture. Some test jobs overlapped. These are repeatability checks only.

| Desktop workload | First | Repeat |
|---|---:|---:|
| Owner four tools | 115.85× | 110.59× |
| Fixture labelled demo in budget.c | 133.13× | 131.94× |
| Eight heavy + REC + monitor | 45.82× | 45.23× |
| VIEW off means, µs | 115.299 / 114.253 | 115.698 / 116.471 |
| VIEW on means, µs | 115.267 / 114.516 | 115.556 / 115.438 |
| Largest of those four maxima | 0.454 ms | 0.455 ms |
| Late / REC drops in those cases | 0 / 0 | 0 / 0 |

[Desktop tests](../../build/m56/test2.log), [sanitizers](../../build/m56/sanitize2.log), [dummy UI](../../build/m56/ui2.log), [Brick build](../../build/m56/brick.log), [desktop build](../../build/m56/desktop.log), [benchmark pack](../../build/m56/pack.log). All five checks and the pack build passed. Normal and sanitized tests ran in separate build-local copies with engine objects reused per compiler flag set. Interrupted jobs left temporary exports that blocked one retry. Clean output directories were used for the final runs. Both builds had zero compiler warnings. The ARM app requires at most GLIBC_2.29 and SDL2, libm and libc. The probe also tops out at GLIBC_2.29. No new screens or audio paths to capture. Hardware timing, physical controls, speaker balance, owner listening, full score entry, storage fit and future feature compatibility remain unverified.

## 7 · Owner questions

1. Approve the short bow prototype and a listening gate on solo versus ripieno before spending CPU on a friction loop?
2. Prefer the proposed 8′ harpsichord with selective 16′ doubling, or the printed organ and cello combination as the main registration?
3. Is uninterrupted Winter playback worth the extra storage and editor work if packing fails, or are numbered M54 files acceptable? I favour one continuous file, with the first movement reviewed early.
4. Is the short printed trumpet, recorder and oboe opening with a labelled lute repeat enough for the second demo? I would keep the full song effort on Winter.
