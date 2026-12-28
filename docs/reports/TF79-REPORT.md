<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF79 · BAMBOO TUBE, SEASHORE and THUNDERSTORM

25 December 2026 · worktree on `d65124d`, first group of the new wave

Three new tools are in: garden tubes that fill, tip and knock, waves on a beach, and a storm that comes closer. They are the first tools that also make **sounds of their own**, with separate switches for notes and sounds. Otherwise they work like the older tools: any instrument, scale and chords, arpeggiator, MIDI Out, recording, modulation, Randomise, scenes and undo. The new song **WEATHER** (Harbour Garden, 44 bars) plays all three.

All 37 older songs and fixtures still render bit for bit the same. **Nobody has listened to any of this yet.** The build machine has no sound, so I checked every sound by its numbers only. Two choices are yours to make by ear: which knock and which thunder should be the first one.

![PLAY and the three tools at 1024×768](TF79-tools.png)

![The same at 640×480, with a later page of Seashore and the picker](TF79-small.png)

## The three tools

### Bamboo Tube

**How it works.** Water runs into a tube. When it is full enough it tips, empties, swings back and knocks on a stone. One to six tubes each have their own size and note, so they drift apart and meet again. The pour is a soft note an octave up, the knock is the main note, and a fuller tube knocks harder. A tube can pour part of its water into the next one.

**How it sounds.** Calm and hollow: a knock now and then, sometimes two or three together. Its own sounds are a trickle, a gush when a tube empties, and the knock.

**Try first.**
1. **Into The Next** at 60%: one knock can set off a run.
2. **Snaps To → Free** with **Sizes Apart** at 100%: a garden without a beat.

**Stick.** Up pours in more water, down holds it back, sideways picks one tube. **X** pours extra water into all.

### Seashore

**How it works.** Each wave is a phrase. Notes climb while it rises, a burst sounds when it breaks and a few quiet notes run back. Bigger waves reach higher notes. Waves come in sets that build up and fade. **Weather** is the main setting: Calm, Breeze, Swell, Rain, Storm or Fog, and it can move to another one over 1 to 64 bars. The wind carries each wave across the stereo field.

**How it sounds.** Like breathing: up, a splash, and back. Tides is a slow line that passes fixed marks, while here every wave starts, breaks and ends. Its own sounds are surf, foam, pebbles, wind, rain and a foghorn.

**Try first.**
1. **Weather** Calm, **Moves To** Storm, **In Bars** 16.
2. **Weather → Fog** with only the sounds on, under another part.

**Stick.** A flick, or **X**, pushes up one very big wave. It comes next.

### Thunderstorm

**How it works.** Charge builds up in the clouds, so a longer wait gives a bigger strike. The storm has a distance from 0 to 12 km. The thunder follows the flash half a beat later for each kilometre. Up to about 4 km a bolt runs down as well and its flash lands on the beat. The storm can come closer over a chosen number of bars. Rain gets denser on the way and falls back just before a big strike.

**How it sounds.** Light high drops, then a low chord that falls apart into single low notes. Close by, one fast run comes before it. Its own sounds are rain, wind, a crack and a rolling rumble.

**Try first.**
1. **Distance** 9 km, **Moves To** Right Here, **In Bars** 16.
2. **Thunder → Bolt** with **Distance** at Right Here: one clap for every step of the bolt you see.

**Stick.** A flick, or **X**, calls a strike at once with the charge there is.

The bolt uses the code of Lightning. For that I split the drawing of a bolt from the settings of that tool. Lightning itself plays the same notes as before.

## Where the sounds sit

`src/engine/foley.c` makes all sounds, and the three tools only tell it what happens: how strong each bed is (rain, wind, surf, foam, stream, pebbles), and when to knock, pour, thunder or blow the horn. Rain, wind and running water are the same code for all three.

The sounds are added to the track **after its voices and before its amp, effects and fader**. That is the smallest place that gives everything the brief asks for:

