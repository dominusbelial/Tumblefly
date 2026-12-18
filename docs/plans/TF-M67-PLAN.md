<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M67 · Música llanera on the Brick

**Owner review · 18 December 2026 · `tf-m67` at `f5047d6` (v0.11.0)**

I recommend **four new presets for existing string models, one new maracas voice and a strum shared by fretted instruments**. Start by listening to the cuatro and maracas together. If the stops on the cuatro and the left maraca do not agree, more elaborate harp synthesis will do little for the feel. Keep the two existing meters and use editable four-bar starters. Review those on the Brick before scoring the full song.

**First listen, quietly at one volume.** Compare [por corrido](../../build/m67/corrido.wav) with [por derecho](../../build/m67/derecho.wav). Count six and find the two dry strokes. Then compare the same cuatro exercise [together](../../build/m67/flat.wav), [9 ms across](../../build/m67/nine.wav) and [about 42 ms across](../../build/m67/wide.wav). Does the middle one read as one stroke? The last three are timed calls to the stock preview engine. The tracker lacks millisecond spacing at normal speed.

[Listening ZIP](../../build/m67/listen.zip) · [25 Tracker studies](../../build/m67/probes.tsv) · [three spacing controls](../../build/m67/spacing.log) · [single notes](../../build/m67/singles.txt) · [signal checks](../../build/m67/check.log) · [hashes](../../build/m67/waves.sha256). Local, disposable evidence in `build/m67/`. All music here is original. Only stock synthesis and in-memory parameter edits were rendered. No recordings, samples, performance data or optional pack supplied sound or notes. No application, UI, preset bank or bundled song changes. Assessments below are from measurements and code. Listener judgments, the proposed instruments, score and hardware performance are open.

## 1 · What to play and what needed correcting

