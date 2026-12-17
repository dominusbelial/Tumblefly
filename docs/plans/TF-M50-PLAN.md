<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M50 owner review · Low Water

**Proposal for TUTORIAL 2** at `tf-m50` / `e443c8e`. Planning only. All times are calculated, all mix values are starting points or targets. No M50 audio, listening results, performance measurements or test results exist yet. [Slip Angle](../reports/TF-M48-REPORT.md), its generator, captions and master stay intact. Keep DEMO at startup.

**Listen for the space after the chord.** A short organ chord lands a sixteenth after the kick. Half a second later it comes back on the left, then on the right. A second, softer strike interrupts the repeats only near the end of the bar. In F the same harmony stretches out until the echoes blur together. G puts the short gates and the low end back under it. Keep the master fixed across that change so a beginner can hear what the arrangement did.

## 1. Score

Deep dub techno in **G Dorian**, G3 root (55), 12-TET at 440 Hz, seed 5007, 4/4. Eight bars per letter, one pass A–L, End Stop. 120 BPM except an incoming four-bar ramp to 122 in E and two bars back to 120 in F. **96 bars, 3:11.770 of music, 3:15.770 with release.** The steady kick leaves the offbeat chord and the Dorian sixth easy to hear. Keep the meter and tuning fixed.

Every occupied cell below gives a sounding part unless marked muted. Tracker plays it unless a tool follows the slash. K = four DRUM kicks, hats = DRUM kit, roll = DRUM snare and hats, bass = ANALOG, organ = ORGAN, keys = WAVETABLE, strings = ENSEMBLE, snap = SAMPLE, rise = NOISE. Other entries name the engine directly. A dot means silence on that part. The first row listed is **Start row**. LUFS-I figures are scene goals, with no normalization at the boundaries.

| Letter · bars | Start | Rows | T1 pulse | T2 kit | T3 low | T4 chords | T5 reply | T6 texture | T7 pad | T8 FX | Exit | LUFS-I | What changes |
|---|---|---|---|---|---|---|---|---|---|---|---|---:|---|
| A · Jetty 1–8 | 0:00.000 | 00 | K | hats | . | . | . | . | . | . | Cut | −13.0 | Count the dry quarters against two different hats. |
| B · Undertow 9–16 | 0:16.000 | 01 | K | hats | bass | . | . | MEMBRANE / Bouncing Ball | . | . | Cut | −11.0 | First rolling answer. A hand drum tumbles to a rest. |
| C · Sounding 17–24 | 0:32.000 | 02 | K | hats | bass | organ | . | MALLET / Rings | . | . | Cut | −10.3 | Progression 3. Wood taps and short chords share the same echo. |
| D · Wake 25–32 | 0:48.000 | 03 | K | hats | bass | . | . | SINE / Pendulums | strings | snap | Cut | −10.4 | Return to a pedal. Bass gives way to each kick, strings to a displaced snare. |
| E · Draw 33–40 | 1:04.000 | 04→05 | K | hats → roll | bass | . | . | PLUCK / Orrery | . | . → rise | Fill | −10.6 | Accelerate. Add noise and rolls at 1:11.934. Leave beat four of bar 8 to the brake. |
| F · Float 41–48 | 1:19.803 | 06 | . | . | . | organ | . | TRIANGLE / Rain | VOICE | . | Cut | −19.0 | Hold progression 3 in the clear. No bass or kick for 16 seconds. |
| G · Flood 49–56 | 1:35.770 | 07→08 | K | hats | bass | organ | PLUCK | FM / Magnet Pendulum | . | . | Cut | −9.5 | Same chords, short attacks. At 1:43.770 shift the hat accents and reverse the bass answer. |
| H · Crosswind 57–64 | 1:51.770 | 09 | K | hats | bass | keys | PIPE / Logistic Map | . | strings | snap | Cut | −10.0 | Progression 4 descends. The lighter backbeat exposes the shuffle. |
| I · High water 65–72 | 2:07.770 | 0A | . | . | . | keys | . | SINE / Fireflies | strings | . | Fade 1 | −20.0 | Repeat progression 4 with Lift +12, long gates and a short Room tail. |
| J · Ripple 73–80 | 2:23.770 | 0B→0C | . | hats | . | . | PLUCK | MALLET / 1D Automaton | . | . → rise | Cut | −15.0 | Fade in the high percussion. Noise rises at 2:31.770. Play the last two bars yourself. |
| K · Spring tide 81–88 | 2:39.770 | 0D→0E | K | hats | bass | keys | PLUCK | . | strings | . | Cut | −9.4 | The full kit returns under progression 4. At 2:47.770 swap the reply chain, with one long note in bar 7. |
| L · Mooring 89–96 | 2:55.770 | 0F | K | hats | bass muted | . | . | . | . | . | Stop | −13.5 | Return to A's drums with sends closed. Unmute the hidden bass on a copy. |

Reproduce the times with the 96-tick bar, rounded integer BPM per tick and carried overshoot in `src/engine/arrangement.c:68-108`. Predict **9,204,948 music frames, 9,396,948 total** at 48 kHz including the four-second release and final 200 ms fade (`src/engine/engine.h:211,434`, `src/engine/wav.c:136-157,243-267`). Fade overlaps J's first bar. Fill uses the last quarter of E. Neither adds time.

### Harmonic and rhythmic material

The two new loops below are the requested third and fourth progressions. Each slot lasts two bars. Numbers are chromatic offsets from G and the engine quality, as in `src/engine/engine.h:41-53`, `src/engine/harmony.c:5-8,21-39`. Slip Angle's moving loop is Am–F–Dm–Em (`tools/tutorial.c:210`). Here the exposed E natural in C7 and Am7 establishes Dorian.

| Loop | 1–2 | 3–4 | 5–6 | 7–8 | Use |
|---|---|---|---|---|---|
| 3 | Gm7 · 0 MIN7 | C7 · 5 DOM7 | Dm7 · 7 MIN7 | C7 · 5 DOM7 | C, F, G. Let the final C7 lead back to G. |
| 4 | B♭maj7 · 3 MAJ7 | Am7 · 2 MIN7 | Fmaj7 · 10 MAJ7 | Gm7 · 0 MIN7 | H, I, K. The bass steps from B♭ to A, drops to F and lands on G. |

