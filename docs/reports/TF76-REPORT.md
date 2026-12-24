<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF76 · MARBLE RUN, BILLIARDS and DRUM SKIN

24 December 2026 · worktree on `ca9b2c6`, group 2 of 3

Three new note tools are in: marbles that flip switches, a break on a billiard table, and waves on a drum skin that another track can strike. They work like the older tools: any instrument, scale and chords, arpeggiator, MIDI Out, recording, modulation, Randomise, scenes and undo. The new song **GAMES** (Back Room, 40 bars) plays all three.

All 31 older songs and fixtures still render bit for bit the same. Nobody has listened to any of this yet: the build machine has no sound, so I balanced the song by its measurements only. The handheld build and the picture check are done, see Review.

![PLAY and the three tools at 1024×768](TF76-tools.png)

![The same at 640×480, with a later page of Drum Skin and the picker](TF76-small.png)

## The three tools

### Marble Run

**How it works.** Marbles fall through two to six rows of switches. A switch sends a marble left or right, then flips. Every exit is a note. There is no chance in it: four rows are back at the start after 16 marbles, six rows after 64. TOOL shows how many bars that takes. The test compares every note with plain counting.

**How it sounds.** Like a music box with a long memory. With the default notes the busy middle exits play around the root. The outer exits come once a round, higher and louder.

**Try first.**
1. **Rows** at 3 for a figure of one bar, then 5 for one of four bars.
2. **Notes → Drum Lanes** on a track with a kit: a strict drum pattern that comes back.

**Stick.** Up drops one more marble. Down flips the first switch, left and right the one on that side below it.

### Billiards

**How it works.** The cue ball breaks a rack on a table without pockets. Every collision is a note until all balls rest. The ball that was hit gives the pitch, a harder hit is louder. The next break waits for the bar. The same song seed and break number always play the same break.

**How it sounds.** A burst on the bar that thins out into single, softer notes, then a short quiet.

**Try first.**
1. **Next One Is → The Same** makes one break a riff. **X** picks another.
2. **Roll** at 30 % for a short burst, at 100 % for a long tail.

**Stick.** Sideways turns the next break by up to 45 degrees, up and down change its strength. The setting stays until the break, so you can let go.

### Drum Skin

**How it works.** A strike sends a wave over a round skin. It comes back from the rim and crosses itself. A marker sounds when the crest of a wave passes, a higher crest is louder. The clock strikes, or every note of another track does. A wave can cross at most 0.67 cells of the grid in one step, and the limit for a stable grid is 0.707, so no setting can make it grow.

**How it sounds.** One hit answers with a small run of notes, near markers first, then softer echoes from the rim. Struck by a kit, the melody follows the drums.

**Try first.**
1. **Struck By** on the track with your drums. T4 of GAMES does this.
2. **Crosses In** at 24/16 for slow waves, about 8 notes a bar instead of 16.

**Stick.** Push to strike at that place. Hold, and the clock or the other track strikes there too.

## Choices

| Choice | Why |
| --- | --- |
| Marble Run stands in **Rhythm**, Billiards and Drum Skin in **Physics** | Marble Run is a counting pattern like Gears and Rings. The other two are simulations. |
| A fourth picker page | No older tool moved. The page has room for five more, enough for group 3. |
| The balls roll in real time, the waves in beats | A slow ball looks broken. A wave that crosses in half a bar stays musical at every tempo. |
| A muted striker still strikes, a disabled one does not | You can use a silent track just to play the skin. |
| One record for all three, `#tf-game` | Only written for tracks that use it. Older builds skip it and show Tracker. I loaded and rendered GAMES with the build before this one. |
| New signals: round and exit, energy and rolling share, strength and middle of the skin | Two for each tool, all from 0 to 1. |

As with TF75, Simple SOUND shows no tool settings, so the three parameters to start with are in the manual's TOOL table: Rows, Chutes, Spread · Balls, Power, Roll · Crosses In, Off Centre, Ring.

## The example song

40 bars at 100 BPM in A minor pentatonic, five scenes with captions. T1 marbles on marimba, T2 kit, T3 billiards on glass, T4 the skin on a harp struck by T2, then a pad and a bass. `make games-song` rebuilds it.

| | Loudness | True peak |
| --- | ---: | ---: |
| Whole song | −15.7 LUFS | −2.2 dBTP |
| A, marbles and pad | −18.1 LUFS | −6.5 dBTP |
| B, the drums strike the skin | −14.9 LUFS | −3.0 dBTP |
| C, billiards | −17.0 LUFS | −2.8 dBTP |
| D, all together | −14.3 LUFS | −2.2 dBTP |
| E, the last marbles | −17.0 LUFS | −6.7 dBTP |

## What to listen for

