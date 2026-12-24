<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF75 · GEARS, PINBALL and GROWING PLANT

24 December 2026 · worktree on `c2d7599`, group 1 of 3

Three new note tools are in: meshing wheels, a pinball table that plays itself and a plant that grows a phrase. All three work like the older tools: any instrument, scale and chords, arpeggiator, MIDI Out, recording, modulation, Randomise, scenes and undo. The new song **MACHINES** (Greenhouse Clock, 40 bars) plays all of them.

All 30 older songs and fixtures still render bit for bit the same. Nobody has listened to any of this yet, because the build machine has no sound: I balanced the song by its measurements only. The handheld build and the picture check in your container are also still to do.

![PLAY and the three tools at 1024×768](TF75-tools.png)

![The same at 640×480, with the picker](TF75-small.png)

## The three tools

### Gears

**How it works.** Two to four wheels mesh, each with 3 to 16 teeth and one gold tooth. A wheel sounds when its gold tooth passes the pointer. Teeth in contact move at the same speed, so the wheels count whole numbers and never drift. TOOL shows after how many bars all of them meet again. Every note is checked against plain division over three whole cycles.

**How it sounds.** Like several clocks in one room: one pulse, a pattern that hardly repeats, and louder chords where wheels meet.

**Try first.**
1. **X** steps through six sets of teeth. Start with the default 3, 5, 7, 8 (52.5 bars until all meet at 1/16), then set Wheels to 2 with 3 and 4 teeth for a plain three against four.
2. **Play By → Drum Lanes** on a track with a kit. T2 of MACHINES does this.

**Stick.** Sideways holds a wheel; let go and it carries on late by what it missed. Flick up for one bar at double speed, down for one bar backwards.

### Pinball

**How it works.** A ball falls through a table made from a seed. Bumpers are scale notes, higher ones higher up. Slingshots are loud roots. The drain ends the line with a low root, and the next ball starts on a beat. A simple robot holds the flippers: it waits until the ball has rolled to a random point, and Skill says how often that works.

**How it sounds.** Quick clusters between bumpers, a gap while the ball falls, one hit from below. Uneven, but on the grid.

**Try first.**
1. **Skill** at 0 % for short lines and many starts, then 100 %. In two minutes the default table used 33 balls without skill and 16 with it.
2. **Next Ball → Bar** and **X** for another table.

**Stick.** Up is the flipper on the side of the stick. Left and right work both from one stick. The robot returns after a whole ball without a touch.

### Growing Plant

**How it works.** A rule replaces every bud with a small copy of the whole plant. Read from left to right, each stem is one step. Branches repeat the same figure higher and with small changes. The plant grows from a few stems to full size. Then it holds, is pruned, or starts again from a new seed.

**How it sounds.** A few notes with rests that fill up into a flowing arpeggio of related figures.

**Try first.**
1. **Rule → Willow** or **Reed**, which have rests.
2. **Grows In** at 16 bars with **Then → Start Again** for a slow build that returns with a new figure.

**Stick.** Sideways bends the intervals. A flick prunes the plant to about a third.

## Choices

| Choice | Why |
| --- | --- |
| Gears stands in **Rhythm**, Pinball in **Physics**, Growing Plant in **Texture** | Gears belongs next to Orrery and Rings. Pinball is a ball under gravity, like Bouncing Ball. The plant fills a space slowly, like Life. |
| The picker keeps three pages, now full | Markov Learner and Battle moved one place on, so that Pinball stands with the other physics tools. **Group 2 needs a fourth page.** |
| The ball obeys real time, its notes the grid | At a slow tempo a ball that falls slowly looks and sounds broken. |
| A ball that plays too long tilts the table | Otherwise a lucky robot could keep one line going for minutes. |
| The plant is sown from settings, seed and track only | Growth and pruning give the same notes in every render. |
| One record for all three tools, `#tf-machine` | It is only written for tracks that use it. Older builds skip it and show Tracker; I loaded and rendered MACHINES with the build before this one. |
| New signals: cycle and meeting, height and speed of the ball, growth and reach | Two for each tool, all from 0 to 1. |

The brief asks for three parameters on Simple SOUND. That page no longer shows tool settings. As with Battle, the manual's TOOL table lists three to start with. The stick actions are in the manual's stick table.

## The example song

40 bars at 108 BPM in C Dorian, five scenes with captions. T1 Gears on marimba, T2 Gears on a kit, T3 Pinball, T4 the fern, then a pad and a bass. `make machines-song` rebuilds it.

| | Loudness | True peak |
| --- | ---: | ---: |
| Whole song | −15.5 LUFS | −2.2 dBTP |
| A, wheels alone with the pad | −17.3 LUFS | −3.8 dBTP |
| B, the fern grows | −15.4 LUFS | −3.3 dBTP |
| C, pinball and drums | −15.6 LUFS | −3.0 dBTP |
| D, all together | −14.9 LUFS | −2.2 dBTP |
| E, wheels and fern | −15.3 LUFS | −3.4 dBTP |

## What to listen for