Keep a one-slot Gm7 vamp in B, D, E and J. Chords off in A, L and the base. Use Follow Chord on T4 and the pitched replies T5/T6 in the moving loops. Leave T3 literal, T7 written to the chords, drum lock off, Harmony and roles off. Write all four T4 tones in separate lanes so the seventh survives plain playback. Triad alone adds only two voices (`src/engine/harmony.c:83-99,122-146`). No arp, alternate tuning, master performance pass or randomizer is needed for this lesson.

**Feel.** Normal speed, sixteenth grid. Straight A/L. Else song Swing 12%, T1 0% and no jitter, T2 24% with Timing 3 ms and Velocity 7%, T3 8% without jitter, T4 inherits with Timing 2 ms and Velocity 4%. In J set T2 Swing, Timing and Velocity variation to zero for the Fill. No global accents. At 120 BPM an odd T2 sixteenth starts 30 ms late before jitter, T3 only 10 ms late. The open hats on even offbeats stay put. Compare H's odd hats against the kick with T2 Swing temporarily Off (`src/engine/rhythm.c:29-44,106-140`, `src/engine/engine.c:913-932`).

## 2. SEQUENCE, chains and phrases

IDs and grid steps are hexadecimal here. File numbers, bar counts, ticks and velocities are decimal. One phrase = 16 steps = one bar. Each row lasts the last populated link of its longest enabled chain (`src/engine/song.c:130-145`). Every chain in a given row spans that row. Letters begin at link 0. An arrow in the score means that the clocks advance within the scene, keeping its mix and progression (`src/engine/arrangement.c:115-132,253-280`, `src/engine/rhythm.c:46-59,125-159`).

| Row | Local bars | T1 | T2 | T3 | T4 | T5 | T6 | T7 | T8 |
|---|---|---|---|---|---|---|---|---|---|
| 00 | A 1–8 | 00 | 10 | . | . | . | . | . | . |
| 01 | B 1–8 | 00 | 11 | 20 | . | . | 50 | . | . |
| 02 | C 1–8 | 00 | 11 | 21 | 30 | . | 50 | . | . |
| 03 | D 1–8 | 00 | 11 | 20 | . | . | 50 | 60 | 70 |
| 04 | E 1–4 | 01 | 12 | 22 | . | . | 51 | . | . |
| 05 | E 5–8 | 02 | 13 | 23 | . | . | 51 | . | 71 |
| 06 | F 1–8 | . | . | . | 31 | . | 50 | 61 | . |
| 07 | G 1–4 | 01 | 14 | 24 | 32 | 40 | 51 | . | . |
| 08 | G 5–8 | 01 | 15 | 25 | 33 | 41 | 51 | . | . |
| 09 | H 1–8 | 00 | 16 | 26 | 34 | 42 | . | 62 | 70 |
| 0A | I 1–8 | . | . | . | 35 | . | 50 | 62 | . |
| 0B | J 1–4 | . | 17 | . | . | 40 | 51 | . | . |
| 0C | J 5–8 | . | 18 | . | . | 41 | 51 | . | 71 |
| 0D | K 1–4 | 01 | 15 | 27 | 36 | 40 | . | 63 | . |
| 0E | K 5–8 | 01 | 14 | 28 | 37 | 41 | . | 64 | . |
| 0F | L 1–8 | 00 | 10 | 29 | . | . | . | . | . |

A and the base enable all eight Trackers, even though 00 has two parts. Capture A–K. B–K enable the union of the cells in their letter. Hex enabled masks A–L are FF, 27, 2F, E7, A7, 68, 3F, DF, 68, B2, 5F, 07. L uses Previous with K's T1–3 patches, enabled 07, mute 04, all sends zero. Generator tracks replace the cell's plain line throughout the scene (`src/engine/engine.c:888-924`). Keep the G/H and I/J handoffs free of stray low notes. At the Fade the outgoing I advances under its own mask, including still-running Fireflies. Check its first overlapping bar explicitly.

**Chain key.** Each pair is a chain ID followed by one phrase suffix per bar, prefixed by the track's high digit. For example, chain 25 expands to 28 22 27 21. Never share IDs across tracks.

```text
T1   00=00000000  01=0000  02=0001
T2   10=00000000  11=11121112  12=1112  13=3456  14=7272  15=8787  16=17821782  17=9999  18=99AA
T3   20=06060606  21=06172817  22=0606  23=060C  24=6017  25=8271  26=394A5B06  27=934A  28=B560  29=CCCCCCCC
T4   30=00112211  31=8899AA99  32=0011  33=2211  34=33445500  35=BBCCDD88  36=3344  37=5500
T5   40=0101  41=1021  42=01021021
T6   50=01010101  51=0101
T7   60=00000000  61=00112211  62=33445500  63=3344  64=5500
T8   70=01010101  71=2333
```

Expected grid coverage counting each distinct chain once is **16 rows (FFFF), 3/9/10/8/3/2/5/2 chains, 240 links, 53 phrases, 47 referenced repeatedly, 187 links beyond first use**. Include the empty continuation 73 in this structural count only.

```text
PHRASE 13   14   15   16     snare gathers speed across four bars
         \   |    |   /
             CHAIN 13
                ↓
SEQUENCE 05    T2    ← reached after four bars on row 04
                ↓
ARRANGE E      Start row 04, Length 8, Exit Fill
```

**Two ways to play.** Start normally for ARRANGE. To inspect the grid, stop on a spare copy, recall A with A on its timeline block, go Up to Clear Arrangement, confirm with A twice, then Start on SEQUENCE 00. Expect 96 bars at 120 BPM (3:12 to wrap), shared effects and written notes including the bass in 0F. No scene mutes, Lift, tempo ramps, tool substitutions or captions. Undo or reload the copy afterward. Start still honors a present arrangement on SEQUENCE (`src/ui/editor.c:976-990,1153-1172,1586-1593`, `src/engine/engine.c:568-590`). Test the entire plain loop with A's bank, especially H's replacement reply and the second build.

### What goes in the phrases

