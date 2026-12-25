<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF77 · LIGHTNING, TIDES and SLIME PATHS

24 December 2026 · worktree on `dbf9a7f`, group 3 of 3

Three new note tools are in: a bolt that runs into the bar, water moved by two moons, and foragers whose paths settle into a melody. They work like the older tools: any instrument, scale and chords, arpeggiator, MIDI Out, recording, modulation, Randomise, scenes and undo. The new song **NATURE** (Storm Tide, 40 bars) plays all three.

All 32 older songs and fixtures still render bit for bit the same. Nobody has listened to any of this yet: the build machine has no sound, so I balanced the song by its measurements only.

![PLAY and the three tools at 1024×768](TF77-tools.png)

![The same at 640×480, with a later page of Tides and the picker](TF77-small.png)

## The three tools

### Lightning

**How it works.** Charge builds up in a cloud. When it is full, a bolt runs down a jagged path, and every step is a note. Branches follow one line later and are quieter. The ground answers with the return stroke. The bolt leaves just early enough for this answer to land on the beat, the bar or every second bar.

**How it sounds.** Silence, then one fast run from high to low that gets louder, with softer echoes around it, and a chord on the bar that flickers out.

**Try first.**
1. **Charges In** at 4 beats with **Strikes On → Bar**: a fill into every bar.
2. **Branches** at 0 and **One Step** at 1/16: a bare, slower run that is easy to follow.

**Stick.** A flick any way calls the bolt at once. If the cloud is not full yet, the bolt is softer.

### Tides

**How it works.** Two moons pull the water, each with its own round in bars. Every mark on a pole that the water passes is a note. When both moons pull together, a spring tide reaches the outer marks. When they pull against each other, those marks stay silent. The water is a formula and not a simulation, so a start in the middle of a song is exact.

**How it sounds.** Slow and long: a line that climbs and sinks, wide for some bars and narrow for others. Fast water gives closer, louder notes.

**Try first.**
1. **Moon 1 Round** 4 and **Moon 2 Round** 5: a spring tide every 20 bars. TOOL shows that number.
2. **Plays → Rising**, with the signal **WATER** on the filter of a pad.

**Stick.** Sideways carries moon 2 along, up and down moon 1. Both stay where you let go.

### Slime Paths

**How it works.** Foragers walk on a grid of 16 by 10 cells between spots of food and leave a trail. They prefer the paths that are used most, so a few win and the rest fade. A spot is a note, the distance between two spots is the time between two notes, and the busiest path is the loudest.

**How it sounds.** It wanders, then settles into a short figure that goes round. When food moves, the figure breaks up and a new one forms.

**Try first.**
1. **Foragers** at 1 and **Food Moves → Never**: one clear line that finds its round.
2. **Play By → Drum Lanes** on a track with a kit.

**Stick.** A push takes a spot of the busiest path and carries it to where the stick points. Let go and it stays.

## Choices

| Choice | Why |
| --- | --- |
| Lightning stands in **Physics**, Tides and Slime Paths in **Texture** | Lightning is one event with a cause, like Pinball or Billiards. The other two change slowly and fill a background, like Rain and Swarm. |
| On the fourth picker page, after the TF76 tools | No older tile moved. The page now has six of eight. |
| The return stroke is on the beat, the run before it | A run that starts on the beat sounds late. One that ends there sounds like a fill. |
| **Wind** on Tides | Two exact moons ignore the song seed. Wind adds two small seeded waves. At 0 % only the moons are left. |
| A forager never turns straight back | Otherwise the melody settles on a trill of two notes. |
| At most 32 lines a second sound for each tool, with 3 notes a line on Lightning and 4 on the others | Even at 300 BPM and four times the speed no tool floods the voices. |
| One record for all three, `#tf-nature` | Only written for tracks that use it. Older builds skip it and show Tracker. I loaded and rendered NATURE with the build before this one. |
| New signals: charge and flash, height and speed of the water, how settled the paths are and the last place | Two for each tool, all from 0 to 1. |

As with TF75 and TF76, Simple SOUND shows no tool settings, so the three parameters to start with are in the manual's TOOL table: Charges In, Steps, Branches · Moon 1 Round, Moon 2 Round, Marks · Food Spots, Foragers, Follow Trail.

## The example song

40 bars at 92 BPM in D Dorian, five scenes with captions. T1 a tide on a harp, T2 kit, T3 slime paths on marimba, T4 lightning on glass, T5 a slower tide in the bass that also opens the filter of the pad on T6. `make nature-song` rebuilds it.

| | Loudness | True peak |
| --- | ---: | ---: |
| Whole song | −14.5 LUFS | −3.1 dBTP |
| A, two moons | −14.7 LUFS | −5.1 dBTP |
| B, the foragers join | −14.2 LUFS | −3.2 dBTP |
| C, lightning with bass and kit | −15.0 LUFS | −4.0 dBTP |
| D, all together | −14.1 LUFS | −3.1 dBTP |
| E, the storm has passed | −15.0 LUFS | −5.9 dBTP |

## What to listen for

1. **Scene A.** Do two tides at once sound like water, or just like slow scales?
2. **Scene B.** Can you hear the marimba settle, and break up when its food moves every four bars?
3. **Scene C.** Does the bolt feel like a fill that lands on the bar? Is the run too fast on glass?
4. **Scene D.** Is it too full? If so, mute T3 first.
5. **With the sticks.** Does the called bolt answer fast enough? It starts on the next line, 1/32 later at most, but its chord comes only after the run.

## Tests