- **Scope.** This is joropo llanero in the shared Colombian and Venezuelan plains tradition. Harp **or** bandola, cuatro, maracas, and the later acoustic or electric bass are a good starting group. [Smithsonian Folkways’ written account](https://folkways.si.edu/magazine-summer-2011-cimarron-joropo-plains-colombia/latin-world/music/article/smithsonian) also describes a wider family of instruments. Leave space for singing without synthesizing a singer. Golpe and pasaje are distinct forms. Pajarillo, seis por derecho, zumba que zumba, quirpa and gabán are indeed [examples of golpes](https://es.wikipedia.org/wiki/Joropo_llanero). The harmonic cycle matters as well as the accent pattern.
- **Arpa llanera.** [Artesanías de Colombia, Meta reference, p. 8](https://artesaniasdecolombia.com.co/Documentos/Contenido/38753_capitulo_instrumentos_musicales_arpa_cuatro_bandola_guitarra_maracas_-_meta_2021_revisado.pdf#page=8) explicitly gives **32–36** and diatonic. [TuCuatro](https://tucuatro.com/camburpinton/conoces-los-instrumentos-musicales-tipicos-y-representativos-de-los-llanos-colombo-venezolanos/) describes 32 or 33 nylon strings, [this construction account](https://sultanadellago.com/palafito/wp-content/uploads/2023/11/Ender-Perez-EL-ARPA-EN-EL-ZULIA.pdf#page=36) describes pedal-free examples. Use a diatonic layout for writing, no fixed 36-note limit. Right hand carries figures, runs and tune. The [left hand has several bass techniques](https://repository.udistrital.edu.co/server/api/core/bitstreams/6cbd6714-a0cc-497a-9ae3-8b6afe6a8076/content#page=31). Use *bordoneo* here for a featured, articulated bass figure.
- **Cuatro.** [Open strings](https://tucuatro.com/aprende/leccion/afina-tu-cuatro-venezolano/) in physical stroke order are **A3 D4 F♯4 B3**, MIDI **57 62 66 59**. The fourth sound falls below both inner strings. Use four single nylon strings. Preserve unisons. [The stopped strum](https://sedici.unlp.edu.ar/bitstream/handle/10915/122948/Documento_completo.pdf?sequence=1#page=33) is a rhythmic event. A quiet chord alone misses the contact. Use *apagado* for the stopped action and test how much audible *chasquido* belongs in it.
- **Bandola llanera.** [Single courses and frets](https://coscyl.com/instrumentos/es/node/265), [octaves](https://udrum.io/tuner/bandola-standard) and [Colombian technique notes](https://www.fundacionbat.com.co/instrumentos.php?IDTipoInstrumento=5) support **A2 D3 A3 E4**, MIDI **45 50 57 64**, traditionally seven frets, often more today. Two wound lower strings, two nylon trebles. Test quick plectrum attacks and a separate finger-plucked *jalao* answer. Tremolo alone misses that gesture. Drop the flamenco analogy. The brief misattributes the article to the Lute Society of America. It appears in [American Lutherie 124, Guild of American Luthiers](https://luth.org/journal/american-lutherie-124-winter-2015/).
- **Maracas or capachos.** Capacho is also one possible seed. [Technique handout, p. 2](https://noblepercussion.com/wp-content/uploads/2025/01/Handout-Colombian-and-Venezuelan-Maraca-Technique.pdf#page=2) distinguishes up/down impacts, wrist tremolo (*floreo*), a quick lateral sweep and continuous circular *escobillao*. The moving seeds are inside the shell. [Colombian description](https://www.fundacionbat.com.co/instrumentos.php?IDTipoInstrumento=4) also uses *regao* for continuous movement. Keep the two hands playable separately. A fixed high/low sex assignment is unnecessary.

## 2 · Gap audit

Rebuild from the root with `bash build/m67/run.sh` using [audit.c](../../build/m67/audit.c), [spacing.c](../../build/m67/spacing.c) and [check.py](../../build/m67/check.py). [Study writer](../../tools/study.h) saves and reloads each .tfly. All 28 WAVs are 5 s, 48 kHz stereo PCM16. Four 3/4 bars at quarter = 180, then one second to hear release. The Tracker files include an extra blank link for this purpose. D major, 12-TET A440, seed 6701, straight, dry, track volume 80 unless mixing. No voice steals. Repeat generation matched [all 28 hashes](../../build/m67/verify.log).

**Full / HP** below are maximum momentary LUFS of the stereo master before PCM conversion, 400 ms windows every 50 ms, with the second reading high-passed at 150 Hz before K weighting. Peak is sample dBFS. **Edge** is 2.5 kHz first-order high-pass RMS relative to full mono RMS in dB, closer to zero means more treble. Phrase readings measure different music from the M48a singles. HP is a speaker proxy. Neither meter establishes likeness.

### Arpa · sustain against speed

| Take | Full / HP | Peak | What survives |
|---|---:|---:|---|
| [Harp melody](../../build/m67/treble.wav) | −14.22 / −14.44 | −7.20 | 30 starts, three rotating lanes. Twelve sixteenths from 2–3 s, 83.33 ms apart. |
| [Harp left hand](../../build/m67/bordon.wav) | −18.08 / −21.46 | −10.62 | 12 starts on two lanes, short lead-in at step 7 before step 8. Low attack lacks upper detail, edge −22.66 over the first two bars. |
| [Both hands](../../build/m67/harp.wav) / [one treble lane](../../build/m67/one.wav) | −13.31 / −14.23 vs −15.48 / −17.13 | −4.73 / −7.46 | Both start 42 notes. Occupancy falls 5 → 3. Reusing one lane replaces ringing notes. |
| [11-String Guitar](../../build/m67/alto.wav) / [brighter Harp](../../build/m67/bright.wav) | −13.20 / −14.53 vs −13.60 / −14.20 | −4.10 / −4.67 | Run edge −13.03 vs −9.99, stock Harp −12.19. Keep the Pluck delay, shorten release. |
| [Brighter low part, Trim +4](../../build/m67/low.wav) | −15.33 / −18.02 | −6.33 | Left-hand edge −16.74. Useful separate balance. Too loud as the general treble preset. |

At 4.0–4.2 s stock both-hands RMS is −20.61 dBFS, bright −24.65. [Pluck](../../src/engine/sound.c) gives a pick-point burst, dispersion and progressive high loss. There is no shared soundboard or selective hand damping across strings. Start with lane rotation, short gates and an independent left-hand slot. Listen for a synthetic tick in exposed runs before considering another exciter.

### Cuatro · time, stop and direction

D–G–A7–A7, six alternating strokes per bar, stopped on eighths 1 and 4. All five Tracker takes start **96** notes in four lanes. Level 86 stopped, 51/62 open. GAT 2/8. The last column compares median mono RMS 85–145 ms after a stop and after the following open stroke.

| Take | Full / HP | Peak | Stop / open, dBFS |
|---|---:|---:|---|
| [Classical Guitar, gates alone](../../build/m67/block.wav) | −11.58 / −12.62 | −1.55 | −16.61 / −17.91 |
| [Separate Palm 96 slot](../../build/m67/damped.wav) | −13.67 / −14.71 | −3.88 | silent in PCM / −17.91 |
| [Shorter open string](../../build/m67/short.wav) | −15.04 / −16.07 | −4.73 | silent / −19.96 |
| [Same with offsets 0,1,2,3 reversed on return](../../build/m67/ticks.wav) | −16.28 / −17.33 | −8.61 | −70.08 / −19.54 |
| [Short, Trim +2](../../build/m67/trim.wav) | −13.04 / −14.07 | −2.73 | silent / −17.96 |

Stock release is 280 ms. A 27.78 ms gate still leaves the stop stronger than the open stroke in that window. Palm 96 with attack 1 ms and release 17 ms clears space. It still excites four pitched strings. Listen for missing hand contact. [Courses](../../src/engine/engine.c) flips the pick flag after **each** start, alternating within a chord. Course 0 disables the second string. Neither Split nor the paired attack's 78/138-frame delay can sweep four different pitches.

At 180, each tick is **13.889 ms**. Minimum four distinct consecutive ticks span **41.667 ms** at 1×, or 10.42 ms at 4× with four times the local grid. Step jitter moves all lanes together. For the three preview controls above I called `note_on` in physical order and reversed on return, with **0 / 144 / 667 frames between strings**, then released all strings 1,450 frames after the last stopped attack or 3,800 after the last open one. Full **−15.60 / −16.94 / −16.31**, peaks **−4.86 / −6.84 / −8.68**. These share the short patch and auto-alternation. Allocation is by preview voice, release is relative to the last string, and these controls have no saved step equivalent. Judge the spacing within that trio.

### Bandola · a pick and a reply

Two bars of 12 picked notes A2–A4 then E4 and A4 tremolo for one bar each. X2 on every sixteenth gives 48 attacks at **24/s**, 60 starts total, one lane. This is a stress speed.

| Take | Full / HP | Peak | Finding |
|---|---:|---:|---|
| [Mandolin](../../build/m67/mandolin.wav) | −14.96 / −15.45 | −9.78 | Strong pick and alternating direction, but paired even at A2. |
| [Course 0, Ring 57](../../build/m67/single.wav) / [Trim −2](../../build/m67/solo.wav) | −14.41 / −14.90 vs −16.41 / −16.90 | −8.32 / −10.32 | Correct single string, no detuned partner. Rebalance after switching. |
| [Fir guitar](../../build/m67/fir.wav) | −17.54 / −17.95 | −12.66 | More top on single picks, first two bars edge −15.50 vs −17.92 for single Courses. No alternating pick. |

Median first 1–9 ms over 30–39 ms of each repeated hit is +0.98, +0.92 and +0.28 dB respectively. All three run together at that speed. Keep single Courses and use fewer repetitions, rests and separate bright upper answers. No automatic jalao or independent finger/pick identity today.

### Capachos · one track

Three bars of left accents and two lighter right hits per group, then a right-hand hold under two left accents in bar four. 21 starts, two lanes. The hand labels describe the exercise. Existing voices have no hand parameter.

| Take | Full / HP | Peak | What is missing |
|---|---:|---:|---|
| [Hat, Noise](../../build/m67/noise.wav) | −17.93 / −17.97 | −3.38 | Level 96 vs 65 gives +3.39 dB over the first 30 ms. No sustained movement. |
| [Shut hat, Drum](../../build/m67/drum.wav) | −19.30 / −19.33 | −1.32 | Same accent contrast, metallic two-oscillator product in the noise. Both hats are centred for this test. |
| [Three Noise slots](../../build/m67/brush.wav) | −19.71 / −19.71 | −11.40 | BP 5.7/4.0/5.1 kHz, resonance 38. Right/left decays 60/46 ms. Sweep ADSR 52/140/52%/55. Accent +1.90 dB. |

From 3.6–3.8 s both hats are silent in PCM. The held brush gives −28.81 dBFS RMS. It is steady filtered noise. On **all three** takes the first two light hits match sample for sample over their first 30 ms. The ordinary noise state restarts by track. The gaps are changing seed impacts, a moving sweep and access to both hands from one patch.

### Bajo and ensemble

Eight root/fifth notes across four bars, E1–E2, one lane, no AMP. [Palm bass](../../build/m67/palm.wav) **−16.01 / −22.62**, [Bass Grit](../../build/m67/grit.wav) **−16.56 / −21.64**, [Deep bass](../../build/m67/deep.wav) **−16.66 / −24.06**, [edited Palm](../../build/m67/bajo.wav) **−15.88 / −21.40**. First two bars edge −27.67, −21.42, −31.96 and −22.52 dB. The sine loses most on the speaker proxy. Edited Palm gives definition without an insert and is silent over 4.0–4.2 s. It is a plucked electric-style option. An acoustic body or string slide would still need work.

The two opening mixes use **bright, short, brush, bajo** at volumes **47, 26, 60, 56**. Both have 167 starts. Corrido reaches 12 occupied lanes, −14.70 / −16.38, peak −2.33. Derecho reaches 11, −15.28 / −17.09, peak −4.12. Only the placement of stops, maraca strokes and first bass attacks changes. Both retain the same harp study and final sweep. These studies isolate the accent change.

## 3 · Instrument pass

Append **five built-ins** after Classical Guitar and before the optional bank. Use the existing SOUND → Preset picker and short playing hints. Keep the families in [presets.h](../../src/engine/presets.h). A new Llanos category would separate bass and drums from their peers and complicate the contiguous kit range. Keep AMP off in these examples. Loading a sound leaves the track's FX alone. A440 12-TET is the starting song tuning in [tuning.c](../../src/engine/tuning.c), not a tuning forced by a preset.

| SOUND family and proposed name | Starting values, other fields inherited from [factory patches](../../src/engine/presets.c) | M48a measured single, full / HP, peak | Brick allowance per occupied voice |
|---|---|---|---:|
| Pluck · Arpa Llanera | Harp, Damping 24, Brightness 82, Pick 27, Stretch 0, Attack 1 ms, Release 360 ms, LP 8500. Rotate three treble lanes. | C4 −17.88 / −18.82, −11.94 | 45 µs |
| Pluck · Cuatro | Classical Guitar, Course 0, Pick 29, Palm 14, Ring 48, Attack 1 ms, Release 80 ms, LP 6900, Trim +2. | Open C4 −17.61 / −18.81, −9.38. Recheck stopped strums separately. | 55 µs, reserve 60 with contact |
| Pluck · Bandola Llanera | Mandolin, Course 0, Pick 12, Palm 8, Ring 57, Trim −2. Alternate on one lane. Add an accented second lane with a shorter gate for jalao. | C4 −17.66 / −18.85, −10.51 | 55 µs including X3 |
| Drums · Maracas | New opt-in shaker. Start with Seeds 60, Shell 48, Drag 55, Contrast 20, each 0–100. Noise fallback below. | Proxy right C4 −25.35 / −25.35, −10.99. New voice unmeasured. | 45 µs per hand, 90 for two |
| Bass · Bajo Llanero | Palm bass, Pick 35, Brightness 64, LP 3400, Release 100 ms. Keep Damping 47, Stretch 8, Trim +7. Shorten gates under harp answers. | C2 −15.69 / −21.37, −4.78 | 50 µs |

**Bordoneo.** Stock Harp C2 is −19.73 / −26.90. Bright alone gives −19.69 / −24.49, still below the bass floor. Save a second copy of Arpa in the starter and song with **Trim +4** for the low part, 45 µs per lane. C2 −15.69 / −20.49, peak −6.87. Its C4 is −13.88, so restrict that slot to the bass part and teach the register change. Keep one general harp preset. Compare T5 alone and against T4 before adding another factory sound.

**Acceptance.** [M48a](../reports/TF-M48a-REPORT.md) settings, Level 100, volume 80, no sends, 0.8 s held in 2 s. Require finite stereo, peak below 0 dBFS, C4 melodic −18 ±1.5 LU, C2 bass −16 ±1.5 and HP ≥ −24. Check the low slot explicitly. For maracas use closed-hat duty −24 on each ordinary hit, accent/open-hat −22 for accented hits and sweeps, same tolerance, plus the simultaneous hands pattern. Give this ID its own branch in [levels.c](../../tools/levels.c) before the Drum model lookup. Append it after the existing drum list and update the exact count assertion without changing kit positions or the eight existing −15 ±1.5 pattern checks. Sweep Levels 40/70/100 on dry stems, arpa 36–91, cuatro 57–78, bandola 45–71 plus modern extension to 76, bajo 28–55. Inspect tuning, pitch rank, adjacent jumps, unisons, peaks, residual clicks and headroom. These are audition ranges.

### One step, one physical stroke

1. **Entry.** In Advanced PHRASE → **Select + A** extend Steps with **Strum**, initially Off. **A** opens the shape picker. Start with D, G, A7, Dm, Gm and Custom. Show actual notes and fret offsets. Picking a shape writes ordinary notes in lanes 1–4 on **one step**, one instrument, one offset and separate GAT values. Custom reads occupied lanes in physical order, up to six. Never sort by pitch or coalesce unisons. Show a conflict before overwriting another part. **Up/Down** selects shape, direction, spread or stop, **Left/Right** changes it, **X** previews, **A** applies as one undo, **B** cancels, **Y** helps. **Select + B** on Strum removes just the gesture. Compact step hint e.g. `D 09 CUT` with Down written out in help. Leave Simple unchanged.
2. **Voicings.** Frets measured from A3 D4 F♯4 B3 are D **0 0 0 3**, G **2 0 1 0**, A7 **0 2 1 2**, Dm **0 3 3 3** (A3 F4 A4 D4), Gm **1 0 1 3** (B♭3 D4 G4 D4). Down traverses 1→4, Up 4→1. Spread is **first to last** in ms, default 9, range 1–24. Open uses GAT 8. Stop starts at GAT 2. Level sets emphasis independently. Preserve the chord explicitly under edits and on old readers. No dependency on Chords or a global retune.
3. **Playback.** Start from the scheduled tick after timing and swing. For N accepted strings, start rank j at `round(j × spanFrames / (N−1))`, first at zero. At 9 ms and four notes this is **0, 144, 288, 432** frames. Single remaining note starts immediately. Set one Courses pick direction on all four before initialization. Leave ordinary auto-alternation untouched. For Stop, use a transient voice-local Palm 96, 17 ms release and short damping of any previous ringing strings of that part. Blend one small seeded high-passed 3–8 ms contact burst on the first string, proportional to Level. A/B against the dry Palm version. Retain only if it improves chasquido without a hat-like tick. No extra voice. A Pluck guitar can use its Piece Palm path, preserving other variants. First ship for Courses and plain Pluck, excluding quills and tangents.
4. **Boundaries.** Preserve per-lane GAT countdown from the common grid attack and normal note-offs. Cap the span before the earliest actual gate end or next local step, including late offsets and high speeds. Coalesce to one frame if necessary. Keep older strings sounding up to their own replacement. Use fixed pending attacks, at most one per participating lane, integrated with the next render deadline, separate from M35’s repeats. Pass immutable note, level, lane and direction to dispatch. Cancel outstanding starts on replacement, OFF, transport stop, scene Cut and live release. Isolate outgoing fades. Never leave a delayed note after a seek or steal. Test stop/start at every rank, block splits, one-tick gates, tempo changes and onset MIDI timestamps. Same-pitch strings need correct final MIDI release.
5. **Combinations.** Use ordinary notes with a common offset, same slot and GAT. Keep unrelated lanes out of a strum row. Disable entry on incompatible rows and explain why. Evaluate M35 lane conditions once and spread survivors. For an all-or-none fill use the same Fill condition on all strings. Independent Chance can thin chords. Keep ratchets, RTR, active arpeggiator, added harmony and mixed offsets on their existing paths. If a subsequent edit makes the gesture inapplicable, indicate bypass and play the underlying cells. No new FX opcode consuming the gate column.
6. **Live.** Add opt-in **Keys → Strum** via the Advanced track settings. Show the active shape above the pads. D-pad selects four displayed shapes, **L/R** pages banks, **A/B** play down/up, **X/Y** stopped down/up. Keep **Menu + Y** help, **Select** note takes and normal Keys on exit. A new stroke replaces the prior group using four of the six shared live voices. Reserve full groups, report a busy pool instead of half a chord. Release as a group. Record one timestamp and gesture, quantize the group once, then write the shape into consecutive free lanes with common offset and gates. Preflight all strings and linked copies in [notes.c](../../src/engine/notes.c), skip and report a whole conflict. Test undo, MIDI sustain, held direction changes and leaving Keys. Do not route through the ordinary pitch-sorting harmony stack.

### A pair of maracas in one slot

Use the [M53 pad idea](../reports/TF-M53-REPORT.md) with one instrument, **no kit installation**. On this model only, map the eight Keys pads in normal order directly to consecutive note codes. Show stroke and hand in Steps, picker hint and Keys. MIDI and saved notes use the same map.

| Key | Up / 60 | Down / 61 | Left / 62 | Right / 63 | A / 64 | B / 65 | X / 66 | Y / 67 |
|---|---|---|---|---|---|---|---|---|
| Gesture | R down | R up | L down | L up | R accent | L accent | R sweep | L sweep |

Treat these as gestures through transposition, pitch lock, Follow, steering, Vary, octave changes, note recording and scene recall. Other keys default to a dry hit. Keep pitch-independent drum behavior even with a Noise fallback. Put right hand on lane 1 and left on lane 2 for independent releases. One lane is enough for interleaved hits. Preserve overlapping L during R sweep. X2/X3 is for floreo. A short sweep gate gives a lateral swish, holding extends a moving circular brush until release.

**DSP trial.** Excite two damped shell bands near 3 and 6 kHz with bounded stochastic impulses. Use the existing PRNG and a nonzero seed derived from song seed, track, hand and event sequence. Vary density with Seeds, centres with Shell, decay and sweep overlap with Drag, and small hand differences with Contrast. A quick cluster decays in roughly 25–65 ms. Accent adds a dense leading impact and a harder high band. Upstroke has a softer return. A sweep ramps through shifting density and spectral balance, with a smooth release. Cap work per sample, compute coefficients at control rate, use fixed voice union storage. Test distinct successive attacks, consistent mean between hands, sustained mid-sweep energy, clean choke per hand, identical rerenders, direct cues and mono. Avoid adding a global random stream.

## 4 · The rhythm fits now

**One shared clock, two accents.** [Rhythm](../../src/engine/rhythm.c) already gives 12 sixteenths for both 3/4 and 6/8. Group starts are 0/4/8 or 0/6. BPM counts quarters even in 6/8, so 180 gives 120 dotted quarters/minute and a one-second bar. Set the song to 3/4 for the bass count. The meter and accent boosts are global. A scene cannot switch just one track to 6/8. Write the contrasting weight with Levels, stops and rests. No per-track accent grid, new swing curve, tempo multiplication or new meter needed.

Here is the working convention from [Universidad Distrital, §1.2.3.1](https://repository.udistrital.edu.co/server/api/core/bitstreams/5eaabf47-3b91-4656-a696-68a03e64ef92/content#page=18). The [left-hand accents in corrido](https://repository.udistrital.edu.co/server/api/core/bitstreams/12cc723d-9349-4507-b3a9-993b9cd400b2/content#page=31) and [right sweep over left pulses](https://www.musicaenclave.com/articlespdf/joropollanero.pdf#page=16) suggest these exercises. Direction, levels and the exact hand choreography are starting choices for a player to correct. The **accent** can be a stop. It need not land on a metronome click.

| Count aloud | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Bar-relative sixteenth, decimal | 0 | 2 | 4 | 6 | 8 | 10 |
| Three quarters | 1 | · | 2 | · | 3 | · |
| Two groups of three | 1 | · | · | 2 | · | · |
| Corrido · cuatro | Down | Up | **Stop down** | Up | Down | **Stop up** |
| Corrido · maracas | R down | R up | **L accent** | R down | R up | **L accent** |
| Corrido · bass | root | · | · | · | fifth | · |
| Derecho · cuatro | **Stop down** | Up | Down | **Stop up** | Down | Up |
| Derecho · maracas | **L accent** | R down | R up | **L accent** | R down | R up |
| Derecho · bass | · | · | root | · | fifth | · |

Start straight with Timing, Velocity variation, accent boosts and Swing zero. Swing shifts alternate divisions. The hand stops need explicit placement. Keep all tracks at 1×. Speed offers ¼, ½, 1, 3/2, 2 and 4×. It changes chain traversal. Use X2 or X3 on the bandola instead. For variety swap the right hand for a held sweep in bar 4, retaining the left accents. Use M35 Fill for a short answering figure. Pass counts belong to phrase visits and reset on scene entry, so write the demo's essential changes explicitly.

**Three starter files.** Generate small, ordinary load-only songs from one four-bar writer, grouped together in the existing song picker. Save edits to a numbered slot. No automatic overwrites or new Simple controls. Use [the four-bar cycles in table 1](https://repository.udistrital.edu.co/server/api/core/bitstreams/605262e5-8ef3-4914-aaa1-7704d6e49faa/content#page=20) and [Banco de la República’s distinctions](https://babel.banrepcultural.org/digital/api/collection/p17054coll30/id/1898/download#page=13). Each chord lasts one bar. Leave the melody open.

| Starter | Quarter BPM | Harmony | Feel |
|---|---:|---|---|
| Seis Derecho | 180 | D · G · A7 · A7 | Derecho, dry stops at 1 and 4 |
| Pajarillo | 180 | Dm · Gm · A7 · A7 | Derecho, raise C to C♯ over A7, keep Follow and Lock off |
| Gaban | 156 | Dm · Dm · A7 · A7 | Corrido, left accents at 3 and 6 |

A phrase stays **16** steps. Four bars are **48 steps = three full links**, starting at absolute steps 0, 12, 24, 36. PHRASE shows those as link/step **1/00, 1/0C, 2/08, 3/04** with one-based links and hex steps. Use `p = (12*bar + step)/16` with integer division and the remainder for the cell. Never pad each bar to 16. Three backing tracks need nine phrase slots per starter. Keep explicit empty time on a fourth lead track if recording there.

### Draft for docs/TUTORIAL.md · Start a joropo

> Open **Menu → Load Song → Seis Derecho**, press **A** twice and **Start**. Count “one two three, four five six”. On **T3** the left maraca lands on **one** and **four**. Add **T2**. Hear how the cuatro stops the chord on those same strokes?
>
> Bring in **T4**. Tap three steady beats on **one, three, five**. The bass waits through the first tap and plays the next two. Keep tapping while you listen to the two groups above it.
>
> Try D5, F♯5, A5 and a rest on **T1**. Let the strings overlap on different lanes. For a fill, hold the right sweep through the last bar and leave the two left hits in place. Save to a numbered slot. Try **Gaban** next and listen for the stops moving to **three** and **six**.

## 5 · Original demo proposal · Vuelta al estero

Instrumental in D major, 12-TET A440. A lyrical pasaje in corrido opens out into a seis por derecho. **88 bars, 96 seconds of music, 1:40 with the four-second export tail.** No lyrics, quotations or existing melody. This is a composition outline. The A/B mixes above are separate exercises.

**Write the tune around a breath.** In the first D bar play F♯5 for two eighths, E5 for one, A5 for two, then rest. Over G answer B4–D5–G5–F♯5–D5 with lengths 1,1,2,1,1 eighths. On the return let the left hand fill the rest. For the fast section compress the three-note call into sixteenths, repeat a third below within the scale and leave space for the two stopped strokes. On bandola answer an octave lower with an open E4 on the dominant and two short tremolo bursts. Resolve the final A7 to a single D chord with a breath before the downstroke.

**Parts.** T1 Arpa Llanera, three rotating lanes plus a fourth for chord tops, or Bandola Llanera on two lanes in D. T2 Cuatro, four lanes. T3 Maracas, two lanes. T4 Bajo Llanero centred, one lane. T5 low arpa, two lanes, rests throughout the bandola feature. T6–8 free. Start volume 48/23/55/53/32, raise T1 to 60 on bandola. Slightly separate the harp and cuatro with patch pan −12/+16. Give T1 and T5 modest Space 12/8. Avoid doubling every bass attack. When T5 plays a run, leave T4 out. No AMP, random timing, FX pump or automatic harmony.

Use one SEQUENCE row per letter, five consecutive chains per row starting at 0, snapshots with Sounds on, Cut joins, no tempo ramp, final End Stop. Keep downbeats aligned, release before each seam and test direct entry. Supply real blank links for rests. The four-bar seis cycle above repeats under C–E. The first eight pasaje bars use D G D A7 Bm G A7 D, then vary the return. Each caption pair below fits two 40-character lines. Place a second cue near the answer, within four per scene.

| Scene · row | Bars · start | BPM · links per track | Writing and risk | Caption lines |
|---|---|---|---|---|
| A · 00 | 1–16 · 0:00 | 144 · 12 | Pasaje. Harp alone, then left-hand answers and quiet cuatro. Exposed decay. | `T1 sings above the low strings` / `T5 answers in the gap` |
| B · 01 | 17–32 · 0:20 | 144 · 12 | Return with bass and both hands of maracas. Pull T4 back for a bordoneo. | `Count six. Stop on three and six` / `T4 plays beats one and three` |
| C · 02 | 33–48 · 0:40 | 180 · 12 | Seis. Expose T2 and T3 first, then add bass and the short harp call. Check tempo cut. | `T2 stops on one and four now` / `Tap three beats. Bass skips beat one` |
| D · 03 | 49–64 · 0:56 | 180 · 12 | Bandola takes T1. Pick, finger answer, X2 then rest. Check scene sound recall and bursts. | `Bandola takes the tune` / `Two quick picks and a high reply` |
| E · 04 | 65–80 · 1:12 | 180 · 12 | Harp returns. Sweep under L accents, treble runs and bass handoff. Densest releases. | `T3 holds a sweep in one hand` / `The other keeps the two accents` |
| F · 05 | 81–88 · 1:28 | 180 · 6 | One cycle, then G D A7 D. Pull back to one unison stop. Check coincident peaks and tail. | `Two groups above three beats` / `Hear the hands finish together` |

Six scenes, six order slots, 30 chains, **330 links** before sharing, below 2,048 phrases and 256 chains. Plan for 13 sounding lanes including releases. Keep snapshots small and cut only after checking tails. Aim for **−16 ±0.5 integrated LUFS**, ≤ −2 dBTP, limiter armed with zero gain reduction. Export stereo 24-bit, each stem, compensated mono and HP150. Check the loudest coincident stops and the quiet pasaje separately. Provide a captioned direct cue to each instrument and a credits line for the original composition.

## 6 · Cost and compatibility gates

### A53 screening estimate

All costs are **µs per 256 frames at 48 kHz**. [Probe driver](../../build/m67/cost.c) uses [voice_budget.h](../../tests/voice_budget.h), 750 blocks, playing-empty subtraction, median of three runs, pinned desktop CPU 6. The [raw log](../../build/m67/cost.log) includes p95, maximum, entry, occupancy, steals, late blocks and drops. 48 voice runs reached expected peak occupancy with zero steals, late blocks or drops. This measures the current patches. It does not time the new scheduler, contact or shaker.

[TF-M56c](../reports/TF-M56c-REPORT.md) reports **measured** Solo Violin 32nd restarts at 56.188/56.457 µs for 8/32 voices on the Brick. Here the equivalent desktop references are 3.177/3.167. Scale the **net** restart medians by the matching ratios, about 17.7× and 17.8×. The earlier report's Harp 2.355, Mandolin 3.550 and Timpani 2.659 are desktop restart numbers. Do not treat them as measured ARM costs. The measured bowed range is roughly 46–73 µs and the earlier six-track, 11-lane texture 0.67 ms mean, 0.83 ms p95.

| Current patch | Desktop 8 / 32 | Estimated A53 8 / 32 | Planning allowance |
|---|---:|---:|---:|
| Bright harp | 2.016 / 2.002 | 35.7 / 35.7 | 45 |
| Low harp | 2.094 / 2.045 | 37.0 / 36.5 | 45 |
| Cuatro open | 2.270 / 2.260 | 40.1 / 40.3 | 55 open, 60 stopped |
| Single bandola | 2.281 / 2.258 | 40.3 / 40.3 | 55 |
| Bandola X3 ramp | 2.301 / 2.280 | 40.7 / 40.6 | 55 |
| Edited Palm | 2.163 / 2.088 | 38.3 / 37.2 | 50 |
| Right Noise proxy | 1.264 / 1.270 | 22.4 / 22.6 | 45 for shaker including two filters and moving excitation, lowest confidence |

Full four-track studies through `render_block` with VIEW, fake capture and recording, three runs each, 750 blocks covering four seconds. Corrido median mean **21.97 µs**, worst p95/max **27.90/63.65**. Derecho **21.95**, **27.29/34.08**. No steals, late blocks or drops. These are desktop callback measurements. The demo estimate uses the M56c **450 µs fixed allowance** plus occupied lanes at the prices above. The densest harp case is **450 + 6×45 + 4×60 + 2×45 + 50 = 1,100 µs**. Bandola scene **450 + 2×55 + 4×60 + 2×45 + 50 = 940 µs**. Six live voices charged at 60 add 360. A stress bank of 32 at 60 alone plus overhead reaches 2.37 ms, above the mean goal. Keep the demo sparse. These sums cannot predict maxima.

**Device handoff.** The [AArch64 baseline pack](../../build/m67/bench.tar.gz) contains only the current-engine probe and studies. From its extracted `m67/` directory run `./build/m67/cost-aarch64`. Cases 0–6 match the log keys Violin, bright, solo, bajo, brush, low and trim. Cases 7–8 are the mixes. [Build recipe](../../build/m67/bench.sh). The orchestrator runs this on the Brick. In implementation add a permanent target to `make brick-bench-pack`. Pair 1/8/16/24/32 held and restart voices, low E1, X3, four/six-string strokes, repeated stops, two sweeping hands and the complete loaded demo with scene jumps, cold starts and REC/VIEW off/on. Check **≤1.76 ms mean** (33% of a core), p95 and max **≤2.55 ms**, no overruns at 5.333 ms, zero steals or drops, UI about 7–16%. Report baseline and candidate side by side. If too heavy, simplify the second shell band or contact first, thin overlapping replies and remeasure. Keep the pulse and stops intact.

### Save, edit and playback

- Preserve the eight-byte Step and five-byte StepRule. Add one zero-default byte per phrase position beside the rule grid, **32,768 B** per Song. Bits 0–4 store total ms, 5 Up, 6 Stop, 7 reserved. Zero byte means off. Shape is already in the lanes. Expected Song 3,303,768 → 3,336,536 B before other changes, 52,134 history chunks of 64 B within the 16-bit index. Check actual sizes, queue copies, stack, the 100-edit journal and dense eviction. Extend [32-phrase dirty pages](../../src/platform/queue.h), scene and Vary partial copies, note takes, duplicate, clear and undo. A gesture follows every link to its phrase.
- Keep v7/v8. Write optional `#tf-strum phrase step direction ms stop` only for nonzero gestures with zero-based phrase 0–2047, step 0–15, direction 0/1, duration 1–24, stop 0/1. Write the ordinary notes, levels, offsets and short GAT first. Add a distinct `#tf-shaker target instrument seeds shell drag contrast` in the matching base (−1) or scene bank over a centred Noise patch, BP 5700, attack 3, decay 60, sustain 0, release 28. Reuse Orchestra's spare model capacity with explicit type checks and a dedicated dispatch. Audit comparisons assuming Kettle or higher means struck. No Piece conflict. Unit fields 0–100. Mirror in My Sounds. Keep absent records neutral. Reject wrong scope, duplicates, bad counts, orphaned records, illegal flags and out-of-range values transactionally.
- Check [song.c](../../src/engine/song.c) on the current reader as well as the new one. Earlier readers that skip the comments get simultaneous chords, gated stops and short Noise strokes, lose sweep/direction and discard those extensions on resave. Test against files with just those comments stripped. Keep starter IDs in the legacy range. Older 128-phrase builds may reject the full score if it uses higher IDs. Try interning repeated backing first. Preserve every old preset and built-in song ID, pack lookup by slot, and **DEMO** startup.
- Compare old versus candidate across every `app/songs/*.tfly`, both fixtures, nonempty BRICKSYNTH migrations and pack present/absent. Require byte-identical canonical legacy saves and 24-bit masters/stems, matching split-block float hashes (256 vs 19+237), no changed PCM or screen goldens. Add event ledgers and dry stem assertions for every new gesture, silent lanes, exact rank frames, step 0F wrap, direct cues, fill, priority, MIDI, clipping, deterministic variation, Stop and fade. Exercise invalid edits and insufficient space. No allocation, locks or file reads in rendering.

## 7 · Delivery after owner approval

| Gate | Reuse and deliver | Review before continuing |
|---|---|---|
| **M67a · playable ensemble** | M56c/M66 Pluck and single Courses, M48a levels, M53 picker and pads, M35 Steps and scheduling. Add five patches, shaker, shared strum, live playing, recording, optional records, regression tests and A/B studies. | Compare 0/9/shorter spreads, palm vs contact, both maraca hands vs held sweep, low harp with/without bass. Check player comfort, speaker and device costs before freezing. |
| **M67b · rhythm and song** | Existing Rhythm and M35 Fill, four-bar writer, M66 generator, captions, loading and ledger. Deliver the starters, full original piece, stems, master, tutorial, credits, packaging and demo benchmark. | Owner checks both feels and handoffs. Require a complete Brick playthrough with every cut, direct scene starts, VIEW and REC. |

For each implementation gate run `make test`, `make sanitize`, `make ui-test`, levels including the pack when available, matched desktop budgets, `./build.sh` and `./build.sh desktop`. Require zero warnings, GLIBC ≤ 2.31, no new shared libraries. Capture new screens in normal, small and square layouts. Update README catalogue, MANUAL, hints, help, navigation tests and release manifests. Keep gamepad labels, picker overlays for long lists, SPDX headers, GPL-compatible material and generic sound/song names. Leave launch, setup, realtime, capture, device configuration and proto alone.

**Reusable in M68 and later.** Share seeded impact/brush excitation, hand and accent mapping, a one-slot Keys map, levels and two-hand tests. Share the ordered-lane strum scheduler, spread editor, mute contact, six-string custom voicings, group recording and MIDI release tests with guitar parts in guaracha, cumbia or vallenato. Keep the cuatro tuning, golpe cycles and hand accents in content. No M68 score or style design here.

### Evidence from this planning pass

The only repository addition is this plan. [Normal tests](../../build/m67/test.log), [ASan/UBSan](../../build/m67/sanitize.log) and [dummy UI](../../build/m67/ui.log) passed. The tests used a [local compiler wrapper](../../build/m67/cc) to reuse engine objects by flags, a separate build-local sanitizer copy and fake devices. UI checked 5,454 label layers with zero collisions or overflows. PCM goldens remain `c29d9a0b`, `d8ff59a9` and startup `63078316`. [Factory levels](../../build/m67/factory.tsv) passed 220 built-ins, nine amp pairs and eight kit patterns, optional pack absent. [Brick](../../build/m67/brick.log) and [desktop](../../build/m67/desktop.log) release builds passed without warnings. [AArch64 app](../../build/m67/elf.log) needs SDL2, libm and libc, [probe](../../build/m67/arm.log) libm and libc. Both require at most GLIBC_2.29.

[First](../../build/m67/before.log) and [repeat](../../build/m67/after.log) desktop runs used the same unmodified `tests/budget.c` executable on CPU 6. Host load and frequency varied. The figures show repeatability only. The demo row in this benchmark is the fixture. Startup has its own golden.

| Desktop workload | First | Repeat |
|---|---:|---:|
| Owner four tools | 122.25× | 121.83× |
| Demo fixture | 116.39× | 130.19× |
| Eight heavy tracks + REC + monitor | 40.72× | 45.78× |
| Full FX + Motion + 32 granular + REC | 24.02× | 27.14× |
| First REC VIEW off / on means, µs | 127.715 / 127.797 | 114.196 / 112.651 |
| Largest of four REC VIEW maxima, ms | 0.470 | 0.140 |
| Late / recording drops in those runs | 0 / 0 | 0 / 0 |

No new screens to capture. No device access, live endpoint, physical controls or subjective audio review. Full before/after export comparisons, new screen PNGs, device numbers and UI load belong to the implementation gates.

## 8 · Questions for Domingo

1. Between [corrido](../../build/m67/corrido.wav) and [derecho](../../build/m67/derecho.wav), which feels closest to the playing you want people in Colombia to start with? Should pajarillo or gabán take the featured place of the seis?
2. Does [9 ms](../../build/m67/nine.wav) feel like one right-hand stroke? Comparing [gate only](../../build/m67/block.wav) with [hard damping](../../build/m67/damped.wav), how much string pitch and how much hand crack should survive? Which local upstroke or downstroke would you change first?
3. Should [arpa](../../build/m67/bright.wav) carry the whole lead or should [bandola](../../build/m67/solo.wav) take a full response? Does the [bordoneo](../../build/m67/low.wav) need more snap or more body alongside [bajo](../../build/m67/bajo.wav)?
4. In the [last second of playing](../../build/m67/brush.wav), does the sweep belong under both accents or would you break it into short lateral strokes? Which hand usually carries the dry accent in the style you have in mind?