- **T1** · 00 hits MIDI 58 on 00/04/08/0C at 100/93/97/92. 01 omits 0C. The bend settles near 0.21 × 233.08 = **48.95 Hz**. Keep the click and driven third around 147 Hz audible (`src/engine/sound.c:156-204`).
- **T2** · lanes 1–4 are closed, open, rim, snare. Use C4. Phrase 10 places closed taps on 01/05/09/0D at 44/57/37/54 and open hats on 02/06/0A/0E at 65/58/72/56. 11 adds ghost sixteenths on 03/07/0B/0F at 32/48/38/50. 12 replaces the last two ghosts with rim taps. 13–16 thin the hats to offbeats and roll on lane 4, first at 06/0E, then 02/06/0A/0E, then every other step starting on 00 with X2 Up at 0A and 0E, finally 00/03/06/09/0A/0B with X3 Up on the last two. Raise peak snare velocities 47→57→63→72, rest all T2 lanes on 0C–0F in 16. 17 puts closed sixteenths at all positions except the four open hats, accents 03/09, adds rim 07. 18 shifts accents to 05/0B and opens only 06/0E. 19 is a quiet closed pulse on 01/05/09/0D. 1A adds the live exchange below.
- **T3/T4/T7** · The six columns below define the pitch sets in MIDI numbers. For example, 21, 31 and 61 belong to C7. In T3 variants add 6 to the phrase suffix, in T4 holds add 8. This preserves the harmonic order through the split rows.

| Suffix | 0 · Gm7 | 1 · C7 | 2 · Dm7 | 3 · B♭maj7 | 4 · Am7 | 5 · Fmaj7 |
|---|---|---|---|---|---|---|
| Bass root / fifth | 43/50 | 48/55 | 50/57 | 46/53 | 45/52 | 41/48 |
| Chord lanes 1–4 | 55 58 62 65 | 55 58 60 64 | 53 57 60 62 | 53 57 58 62 | 52 55 57 60 | 52 53 57 60 |
| Pad | 62 | 64 | 65 | 62 | 60 | 60 |

- **T3** · 20–25 play root, fifth, root, root, fifth on 02/05/07/0A/0D, levels 95/65/79/90/67, gates 10/6/10/11/7 ticks. The 07 note crosses the kick at 08. 26–2B move 05 to 03, shorten 02 to 5 ticks and replace the last fifth with a quiet upper root on 0E. 2C plays just two G2 notes at 02/09 with 8-tick gates. Keep the sub component modest so the moving upper line stays distinct.
- **T4** · 30–35 strike at 01 and 0B, gates 12 and 7 ticks, lane levels 76/63/59/65 then 55/45/43/48. The quarter echo lands at 05 and 09 before the second strike. 38–3D strike once at 00, gate 74 ticks, levels 60/52/49/54. Leave the final space for the Room decay. **T7** · 60–65 hold the indicated single note from 00 for 90 ticks at 71. D's strings span both T8 hits.
- **T5** · 40 plays D5–F5 on 03/0A, 41 answers E5–D5 on 06/0D, 42 holds A4 from 05. Levels 68/53, gates 8/10 or 32 for the long answer. These are inputs to Follow where enabled. **T6** · plain 50/51 alternate a soft G4 on 03 and D5 on 0B, level 52, gate 6.
- **T8** · 70 strikes the supplied snare on 05/0D at 83/47, 71 on 05/0B at 70/56, MIDI 60. 72 triggers one rising filtered noise at 00 for 354 ticks, level 78. Link blank 73 three times so the gate can run across bars. An absent phrase would release it (`src/engine/engine.c:703-708,803-807`). Only E and J use 71 as a **chain**.

**Live Fill.** J bar 5 gives notice. Hold Menu then A from that prompt until K. The first possible hit is J7 step 0B at **2:37.145**. In phrase 1A, J7 and J8, put NO_FILL rims on lane 3 at 0B and 0E, levels 48 and 56. Put ON_FILL snare there on lane 4, X2 Up at 64 then X3 Down at 72. Keep T2 on Tracker, no arp or timing jitter here. Expect four ordinary rims in the master, **ten snare attacks** and zero replacement rims with Fill held, plus a third take released between bars to hear the return. In PHRASE, Select + A shows Condition as Fill or Not Fill (`src/ui/draw.c:3978-3981,3992-4005,4038,4194-4198`). E's automated brake never sets that flag (`src/engine/bus.c:77-88`, `src/engine/wav.c:235-237`).

## 3. Sound design and coverage

Use the merged M48a presets. Names below are for generator comments, the distributed comment key and walkthrough. No persistent naming field. Give T1–T8 eight instrument slots each, starting at hex 00/08/10/18/20/28/30/38. Default to the first sound listed for each slot in the base. ADSR is ms/ms/%/ms. Retain preset values unless specified. G/T means GAIN % and signed TRIM dB. V is track volume. Sends are To Delay / To Reverb, percentages before the shared returns.

| Track · slot · name | Starting preset and kind | G/T | V | Sends | Shape for first listen |
|---|---|---|---:|---|---|
| T1 00 Keel | 808 kick · DRUM | 85/+2 | 94 | 0/0 | Centre, LP 5100/6, sweep 64, click 38, drive 44, body 96, length 72. |
| T2 08 Tick | 808 hat · DRUM | 94/+4 | 72 | 0/6 | Pan −9, HP 6100/18, length 43. |
| T2 09 Air | Open hat · DRUM | 85/0 | same | same | Pan +13, HP 4900/10, length 35. |
| T2 0A Edge / 0B Brush | Stick rim / Ash snare · DRUM | 94/+3, 97/+2 | same | same | Rim pan +6. Snare HP 190/10, length 39. Map pads 08–0B. |
| T3 10 Roll | Dub step · ANALOG | 98/+5 | 85 | 0/0 | Centre, LP 920/19, 4/220/60/60, sub 28, glide 21 ms, drive 44, pitch drop 0. |
| T4 18 Jetty | Chapel · ORGAN | 64/0 | 62 | 42/24 | LP 2400/14, 6/175/45/105, click 8, rotary 12. F uses 70/360/62/190. |
| T4 18 Glass · H/I/K | Rose keys · WAVETABLE | 64/0 | 65 | 33/30 | Position 34, LP 3400/14, 5/300/40/140. I uses 80/340/58/160, sends 0/48. |
| T5 20 Line | Fir guitar · PLUCK | 91/+1 | 53 | 21/15 | Damping 44, brightness 48, pan +10, release 160. |
| T5 20 Reed · H | Jet flute · PIPE | 54/0 | 43 | 15/18 | Breath 16, LP 3100/9, release 130. |
| T6 28 Wood | Warm bars · MALLET | 92/+2 | 48 | 29/18 | Pan −12, ring 38, release 180. Also J. |
| T6 28 Skin / Pin | Palm drum · MEMBRANE B, Marimba · SINE D/I | 98/+4, 91/0 | 42, 44 | 10/14 | Dampen skin to 52. Sine release 125. I sends 0/24. |
| T6 28 Thread / Rain / Bell | Fir guitar · PLUCK E, Air lead · TRIANGLE F, Soft keys · FM G | 91/+1, 60/0, 48/0 | 39, 36, 47 | 16/17 | Short tails 130/145/160. F sends 15/30. |
| T7 30 Bow / Choir | Violas · ENSEMBLE, Open ah · VOICE F | 68/0, 93/+3 | 56, 40 | 0/24 | Strings 150/400/75/310, spread 20. F air 8, choir 22. |
| T8 38 Snap | Snare · SAMPLE | 95/+6 | 59 | 8/12 | Bundled stereo slot 01, root 60. Keep its transient, trim down from +8. |
| T8 39 Spray | Old radio · NOISE | 98/0 | 47 | 10/18 | BP 1800/36, 4700/600/85/95. The envelope lifts over the roll. |

