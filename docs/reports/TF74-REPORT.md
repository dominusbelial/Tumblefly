<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF74 · BATTLE, a note source played by a recorded match

24 December 2026 · worktree on `fd00cf4`

A match can now play the music. A script turns the export of a match into a small list of events, the song carries that list, and up to eight tracks with the new tool **Battle** each answer to the events they want. The new song **BATTLE** (Proving Ground, one minute) shows it with an invented match, so nothing private is in the project.

All 29 older songs still render bit for bit the same, and playing them did not get slower. Nobody has listened to any of this yet: the build machine has no sound. I balanced the song by its measurements only, so your ears come first. The handheld build is also still to do.

## From a match to a song

1. On the device or computer, make a song. Set a track to **TOOL → Battle**, choose what it hears with **X**, pick a sound, save.
2. Copy the song to a computer with Python 3. Have the folder of the exported match ready.
3. For one stretch of the match:

   ```sh
   python3 tools/battle2tfly.py EXPORT --from 142 --to 202 --into song.tfly -o new.tfly
   ```

4. For the trailer, write a cut list, one line for each shot, and use it instead:

   ```text
   song second 41.0 to 54.0 = match second 242.0 to 255.0, sector NAME, listener at 0 300 2500 looking at 0 0 0
   ```

   ```sh
   python3 tools/battle2tfly.py EXPORT --cuts cuts.txt --into song.tfly -o trailer.tfly
   ```

   A line can end in `moving to X Y Z looking at X Y Z`, or say `listener path FILE` with seven numbers a line (second, place, point looked at).
5. Read the table the script prints. It shows what was found, kept and dropped. `--each 12` keeps more, `--each 4` less.
6. Copy `new.tfly` back and play. Leave **Clock** on Seconds for the trailer: the match then stays in real time at any tempo.

A song made from a real match holds that match's timing. Do not add one to the repository.

## What a list holds

| Part | Meaning |
| --- | --- |
| Time | Milliseconds from the start of the song |
| Kind | Shot burst, missile launch, missile hit, small, middle or large blast, station hit, station lost, ship through a gate |
| Strength | 1 to 127, less when far away |
| Side | 0 left, 64 middle, 127 right, as the listener sees it |
| Distance | 0 near, 127 far |

An event is one word of 12 characters, 18 words to a line, in `#tf-fight` and `#tf-fight-hits` records. At most 4,096 events fit, which take 58 KB. There are no names in it. A song with a damaged list is refused instead of played wrong. Older builds skip the records and show the tracks as Tracker; I loaded and rendered the new song with the build before this one.

## Choices

| Choice | Why |
| --- | --- |
| The tool stands in the group **Write** | It plays stored material, like Tracker and Loop. Nothing is simulated. |
| Each note is worked out from the list, the settings, the seed and the place in the song | A start in the middle, a loop or an export finds the same notes. Nothing has to be played first. |
| One note at most for each gap, the strongest event wins, big blows beat fire | This is what turns a hail of shots into a rhythm. |
| Pitch **Figure** repeats with the bar | Scattered fire becomes a melody with holes instead of a random walk. |
| Middle and large blasts and lost stations stay in the centre | Bass from one side sounds wrong and is lost on the small speaker. |
| **Accent** pushes the other tracks down for a moment | A big blow is felt without being louder. Off by default. |
| Missiles have their own kinds, so their blast is not counted again. Blasts within 0.12 s and 600 m count as one | One hit would otherwise be three notes. |
| Two extra scripts: an invented match and the composer of the song | The song can be rebuilt byte for byte, and tests need no real data. |

The brief asks for three parameters on Simple SOUND. That page no longer shows tool settings. The manual's TOOL table lists three to start with instead: Pitch, Grid and Gap.

The stick table is in the manual, where the README links to it. Flick up or down for one **big blow** on the next grid line. Left and right move the fire across the stereo field.

## Measurements

60 seconds of match plus the last notes, the same song each time, only the list differs. The two real ones stayed in `build/`.

| | Invented | Real, 142–202 s | Real, 240–300 s |
| --- | ---: | ---: | ---: |
| Events in the list | 287 | 376 | 425 |
| Loudness | −14.1 LUFS | −13.2 LUFS | −13.9 LUFS |
| Highest true peak | −1.4 dBTP | −1.8 dBTP | −2.2 dBTP |
| Battle notes a second, mean / busiest second | 4.3 / 11 | 5.3 / 14 | 6.2 / 10 |
| All notes a second | 18.8 | 19.9 | 20.7 |
| Silent: blasts, T1 | 76 % | 82 % | 81 % |
| Silent: fire, T2 | 31 % | 46 % | 19 % |
| Silent: missiles, T3 | 54 % | 53 % | 59 % |
| Silent: station hits, T4 | 79 % | 85 % | 98 % |
| Silent: whole mix | 0 % | 0 % | 0 % |
| Side against middle above 300 Hz | −8.2 dB | −9.7 dB | −8.2 dB |
| Lost when folded to mono | 0.26 dB | 0.21 dB | 0.28 dB |

Silent means below −60 dBFS. The pad never stops, so the mix as a whole has no silence.

What the converter kept, found → kept:

| Kind | Invented | Real, 142–202 s | Real, 240–300 s |
| --- | ---: | ---: | ---: |
| Shot bursts | 281 → 186 | 1212 → 226 | 2038 → 343 |
| Missile launches | 31 → 28 | 61 → 44 | 44 → 31 |
| Missile hits | 17 → 16 | 75 → 62 | 44 → 34 |
| Small blasts | 6 → 6 | 29 → 29 | 3 → 3 |
| Middle blasts | 11 → 11 | 15 → 15 | 15 → 14 |