| Check | Result |
| --- | --- |
| `make test` | Passes, all targets |
| `make sanitize` | Passes, no memory or arithmetic errors. The damaged-song test now includes NATURE: 488 damaged songs played and saved again, 772 refused. |
| `make ui-test` | **Stops at `tests/screens.py`**, at `view-eq`, exactly where the untouched base stops: 23 of 427 stored picture hashes differ on this machine, the same 23 on the base and the new tree. With the hash comparison left out, the rest of that script passes. The UI program itself passes: 7,867 text layers, none overlaps or runs over. I ran the later steps by hand and they pass: audio, MIDI device, draw calls. |
| Pictures, base against new | 1,366 compared, 31 differ. 24 of them also differ between two runs of the base. The other 7 are 5 pictures of the fourth picker page, and the stick page in both layouts, which shows the last tool. |
| Older songs | 32 of 32 identical: 186 WAV files, whole songs at 24 bit with stems. Saved again, all 32 files match byte for byte. |
| Compiler warnings | None new. The ones in `src/platform/midi_writer.c` are on the base too. clang finds no table row with a missing field. |

The suites ran as independent parts, at most four at a time, each in its own copy of the tree.

New tests:

- `tests/nature.c`: two renders and different block sizes alike, other seeds different. Lightning: 4,000 bolts, the return stroke on its beat in 27 timings, uneven weather, loudness of branches and flicker, caps at 300 BPM and four times the speed, the called bolt with a full and a half full cloud. Tides: ten runs of a minute, note by note against the formula written a second way, spring and neap marks, late entry, wind, both moons on the stick. Slime Paths: distance against time for every note, food on the bar, accent, drum lanes, carried food. Ten of ten melodies end in a round with trails, none of ten without. Eleven minutes of each tool at its limits with live edits: no bad number, and at most 80, 96 and 78 notes in the busiest second. Song format and the measurements above.
- `tests/ui.c`: loads NATURE, edits and undoes all 40 settings, **X**, help, picker and fifty rolls of Randomise, in both layouts, and no text on the three tool pages is cut short. I looked at those pictures. Three texts were cut short at first, a cloud touched its text and the water had seams in the small layout. All are fixed.
- `tests/sources.c`, `sticks.c` and the other tests that go through all tools now include these three, and `budget.c` and `draw_calls.c` have a new line for them.

The long run found one real fault: the cap of Slime Paths counted each spot alone, so eight spots could reach 143 notes a second. It now counts the whole tool.

Older tests I changed: picker positions, places in the song list, which has one more entry, and the end of the setting ranges in the tests for MACHINES and GAMES.

## Speed

Processor time for eight older songs of 6 seconds each, base and new at the same moment on swapped cores, best of three for each song:

| Round | Base | New |
| --- | ---: | ---: |
| 1 | 0.405 s | 0.405 s |
| 2 | 0.398 s | 0.398 s |
| 3 | 0.401 s | 0.400 s |
| 4 | 0.401 s | 0.403 s |

Older songs are as fast as before.

Eight tracks of one tool with default settings and the default sound at 120 BPM, in times real time. Higher is faster:

| New | | Older | |
| --- | ---: | --- | ---: |
| Slime Paths | 289 | Pinball | 456 |
| Lightning | 241 | Growing Plant | 425 |
| Tides | 125 | Marble Run | 399 |
| | | Billiards | 357 |
| | | Gears | 277 |
| | | Drum Skin | 211 |

Tides looks dear because its notes are long and many voices sound at once. With notes of 1/16 it runs at 369. With the busiest settings I tried, the new tools give 190 (Lightning), 174 (Tides) and 179 (Slime Paths).

The new line "Nature" in `tests/budget.c`, all three tools with busy settings on eight tracks with granular voices and all effects, gives 15.7 times real time. In the same run Games gives 16.0, Machines 18.1 and Battle 19.7. These numbers come from this computer. The handheld still has to be measured.

| Screen, on this computer | Most draw calls | Time a frame |
| --- | ---: | ---: |
| NATURE on PLAY, six tracks, 1024×768 | 131 | 0.48 ms |
| The same, 640×480 | 94 | 0.19 ms |
| GAMES on PLAY, 1024×768, for comparison | 114 | 0.47 ms |

## Limits

- Lightning and Slime Paths begin fresh when playback starts in the middle of a song: a full cloud and an empty dish. Tides is exact there, unless a stick has moved a moon.
- Uneven weather only shows in steps of **Strikes On**. With 2 Bars and a short charge most of it is lost.
- A very fast grid above 32 lines a second plays only some of its lines. Tides then puts lines together, so no more than four marks sound at once and the rest are lost.
- Two equal moons on opposite sides with a full pull hold the water still. That is right, but the track is silent.

## Also corrected

The guides count how often to press **Right** or **Left** in Load Song. In the text for KIT DEMO and the songs after it, and for the tutorials, these numbers were already wrong before this task: the text had not followed the last four songs. I set them all from the song table. The README also named 28 built-in songs (it is 31 now) and 1:36 for the length of GAMES (its export takes 1:40).

## Open questions

1. Should a called bolt skip its run and strike at once? It would feel more direct, but lose the figure.
2. Should Slime Paths keep its trails when playback stops and starts again? Now it begins with an empty dish, so a performance has to settle anew.
3. The example is balanced by measurement only, and it is about 1 LU louder than GAMES. Which parts are too loud?

## Still to do

1. Listening, with the five questions above.
2. The handheld build with GCC 10, `tests/budget.c` on the handheld, and `make ui-test` in the container. No stored hash should need renewing.
