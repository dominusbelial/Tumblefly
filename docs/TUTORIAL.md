<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Slip Angle · build a techno track in 92 bars

Save any open work first. Choose **Menu → Load Song → TUTORIAL**. From DEMO
press Left twenty-five times, or go Right once from 16. Press **A** twice, then
**Start**. Count four kicks to a bar. The hats divide each beat into four,
so one bar fills the 16 steps of a phrase.

Follow the blue lines as you listen. Tap **L** from PLAY for **VIEW** to
read both lines together. **X** switches between the window and a
caption-free fullscreen view. On **ARRANGE**, stop and move Left or Right
on the timeline to preview a letter's tips. **Menu → System → Captions**
toggles them everywhere. Press **Y** for help with the current controls.

For a second listen, select a block on ARRANGE during play and press **A**
to jump to it next bar. To edit at your own pace, stop and select its
letter on the timeline. Choose a track on **PLAY** before opening **SOUND**
or **TOOL**. Tap **L/R** to change tabs. While the song plays, edits go
to the letter in the header.

## Eight parts to keep or replace

The grid uses hexadecimal numbers, so 0A comes after 09. A track keeps
its job even when a scene swaps the instrument or plays a generator.
The Tut names are a key to the original file's comments. The screen
shows the engine or preset. Ordinary saves can drop those comments.

| Track | Job | Chains and phrases | Sound slots and names |
|---|---|---|---|
| T1 | Kick | 00–0F | 00 Tut Kick |
| T2 | Hats and percussion | 10–1F | 08 Tut Shut, 09 Tut Open, 0A Tut Rim, 0B Tut Roll |
| T3 | Bass | 20–2F | 10 Tut Acid |
| T4 | Chords and stabs | 30–3F | 18 Tut Stab or Tut Wide |
| T5 | Lead and arpeggio | 40–4F | 20 Tut Answer |
| T6 | Moving texture | 50–5F | 28 Tut Orbit |
| T7 | Pad or drone | 60–6F | 30 Tut Bow or Tut Air |
| T8 | Sample and effects | 70–7F | 38 Tut Snap or Tut Mist, 39 Tut Rise |

## How a note becomes a section

A PHRASE holds steps. A CHAIN lists phrases in order. A SEQUENCE row
plays one chain per column at the same time. A scene starts at a row,
chooses sounds, tools, feel and mix, and stays for a number of bars.
Here is the bass in the first drop.

```text
PHRASE 20 (riff)    PHRASE 21 (octave jump)    PHRASE 22 (answer)
    |                   |                           |
    +-------------------+---------------------------+
                        v
CHAIN 22        20  21  20  21  20  21  20  22     eight bars
                        |
                        v
SEQUENCE 07     00  13  22  32  42  51  60   .     T1 through T8
                        |
                        v
ARRANGE G       Start row 07, Length 8, Exit Cut
```

On SEQUENCE select **07, T3**, then **Select + Right** to see CHAIN 22.
Move to its second link and **Select + Right** again to see PHRASE 21.
Use **A + Start** to loop it. Stop before starting the whole song again.
Hold **A** and use the D-pad to edit a cell. **Select + Up/Down** changes
note lane in PHRASE. **Select + A** opens step rules. Editing a shared
phrase changes every chain that uses it.

Each cell below is a chain number. A dot leaves that part empty.
A generator can supply notes instead of the chain. The two longer
sections advance to their second row without changing scenes.