1. **Scene A.** Does the marble run sound like a melody that returns, or like a scale exercise?
2. **Scene B.** Can you hear that the drums play the harp? If it is too busy, lower **Hearing** on T4.
3. **Scene C.** Is a break a musical gesture, or just noise at the start of the bar?
4. **Scene D.** Is it too full? If so, mute T3 first.
5. **With the sticks.** Does a strike on the skin answer fast enough? It waits for the next sixteenth. **Quantise → Free** is more direct.

## Tests

| Check | Result |
| --- | --- |
| `make test` | Passes, all targets |
| `make sanitize` | Passes, no memory or arithmetic errors, with the damaged-song test |
| `make ui-test` | **Stops at `tests/screens.py`**. The untouched base stops there too, at `view-eq`. The new tree stops earlier, at `tools-1`, because the picker now counts four pages. With the hash comparison left out, the rest of that script passes for every picture. The UI program itself passes: 7,161 text layers, none overlaps or runs over. I ran the later steps by hand and they pass: audio, MIDI device, draw calls. |
| Pictures, base against new | 1,329 compared, 49 differ. 23 of them also differ between two runs of the base. The other 26 are 24 pictures of the picker, which now counts four pages, and the stick page in both layouts, which shows the last tool. |
| Older songs | 31 of 31 identical: 179 WAV files, whole songs at 24 bit with stems. Saved again, all 31 files match byte for byte. |
| Compiler warnings | None new. The two in `src/platform/midi_writer.c` are on the base too. |

The suites ran as independent parts, four at a time, each in its own copy of the tree.

New tests:

- `tests/games.c`: two renders and different block sizes alike, other seeds different. Marbles: exact period and shares of the exits in 160 runs, ten of them against plain counting, late entry, stick, drum lanes. Billiards: 100 tables for 45 seconds each, breaks on the bar, no energy gained between breaks, the longest break 7.1 seconds. Drum Skin: travel time, tempo, 32 corners of the settings where the energy of the waves never grows, strikes by clock, track and stick. Eleven minutes of each tool at its limits with live edits: no bad number, and at most 37, 30 and 61 notes in the busiest second. Song format and the measurements above.
- `tests/ui.c`: loads GAMES, edits and undoes all 38 settings, **X**, help, picker and fifty rolls of Randomise, in both layouts. I looked at those pictures. Three texts did not fit at first and are shorter now.
- `tests/sources.c`, `sticks.c` and the other tests that go through all tools now include these three, and `budget.c` and `draw_calls.c` have a new line for them.

Older tests I changed: picker positions, four pages instead of three, and places in the song list, which has one more entry.

## Speed

The build machine was busy the whole time and gives no access to its instruction counter. I compared processor time, eight older songs of 20 seconds each, base and new at the same moment on swapped cores:

| Processor time | Base | New |
| --- | ---: | ---: |
| Best of six runs | 1.68 s | 1.65 s |
| Best of all runs that day | 1.39 s | 1.43 s |

Single runs swing by more than 50 %, so I can only say that no slowdown shows. A difference of a few per cent would stay hidden.

Eight tracks of one tool, with granular voices and all effects, better of two sittings, in times real time. Higher is faster:

| New | | Older | |
| --- | ---: | --- | ---: |
| Billiards | 49 | Pinball | 63 |
| Marble Run | 40 | Growing Plant | 47 |
| Drum Skin | 22 | Gears | 25 |
| | | Life | 21 |
| | | Spring Chain | 20 |

Drum Skin is the dearest of the three, but still cheaper than Spring Chain. The new line "Games" in `tests/budget.c`, all three tools at their limits on eight tracks, gives 10.4 times real time against 9.5 for Machines and 10.2 for Battle in the same run. Of the lines that base and new can be compared on, the middle one is 2 % faster in the new build, but they range from −11 % to +72 %, so that proves little.

| Screen, on this computer | Most draw calls | Time a frame |
| --- | ---: | ---: |
| GAMES on PLAY, six tracks, 1024×768 | 114 | 0.54 ms |
| The same, 640×480 | 82 | 0.23 ms |
| MACHINES on PLAY, 1024×768, for comparison | 124 | 0.53 ms |

## Limits

- Billiards and Drum Skin begin fresh when playback starts in the middle of a song, so they play other notes there than in a full run. Marble Run places every marble exactly.
- A push on Marble Run changes the switches until playback starts again. TOOL keeps counting the round from the old start.
- A very soft break can miss everything. The test allows two almost silent tables in a hundred.
- Drum Skin drops waves too faint for its markers. At Hearing 10 % that leaves fewer than two notes a bar.

## Open questions

1. Should Billiards have pockets? A ball that drops out would end its notes early and make breaks shorter.
2. Is it right that a muted track still strikes the skin?
3. The example is balanced by measurement only. Which parts are too loud?

## Review

The handheld build with GCC 10 gives 0 warnings. `make test`, `make sanitize` and, in the container, `make ui-test` pass. The hashes of the six picker pictures were renewed after looking at them. 31 older songs and fixtures give the same sound and save the same.

## Still to do

1. Listening, with the five questions above.
2. `tests/budget.c` on the handheld.