Set T8 patch selection to 39 during the rise scenes. Write instrument 39 directly into phrase 72 and 38 into 70/71, so the plain loop plays both sounds too. Use only `app/samples/01.wav` for audio data (`tools/demo.py:9-23`). Preset sources are `src/engine/presets.c:19,25-29,42-45,53-60,70,78,95,101,115,120,126-128`. Starting **scene overrides** on top of the table, by T number, are A and L dry drums, L T1 89, F T4 43 with sends 25/35, G/K T3 88, I T4 37 and T6/T7 31/34, J T2/T5/T6 61/46/38. A keeps the ordinary sends on other tracks for plain playback. Check all levels again after changing envelopes and pitch.

### Audible tool assignments

| Scene · track | Source | Starting settings and purpose |
|---|---|---|
| A T1/T2 through L | Tracker | All written parts, including the hands-off J kit. |
| B T6 | Bouncing Ball | One ball, height 3 × 1/16, restitution 0.60, re-drop on bar. Short accelerating knocks. |
| C T6 | Rings | One ring, 3 in 16 rotated 3, degree 4, velocity 74, probability 100, accent 10. Give the delay a second rhythm. |
| D T6 | Pendulums | Four bobs, eight bars, spread 2, damping 72. Soften as strings come forward. |
| E T6 | Orrery | Two planets, 2:3, one pickup, spread 3. Keep the cross-rhythm audible through the roll. |
| F T6 | Rain | Three stones, two drops/s (20), eighth grid, ripple speed 0.80 (80). Leave gaps around the choir. |
| G T6 | Magnet Pendulum | Three magnets, strength 58, friction 61, Release After 2 bars. Bell pitches follow the chord. |
| H T5 | Logistic Map | Melody, R 3.500, quarters, one octave. Four recurring levels feed the pipe. |
| I T6 | Fireflies | Four flies, coupling 20, eighth grid. Separate glints above the held keys. |
| J T6 | 1D Automaton | Single seed, rule 90, width 15, wrap, eighths, cap 1, pitched. Use the changing pattern as a count-in. |

**Planned coverage** is 15 distinct kinds in the sound table and nine generators plus Tracker. Count each engine once even when it appears on several tracks. Hearing the bass and the echo matters more than filling every tool slot. No optional pack, Loop or Granular dependency.

Start each tool from default_source, setting PATCH_ID to its track's slot. Use the ranges and units in `src/engine/song.c:60-94` and `src/ui/draw.c:824-856`. Keep all other tracks on Tracker.

Use shared MODS sparingly. Sync triangle LFO 1 to 64 steps → T3 Cutoff +12 (about 607–1395 Hz before other changes). Sync sine LFO 2 to 32 steps → T4 Pan +10. Use T6 Speed (Magnet, BOB_SPEED) → T6 Room Send +14 in G. Leave other depths zero. Verify the motion on sounding notes and keep the kick dry. See `src/engine/generators.c:253-275,290-319`, `src/engine/engine.c:64-76`, `src/ui/draw.c:1143-1148,1160-1169`.

## 4. One open master

**Aim for −11.6 LUFS-I, 8 LU of range, −2 dBFS sample peak and −1.5 dBTP or lower.** An energy average of the scene targets is about −11.62 LUFS before gating, tails and overlap. That is a plausibility check only. F and I supply about 32 seconds of genuinely quiet music. Preserve their chord detail and let G and K provide the peaks.

| Walkthrough comparison | Slip Angle, shipped | Low Water, proposed | M50 acceptance on the whole export |
|---|---|---|---|
| Integrated / LRA | −9.01 LUFS / 4.7 LU | −11.6 LUFS / 8 LU | −12.0 through −11.0 LUFS and ≥6.0 LU |
| Peak / true peak | −1.90 dBFS / −1.43 dBTP | −2.0 dBFS / ≤−1.5 dBTP | Both ≤−1.0 in their respective units, all samples finite |
| Low / Mid / High | +7 / +8 / +5 dB | 0 / +1 / 0 dB | Each within ±3 dB |
| Glue / Warmth | 14 / 100 | 0 / 16 | Glue off, Warmth ≤40 |
| Comp | On, −9 dBFS, 2:1, 2/130 ms | On, −7 dBFS, 2:1, 12/150 ms | Positive peak reduction ≤2.0 dB, aim 0.5–1.2 in K |
| Makeup | Manual +2 dB | Manual 0 dB | Auto off and Makeup 0 |
| Limiter | On, no reduction reported during music | On, idle | Require 0 frames of gain reduction including release |
| Space | Hall, dotted eighth, feedback 34 | Room, quarter, feedback 45 | One tank for the song, both returns audible |