| Row | Scene | Bars | Kick | Hats | Bass | Stabs | Lead | Texture | Pad | FX |
|---|---|---:|---|---|---|---|---|---|---|---|
| 00 | A | 8 | 00 | 10 | . | . | . | . | . | . |
| 01 | B | 4 | 01 | 11 | . | . | . | 50 | . | 70 |
| 02 | C | 8 | 00 | 10 | 20 | 30 | . | 51 | . | . |
| 03 | D | 4 | 01 | 11 | 21 | . | 40 | 50 | . | 70 |
| 04 | E | 8 | 00 | 10 | 20 | . | . | 51 | . | 71 |
| 05 | E continued | 4 | 01 | 12 | 21 | . | . | 50 | . | 72 |
| 06 | F | 8 | . | . | . | 31 | 41 | 51 | 60 | 71 |
| 07 | G | 8 | 00 | 13 | 22 | 32 | 42 | 51 | 60 | . |
| 08 | H | 8 | 00 | 13 | 22 | 30 | 41 | 51 | . | . |
| 09 | H continued | 8 | 00 | 14 | 20 | 33 | 41 | 51 | . | . |
| 0A | I | 4 | . | . | . | 34 | . | 50 | 61 | . |
| 0B | J | 4 | . | 15 | . | . | 40 | 50 | . | . |
| 0C | K | 8 | 00 | 16 | 23 | 32 | 41 | 51 | 60 | . |
| 0D | L | 8 | 00 | 10 | 24 | . | . | . | . | . |

## Listen and try one change at a time

### A · Count in · 0:00.000 · row 00

The kick marks each quarter. Listen between kicks for the louder open
hat over quiet closed sixteenths. In **PHRASE 10**, lane 3 adds a rim on
the first pass, a different one on later passes and occasional extra hits.
Try holding **Menu + A** over the last step. The closed hat gives way
to four snare hits. Check **Select + A** on step 0F in lanes 1 and 4.

### B · Slip · 0:15.000 · row 01

**Rings** places four open hats in 16 steps. The plucked T6 **Tumbler**
and the descending knocks of T8 **Bouncing Ball** move around that pulse.
Try T2 **TOOL → Hits**, hold **A** and press Right once. Count how the
extra hat shifts the spaces between hits.

### C · Acid · 0:22.500 · row 02

The bass starts after the kick. Short gates leave gaps and the last
note slides. **MODS** sends a slow triangle to T3 Cutoff. The resonant
Ladder filter brings out a different harmonic as it opens. T4 adds
organ stabs and T6 **Orrery** adds glassy accents. On **SONG → Pump**
press **A**, wait a bar and press **A** again to hear what the kick
carves out of T3. Try lowering T3 **SOUND → Tone → A → Resonance**.

### D · Offset · 0:37.500 · row 03

A short snare loops against **Life** ticks, a T5 **Logistic Map** line
and T6 **Pendulums**. T3 uses the Bass role. Try shortening **End** on
T8 **TOOL**. This Loop plays part of the supplied stereo snare in slot
01. To layer a live take of your own, open **Menu → Looper**.

### E · Wind up · 0:45.000 · rows 04 and 05

**ARRANGE → BPM Ramp** takes four bars to reach 130. **MODS** routes
the Spring Chain probe to T6 Pan. After eight bars, follow **SEQUENCE
05 → T2 → CHAIN 12**. Phrases 11–14 tighten the snare roll. T8 switches
from the snare to one long noise note under a recorded filter sweep.
The throw leaves an echo and **Exit → Fill** brakes the beat.

Try **PHRASE 14**, lane 4, step 08, **Select + A → Ratchet**. Reduce the
four attacks and compare. Loop that phrase with **A + Start** to hear
its own lane 1 BPM commands switch from 128 to 130. Scene tempo takes
priority during arranged playback.

### F · Open air · 1:07.211 · row 06

The kick stops. Over two bars the tempo returns to 128. **SONG → Chords
→ A** shows Am, F, Dm and Em, two bars each. T4 follows with triads and
T7 sings each root. **Butterfly** plays a pipe, **Rain** adds droplets
and T8 Granular scatters that same snare into a cloud. Try **FX → Space
→ Reverb**, switch Hall to Room, then restore Hall. That choice affects
the whole song. To build an instrument from your own keyboard instead,
look under **SAMPLE → Record → Auto-Sample**.

### G · Return · 1:22.182 · row 07