| Question | Answer |
| --- | --- |
| Level, pan, amp, effects, mute, solo, stems, meter | Work without any new code, because the sounds are part of the track's signal |
| Why not an instrument engine? | A tool would then need a second instrument slot and would use up voices. Notes would no longer be free to use any instrument. |
| Why not a ninth channel? | It would need its own mixer strip, stem and song fields |
| What it does not pass | Filter and envelopes of the instrument, the arpeggiator and MIDI Out. They only get the notes. |
| A song without it | One comparison with zero for each block. The renders are identical. |
| Memory | One fixed state for each track. No heap, no locks, no sample files. |

Every choice comes from the song seed, so no two knocks or claps are alike and an export still repeats exactly. Lows stay in the centre: whatever is panned loses its side below about 190 Hz. A soft limiter in each track holds single peaks. When you switch the sounds off, stop or change the tool, they fade in 0.15 to 0.2 seconds.

### Three knocks, three thunders

After listening there is a fourth choice in both settings. Thunder **Mixed** is the default: mostly Bolt near by, Rolling further off, Deep far away, and one in four is another one. Knock **Mixed** gives each tube its own; Bamboo stays the default.

| Setting | How it is made | Middle of the spectrum |
| --- | --- | ---: |
| Knock **Bamboo** (default) | The air in the tube, a thump under it and three ringing modes of its wall | 360 Hz |
| Knock **Tube** | A short pipe with one closed end, struck with a burst of noise | 2,540 Hz |
| Knock **Stone** | A hard clack with a low thud, and the tube bounces once | 380 Hz |
| Thunder **Rolling** | Noise that swells and sinks at random | 4,450 Hz right here, 450 Hz at 9 km |
| Thunder **Bolt** | Every step of the bolt sends its own clap, delayed by its distance | 3,290 Hz right here, 100 Hz at 9 km |
| Thunder **Deep** | Three low resonances under a falling tone | 3,170 Hz right here, 1,280 Hz at 9 km |

The knock follows the note of its tube, folded into the middle register.

### Listening files

`make weather-listen` and `build/weather-listen FOLDER` write 30 WAV files and `LIST.md`: every sound alone, all three knocks, all three thunders at three distances, and 45 seconds of each tool with notes only, sounds only and both. They are in the `tf79-sounds` folder in the home folder of the build machine, not in the repository.

| Checked by numbers | Result |
| --- | --- |
| Highest peak | −6.9 dB for a single sound (thunder Bolt, right here), −1.8 dB for a whole tool with notes and sounds. No sample reaches full scale. |
| Offset | At most 0.00002 in the sounds |
| Mono sum | Loses 1.2 dB or less with every sound, most with rain |
| Loudness | Rain −35 to −24 dB, waves about −25 dB, knocks −24 to −22 dB, thunder −32 dB far away to −14 dB right here |
| Clicks | No jump at a start, an end, or where a block ends. Sudden steps are only in knocks, pebbles and claps, where they belong. |

Deep thunder at 9 km has more treble left than the other two because it is quieter, so the light wind of the storm counts for more.

## Choices

| Choice | Why |
| --- | --- |
| New picker group **Weather** with its own colour | The three belong together and are the only ones with sounds. In Texture or Rhythm they would be hard to find. |
| Bamboo Tube and Seashore fill the last two places on page 4, Thunderstorm opens page 5 | No older tile moved |
| Settings record for all three, `#tf-weather` | Only written for tracks that use it. Older builds skip it and show Tracker. |
| Notes, Sounds, Sound Level and Sound Detail are rows of each tool | Scenes, undo and Vary cover them like any other row |
| Both switches start on | The sounds are the news. Turn them off and nothing is left of their cost. |
| At most 32 lines a second with 4 notes each, a tube at most 8 knocks a second | Even at 300 BPM and four times the speed no tool floods the voices |
| A called wave comes next, a called strike comes at once | A wave needs its climb, lightning does not |
| The way of the weather counts from the start of the song or scene | Each scene can have its own approach |
| Signals: water and knock, wave and foam, charge and flash | Two for each tool, all from 0 to 1. FLASH can open a filter on the strike. |
| Randomise keeps switches, levels, the kind of knock or thunder, the pace and the way of the storm | These belong to the arrangement |

