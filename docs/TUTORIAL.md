<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Slip Angle · build a techno track in 92 bars

Save any open work first. Choose **Menu → Load Song → TUTORIAL**. From DEMO
press Left seven times, or go Right once from 16. Press **A** twice, then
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
5. **Update the tips.** Edit the [caption lines](../README.md#songs) in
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