The kick returns with new hats, the octave jumps in CHAIN 22 and stabs
that land later. T7 holds a drone that dips with the bass on each kick.
T6 **Swarm** flickers around a rising and falling T5 pulse. On T5 open
**TOOL → Arpeggiator → A** and turn **Latch** off. The short chord in
PHRASE 40 now releases before the next eighth. Turn it back on and try
the right stick on PLAY. Without sticks, hold **Menu + R**, release
Menu and use the D-pad while holding R.

### H · Answer · 1:37.182 · rows 08 and 09

T5 **Markov Learner** has 32 notes in memory. Listen for the repeated
opening and changing answer. Try reducing **TOOL → Temperature**. With
MIDI input connected, select T5 on PLAY to answer it. Magnet Pendulum
moves the bells on T6. Row 09 brings back the lower bass and a rim roll.
Listen for the sweep and throw, a gap in the stabs, one beat of kick
and bass alone, crush, a repeated slice and a tape stop. Hold **X + A**
on **FX** to try the stop yourself.

### I · Still · 2:07.182 · row 0A

With the beat gone, a high organ triad hangs over a sine drone and
**Fireflies**. Check **ARRANGE → Lift** for the octave shift. Try
**SONG → Scale → A**, then **X** for Tuning. Compare Just Minor with
equal temperament on this four-bar chord.

### J · Sparks · 2:14.682 · row 0B

The previous chord fades under T2 **1D Automaton**, T5 **Double
Pendulum** and T6 **Sandpile**. The kick stays out for another four bars.
Try changing **I → Exit** from Fade to Cut on ARRANGE. Cue I to hear
the difference at J. Restore Fade for the overlap.

### K · Lock · 2:22.182 · row 0C

T3 **CHAIN 23** starts with the octave variation. T4 widens into
Supersaw. T5 runs down the chord in sixteenths over a slower T6
**Predator-Prey** cycle. Try T2 **Menu → Keys** and play the four drum
pads. To sync other gear to the beat, open **SONG → MIDI OUT → A** and
find **Clock Out**. External clock output starts off.

### L · Mix out · 2:37.182 · row 0D

T1 and T2 finish with eight straight bars. **ARRANGE → Sounds** uses
Previous and T3 is muted. Try unmuting it on PLAY to hear the sparse
ending in CHAIN 24. **Menu + Start** starts or stops a jam recording.
Music ends at 2:52.182 and the whole WAV keeps four seconds for tails.

## Make your own track from this template