As with the last three groups, Simple SOUND shows no tool settings, so the three parameters to start with are in the manual's TOOL table: Tubes, Fills In, Sizes Apart · Weather, Wave Every, Wave Size · Distance, Charges In, Rain.

## The example song

44 bars at 84 BPM in D Dorian, five scenes with captions. T1 Seashore on a harp, T2 Bamboo Tube on marimba, T3 Thunderstorm on glass, T4 kit, T5 bass, T6 pad. The sea goes from calm to a storm while the thunder comes closer, and ends in fog. `make weather-song` rebuilds it.

| | Loudness | True peak |
| --- | ---: | ---: |
| Whole song | −15.3 LUFS | −2.4 dBTP |
| A, tubes alone in the garden | −20.7 LUFS | −4.7 dBTP |
| B, a calm sea joins | −15.7 LUFS | −3.1 dBTP |
| C, the storm comes closer | −14.5 LUFS | −2.9 dBTP |
| D, right overhead | −13.6 LUFS | −2.4 dBTP |
| E, fog, and the storm moves off | −15.5 LUFS | −3.5 dBTP |

12 strikes and 132 knocks in the whole song.

## What to listen for

1. **The three knocks.** Which one is bamboo on stone, and which one is just a drum?
2. **The three thunders, right here and far away.** Does the far one still sound like thunder, or like a rumbling lorry?
3. **Rain and surf.** Is it water, or hiss? Does the rain hide the instruments?
4. **The balance.** Are the sounds too loud or too soft against the notes at the default level?
5. **WEATHER as a whole.** Is scene D too full? If so, turn down Sound Level on T3 first.

## Cost

Nanoseconds for one sample of the output, on this computer. The first line is the engine with one track that plays nothing. The settings are heavy ones: six tubes that fill in one beat, a storm at sea, and a thunderstorm right here with full rain and a strike every four beats.

| One track | Bamboo Tube | Seashore | Thunderstorm |
| --- | ---: | ---: | ---: |
| Both switches off | 14 | 14 | 14 |
| **Notes only**, added | 12 | 11 | 13 |
| **Sounds only**, added | **43** | **26** | **26** |
| Sounds with **Light**, added | 30 | 18 | 19 |
| Both, added | 54 | 36 | 38 |
| With the default settings: notes, sounds, sounds with Light | 4, 26, 21 | 7, 21, 14 | 8, 21, 15 |

An ordinary heavy track costs 67 (the 8-track worst case of `tests/budget.c`) to 104 (with granular voices). So the sounds of every tool cost less than a heavy track, and rain and sea about a third of one. The dearest is Bamboo Tube, because its knocks and water drops overlap at this pace.

`tests/budget.c`, times real time, base and new side by side on two cores that were swapped for the second run. Higher is faster:

| Eight heavy tracks | Base | New | Base | New |
| --- | ---: | ---: | ---: | ---: |
| 8-track worst case | 38.49 | 38.46 | 38.47 | 38.51 |
| Machines, all effects, granular voices | 22.97 | 22.85 | 23.27 | 23.19 |
| Games, the same | 23.28 | 23.18 | 23.16 | 23.04 |
| Nature, the same | 23.45 | 23.26 | 23.33 | 23.15 |
| **Weather, notes only**, the same | | 23.44 | | 23.37 |
| **Weather with sounds**, the same | | 17.01 | | 16.71 |

- **Notes:** eight of the new tools cost no more than eight older ones.
- **Sounds:** eight tracks with sounds at once, on top of the heaviest case, take about 38% more time. That is 41 ns a sample for each track. If the handheld needs 33% of a core for eight heavy tracks, this case would need roughly 45%. That is an estimate from this computer, not a measurement.
- **Older songs:** eight of them took 0.386, 0.388, 0.390 and 0.391 s on the base and 0.388, 0.391, 0.390 and 0.391 s on the new tree. The granular lines above are 0.3 to 0.8% slower and lines without granular voices are not. The code of the grains did not change, and moving the new state to another place in memory changed nothing, so I take it for a different placement of the machine code. The handheld build will tell.

| Screen, on this computer | Most draw calls | Time a frame |
| --- | ---: | ---: |
| WEATHER on PLAY, six tracks, 1024×768 | 118 | 0.49 ms |
| The same, 640×480 | 86 | 0.20 ms |
| NATURE on PLAY, 1024×768, for comparison | 131 | 0.51 ms |