1. **Scene A.** Does it sound like a clockwork or like a mistake? The longest wheel is a whole bar.
2. **Scene B, bars 7 to 16.** Can you hear the fern grow? Is it a phrase, or only an arpeggio?
3. **Scene C.** Is the pinball lively or nervous? It plays two to three notes a second.
4. **Scene D.** Is it too full? If so, mute T2 first.
5. **With the sticks.** Do the flippers answer fast enough? Hits wait for the next sixteenth. **Quantise → Free** or 1/32 is more direct.

## Tests

| Check | Result |
| --- | --- |
| `make test` | Passes, all targets |
| `make sanitize` | Passes, no memory or arithmetic errors. The fuzz part played 433 damaged songs and refused 647. |
| `make ui-test` | **Stops at `tests/screens.py`**, at the same picture as the untouched base (`view-eq`). The UI program itself passes: 6,492 text layers, none overlaps or runs over. I ran the later steps by hand and they pass: audio, MIDI device, draw calls. |
| Pictures, base against new | 1,294 compared, 33 differ. 24 of them also differ between two runs of the base. The other nine are the last picker page and the stick page that shows the last tool. |
| Older songs | 30 of 30 identical, 24 bit with stems. Saved again, all 30 files match byte for byte. |
| Compiler warnings | None new. The two in `src/platform/midi_writer.c` are on the base too. Clang with its check for left-out table fields finds none either, but only your GCC 10 build settles that. |

The suites ran in groups and in separate copies of the tree. After the first round I corrected older tests and the example song, and ran the targets concerned again.

New tests:

- `tests/machines.c`: two renders and four block sizes alike, other seeds different. Every hit of the wheels on six grids; the meeting shown on screen; hold, push, reverse, drums. A hundred tables for a minute each, launches on the beat, tilt, skill, all six flipper moves. Every rule and size of plant, growth, pruning, bending. Eleven minutes of each tool at both ends of its settings and with a random edit every second: no bad number, never more than 32 plant notes a second or 32 for each wheel. Song format, and the measurements above.
- `tests/sources.c`, `sticks.c`, `vary.c`, `fuzz.c` and `budget.c` now include the three tools.
- `tests/ui.c`: loads MACHINES, edits and undoes all 37 settings, **X**, help, picker and fifty rolls of Randomise, in both layouts. I looked at those pictures.

Older tests I changed: TUTORIAL is excused from using the new tools, as it was for Battle. Picker positions moved. One sweep through all tools now empties its command queue on the way, because the list has outgrown it.

**Review:** the handheld build with GCC 10 gives 0 warnings. `make test`, `make sanitize` and, in the container, `make ui-test` pass. The hash of `small-tools-3` was renewed after looking at the picture. 30 older songs and fixtures give the same sound and save the same. Not done yet: `tests/budget.c` on the handheld, and listening.

## Speed

The build machine was busy the whole time, so I compared processor time instead of elapsed time, base and new side by side, and kept the best run.

| Processor time | Base | New |
| --- | ---: | ---: |
| Eight older songs, 20 s each, best of 8 | 1.367 s | 1.355 s |
| Eight heavy tracks with the Forces tools | 0.468 s | 0.472 s |
| Eight heavy tracks with Predator-Prey | 0.483 s | 0.477 s |

Songs without the new tools are therefore not measurably slower.

Eight tracks of one new tool, with 32 granular voices and all effects, measured in one sitting. Higher is faster:

| Tool on all eight tracks | Times real time |
| --- | ---: |
| Gears | 20.3 |
| Pinball | 18.4 |
| Growing Plant | 17.9 |
| *Older tools:* Models | 20.0 |
| Forces | 19.1 |
| Predator-Prey | 16.4 |

The new tools fall inside the range of the older ones. Most of the difference is the notes they play.

`tests/budget.c` ran twice for base and new at the same time. Over the 24 lines both have, the median is 1.3 % lower in the new build, but single lines swing from −21 % to +13 % with the load of the machine, so it proves little. The new line, "Machines", gives 9.9 times real time against 10.5 for Battle. **There was no quiet moment for the run the brief asks for; please repeat it on a quiet machine and on the handheld.**

| Screen, on this computer | Most draw calls | Time a frame |
| --- | ---: | ---: |
| MACHINES on PLAY, six tracks, 1024×768 | 124 | 0.68 ms |
| The same, 640×480 | 92 | 0.34 ms |
| TUTORIAL on PLAY, eight tracks, 1024×768, for comparison | 256 | 0.82 ms |

Every shape is made of horizontal lines, and all lines of one colour go out in one call. Plants with many stems therefore cost no more calls than small ones.

## Limits

- Holding a wheel can move the marks so far apart that they never meet. TOOL then says **NEVER ALL TOGETHER** until the teeth change or playback starts again.
- A start in the middle of a song places the wheels exactly. A pinball table and a plant begin fresh there, so they play other notes than in a full run.
- With everything on Pinball at zero, a minute can have only about ten notes.
- Growing Plant leaves out notes above 32 a second, which needs 1/32 at a very high tempo and speed.

## Questions for you

1. Should the first ball wait for the bar by default? Now it starts on the next beat.
2. Are up and down on Gears the right way round, or should down slow the train instead of reversing it?
3. The picker is full. Shall group 2 open a fourth page, or would you rather regroup?