1. **Keep a copy.** Use **Menu → Save Song**, choose an unused slot
   01–16 and press **A** twice. Its name is the slot, for example
   `songs/03.tfly`. Saving replaces that slot. The load-only TUTORIAL
   stays intact. For a named archive, download the copy using
   [Wi-Fi Transfer](../README.md#wi-fi-file-transfer) and rename it on
   your computer. Keep a numbered copy for the player.
2. **Change T3 and T5 first.** Move one note in PHRASE 20 to change
   the common riff. Keep the gaps on the kick. For a smaller experiment
   edit 22, the ending shared by both drops. Change T5's arp direction in
   G or K, or its learned answer in H. Sound and tool edits belong to the
   selected scene. Leave the hats and kick alone until the new riff works.
3. **Try a different entrance.** From a block on ARRANGE press Up twice
   to find **Start row**. Change G from 07 to 02 to put its instruments
   over C's grid. Return it to 07. Set **End → Loop** to repeat the order
   while working. Set Stop again for a single pass.
4. **Play the plain tracker version.** On a spare copy, stop, select A
   on ARRANGE and press **A** to recall the eight Tracker parts. From
   the timeline press **Up** once for **Clear Arrangement**, then **A**
   twice. On **SEQUENCE** choose row 00 and press **Start**. The 14 rows
   now run in order and wrap. You hear the written patterns, including
   the sparse outro bass, with A's sounds and the shared FX. The BPM
   steps in 14 now work. While an arrangement exists Start follows it
   even on SEQUENCE. Undo the clear or reload the saved version to return.
5. **Update the tips.** Edit the [caption lines](MANUAL.md#scenes-and-captions) in
   a downloaded copy, upload the numbered file and load it again. Save
   changes on the handheld before replacing the file.

For **house at 124**, set **SONG → Tempo** to 124 in each letter, soften
T3 Resonance, lengthen the organ stabs and give the offbeat hats more
swing under **SONG → Rhythm**. For **minimal**, keep the pulse, mute
T4 and T7 in one drop, lower the T5 density in H and let T6 answer in
the gaps. For **hard techno at 140 or above**, raise each letter's tempo,
shorten the bass gates and the kick tail and tighten the hats. Check
levels again before adding drive. If working on the plain grid, change
the two BPM values in PHRASE 14 too.

## Tutorial 2.0

**Low Water** is 96 bars of dub techno in G Dorian. Load **Menu → Load
Song → TUTORIAL 2**. From DEMO go Left twenty-four times, or go Right twice
from 16. Press **A** twice and **Start**. Leave the playback volume alone
through F and G. How much bigger does the kick feel after sixteen seconds
without it?

To keep changes, use **Menu → Save Song**, choose an unused slot 01–16
and press **A** twice. Saving replaces that slot. All three tutorials stay in
the load list. On your copy, stop and select a letter on **ARRANGE**
to work on its mix. During playback you edit the current letter. Changes
to shared phrases, MODS and the master can affect several letters.

### Find the sounds

Choose the track on PLAY, then open SOUND or TOOL. These names are the
key in the original file comments. The numbers are hexadecimal. T6 uses
a different tool in each of B through G and again in I and J.

| Track | Job | Chain and phrase range | Sound slots |
|---|---|---|---|
| T1 | Quarter-note kick | 00–0F | 00 Keel |
| T2 | Four drum lanes | 10–1F | 08 Tick closed hat, 09 Air open hat, 0A Edge rim, 0B Brush snare |
| T3 | Rolling analog bass | 20–2F | 10 Roll |
| T4 | Four-note chords | 30–3F | 18 Jetty organ in C/F/G, Glass wavetable in H/I/K |
| T5 | Reply | 40–4F | 20 Line pluck or Reed pipe in H |
| T6 | Moving texture | 50–5F | 28 Skin drum B, Wood mallet C/J, Pin sine D/I, Thread pluck E, Rain triangle F, Bell FM G |
| T7 | Sustained line | 60–6F | 30 Bow strings or Choir voice in F |
| T8 | Backbeat and rises | 70–7F | 38 Snap from sample 01, 39 Spray filtered noise |

### Listen and try

Each letter runs eight bars. On **FX**, use **Select + Left/Right** to
jump groups, **Left/Right** for tracks and **A + D-pad** to edit. To
repeat a section, select its block on ARRANGE during playback and tap
**A** to cue it for the next bar.

| Letter and time | Rows | Listening exercise |
|---|---|---|
| A · Jetty · 0:00.000 | 00 | Count four kicks. Select T2 on PLAY. Lower **SOUND → Volume** and hear the short taps and open hats fall together. Restore 82. |
| B · Undertow · 0:16.000 | 01 | Listen for the bass under the bouncing drum. Select T3. Scroll past **All Settings** on SOUND. **Gain %** sets the sound level up to 100. **Trim** adds dB after Gain. Compare +5 with 0, keeping track Volume at 81. |
| C · Sounding · 0:32.000 | 02 | Follow the first organ chord left, then right. On **FX → Mix** turn T4 **To Delay** from 42 to 0. The Rings wood taps still echo. Lower **Delay Out** from 39 to 0 and those repeats go too. Restore both. |
| D · Wake · 0:48.000 | 03 | Mute T1 on PLAY. T3 still dips on every written kick because **FX → Pump → Mode** is Note. Restore T1 and mute T8. The dips in T7 stop because **FX → Dynamics → Duck Trigger** follows the sound of T8. Restore T8. |
| E · Draw · 1:04.000 | 04 → 05 | Watch **ARRANGE → BPM Ramp** take four bars to reach 122. At 1:11.934 the noise starts. Follow T2 into chain 13 below. Listen for the last beat slowing to a stop. |
| F · Float · 1:19.803 | 06 | Tap **L** from PLAY for VIEW. Find **EQ** and watch the left bars settle. Press **Right** twice through WATERFALL to **SCOPE**. Look for the long, smooth traces of organ and choir as the tempo returns to 120. |
| G · Flood · 1:35.770 | 07 → 08 | Compare the regular attacks in SCOPE. The trace rescales, so use shape and spacing. Go Left twice to EQ and compare 31, 63 and 125 Hz with F. At 1:43.770 the hat accents and bass answer change. |
| H · Crosswind · 1:51.770 | 09 | Watch **SONG → Chords → A** for NOW. Open **SONG → Rhythm → A**, use L/R to select T2 and compare its Swing at 24% and Off. At 120 BPM the odd sixteenths sit about 30 ms late, against 10 ms on T3 and a straight kick. |
| I · High water · 2:07.770 | 0A | Check **ARRANGE → Lift** at +12. Listen between the held chords. Take **FX → Mix → Reverb Out** down from 32 and back to hear the short Room decay. **FX → Space → Reverb** selects one room for the whole song. |
| J · Ripple · 2:23.770 | 0B → 0C | Listen for I fading under the new hats. The outgoing I owns **Exit → Fade**. Return to PLAY for the live Fill below. |
| K · Spring tide · 2:39.770 | 0D → 0E | Watch **FX → Comp → Reduction** as kick and bass return. Makeup stays at +0 dB. Listen for T5 changing at 2:47.770, then holding a note in bar 7. Find it in chain 41, phrase 42. |
| L · Mooring · 2:55.770 | 0F | T3 has notes but starts muted. Select it on PLAY and tap **A** to bring it back. Tap again to restore the dry drums. End Stop lands at 3:11.770. The export includes four more seconds of release. |

**Play J twice.** First let it run. Count two quiet rim taps near the end
of each of the last two bars. Next time, at the bar 5 prompt (2:31.770),
close menus, hold **Menu**, then hold **A** as well until the kick returns.
The first snare comes at 2:37.145. Release either button after bar 7 to
let the rims answer in bar 8. On T2 in PHRASE 1A, look at steps 0B and
0E. **Select + Up/Down** changes lanes. **Select + A** shows **Not Fill**
on lane 3 and **Fill** on lane 4. The snare doubles, then triples. The
automatic brake in E is a separate ARRANGE exit.

**Two more progressions.** Each chord lasts two bars. Progression 3
in C, F and G goes Gm7 → C7 → Dm7 → C7. Listen for E natural in C7,
the sixth of G Dorian. Progression 4 in H, I and K goes B♭maj7 → Am7 →
Fmaj7 → Gm7. Compare H's bass with I's lifted chords. T4 writes all
four pitches in separate lanes. Follow Chord keeps the replies in key
as the chord changes. The bass and pad have their own written lines.
On MODS, watch the slow triangle moving T3 Cutoff and the sine moving
T4 Pan. In G the magnet's speed changes how much Bell reaches Room.

### Follow the roll through the grid

```text
PHRASE 13   14   15   16     the snare gathers speed
         \   |    |   /
             CHAIN 13
                ↓
SEQUENCE 05    T2            after four bars on row 04
                ↓
ARRANGE E      Start row 04, Length 8, Exit Fill
```

Select row 05 and T2 in SEQUENCE. Tap **R** for CHAIN and choose its
last link. Tap **R** for PHRASE 16. Find the last two bursts on lane 4.
Try reducing Hits on one with **Select + A**.

**Play just the grid on a spare copy.** Start follows any existing
arrangement, even from SEQUENCE. Stop, select A on the ARRANGE timeline
and press **A** to recall its sounds. Go **Up** once to **Clear
Arrangement** and press **A** twice. Start at SEQUENCE 00. The 16 rows
now loop in 3:12 at 120 BPM with shared effects. Listen for written
replies replacing the tools, the rise in row 0C and the audible bass
in 0F. There are no scene mutes, ramps, Lift or tips. Undo with
**Menu + Left** or reload the saved copy before saving again.

### Two ways to finish a mix

| Whole stereo export | Slip Angle | Low Water |
|---|---|---|
| Integrated loudness | −9.01 LUFS | −11.86 LUFS |
| Loudness range (FFmpeg) | 4.7 LU | 9.0 LU |
| Sample peak / estimated true peak | −1.90 dBFS / −1.43 dBTP | −1.28 dBFS / −1.28 dBTP |
| Low / Mid / High | +7 / +8 / +5 dB | 0 / +1 / 0 dB |
| Glue / Warmth | 14 / 100 | 0 / 16 |
| Compressor threshold, ratio | −9 dBFS, 2:1 | −7 dBFS, 2:1 |
| Attack / release | 2 / 130 ms | 12 / 150 ms |
| Peak reduction / manual Makeup | 2.64 / +2 dB | 1.44 / 0 dB |
| Limiter | On, idle during music | On, idle through release |
| Space / delay / feedback | Hall / dotted eighth / 34% | Room / quarter / 45% |

**Slip Angle** keeps pressure on the beat. Broad EQ boosts bring details
forward, Warmth rounds peaks and the fast compressor helps keep a dense
mix together. **Low Water** leaves space between the hits. Its slower
compressor lets more of the attack through. The kick and bass disappear
for whole sections, so the next drop feels bigger at the same master
settings. The louder song can still have the lower single peak.

Use EQ for tone, the compressor to control peaks and the limiter as a
safety ceiling. Leaving Makeup at zero keeps room for the drum attacks.
To hear the difference in density at similar average loudness, turn down
Slip Angle by about 2.8 dB on playback. Keep both originals as references.

## Tutorial 3

**Rime Meridian** is a 140-bar black metal instrumental in E minor. Listen
for a guitar leaping from E up to B and falling to F. The first time you
hear it, wait a bar for the answer. In the last sixteen seconds the choir
sings the answer and holds E.

Save your work, then choose **Menu → Load Song → TUTORIAL 3**. From DEMO,
press **Left** twenty-three times, or from 16 press **Right** three times.
Press **A** twice, then **Start**. The song stops after L. No sound pack
is needed. To keep an experiment, use **Menu → Save Song**, choose an
unused slot 01–16 and press **A** twice. This replaces that slot. Load
the numbered copy for the exercises.

On PLAY the blue lines alternate between a sound and where to find it.
Tap **L** to read both together on VIEW. **X** hides the tips in fullscreen.
Stop and select a letter on the **ARRANGE** timeline to preview its tips
and edit its sounds. During playback tap **A** on a block to cue it at
the next bar. Use **Menu → System → Captions** to switch the tips off.

### Find the parts

T1 alternates two Twin kicks. T2 plays Alloy 14 and the descending toms,
then takes the kettle drum in H. T3 keeps time and plays the crashes.
The kit pads follow KIT DEMO. A step can borrow another track's sound,
so the splash and crashes can play on T3 while T8 sings. T4 is Palm bass.
T5 and T6 are separate guitar takes, left and right. T7 plays strings or
organ and flute. T8 carries choir, the bowed line in H and brass in K.

Each number below is a **chain**, in hexadecimal. A dot leaves that track
empty. Read across to see what plays together.

```text
Row  Scene          T1 T2 T3 T4 T5 T6 T7 T8    Bars  Meter   BPM
00   A Frost line    .  . 20  . 40 50  .  .      8   7/8    112
01   B Fault        00 10 21 30 41 51  .  .      8   5/4    150
02   C Flint        01 11 22 31 42 52 60 70      8   4/4    150→180
03   D Teeth        02 12 23 32 43 53 61  .     16   4/4    220
04   E Arch         03 13 24 33 43 53 61 71     16   4/4    220
05   F Tilt         00 10 21 30 41 51  .  .      8   5/4    132
06   G Vault         .  .  .  .  .  . 62 72     12   6/8     90
07   H Procession    . 14  .  .  .  . 63 73      8   6/8     90→144
08   I Black ice     .  . 20 34 40 50  .  .      8   7/8    168
09   J Ascent       04 15 25 35 44 54 64 74     16   4/4    168→208
0A   J final climb  05 16 26 31 42 52 60 75      8   4/4    208
0B   K Crown        03 13 27 32 43 53 66 76     16   4/4    228
0C   L Remnant       .  .  .  .  .  . 65 77      8   6/8     90
```

A link holds 16 sixteenths. In A, each bar uses 14. The second E starts
at step **0E** of PHRASE **40**, before the next link. Eight bars fit in
seven links. In B, four 20-step bars take five links. This is why the
plain grid has 135 links and the arrangement plays 140 bars. Clearing
ARRANGE on a spare copy leaves the grid at 120 BPM in 4/4 with the amps
bypassed. Reload the arranged copy to hear the meter and tone changes.

### Follow three melodies

**A and I · 0:00 and 2:10.530.** Count **one two, one two, one two three**
under *Frost Signal*. Open **SONG → Rhythm → A** and compare **Meter** and
**Groups**. The top notes are E4 B4 F4, then E4 B4 F4 E4. In I the same
phrases play through Tight Rhythm. T4 holds E under Fmaj7. Listen for the
extra tension on the second chord.

**B and F · 0:15 and 1:17.078.** Sing *Undertow* down from B4 through A,
G and F to E. On **SONG → Chords → A**, watch **NOW** move through Em7,
Fmaj7, B diminished and B7. Press **A** on the third chord to see its
degree and quality. Hear the B–F interval open to B–F♯. T4 uses **TOOL →
Follow → Chord**. In Rhythm use **L/R** to find T3's 14% Swing. The ride
leans off the beat. **Groups** moves the second accent from beat four
in B to beat three in F. The two letters share all six chains.

**C into D · 0:31 to 0:42.169.** On T5 find **SOUND → All Settings →
Palm Mute**. Short low A punches leave room for the rising strings.
Listen for the choir joining halfway through C, the roll, then a crash
and the higher guitar. The first bar of *Crown of Ice* goes **E4 G4 A4
B4 A4**. The next bar reaches C5. In D the kick takes even steps and
the snare takes odd ones. On SEQUENCE choose row **03**, T1 and T2.
Follow the first links to PHRASE **07** and **17**.

**E · 0:59.623.** Keep singing Crown. T8 now holds the melody while T1
fills the gaps with a second foot. T4 changes the middle chords from
C and G to Am7 and Em7. On T3 open CHAIN **24**, first link **2B**.
On lane 1 at step **00** press **Select + X** to inspect **Model**.
Compare the bell with the quieter bow hits on lanes 2 and 3.
**Select + Up/Down** changes the lane on PHRASE.

**G and H · 1:35.260 and 1:59.260.** Count two groups of three.
Follow row **06**, T8, CHAIN **72**. The first four notes of Crown
now take two bars. Try muting T8 with **A** on PLAY to hear the organ
and high flute behind it. Restore T8. On **FX → Space** check **Reverb**
for the Hall tail. H gives the tune to bowed strings as the kettle
drum speeds up. **ARRANGE → H → BPM Ramp** takes four bars.

**J · 2:20.530.** Listen through bar 4. On row **09**, T2, CHAIN **15**,
open its fourth link, PHRASE **16**. Step **0E** has **FX RTR** and
**Value 03**. The snare strikes again three ticks into a six-tick step.
At bar 9 the choir enters an octave above the strings. Follow the
twelfth link to PHRASE **18**. At **0E** press **Select + A**. Compare
**Ratchet X2** and **Velocity Ramp Up** with RTR. Both split a step in
two here. Up makes the first hit softer.

At **2:39.503** J moves to row **0A**. The mix darkens, then opens.
Find **FX PASS** on FX. Hold **X** on a compact screen to see the
performance controls. The count includes the initial neutral move.
The filter moves from −38 back to zero. **Select + Down** replaces the
pass, so leave it alone while listening. Count the last beat without
drums or low guitar. The high D♯ still hangs there.

**K and L · 2:48.734 and 3:05.576.** E lands with the whole band. Follow
row **0B**, T5, CHAIN **43**. On T8, CHAIN **76** adds the high octave
and brass answers on beat two. In bars 5 and 9, try following T7's
E B F E against the climbing guitar. In L the choir fits that leap into
six pulses. Follow row **0C**, T8, CHAIN **77** to PHRASE **79**. The
last E starts on step **04**. Let the Hall ring out.

### Compare the two guitars

On the copy, select D and choose T5. Open **FX** and press **Select +
Left** from Mix to reach **AMP**. Listen to **Voicing** at a low and a
high value with T6 muted. Restore T6 and compare the two sides. Try
**Drive** in I and use **Output** to match loudness. Setting Drive to
zero clears the amp settings. Use **Menu + Left** to undo an edit.
Both guitar sends stay at zero. The sense of distance comes mostly
from the keyboards and choir.

### Change one bar of Crown

1. Stop on D. On SEQUENCE select **03**, T5. Press **Select + Right**
   for CHAIN **43**. Select its first link and **Select + Right** again
   for PHRASE **47**. Count the repeated picks in groups of 4, 2, 2, 4, 4.
2. Press **Select + Y**, choose **Only Here** and press **A**. Press
   **A** again to preview Notes and Groove. **Select** compares the loop.
   Try **X** for another seed if the pitches stay the same. Medium with
   seed 11 changes six picks.
3. **B** discards. To accept, choose **Keep** and press **A**. On a
   fresh copy, row 03 now uses CHAIN **45**. Only its first link points
   to **4F**. The next three statements, T6, the choir and E and K's
   CHAIN **43** keep their original notes. **Menu + Left** undoes the edit.

### Compare the masters

At one playback setting compare E's low bars in **VIEW → EQ** with F,
G's smoother **SCOPE** trace with K's attacks in **WATERFALL**. Scope
rescales. Use the export measurements for level.

| Whole export | Integrated | True peak | Range (FFmpeg) |
|---|---:|---:|---:|
| Slip Angle | −9.01 LUFS | −1.43 dBTP | 4.7 LU |
| Low Water | −11.86 LUFS | −1.28 dBTP | 9.0 LU |
| Rime Meridian | −10.34 LUFS | −1.76 dBTP | 9.1 LU |

Rime Meridian keeps the master fixed. The compressor takes off at most
2.4 dB, with zero Makeup. The limiter stays idle. The change from choir
and organ in G to a full blast in K spans 9.5 LU.

## Start a joropo

Save your work, choose **Menu → Load Song → SEIS DERECHO**, press **A**
twice and press **Start**. Count “one two three, four five six”.
Solo T3 and listen for the left maraca on **one** and **four**.
Add T2. Hear how the cuatro stops on the same strokes?

Bring in T4. Tap three beats on **one, three, five**. The bass waits
through the first tap and plays the next two. Keep tapping while you
listen to the two groups of three above it.

On T1, try D5, F♯5, A5 and a rest. Use different lanes so the strings
can ring together. A bar takes 12 steps. The four bars start at link
and hex step **1/00, 1/0C, 2/08, 3/04**. Save to a numbered slot.

Try **GABAN** next. Hear the stops move to **three** and **six**?
Use F natural for D minor and try C♯ over A7. For a longer tune load
**ZUMBA START** and follow the [16-bar cycle](MANUAL.md#zumba-que-zumba).