The shipped compressor peaked at **2.64 dB** reduction. Sources for the left column are `tools/tutorial.c:159-167`, `app/songs/tutorial.tfly:12-14` and [M48 mix checks](../reports/TF-M48-REPORT.md#mix-checks). Slip Angle sustains a dense floor and puts bright detail forward. Low Water lets a chord decay into an audible gap so the next kick has more impact. Both suit their arrangements. Compare once as delivered and once with playback of Slip Angle turned down by roughly 2.6 dB to separate density from level. Keep both files unchanged.

**Mix from the tracks up**

1. Start with `make levels` and `build/levels --check --kits` after approval. [M48a](../reports/TF-M48a-REPORT.md#all-147-presets) reports 808 kick −15.47 / −22.07 and Dub step −15.79 / −23.14 LUFS full / HP150. Those are factory 400 ms maxima at volume 80 and velocity 100, C4/C2, sends off (`tools/levels.c:23-54,83-106`). Repeat the probe for the edited patches at their actual pitches too. Keep the −24 HP150 floor for the standardized kick/bass check. The song needs separate integrated measurements.
2. Set the kick and bass together in B, then C/G/K. Fix relative patch differences with GAIN % and small whole-dB TRIM changes. GAIN clamps at 0–100 after modulation, then TRIM multiplies by 10^(dB/20). VOLUME balances the entire track including all hat lanes before sends (`src/engine/engine.c:95-101,1140-1146`). Bring in the hats, then chords, then replies. If the mix is lean, raise sustained mids, lengthen selected gates or rebalance the main groove first. If a spike fails, locate its track and step, lower that velocity or separate overlapping transients. Keep the master fixed while checking these changes. Avoid automatic makeup and final file gain.
3. **Two independent dips.** Pump on, T1 Note key, mask 4 (T3), depth 42%, 1/8 Linear, 250 ms at 120. Each kick note starts a fixed envelope even if muted. Dynamics Duck Trigger T8, mask 64 (T7), amount 40%, attack 3 ms, release 240 ms. Its depth follows audible snare peaks, capped at 0.25 amplitude at the key. Space the two snare levels far enough apart to hear different depths. T7 is absent during noise lifts. Verify on D by bypassing each stage independently, then muting T1 and T8 separately. Muted T1 still drives T3. Muted T8 stops fresh T7 dips. See `src/engine/bus.c:291-326,345-398,413` and `src/engine/master.c:127-146`.
4. **Shared returns.** DELAY_MODE = BUS_TIME, DELAY_TIME = 2 (1/4), Ping-Pong on, Tone 49, Feedback 45, Delay Out 39, Room Decay 43, Reverb Out 32, Filter 0. The first echo arrives left after 500 ms at 120, next right. Room uses four lines. Hall Size, Pre-Delay and Damping do nothing here. Verify C by removing T4's send (wood still echoes), then zeroing Delay Out (both echoes vanish). In I zero Reverb Out to isolate the tail. Dry stems should match in these comparisons. See `src/engine/bus.c:108-140,153-207,277-288,414-441`. Scene snapshots contain sends, while the bus and master belong to the song (`src/engine/engine.h:213-225,242-255`).
5. **Output.** EQ → Glue bypass → light Warmth → Comp → Limiter. Amount 7 means threshold −7 dBFS, Ratio index 0. Glue stays off so the reduction meter describes the only compressor. Limit ceiling 0.95 is about −0.45 dBFS. Any actual limiting would already jeopardize the stricter peak goal. Keep it as a safety margin during edits. The limiter's bypass path soft-clips, so use the reduction state for verification (`src/engine/master.c:43-55,148-212`, `src/engine/engine.h:157`).

### What to measure after approval

- Render from the reloaded song at 48 kHz stereo, 24 bits, whole song plus eight stems. Mirror export frame by frame with outgoing engine attached, apply the same tail and fade. Log **scene, first frame, time, bars, rows, LUFS-I, peak dBFS, dBTP, maximum Comp reduction, limiter frames/ms/%** for A–L, release and whole. Check scene and whole peaks. Include I's overlap in J. Track raw float finiteness, stem peaks below unity and potential PCM clipping before quantization.
- Extend the M48 test approach (`tests/tutorial.c:83-141,253-296`). Reset the scene K-weighting meter at actual entrances. Keep a continuous whole-file meter. Sum stereo energy in 400 ms windows every 100 ms, gates −70 LUFS and −10 LU relative. Estimate true peak with original samples and three fractional phases of the 32-tap windowed sinc across boundaries. Cross-check the exported WAV with FFmpeg ebur128 and true peak enabled. Investigate disagreements near any limit.
- Add an automated **LRA** check. Use 3 s short-term stereo K-weighted windows sampled each second. Reject below −70 LUFS, derive the second gate 20 LU below the energy mean of surviving windows, then use the difference of 95th and 10th percentile loudness of survivors. Log gates, counts and percentile values. Require ≥6 LU with and without the release so the tail cannot supply the lesson. Check steady and two-level synthetic signals. Compare with FFmpeg's range separately.
- At **every frame** including the tail collect peak pre-makeup reduction as −20 log10(1 − comp.mix × comp.reduction), and count frames where master.reduction > 0, also logging its maximum and longest run. Assert the table limits on unrounded values. These are separate states (`src/platform/queue.h:147`, `src/engine/master.c:159-169,201-210`). The M48 test prints integrated and Comp values and checks limiter only in music. M50 needs explicit assertions.
- **Small speaker.** Over B/C/G/K, fold T1, T3 and master to (L+R)/2 separately. Report RMS dBFS in 35–90 and 100–300 Hz with M48's two-pole high/low cuts and the band difference per part. Compare bass upper-band power with the low band, look for kick definition around 147 Hz and listen to the mono 150 Hz high-pass mix and solos. If pitch vanishes, reduce sub and restore upper harmonics before raising the fader. Check on the Brick with the owner later. A proxy cannot establish audibility there.

## 5. Complete caption draft

Two cards per letter, local bars 1 and 5. Each line uses printable ASCII and one separator per card. Put them after `#tf-order`, with decimal scene IDs and nonzero `#tf-row` records, before `end`. Limits and writer are in `src/engine/engine.h:226-232`, `src/engine/song.c:310-338,369-373,824-829`. The shortest four bars take 7.869 seconds, enough for 3.6 seconds per line in uninterrupted playback. Use windowed VIEW for both lines together. Higher-priority messages can delay tips. ARRANGE previews the selected letter (`src/ui/editor.c:2954-2989`, `src/ui/draw.c:3377-3389,3571-3578`, `src/ui/view_draw.h:278-288`).

```text
#tf-caption 0 1 Welcome to Low Water! Count the kicks|T1 on PLAY, then SOUND > VOLUME
#tf-caption 0 5 Both hats share one track, T2|SOUND > VOLUME sets both together
#tf-caption 1 1 T3 bass rolls between the kicks|SOUND > ALL SETTINGS > GAIN % per sound
#tf-caption 1 5 T3 bass has a little extra weight|SOUND > TRIM adds dB after GAIN %
#tf-caption 2 1 T4 chords send out a long echo|FX > MIX > To Delay sets the T4 send
#tf-caption 2 5 Chords and wood taps share an echo|FX > MIX > Delay Out sets both echoes
#tf-caption 3 1 T3 bass dips on each kick note|FX > PUMP > Mode is set to Note
#tf-caption 3 5 T7 strings dip with the snare sound|FX > DYNAMICS > Duck Trigger is T8
#tf-caption 4 1 The beat speeds up under the plucks|ARRANGE > E > BPM Ramp
#tf-caption 4 5 New row! T2 starts a snare roll|SEQUENCE row 05 > T2 > CHAIN 13
#tf-caption 5 1 The kick and bass fall away|On VIEW find EQ and watch the left bars
#tf-caption 5 5 Soft chords hang in the break|On VIEW use Right to find SCOPE
#tf-caption 6 1 The kick cuts through the chords|Compare the beat in VIEW > SCOPE
#tf-caption 6 5 The bass rolls under the kick|VIEW > EQ shows more bass than the break
#tf-caption 7 1 The chords take a different path|SONG > Chords > A then watch NOW
#tf-caption 7 5 The hats swing against a steady kick|SONG > Rhythm > A > T2 Swing
#tf-caption 8 1 The chords float an octave higher|ARRANGE > I > Lift
#tf-caption 8 5 The chords leave a short Room tail|FX > SPACE > Reverb. Slip Angle has Hall
#tf-caption 9 1 Hats slip in as the chord fades|ARRANGE > I > Exit shows Fade
#tf-caption 9 5 T2 leaves space for your snare fill|Hold Menu + A now until the kick returns
#tf-caption 10 1 The full mix keeps its sharp attacks|FX > COMP > Reduction barely moves
#tf-caption 10 5 The kick lands with room to spare|FX > COMP > Makeup at 0 leaves headroom
#tf-caption 11 1 The bass drops out under the drums|On PLAY tap A on T3 to hear it
#tf-caption 11 5 The last hats tick between kicks|Save a copy and make it yours
```

### Caption checks at e443c8e

All **24 cards / 48 lines** pass the text check. Lengths exclude the separator. The tab names come from `src/ui/draw.c:1607` and `src/ui/ui.h:11-12`. T numbers use the PLAY header's one-based convention (`src/ui/draw.c:3295,4141-4144`). Select a track with the D-pad on PLAY. The editor follows captured settings during playback (`src/ui/editor.c:280-293`). On FX, Left/Right selects a track, Select + Left/Right changes groups and A + D-pad edits a value (`src/ui/draw.c:4206-4211`, `src/ui/ui.h:152-154`). The marks between names in the cards show where to look. ALL SETTINGS is a divider to scroll past. Each musical claim below is a target to verify by ear and render against §§1–4.

| Cue | Chars | What to verify at this bar | Code for the displayed names and behavior |
|---|---|---|---|
| A1 | 37/31 | Load on PLAY, count T1's four dry hits, find its VOLUME. | `src/ui/editor.c:419-423`, `src/ui/draw.c:2141,2205-2206`, `src/engine/sound.c:171-187` |
| A5 | 29/33 | Pick T2. One VOLUME change moves both 08 and 09. | `src/ui/draw.c:2141,2205-2206`, `src/ui/simple.c:516-518`, `src/engine/engine.c:1140-1146,1190-1206` |
| B1 | 31/39 | Select T3. Patch 10 has GAIN % below ALL SETTINGS. | `src/ui/draw.c:23,2158-2177,4240-4242`, `src/ui/simple.c:23-48`, `src/engine/engine.c:95-98` |
| B5 | 33/33 | On the same sound, compare TRIM +5 dB with 0. Its setting holds throughout B. | `src/ui/draw.c:33,40,4241-4243`, `src/ui/editor.c:470-471`, `src/engine/engine.c:96-98` |
| C1 | 30/36 | Select T4 on MIX. SMALL prefixes To Delay with the track. Listen after the first stab. | `src/ui/draw.c:1418-1430,1476-1485`, `src/engine/bus.c:134-139,431-435` |
| C5 | 34/37 | Delay Out controls the combined T4 and T6 return. Listen for both tails. | `src/ui/draw.c:1418-1421,1430`, `src/engine/bus.c:176-202,431-441` |
| D1 | 30/31 | T1 triggers Note mode. Hear T3's held 07 duck at 08. | `src/ui/draw.c:1425-1430,1462-1466`, `src/engine/engine.c:166-168`, `src/engine/bus.c:300-325,345-347` |
| D5 | 35/34 | T8 is Duck Trigger. Listen to the unequal dips on T7 away from the kick. | `src/ui/draw.c:1249,1422-1430,1460-1461`, `src/engine/bus.c:363-375,389-395,413`, `src/engine/master.c:129-145` |
| E1 | 35/22 | Select block E, move down to BPM Ramp. The incoming tempo reaches 122 in four bars. | `src/ui/draw.c:3507-3515,3535-3542,4176-4181`, `src/engine/arrangement.c:73-81,284-290` |
| E5 | 31/31 | Inspect row 05, column T2, then CHAIN 13. Its four links 13–16 are proposed in §2. | `src/ui/draw.c:236-257,285-299,4183-4192`, `src/engine/rhythm.c:46-58` |
| F1 | 27/39 | In EQ watch the 31/63/125 Hz end settle as T1/T3 stop. | `src/ui/view_draw.h:28-32,249,285`, `src/ui/view.c:24,63-70` |
| F5 | 29/31 | From EQ press Right twice through WATERFALL to SCOPE. Stay here into G. | `src/ui/draw.c:4213-4215`, `src/ui/editor.c:2758-2765`, `src/ui/view.h:7` |
| G1 | 32/32 | Compare the repeated attack shapes and timing with F. SCOPE rescales each trace, so height cannot measure loudness. | `src/ui/view_draw.h:120-153,249,287`, `src/ui/view.c:87-96` |
| G5 | 29/40 | Back to EQ. Verify a sustained increase on the left against F at the same display settings. | `src/ui/view_draw.h:28-32,249,285`, `src/ui/view.c:63-81` |
| H1 | 32/32 | Open Chords with A and follow NOW through loop 4. | `src/ui/draw.c:2211,4171,924-946`, `src/ui/small.h:310-330`, `src/ui/editor.c:2402-2406` |
| H5 | 36/28 | A opens Rhythm. Use L/R for track 2, then its Swing field, the second Swing. Compare 24% with Off. | `src/ui/draw.c:3641-3651,3663-3664,4172,4234-4235`, `src/ui/editor.c:1400-1404,1464-1474,2405` |
| I1 | 33/18 | Select I, Lift +12. Compare the same four T4 pitches in bar 1 of H and I before transposition. | `src/ui/draw.c:3535-3543`, `src/engine/engine.c:732-736` |
| I5 | 34/40 | Listen at T4 gate ends. Reverb is Room across this song. Slip Angle selects Hall. | `src/ui/draw.c:1244,1421,1430,1459`, `tools/tutorial.c:162`, `src/engine/bus.c:277-280` |
| J1 | 31/29 | The departing block owns Fade. Move left to I to inspect Exit without pressing A to queue it. Return to PLAY before J5. | `src/ui/draw.c:3444,3535-3541,4177-4178`, `src/engine/arrangement.c:237-241,253-258` |
| J5 | 35/40 | With menus closed hold Menu first, then A. Line two at 2:35.370 gives 1.775 s before J7's first replacement. Releasing either ends Fill. | `src/ui/editor.c:2523,2612-2616`, `src/ui/draw.c:4003-4004`, `src/engine/engine.c:636-637,678-694,743-751` |
| K1 | 36/34 | Watch the Reduction meter under COMP. This readout measures compressor action. Confirm a small visible change on the loud return. | `src/ui/draw.c:1430,1495-1504`, `src/platform/queue.h:147` |
| K5 | 33/39 | Makeup reads +0 dB, Auto Makeup Off. Avoiding a boost after compression preserves the peak margin from the mix. | `src/ui/draw.c:1424,1469-1472`, `src/engine/master.c:48-55,166-169` |
| L1 | 34/30 | Select the enabled but muted T3 tile and tap A. This edits L's mute. Tap again or undo to restore the drum outro. | `src/ui/draw.c:4141-4144`, `src/ui/editor.c:2376-2385,992-1003` |
| L5 | 32/29 | Keep the hats playing. Menu > Save Song, choose an unused slot 01–16, A to select and A to confirm. | `src/ui/draw.c:2695,2782-2788`, `src/ui/editor.c:1037-1053,1084,381-391` |

**Ending decision.** The current menu offers Randomise (`src/ui/draw.c:2695-2701`). TF-M49 is absent from this base. Ship the exact L5 above unless Vary has merged into the implementation base. Only then replace its second line with `Try Vary on this drum groove` (28), check that action against the merged UI with new line references, and refresh the new song's text checks, regeneration and display fixtures. Leave the other worktree alone.

## 6. CPU risks and fallbacks

[TF-M12](../reports/TF-M12-REPORT.md) found large savings on repeated fixed pitches. Modulation, tool activity and patch changes make a quiet passage potentially expensive. Historical context only, from [TF-M48](../reports/TF-M48-REPORT.md) on desktop, is 45.58× real time for eight heavy tracks with REC and monitoring. Slip Angle with VIEW on measured 37.551 / 52.692 / 386.800 µs mean / p95 / max, 15 voices at peak and no late blocks or drops. Collect a fresh baseline on the implementation host.

| Where to measure | Specific risk | First musical change if too costly |
|---|---|---|
| A, B, L | A enables eight tracks for plain playback. B adds bouncing impacts, L still schedules muted bass. | Lower the bounce restitution, then shorten the hand drum tail. Keep the unmute exercise. |
| C, D | Four organ voices plus taps and two returns, then ensemble, stereo sample, two different gain envelopes and pendulums. | Shorten organ releases in C. In D keep the four-bob minimum and halve T6 Speed. Keep the two distinct triggers. |
| E → F | Swung snare repeats, two planets triggering plucks in Orrery, tempo-dependent delay tap crossfades, brake and the first sustained organ voicing. | Reduce Orrery to one planet, then thin the early roll. Retain the final ratchets. |
| F → G | Rain and choir in the break. Magnet, FM, pluck, four organ lanes and two modulated tracks on the first drop. | Lower droplet rate or spread magnet launches further apart. Shorten FM before losing a chord tone. |
| H | Seven parts including pipe, ensemble, moving wavetable chords, sample and busy hats. | Shorten the pipe release, then set T5 Speed to half. Keep T2's swung accents. |
| I → J | Fade copies state and runs two engines for one bar. Outgoing Fireflies can overlap Automaton. J7–8 add live repeats. | Keep the four-fly minimum, shorten string releases and slow the automaton to quarters. Retain the one-bar Fade and both Fill conditions. |
| K → L | Full-band peaks coincide with six parts, then an abrupt change to three enabled parts. | Thin T5 and shorten the string tail before altering the drum or bass pattern. |

- Follow `tests/budget.c:310-360` for **all 12 letters and whole**. Its 180-second block cap and `tests/tutorial.c:10` would truncate this song. Allocate test storage for 210 seconds plus a block and assert actual completion. Preserve M48's own duration checks. No allocation or locking in rendering.
- Before and after, use identical compiler flags, machine, sample bank and fake inputs. Report medians of repeated desktop runs of the unchanged heavy + REC + monitor and Slip Angle benchmarks. Run Low Water after, VIEW off/on with dummy capture, monitoring and recording, draining queues outside the timed callback. Include the held take. Time 256 frames at 48 kHz, **5.333 ms** deadline. Print blocks, mean/p95/max µs, callback immediately before and at each entrance, worst active voices including outgoing, late callbacks and REC drops. Keep worst observations alongside medians. Any missed deadline or drop warrants investigation and a rerun.
- Separately trace attacks, steals and peak occupancy per engine at audio rate. Six lanes per track and a 32-voice pool apply to each engine (`src/engine/engine.h:12-14`, `src/engine/engine.c:197-219`). A missing seventh or truncated Fill is a failure even if the timing passes. Check fade copies and overlap (`src/engine/arrangement.c:145-163,168-235`, `src/engine/bus.c:342-354,400-405`). Measure PLAY draw calls and frame CPU, then EQ and SCOPE analysis and draw cost separately (`tests/draw_calls.c:157-172,246-276`). Repeat coverage and mix checks after any simplification.
- Brick criteria for the orchestrator's later run are audio around **33% of one core** (about 1.76 ms mean per callback), max **≤2.55 ms**, **zero overruns and drops**, UI about **7–16%**. Supply the benchmark and inputs with instructions to compare scenes and check live Fill while recording. Desktop timing alone cannot verify these figures.

## 7. Implementation and evidence after review

1. **Freeze the baseline.** After owner review, record the actual base and hash the old songs, generators, fixtures and goldens. With identical build flags, bank and deterministic start state, collect reference renders of every existing song and loadable fixture, DEMO, Slip Angle and legacy BRICKSYNTH versions 1–8. Include ordinary playback, complete arranged renders with tails, and a full cycle for loops. Keep rejection tests for invalid inputs. Capture desktop budget numbers before editing.
2. **Generate one reference.** New GPL-3.0-or-later C11 `tools/tutorial2.c` writes `app/songs/tutorial2.tfly` using existing song, scene, row and caption writers plus the sound key comments. No new format, DSP, controls or settings. Round-trip all settings, order, starts, links, pitch lanes and captions. Build to a temporary output under build/ and compare bytes with the shipped song every `make test`. Keep M48's comparison independent. Add the test, fixture and clean lists (`Makefile:20,98,113,140-147`) and both packaging lists (`build.sh:23`, `tools/package.py:10`). Reconcile shared lists with M49 at merge.
3. **Load only.** Add ID 18 after TUTORIAL 17 and before DIALOGUE. Map it to `songs/tutorial2.tfly` and the exact label `TUTORIAL 2` (`src/ui/ui.h:59`, `src/ui/editor.c:372-383,665-667,1037-1038`, `src/ui/draw.c:203-212`). Test Load Song and confirmation, cancellation, wraparound, Save Song restricted to 01–16, and untouched originals after saving a copy. From DEMO in Load Song, seven Left presses now find TUTORIAL 2 and eight find TUTORIAL. Adjust the navigation in `tests/ui.c:3955-3958`. Verify Right from 16 reaches the two in order. Retain DEMO and existing autosave startup behavior (`src/main.c:88-90`).
4. **Fit the new name.** At 3× ten glyphs need 177 logical pixels in the NORMAL SEQUENCE file cell's 154. Render that label only at 2× (118 pixels), centered vertically within its current highlight. WATERFALL / TUTORIAL 2 needs 262 pixels in 246 at 2×. Use `WATERFALL/TUTORIAL 2` (238) there. Inspect SMALL and square too (`src/ui/draw.c:147-165,176-184,236-239,2782-2788`, `src/ui/view_draw.h:249-254`). Preserve every existing label and golden.
5. **Prove the score sounds.** In a dedicated M50 test use fresh engines and the bundled sample only. Compare two complete renders sample for sample on master and all eight stems, then verify exported PCM. Assert 150–210 s, the predicted frame counts, starts, internal advances, transitions, chord changes, ramps, mute, row mask and §2 counts. Exercise plain playback separately. Apply the §4 assertions to the unattended export. Run the two independent sidechain probes and all three §2 Fill takes. Report held-take peaks and reduction separately and keep that take within the same peak and dynamics limits. Simulate Menu + A and both release orders through the UI as well as forcing the held state in the test harness.
6. **Print coverage.** For each scene and track report row, chain, engine kind, source, real attacks, repeats, stem RMS/peak and change in master RMS signal when that part is removed. Measure the RMS of the sample-by-sample difference using a matched mute pass, with identical timing and seeds. Use the post-condition attack hook and fresh voice serials (`tests/tutorial.c:17-81`, `src/engine/engine.c:748-751`). Exclude mutes, empty cells, prior tails and the outgoing engine from new-event counts. Require attacks, nonzero stem energy and audible master contribution for every intended part. Check individual hat, rim and snare lanes separately. Verify L's bass is inaudible after the cut and sounds when unmuted. Print totals by kind and tool on the unattended pass, aiming at **15 kinds and 9 tools excluding Tracker**, assert at least 12 and 8 respectively. List conditions, ratchets, filters, routes, modes, transitions and held-only events separately.
7. **Prove the captions.** Check the literal list, one card each at bars 1 and 5 per scene, printable text, one separator, 40 per line and four cards max, including rejection cases. Exercise visits, bar 5, 3.6 s line switch, expiry, busy messages, REC, errors, Captions Off, fullscreen and selected-letter preview. Check all cards for overlap. Add RGB goldens and PNGs under `build/` for NORMAL, SMALL and square covering PLAY both lines, windowed VIEW in F/G, ARRANGE preview, a 40-character line, J's prompt and the new file labels. Use fixed transport and UI clocks following `tests/screens.py:21-44,246`. Review the actual screens and button paths against the finished audio.
8. **Regression and handoff.** Compare all old renders byte for byte with step 1, including old stems and startup. Run `make test`, `make sanitize`, `make ui-test`, `./build.sh` and `./build.sh desktop`. Require zero warnings, aarch64 glibc ≤2.31, unchanged shared dependencies and both songs in the packages. Use fakes and pipes only. Keep the orchestrator's platform, device, launch and capture files and `proto/` untouched.
9. **Walkthrough and report.** Add a “Tutorial 2.0” chapter to `docs/TUTORIAL.md` with actual entrances, edit paths and one listening exercise per letter, role and sound key, §2 diagram, plain loop, copy instructions, live Fill and the §4 comparison populated with measured numbers. Explain how Slip Angle maintains pressure and how this arrangement uses quiet bars for contrast. Update the old load directions and README navigation, tutorial links, load-only list, regeneration and benchmark inputs (`README.md:485,508-518,1984,2687-2693`). Leave Slip Angle's song, captions and generator untouched. Deliver `build/tutorial2.wav` and `docs/reports/TF-M50-REPORT.md` with file changes, controls, compatibility, full captions, row map, measured master and stem coverage, per-scene mix and CPU tables, speaker proxy, tests, build evidence, screenshots, listening notes and unverified device checks.

## 8. Owner questions

| Decision for review | Proposed answer | What to listen for on the first render |
|---|---|---|
| Does Low Water feel far enough from Slip Angle? | Keep G Dorian, 120–122 BPM and the quarter-note stereo echoes. | In C, can you follow the repeats between the two chord strikes? |
| How much should the floor fall away? | Keep F and I at eight bars each, around −19 and −20 LUFS, with a target of 8 LU range overall. | Do the chords hold your attention through F, and does G land firmly at unchanged playback volume? |
| Should the listener supply J's snare? | Leave the quiet rims in the unattended version. Start the prompt in bar 5 and reserve bars 7–8 for the held Fill. | Is the prompt early enough on PLAY, and does K still land if you skip it? |
| Should the outro demonstrate a reversible edit? | Keep T3 written and muted in L. Offer the unmute on a copy, then close with the save line unless Vary has merged. | Can a beginner hear the change immediately and restore the bare drums? |

**Stop for review here.** The only deliverable in this pass is this plan.