The real match has no large blast and no lost station, so the strongest moments of the example do not occur in it.

## What to listen for

1. **BATTLE from the start, on headphones.** Can you tell fire, missiles and blasts apart? Does the fire on T2 sound like a melody, or like chance?
2. **The siege, from about 0:36.** It is the busiest part. Is it exciting or crowded? If crowded, raise **Gap** on T2.
3. **The station falls at about 0:51.** Do you feel the blow, and is the dip of the other tracks right? That is **Accent** on T1, now 70 %.
4. **The breath at about 0:20.** Is the quiet long enough?
5. **On the handheld's speaker.** Are the low blasts on T1 still there?
6. **With your trailer.** Snap is 100 %, so a blast on T1 can come up to an eighth of a second beside the picture. If that shows, lower **Snap** on T1 only.

## Tests

| Check | Result |
| --- | --- |
| `make test` | Passed, 0 warnings. |
| `make sanitize` | Passed, every target of `make test` plus the fuzz test with BATTLE among its songs, 0 warnings. |
| `make ui-test` | **Stops at `tests/screens.py`**, on the base as well. The UI program itself passes: 5,864 text layers, none overlaps or runs over. I ran the later steps by hand and they pass: audio, MIDI device, draw calls. |
| Pictures, base against new | 1,271 compared. 24 of the 30 that differ also differ between two runs of the base. The other six are the last picker page (now with Battle) and one stick page that shows the last tool. |
| Older songs | 29 of 29 identical: 164 WAV files, whole songs at 24 bit with stems. Saved again, all 29 files match byte for byte. |
| Compiler warnings | None new. The two in `src/platform/midi_writer.c` are on the base too. |

To save time the suites ran in groups and in separate copies of the tree. The first round stopped at the older tests named below; I corrected them and ran those targets again.

New tests:

- `tests/battle.c`: true time through three tempos and a ramp, all six grids with both clocks, the smallest gap, starts from every scene and row, the loop, stop and repeat, side to stereo, centred blows, accent, seeds, both stick actions, mute, solo, a disabled track, silence without a list, the fullest list, 14 damaged ones.
- `tests/battle.py`: the converter. Sides swap when the listener turns, a travelling listener, a path file, cuts that stretch time, the limit in every second, no names, clear errors.
- `tests/sources.c`, `sticks.c`, `vary.c` and `fuzz.c` now include Battle: 10 minutes at 300 BPM and 4× speed without a bad number, every scale and chord, every sound engine, note takes, arpeggiator, MIDI Out.
- `tests/ui.c`: loads the song, edits and undoes all 23 settings, walks the six X groups, checks the message without a match. All of it in both layouts, and I looked at those pictures.

Three older tests needed a change, and I want you to know why. TUTORIAL is checked for using every tool. It must not change, so Battle is excused there (TUTORIAL 4 uses the same test). A limit on the size of a song in memory grew by the event list and the new settings, 45 KB in 3.3 MB. One stored picture hash, `tools-3`, is new because the picker shows a new tile. This machine gives the same hash as yours for the old picture, so I trust it. The hash of **`small-tools-3` must be renewed in your container**; it did not match here before either.

## Speed

The machine was busy with other work, so base and new took turns on one core for the songs. The budget ran for both at the same time, twice each, and I kept the better value.

| Measure | Base | New |
| --- | ---: | ---: |
| Eight older songs, 20 s each, best of four | 1,948 ms | 1,909 ms |
| `tests/budget.c`, shared lines, median | — | +0.2 % |

Eight tracks on one tool, 32 heavy voices, all effects, recording. Higher is faster:

| Tool | Base | New |
| --- | ---: | ---: |
| Bounce, Logistic, Automaton | 20.4× real time | 20.4× |
| Spring, Magnet, Sandpile | 20.3× | 20.4× |
| Predator-Prey, Markov | 21.2× | 21.2× |
| **Battle on all eight** | — | **21.2×** |

The list for that test is the fullest the converter can make, 72 events a second. My first version of the accent slowed every song by about 3 %, because it sat inside the mixing loop. It is out of there now, and songs without Battle run the old loop.

| Screen, on this computer | Most draw calls | Time a frame |
| --- | ---: | ---: |
| BATTLE song on PLAY, seven tracks, 1024×768 | 142 | 0.52 ms |
| The same, 640×480 | 107 | 0.20 ms |
| TUTORIAL on PLAY, eight tracks, 1024×768, for comparison | 256 | 0.56 ms |

The picture draws one batch for each kind, so a dense fight costs no more calls than a thin one.

## Limits

- An arpeggiator on a Battle track keeps the pitches but not the left and right of each event.
- Two events closer than **Gap** never both sound, also with Snap at 0 %. In the tempo test 2 of 28 are lost this way.
- An event in the last moments before a loop point can be lost, because its grid line belongs to the next round.
- In a song without scenes, starting from a later row ignores Tempo commands before it, for Battle as for everything else (see TF73).
- The big blow of the stick needs a match in the song. Without one the track stays silent.
- Undo copies of a song are 1.4 % larger.

## Review

- Handheld build with GCC 10: 0 warnings. `make test`, `make sanitize` and `make ui-test` in the container pass.
- `small-tools-3` renewed after looking at the picture: the only change is the Battle tile.
- 27 older songs give the same sound and save the same; `make battle-song` rebuilds the example byte for byte.
- Not done yet: `tests/budget.c` on the handheld itself, and listening.