## Tests

| Check | Result |
| --- | --- |
| `make test` | Passes, all targets |
| `make sanitize` | Passes, no memory or arithmetic errors. The damaged-song test now includes WEATHER: 653 damaged songs played and saved again, 1,057 refused. |
| `make ui-test` | **Stops at `tests/screens.py`**, at `view-eq`, exactly where the untouched base stops: 23 of 427 stored picture hashes differ on this machine, the same 23 on both. With the hash comparison left out, the rest of that script passes. The UI program itself passes. I ran the later steps by hand and they pass: audio, MIDI device, draw calls. |
| Pictures, base against new | 1,401 compared, 58 differ. 22 of them also differ between two runs of the base. The other 36 are 34 pictures of the tool picker, which now counts five pages, and the stick page in both layouts, which shows the last tool. 37 pictures are new. |
| Older songs | 37 of 37 identical, whole songs with stems. Saved again, all files match byte for byte. |
| Compiler warnings | None new. The ones in `src/platform/midi_writer.c` are on the base too. clang and GCC find no table row with a missing field. |
| Not run | `tests/packages.py`, which needs the handheld binary |

The suites ran as independent parts, at most four at a time, each in its own copy of the tree. After them I only changed one comment in `foley.c`, three stored hashes and the guides.

**Three stored hashes are renewed**: `tools-1`, `tools-2` and `tools-3`. Only the page count and the scroll bar in them changed. The base matches the old values on this machine, so the new ones should be right in the container too.

New tests:

- `tests/weather.c`:
  - Two renders and four block sizes give the same samples, and other seeds differ.
  - The tubes keep their pace, land on their lines and drift apart, and a run through Into The Next works.
  - All six weathers differ in density, size and pace. Sets, wind, a change of weather, the big wave and the foghorn work.
  - The thunder is late by its distance for 0 to 12 km. Longer waits hit harder, rain gets denser and hushes, and a called strike comes at once.
  - Each switch works alone. Level, pan, mute, solo and all versions of knock and thunder work. Notes and sounds rendered apart add up to both together, and three solo stems to the mix, each within 0.00000003.
  - Eleven minutes of each tool at its limits with live edits: no bad number, the loudest sound at 0.60 of full scale, at most 75, 64 and 63 notes in the busiest second.
  - The song format and the measurements above.
- `tests/ui.c`: loads WEATHER, edits and undoes all settings, **X**, help, picker and Randomise in both layouts, and no text on the three tool pages is cut short. I looked at the pictures in both layouts. Some labels were too long for the small layout, the picker header ran over with four groups, and waves and hills spilled over their edges. All are fixed.
- `tests/sources.c`, `sticks.c` and the other tests that go through all tools include these three, and `budget.c` and `draw_calls.c` have new lines for them.

Faults the tests found, now fixed: the crack of the thunder depended on the block size, panned knocks pulled the lows out of the centre, the foghorn went on after Sounds was turned off, and a tube could take more than twice its water.

Older tests I changed: picker positions, places in the song list, and the end of the setting ranges in the test for NATURE.

## Limits

- Wind, rain and surf are one continuous sound for each track. Two storms on two tracks cost twice as much.
- The storm and the sea start afresh when playback begins in the middle of a song. A change of weather counts from there as well.
- With **Strikes On → 2 Bars** and a short charge, most of the uneven weather is lost.
- A bolt needs at least four steps. With few **Steps** it stops running at less than 4 km.
- MIDI Out sends the notes only. An outside synthesizer never hears the rain.

## Open questions

1. (Settled by ear: Bamboo for the knock, Mixed for the thunder.)
2. Should a new track start with the sounds off, so that old habits still work?
3. Should Light be the default on the handheld? That needs a measurement there.
4. The rain of Seashore and of Thunderstorm is the same sound. Is that enough, or should rain on water differ from rain on a roof?

## Still to do

1. Listening, with the questions above.
2. The handheld build with GCC 10, `tests/budget.c` on the handheld, and `make ui-test` in the container.
