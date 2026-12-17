<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M56b listening guide

Start quietly. **The old bassoon is loud.** The [listening pack](../../build/m56b/listen.tar.gz) has 48 stereo WAVs and the corresponding editable songs. Run `make wind-listen` to rebuild. Copy the .tfly files you want to your songs folder and use Load Song. Keep the same monitor level for the first comparison. For a second pass, use the maximum momentary LUFS in `probes.tsv` to match levels. The small-speaker column applies a 150 Hz high-pass.

## First pass

1. [Trio](../../build/m56b/trio.wav) gives recorder, oboe and clarino two seconds each, then all three together. Follow the left-hand air sound, the reed to the right and the central brass.
2. [Bright Calls](../../build/m56b/bright-calls.wav) · [Editable scene A](../../build/m56b/bright-calls.tfly). The lead-in lasts about two seconds before the pickup. Listen for the high trumpet trill over the running upper parts, then the short slurs into the cadence. Try the speaker in mono. Can you still follow the trumpet and the bass?
3. [Soft reply](../../build/m56b/reply.wav) pairs a trumpet call with natural horn. [Gliss](../../build/m56b/gliss.wav) uses explicit Slide on linked trombone, then PITCH on continuation steps. Listen for a continuous change in both directions.
4. [Break](../../build/m56b/break.wav) crosses the clarinet break up and down on a single breath. [Staccato](../../build/m56b/staccato.wav) tests separated bassoon attacks. Start [Contra](../../build/m56b/contra-line.wav) on headphones to hear B♭0. Compare how much survives on the speaker.

**Bright Calls** is the pickup and first eight bars of Bach's Brandenburg Concerto No. 2, BWV 1047 I, through the tutti cadence. The solo lead-in is omitted. One scene, F major, quarter = 104, Vallotti C, A4 = 415 Hz. T1 plays the F tromba at sounding pitch. T2 and T3 are alto recorder and oboe. T4 is solo violin, T5 both ripieno violin desks, T6 viola, T7 cello and violone, T8 the written bass in unison on 8′ harpsichord. Solo T2 and T3 in turn to compare the same part. See CREDITS for the edition and editorial choices. The plucked repeat is reserved for M56c.

## Compare each sound

Each **line** lasts 11 seconds. At 0 s hear 16 notes from the low to the high key below. At 4 s the short phrase is tongued. At 6 s the same notes are slurred. At 8 s listen for the held swell. A slow Bright modulation repeats every two seconds. The pitch numbers are sounding MIDI keys before the 415 Hz tuning adjustment.

For each stem below, open `name-A.wav` for the old recipe and `name-B.wav` for the new preset. These are five-second exercises with repeated notes, a turn or triad call and two holds. Both sides have identical pitches, levels and gates. A and B here are comparisons, separate from the scene letters in the score.

| Line | Keys | A → B | Listen for |
|---|---|---|---|
| [flautino](../../build/m56b/flautino-line.wav) | 77–103 | Piccolo → Sopranino Recorder | Short edge at high pitch |
| [alto](../../build/m56b/alto-line.wav) | 65–91 | Jet flute → Alto Recorder | Clean core, small tongue pulse |
| [traverso](../../build/m56b/traverso-line.wav) | 62–88 | Bamboo → Traverso | Air at the start and between notes |
| [flute](../../build/m56b/flute-line.wav) | 59–96 | Jet flute → Flute | Compare the hold with alto |
| [piccolo](../../build/m56b/piccolo-line.wav) | 74–108 | Piccolo → Concert Piccolo | Is the perceived octave clear? |
| [oboe](../../build/m56b/oboe-line.wav) | 58–91 | Sea reed → Oboe | Focused nasal resonance |
| [bassoon](../../build/m56b/bassoon-line.wav) | 34–75 | Reed bass → Bassoon | Low mids and attack separation |
| [clarinet](../../build/m56b/clarinet-line.wav) | 48–94 | Arc lead → Clarinet | Hollow lower notes, steady pitch during swell |
| [contra](../../build/m56b/contra-line.wav) | 22–58 | Reed bass → Contrabassoon | Low fundamental and audible overtones |
| [clarino](../../build/m56b/clarino-line.wav) | 53–86 | Fanfare → Natural Trumpet | How quickly the call settles |
| [horn](../../build/m56b/horn-line.wav) | 34–77 | Velvet horn → Natural Horn | Slow bloom |
| [valve-t](../../build/m56b/valve-t-line.wav) | 54–86 | Fanfare → Trumpet | Bright upper band |
| [valve-h](../../build/m56b/valve-h-line.wav) | 34–77 | Velvet horn → Horn | Compare with natural horn |
| [bone](../../build/m56b/bone-line.wav) | 40–72 | Tuba → Trombone | Direct slurs with Slide at zero |
