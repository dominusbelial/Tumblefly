<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Tumblefly player manual

[README](../README.md) · [Song list](../README.md#songs) · [Instrument catalogue](../README.md#instruments) · [Tutorials](TUTORIAL.md)

- [Install](#install) · [Sound pack](#sound-pack) · [Build and play](#build-and-play) · [Remap input](#remap-input)
- [Controls](#tabs-and-controls) · [Undo](#undo-and-redo) · [Metronome](#metronome) · [VIEW](#view) · [Grid](#grid-controls)
- [Instruments](#edit-an-instrument) · [My Sounds](#my-sounds) · [Plucked strings, keys and percussion](#plucked-strings-keys-and-percussion) · [Llanos instruments](#llanos-instruments) · [Strum](#strum) · [Maracas](#maracas-map) · [Llanos percussion](#llanos-percussion) · [Winds and brass](#winds-and-brass) · [Bowed strings](#bowed-strings) · [Baroque keyboards](#baroque-keyboards)
- [Tools](#play-and-record-a-tool) · [DNA](#play-a-gene) · [Patterns](#write-a-pattern) · [Rhythm](#set-the-rhythm) · [Ratchets](#ratchets-and-step-conditions) · [Scenes](#arrange-a-song) · [Vary](#vary-a-song)
- [Scales](#choose-a-scale) · [Tuning](#choose-a-tuning) · [Chords](#make-a-chord-progression) · [Arpeggiator](#arpeggiator)
- [Sticks](#sticks-and-the-same-with-buttons) · [FX and AMP](#master-effects) · [Resample](#perform-and-resample) · [MIDI out](#play-an-external-instrument)
- [Recording](#record-a-performance) · [Live looper](#live-audio-looper) · [LOOP](#play-a-recording-with-loop) · [SAMPLE](#sample) · [Auto-Sample](#sample-your-keyboard)
- [Transfer](#wi-fi-file-transfer) · [Export](#playback-and-offline-export) · [File formats](#file-formats) · [Song records](#songs) · [Credits](#code-and-credits)

Tumblefly is an eight-track synthesizer and tracker for Linux handhelds and desktop Linux.
Each track can play phrases, a rotating polygon (**Tumbler**), a Lorenz
attractor (**Butterfly**), orbiting planets (**Orrery**), coupled oscillators
(**Fireflies**), a cellular sequencer (**Life**), a phasing wave (**Pendulums**),
a chaotic **Double Pendulum**, ripples (**Rain**), a flock (**Swarm**),
Euclidean rhythms (**Rings**), accelerating rolls (**Bouncing Ball**),
a repeating or chaotic melody (**Logistic Map**), a row of cells that plays
notes or drums (**1D Automaton**), a plucked string (**Spring Chain**), a
wandering bob (**Magnet Pendulum**), cascading grains (**Sandpile**),
two chasing populations (**Predator-Prey**), replies to your playing
(**Markov Learner**), a recorded space battle ([**Battle**](#let-a-battle-play)), meshing wheels ([**Gears**](#build-a-clock-a-table-or-a-plant)), a self-playing table (**Pinball**), a branching phrase (**Growing Plant**), marbles that flip switches ([**Marble Run**](#drop-marbles-break-a-rack-strike-a-skin)), a break on a table (**Billiards**), waves on a drum (**Drum Skin**), a bolt that runs into the bar ([**Lightning**](#call-a-bolt-move-a-moon-feed-the-paths)), water under two moons (**Tides**), foragers that settle on a path (**Slime Paths**), garden tubes that knock ([**Bamboo Tube**](#fill-a-tube-watch-the-sea-wait-for-thunder)), waves on a beach (**Seashore**), a storm with a distance (**Thunderstorm**), a gene ([**DNA**](#play-a-gene)) or a continuous recording ([**Loop**](#play-a-recording-with-loop)). The startup song, made on the device,
plays two Butterflies over a Tumbler. The original demo **Prism Drift**
(`tests/fixtures/prism-drift.tfly`) is kept as the test and benchmark song. Chain and phrase numbers
are shared, so editing a repeated phrase changes every occurrence.

Each track has six lanes. The sequencer shares 32 sounding voices across the eight
tracks. When all 32 are busy, harmony parts give way first.
With only lead voices left, the engine takes a voice from the busiest tracks,
favoring older quiet notes and release tails. It protects each track’s newest note.
Keys and MIDI share six additional live voices. Each LOOP track has its own
player, so a busy arrangement cannot steal the recording’s voice.

## Install

Choose the ZIP for the firmware on your SD card. All three packages use
the same 64-bit ARM executable and require Linux, glibc and SDL2. Support
outside stock firmware is experimental. Back up the data folder before upgrading.

### Stock firmware

Extract **Tumblefly-TrimUI.zip** at the card root. Check for
`Apps/Tumblefly/launch.sh`, then open **Apps → Tumblefly**. The app folder
is also the data folder. Preserve your configured `buttons.cfg` when merging
an update. The stock launcher manages the CPU floor and mic gain.

### PortMaster

On a supported 64-bit system, install or update PortMaster first. Extract **tumblefly.zip** into the
firmware's ports folder. Keep `Tumblefly.sh` alongside the lowercase
`tumblefly/` directory. Refresh the ports list and start **Tumblefly**.
The app uses SDL input directly. No keyboard emulation or additional game
files are needed. The data folder is `tumblefly/data/`; the log is `tumblefly/log.txt`.

### NextUI

Extract **Tumblefly-NextUI.zip** at the card root, merging the Tools
directory. The archive supplies `Tools/tg5040/Tumblefly.pak/`, the platform folder for supported models. Open **Tools → Tumblefly**.
Data goes to `$USERDATA_PATH/Tumblefly/` when NextUI provides it, otherwise to
`data/` inside the pak.

On PortMaster and NextUI the launcher copies missing factory songs and
samples on startup. Both leave clock speed and mixer settings to the
firmware. The data folder holds songs, samples, instruments, sounds, exports,
local settings and any manual button map. NextUI writes `log.txt` there.
PortMaster writes its log beside the executable. On desktop the data
folder defaults to the executable directory. Set `TUMBLEFLY_DATA` to
choose a different one.

### First launch and display

Press **Start** to play. Tap **Menu** for pages or hold it for one second
to open **Quit?**. Press **A** to exit or **B** to stay.
A mapped controller uses Guide for Menu, with right stick click
or the left trigger as fallbacks. If button setup opens, follow the
prompts. See [Remap input](#remap-input) to correct a mapping.

Highlight **Menu → Display Size** and press **A** to cycle **AUTO → NORMAL → SMALL**.
The hint bar shows the setting. Press **B** to return. The choice is saved
as `ui_scale AUTO`, `ui_scale NORMAL` or `ui_scale SMALL` in `settings.cfg`.
AUTO uses SMALL when the output is under 600 pixels tall or under 768 pixels wide. A 720×720 panel has room for
720×540, so it gets SMALL like 640×480. A 1280×720 panel gets NORMAL with
side bars. See [Porting](PORTING.md) for the test procedure.

**SMALL PLAY** fits four tiles in two rows. With more than four tiles,
including ADD TRACK, the header shows **1/2** or **2/2**. Move **right**
past the right edge or **down** past the bottom of page one to reach
page two. Move **left** or **up** past the corresponding edge to return.
If the destination row is short, the cursor lands on the last available
tile. Up from the top row of page one opens live scenes.
All enabled tracks keep playing, recording and
exporting across pages. Tap **L/R** to change tabs or hold for effects.

### Hardware compressor

On a Brick Pro with the stock compressor configured, open **Menu → System → HW Compressor**.
Press **A** to switch between **DEVICE** (the default, the firmware's own sound) and **OFF**.
The hint bar shows the choice. It takes effect immediately and saves across songs in
`settings.cfg` as `hw_compressor off` or `hw_compressor device`.

**DEVICE or OFF?** The stock firmware compresses the speaker and headphone output,
which makes lines sound punchier on the Brick. **DEVICE** keeps that sound. With **OFF**,
the dynamics you hear on the Brick match your WAV exports, which helps when you check a
mix. Neither choice changes your song’s mix settings or the exported audio.

## Sound pack

**Tumblefly-SoundPack-CC0.zip** adds 24 optional presets. Quit the app,
extract the ZIP beside the `tumblefly` executable and restart. Check for
`00.wav` through `4A.wav` inside the following folder.

| Installation | Folder after extraction |
| --- | --- |
| Stock firmware | `Apps/Tumblefly/soundpack/` |
| NextUI | `Tools/tg5040/Tumblefly.pak/soundpack/` |
| PortMaster | `ports/tumblefly/soundpack/` in the firmware's ports tree |
| Desktop build | `build/desktop/soundpack/` |

The app reads the entire pack at launch, using about 37 MiB of extra memory.
Keep it beside the executable even if your songs live in a separate data
folder. The pack has its own read-only bank. Factory slots 00–01 and all
62 recording slots stay available. You can remove the `soundpack/` folder
while the app is closed.

On PLAY press **Select + right**, then **A** on Preset. Use left/right for categories
and up/down for sounds. Look for **PACK** in the list and press **A** to
load a sound or **B** to cancel. Try the following groups.

| Category | Sampled sounds |
| --- | --- |
| Strings | String section, solo violin and cello |
| Brass | French horn, trumpet, trombone and brass section |
| Lead | Flute, clarinet and oboe |
| Keys and Pluck | Upright piano, concert harp and clean electric guitar |
| Mallet | Marimba, xylophone and tubular bells |
| Bass | Lately Bass |
| Texture | Rainfall and strong wind |
| Kit Live | Acoustic kick, snare, hat, low tom and crash, one patch per hit |

Each melodic patch uses four recordings. In SOUND → All Settings you can edit root notes,
splits, loop points and tone. The slot assignments and zone count stay fixed.
Choosing another engine detaches the pack sound. Kit hits and textures start
with pitch tracking off. Hold Rainfall and Strong wind for several
seconds to hear the swell in each recording.

**CC0 PACK MISSING** means a song or scene references a pack sound and the
installation is absent or incomplete. Triangle tones stand in for the samples,
including in exports. Saving keeps the references. Install the full ZIP and
restart to recover the sampled performance. Older versions discard those
references on save.

The [credits](../CREDITS-SOUNDPACK.md) list the recordings, authors and CC0
dedications. The [manifest](../tools/soundpack.json) pins each source by URL
and SHA-256. To build the ZIP locally with Python 3, curl, 7z and FFmpeg,
run `make soundpack`. The first run downloads the sources to
`build/soundpack-cache/`. Later runs verify the cache before use.
`make soundpack-test` also rebuilds offline and checks the archive hash and
WAVs. Listen to individual previews under `build/soundpack-preview/`.

## Build and play

Run these commands from the checkout. Docker supplies both compiler environments and SDL2 headers.
The engine tests need a Linux C11 compiler, Make, pthreads, libm and Python 3.

```sh
make test
make sanitize
./build.sh desktop
build/desktop/tumblefly --joystick
```

Press **Start** to play. Tap **Menu** for pages, songs, export,
[Wi-Fi file transfer](#wi-fi-file-transfer), button and stick setup and display size. Hold Menu for one second to ask to quit.
The x86-64 build uses the host SDL2 runtime. Use `--joystick` to enable joystick input on desktop.
The handheld build enables it by default.

```sh
./build.sh
```

The aarch64 app folder is `build/Tumblefly/`. It contains the executable, launcher, configuration,
samples and songs. The launcher writes `log.txt`. Both build modes create missing Docker images
automatically. To refresh the images after changing the recipes, run

```sh
docker build -t tumblefly-toolchain docker/
docker build -t tumblefly-desktop -f docker/Dockerfile.desktop docker/
```

Rebuilding refreshes the shipped configuration, 26 songs and two samples. Keep custom bindings in
`app/buttons.cfg` and use other sample slots for your own material. Numbered songs, autosave and [My Sounds](#my-sounds)
survive rebuilds. To exercise the editor and capture test screens in `build/`, run

```sh
make ui-test
make sanitize-ui
```

Both use dummy SDL drivers. The second command also runs ASan and UBSan.
After `./build.sh` and `make ui-test`, run `make packages` with Python 3,
ShellCheck and binutils to assemble and test all three ZIPs in `build/`.

## Undo and redo

**Hold Menu and tap Left to undo or Right to redo** on any tab.
Release Menu after the
shortcut. In the menu, highlight **Undo** or **Redo** under **Tools** to see
the edit in the hint bar. **Empty** means there is no step in that direction.
Using the shortcut in a picker closes it and cancels the preview.

Up to **100 edits** travel with the open song across tabs.
Very large changes can drop older edits sooner to keep history within 64 MiB plus the current song.
Hold a direction or turn the right stick for one step. Release the direction
or centre the stick to finish. A new edit after undo replaces the redo
steps. Saving keeps history in memory. Loading a song, starting a new one
or quitting clears it. Song files and autosaves contain only the current
version of the music.

This includes Tracker links and notes, completed takes, sounds, track
changes, sample assignments, FX and recorded moves, rhythm, key, tuning,
chords, arpeggiators, MIDI routes, export settings and the entire
arrangement. Even **Clear Arrangement** can be undone. During playback,
ordinary edits keep the playhead moving. Restoring the order, scene timing,
Start row, exit, Lift or sound inheritance restarts the running song from the top.
Finish a note, tool or automation take before undoing. Finish a live
loop take or tape capture before restoring an edit that restarts playback.

Live gestures, ordinary mutes outside scenes, device preferences and
library file operations stay separate. **A on SAMPLE → EDIT → Undo** returns
to the original WAV. Use **Undo Last Layer** and **Redo Layer** in the
[looper](#live-audio-looper) for temporary audio layers.

## Metronome

**Hold Menu and tap Up** on any tab to switch the click on or off.
**Hold Menu + Up together for 200 ms** to open metronome settings
directly. The click stays as it was. **B** returns to the previous screen.
The metronome icon in the header means it’s on. **Menu + Down** taps
the tempo, as does **X** on the SONG tempo row. Tap quarter notes.
The message above the hints shows the BPM calculated from the last 2–8 taps, limited to
40–300. A gap over two seconds starts a new set.

You can also open **SONG → Rhythm → Metronome** with **A**. Rhythm is also
the last row of TOOL. Use up/down to select, left/right to adjust and
**Select + B** to reset. The switch stays with the song or scene.
The other settings apply across songs and save to `settings.cfg`.

- **Click Level** runs from 0% (silent) to 100%. **A** adds ten points.
  The default **50% Beep** matches the original click. Sound also offers
  **Wood** and **Hat**. Beat one is highest, followed by group starts.
- **Practice Click** keeps the metronome running at the song tempo and
  meter while stopped. Turn both switches on to practise without the song.
- **Count-in** gives one or two bars before Start, Jam REC or a note take.
  It sounds even with Metronome off. The header counts beats remaining.
  **B** or **Start** cancels. Playback and recording wait for the next
  downbeat. A counted take restarts a playing song from its start position.
  Jam REC from stopped leaves the song stopped for a live performance.
- **Click in Recordings** includes the click in Jam WAVs. Leave it off
  to hear the beat while recording just the music. Use headphones to
  prevent a microphone picking up the speakers. Resampling, offline WAVs
  and stems always omit the click.

Practice Click, Count-in and Click in Recordings start off. SAMPLE’s
input count and Auto-Sample timing are separate.

## Tabs and controls

Tumblefly opens on **PLAY**. A **tool** makes the notes. A **sound** is
what the track plays. The **engine** is the synth type inside a sound.
For example, Tumbler can play Oak Pluck using the Pluck engine.
A **preset** is a ready-made sound. **Instrument** on a tracker step
selects a numbered sound in the song. Compact tiles shorten some tool
names. For example, Double means Double Pendulum, Pred-Prey means
Predator-Prey, Marbles means Marble Run, Slime means Slime Paths, Bamboo
means Bamboo Tube and Thunder means Thunderstorm. The TOOL title and picker show the full names.

| Tab | What you can do |
| --- | --- |
| PLAY | Select a track, mute, play live effects or pick a tool with X. |
| SOUND | Choose a preset, change volume, tone, space and echo, save a sound or edit [all engine settings](#edit-an-instrument). |
| TOOL | Choose what makes notes and edit its controls, harmony, [arpeggiator](#arpeggiator) and rhythm. |
| SAMPLE | [Record, browse, edit and assign audio](#sample). |
| SONG | Set tempo, key, scale, chords, pump, compressor, rhythm, swing, MIDI OUT and Vary. |
| ARRANGE | [Capture scenes and order blocks](#arrange-a-song). |
| SEQUENCE | [Link chains](#write-a-pattern) in the grid, one column per track. |
| CHAIN | Link phrases in the selected chain. |
| PHRASE | Edit notes, instruments, effects, lanes and [step conditions](#ratchets-and-step-conditions). |
| MODS | Route tool signals and LFOs to track controls. |
| FX | Edit [master effects](#master-effects), perform and resample. |
| VIEW | [Watch the music](#view) in EQ, Waterfall, Scope or Orbit. |

Tap **L / R** for adjacent tabs in either layout, including on
PLAY and ARRANGE. Tabs wrap both ways. **L** on PLAY goes straight to
VIEW and **R** on VIEW returns to PLAY. **Select + left/right** also changes tabs except on
FX, where it jumps between effect groups. The strip
scrolls with the selection. Arrows mark more tabs. **Menu → Pages** jumps
directly to a tab. Scroll down past FX for VIEW.

**Hold either L or R and press up/down** for larger jumps. Keep the
shoulder held for successive jumps. Releasing it leaves the tab in place.

| Tab | Up/down with a shoulder held |
| --- | --- |
| SOUND | Move nine rows, stopping at All Settings when crossing the divider. |
| TOOL | Move a page of controls, 17 rows on NORMAL or 13 on SMALL. |
| SONG | Move four rows in the nine-row list. |
| FX | Jump to the previous or next effect group, wrapping at the ends. |

**Colour guide.** Mint marks the cursor and selected items, including
muted tracks and picker tiles. Gold marks warnings and live state such
as REC, STEER and playback position. Blue marks secondary text and the
second hint row. Track colours identify tracks. In the tool picker the
coloured tag on each tile names its group. The header lists the groups
on the visible page.

Below the tabs, the transport and BPM stay in place beside the metronome,
Wi-Fi and CPU indicators. One badge shows the first active item in this order.

1. **REC** for a jam, tool, tape or input recording
2. **NOTES REC** and the armed track
3. **FILL** while held
4. **LOOP** with playback position or deck state
5. The kind of count-in and its remaining beats

The transport also counts down during a count-in, even if another badge
is active. The next line shows the scene and chord. A queued scene takes
the chord's place until the jump.

Scrollbars show your position in longer lists. In the preset picker, use
left/right for categories and up/down for sounds. **OPEN** leads to more
choices. In a confirmation box, press **A** for yes or **B** for no.
Short messages such as **UNDO PRESET T1** and **SAVED TO SCENE A** appear
above the two button hints and clear automatically.

Press **A** to open or edit. On grids hold **A** and use the D-pad.
**B** closes the current editor or returns to PLAY. Hold **A** and tap
**B**, or press **Select + B**, to clear or reset a field where indicated.
The two hint rows show the most used actions in button order.
**Y** opens help for the tab. Press left/right for **More Controls**
and again to return. Press **B** or **Y** to close help.
In Keys, **Menu + Y** opens help so all eight pads can play notes.
While holding X on FX, B and Y play effects.

Tap **Menu** and use up/down for items, left/right for columns, **A** to
choose and **B** to close. **File** holds Load Song, Save Song, New Song,
[Export](#export-a-song-or-score-a-video) and Transfer. **Record** holds
Rec Jam WAV, Record Notes, Undo Note Take and Keys. **Tools** holds Looper,
Moves, Randomise, Remove Track, Undo and Redo. **System** holds Button
Setup, Display Size, [HW Compressor](#hardware-compressor) when available, Captions and Quit. Hold **Menu** or **Select + Start** for one
second to open the same quit prompt. **A** exits and **B** cancels.
Older interface mode preferences in `settings.cfg` are ignored.

| PLAY | Action |
| --- | --- |
| D-pad | Move between tiles and across SMALL pages. Up from the first row opens [Scene](#arrange-a-song). |
| A | Toggle mute (saved to the current scene in an arrangement), or activate ADD TRACK |
| X | Open the tool picker for this track |
| Y | Open PLAY help |
| Start | Play from the top or stop |
| Menu + left / right | [Undo / redo a song edit](#undo-and-redo) |
| Menu + up / down | [Toggle metronome / tap tempo](#metronome) |
| Hold Menu + up | Open metronome settings |
| Menu + A | Hold for [Fill](#ratchets-and-step-conditions). Release either button to end it. |
| Menu + Start | Start or finish a jam WAV |
| Menu + X / Y | Change stick mode or open Moves on PLAY or VIEW |
| Menu + L / R | Use the D-pad as the left or right stick on PLAY or VIEW |
| Hold L | Repeat. Left, up, right and down select 1/4, 1/8, 1/16 and 1/32 |
| Hold R | Sweep with the stick or left/right. Up/down resets the D-pad offset |
| Hold B | Tape stop |
| Hold Select | Delay throw |
| Menu → Randomise | Reroll the seed and vary populated, enabled tracks in the same key |
| Menu → Remove Track | A confirms removal, B cancels |

See [Sticks (and the same with buttons)](#sticks-and-the-same-with-buttons) for per-track pads, steering and recorded moves.

**Select + Y** opens [Vary one part](#vary-one-part) on a selected track.

**Choose a tool.** Press **X** on a track. The picker opens on the
current tool, marked **NOW**. **L / R** switch pages, keeping the same
tile position where possible. Left/right walk through the rows in order.
Up/down stay in the same column. Both wrap across pages and skip empty
spaces. Only the highlighted tile moves. Press **A** to keep it or
**B / Menu** to cancel. Opening the picker releases held performance effects.

| Page and groups | Top row | Bottom row |
| --- | --- | --- |
| 1/5 · Write, Chaos, Physics | Tracker, Butterfly, Double Pendulum, Tumbler | Pendulums, Logistic Map, Bouncing Ball, Loop |
| 2/5 · Texture, Rhythm | Rain, Swarm, Life, 1D Automaton | Orrery, Rings, Fireflies, Sandpile |
| 3/5 · Physics, Write, Rhythm, Texture | Spring Chain, Magnet Pendulum, Predator-Prey, Pinball | Markov Learner, Battle, Gears, Growing Plant |
| 4/5 · Physics, Rhythm, Texture, Weather | Billiards, Drum Skin, Marble Run, Lightning | Tides, Slime Paths, Bamboo Tube, Seashore |
| 5/5 · Weather, Write | Thunderstorm, DNA | |

**X** toggles **PREVIEW ON / OFF**. Preview starts on and the app remembers
your choice in `settings.cfg`. During playback, hear the highlighted tool
in the song key through the track’s assigned instrument. Tracker plays its
linked notes and can be silent on an empty track. Mute, solo and track
on/off still apply. When stopped you can browse silently or press **Start**
to play. **REC includes tool previews**, even if you cancel.

With preview off, the song keeps playing unchanged until you pick. With
preview on, the original tool continues in sync in the background.
Cancel fades back to it. Shared delay and room tails can linger. Every track
keeps all its tool settings in the song, including inactive tools.

**Add or restore a track.** PLAY shows enabled tracks in numerical order.
On the startup song move right three times from T1 on NORMAL, or down
and right on SMALL, to **ADD TRACK** and press **A** for T4. The tile
always brings back the lowest disabled number.
To reach the fifth tile, move down once from the first tile on NORMAL
or twice on SMALL. At eight tracks the add tile disappears. New slots start as
empty Trackers. The tool picker opens immediately. Cancelling leaves the
new or restored track enabled with its starting tool. On PLAY, use
**Select + right** for SOUND or record notes with Keys. Press **B** in SOUND to return to PLAY.

**Remove a track.** Highlight its tile and choose **Menu → Remove Track**.
**A** confirms and **B** goes back. The tool picker contains only tools.
Removal keeps notes, links, sounds and tool settings. It stops the
track's voices and simulation, and takes the track out of playback and
export. Adding it during playback restarts it on the next sixteenth,
except for LOOP which uses its Join setting.
At least one track must stay enabled. A muted track stays in sync and
appears grey with no animation or meter.

Randomise skips disabled tracks and empty Tracker tiles. It changes melodic
presets and varies the room send slightly on Sample, Granular, Drum, Membrane, Noise and kit Tracker tracks
to preserve percussion. On Orrery through Rings it also varies the tool controls.
On the [three Models tracks](#explore-the-new-tools) it varies the bounce,
the map's range and movement, or the rule, row width and note count.
On Forces it changes the string and its plucks, the magnetic field and
release interval, or the grid, grain drops and burst size.
On Dialogue it changes population rates, balance, cycle and noise, plus
Markov order, temperature and density. It keeps the learned notes and mode.
On Battle it changes pitch source, range, grid, gap and length. The kinds a
track hears stay, and so does a track that plays the root. On Gears it changes
teeth and notes, on Pinball the table, its bumpers and the ball, and on Growing Plant
the seedling, rule and intervals. On Marble Run it changes switches, rows, chutes and
intervals, on Billiards the break, its set up, balls and power, and on Drum Skin the
markers, the place of the strikes and the ring. On Lightning it changes the sky, steps,
branches, shape, range and flicker, on Tides the pull and place of moon 2, the marks,
intervals and wind, and on Slime Paths the places, spots, foragers, trail and intervals.
On Bamboo Tube it changes the tubes, their sizes, the spread and how much runs into the
next, on Seashore the weather, size, sets, wind and range, and on Thunderstorm the sky,
steps, rain and range. None of the twelve changes its grid. A skin keeps its striker, a cloud
its charging time, the moons their rounds and a storm its way. Sound switches, levels and
the kind of knock or thunder stay too.
On DNA, Vary changes Range and Mutation.
Drawn Life grids and custom Rain layouts stay in the song.

The CPU meter on each tab shows the smoothed percentage of
each audio buffer spent in the output callback. Gold starts at 75% and
red at 100%. Every ten seconds, P95 shows the callback time in milliseconds
that 95% of buffers met or beat. A jam with dropped buffers shows the drop
count in that space. A 256-frame buffer at 48 kHz allows
5.33 ms. The log gives p50, p95, maximum, missed deadlines and skipped
timing measurements for each window. The exit line reports the total
missed deadlines and longest callback.

A shoulder hold takes 200 ms on PLAY. A direction with the shoulder down
engages the effect immediately. Hold through a sixteenth boundary, longer
for repeat to capture a slice. Release to return to the running song.

**SOUND** uses up/down to select a control and left/right to change it.
Press **A** on Preset or
Category to browse the [built-in sounds](../README.md#instruments) and any installed
[pack sounds](#sound-pack). Left/right moves between
groups, up/down highlights a sound, **A** loads it and **B** cancels.
Each entry shows its engine and filter. On SOUND itself, left/right on
Category loads the first sound in a group and left/right on Preset steps
through that group. Recordings joins this quick cycle when slots 02–3F
contain takes. [My Sounds](#my-sounds) appears after your first save.
LOOP keeps its own sample picker.

The groups are Bass, Lead, Pad, Keys, Pluck, Mallet, Drums, FX, Strings,
Choir, Brass, Texture, Baroque, Winds, Kit 808, Kit Room, Kit Lo-fi, Kit Glitch and
**Kit Rock**. The first five sounds in each kit are kick, snare, hat, tom
and accent. Move left/right between kits to keep one of those five parts
highlighted. Load one part at a time. To build a multi-instrument pattern,
choose the patch for each drum step on PHRASE. Try C4 as the starting pitch.

Left/right on **Tone** sets cutoff. Press **A** there to change filter
type and resonance. Ensemble, Voice, Pipe, Membrane, Analog and Chip
also expose their engine controls here. Use up/down for rows and left/right to edit. **B** returns with
your changes. Volume, Space and Echo stay on SOUND. Scroll past
**Save As My Sound** to **All Settings** for every parameter of the engine,
including Grain Ms, Density, Position and Spray for Granular.

**TOOL** holds the controls for making notes. Choose the track with
left/right and a row with up/down. Hold **A** and use the D-pad to edit.
Tumbler has Balls, Spin and Gravity. Butterfly has Chaos, Speed and Density.
Press **A** on [Arpeggiator](#arpeggiator) for patterns. On Fireflies
press **X** to scatter their phases. On Life, changing density starts a
fresh random or mirrored grid.

Preset and tone affect the main instrument on a Tracker track, leaving other kit voices alone.
Filter type changes crossfade on held notes. Other patch edits take effect on the next note. B returns to PLAY.

| TOOL | Example TOOL controls | X on TOOL |
| --- | --- | --- |
| Tracker | Phrase Lock, instrument | Preview |
| Tumbler | Balls, Spin, Gravity | Preview |
| Butterfly | Chaos, Speed, Density | Preview |
| Orrery | Planets, Pickups, Swing | Preview |
| Fireflies | Coupling, Spread | Scatter phases |
| Life | Rule, Density, Max Notes | Draw cells |
| Pendulums | Count, Cycle, Spread | |
| Double | Start Degrees, Arm Ratio, Notes / Sec | Kick during playback |
| Rain | Drops / Sec, Ripple Speed, Stones | Edit the pond |
| Swarm | Boids, Cohesion, Speed | |
| Rings | Edit Ring, Hits, Probability | Confirm next pattern on the selected ring |
| Bouncing Ball | Balls, Restitution, Drop Height | |
| Logistic Map | R, Rate, Octaves | |
| 1D Automaton | Rule, Rate, Max Notes | Next rule preset, or save the current row on Seed |
| Spring Chain | Masses, Tension, Pluck Rate | |
| Magnet Pendulum | Magnets, Strength, Friction | |
| Sandpile | Grid, Drop Rate, Max Notes | |
| Predator-Prey | Birth Rate, Cycle, Prey Balance | |
| Markov Learner | Mode, Temperature, Density | Confirm clearing learned notes |
| Battle | Pitch, Grid, Gap | Next group of events to hear |
| Gears | Wheels, One Tooth, Meeting Accent | Next set of teeth |
| Pinball | Bumpers, Bumper Kick, Skill | Next table |
| Growing Plant | Rule, Grows In, Turn | New seedling |
| Marble Run | Rows, Chutes, Spread | Next setting of the switches |
| Billiards | Balls, Power, Roll | Next break |
| Drum Skin | Crosses In, Off Centre, Ring | Next places of the markers |
| Lightning | Charges In, Steps, Branches | Next sky with other bolts |
| Tides | Moon 1 Round, Moon 2 Round, Marks | Moon 2 moves a sixteenth of its round ahead |
| Slime Paths | Food Spots, Foragers, Follow Trail | Next places of the food |
| Bamboo Tube | Tubes, Fills In, Sizes Apart | Pours extra water into all tubes |
| Seashore | Weather, Wave Every, Wave Size | The next wave is a big one |
| Thunderstorm | Distance, Charges In, Rain | Calls a strike |
| DNA | DNA, Speed, Mutation | Mutate one letter. Select + X restores the sequence |
| Loop | Sample and [loop settings](#play-a-recording-with-loop) | Sample library |

Choose **Menu → Load Song** to try a showcase. The [song list](../README.md#songs)
includes every file, button count and whole-song length.
Tools plays Orrery, Fireflies and Life
over a Butterfly bass. Motion pairs Pendulums and Double with Rain, Swarm
and a three-ring bass line. Models puts Bouncing Ball on marimba, Logistic
Map on keys and 1D Automaton on a plucked sound for 12 bars in A minor
pentatonic. [Forces](../app/songs/forces.tfly) pairs a nine-mass Oak Pluck
with Sun Bell following minor chords and a seven-by-seven Marimba grid.
Try muting two tracks with **A** to hear the third on its own.
[Dialogue](../app/songs/dialogue.tfly) sets a high and low Oak Pluck chase
against Sun Bell improvising on a 32-note example. Try switching T2
to Learn+Play and playing a short phrase in Keys.
Save your current edits to a numbered slot first if you want to keep them.

**SONG** uses up/down to select a row and left/right to change a value.
Press **A** on Scale, Chords, Compressor, Rhythm, MIDI OUT or Vary to open
its editor. Set meter and swing in [Rhythm](#set-the-rhythm).

**Menu → Save Song** and **Menu → Load Song** let you pick a slot.
Press **A** to review, then **A** to confirm or **B** to cancel.
**Menu → New Song** asks before creating four bars of bass, bells, drums
and chords at your tempo, key and scale. Tracks 5–8 start disabled.
File operations are available through the menu.

<a id="bach-on-the-baroque-keyboards"></a>

### Baroque preludes

In **Menu → Load Song**, move right sixteen times from 16 for
[BACH](../app/songs/bach.tfly) or seventeen for [BACH WTC](../app/songs/bach-wtc.tfly).
Press **A** twice, then **Start**. Turn on **Captions** in the menu to
follow the changes of register. Both songs use Werckmeister III with A4
at 415 Hz. They need no sound pack. Save your edits to a numbered slot.

* **BACH** plays the A minor Prélude from English Suite No. 2, BWV 807.
  Listen for the octave choir when the opening comes back at H. The
  movement ends at K. L is a separate four-bar clavichord comparison.
* **BACH WTC** plays just the D minor Prelude from Book II, BWV 875.
  Follow the runs between T1 and T2 in SEQUENCE. Open the corresponding
  chain and phrase to see the separate lines and held notes.

See [the score credits](../CREDITS) and [the playing guide](#baroque-keyboards).

### Bright Calls

Open **Menu → Load Song**. Move right eighteen times from slot 16, one
past BACH WTC. Load [BRIGHT CALLS](../app/songs/bright-calls.tfly) with
**A** twice. Turn on captions and press **Start**. Leave two seconds
for the pickup. Both nine-bar scenes play the opening of Brandenburg
Concerto No. 2 in F, through the first tutti cadence. The tempo is 104,
with A4 at 415 Hz in Vallotti, reference C.

T1–3 play natural trumpet, recorder and oboe. T4 is the solo violin,
T5 has two violin parts, T6 viola and T7 cello with violone below.
Solo T8 to compare the 8′ keyboard with the longer Theorbo bass.
The second registration is an editorial substitution. Each scene has
its own sound bank. The two sequence rows share all eight chains, so
editing a phrase changes both performances.

### Winter

Choose **Menu → Load Song**, go **Right** nineteen times from 16 and press
**A** twice. Turn on **Captions**, press **Start** and tap **L** from
PLAY to follow the concerto in VIEW. Save a numbered copy before editing.
All three movements share Vallotti, reference C, A4 at 415 Hz.

| Movement | ARRANGE scenes and printed bars | SEQUENCE rows | Tempo |
| --- | --- | --- | --- |
| I · Allegro non molto | A 1–16, B 17–32, C 33–47, D 48–63 | 00–03 | 76 |
| II · Largo | E 1–10, F 11–18 | 04–05 | 40 |
| III · Allegro | G 1–20, H 21–47, I 48–60, J 61–72, K 73–88, L 89–100 | 06, 07–08, 09, 0A, 0B, 0C | 156 |
| III · Lento | M 101–119 | 0D | 92 |
| III · Allegro | N 120–136, O 137–153 | 0E–0F | 156 |

Cue a letter in ARRANGE. Each scene recalls its sounds and uses Cut.
The last scene ends with Stop. H spans two rows so the bass can hold C
without a second attack. A printed 3/8 bar in III occupies one 3/4 bar
at twice the quarter tempo. Each printed eighth gets one tracker beat.
In K, look for triplets eight ticks apart.

Open a phrase to see how the instrument column changes the stroke.

* T1 plays Solo Violin in the centre. Follow slot 08 for the bridge
  bite, 07 for linked notes and 09 for short spiccato. In C and D the
  double stops use two lane pairs. In E and F the Bright motion in MODS
  brings in vibrato as the pressure rises.
* T2 and T3 are the two violin sections. In E and F they play different
  pizzicato rain patterns in slots 0A and 0B. T4 sustains the viola
  underneath. Slots 0D–0F give these three parts short bouncing bows
  and 11–13 move them towards the bridge.
* T5 carries the cello. Listen for the violone an octave below on lane 2
  in the storm. It rests throughout the Largo. T6 doubles the cello on
  Gedackt 8′. The organ adds two upper notes in selected passages and
  plays just the written bass at *tasto solo*. Try muting T5 to hear
  where the right hand comes in. T7 and T8 are free.

See the [edition and editorial notes](../CREDITS).

### Kellner Fantasia

From slot 16 in **Menu → Load Song**, go **Right** twenty times, then
press **A** twice and **Start**. With Captions on, tap **L** for VIEW.
[Kellner’s Fantasia in D](../app/songs/kellner.tfly) uses two tracks for
one lute. In PHRASE, each lane follows one course. Try shortening a GAT
on T1 to hear how an open string can carry on under the next note.
Save edits to a numbered slot.

| Scene | Printed bars | SEQUENCE rows | What to follow |
| --- | --- | --- | --- |
| A | 1–11 | 00 | Allegro at 96. Low D starts the climb. |
| B | 12–17 | 01 | Three half notes per bar. Each gets one tracker beat at 82. |
| C | 18–24 | 02 | Adagio at 52. The thumb leads some of the chords. |
| D | 25–39 | 03–04 | Arioso at 58. Two bars at 116 give each thirty-second its own step. |
| E | 40–50 | 05 | Vivace at 112. Listen for D on two courses at once near the end. |

T1 plays Archlute on courses 1–6, high to low F4 D4 A3 F3 D3 A2.
T2 plays Theorbo on courses 7–10, G2 F♯2 E2 D2. The upper strings
keep D minor tuning. The low F♯ and stopped notes give the major harmony.
The same fret crosses several courses, so this arrangement uses equal
semitones on all of them, with A4 at 415 Hz. Compare **Ring** and
**Release** on the two sounds. [Source and transcription](../CREDITS)

### Le Vertigo

In **Menu → Load Song**, go **Right** twenty-one times from 16 or **Left**
sixteen times from DEMO. Choose LE VERTIGO and press **A** twice, then
**Start**. Turn on **Menu → System → Captions** and tap **L** from PLAY
to follow the stops in VIEW. Save edits to a numbered slot.

T1 plays the right hand and T2 the left. Try muting T1 in F to hear
the left hand alternate a chord with a single note. In PHRASE look
for offsets that put two attacks in one sixteenth. The short notes in
the trills and turns are ordinary tracker notes.

| ARRANGE | Printed bars | What to follow |
| --- | --- | --- |
| A B C | 1–25 | The rising scale, then the slow descent on one 8′ |
| D E | 26–33 twice | Double 8′ chords and their written repeat |
| F G H | 34–66 | Running sequences, a Lute interlude, then octave jumps |
| I J K | 67–94 | Alternating bass, short calls and the highest run |
| L M | 95–106 | Muted replies and the drive back to the refrain |
| N O C D P | 1–33 with the repeat | Four softer bars, then the return and the final 8′+4′ |

Each letter recalls its own sounds and one SEQUENCE row, 00 through
0F. C and D recur, so editing either changes both passes. Compare
**SOUND → All Settings → Register** in D and P. **SONG → Scale**
shows Vallotti, reference C, A4 at 415 Hz. The [1746 edition](../CREDITS)
titles this piece *Le Vertigo*.

### Rameau Prelude

Open **Menu → Load Song**, go **Right** twenty-two times from 16 or **Left**
fifteen times from DEMO, and press **A** twice. Start playback with
**Start**. Switch on **Menu → System → Captions** and tap **L** from
PLAY for both lines. Save a numbered copy to edit.

Rameau starts his 1706 A minor Prélude without bar lines. Try following
the first chord on **PHRASE**. T2 sounds the two As, then T1 adds E,
A and C. The notes overlap because the first keys stay down. When the
bass starts to run, the upper hand holds still.

| ARRANGE | SEQUENCE | Where to listen |
| --- | --- | --- |
| A | 00 | Free opening on two 8′ choirs. The 13 tracker bars only store time. |
| B | 01 | Last free chord, then printed bars 1–8 from tracker bar 2. The bass As ring through the first two measured bars. |
| C | 02 | Bars 9–18. Follow the running bass on T2 and the high answer on T1. |
| D | 03 | Bars 19–27. T2 runs again under long treble notes. Seven keys close the piece together. |

The opening follows the French practice of letting the harmony ring
under shorter figures. I read the arcs over broken chords as indications
to hold keys and the beamed notes as quicker gestures. The spacing,
pauses and exact releases are editorial. In A each tick is 25 ms.
Compare **Offset** and **GATE** across the six lanes of each track.
The 100 BPM display supplies a clock for these choices. The printed
12/8 uses four groups of three eighths at quarter = 144, or 96 dotted
quarters per minute. The new attacks use a single 8′ for clarity.

Rameau’s ornament examples on page 12 guide the lower turns (pincés),
prepared notes (ports de voix), trills starting above the note and
direction of chord spreads. The little descending approaches are
played as coulés. Auxiliary notes and timing are part of this reading.
In **SOUND**, slots 00–01 use two 8′ choirs, 02–03 one 8′ and 04–05
the same single stop with 5 dB less trim for the final chord.
**SONG → Scale** shows Vallotti at A415, reference C.

[First edition and scan](../CREDITS) · [Listening guide](reports/TF-M61-LISTEN.md)

### Bach Fugue

Choose **Menu → Load Song**, move **Right** twenty-three times from 16 and press
**A** twice. [BACH FUGUE](../app/songs/bach-fugue.tfly) plays the complete
Allegro fugue from Bach’s Toccata in E minor, BWV 914. Turn on
**Menu → System → Captions**, press **Start** and tap **L** on PLAY
to see both lines in VIEW. Tap **R** to return.

Listen for the first three notes, B–A–B, and the leap up an octave
a beat later. T2 in the centre introduces the subject, T1 on the
right answers in B minor and T3 on the left brings back E minor.
An episode develops a fragment between full entries. On PLAY press
**A** on T1 and T3 to keep the middle voice audible on its own.
Mute choices belong to the current scene. Listen again with all
three voices to hear the same line become accompaniment.

| Scene | Fugue bars | Harpsichord | Listening cue |
| --- | --- | --- | --- |
| A | 1–14 | 8′ | Three entrances, starting with T2 |
| B | 15–25 | 8′+8′ | Short B minor imitations and a varied bass entry |
| C | 26–30 | 8′ | T2 slips in halfway through the bar |
| D | 31–40 | 8′+8′ | T3 answers, then walks down |
| E | 41–48 | 8′+8′ | T1 answers high above the other two |
| F | 49–54 | 8′ | Wide leaps in two voices |
| G | 55–62 | 8′+4′ | T2 returns in the low register |
| H | 63–72 | 8′+4′ | T3 enters lower still, then E major closes the piece |

SEQUENCE rows 00–07 match A–H. Each link spans one 4/4 bar at 120 BPM.
On PLAY the panned outer voices show **PLUCK**, the engine name,
because their pan differs from the factory preset. All three voices
use the harpsichord registration shown above.
The extra lanes fill out chords and play thirty-seconds. Werckmeister III
at A415, reference C, gives the two principal keys different fifths.
The song needs the expanded phrase capacity. Save changes in a numbered
slot. [Entry times](reports/TF-M62-LISTEN.md) · [Score credits](../CREDITS)

### Horn Rondo

Choose **Menu → Load Song** and press **Right** twenty-four times from 16. Press **A**
twice and **Start**. Switch on Captions and tap **L** from PLAY for both lines.
The first five eighths leave room for the pickup. Each bar has two groups
of three eighths. At 168 BPM the dotted quarter moves at 112.

* T1 plays Natural Horn at sounding pitch. Written C5 sounds as E♭4.
  Compare open attacks in slot 00, covered notes in 07 and slurred
  continuations in 09. In All Settings, compare Bell and Bloom on 00 and 07.
* T2 carries the two tongued oboes and T3 the two answering horns.
  Listen to lanes 1 and 2 separately in the first tutti.
* T4 and T5 are the two violin sections, T6 the violas. T7 doubles
  the cello with Violone 16′ one octave below on lane 2. T8 is free.

Cue A, E, H or L in ARRANGE for the hunting call. Try I for E♭ minor,
J for the low horn calls and N for the coda. Each scene recalls its
sounds and uses Cut. End is Stop. The whole movement uses Young 1799
at A4 = 430 Hz. Save changes to a numbered slot. See [CREDITS](../CREDITS).

### Goldberg Var. 1

Choose **Menu → Load Song** and go **Right** twenty-five times from 16
or **Left** twelve times from DEMO. Press **A** twice and **Start**.
Enable **Captions** and tap **L** from PLAY to see the cues. The [song](../app/songs/goldberg-1.tfly)
contains just Variation 1 of Bach’s Goldberg Variations, BWV 988.

The two hands share a single Harpsichord 8′ registration. Solo T1 for
the right hand or T2 for the left. In bars 5–8 the left hand takes the
running sixteenths. In 13–14 the right hand jumps below it and back.
The tracks stay with the hands as they cross. The 3/4 pulse stays at
120 BPM in Werckmeister III, reference C, A4 at 415 Hz.

| ARRANGE | SEQUENCE | Printed bars | Listen for |
| --- | --- | --- | --- |
| A and B | 00 and 01 | 1–16 twice | The opening figure passes from T1 to T2 and back |
| C and D | 02 and 03 | 17–32 twice | Falling octaves, another exchange and the closing G |

Each pass has independent phrases. Compare bar 4 of C and D on T1.
The added C–B–C–B shake in D uses a second lane for the offbeat
thirty-seconds. To remove it, use row 02’s T1 chain in row 03.
The arrangement stops after D. Save edits to a numbered slot.

See the [edition notes](../CREDITS). Run `make goldberg-test` to check
the transcription against playback. After `./build.sh desktop`, run
`make goldberg-listen` for the master and both stems in `build/m65/`.

### Courante

Go **Right** twenty-six times from 16 or **Left** eleven times from DEMO
to **COURANTE**. Press **A** twice,
then **Start**. Tap **L** from PLAY with captions on to follow the voices.
ARRANGE A and B play bars 1–16, C and D play bars 17–32. Each scene starts
with the pickup, one sixteenth before the first downbeat. The short ending
keeps the next pickup in time. The tempo is 108 quarter notes per minute.

T1 plays the cello part an octave higher in D minor. Mute T2 to take out
the editorial basses. Both tracks use **SOUND → Pluck → 11-String Guitar**.
The five open basses are B♭1, C2, D2, E2 and F2 below G2, C3, F3, A3, D4
and G4. **Classical Guitar** uses the six-string range from E2 and has a
shorter release. These ranges are playing suggestions. Both presets accept
the whole keyboard. Course at zero makes every note a single string. Split
only changes pairing when you raise Course. To let an open note ring under
the next one, use a separate lane and extend GAT. Adjust Pick, Palm and
Ring under All Settings. [Sources and variants](../CREDITS)

### Zumba que zumba

Choose **Menu → Load Song** and move **Right** once from COURANTE or
**Left** ten times from DEMO. Press **A** twice, then **Start**. With
captions on, tap **L** from PLAY for the two-line cues. The [song](../app/songs/zumba.tfly)
stays in 3/4 at quarter = 210. Each SEQUENCE row plays this cycle once,
one chord per bar. The [written sources](../CREDITS) give the traditional
golpe. The tune, replies and accompaniment are original.

| Bars | 1st | 2nd | 3rd | 4th |
| --- | --- | --- | --- | --- |
| 1–4 | Dm | Dm | A7 | Dm |
| 5–8 | Dm | D7 | D7 | Gm |
| 9–12 | Gm | Gm | E7 | A |
| 13–16 | Gm | Dm | A7 | Dm |

In **A** count six eighths. In this por corrido pattern T2 plays Down,
Up, Stop down, Up, Down, Stop up. The [strum](#strum) spans 6 ms.
GAT 2 cuts the two stops short. The left [maraca](#maracas-map) on T3
marks 3 and 6. **B** adds T1 Arpa and T4 Bajo. Tap 1 and 5 with T4.
In **C** the runs climb and the right hand sweeps across the left accents.

In **D** solo T5 and compare two notes at Levels 40 and 95. The harder
pull brings out **Snap** under **SOUND → All Settings**. Use this Trim +4
copy in the low register. **E** pairs T1 with T6 Bandola over T2.
In **F** T5 returns at Snap 100. Leave the gap before the last downstroke.
[Scene times and stems](reports/TF-M67b-LISTEN.md)

The next three load-only songs loop, with T1 ready for a melody.
**SEIS DERECHO** plays D G A7 A7 at 180 with stops on 1 and 4 and bass
on 3 and 5. **GABAN** plays Dm Dm A7 A7 at 156. **ZUMBA START** plays
the table above at 210. Both minor starters use por corrido. Save to a
numbered slot to keep your changes. [Start a joropo](TUTORIAL.md#start-a-joropo)

### KIT DEMO

From 16 press **Right** fifteen times, then **A** twice and **Start**.
[KIT DEMO](../app/songs/kit-demo.tfly) needs no sound pack. Scenes A–G
play the feet, two snares, toms, hats, rides, crashes and effects.
H–K pair four Pluck sounds with their amps. L repeats two bars of the
full kit and band four times at 220 BPM. **M** plays four bars of rock
in 4/4 at 120 BPM. **N** gives Crunch, Classic Lead, Clean Chime,
Power Chord and Bass Grit two bars each, then stops. Use ARRANGE to
start at a particular group. Save edits to a numbered slot.

The eight pads on each kit track trigger C4. T1 has both feet, Dry 13,
Octoban, three splashes and Stack. T2 has Alloy 14, six toms from
high to low and Dry 13. T3 has shut, open, X-hat, dark and ping rides
(bow then bell), then china. T8 has the six crashes, china and stack.
See the [metal listening guide](reports/TF-M52a-LISTEN.md) for comparisons.

**Kit Rock** in M keeps the same pad positions. T1 uses Natural Kick on
both feet. T2 starts with Rock Snare and six warmer, longer toms (Rock
8, 10, 12, 14, 16 and 18). T3 has Rock Pedal and Rock Open on pads 1–2
in choke group 1, with Bright Ride on pad 4. T8 starts with Bright Crash
1 and 2. T4 plays Bass Grit, T5 Crunch and T6 Classic Lead. See the
[rock listening guide](reports/TF-M53-LISTEN.md) for the solo cues.

### Tutorial song

Open **Menu → Load Song**, choose **TUTORIAL** (just after slot 16),
press **A** twice and **Start**. [Slip Angle](../app/songs/tutorial.tfly)
builds a techno track from eight parts in just under three minutes.
One more **Right** in the load list selects **TUTORIAL 2**.
[Low Water](../app/songs/tutorial2.tfly) is a slower, more spacious dub
techno track. [Tutorial 2.0](TUTORIAL.md#tutorial-20) walks you
through mixing, comparing the break and drop on VIEW and adding a
live snare fill with **Menu + A** in J.

Press **Right** three times from 16 for **TUTORIAL 3**.
[Rime Meridian](../app/songs/tutorial3.tfly) opens with a clean guitar
in 7/8 and builds to a 228 BPM blast with choir and brass. The
[Tutorial 3 walkthrough](TUTORIAL.md#tutorial-3) follows the melody
through the meter changes, compares the guitar amps and shows how to
vary just the first bar of the riff.

Press **Right** four times from 16 for **TUTORIAL 4**.
[Slip Angle Wide](../app/songs/tutorial4.tfly) is Slip Angle with a
stereo mix: the same notes, scenes, tips and master, with the hats,
keys, answer lead, bow and snaps placed left and right around a centred
kick and bass. Listen on headphones and switch between TUTORIAL and
TUTORIAL 4, or open SOUND on a track to see its Pan. Summed to mono it
loses almost nothing, so it still sounds full on the Brick's speaker.
All four lessons work without the optional sound pack.

Press **Right** five times from 16 for **BATTLE**.
[Proving Ground](../app/songs/battle.tfly) is a minute of music played by an
invented match. T1 takes the big blasts, T2 the fire, T3 the missiles and T4
the hits on a station. The pad, bass and kit are ordinary Tracker parts. See
[Let a battle play](#let-a-battle-play).

Press **Right** six times from 16 for **MACHINES**.
[Greenhouse Clock](../app/songs/machines.tfly) runs for 40 bars. T1 is a train of
four wheels on marimba, T2 a second train that plays a kit, T3 a pinball table and
T4 a fern that grows for eight bars. The pad and bass are ordinary Tracker parts. See
[Build a clock, a table or a plant](#build-a-clock-a-table-or-a-plant).

Press **Right** seven times from 16 for **GAMES**.
[Back Room](../app/songs/games.tfly) runs for 40 bars. T1 is a marble run on marimba,
T3 a billiard table on glass and T4 a drum skin on a harp, struck by the kit on T2.
The pad and bass are ordinary Tracker parts. See
[Drop marbles, break a rack, strike a skin](#drop-marbles-break-a-rack-strike-a-skin).

Press **Right** eight times from 16 for **NATURE**.
[Storm Tide](../app/songs/nature.tfly) runs for 40 bars. T1 is a tide on a harp and T5
a slower one in the bass, T3 plays slime paths on marimba and T4 lightning on glass.
The kit and the pad are ordinary Tracker parts. The tide of T5 also opens the filter of
the pad. See
[Call a bolt, move a moon, feed the paths](#call-a-bolt-move-a-moon-feed-the-paths).

Press **Right** nine to twelve times from 16 for the four songs of the game
AllegianceCore. They share one melody and loop without an end.
[Alderan Menu](../app/songs/game-menu.tfly) and
[Ready Room](../app/songs/game-hangar.tfly) play in its menu and hangar,
[Long Watch](../app/songs/game-patrol.tfly) and
[Contact](../app/songs/game-battle.tfly) in flight. The last two have the same
length, chords and tune, one at 65 BPM and one at 130. All but Contact need the
optional sound pack. In the game a recorded second instrument plays along.

Press **Right** thirteen times from 16 for **WEATHER**.
[Harbour Garden](../app/songs/weather.tfly) runs for 44 bars. T1 is a seashore on a harp,
T2 three bamboo tubes on marimba and T3 a thunderstorm on glass, all with their own
sounds. The sea goes from calm to a storm while the thunder comes closer, and ends in fog.
Kit, bass and pad are ordinary Tracker parts. See
[Fill a tube, watch the sea, wait for thunder](#fill-a-tube-watch-the-sea-wait-for-thunder).

Press **Right** fourteen times from 16 for [DNA](../app/songs/dna.tfly).
T1 plays phiX174 D on a harp. About fifteen seconds in, E joins it above
T2's slower collagen on marimba. [Watch the heads on TOOL](#play-a-gene).

Follow the blue tips as you play, tap **L** from PLAY to read both lines
in windowed VIEW, or select a block on ARRANGE to preview its tips.
**Menu → System → Captions** toggles all three with **A**. This preference
starts on and stays in `settings.cfg`.

The [walkthrough](TUTORIAL.md) maps the sounds, rows and scenes
and shows how to save your own version. To edit the read-only tips,
save a numbered copy, download it over [Wi-Fi Transfer](#wi-fi-file-transfer),
edit its [caption records](#scenes-and-captions) as text, upload it and reload that slot.

### VIEW

Select a track on **PLAY**, tap **L** once and press **Start**. VIEW
shows the stereo output after master effects. There are no rows to edit.
The small readout keeps the song or slot, transport, bar.beat, BPM, key,
scale, current chord and scene in sight. Bar numbers restart with each
scene. The picture pulses on each beat, most strongly on beat one.

| Button | On VIEW |
| --- | --- |
| Left / Right | Cycle through four pictures. Tumblefly remembers the last one in `settings.cfg`. |
| Start | Play from the top or stop. |
| X | Toggle fullscreen. The music readout stays visible. |
| A | Show the tabs, header and hints for a moment in fullscreen. |
| Y | Open help. Left / Right switches to More Controls. |
| B | Return to PLAY. |
| L / R | Go to FX / PLAY. |
| Menu | Open the menu. The usual metronome, tap tempo, undo, redo, Fill and jam recording shortcuts work here. |

In fullscreen, any button except **X**, **Start**, **Left** or **Right**
also brings the controls back briefly. Both [sticks](#sticks-and-the-same-with-buttons)
play the selected track. **Menu + X** switches between FX and STEER.
**Menu + L / R** gives the D-pad the same performance controls.

- **EQ** has 28 columns spaced a third of an octave apart from 31 Hz
  to 16 kHz. Read bass on the left and treble on the right. The colours
  follow enabled tracks in number order, with each track's level lighting
  up its part of the gradient. Heights show the whole mix. Bright caps
  hold the peaks, then fall toward the reflected bars.
- **WATERFALL** uses the same frequency axis. New sound appears at the
  bottom and scrolls up. Dark blue gives way to mint, gold and pale
  highlights as the sound grows louder.
- **SCOPE** traces left in mint and right in pink. In the stereo display
  beside it, matching channels make a vertical line. Opposite polarity
  makes a horizontal line. Fading traces show how the sound is changing.
- **ORBIT** gives each enabled track a coloured ring. The levels move
  the rings, the spectrum surrounds them and the centre flashes in time.

To see a live piano, mic or USB input with playback stopped, use headphones,
turn on **Monitor** in [SAMPLE](#sample) and return to VIEW. The picture
follows the monitored sound, including through the looper. When playback
has stopped and Monitor is off, VIEW slows to four frames per second and shows
**PRESS START**.

### Make the pads breathe

Try a kick on T1 every quarter note, a long chord on T2 and bass on T3.
Start playback, open **SONG** and move down to **Pump**. Both Pump and
Compressor start off.

1. Press **A** on Pump. With no trigger chosen, this picks the first
   enabled track. **X** lets you choose another kick track. Pick with
   the D-pad, confirm with **A** or cancel with **B**.
2. Use **left/right** to change Depth in five-point steps. At 50% the
   chord and bass drop to half level on each kick. At 120 BPM they
   return to full level over an eighth note, 250 ms. Tap **A** to
   compare with Pump off. With no targets set, enabling Pump here
   selects all tracks. The trigger always keeps its level.
3. Move down to **Compressor** and press **A** for the presets. Try
   **Glue** to bring the mix together, **Punch** to let the start of
   each hit through, or **Loud** for stronger compression. Each sets
   Auto makeup. Left/right also cycles presets. **Off** bypasses the
   compressor. **Custom** means the settings were edited on FX.

To leave the bass alone, go to **FX → Pump → Duck Track**,
select T3 with left/right and press **A + left**. SONG keeps your
track choices, mode, curve and timing. Save the song to keep these
settings. **Menu + left/right** undoes or redoes edits.

### My Sounds

1. Select the track on PLAY and open SOUND with **Select + right**.
   Tweak the sound, then press **A** on **Save As My Sound**.
   **Select + A** also opens the name editor except on LOOP.
2. Keep the suggested numbered name with **Start**, or use the D-pad
   and **A** to type. **X** erases, **Start** or **OK** saves and
   **B** cancels. Use up to 12 letters, digits, spaces or dashes.
   Pick a distinct name for each variation. The library holds 128 sounds.
3. Open another song. Press **A** on SOUND → Preset or Category, or
   **A** on SOUND → Engine followed by **X**. Move left/right to
   **MY SOUNDS**, immediately left of Bass. Up/down browses by name.
   **A** loads and **B** cancels. The SOUND Category and Preset rows
   also let you step through your sounds with left/right.
4. In the MY SOUNDS list, **X** renames the highlighted sound.
   **Select + X** asks to delete it. **A** confirms and **B** cancels.
   Deleting the last sound hides the category.

A save captures the instrument when you open the name screen, including
engine controls, filter, sample zones and slices. The destination track
keeps its arpeggiator, tool, LOOP timing, volume and sends. Applying a
preset replaces the selected sound and clears custom pad assignments.
Songs keep their own copies.
Renaming or deleting a sound leaves songs and WAV files alone.

**PACK** entries need the [optional CC0 bank](#sound-pack). If it is
missing, triangle tones play until you reinstall it and restart.
**AUTO** entries depend on a named [instrument folder](#sample-your-keyboard).
For ordinary Sample and Granular sounds, keep the original WAVs and `slots.cfg`.
A missing, renamed or replaced WAV in any active zone gives a warning and
loads a Triangle instrument. LOOP needs sample audio, so the assigned LOOP
patch stays in place in that case. Restore the files, restart and select
the sound again to recover the original. Saving a song while using the
Triangle replacement stores that replacement.

### Vary a song

Open **Menu → SONG**, press **Up** from Tempo to reach **Vary**, then
press **A** to open it. Try it on [Slip Angle](TUTORIAL.md).
**A** previews a new seed. Playback starts if stopped. While playing,
the change waits for the next bar, or the next scene in ARRANGE.
**X** tries the next seed from the same starting song. A held scene
needs a scene change. Use Select twice to compare on bars instead.

| Control | Action |
|---|---|
| Up/Down, L/R | Choose a row or jump eight rows. |
| Left/Right | Edit Seed (0–9999), Amount (Small, Medium, Wild), a group or a track. A previews a seed you entered. |
| Select | Compare the original and preview at the next bar, including in ARRANGE. |
| B | Discard the preview. If Vary started playback, it stops again. |
| Y | Show or close help. |
| A on Keep | Keep the last preview as one undo step, even while comparing the original. Save Song writes it to a slot. |
| A on From Original + Seed | Preview the displayed recipe from the matching base. |
| A on Group Seeds | Expand or close the ten individual seed rows. |

Start with **Medium**. Key and Tempo are locked by default. Change a
group to **Locked** to leave it alone. Groove varies drum accents, soft
hits, timing and placement. Notes keeps the filled steps, Chords keeps
the bar lengths, Sounds changes tone, Tools adjusts generators, Mods
changes modulation, FX changes sends and master effects, and Moves shifts
gestures within bars. Shared phrases still repeat. Key changes also move
scale notes and root-relative tools. Tempo moves scene ramps together.

To keep the kick, set **Track 1 → Locked**. Locking protects shared
phrases and instruments wherever they are used. Global changes such as
tempo, the chord progression and master effects can still affect what
you hear. Choose **Drums** for a percussion track made with a pitched
engine. **Auto** recognizes Drum, Noise and Membrane.

To mix seeds, set Seed to **17**, expand Group Seeds, change Sounds Seed
to **42** and press **A**. Groove follows 17. Sounds stays at 42 through
further previews. Dial an override back to the main number to relink it.
Keep gives the version a title such as **Slip Angle v17**. Previewing
writes no files. The usual exit autosave still applies after Keep.

For a repeatable version, keep the original in a separate slot. Vary
remembers up to 16 Keeps in order, including copies. **From Original +
Seed** replays them from the matching base in memory, a built-in song
or a numbered slot. A separate manual edit starts a fresh recipe at
the next Keep. After 16 Keeps the base moves forward one version per
Keep. Save the version just before the first retained step if you want
to rebuild after closing the app. If the original is missing, load it
and enter its recipe. Sharing one number works with the same starting
song, samples and default settings. Share any changes to groups, amount,
tracks or individual seeds too. The captions stay in place and may
describe details of the original arrangement.

#### Vary one part

Hold **Select** and press **Y** on the part. Only its groups and seeds
appear. **Y** alone still opens help. **SONG → Vary** keeps its
whole-song scope.

| Tab | What changes |
|---|---|
| PLAY | The selected track's phrases, drum feel, private sounds, tool, route depths, sends and stick moves across the song. |
| SOUND | The selected instrument's tone and Trim. In a scene, edit just its copy. From the base, include captured scenes using it. |
| PHRASE | Notes and Groove in the selected phrase. |
| CHAIN | Each linked phrase once, including repeats. Change **Target** before preview to vary just the selected row's phrase. |
| ARRANGE | The selected letter's stored sounds, tools, sends, track modulation depths and move timing. Repeated blocks of that letter share the edits. |
| TOOL | The selected track's generator settings and active arp gate in the current scene or base. |

For shared links, choose with the D-pad and press **A** to continue.
**Only Here** is the default. It copies shared phrases and any shared
parent chain into free IDs on this track. PHRASE changes one link,
CHAIN one sequence cell and PLAY this track's uses. **Everywhere** edits
the shared phrases in place. Only Here tries the track's original 16
IDs first, then shared space from 80 hex upward. If there is no room
for all copies, choose Everywhere or press **B**. On the CHAIN prompt, **L/R** switches
between the chain and its selected phrase. Copies stay in the preview
until **Keep → A**. One undo restores the links and the music.

**A** previews, **X** tries another seed, **Select** compares and **B**
discards. From stop, PHRASE and CHAIN loop on their track, SOUND plays
a short note, and ARRANGE and TOOL start on the selected block.
During playback the usual scene and bar boundaries apply. SOUND and
TOOL edits in a Previous scene capture its inherited bank like normal
edits. A local groove in a mix with compressor makeup or Auto varies
accents downwards and keeps hits in place to leave peak headroom.

#### Make a listening batch on Linux

Run from the repository root with a C compiler, Make and FFmpeg.
The first command makes a single song. The script makes ten Medium
versions starting at 17 with default groups, whole-song WAVs, and a
listening sheet in `build/variations/variations.md`. Files with the same
output names are replaced.

```sh
make vary
build/vary app/songs/tutorial.tfly --seed 17 --amount medium \
  --groups groove,notes,sounds --group-seed sounds=42 --lock 1 -o build/mix.tfly
tools/variations.sh app/songs/tutorial.tfly 10 17
build/vary app/songs/tutorial.tfly --scope phrase:10 --seed 3 -o build/hats.tfly
tools/variations.sh app/songs/tutorial.tfly 2 1 --scope scene:G
```

Use `--scope song`, `track:3`, `sound:10`, `phrase:23`, `chain:20`,
`scene:G` or `tool:2`. Sound, phrase and chain IDs are hexadecimal as on
the grid. Track and tool numbers start at 1. A phrase or chain ID
edits all uses. Track batches skip phrases and instruments shared with
other tracks. Tool batches edit the base. The script includes the
scope in the output names, for example `variations-scene-G.md`.

Use `--groups all` to include Key and Tempo. Track lists are one-based,
for example `--lock 1,3 --drums 2`. Set `TUMBLEFLY_DATA` to a data folder
with your samples and instruments for custom songs. CPU is the host's
offline export CPU time divided by audio duration. Listen at matched
levels before choosing a version. Copy a chosen song into a free numbered
slot to load it on the handheld.

### Arrange a song

Try a chorus lift on the demo. Open **ARRANGE**,
then **X** to capture A. Press **Select + A** to repeat it and **X** to capture B.
Move down to **Lift** and press right twice. **Start** plays A, A, then
B two semitones higher. New arrangements **Loop**. Set **End** to
**Stop** for one pass. Loading or adding to a saved order keeps its End.
**Select + A** on SEQUENCE also jumps to ARRANGE.

**Why did the song stop?** Check the header in either layout. **A
3/4** means bar three of four in A. **END NEXT** and **ENDS NOW**
warn of a scheduled stop at the end of the last block. A queued jump
shows **NEXT** instead. **SONG END** stays until the next button press.
Press **Start** on PLAY to replay from the first block.

**Return to the ordinary loop.** Open ARRANGE and press **up**
from the timeline to reach **Clear Arrangement**, then
press **A**. In the confirmation, **A** clears all scenes and blocks,
**B** cancels. Clearing keeps the displayed sounds, settings, patterns
and shared effects, releases mutes and solos, and removes scene transitions
and Tracker transposition. The displayed key stays. Playback restarts
at the top if it was running. A stopped song stays stopped.

| Arrange | Action |
| --- | --- |
| Left/right on the timeline | Select a block. The strip shows eight blocks at a time. |
| Up/down, then left/right | Choose a setting and edit it. The two columns read down the left side first. |
| A on Scene, Exit or Scale | Pick a letter, transition or scale. Move with the D-pad, A to accept, B to cancel. |
| X | Capture a new scene and append it to the order. Up to 16 scenes and 48 blocks. |
| Select + X | Confirm replacing the selected letter's snapshot with the current mix. This resets Lift because the current key already includes it. |
| Select + A | Insert another occurrence of this letter after the cursor. All occurrences share one scene. |
| Select + B while stopped | Remove the selected block. Removing a letter's last block frees that scene and closes the gap in the lettering. Removing the final block asks for confirmation. |
| A on the timeline | While stopped, recall the complete snapshot for editing. During play, cue this block for the next bar. |
| Start, B | Start or stop playback, or leave the editor. Save the song to keep the arrangement. |

**Live cues.** On PLAY, press **up from a top-row tile** to open Scene.
The next block is highlighted. Pick a block and press **A** to jump on the
next downbeat. A new cue replaces a pending one. The order continues
from the selected block. **X** captures the live mix here too. A first
capture during ordinary playback cues the new order at the next bar.

**Where edits go.** During playback, edit the letter in the header.
When stopped, edit the block under the timeline cursor, initially the
first block. Manual Stop returns to that selection. A natural end selects
the final block. Every occurrence of a letter shares its edits. Scoped Vary can also store
route depth and move timing offsets per letter. The first
change to each letter shows **SAVED TO SCENE A** (or its letter).
This updates the scene in memory. **Save Song** writes the song to disk.
[Undo and redo](#undo-and-redo) cover both scene and shared edits.

| Scope | Settings |
| --- | --- |
| Each letter | Enabled tracks, mute mask, track volumes, Echo and Space sends, per-track AMP settings, target BPM, root, scale, tuning including A4 and Scala degrees, chord progression, Follow, Harmony, Role, Octave and all arpeggiator settings. |
| Rhythm in each letter | Meter, grouping, swing, swing grid, downbeat, backbeat and offbeat accents, click, and each track's speed, swing override, timing and velocity variation. |
| Sounds in each letter | Seed, every tool and patch choice, all tool parameters including Life cells, Rain stones and Rings, every LOOP setting, the entire instrument bank including preset parameters, filters, zones, sample references and slice maps, and pad counts and assignments. |
| Arrange settings | Each letter has length, Start row, exit, fade, ramp, Lift and Sounds. The order of blocks and End belong to the arrangement. Editing Key on SONG accounts for Lift. If the target key cannot fit before Lift, the editor folds Lift into Key and resets Lift. |
| Shared across the song | Tracker rows, chains, phrases and note takes, modulation routes, LFOs, master FX, MIDI routes and clock, pad CC, performance automation, recorded stick moves and export settings. Sample audio stays in the bank. |

**Sounds → Previous** inherits the last playing sounds, starting with the
base song. Stopped editing follows the order from the beginning. Use
**A** on a stopped block to recall its full stored snapshot. Editing a
tool, patch, seed or pad mapping makes the current sounds **Captured**
for this letter, so they survive the next entrance. Other edits leave
Previous intact. Change Sounds back to Previous to resume inheritance.
Solo, held FX and stick gestures are performance controls. Capture folds
audible solo exclusions into the mute mask. During an automation pass,
mute and solo gestures remain performance controls.

**Timing.** Length is 1–64 bars or Hold. Hold repeats until you cue a block.
On an existing block press **up twice** from the timeline to reach
**Start row**, then **left/right** to choose a SEQUENCE row in hex
(00–FF, default 00). Each entrance plays from the first chain position
there and advances through subsequent rows at their normal lengths.
The scene length still decides when to leave. Tool clocks, clips,
recorded moves and the progression restart at the entrance. A fade
lets the old block continue on its own rows. Recapturing a letter
keeps its start row and captions.

Phrase loop mode still auditions a single phrase. Scene tempo
takes priority over Tracker tempo commands. **BPM Ramp** moves from the
previous tempo to the captured BPM over 1–16 incoming bars, limited to
the scene length. Zero changes tempo immediately. **Key** and **Scale**
set the new tonal centre. **Lift** adds −12 to +12 semitones to the key
and pitched Tracker notes. Drum instruments and slice triggers keep their
note numbers. Tools follow the new scale on their next attack.

| Exit | What happens |
| --- | --- |
| Cut | Change at the bar line with a short smoothing ramp. |
| Fade | Crossfade over 1–16 bars in the next block’s meter, capped at its length. Tracks with outgoing AMP use a 12 ms crossfade. Both sets of tracks use the shared effects bus. |
| Fill | Apply the performance tape stop over the final quarter note of the last bar. A late manual cue can shorten the brake. |

Choose **Menu → Export → Length → Song** and press **Start**, or use `--whole`.
The WAV contains one pass in order, even with Loop enabled. A Hold contributes
one bar offline. Four seconds of release and effects follow the last bar,
with a final 200 ms fade to silence. Dry stems cover the union of enabled
tracks in the order. Bars and Seconds repeat the arrangement to fill the
requested length. Score retains its fixed tempo and timed ending.

### Set the rhythm

Press **A** on **SONG → Rhythm** or the last row of **TOOL**.
SONG opens on Meter. TOOL opens on the selected track’s Speed.
Use **up/down** for rows, **left/right** for values and **L/R** to switch
tracks inside the editor. **Select + B** resets one value. **Start** plays or stops.
**B / Menu** returns with your changes. Save the song to keep them.

**Try it.** Set Swing to 35% and start a pattern with steady sixteenths.
Use **L/R** to find the drum track. Set its Swing to Off to hear the drums
stay straight against the other tracks. Return it to Use Song with **Select + B**.
Try 10 ms Timing and 12% Velocity on one track.

Press **A** on Meter for the list. Move with the D-pad, **A** to pick,
**B / Menu** to cancel. BPM always counts quarter notes. Groups sets the
pulse pattern in 5/4 and 7/8. The strip shows one bar, with the first
beat in mint, group starts in blue and the playing step in white.

| Meter | Sixteenths per bar | Grouping in denominator beats | Backbeat emphasis |
| --- | ---: | --- | --- |
| 4/4 | 16 | 1+1+1+1 | 2 and 4 |
| 3/4 | 12 | 1+1+1 | 2 and 3 |
| 6/8 | 12 | 3+3 | 4 |
| 5/4 | 20 | 3+2 or 2+3 | 4 or 3 |
| 7/8 | 14 | 2+2+3, 2+3+2 or 3+2+2 | 3 and 5, 3 and 6, or 4 and 6 |
| 12/8 | 24 | 3+3+3+3 | 4, 7 and 10 |

**Downbeat**, **Backbeat** and **Offbeat** each add 0–100% to note
velocity, capped at 100. Downbeat marks beat one. Offbeat marks eighths
between quarters in /4 and eighths between groups in /8. All start at
zero. The [metronome](#metronome) clicks each denominator beat. Press
**A** on its row for level, sound, count-in and recording options.

**Swing** delays the second note of each pair by 0–75% of one sixteenth
or eighth. At 120 BPM, 50% on 1/16 delays the second sixteenth by 62.5 ms.
Ticks move proportionally, and the next pair still starts on time.
An unmatched last eighth in 7/8 stays straight. Each track can use the
song amount, turn it off or set its own percentage. Tracker, Butterfly
melodies, Life, Rings, Pendulums, Logistic Map, 1D Automaton, Spring Chain plucks,
Sandpile drops, Predator-Prey, Markov Learner, snapped Battle notes, Gears, quantised Pinball hits, Growing Plant, Marble Run, quantised notes of Billiards and Drum Skin, Lightning, Tides, Slime Paths, snapped Bamboo Tube knocks, Seashore, Thunderstorm, tempo-locked Orrery crossings and
quantised events follow swing. Orrery’s own crossing swing is applied
first. Rain quantises the drops and lets the ripples travel freely.
Free hits, wing changes and Golden orbits keep their own attack times.

**Timing** adds a random delay from zero to the selected 0–20 ms.
Tracker lanes share a step delay so chords stay together. **Velocity**
varies each lead by up to ±30%. The song seed gives each track a repeatable
sequence. Restart from the same position to repeat a take. Live Keys and
MIDI play immediately. Chord-role changes stay on the master clock.

**Speed** selects 1/4×, 1/2×, 1×, 3/2×, 2× or 4×. At 3/2×, three local
steps fit into two song steps. Tracker tracks read their chains at their
own speed. Clocked tools use the local grid. Speed also changes how
fast free simulations evolve, including the balls, Butterfly orbits,
Double, rain and flock. Real-time note rate caps still apply. Use slower
rates if a dense simulation pushes up CPU.

**Phrases stay 16 steps long.** The Phrase page marks local downbeats in
mint and group starts in blue as bars cross phrase boundaries. Whole Song
exports one order cycle at master speed. Use Bars for exact musical bars.
Chords, metronome, resampling and note take length follow the song meter.

### Ratchets and step conditions

On **PLAY**, choose a Tracker track, open SOUND and press **X** above All Settings
for Steps. Use **Linked Phrase** to visit patterns on this track in order
of first use. To start with an empty track, record notes or
[write a pattern](#write-a-pattern) first. Alternatively, highlight a row
on **Phrase** and press **Select + A**.

Use **L/R** to move between steps, **up/down** to choose a field and
**left/right** to change it. **Lane** selects one of six voices. Each
setting belongs to one lane at one position in the phrase. All links to
that phrase share the edit. **X2**, **X3** or **X4** marks a roll and a
blue underline marks a condition. **Select + B** resets a field, **Y** shows help,
**Start** plays or stops and **B / Menu** returns. Edits apply live and
[undo and redo](#undo-and-redo) work in both editors.

**Try it.** Loop a drum phrase in 4/4. Use separate lanes for the hat,
crash and snare so they can play together.

1. Pick a hi-hat near the end of the phrase. Set **Ratchet** to **X3**
   and **Velocity Ramp** to **Up** for three increasingly loud hits.
2. Put a crash on step **00**. Press **A** on Condition, choose **A:B**
   and confirm with **A**. Leave Pass A at 1 and Every B at 4. The crash
   plays on passes 1, 5, 9 and 13. Use a crash sample or a long Open Hat.
3. Give an extra snare on **0F** the **Fill** condition and set it to
   **X4**. Hold **Menu**, then hold **A** as the playhead approaches it.
   **FILL** appears unless a recording badge is active. Release either button for the usual
   beat. Set a regular hit to **Not Fill** to leave room for the snare.

| Condition | When the step plays |
| --- | --- |
| Always | Every pass. This is the default. |
| Probability | 1–99% chance. Left/right changes one point and A adds ten. |
| A:B | Pass A of each B passes. Set B from 2 to 8 and A from 1 to B. |
| First / Not First | Only the first pass / every later pass |
| Fill / Not Fill | While Menu + A is held / while released |

Each track counts visits to each 16-step phrase separately, including
muted visits. A return to the same phrase advances its count even across
an order wrap. Start, starting an isolated phrase loop and each scene
entry reset the counts. This includes a cue or repeat of the same letter.
A held scene keeps counting until it changes. Each step checks its
condition once on the swung grid, before offsets and timing variation.
A skipped lane acts like an empty cell. Existing gates keep counting and
tempo commands always run. Releasing Fill lets an accepted roll finish.

Probability uses the song's saved seed, track, phrase, pass, position and
lane. An arrangement uses the effective scene seed. Replaying or exporting
from the same start repeats the choices across the master and stems.
Offline exports use Fill released. Use Jam REC to keep a live Fill.

**Ratchet** starts Off. X2, X3 and X4 count the first hit. At 120 BPM
a straight X3 plays at frames 0, 2000 and 4000. Swing and track speed
stretch or compress the whole interval. A tick offset divides only the
time left in the step. All hits share the step's timing delay, limited to
half the final gap unless a late preceding step pushes the roll back.
Accents use the original beat and velocity variation applies to each hit.
Flat keeps that level, Up rises from half to full and Down reverses it.
With a roll enabled, its spacing replaces the Tracker RETRIG effect.
The final gate ends by the next step. One-shot slices keep their usual release behavior.
MIDI OUT sends individual note pairs.

The [arpeggiator](#arpeggiator) applies conditions to its Tracker input
and ignores ratchets and their ramps. Its own rate and gate keep a chord
moving together even when the original lanes have different roll settings.

### Play a recording with LOOP

1. Record on [SAMPLE](#sample) or put a WAV in the sample bank. On PLAY
   select a track, press **X**, choose **Loop** at bottom right on page 1 and press **A**.
   LOOP uses the main Sample or Granular instrument’s first slot. If it
   has no audio, the library opens. Use up/down, **X** to listen, **A**
   to assign or **B / Menu** to cancel. Factory samples work too.
2. Press **Start**. The gold line follows the recording between the mint
   markers. SOUND shows the sample and Root Note. Press **X** for
   the library. For a two-bar piano phrase, open TOOL and choose
   **Length → 2 Bars** and **Fit → Stretch**.
3. On TOOL hold **A** with left/right for fine changes or up/down for
   larger changes. **Select + B** resets a field. Tap **A** on Length to
   pick a duration or on Start to select a slice boundary.

| Setting | What you hear |
| --- | --- |
| Length | Auto rounds the selected audio to the nearest whole song bar at the current tempo, minimum one. The value shows the result. Fixed choices are 1/2, 1, 2, 4, 8 and 16 bars. |
| Fit | Trim plays at recorded speed and cuts or pads with silence. Stretch keeps the pitch while fitting the whole region. Repitch changes playback speed and pitch together. |
| Start / End | Percent of the WAV. Start can also use a saved slice marker. Play continues through later slices to End. Choosing a new file restores the full range. |
| Restart | Every Loop starts again at each Length. Every N also forces a restart every 1–64 bars, even partway through a longer loop. Once plays one pass from the first downbeat, then waits for the next transport start or track enable. Free repeats the region at native speed, ignoring Length, Fit, Follow Key and tempo changes. |
| Chance / Skip | Chance is the percentage of passes to play. Skip can admit just every second, third or fourth pass, counting the first as eligible. Silent passes keep time. The song seed, track and pass number repeat the same choices. |
| Follow Key | Off by default. Song shifts the sample’s Root Note to the nearest song tonic. Chord targets the current chord root and falls back to the tonic. Ties go down. Stretch shifts pitch independently. Trim and Repitch also change speed, so the sample can end early or be cut at the next restart. Repitch wraps early finishes. |
| Crossfade | 1–10 ms, initially 4 ms. A longer blend softens a hard cut and can soften a drum attack. |
| Join | Enabling during play waits for the next bar. In Phase joins immediately at the song position. Once always waits for the bar. |

**Find the tempo of a recording.** LIBRARY, LOOP SOUND and
TOOL show the selected WAV's estimated BPM, whole bars in the current
meter and half/double alternatives. A **?** marks low confidence.
**NO TEMPO** means there were too few repeating attacks. The app analyses
each WAV once when loaded or created. It can mistake subdivisions for
beats, particularly in syncopated or irregular music.

Press **Select + A** on any of those pages to set the song tempo.
Use left/right to try half or double within 40–300 BPM. **A** confirms
the BPM change and **B** cancels. The length setting stays unchanged.
On Length, choose **Detect** above Auto to fit the selected audio to
whole bars at its estimated tempo. With no estimate it falls back to
Auto. For example, a four-bar 92 BPM clip still takes four bars at
120 BPM with Detect and Stretch. Auto counts bars at the song tempo.

**Rhythm → Speed** divides the fitted duration in Stretch and Repitch.
A two-bar loop at 2× takes one bar. Auto estimates bars before applying
speed. Every N and Next Bar still use song bars. Trim ignores track speed
and cuts or pads at the selected length. Free keeps its native speed.
LOOP ignores swing, accents and humanize.

**Start** begins at bar one of the loop. The loop continues through order
wraps. Stretch and Repitch keep their position across tempo changes.
Auto recalculates at the next pass. Trim continues at its current speed
and realigns at the next bar. Muting keeps the playhead moving internally.
Randomise keeps the recording and settings but changes the song seed.

Stretch overlaps short sections of sound and matches their waveforms.
Large changes, dense chords, very short regions and sharp transients may
sound grainy, doubled or blurred. Repitch uses linear interpolation and
can alias at high speeds. For an unchanged take at its native tempo use
Trim with the original number of bars.

LOOP runs without note triggers. It ignores patch envelopes, note loops,
phrase lock, note harmony and roles. Volume, gain, pan, filter, their
modulation, sends, mute/solo and performance FX work as usual. Jam REC
records the mix. Export includes the track in the master and its dry
stem. Whole Song still follows the order length. Use Bars for a longer
render. Use jam REC or resampling to capture the audio. Tool note
recording has no notes to capture on LOOP.

### Choose a scale

Tap **A** on **SONG → Scale** or **TOOL → Song Scale**.
Press **X** inside the picker for [Tuning and A4](#choose-a-tuning).
**Left/right** on the row cycles all 22 scales directly.
In the picker, use **left/right** within a group and **up/down** between
groups. Both wrap. **NOW** marks the current scale. The highlighted tile
shows its notes in the song key and a short description below the grid.
Press **A** to keep the change or **B / Menu** to cancel.

| Group | Scales |
| --- | --- |
| Basic | Chromatic, Major, Minor (natural) |
| Modes | Dorian, Phrygian, Lydian, Mixolydian, Locrian |
| Minor colours | Harmonic Minor, Melodic Minor (ascending), Hungarian Minor, Phrygian Dominant |
| Pentatonic + Blues | Major Pentatonic, Minor Pentatonic, Blues |
| Japan + Gamelan | Hirajoshi, In-sen, Iwato, Pelog (12-tone equal temperament approximation) |
| Symmetric | Whole Tone, Diminished half-whole (DIM H-W), Diminished whole-half (DIM W-H) |

**Select + A** toggles the same **PREVIEW ON / OFF** setting as the tool picker.
With preview on, each tool and each scale-locked phrase follows the
highlight on its next note. The song keeps its place and held notes ring
out. Cancel or switch preview off to return to the original scale. With
preview off, only **A** changes the scale. Browsing while stopped is
silent. **Start** plays or stops the song. Opening the picker releases
held performance effects. A jam WAV includes any previews you hear.

### Choose a tuning

Open **SONG → Scale** or **TOOL → Song Scale** with **A**.
The header shows the tuning and A4 reference. Press **X** in this
picker to open Tuning. This also works in **Arrange → Scale** for the
selected scene letter.

| Control | In Tuning |
| --- | --- |
| Up / down | Browse the built-ins, then Scala files from `songs/` |
| Left / right | Adjust A4 by 1 Hz between 415 and 466 Hz |
| L / R | Step through 415 (Baroque), 432, 440 and 442 Hz. On well temperaments L jumps from 440 to 415. |
| X on a well temperament | Move its reference up one semitone, wrapping from B to C |
| Select + B | Select the default 12-TET at 440 Hz |
| A | Apply the highlighted tuning and reference |
| B / Menu | Cancel and return to Scale |
| Start | Play or stop the current song |

**Try Rast.** Set Key to C4, open Scale, press X, choose Rast and press A.
On a Tracker track without a custom pad map, play the first three Keys pads or MIDI keys 60, 61
and 62. The notes rise by 200 cents and then 150 cents. Press X in the
scale picker again, then **Select + B** and **A** to restore standard tuning.

**Twelve-note systems** keep the selected scale, note names, keyboard
layout, Phrase Lock and chord shapes. A4 defines the reference grid.
Except for the four well temperaments, the song root takes its frequency from that grid and anchors the table.
For example, in C just major at A4 = 440, C4 is about 261.63 Hz and
E4 is exactly 5/4 of that. A played A may differ from the grid A.
A change applies to new attacks. During arranged playback, tuning edits
update the playing letter. Arrange → Scale targets the selected block.

| Tuning | Intervals from the tonic |
| --- | --- |
| 12-TET | Twelve equal 100-cent steps. The default at 440 Hz. |
| Just major | 5-limit ratios. The major triad is 4:5:6. The raised fourth and flat seventh use 45/32 and 9/5. |
| Just minor | A 10:12:15 minor triad. Uses 64/45 and 16/9 at those two positions. Select Minor in Scale for minor melodies. |
| Pythagorean | A chain of pure 3/2 fifths from four fifths below the root to seven above |
| 1/4 Meantone | The same chain, each fifth narrowed to the fourth root of 5 for pure major thirds |

**Well temperaments** keep A4 exactly at the chosen pitch. The pattern
of unequal fifths starts on C by default and stays put when you change
the song key. On any of these four rows, press **L** once from 440 for
**Baroque 415**. **R** from 415 visits 432. Use **X** to rotate the
pattern and **A** to apply the tuning, reference note and pitch together.

| Tuning | Listen for this with reference C |
| --- | --- |
| Werckmeister III | Narrow fifths C–G, G–D, D–A and B–F♯. Compare C major with F♯ major. |
| Kirnberger III | A pure C–E and four slightly narrow fifths from C through E. |
| Vallotti | Six equally narrow fifths from F through B. |
| Young 1799 | The six narrow fifths start on C and end on F♯. |

**Degree tables** supply the scale themselves. The regular Scale choice
is remembered for a return to twelve notes. The maqam and gamelan choices
are fixed approximations. Regional practice, melodic direction and
individual instruments vary. All rows repeat at 2/1 except Bohlen-Pierce.

| Tuning | Degrees above the root, excluding the repeat |
| --- | --- |
| Rast | 200, 350, 500, 700, 900, 1050 cents |
| Bayati | 150, 300, 500, 700, 800, 1000 cents |
| Hijaz | 100, 400, 500, 700, 850, 1000 cents, with Rast on the fourth |
| Slendro | 8/7, 21/16, 3/2, 12/7 |
| Pelog | 16/15, 6/5, 4/3, 45/32, 8/5, 9/5. The older Scale → Pelog remains a five-note selection. |
| 19-EDO / 24-EDO | 19 or 24 equal divisions of the octave |
| Bohlen-Pierce | 13 equal divisions of 3/1, a tritave |

- **Tracker and MIDI in.** The DEG column shows signed distances from
  the song root. The root key is +0. Each adjacent MIDI key, including
  black keys, moves one degree. A + right in an empty cell inserts +0.
  Hold A with left/right to change one degree or up/down to change one
  period. For 24-EDO, +1 is 50 cents and +24 is an octave. Keys pads
  start at +0 and L/R move by periods. ARP offsets count keys. Pitch
  slides and MIDI bend still use cents. Stored key numbers stay in 0–127,
  so changing Key moves the zero point under existing literal notes.
  Very distant pitches fold by whole periods into the range of MIDI
  0–132 before applying reference and bend. [MIDI output](#play-an-external-instrument) sends integer notes without tuning or bend transmission.
- **Harmony.** Progressions keep their chromatic names. Each chord tone
  maps to the closest tuning degree, with ties going down and duplicate
  classes merged. Follow Chord snaps to the nearest of those pitches.
  Harmony on a followed chord stacks the next chord tones. Otherwise
  thirds and fifths use two and four degrees in tables up to eight notes,
  or the steps nearest 400 and 700 cents in larger tables. Octave moves
  one period. Tools, Keys and recorded notes use the same table.
- **Samples and LOOP.** A patch Root Note describes the recording on
  the 440 Hz grid. Pitched Sample and Granular voices follow the new
  pitches. Zero key tracking keeps native speed. Slices keep their
  trigger numbers and playback rules. LOOP Follow Key → Song includes
  the reference shift. Chord also includes the tuned interval of the
  chord root. Off and Free ignore both. Stretch, Trim and Repitch keep
  their usual timing rules.

**Import Scala.** Put a regular `.scl` file in the data folder under `songs/`.
The picker lists the first 32 non-hidden names in byte order and skips
symlinks. Press A on a file to read it. An invalid selection leaves the
current tuning intact. The song embeds the intervals, so the file can
move after import. The saved table appears as Scala.

Use the [Scala scale format](https://www.huygens-fokker.org/scala/scl_format.html)
with a description line, a count from 1 to 24 and that many ascending
positive intervals. Unison is implicit. The last value sets the period
between 100 and 2160 cents. Decimal points indicate cents. Integers and
fractions indicate ratios. For example, `2` is an octave and `200.0` is
two semitones. Lines beginning with ! are comments. Keep files at or
below 16 KiB and numeric tokens below 64 bytes. Intervals must remain
distinct when rounded to 0.001 cent. A 12-step table ending at 1200
cents uses the ordinary Scale picker. Other tables use DEG entry.

### Make a chord progression

**Try it on the demo.** Select a Butterfly on PLAY and open TOOL.
Scroll to **Follow** and press **A + right** for **Chord**. On SONG,
open **Chords** with **A**, then press **X** and choose **Pop** with **A**.
Press **Start**. The gold **NOW** marker follows the loop. Press **B** twice
to see the current chord beside the play light on PLAY. Tracks start on
**Scale**, so you can leave drums or a melody alone.

A song starts with **Chords off**. Each slot shows a Roman numeral, its
name in the current key and a length of 1, 2 or 4 bars. In C, **vi** is Am,
**♭VII** is B♭ and **iv** is Fm. Degrees use major-scale numbering in all
scales. Changing Key transposes the whole progression. Chord quality stays
as chosen, including borrowed chords.

| In the editor | Action |
| --- | --- |
| D-pad | Select a chord. Up from the first row selects Presets. |
| A | Pick a chord or create the first one. Left/right selects the degree and up/down selects major, minor, diminished, dominant 7, major 7, minor 7, sus2 or sus4. |
| L / R | Shorten or lengthen the slot, wrapping at 1 and 4 bars. |
| Select + A | Insert a copy after the cursor, up to 16 slots. On an empty grid add I. |
| Select + B | Delete the slot. Deleting the last chord turns the progression off. |
| X | Browse presets. A replaces the progression with an editable copy. |
| B / Menu | Cancel a picker or leave the editor with confirmed changes. |
| Start | Play or stop. |

Presets are Pop (I–V–vi–IV), Minor Start (vi–IV–I–V), Turnaround (ii–V–I),
Minor Loop (i–♭VI–♭III–♭VII), 12-Bar Blues, Minor Cadence (i–iv–v),
Andalusian (i–♭VII–♭VI–V) and I Only. The loop follows musical bars through
tempo changes and repeats independently of the order. Starting on a
SEQUENCE row uses that row's bar position. Without scenes, Whole Song export
covers one order cycle. Use Bars to export a longer chord loop.

In either picker **X** toggles the same **Preview** preference as the scale
and tool pickers. During playback, hear the highlighted chord on following
tracks, or the highlighted preset at the current bar. Held melody notes
keep ringing. **A** commits, **B / Menu** restores the original loop.
Preview off keeps the saved harmony until A. Stopped browsing is silent.
A jam WAV includes the audition.

#### Track settings

Scroll down on **TOOL**. Hold A and use left/right to change the value,
or press **Select + B** to reset. A on **Chords** opens the song editor.

| Follow | New notes |
| --- | --- |
| Scale | Tools use the song scale. Tracker plays literal notes unless Phrase Lock is on. |
| Chord | Snap each trigger to the nearest chord tone, taking the lower note on ties. |
| Chord+Scale | Use chord tones on the first sixteenth of each group and scale tones for passing notes. |

With Chords off, all three use Scale behavior. Following changes playback
only. Typed notes stay intact. Tool takes capture the lead pitch heard
at each trigger. Harmony is added at playback. Keys and MIDI keep their
separate live voices.

**Harmony** adds a third, fifth, triad (both), octave or power voicing
(fifth and octave). Off keeps the lead alone. Thirds and fifths count two
and four steps in the scale. Chromatic uses four and seven semitones.
For a followed chord tone the next two chord tones above it give the
inversion. At the MIDI ceiling, high notes wrap down an octave.
Extra parts play at three quarters of the lead level and share the six
track lanes and 32 sequencer voices. The oldest harmony parts give way
first. When only leads remain, extra parts are skipped.

**Role** starts off. **Root** replaces tool notes with the current root
and retriggers on chord changes. **Bass** plays the root for a beat at
each change and lets later tool notes play in the selected octave.
**Drone** sustains the initial root and perfect fifth across chord changes.
These attacks use the TOOL instrument. Choose a sustaining patch for
held parts. Without a progression the song key supplies the root.
**Role Octave** runs from 0 to 5 and starts at 2 (C2 is MIDI 36).

## Arpeggiator

On PLAY select a track. On TOOL press **A** on **Arpeggiator**, just
above Chords. Use up/down for rows and left/right to change
values. **A** opens the Mode or Rate list. Choose with **A** or cancel
with **B**. **Y** shows help, **Start** plays or stops and **B** returns
with edits applied. LOOP plays continuous audio and has no note editor.

For a quick listen, pick **Arpeg bells** in Mallet, **Chip arpeg** in
Lead or **Pluck cascade** in Pluck and press **Start**. Each loads a
built-in instrument and sets this track to Harmony input. All work with
the sound pack absent. Changing just the instrument keeps the pattern,
so you can also try it with a pack sound.

| Input | What to play |
| --- | --- |
| Keys / MIDI | Open **Menu → Keys** and hold several pads, or hold a chord on a MIDI keyboard. Tracker notes on this track join the same pool. Up to 16 input keys can be held, oldest out first. The first live key also starts a pattern with the transport stopped. |
| Harmony | Set **SONG → Chords** and press **Start**. The TOOL instrument plays the current chord, including sevenths, starting in **Role Octave**. With Chords off, it plays a tonic triad using the song scale, or a major triad in Chromatic. |
| Tool | Pick a tool with **X** on PLAY. Each hit joins the pool for 24 local ticks, one quarter note at normal speed. Hits use the tool's patch, level and Follow setting. Repeating a pitch renews it. The six most recent pitches are kept. |

**Mode** starts at **Off**. Up and Down sort pitches. Up-Down and Down-Up
turn without repeating the ends. As Played follows press order. Random
uses the song seed, so restarting a saved performance repeats its choices
in playback and WAV export. Chord repeats the whole voicing together,
keeping the lowest six pitches when it exceeds the lane count. All modes
use the shared 32 sequencer voices. **Octaves** stacks one to four copies
a tuning period apart. Unisons merge and keys above 127 drop out.

**Rate** runs from 1/4 to 1/32. A **T** marks triplets. Steps follow the
track's speed, swing and humanize settings, the meter, tempo changes
and scene ramps. **Gate** sets 1–100% of the step before release.
**Accent** plays the first step of each four at full level and the next
three at 75%. Rhythm accents and velocity variation still apply.

**Latch** keeps released notes in the pool. Release the whole chord,
then play a new one to replace it. Turn Latch off to drop released keys.
The sustain pedal holds MIDI input locally. **Retrigger → New Chord**
restarts the pattern order on the next grid point after a fresh chord.
**Free Run** keeps counting through rests. Scene entry starts a new grid
and clears held notes. Stop clears them too.

On PLAY the **right stick** steps through rates horizontally and changes
gate vertically. Right is faster and up is longer. With buttons, press
**Menu + R**, release Menu and keep holding **R** while using the D-pad.
Tap **A** to hold or release the pad position. Centre restores the saved
values. Recorded right-pad moves use these same controls while the
arpeggiator is on. Sound's Echo and Space values still set the sends.

**Record Notes** on a Tracker track with Keys / MIDI input saves the
input pitches, velocities and held durations, including pedal holds.
The usual grid and six-lane limits apply. Playback feeds these notes
through the current pattern once. Tool takes also save input hits
in the usual sixteenth bins. Switch to Tracker and leave Tool input
selected to replay them. Jam REC captures the sounding mix.

The arpeggiator replaces normal sequenced attacks, Role and Harmony
layers on its track. It reads Tracker pitches, instruments, offsets and
gates as input data. Tempo commands still work. Switch Mode to Off for
ordinary phrase effects, including **ARP** (effect 1), the original
three-tick tracker pitch cycle. **MIDI OUT** sends the generated notes
and gates on the track route. Leave MIDI Thru off when playing back to
the same piano. Keys / MIDI input sends no extra copy of the held chord.

## Sticks (and the same with buttons)

On **PLAY**, select a track and press **Start**. Try pulling the left
stick left to darken the sound. Push up to add resonance. Release to
glide back to the saved sound, or click **L3** to keep the change.
A gold dot and border mark a latch. Click again to let go. Latches
stay with their tracks across tile and page changes. Stop, focus loss
and controller removal clear live latches.

| PLAY or VIEW | With sticks | With buttons |
| --- | --- | --- |
| Cutoff and resonance | Left stick, right and up increase | Menu + L, then D-pad |
| Echo send and reverb send | Right stick, right and up increase | Menu + R, then D-pad |
| Rate and gate with [Arpeggiator](#arpeggiator) on | Right stick, right and up increase | Menu + R, then D-pad |
| Latch or release either pad | L3 or R3 | A while holding that pad's shoulder |
| Switch between FX and Steer | Menu + X | Menu + X |
| Edit or record moves | Menu + Y | Menu + Y |

**Press Menu first**, then the other button within a second. For a pad,
release Menu and keep holding the shoulder. Tap the D-pad to nudge
the point or hold to travel. Release the shoulder to spring back.
To release a latch later, enter the same combo and tap A again.

The PLAY and VIEW headers show the selected track and **STICK FX** or **STICK STEER**.
Only tracks in Steer mode have a gold **STEER** tag on their tile.
**Menu + X** switches modes. FX is the initial setting. The preference
lives in `settings.cfg`. A signed percentage shows how far a control is
pushed from its saved setting. It leaves the patch and song settings intact.
For a track-specific guide, press **Menu + Y** and then **Y**.

| FX mode | Left X / Y | Right X / Y |
| --- | --- | --- |
| All tools, including Tracker and LOOP | Cutoff / Resonance | Echo send / Reverb send |
| Active arpeggiator | Cutoff / Resonance | Rate / Gate |

Right and up increase the values. A positive send gesture brings the
corresponding shared return up to at least 35%. This lets a quick tap
ring out even with the return at zero. Other sends to the same effect
may become audible too. The boost fades after the first echo plus a
quarter second, or after half a second for reverb. Feedback stays put.
Holding **R alone** still sweeps the master filter with the left stick
or D-pad. **L alone** still repeats.

**Steer** acts while playing. If the display says **PLAY TO STEER**,
press **Start**. Hold to keep applying a force, then centre to release.
The simulation continues from its new state. Pitch, level and timing
changes can wait for the next attack or pickup. With an active
[arpeggiator](#arpeggiator), right X and Y always control rate and
gate. LOOP plays audio and has no arpeggiator.

| Steer tool | Left X / Y | Right X / Y | What to try |
| --- | --- | --- | --- |
| Tracker | STEPS / THIN/FILL | OCTAVE / VELOCITY | Move up to repeat notes in gaps or down to thin attacks. Move horizontally for ±7 scale steps. |
| Tumbler | TILT X / TILT Y | SPIN / GRAVITY | Tilt the field, reverse the polygon or pull the balls down harder. |
| Butterfly | CHAOS / SPEED | OCTAVE / VELOCITY | Sweep the orbit and lift the melody and bass together. |
| Orrery | PACE / FINE PACE | OCTAVE / VELOCITY | Shorten upcoming intervals and shift the register of the next pickups. |
| Fireflies | COUPLING / FLASH RATE | OCTAVE / VELOCITY | Bring flashes together and accent their notes. |
| Life | PLANT X / PLANT Y | ROW / PAINT | Plant a three-cell cluster. Choose a starting row and push up to paint or down to erase up to eight cells in the sounding column. |
| Pendulums | SWING / STRIKE | SPREAD / THIN | Both left axes change swing and level. Adjust spacing by ±3 scale steps. Move vertically away from centre to hear fewer bobs. |
| Double Pendulum | INNER / OUTER | DAMPING / VELOCITY | Twist the arms independently, then damp the motion or accent the crossings. |
| Rain | WIND X / WIND Y | RIPPLE / DROPS | Blow new drops across the pond. Change wave speed and vary rainfall from dry to triple rate. |
| Swarm | TARGET X / TARGET Y | COHESION / SPEED | Lead the flock, tighten the group and speed up zone crossings. |
| Rings | ROTATE / FINE TURN | HITS / CHANCE | Rotate the patterns, add or remove hits and vary the probability across rings. |
| LOOP | SCRUB / REPEAT | SLICE / CUTOFF | Shift the playhead, stutter on a beat division, jump to a cut or sweep the filter. |
| Bouncing Ball | AIM / THROW | AIM / THROW | Aim across the balls and flick down to throw. |
| Logistic Map | R / - | R / - | Sweep horizontally from 2.8 to 4.0. Centre returns to the saved R. |
| 1D Automaton | FLIP / CENTRE | FLIP / CENTRE | Flip a cell each generation. Push straight up or down for the middle cell. |
| Spring Chain | AIM / PLUCK | AIM / PLUCK | Aim across the masses and flick up or down. |
| Magnet Pendulum | NUDGE / NUDGE | NUDGE / NUDGE | Flick in any direction. |
| Sandpile | DROP X / DROP Y | DROP X / DROP Y | Add four grains each local step. Stick mode follows the selected drop rate. |
| Predator-Prey | ADD POP / ADD POP | ADD POP / ADD POP | Flick right or up for prey, left or down for predators. |
| Markov Learner | SURPRISE / SURPRISE | SURPRISE / SURPRISE | Flick for one local bar at maximum temperature. Play needs a learned phrase. |
| Battle | AIM / BIG BLOW | AIM / BIG BLOW | Flick up or down for one large blast on the next grid line. Push left or right to move the fire across the stereo field. |
| Gears | HOLD / PUSH | HOLD / PUSH | Push sideways to hold a wheel, the first at the left and the last at the right. Flick up for one bar at double speed or down for one bar backwards. |
| Pinball | FLIP L/R / LEFT FLIP | FLIP L/R / RIGHT FLIP | Up is the flipper on the side of the stick. Left and right work both flippers from one stick. |
| Growing Plant | BEND / PRUNE | BEND / PRUNE | Push sideways to widen or turn round the intervals. Flick up or down to cut the plant back. |
| Marble Run | FLIP / DROP | FLIP / DROP | Flick up to drop one more marble. Down flips the first switch, left or right the one on that side below it. |
| Billiards | AIM / POWER | AIM / POWER | Push sideways to turn the next break by up to 45 degrees, up or down for more or less strength. It stays set until the break. |
| Drum Skin | HIT X / HIT Y | HIT X / HIT Y | Push to strike the skin at that place. Hold, and the clock or the other track strikes there too. |
| Lightning | CALL BOLT / CALL BOLT | CALL BOLT / CALL BOLT | Flick any way to call the bolt at once. A cloud that is not full yet gives a softer one. |
| Tides | MOON 2 / MOON 1 | MOON 2 / MOON 1 | Push sideways to carry moon 2 along, up or down for moon 1. A full push is half a round a second. Both stay where you let go. |
| Slime Paths | FOOD X / FOOD Y | FOOD X / FOOD Y | Push to take a spot of the busiest path and carry it there. Let go and it stays. |
| Bamboo Tube | TUBE / WATER | TUBE / WATER | Push up to pour in more water, down to hold it back. Push sideways to choose one tube, or leave it in the middle for all. |
| Seashore | BIG WAVE / BIG WAVE | BIG WAVE / BIG WAVE | Flick any way to push up one big wave. It comes next. |
| Thunderstorm | CALL STRIKE / CALL STRIKE | CALL STRIKE / CALL STRIKE | Flick any way to call a strike with the charge there is. Far away the flash comes at once and the thunder later. |
| DNA | MUTATE / MUTATE | MUTATE / MUTATE | Flick down to restore, any other way to change a letter. |

From Bouncing Ball through DNA the pads share an action, except on
Pinball, where each has its own flipper. Otherwise an active right pad wins. **CENTRE TO REARM** means the flick has fired. Release
both steering axes fully before throwing, plucking, nudging, adding a
population, triggering Surprise, another blow, a push, a cut, another marble, another bolt, another wave or another strike. Release a latch first.

**Tracker** samples the pads at each local step. A scale shift starts
from the nearest scale note. Octave spans ±2 tuning periods on all
tracks with this control. Velocity moves toward 1 or 100. Thinning keeps
note-offs and tempo changes. Fill borrows the preceding attack and its
instrument from the same phrase, wrapping around, and plays a one-step
gate on a blank row. The song seed, phrase, pass, track and position
determine the choices. The original notes stay intact.

**LOOP** scrub offsets playback by up to half the region in either
direction. Repeat selects 1/4, 1/8, off, 1/16 or 1/32 from bottom to top.
Right X jumps across the clip's slice starts inside the region, or
eight equal parts if there are no cuts. While moving the head, Stretch
reads at the clip's natural tuned rate. The regular timeline keeps
running underneath. Centre to return to it. Right Y changes cutoff so
the rhythm of a held repeat stays locked to the song.

**Edit pages.** Move the left stick like the D-pad in lists, menus and
editors. Circle the right stick clockwise to increase the highlighted
value, anticlockwise to decrease it. Turn faster for larger changes.
Return to centre before repositioning. This uses the same edits as
left/right in SOUND, SONG, Rhythm and MIDI OUT, and **A + left/right**
on grids, FX and TOOL. On FX, hold
X for the original performance layer.

**Record and edit.** On PLAY press **Menu + Y** for Moves. **Y** opens
help and **B** goes back. Press **X** in Moves to record the selected
track from the top. Confirm with **A** if this replaces an existing take. Perform on PLAY. Stop with **Start**
or finish one tracker order cycle. Other tracks' moves and the master
FX pass stay intact. Save the song to keep the recording.

- Each track holds up to 1,024 changes, sampled six times per sixteenth.
  Latches and the FX or Steer destination travel with the point. A live
  pad temporarily overrides that recorded pair. The same lane plays in
  each scene, restarting at scene entry and each tracker order wrap.
- In Moves use up/down for a row and left/right to edit. On **Point**,
  hold A with left/right to jump 16 points. Edit the four signed offsets,
  the recorded destination or the latch flags. A centres an axis.
  Editing a held axis changes the whole contiguous hold. **Select + X**
  asks to clear only this track's pad lane.
- **MIDI CC 74 / 71** opts this track into brightness and resonance
  changes on an active MIDI or Both route. Centre is 64. Steer leaves
  the controls at centre. This is off by default.
- **Select + down on FX** replaces the master pass and **all**
  pad lanes together. Use Moves for a single track.

**Connect sticks.** SDL GameController mappings work automatically.
For a manual map, open **Menu → Button Setup**, highlight **Sticks**
and press **A** with both sticks centred. Follow the right and up prompts for each
stick, returning to centre each time. Click L3 then R3, or press A to
skip a click. B cancels. Existing button bindings take priority. If SDL
uses R3 for Menu, latch the right pad with Menu + R, then A.

The wizard adds a comment such as `#sticks 1 -2 3 -4 9 10` to
`buttons.cfg`. The first four numbers are signed **one-based** axes
for left rightward, left upward, right rightward and right upward.
Negative reverses an axis. The last two are **zero-based** click
buttons or −1 to skip. This example uses raw axes 0–3 and buttons 9
and 10. Learn the actual layout on your device. Axes already bound
as buttons remain buttons. Without a map the original raw axis 0
sweep stays available when unassigned.

## Wi-Fi file transfer

**Use only on a trusted home network.** Plain HTTP sends the PIN, session
cookie and files without encryption. Anyone who can see the QR code can
sign in. Keep the screen private and stop the server when you're done.

1. Connect the handheld and phone or computer to the same home network.
   Choose **Menu → Transfer**. Press **A** to start.
   **NO NETWORK - WAITING** means Transfer will start automatically when
   it finds a private IPv4 address.
2. Scan the QR code, or open the complete address including the port in a
   browser and enter the six-digit PIN. Five wrong attempts lock new
   logins for one minute. A fresh start changes the PIN and ends old sessions.
3. Choose a folder. Tap a file to download it. To upload, use the file
   picker or drop files into a writable folder. Watch the progress bar.
   **Replace?** asks before overwriting an existing file. Cancel keeps
   the original. There's no delete action. Use Refresh to see new recordings.
4. **B** returns to music. The header shows **WIFI** while serving and
   **WAIT** while waiting. **Start** plays or stops the song, **Menu + Start**
   toggles jam REC and **Y** opens Transfer help. Reopen **Menu → Transfer**
   and press **A** to stop. Transfer always starts off and stops automatically
   on exit or after 15 minutes without an active request. An idle browser
   tab can count as a client without keeping the server on.

Transfer checks the address about every two seconds, even in the
background. It prefers the network with the IPv4 default route, then
Wi-Fi, then Ethernet. Press **X** on Transfer to check immediately.
With Transfer off, **X** only shows the current address.

Stock firmware can keep the previous router's address when you switch
to a saved Wi-Fi network. While Transfer is on, it gives the firmware
about six seconds to reconnect, then asks for a fresh address if needed.
You can also **hold X for 0.6 seconds** to renew on stock firmware. Allow
30 seconds between requests. If renewal is unavailable or you still
have no address after 15 seconds, turn Wi-Fi off and on.

If the address changes or disappears, Transfer closes connections and
signs everyone out. When it has an address again, even the same one
after a disconnect, it shows a fresh URL, QR code and PIN. Scan again
or open the new URL and sign in. Retry any interrupted transfers.
Checking an unchanged address keeps your PIN, sessions and login limits.

| Browser folder | What you can transfer |
| --- | --- |
| Exports and jams | Download finished `exports/*.wav`, including stems and `jam-NNNN.wav`. Finish REC or export before downloading. |
| Samples | Download or upload `.wav` in `samples/`. Use PCM16 mono or stereo. New playable samples appear in LIBRARY after any open picker or sample job finishes. |
| Songs | Download or upload `.tfly` in `songs/`. Use `01.tfly` through `16.tfly` for the song picker. Loading is manual. Tumblefly writes `autosave.tfly` on exit. |
| My Sounds | Download or upload `.tfs` in `sounds/`. Give each patch a unique display name. Transfer its sample files separately and keep their slots. |
| Instruments | Open an instrument folder to download its manifest and WAVs. Install complete folders by card. ZIP uploads are unsupported. |

Uploads are limited to 200 MiB per file and require an additional 1 MiB
of free space. The existing playback limits still apply. WAVs over 8 MiB
are stored only. A full bank or a slot already assigned to another file
can also prevent live installation. Use a new descriptive filename for a
new recording. Replacing a sample can change every song that uses it.
My Sounds accepts up to 128 patches of 4 KiB each. Transfer slows file
I/O during playback and recording. It uses no cloud service or external
page resources.

## Record a performance

In the menu, use up/down for items, left/right for columns, **A** to select and **B** to close.

**Jam to WAV.** Hold Menu and tap Start to toggle REC, or choose **Rec Jam WAV**
in the menu. Release Menu after the shortcut. Start alone controls the song.
The header shows REC, elapsed time and any drops. Live FX, mutes, keys,
MIDI and monitored input all reach the stereo 48 kHz PCM16 file. Stopping REC
or quitting normally finishes `exports/jam-NNNN.wav`. Check the drop count
after stopping. Allow about 11 MiB per minute. On an interrupted run, copy
the `.wav.tmp` file and open it as WAV to hear through the last two-second
checkpoint. Very long takes automatically use RF64 at the RIFF size limit.

**Keys and MIDI.** Choose an enabled track on PLAY or SEQUENCE. On PLAY,
press X, highlight Tracker and press A for a note take. To teach a melody
choose Markov Learner and set Mode to Learn or Learn+Play instead.
Menu → Keys opens the pad
layout. Up, Down, Left, Right, A, B, X and Y play the first eight scale degrees
on an ordinary melodic patch. Kits can assign a different instrument
to each pad. Slice patches play the mapped hits. For chords see [Strum](#strum). For the two hands see the [Maracas map](#maracas-map).
Hold to sustain. The **Keys** header shows the track and **Menu + Y**
opens Keys help. **L/R** shifts octave or changes slice bank. **Select**
starts or ends the note take. **Menu → Leave Keys** returns to editing.
MIDI works with Keys off too. The first readable raw MIDI port drives the
track's main sound, with velocity, sustain and two-semitone bend. The MIDI
line shows the device and last note. To test with a FIFO set
`TUMBLEFLY_MIDI_GLOB` to an absolute path or glob before launch.

**Overdub.** Start the song, then tap Select in Keys or choose Menu → Record
Notes. With [Count-in](#metronome) enabled you can also do this from stopped.
Play the pads or a USB keyboard. Tap Select again, choose End Notes,
stop the song, or wait for the selected number of bars. The whole take
counts as one edit. **Menu → Undo Note Take** can also remove just the
last take after a mix change while its notes and links are unchanged.
Menu + Left reverses that removal.
Set Note Grid, Note Take and MIDI Channel on SAMPLE → Record even without audio input.
Off keeps timing to the nearest tracker tick. 1/16 and 1/8 snap both ends.
The live instrument responds immediately. The saved take uses gates for
note releases, including pedal holds. Repeated patterns are copied for the
edited occurrence. A full six-lane pattern can skip notes, reported on completion.

**Record a tool.** On Bouncing Ball, Logistic Map, 1D Automaton,
Spring Chain, Magnet Pendulum, Sandpile, Predator-Prey, Markov Learner, Battle, Gears, Pinball, Growing Plant,
Marble Run, Billiards, Drum Skin, Lightning, Tides, Slime Paths, Bamboo Tube,
Seashore, Thunderstorm or DNA, choose
**Menu → Record Notes** to capture hits as you play and steer.
If the arpeggiator is on, set its input to Tool first. The take saves
pitches, instruments and levels before harmony and arpeggiation, with a gate
of one local sixteenth. The own sounds of a weather tool are not notes and stay out of
the take. Choose Tracker to hear the take. For a fixed number
of steps use [Rec Steps](#play-and-record-a-tool) on TOOL.

## Live audio looper

Choose **Menu → Looper** or press **Select + A** on **SAMPLE → RECORD**.
First choose the USB piano,
built-in mic or other audio input on RECORD. Check Channel Mode, Input
Gain and the meters. Use headphones if you enable Monitor. You can leave
Monitor off when listening directly to the piano.

1. Set the song tempo and meter. **Menu + Up** toggles the click.
   For a lead-in, use [Count-in](#metronome) in the metronome settings.
   Choose **1, 2, 4, 8 or 16 bars** with left/right. The default is four.
2. Press **X** to record. This starts a stopped song. During playback it
   waits for the next downbeat. A configured count-in restarts the song
   and counts into the first take. B or Start cancels the count.
   A fixed length goes straight to PLAY on its closing downbeat.
   For **Free**, press X again near the end. The first take rounds to
   the nearest whole bar, minimum one. A late press trims back and
   joins playback in time. An early press waits for the boundary.
3. **X** in PLAY adds a layer from the next downbeat. It closes after
   one pass. Press **X** during DUB to finish early. The rest of that
   layer is silent. X while armed cancels the arm.
4. **A** on **Stop / Clear** stops the loop and discards any unfinished layer. The song
   keeps going. **X** rejoins it. A on Stop / Clear again asks to clear the layers.
   **Start** stops both or starts both from the top. Changing tempo
   changes the speed and pitch of the live audio.
5. **B** or **Menu** returns to the previous tab. The loop continues across pages.
   **Y** in the looper opens help. Use **Menu + Start** for jam REC.

Up/down moves between rows. Left/right selects a layer or changes its
level or mute. **A** runs Delete, Undo Last Layer or Redo Layer. Delete
asks for confirmation. A new take or deletion discards redo history.
Loop Level and Loop Mute affect the whole bus. Echo + Room Send feeds
both master effects. Jam REC includes the sounding mix, including any
live monitoring. The looper itself records only the selected input.

**Input Offset** advances each new layer by 0–500 ms, initially zero.
Use left/right for 1 ms or A for 10 ms. Record a short click in time
with the metronome and compare its replay to the click. Increase the
offset by the measured or estimated delay if playback is late. Each
millisecond shifts the audio 48 frames earlier at the recording tempo.
The beginning wraps to the end. Recheck when changing devices.

For hands-free control, press **A** on MIDI Cycle or MIDI Stop / Clear.
Pick Off, a note number or a controller. Left/right jumps 16 places,
X selects Off, A saves, B cancels. For example, choose **CC 64** to
use a sustain pedal. A press crosses 64 and the next press needs a
release. The mapped message controls the looper instead of playing a
note or sustaining the internal synth. The input channel filter still
applies. Both mappings default off. Open the looper once each session
to enable saved mappings across pages. Offset and mappings live in
`settings.cfg`.

**Bounce before switching songs or quitting.** Up from Length reaches
Bounce Loop to Sample. Press A to save a stereo PCM16 WAV of the layer
mix with levels and mutes, before master processing. Pick the new file
on a [LOOP track](#play-a-recording-with-loop) and save the song for
later playback or offline export. The editable layers are temporary.
A warning appears before discarding them, even after a bounce.

The looper reserves 54.4 MB on first open and keeps it until exit.
Every take fits the bank's 8 MiB WAV limit (43.69 s stereo at 48 kHz).
Shorter loops fit eight layers including the first. The longest fit six.
On any tab, **LOOP ▶ 3/8** means bar three of eight. The badge also
shows **REC**, **DUB**, arming and stopped states when the deck is in use.
Higher priority badges temporarily take its place.

The looper page shows the layer limit, position and seconds left for the
first take or additional complete layers. If the length won't fit,
choose fewer bars. Free closes at the last whole bar that fits.

## SAMPLE

Open **SAMPLE**. **Select + up/down** switches between RECORD, LIBRARY,
EDIT and USE. **B** stops an audition or closes a dialog. From EDIT or USE
it returns to LIBRARY. From RECORD or LIBRARY it returns to PLAY.

**RECORD.** Use up/down for rows and left/right for values. On Input, select **Built-in Mic** if available
or a USB input by name. **REMEMBERED** means the active input matches
the saved device. A gold line such as **PIANO (USB) - NOT CONNECTED,
USING BUILT-IN MIC** identifies the temporary fallback. The saved choice
survives a missing device. Press **A** on Input to rescan after reconnecting
it, or use **left/right** to switch. With no input, Resample remains available. **Use headphones before turning on
Monitor.** The speaker feeds the mic and can cause feedback. Monitoring
starts off and switches off on disconnect. Monitor Gain changes only what
you hear and what reaches a jam recording.

- **Channel Mode** defaults to Auto. When only one side reaches about
  −50 dBFS, the meter shows **M** and the active side, for example **L**. Auto uses recent activity for the meter and monitor, then
  checks the entire take for the file. Two active sides or two quiet sides
  keep stereo. Left and Right force one side. Stereo keeps both. Mono
  takes save as one-channel WAVs and play centred.
- **Input Gain** adjusts the take, meter and monitor from −24 to +24 dB.
  For **Auto Level**, press A and make the loudest sound you expect for
  three seconds. X cancels. The result targets −6 dBFS within the gain
  range. Silence leaves the gain unchanged. If **CLIP** lights up, reduce
  gain. If the mic itself clips, move farther away or lower the source
  volume. Software gain cannot repair a clipped input.
- **Duck Song on Mic** defaults on. While sampling the built-in mic, the
  song drops 12 dB to reduce speaker bleed. This also affects a simultaneous
  jam recording. The monitor stays at its own level. Channel Mode, Input
  Gain (including Auto Level results) and ducking persist in `settings.cfg`.

The stock launcher uses `amixer` when available to save card 0's
`MIC1 gain volume`, set it to 10/31 while Tumblefly runs and restore it on
exit. The stock 18/31 can clip nearby voices. Missing or inaccessible mixer
controls leave the app usable. A forced power-off can prevent restoration.

Press **A** on RECORD to arm or stop. **X** works from any recording row.
Choose Immediate, On Sound or Count In. Start Level sets a peak threshold
after Input Gain. Selecting Count In sets one bar at the current meter. Adjust Count In
to 0–12 quarter notes in /4 or eighth notes in /8.
You can set both to count first and then listen. Zero disables either
wait. **Max Length** runs from 1 to 87 seconds and defaults to 10.
The 8 MiB WAV limit fits the full 87 seconds in mono. Stereo takes
are trimmed to about 43.69 seconds when saved. **Start** plays or stops the song.

For **Resample Tumblefly**, choose 1–7 bars. Play the song with Start,
then press A on RECORD. The stereo master capture starts on the next
bar. It includes live playing and FX. Very slow, long takes stop at the
8 MiB stereo sample limit (about 43.7 seconds). A or stopping the song cancels an
unfinished pass. Each completed take goes to the shared library. You can
record several takes before changing a track.

**LIBRARY.** Up/down picks a sample, newest first, followed by the
read-only factory sounds and installed sound-pack WAVs. Duplicate pack
files before assigning them with USE. LOOP can select them directly.
Numbers under On Tracks identify tracks in
the current song. Left/right chooses an action. A runs it.

- **Play** or X auditions the file. B stops it. Auditions reach jam REC.
- **Rename** uses the D-pad to select letters, digits, space and dash.
  A types, X erases, Start saves and B cancels. Names have up to 12 characters.
- **Duplicate** makes a new user WAV, including from a factory sound.
- **Delete** needs a second A. B cancels. The current song and its undo
  and redo steps protect WAV slots referenced by any patch, even an
  unassigned patch.
  **Other saved songs can lose sounds if you delete their WAVs.**

**EDIT.** Up/down moves through the left column, then the right.
Left/right adjusts a setting. Start and end are frame numbers, with the end
excluded. Zoom follows the last selected marker. A step is 10 ms at 1×
and shrinks as you zoom. Hold L or R while moving for a single frame.
X plays the marked source region. Choose Normalise, Reverse, Fade In,
Fade Out, fade length and gain. **A applies the settings to a new WAV.**
The original stays intact. Press **A** on **Undo** to return to it.
The edited copy remains available.

For slices, set Equal and 2, 4, 8 or 16, or use Transient with that
maximum and adjust Sensitivity. Blue lines show the cuts. Go directly
to USE for a slice instrument. Applying other edits recalculates cuts on
the new WAV. Moving to another sample resets the markers.

**USE.** Left/right picks a mode. Down reaches the destination track
and any grain controls. Press A to assign the sound. Use the track's
tool, Keys, MIDI or Tracker to play it. Save the song to retain it.

| Mode | Playback |
| --- | --- |
| One-shot | Fixed pitch. A short tap plays the whole file. |
| Pitched | C4 is the original pitch. An octave up doubles playback speed. |
| Looped | Pitched playback from the beginning, then repeat between the edit markers with a short crossfade. |
| Granular | Adjust position, size in milliseconds and density. |
| Slices | Chromatic hits from C3 (MIDI 48), repeating beyond the mapped notes. Keys uses L for the first eight and R for the next eight. |

## Sample your keyboard

Connect a keyboard that accepts MIDI and sends USB audio, or connect its
line output to an audio input. Choose the sound on the keyboard, lift the
pedal and stop song playback. Try a short range first, such as C4–C5.

1. Open **SAMPLE**. On **SAMPLE → RECORD**, press
   **Select + X** or move up from Record to **Auto-Sample** and press **A**.
   **Y** opens help. Monitoring switches off.
2. Check **MIDI Out** and **Audio In**. Tumblefly tries to match the card
   name and otherwise prefers a USB input. Choose the receiving
   channel, initially 1. The song's routing stays unchanged. Use **A** for
   lists, up/down to browse, left/right to jump, **A** to choose and **B**
   to go back. Reopen a list after connecting a device.
3. Move up/down through the settings and left/right to adjust them.
   **A** on Low Key or High Key opens a note list with octave jumps.
   Steps of 3, 4 or 6 semitones include both endpoints. The default
   A0–C8 by minor thirds gives 30 keys. Choose one velocity (90), two
   (55 and 115) or three (40, 80 and 120).
4. Set **Hold** (0.5–10 seconds) and **Tail** (0–5 seconds after release).
   For piano start with 3 and 1.5 seconds. Leave **Sustain Loop** off
   for piano or turn it on for steady sounds such as organ. The default
   single layer takes about 2 minutes 19 seconds and 25 MiB. Three layers
   need about 7 minutes and 74 MiB. Extra silence waits and saving add time.
5. Press **A** on **Name** to change the suggested folder name. Use the
   D-pad, **A** to type, **X** to erase and **Start** to accept. Press
   **Start** from setup or **A** on Auto-Sample to begin. Keep the room
   quiet for microphone capture. Watch the input bars, current key and
   velocity. **B cancels the run and discards all takes.** The app sends
   note-off, releases sustain and sends All Notes Off. A physically
   disconnected instrument may need its own reset.
6. After saving, return to **SOUND → Preset → INSTRUMENTS** and choose
   the name.
   Use an internal audio track to hear it. Save the song or use
   [Save As My Sound](#my-sounds) for a variation. LOOP uses individual
   WAVs and keeps its own picker.

AUTO-SAMPLE records raw stereo, independent of the ordinary Record gain,
channel mode and start threshold. It waits for quiet, aligns attacks with
5 ms of pre-roll and sets **one gain for the entire instrument** from its
loudest peak. This lifts quiet USB audio while retaining differences
between notes and velocities. If you see CLIP, lower the source level.
For a missing note check the keyboard range, receiving channel, input
selection and level. A failed run leaves no playable partial instrument.

Keep the complete `instruments/<name>/` folder in the data directory with
your songs and saved sounds. The app loads up to 32 instruments and
128 MiB of instrument PCM at startup. No recording slots are used.
The closest key and velocity layer play across the keyboard. Tone,
envelope and tracking remain editable. **NO INSTR** means a folder is
missing, incomplete or over the bank limit. A triangle plays in its place.
Saving keeps the folder reference. Restore the folder and restart.

## Grid controls

Use **Menu** to jump to SEQUENCE, CHAIN, PHRASE, MODS or FX.

Hold the modifier first. D-pad directions repeat when held. The mint highlight marks the cursor and the
gold arrow follows playback.

| Action | Handheld |
| --- | --- |
| Move between rows and columns | D-pad |
| [Undo / redo a song edit](#undo-and-redo) | Menu + left / right |
| [Edit the selected step](#ratchets-and-step-conditions) on Phrase | Select + A |
| Hold for Fill | Menu + A |
| Decrease / increase by one | A + left / right |
| Increase / decrease by a larger amount | A + up / down |
| Previous / next tab (group on FX) | Select + left / right |
| Reset a field, clear a link or clear a note | A + B or Select + B |
| Insert note-off in an empty note cell | A + B or Select + B |
| Audition the selected step while held, or tap tempo on the SEQUENCE BPM row | X |
| [Toggle metronome / tap tempo](#metronome) | Menu + up / down |
| Open metronome settings | Hold Menu + up |
| Show or close help | Y |
| Play from the selected SEQUENCE row or stop | Start |
| Loop the selected phrase from stopped | A + Start |
| Back or cancel | B |
| Open the quit prompt after one second | Menu or Select + Start |

### Play an external instrument

1. Connect the instrument by USB. Choose a track on PLAY, open
   **Song → MIDI OUT** and press **A**. Alternatively, on **SEQUENCE**, select a track
   and press **Select + X**. Both routes open the same editor.
2. Move **up/down** to Device, press **A**, choose the port and press **A**
   again. A port might appear as **PIANO.0**.
   The number after the dot identifies the raw MIDI device
   on that card. The list updates every second. **X** rescans from MIDI OUT.
3. Choose **Both** on Output to hear the track and piano together. Try
   channel 1 and GM program 1, or leave the program on Keep to use the
   current sound. Press **Start** to play or stop. Switch to **MIDI** for
   the external sound alone. **Internal** is the default.
4. Use **L/R** for another track, **Y** for help and **B / Menu** to go back.
   Use **left/right** to change a value. **A** opens a device, channel or
   program list. In lists use **up/down** to move, **left/right** to jump,
   **A** to confirm or **B / Menu** to cancel.

Routes apply throughout the song, including scenes.
Give each track its own channel (1–16) on a device. If two enabled tracks
share a channel, the lower track number owns it. The other displays
**Channel in use**. **LOOP** tracks always play audio and have no MIDI notes.
A MIDI-only track is silent here even when its device is missing. Only
the internal mix reaches effects, REC, tape, WAV exports and stems.
Offline export never opens a MIDI device.

- **GM Program** uses General MIDI numbers 1–128 and names for selected
  sounds. The wire uses 0–127. Keep skips program changes. Sound selection
  depends on the receiver's bank and MIDI settings. Track volume follows
  Song level on CC7. CC10 follows the instrument's Pan setting, so the
  latest patch wins on a multi-instrument track.
- **Delay** adjusts each device from −5 to +100 ms around a 5 ms scheduling
  lead. Increase it if the external notes sound early. **A** resets it to
  zero. This setting lives in `settings.cfg` and is shared across songs.
- **Clock Out** sends Start, 24 ticks per quarter note and Stop once per
  routed device. It follows tempo changes independently of swing. It
  defaults off and is stored in the song.
- **MIDI Thru** starts off each session. Leave it off when using the same
  piano for input and output. Turning it on forwards incoming notes,
  velocity and sustain (CC64) through the selected or armed track. Avoid
  routing the receiving device's output back into the input. Gamepad Keys
  work with Thru off. External pitches are integer 12-TET notes. Pitch
  bends, microtuning and continuous slides stay internal.
- **Stop** releases held notes, lifts sustain and sends All Notes Off on
  the channels in use. Scene changes cut over to the incoming notes even
  during an internal audio fade. After a disconnect, check the device name
  and channel before restarting. If a cable is pulled with a key down,
  the receiver may need its own panic or reset.

The reader opens the first readable raw MIDI node with `O_RDONLY`. The
writer opens each selected node separately with `O_WRONLY`. Both use
`O_NONBLOCK`. Tumblefly matches the card identifier from
`/proc/asound/cards` and the device number, falling back to the node
name when card information is unavailable. The duplex test uses a raw
pseudo-terminal. Check physical duplex operation on the intended hardware.

### Edit an instrument

Open **SOUND** for the track's main instrument. To edit another voice
of a Tracker kit, select its step and lane on PHRASE and press **Select + X**.
The heading identifies that instrument. Edits apply to its uses on this
track. Shared links are copied as needed to protect other tracks.

Below **All Settings**, tap **A** on Engine for the grid. Choose with the
D-pad and **A**, or open presets with **X**. Left/right steps through values.
Up/down moves between envelope, cutoff, resonance, filter type and engine
controls. Hold A with up/down for coarse edits. Hold X here to preview.

**Gain** sets the sound level from 0 to 100%. **Trim** just below it
adds −12 to +24 dB after Gain and its modulation. Try +3 dB to bring a
quiet recording forward. Left/right changes 1 dB, **A + up/down** changes
10 dB and **Select + B** resets Trim to 0 dB. Press **Y** on the row for
help. Large boosts can push the mix into the limiter or soft clip.

Trim affects playback on all 20 engines and LOOP, including the signal
sent to Echo and Space. It applies on the next note, or during playback
for LOOP. Track Volume still mixes the whole track. Input Gain and Auto
Level still control recording. My Sounds and songs keep the setting,
including for auto-sampled instruments. Fresh presets have individual
levels. Existing songs keep their saved levels.

**Filter** applies to all 20 engines and to LOOP. LP keeps frequencies
below cutoff, HP keeps those above it, BP emphasizes a band around cutoff
and Notch removes that band. Ladder is a warmer four-pole low-pass with
a soft drive stage. Resonance emphasizes the cutoff region. The cutoff
and resonance modulation destinations, LFO routes, left XY pad and
optional MIDI CC 74 / 71 output work with every type. The master filter
is separate. Existing songs start with LP.

The first seven engines are Sine, Pulse (adjustable width), Saw, Triangle,
Noise, FM (ratio and index) and Sample. The other engines have their own
controls below Filter.

| Engine | Try this |
| --- | --- |
| Pluck | Change Pick Position for a softer center or sharper edge. Increase Stretch for metallic overtones. Below Stretch, raise Palm Mute to shorten the note and damp high harmonics. |
| Drum | Tap A on Model to pick a drum or cymbal. Try Pitch Sweep, Click and Drive on a kick. Continue down past Length for Choke and model controls. |
| Wavetable | Set Position to 50. On Mods route LFO 1 or a Butterfly axis to WAVE POS on that track with amount 40. |
| Supersaw | Set Saws from 1 to 7. Mix brings the detuned voices in around the center saw. Stereo Spread separates them. |
| Organ | Set five harmonic levels, then add Key Click and Rotary motion. |
| Mallet | Choose Marimba, Vibes, Glass or Bell. Hardness adds upper modes and Ring extends the decay. |
| Granular | Choose a sample slot. Adjust Grain MS, Density, Position, Spray and Semitones. Try modulating GRAIN POS and DENSITY. |
| Ensemble | Spread detunes the section. Chorus adds slow movement. For strings, raise Attack. For brass, lower Cutoff and add Bite for a bright attack. |
| Voice | Vowel moves through A, E, I, O and U at 0, 25, 50, 75 and 100. Breath adds air. Size spreads the singers apart in pitch. |
| Pipe | Breath adds turbulence to a resonating air column. Overblow moves the jet toward the second harmonic. |
| Membrane | Tension tunes the skin. Damping shortens the ring and Strike brings out the higher modes. |
| Analog | Two oscillators plus a lower octave. Turn up Sub and Pitch Drop for a booming bass. Glide slides from the last note on this track and patch. Drive adds harmonics. |
| Chip | Choose Pulse, Triangle or Noise. Duty selects four pulse widths. Crush holds each quantized sample for longer. Try a short release with the arpeggiator. |

**Drums and cymbals.** Kick and Snare have a Trigger control for a fixed
attack over a velocity-sensitive body. Snare also has Rimshot for shell
ring. Tom Tuning raises the pitch from the large floor tom to Octoban.
Zero restores the original tom. On Crash, Ride Bow, Ride Bell, China,
Splash and Stack, raise Size to lower the pitch and Brightness to
bring out the wash. Click sets the stick attack. Body adds weight.

**Choke** defaults to Off. Match group 1–4 on sounds on one track to
cut the older sound in 3 ms, even across lanes and Keys. Try 1 on both
main hats and Off on X-hat. Keep crashes on separate lanes with Choke
off for overlapping tails. A new hit on one lane replaces its old voice.
My Sounds saves these controls and Palm Mute. The amp stays on the track.

**Play a recording across the keys.** Choose Pitched on SAMPLE → USE and
assign the track. Open SOUND → All Settings and
set Root Note to the pitch you recorded. Key Track at 100% follows the
keyboard, 50% moves half as far and 0% keeps the original pitch. Turn Loop
on to repeat the region between Loop Start and Loop End while a note rings.
These are percentages of each file, with a short crossfade at the wrap.

For multiple recordings set **Zones** to 2–4. The first slot covers the
lowest notes. Each additional zone begins at its **From** note, inclusive,
with its own slot and root. Keep the three splits in ascending order,
including inactive ones. Move the higher splits first if you need more
room. Scroll down for the remaining controls. Save the song and keep
the WAVs in their assigned slots. The bank is shared between songs.

### Bowed strings

On **SOUND**, press **A** on Preset, choose **Strings** and load **Solo Violin**.
Try **Violin Section** on the same music for a small ensemble. **Viola**,
**Cello** and **Violone 16'** use lower body resonances. Enter sounding
notes, including the lower octave for a violone doubling a cello line.
For a rain accompaniment, put **Pizzicato** on two quiet tracks and
alternate their notes. Existing songs keep their saved Pizzicato levels.

Scroll down through **All Settings**. Use **A + left/right** for small
changes, **A + up/down** for larger changes, **Select + B** for the
default and **Y** for help. Hold **X** to preview.

| Control | What to listen for |
|---|---|
| Stroke | Détaché gives each note a fresh bow. Spiccato shortens the contact. Sautillé alternates weight and rebound. Legato joins notes as described below. Bridge brings out upper partials. |
| Position and Rosin | Move from the fingerboard toward the bridge for a brighter tone. Raise Rosin for a scratchier attack. A higher note level also gives a brighter, noisier start. |
| Body | Choose violin, viola, cello or bass resonance. |
| Players and Spread | Choose one to three players per note. Spread detunes the two outer players up to about six cents either way. One player stays centred. |
| Vibrato | Sets maximum depth from zero to 20 cents. In Keys, push the left stick up while holding notes. In MODS, send an LFO to Bright on this track. Positive pressure brings in a 5.5 Hz vibrato around the written pitch. Release pressure to return to a steady tone. |
| Ring | Adds open D and A resonances. Try **Viola d'amore** on D4 and A4 with a long Release. A short Release also cuts the sympathetic tail. |

**Write a slur.** Pick separate instrument slots in the PHRASE instrument
column. On a step, press **Select + X** to edit its sound. Put Solo Violin
in the first slot and Violin Legato in the second. For adjacent sixteenths
set the first note's **GAT** to 7 ticks. The second note arrives on tick 6
with one tick left, taking over the same bow. Repeat GAT 7 for each further
join. Match Body, Players and Ring on/off between slots. A rest, a scene
cut or a missing overlap gives the next note a fresh attack. A slur changes
pitch directly. Use the Pitch effect on a continuation step for a slide.

**Write a trill.** Reserve lanes 1 and 2. Put the main note at offset 0
and its neighbour at offset 3, both with GAT 4. Use Legato after the first
attack. The same lane has priority, then its partner for offset notes.
Reserve lanes 3 and 4 for a second line or use lanes 1 and 3 for a double
stop. Lanes 5 and 6 form the last pair. For separate strokes try GAT 4–5
with détaché and 2–3 with spiccato. X2 gives two new attacks per step.

Inside a busy arrangement watch the CPU meter. Start with two players for
each section and leave headroom for releases, chords and scene fades.
The [listening guide](reports/TF-M56a-LISTEN.md) includes short
comparisons and the first eight bars of Winter.

### Plucked strings, keys and percussion

On **SOUND**, press **A** on Preset. Move left/right to the group and
up/down to a sound. Press **A** to apply it. Scroll past **All Settings**
for that model's controls. Hold **A** and use left/right for fine edits
or up/down for large changes. **Select + B** resets a control, **X**
previews and **Y** opens help. Save a patch with **Save As My Sound**.

| Group | Instrument | Playing and editing |
|---|---|---|
| Mallet | Timpani, Soft, Hard | Enter the sounding note. Strike sets mallet edge. Damping shortens the tuned ring. Release controls how quickly a gate stops the tail. |
| Keys | Fortepiano, Grand | Hammer sets hardness. Higher Level also brightens the note. Unison adds beating from C2 up. Board rounds off the attack. Damping shortens the held note. |
| Pluck | Mandolin, Theorbo, Archlute | Course sets detuning. Zero selects one string. Split is the first paired MIDI key, from 0 to 100. Below it, long single basses ring. Pick moves the contact point. Palm softens and shortens the note. Ring extends the decay. |
| Pluck | 11-String Guitar, Classical Guitar | Both use single strings. Compare the longer release of the 11-string with the shorter six-string sound. Try the open basses in [Courante](#courante). |
| Pluck | Harp | Try the same sweep as Moon harp with a little more Damping. Use Pick Position and Stretch to change the overtones. |
| Keys | Gedackt 8′, Principal 4′, Fifteenth 2′, Chamber Plenum | Harmonics 1, 2 and 4 sound at the played pitch, one and two octaves above it. Add 3 or 6 for colour. Click and Rotary start at zero. Keep Level fixed and shorten GAT for a breath. Very high ranks fade out at the playback limit. |
| Mallet | Celesta, Glockenspiel | Hardness brings out the strike. Ring sets the decay. Vibes with a short release gives Celesta its damper. Crystal gives Glockenspiel a longer, brighter tail. |

**Timpani roll.** In PHRASE enter F2 on alternating lanes for a bar.
Use X2 on each step, then try X3. Ramp Level up and back down. Try C3
for the answering fifth. A repeat on the same sounding pitch excites
the ringing head again. Leave room for the other lane to decay. Use a
second slot with Release around 18 ms for an abrupt stop. Omit RTR
when using repeats.

**Mandolin tremolo.** Repeat a note on one lane with X2 or X3. Pick
direction alternates automatically. A double course still uses one lane.
Theorbo pairs from MIDI 52, Archlute from 43. Give open basses their
own lanes and use a shorter GAT on the stopped notes.

**Keyboard overlap.** Play a six-note broken chord on successive lanes.
Give the notes long gates, or hold them until an OFF on each lane.
This approximates pedal overlap. There is no sympathetic pedal model.
Compare the shorter Fortepiano with Grand on repeated keys at Levels
40, 70 and 100. Try the same rotating lanes on Harp.

### Llanos instruments

Choose **SOUND → Preset**. All six sounds run without a sample pack.
The tuning examples use A440 and twelve equal steps per octave. Loading
a preset keeps the song tuning and the track effects.

| Group | Sound | Try this |
|---|---|---|
| Pluck | Arpa Llanera | Play the lead across three lanes so the high strings overlap. For bordoneo save a second patch with **Trim +4 dB** for the low part alone. Compare C2, E2 and A1 with and without the bass. Keep the lead at the original trim. |
| Pluck | Cuatro | Use **Strum**. Open strings in lane order are A3 D4 F♯4 B3. The fourth returns below the second. |
| Pluck | Tiple | Four courses of three metal strings. Try Down on D, Up on G, then a stopped A7. **Course** controls detuning. Zero leaves the centre string. |
| Pluck | Bandola Llanera | Start with A2 D3 A3 E4. Alternate picks on one lane with Course at zero. For jalao put a shorter, louder answer on a second lane with its own Snap setting. |
| Drums | Maracas | Use one patch for both hands. No kit setup is needed. |
| Bass | Bajo Llanero | Play short notes from E1 to G3. Shorten GAT before the low harp answers. |
| Pluck | Requinto | For a Piedemonte bandolín line, play one note per triple course. Try a quick reply with Snap 76. |
| Pluck | Bandola Andina | Use the upper four courses for live shapes. Use Custom for a six-course sweep. |
| Drums | Furruco, Carraca, Tambora | Open [Keys](#llanos-percussion) and hold a stroke, scrape the teeth or alternate head and aro. |

For **guitarra**, use **Classical Guitar**. Try Down and Up at 9 ms
with Stop on every third stroke. For **guitarro** accompaniment,
use **Tiple** on the same steps. For **bandolín**, try **Requinto**
when you mean the small melodic tiple, or **Mandolin** for the sound
of paired strings. Local names overlap. See the
[regional accounts and tunings](reports/TF-M67c-REPORT.md#instrument-choices)
and [listening exercises](reports/TF-M67c-LISTEN.md).

#### Snap

Under **SOUND → All Settings**, find **Snap** below Palm Mute on
ordinary Pluck or below Ring on Courses. Start at 50 and try 90 on the
low harp copy. Play the same string at Level 40, 70, then 100. Up to
45 the attack stays clean. Above that the pitch starts high and settles
as the contact buzz dies away. Snap ranges from 0 to 100 and defaults
to 0. **Select + B** resets it. Save the patch to keep the setting.

#### Strum

In Advanced **PHRASE**, choose an empty step on a plucked track.
Press **Select + A**, then **Up** from the first row to **Strum**.
Press **A** to open the shapes. Move **Up/Down** between Shape,
Direction, Spread and Stop. Change a value with **Left/Right**.
Hold **X** to listen. **Y** opens help. Press **A** to apply in one
edit or **B** to cancel. Check the pitches before confirming a replacement.
**Select + B** on Strum removes the gesture and keeps the cells.

Down plays lanes 1 through 4. Up reverses them. Spread measures the
whole stroke from first string to last, 1–24 ms. At the default 9 ms the
four attacks fall at 0, 3, 6 and 9 ms. A short gate or the next step
can squeeze them together. Open strokes start with GAT 8. Stop damps
the previous strings and uses GAT 2 and a short palm mute. The patch
stays unchanged. In Steps, **U 09 CUT** means Up, 9 ms, Stop on.

| Shape | Cuatro frets | Tiple, Requinto or top four guitar strings | Andina upper four |
|---|---|---|---|
| D | 0 0 0 3 | 0 2 3 2 | 2 0 0 2 |
| G | 2 0 1 0 | 0 0 0 3 | 3 2 0 0 |
| A7 | 0 2 1 2 | 2 2 2 3 | 5 4 2 0 |
| Dm | 0 3 3 3 | 0 2 3 1 | 1 0 0 2 |
| Gm | 1 0 1 3 | 0 3 3 3 | 3 1 0 0 |
| Em | 2 2 1 0 | 2 0 0 0 | 0 2 2 0 |
| Am | 0 2 3 1 | 2 2 1 0 | 0 3 2 2 |
| Open | 0 0 0 0 | 0 0 0 0 | 0 0 0 0 |

Tiple uses the [modern four-course tuning](https://en.wikipedia.org/wiki/Tiple#Colombian_tiple).
The three wires in each course sound D4 D3 D4, G4 G3 G4, B4 B3 B4
and E4 E4 E4. Enter the middle pitches D3 G3 B3 E4. A strum assigns
the octave wires by physical position. A single note outside a strum
uses the unison course from E4 up.

Requinto uses the [modern C layout](https://repository.udistrital.edu.co/server/api/core/bitstreams/c8fe9fea-8b20-4503-b465-1a7e5bd19251/content#page=49).
Enter **D4 G4 B4 E4** in that order (MIDI 62 67 71 64). The last
course returns below B4. All four courses have three unison wires.

For [16-string Bandola Andina](https://www.labella.com/product/bc100-bandola-de-colombia/),
enter **F♯3 B3 E4 A4 D5 G5** (54 59 64 69 74 79) on six lanes.
The first two courses are pairs. The rest are triples. Named shapes
start on E4. The synth uses the note to infer string count, so a low
course fretted up to E4 or above also plays as a triple. On both patches
**Course** adjusts the detuning and zero leaves one wire per note.
**Split** sets the first key with multiple wires.

**Custom** reads up to six occupied lanes in order, including doubled
pitches. Use one instrument and one offset. Give each note a positive
GAT and edit Level and gate length independently. Changing Stop resets
the gates. Leave unrelated parts on another step. The gesture follows
the phrase wherever it is linked. Try the same Fill condition on every
lane for a single fill, or separate chances to leave out strings.
Repeats, RTR, mixed offsets, an active arpeggiator, added Harmony or
a Role can bypass the stroke. Steps shows **BYPASS** and playback
uses the cells. Open Strum for the reason. Quill and tangent stops
use their own playing controls.

**Play live.** On the track, set **SOUND → All Settings → Track Keys**
to **Strum**, then open **Menu → Keys**. Choose D, G, A7 or Dm with
**Up**, **Down**, **Left** or **Right**. **L/R** switches to Gm, Em,
Am and Open. The selected shape appears above the pads. **A/B**
play Down/Up at 9 ms. **X/Y** play stopped Down/Up. Release to lift
the group. A new stroke replaces it. **Menu + Y** opens help.
**Menu → Leave Keys** returns to editing. Set Track Keys to **Notes**
for the ordinary pads. This choice lasts for the session on that track.

**Select** starts or ends a note take. Each stroke uses four of six live
voices. If held or sustained notes leave too few free, the stroke is
skipped. Each recorded chord snaps to the grid once. It needs an empty
step and four consecutive lanes free for its gates. A conflict or lack
of space for a linked copy skips the entire chord. Undo removes the take.

#### Maracas map

| Keys | Up | Down | Left | Right | A | B | X | Y |
|---|---|---|---|---|---|---|---|---|
| MIDI | 60 | 61 | 62 | 63 | 64 | 65 | 66 | 67 |
| Hand | R down | R up | L down | L up | R accent | L accent | R sweep | L sweep |

These are fixed hand gestures, including through octave changes and
scene transposition. Other pitches give a dry right hit. Use lane 1 for
right and lane 2 for left. A fresh stroke interrupts its own hand.
Hold X and play B over the sweep, or shorten the sweep gate for a
lateral swish. Try X2 or X3 for floreo. Under **All Settings**, Seeds
changes impact density, Shell shifts the resonances, Drag lengthens
the hit and slows the sweep, and Contrast separates the hands in tone.

#### Llanos percussion

Choose **SOUND → Preset → Drums**, then **Menu → Keys**. Each
instrument uses one sound slot. **Menu + Y** shows the pad map.
In PHRASE use the same MIDI codes. Octave and scene transpose leave
the strokes in place. Outside 60–67 you get the first stroke.

| Instrument | Up, Left, A, X (60, 62, 64, 66) | Down, Right, B, Y (61, 63, 65, 67) |
|---|---|---|
| Furruco | Rub the rod | Rub the rod |
| Carraca | Strike the jaw | Scrape along the teeth |
| Tambora | Hit the head | Hit the aro or shell |

For **Furruco**, hold a pad or lengthen GAT for a longer bass stroke.
Raise Level to increase pressure. For **Carraca**, try GAT 6 on the
strike and 36 on the scrape. A higher Level moves faster over the teeth.
These held strokes sustain until release even with Sustain at zero.
For **Tambora**, place the aro on a second lane so the head can ring
under it. Use **Select** in Keys to record during playback.

### Winds and brass

On **SOUND**, press **A** on **Preset**. Move left/right to **Winds**
or **Brass**, up/down to a sound and press **A**. The picker labels the
three models JET, REED and LIP. **Concert Piccolo** is in Winds. The
original Piccolo and Jet flute remain in Lead. The new sounds use
concert pitch throughout. Natural horns and trumpets accept any note.
Choose the partials of the desired crook when writing a natural call.

Scroll into **All Settings**. Use **A + left/right** for fine changes,
**A + up/down** for larger changes, **Select + B** to reset a field,
**X** to preview and **Y** for help. Changing Engine removes the model.
Save a variant with **Save As My Sound**.

| Model | Sounds | What the controls do |
|---|---|---|
| Air jet | Sopranino Recorder (flautino), Alto Recorder, Traverso, Flute, Concert Piccolo | Breath adds air noise. Overblow mixes in the octave as pressure rises. Register raises its starting share. |
| Reed | Oboe, Bassoon, Clarinet, Contrabassoon | Bore raises the two resonance frequencies. Reed opens the tone. Air adds noise. Break at 0 gives a double reed. Above 0 it sets the start of the single reed transition at MIDI key 12 + Break. Clarinet starts at F4 and adds even harmonics over six semitones. |
| Lip | Natural Trumpet (clarino), Natural Horn, Trumpet, Horn, Trombone | Bell raises the resonances and adds bite at high levels. Bloom slows the opening. Settle starts the pitch a little flat and controls how long it takes to centre. Slide sets the duration of a connected glide, 3 ms per unit. |

**Tongue** sets the initial pulse. Higher note levels give a stronger,
brighter sound. In **Keys**, raise the left stick while holding a note to
increase pressure. To write a swell, route a slow LFO to **Bright** in
MODS. The larger of stick and positive Bright controls intensity and a
5.5 Hz vibrato. **Vibrato** sets its maximum depth up to 20 cents.
Clarinet starts at zero, so pressure changes colour without a pitch wobble.

**Tongued or slurred.** Load the same sound in two instrument slots.
In PHRASE press **Select + X** on the arrival slot and set **Attack Type**
to **Slurred**. Use GAT 7 on the previous sixteenth, or GAT 13 an eighth
before the join. The extra tick lets the next note inherit the sounding
air column and envelope. Match Breath and Register on jets, Bore and
Break on reeds, Bell and Settle on brass. Keep the same underlying engine.
Use the same lane, or its partner for offset ornaments as in
[bowed strings](#bowed-strings). A gap, cut, unmatched sound or repeated
hit starts a fresh attack. Try GAT 2 for short bassoon notes.

**Trombone.** Leave Slide at zero for a direct pitch change. For a
glissando, set Slide to 100 in the Slurred slot and join two notes a
fifth apart. The change takes 300 ms. A fresh attack never glides.
For a written bend use signed PITCH on empty continuation steps.

The [listening studies](reports/TF-M56b-LISTEN.md) include editable
examples and the opening tutti of Brandenburg Concerto No. 2.

### Baroque keyboards

On a Tracker track, press **A** on **SOUND → Preset**, choose
**Baroque** with left/right and a preset with up/down. Press **A**.
The eight presets are synthesized Pluck stops. Try F1 through F6.

* **Harpsichord 8'** has one choir. **8'+8'** adds another 4 cents
  sharp, 3 ms later. **8'+4'** adds a quieter octave. Release a key to
  hear the jack return and the string damp.
* **Harpsichord Lute** uses Palm Mute to shorten and soften each note.
  **Spinet** picks closer to the end of the wire. **Virginal** moves
  toward the middle for a rounder sound.
* On **Clavichord**, a harder attack brings out more high partials.
  In **Keys**, hold a pad and push the left stick up to lean on the
  tangent. The pitch rises slightly and rocks with the pressure.
  **Clavichord Bebung** starts with gentle vibrato already applied.
  For sequenced playing, route an LFO to **Bright** on this track in
  **MODS**. Positive values add pressure. Use the plain Clavichord for
  a route that can return all the way to zero.

In **All Settings**, **Register** switches between the five mechanisms.
**Vel Sens** at 0 gives every sounding note the same attack level.
At 100 the note level controls touch. Changing between quill and tangent
restores the corresponding default. **Pick Position** shifts the colour
of the quill, and **Palm Mute** adds felt damping. Stretch applies only
to ordinary Pluck. Press **Y** for help.


### Enable or disable a track

SEQUENCE shows all eight columns. Disabled columns are grey and labelled **OFF**.
Open TOOL. Choose a track with left/right,
then move down one row to **Track On/Off**. Use **A + right** to enable or
**A + left** to disable it. This lets you restore a particular track out of
order. Entering a pitched note on PHRASE also enables its track.

### Play and record a tool

- **Select + up** jumps to TOOL from SEQUENCE, CHAIN or MODS.
- On TOOL, left/right changes tracks except on Song Scale, where it cycles
  scales. Up/down chooses a field. Tap **A**
  on the first row for the same tool picker as PLAY. Hold **A + left/right**
  to cycle types directly. Tap **A** on Song Scale for the [scale picker](#choose-a-scale).
  On other rows hold **A** with the D-pad to edit.
  Song root, scale and seed apply to all tracks. Restart playback to
  repeat the seeded drops, density choices and sample-and-hold sequence.
- Tumbler assigns each wall a scale degree. Timing can play hits immediately or on the
  next sixteenth or thirty-second. Spread distributes balls over successive octaves.
  Butterfly uses X for pitch, Y for filter movement and Z for velocity and FM depth.
  Density thins the melody. Bass follows wing changes. Twin adds a second orbit.
- On Mods, edit tool, destination track, parameter and signed amount. Zero amount
  mutes the slot. Below the routes, choose each LFO's shape, free rate and cycle length
  in sixteenth notes. Zero length uses the free rate.
- Set **Rec Steps** (1–256). While the song plays, press **Select + down** on TOOL.
  A single take captures the next N sixteenth boundaries. Stopping early cancels it.
  The result goes into unused patterns on the first free row of that track starting
  at the selected song row and wrapping around. The message gives the row in hex.
  Save the song to keep it. Switch the track to Tracker to play the take in the song,
  or loop a linked phrase directly. Recording keeps notes, levels, instruments and
  gates. Live movement of controls and twin panning are outside the note data.
- On Phrase, **Select + up/down** switches among six note lanes. Blue squares show
  other populated lanes. Set Phrase Lock on TOOL for in-key playback without
  rewriting the stored notes.

### Let a battle play

**Battle** plays the event list of a recorded space match. A song carries at
most one list, and every Battle track can listen to it. A song without a list
shows **NO BATTLE IN THIS SONG** and the track stays silent.

The picture shows the match falling towards the line where it sounds. Across
is left to right, colour is the kind, size is strength and closeness. Kinds
this track does not hear are grey. The line and the lamp below light up with
every note. **FIGHT** is the slow intensity, **BLOW** the last big hit. Both
are also [modulation](#modulation-and-step-effects) signals.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Shot Bursts, Launches, Missile Hits, Small, Mid and Large Blasts, Station Hits, Station Lost, Gate Jumps | On, Off | The kinds this track hears. **X** steps through everything, shots, missiles, blasts, big blows, and stations with gates |
| Clock | Seconds, Tempo | Seconds keeps the match in real time at any BPM. Tempo stretches it with the song |
| At The End | Stop, Repeat | Stay silent after the match or start it again |
| Snap | 0–100% | 0% is the true moment, 100% the nearest grid line |
| Grid | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | The lines notes move to, following swing and track speed |
| Gap | 1–16 lines | The smallest distance between two notes. The strongest event of each gap plays |
| Longest | 1/16–32/16 | The longest note. Shots are short, big blasts ring |
| Pitch | Figure, Left-Right, Strength, Root | Figure repeats a seeded pattern with the bar. Left-Right and Strength follow the event, stronger is lower. Root stays on the root, with some fifths for small events |
| Range | 1–24 | Number of scale or chord notes in use |
| Octave | −3 to +3 | Moves the whole track |
| Distance | Nothing, Octave, Filter, Both | Far events play an octave higher, darker, or both |
| Width | 0–100% | How far left and right the notes go. Mid and large blasts and blows to a station stay in the middle |
| Feel | 0–100% | How much strength changes the level |
| Weakest | 1–127 | Ignore events below this strength |
| Accent | 0–100% | How far a big blow of this track pushes the other tracks down for a moment |

Notes use the song scale, or its chord with [Chord follow](#make-a-chord-progression).
Loops, scenes, tempo changes and a start in the middle always find the same
place in the match, and an export equals playback. With an
[arpeggiator](#arpeggiator) set to Tool, the arpeggio keeps the pitches but not
the place of each event.

#### Convert a match

This needs a computer with Python 3 and a match exported by AllegianceCore: a
folder with `battle.json`, `events.json`, `shots.ndjson.gz`, `missiles.ndjson.gz`
and `explosions.ndjson.gz`. Save a song with one or more Battle tracks, then put
the list into a copy of it:

```sh
python3 tools/battle2tfly.py EXPORT --from 142 --to 202 --into song.tfly -o new.tfly
python3 tools/battle2tfly.py EXPORT --cuts cuts.txt --into song.tfly -o trailer.tfly
```

Without a cut list the listener stands back from the middle of the busiest
place. A cut list has one line for each shot of a film, so the sound follows
the camera:

```text
song second 41.0 to 54.0 = match second 242.0 to 255.0, sector NAME, listener at 0 300 2500 looking at 0 0 0
```

End a line with `moving to X Y Z looking at X Y Z` for a travelling camera, or
write `listener path FILE` and give seven numbers a line: match second, place
and the point it looks at. The script joins the single shots of a burst, keeps
at most eight events a second of each kind (`--each`) and prints what it
dropped. The list holds numbers only, no names of players, ships or places.

No match at hand? `python3 tools/fake_battle.py FOLDER --seed 5` invents one
with a cut list in `FOLDER/cuts.txt`.

### Build a clock, a table or a plant

Notes of all three tools use the song scale, or its chord with
[Chord follow](#make-a-chord-progression). They follow swing, track speed, scenes
and tempo, and the same song always plays the same notes. The mixer, MIDI Out,
[arpeggiator](#arpeggiator), Rec Steps and Record Notes work as with the other tools.

#### Gears

Every tooth is one step of the grid, and a wheel sounds when its gold tooth stands
under the pointer. **MEET EVERY** is the time after which all of them sound
together again, **NEXT IN** the time that is left. Holding a wheel can move the
marks so far apart that this can never happen. **NEVER ALL TOGETHER** says so
until the teeth change or playback starts again. The accent then still marks
smaller meetings.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Wheels | 2–4 | Number of wheels in the train |
| Wheel 1–4 Teeth | 3–16 | Steps between two notes of this wheel. **X** steps through six sets |
| Wheel 1–4 Note | 0–24 | Scale or chord step of this wheel |
| One Tooth | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | The grid that one tooth stands for |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |
| Meeting Accent | 0–100% | How much louder wheels are that sound together |
| Play By | Notes, Drum Lanes | Drum Lanes gives each wheel its own instrument of the track's kit |

Changing the teeth, the wheels or the grid lines all marks up again where they
would be if the song had started that way. The [modulation](#modulation-and-step-effects)
signal **CYCLE** rises once from meeting to meeting and **MEETING** is high while
the marks stand close together.

#### Pinball

The ball moves in real time, so tempo changes the grid but not the fall. Track
speed does both. A bumper sounds at most 16 times a second. A hit is louder when
the ball is faster, and slingshots are always loud.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Bumpers | 3–8 | Number of bumpers and so of different notes |
| Table | 0–99 | Where the bumpers stand, together with the song seed. **X** is the next table |
| Slope | 0–100% | How steep the table is. Steeper is faster |
| Bumper Kick | 0–100% | How hard bumpers and slingshots throw the ball back |
| Skill | 0–100% | How often the robot saves the ball |
| Quantise | Free, 1/16, 1/32 | Hits wait for the next line of the grid |
| Next Ball | Beat, Bar, 2 Bars | Where the next ball starts, after at least half a beat of rest |
| Longest Ball | 1–16 bars | After this the flippers go limp and **TILT** lights until the ball is gone |
| Range | 3–24 | Scale steps from the lowest to the highest bumper |
| Octave | −3 to +3 | Moves the whole track |
| Calls | Off, Start, End, Both | A root an octave up when a ball starts and an octave down when it drains |

**PLAYS** shows who has the flippers. The first push takes them from the robot. It
takes them back when a whole ball goes by without a touch. A ball that comes to rest gets a
small knock. The signals are **BALL Y**, the height of the ball, and **BALL SPEED**.

#### Growing Plant

The row of boxes under the picture is the phrase: one box for each stem, lower
boxes further out in the branches, thin lines for rests. The phrase is filled up to a
whole number of bars, or to an even part of one if it is short.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Rule | Fern, Bush, Vine, Reed, Willow | How a bud branches. Reed and Willow have rests |
| Branching | 2–4 | How often the rule is used. More is a longer phrase, up to 64 stems |
| Grows In | 1–32 bars | Time from seedling to full size |
| Then | Hold, Prune, Start Again | What happens after full size |
| Stays For | 0–16 bars | How long it stays full before that |
| Turn | 0–4 steps | Interval of one bend in a branch |
| Branch Lift | 0–7 steps | How much higher each level of branches is |
| Small Changes | 0–100% | How many stems are one step away from the shared figure |
| Note Rate | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | Time for one stem |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |
| Seedling | 0–99 | The figure and its changes. **X** is the next one |

Pruning keeps the oldest third. It happens at the start of a phrase, or right away
with the stick. Start Again sows a different seedling every time, always in the same order. A
branch is a little softer than the stem it grows from. The signals are **GROWTH**
and **REACH**, the height of the stem that sounds.

### Drop marbles, break a rack, strike a skin

Notes of these three tools use the song scale, or its chord with
[Chord follow](#make-a-chord-progression). They follow swing, track speed, scenes
and tempo, and the same song always plays the same notes. The mixer, MIDI Out,
[arpeggiator](#arpeggiator), Rec Steps and Record Notes work as with the other tools.

#### Marble Run

A marble falls one row on each line of the grid. Where it leaves decides the note.
**BACK IN** is the time until all switches point the way they did at the start, and
**MARBLE** counts up to it. It takes 2 marbles for one row, 4 for two and so on up to
64 for six, times Flips After. In one round the exits of four rows get 1, 4, 6, 4 and
1 marbles.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Rows | 2–6 | Rows of switches. There is one more exit than rows |
| Switches | 0–99 | Which way the switches point at the start. 0 is all left. **X** is the next one |
| Flips After | 1–4 marbles | How many marbles pass before a switch flips |
| One Row | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | Time for one row, which is one line |
| Drop Every | 1–8 lines | Time between two marbles |
| Chutes | 0–3 | Extra lines for each exit further right, so that marbles can overtake each other |
| Notes | Across, From Middle, Drum Lanes | Low to high from left to right, or the root in the middle and rare notes further out, or the instruments of a kit |
| Spread | 1–4 steps | Scale steps from one exit to the next |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |
| Rare Accent | 0–100% | How much softer the busy exits are than the rare ones |

A start in the middle of a song puts every switch and marble where it would have been.
A push of the stick changes the switches for good, until playback starts again. The
[modulation](#modulation-and-step-effects) signal **MARBLES** rises once from round to
round and **EXIT** says how far right the last marble left.

#### Billiards

The balls roll in real time, so tempo changes the grid but not the roll. The cue ball
is the lowest note. When two balls meet, the one that was slower gives the note.
Cushions count too. **BREAK** shows the number of the break.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Balls | 3–10 | Number of balls with the cue ball, and so of different notes |
| Set Up | Triangle, Ring, Scattered | Where the balls lie before a break |
| Break | 0–99 | One of a hundred tables, together with the song seed. **X** is the next one |
| Next One Is | The Same, A New One | Whether every break repeats the first |
| Aim | −45 to +45 degrees | Turns the cue away from the nearest ball of the rack |
| Power | 0–100% | How hard the break is |
| Roll | 0–100% | How far the balls roll before they rest |
| Cushions | 0–100% | How much speed a ball keeps at the cushion |
| Quantise | Free, 1/16, 1/32 | Hits wait for the next line of the grid |
| Breaks On | Bar, 2 Bars, 4 Bars | Where a break may start, once all balls rest |
| Range | 3–24 | Scale steps from the lowest to the highest ball |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |

The signals are **ENERGY**, how fast the balls are together, and **ROLLING**, the share
of them that still move.

#### Drum Skin

The skin is a wave equation on a grid of 17 by 17 cells with a fixed rim. Its waves
can only die away, whatever you set. Tempo and track speed change the waves with the
beat.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Struck By | Clock, T1–T8 | Each note of that track is a strike, louder notes strike harder. A muted track still strikes. **OWN = CLOCK** means that a track cannot strike itself |
| Strike Every | 1/16–32/16 | Time between two strikes of the clock |
| Force | 10–100% | How hard the strikes are |
| Off Centre | 0–100% | How far from the middle they land |
| Wander | 0–100% | How far they stray from that place |
| Crosses In | 2/16–32/16 | Time for a wave from rim to rim |
| Ring | 0–100% | How long waves last |
| Markers | 2–6 | Number of markers and so of different notes |
| Places | Line, Ring, Spiral, Scattered | Where they stand. **X** is the next one |
| Hearing | 0–100% | How faint a wave a marker still hears. More is more notes |
| Quantise | Free, 1/16, 1/32 | Notes wait for the next line of the grid |
| Spread | 1–4 steps | Scale steps from one marker to the next |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |

The signals are **SKIN**, the strength of all waves, and **CENTRE**, the height of the
skin in the middle.

### Call a bolt, move a moon, feed the paths

Notes of these three tools use the song scale, or its chord with
[Chord follow](#make-a-chord-progression). They follow swing, track speed, scenes
and tempo, and the same song always plays the same notes. The mixer, MIDI Out,
[arpeggiator](#arpeggiator), Rec Steps and Record Notes work as with the other tools.

#### Lightning

The cloud is full when playback starts, so the first bolt comes on the first beat that
fits. The run gets louder on its way down. A branch starts one line after the run has
passed, is never louder than Branch Level of the run and ends before the ground answers.
**CHARGE** shows how full the cloud is.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Sky | 0–99 | One of a hundred skies, together with the song seed. Each has its own row of bolts. **X** is the next one |
| Charges In | 1–32 beats | Shortest time from one return stroke to the next. The bolt then waits for Strikes On |
| Uneven | 0–100% | How much that time changes from bolt to bolt, by up to three quarters |
| Strikes On | Beat, Bar, 2 Bars | Where the return stroke lands |
| One Step | 1/8, 1/8T, 1/16, 1/16T, 1/32 | Time for one step of the run, which is one line |
| Steps | 4–16 | Steps from the cloud to the ground |
| Branches | 0–6 | Branches of two to four notes each |
| Branch Level | 0–100% | How loud they are against the run. At 0% you only see them |
| Jagged | 0–100% | How far the path kinks. A kink to the right lifts the note, one to the left lowers it |
| Return Stroke | Off, Root, Octave, Chord | What the ground answers |
| Flicker | 0–3 | Softer repeats of the answer, two lines apart |
| Range | 3–28 steps | Scale steps from the ground to the cloud |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–8/16 | Length of a note of the run |
| Return Length | 1/16–32/16 | Length of the answer |

A line plays at most three notes, and no more than 32 lines sound in a second. The
[modulation](#modulation-and-step-effects) signal **CHARGE** climbs from 0 to 1 and drops
while the bolt runs. **FLASH** jumps up with the return stroke and fades.

#### Tides

The water is the sum of two sine waves, so a start in the middle of a song puts it exactly
where it would have been. With an equal start both moons lift it from the middle of the
pole. **SPRING EVERY** is the time from one spring tide to the next. For rounds of 4 and
5 bars it is 20 bars.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Moon 1 Round, Moon 2 Round | 1–32 bars | Time for one tide of each moon. Close numbers give long waits between spring tides |
| Moon 2 Pull | 0–100% | How strong the second moon is. At 0% every tide is the same |
| Moon 2 Ahead | 0/16–15/16 | How far moon 2 is ahead at the start of the song. **X** moves it on |
| Wind | 0–100% | Two small, quick waves on top, placed by the song seed. At 0% the seed has no effect |
| Marks | 3–12 | Number of marks and so of different notes |
| Top Mark | 40–100% | How far out the outer marks are. The higher, the rarer |
| Plays | Both Ways, Rising, Falling | Which passes sound |
| Quantise | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | Notes wait for the next line of the grid |
| Spread | 1–4 steps | Scale steps from one mark to the next |
| Speed Accent | 0–100% | How much softer slow water is than fast water |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–32/16 | Length of a note |

One line plays at most four marks, those furthest in the direction of the water first. Two equal moons on opposite sides
with a full pull hold the water still, and the track is silent. The signals are **WATER**,
the height from 0 to 1, and **CURRENT**, how fast it moves either way. They make a slow
sweep for a filter that is always in step with the notes.

#### Slime Paths

Up to 16 foragers walk on a grid of 16 by 10 cells, one cell a line. A forager never turns
straight back, so what settles is a round and not a trill. **BUSIEST** names the two notes
of the path that is used most and **SETTLED** the share of all traffic on the few best paths.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Places | 0–99 | Where the food lies at the start, together with the song seed. **X** is the next one |
| Food Spots | 3–8 | Number of spots and so of different notes |
| Foragers | 1–16 | How many walk at once. More is denser |
| One Cell | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | Time for one cell, which is one line |
| Follow Trail | 0–100% | How much a used path attracts. At 0% they wander for ever |
| Trail Lasts | 1–32 bars | How long a trail lasts that nobody uses |
| Food Moves | Never, 1–32 bars | One spot moves to another place on the bar |
| Play By | Notes, Drum Lanes | Scale steps, or the instruments of a kit |
| Spread | 1–4 steps | Scale steps from one spot to the next |
| Busy Accent | 0–100% | How much softer a rare path is than the busiest one |
| Octave | −3 to +3 | Moves the whole track |
| Length | 1/16–16/16 | Length of a note |

A line plays at most four spots, the busiest first, and no more than 32 lines sound in a
second. Playback always begins with an empty dish, also in the middle of a song. The
signals are **SETTLED** and **PLACE**, how far right the last note lies.

### Fill a tube, watch the sea, wait for thunder

Notes of these three tools use the song scale, or its chord with
[Chord follow](#make-a-chord-progression). They follow swing, track speed, scenes
and tempo, and the same song always plays the same notes. The mixer, MIDI Out,
[arpeggiator](#arpeggiator), Rec Steps and Record Notes work as with the other tools.

#### Sounds of their own

Each of the three also makes water, wind, wood or thunder itself. Nothing is recorded. The
sounds are calculated from noise and the song seed, so no two knocks or claps are alike and
an export still repeats exactly. They sit in the track beside its voices: level, pan,
effects, mute, solo, stems and the gain and pan of
[modulation](#modulation-and-step-effects) work on them, but the filter and envelopes of the
instrument do not. MIDI Out and the arpeggiator only get the notes.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Notes | On, Off | The notes for the instrument |
| Sounds | On, Off | The sounds of the tool. Off costs nothing |
| Sound Level | 0–100% | Loudness of the sounds against the notes |
| Sound Detail | Light, Full | Light leaves out fine layers of the sounds and is cheaper on a slow device |

With both switches off the tool only moves and drives its signals.

#### Bamboo Tube

All tubes are three quarters full when playback starts. The first tube is the smallest and
has the highest note. The picture shows how full each one is.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Tubes | 1–6 | Number of tubes and so of different knocks |
| Fills In | 1–32 beats | Time the first tube needs to fill |
| Sizes Apart | 0–100% | How much longer the others take. At 0% all fill alike |
| Uneven | 0–100% | How much each filling differs from the last |
| Into The Next | Off, 1–100% | How much of its water a tube pours into the next one |
| Snaps To | Free, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | The tube tips and knocks on this grid, or whenever it is full |
| Pour Note | Off, 1–100% | Level of the soft note an octave up while the water runs out |
| Spread | 1–4 steps | Scale steps from one tube to the next |
| Full Accent | 0–100% | How much softer a barely full tube knocks |
| Octave | −3 to +3 | Moves the notes |
| Length | 1/16–16/16 | Length of a note |
| Knock | Bamboo, Tube, Stone, Mixed | The sound: air and wood, a short pipe with one closed end, or a hard clack that bounces once. Mixed gives every tube its own |

**X** pours extra water into all tubes. One tube knocks at most eight times a second. The
signals are **WATER**, how full the tubes are together, and **KNOCK**, which jumps up with
every knock and fades.

#### Seashore

A wave breaks on a beat and starts early enough to climb there. Its size decides how high
the notes go. Unlike [Tides](#tides), where slow water passes fixed marks, every wave here is
its own phrase with a rise, a burst and a backwash.

| Weather | Waves | What else you hear |
| --- | --- | --- |
| Calm | Small and even with long gaps | |
| Breeze | Steady | Light ripples between them |
| Swell | Big, slow and far apart | |
| Rain | Calm waves | Random drops |
| Storm | Dense, loud and uneven. They run into each other | Wind and spray |
| Fog | Slow and muffled | A low foghorn at about every second wave |

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Weather | See above | The weather now |
| Moves To | Stays, or one of the six | The weather changes to this one |
| In Bars | 1–64 bars | Time for that change, from the start of the song or scene |
| Wave Every | 1–16 beats | Time from wave to wave in a Breeze. Other weathers stretch or shorten it |
| Wave Size | 10–100% | Size of all waves |
| Waves In A Set | 1–9 | A set builds up to its middle wave and fades. Then the sea rests |
| Wind | Left 100% – right 100% | Where the waves travel to, and how far |
| One Step | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | The grid of the notes |
| Range | 5–24 steps | Scale steps the largest wave can climb |
| Burst Notes | 0–4 | Notes at the moment it breaks |
| Octave | −3 to +3 | Moves the notes |
| Length | 1/16–16/16 | Length of a note. The burst holds twice as long |

**X** or a flick makes the next wave a very big one. A line plays at most four notes, and no
more than 32 lines sound in a second. The signals are **WAVE**, the height of the water, and
**FOAM**, which jumps up when a wave breaks.

#### Thunderstorm

The thunder follows its flash half a beat later for each kilometre. Up to 4 km away, or
less with few Steps, a bolt runs down as well. It has more steps the closer it is, and its flash lands on the beat. The
bolt comes from the same code as [Lightning](#lightning), but here there are no return
stroke and no settings for branches. For those use Lightning.

| Row on TOOL | Range | What it does |
| --- | --- | --- |
| Sky | 0–99 | One of a hundred skies, together with the song seed. Each has other bolts and waits |
| Distance | Right here, 1–12 km | How far the storm is |
| Moves To | Right here, 1–12 km | Where it goes |
| In Bars | Stays, 1–64 bars | Time for that way, from the start of the song or scene |
| Charges In | 1–32 beats | Time from strike to strike. The strike then waits for Strikes On |
| Uneven | 0–100% | How much that time changes. A longer wait is a bigger strike |
| Strikes On | Beat, Bar, 2 Bars | Where the flash lands |
| Steps | 4–16 | Steps of the bolt when it is right here |
| Rain | 0–100% | How dense the rain is right here. Far away it is thinner |
| Hush | 0–100% | How much the rain falls back before a big strike |
| Range | 5–28 steps | Scale steps from the ground to the cloud |
| Octave | −3 to +3 | Moves the notes |
| Length | 1/16–16/16 | Length of drops and steps of the bolt |
| Thunder Length | 1/16–32/16 | Length of the low chord |
| Thunder | Rolling, Bolt, Deep, Mixed | The sound: noise that swells and sinks, one clap for every step of the bolt, or low resonances with a falling tone. Mixed goes by the distance: mostly Bolt near by, Rolling further off, Deep far away |

**X** or a flick calls a strike at once, with the charge there is. The signals are
**CHARGE** and **FLASH**. A line plays at most four notes, and no more than 32 lines sound in
a second.

### Play a gene

On PLAY press **X**, go to page 5 and choose **DNA** in **Write**. The letters already
set out a tune. Start playback and open TOOL to see the reading heads. The four colours
match the T C A G key. Read the gold triplet below the helix, then the single letter
and name of its amino acid. The pitch flashes on the right. Purple follows a second
reading of the same letters. Green strands identify jellyfish glow.

Three letters make one **codon**. The standard genetic code gives its amino acid.
The Kyte–Doolittle order runs from water-loving at the bottom of your scale to
water-shunning at the top. V L I F M W A ring longer, K R D E H have an accent,
N and Q give two quick notes and P leaves a gap. ATG opens a complete gene.
A stop plays a low, long note and leaves one step free before the next phrase.
Stretches without a stop wrap straight round. DNA follows the song's harmony.
Try **DNA Position** to sweep a filter, or **DNA Water** to brighten the high notes.

Simple SOUND has **DNA**, **Speed** and **Mutation**. On TOOL hold **A** and use
the pad to edit any row.

| Setting | What to try |
| --- | --- |
| DNA | Choose a built-in or step past Chromosome End to browse files. This resets the window, second voice and HBB switch. |
| Start | Count codons from 1. Try 60 in D to go straight to the overlap. |
| Length | Whole goes from Start to the end. Set a number of codons for a shorter loop. |
| Speed | 1, 2, 3, 4, 6 or 8 codons per beat, before rests and doubles. |
| Range | 1 to 4 octaves in half steps of an octave. The starting spread is 2½. |
| Second Voice | Off by default. On D, E enters one letter into codon 60, an octave up. Elsewhere +1 and +2 are musical experiments only. They have no biological meaning. |
| Voice Level | 0–100% of the second voice's attack level. |
| Mutation | 0–100% chance for each letter as the head visits it on each pass. The song seed repeats the experiment. |
| Next | Repeat keeps the changes. Next Gene moves through the built-ins and starts fresh. After the last one or a file it goes to D. Choosing E leaves the other genes solo. |
| HBB Codon 7 | In Haemoglobin, compare GAG (E) with GTG (V). Counting the start as 1, this single change at codon 7 is associated with sickle cell disease. |

During playback press **X** on TOOL or SOUND to change one letter under the head.
**Select + X** restores the selected sequence, including your HBB choice. In Steer
flick either stick down to restore or in another direction to mutate. These gestures
are live. Record the notes to keep a performance. Set Mutation to zero to keep the
restored letters on the next pass. A pink square marks a change. A mint dot means
the new spelling gives the same amino acid on the main head, so that note stays
the same. A new stop can cut a loop short after its first quarter.

| DNA | Source and pattern |
| --- | --- |
| Virus phiX174 | NC_001422.1. D spans 390–848 with E inside at 568–843. G spans 2395–2922 and J spans 848–964. |
| Spider silk | M92913.1, spidroin 2, first 72 codons of the supplied stretch. Listen for the repeated figures. |
| Collagen | NM_000088.4, COL1A1, codons 182–289. Glycine starts every group of three. |
| Jellyfish glow | M62653.1, GFP. The green strands turn to the tune. |
| Haemoglobin | NM_000518.5, HBB. Try Start 7 and Length 1 to compare the two notes. |
| Insulin | NM_000207.3, INS. The complete coding sequence includes the stop. |
| Chromosome end | Eight TTAGGG repeats alternate leucine and glycine without a start or stop. |

#### Bring a sequence

Use **single genes** in the `dna/` folder beside `songs/`. A person's whole genome
is far too large. **A DNA file is private.** The song stores the letters it plays.
Keep songs, saves and backups containing private letters private too. Even a scene
or an inactive tool setting can retain a copy. Use a public example for sharing.

Choose a small plain text or FASTA file by name. The picker reads up to 30,000
usable letters from files of at most 1 MiB. Use plain ASCII. Spaces, tabs and line
endings are fine. Either case works, U becomes T and N is skipped. Headers start with
`>`. The longest complete forward reading from ATG through a stop wins. Records
stay separate. Without a complete reading, playback takes whole triplets from
the start of the first nonempty record. Step again to skip an unreadable file.

The song shares up to 16 different sequences across tracks and scenes. Each uses
two bits per letter. File names and headers stay out of the song. On another
device the copy appears as **Embedded DNA** and plays without the original file.

### Explore the new tools

Each tool plays the assigned instrument in the song key. **Phrase Lock**
applies to Tracker playback. A tool can trigger more notes at once than
the six lanes can hold. Recording retains the last note per lane in each bin.

- **Predator-Prey** plays a chase on one instrument. A flourishing prey
  population brings in more predators. As food runs short the predators
  decline, giving the prey room to return. Watch the mint and pink curves
  and the loop they trace together. Each population plays faster and
  higher as it grows, with prey in the upper register and predators below.
  Try a pluck, Cycle 4 bars and a push to the right in Steer. In TOOL
  raise Predation or add a little seeded Noise. Prey Balance at 0 or 100
  isolates the low or high part. The cycle length is approximate and
  stretches with larger swings.
- **Markov Learner** listens to live attacks on the selected track. Choose
  Learn on TOOL and play a riff in **Menu → Keys** or on a MIDI keyboard,
  even with transport stopped. Leave Keys, select Play and start the song.
  The answer uses your intervals from the song root, timing and dynamics.
  The roll shows up to 16 recent notes. Gold bars at right rank likely
  next pitches. Try playing the same opening with two different endings.
  At Temperature 0 the most frequent continuation wins, 50 samples the
  learned frequencies and 100 freely recombines observed values. Density
  thins the output. In TOOL choose order 1 or 2 and a window of 16–256
  notes. Shrinking the window discards older notes. **X** on TOOL asks to
  clear the memory. **A** confirms. **Menu + left** undoes the edit.
  In Learn+Play, start transport and play a call. After the selected
  pause of 1–8 song beats without another attack, the learner answers for
  one local bar. Play again to interrupt. Only the human input is learned.
  Save the song to keep that material. Use Play for continuous offline
  improvisation or record a live exchange with Jam REC.
- **Spring Chain** sends a wave along 6–24 masses between two fixed ends.
  The wave reflects and meets the next pluck. Each mass plays its scale
  degree as it crosses the line, low on the left and high on the right.
  Faster crossings sound louder. Faint crossings fall silent. Try nine
  masses, Tension 22 and a pluck every bar for a run that dies away.
  In TOOL set Damping, the pink pluck position and the mint probe for
  displacement modulation. Choose Manual to pluck only with [Steer](#sticks-and-the-same-with-buttons).
- **Magnet Pendulum** swings over three to five magnets. A close pass
  strikes the magnet's note with a velocity that follows the bob's speed.
  With a progression and chord follow or harmony on, the poles play
  successive chord tones. Try four magnets and Friction 55 with a bell
  sound. Listen for the louder final note when the bob settles. It starts
  again from a seeded position after settling or after 1–8 local bars.
  Turn friction down for longer, more irregular runs.
- **Sandpile** drops grains into a seeded grid. Four grains topple into
  the four neighbouring cells, and grains that cross an edge disappear.
  Pink marks topples and gold marks attacks. The white dot tracks the
  last drop. Max Notes limits each step while the avalanche runs to
  completion. Try a 7 × 7 grid, random sixteenths and two notes per step
  with marimba. In TOOL choose Centre, Random or Stick. Stick waits for
  steering. Rows rise from the bottom, columns rise from the left, and
  Drum Lanes maps four column groups to the first four pads with the
  track sound as fallback.
- **Bouncing Ball** drops one to four balls. Drop Height sets the first
  ball's fall time in sixteenths or 100 ms units. The others start lower.
  Each bounce keeps a fraction (Restitution) of the impact speed, so hits
  get softer and closer together. After the roll, drop again immediately,
  on a beat or on a bar. Try one ball, height 4 and restitution 0.70 with
  a short drum sound. Set each ball's scale degree, then add Pitch Drift
  for a rising or falling run. Floor Tilt sends balls across two to four
  zones, each one scale step above the last.
- **Logistic Map** replaces x with `r × x × (1 − x)` every quarter, eighth
  or sixteenth. The left plot shows the possible values across R. The line
  marks your setting and the cobweb on the right traces recent steps.
  Try **3.200**, **3.500**, **3.550** and **3.830** for two, four, eight
  and three repeating levels. Try **3.970** for a restless melody.
  On TOOL use **A + left/right** for 0.001
  and **A + up/down** for 0.100. Melody plays each step across one to
  four octaves. Rhythm plays the root when x crosses the threshold going
  up. Both plays the mapped pitch on those crossings. Period Quantise
  spreads a detected cycle of up to eight levels across the pitch range.
- **1D Automaton** plays a seed row, then each cell reads itself and its
  two neighbours to make the next row. The newest row is at the bottom.
  Each lit column is a scale degree. Max Notes caps each generation and
  priority rotates. Drum Lanes groups the row into four zones, each
  triggering its corresponding pad once at most, or the track sound if
  unassigned. Try **Single**, Rule **90** and eighth notes for a branching
  pattern. Wrap connects the ends. Fixed treats missing neighbours as dark.
  **X** cycles 30, 90, 110, 184, 54 and 150 on TOOL. On TOOL
  you can also dial any rule from 0 to 255. Choose Random for a repeatable
  row from the song seed. To start the next take from a row you like,
  press **X on Seed** while playing and confirm with **A**. This saves that row as Previous.
- **Orrery** plays when a planet crosses the gold line. With three planets
  and 3:4:5, the planets make three, four and five turns per bar. More planets
  continue the sequence. The 2:3 and 4:5:6:7 sets start at two and four turns.
  Fractions uses periods of 1, 3/4, 2/3, 5/8, 1/2, 3/8, 1/3 and 1/4 bar.
  Golden drifts independently of tempo. Spread sets the scale steps between
  adjacent planets. Pickups adds evenly spaced lines, Swing delays alternate
  crossings and Eccentricity flattens the orbits. Read the pitches below the sun.
- **Fireflies** flash about once per bar. Spread varies their natural rates.
  Increase Coupling to pull them into sync. The gold bar shows how tightly
  grouped their phases are. Press **X** on TOOL to scatter them.
  Quantise plays each flash immediately or on the next sixteenth or eighth.
- **Life** scans one column per sixteenth. The bottom row plays the root.
  At high roots the whole grid drops by octaves to fit the MIDI range.
  The lowest live notes get priority up to Max Notes. The grid wraps in both
  directions. Choose Conway, HighLife or Seeds, and advance every step or
  every one, two or four bars. Auto Re-seed starts a new pattern after
  extinction or a fixed point. A blinker keeps oscillating.
- **Draw in Life** by pressing **X** on TOOL. The D-pad moves the pink
  cursor. **A** toggles a cell, **Select + B** clears the board, **Select + A**
  restarts the selected seed and **B** exits drawing. A cleared board
  stays blank until you draw or re-seed. During playback a stroke takes the
  visible generation as its starting point. The saved song starts from the
  last edit or seed. Evolution alone leaves that starting grid intact.

- **Pendulums** complete slightly different numbers of swings in 8, 16
  or 32 bars. They line up again on the downbeat. Each bob plays at the
  bottom in either direction or at both extremes. Spread sets the pitch
  interval in scale degrees. Higher damping fades the swing and the note
  level during the cycle. The energy returns at the next cycle.
- **Double** plays when the outer arm crosses a 30-degree boundary. Its
  angle picks the note and speed controls the level. Set the outer arm
  length and mass relative to the first. Changing either ratio, the start
  angle or Twin restarts the swing. Twin adds a slightly different swing
  in the opposite stereo channel. Notes / Sec caps each pair separately.
  Press **X** during playback to kick both outer bobs.
- **Rain** drops land freely or on a sixteenth or eighth. Each expanding
  ring plays a stone when it arrives. Distant strikes are softer. Choose
  Pool, Zigzag or Cluster for a fresh layout. Press **X** on TOOL to
  edit the 16 × 8 pond. Move with the D-pad and press **A** to place or
  remove a stone. Keep 3–8 stones. A removal gives the last stone the
  vacated number. Numbers correspond to the pitches below the pond.
  **X** or **B** returns to the settings.
- **Swarm** plays an ascending scale across 4–8 horizontal zones. Boids
  steer toward a moving target while keeping apart. Turn up Cohesion
  to bring them together. Zone Hits / Sec caps each band separately.
  Quantise waits for a sixteenth or eighth. Try routing Dense to Cutoff.
- **Rings** divide a local bar into 16 steps under the gold playhead.
  In 4/4 each step is a sixteenth. Other ring lengths keep their ratios.
  On TOOL set Rings, then choose Edit Ring (1 is outermost). Move
  up/down to Steps, Hits, Rotation, Note Degree, Velocity, Probability
  or Accent. Use **A + D-pad** to edit. Positive rotation delays the
  pattern. Accent adds velocity to the blue hit. **X** then **A** cycles 3 in 8,
  5 in 8, 4 in 16, 5 in 16, 7 in 16, 5 in 12, 7 in 12 and 2 in 5,
  resetting rotation. All rings use the same instrument.

### Write a pattern

A song has 256 SEQUENCE rows, 256 chains and 2,048 phrases. The grid shows
rows and chains as **00–FF** and phrases as **00–7FF**. When linking,
hold **A** and press **left/right** for one ID or **up/down** for 16.
**Select + B** unlinks the cell. Other links still play the same music.

1. Save your edits with **Menu → Save Song**. Select an unused track on
   **SEQUENCE** and open TOOL. Pick Tracker and enable the track.
2. Return to SEQUENCE. On an empty row, use A + right to link a chain.
   Pick an unused chain number. Select + right opens **Chain**.
3. Link an unused phrase with A + right. Select + right opens **Phrase**. A + right in an empty note
   cell inserts C4. Subsequent left/right edits change semitones and up/down changes octaves.
   In [degree mode](#choose-a-tuning), these become the root, degrees and periods.
4. Move across to choose instrument, note volume, effect and value. Hold X
   to preview. **Select + X** opens SOUND for that instrument. Use
   **Menu → Phrase** to return to the selected step.
5. A + Start loops this phrase in isolation. Stop, then Start plays the full arrangement.
   Edit track volumes on MIX and starting tempo on BPM above the SEQUENCE grid.

The first normal launch opens the demo. Later launches restore `songs/autosave.tfly`, written
on normal exit. Numbered slots use `songs/01.tfly` through `songs/16.tfly` and saving replaces
the selected slot. The load-only choices are DEMO and, after slot 16,
TUTORIAL, TUTORIAL 2, TUTORIAL 3, KIT DEMO, BACH, BACH WTC, BRIGHT CALLS,
WINTER, KELLNER FANTASIA, LE VERTIGO, RAMEAU PRELUDE, BACH FUGUE,
HORN RONDO, GOLDBERG VAR. 1, COURANTE, ZUMBA QUE ZUMBA,
SEIS DERECHO, GABAN, ZUMBA START, DIALOGUE, FORCES, MODELS,
MOTION, TOOLS and SOUNDS.
Writes use a temporary file and rename.
A load error leaves the edited song intact. If startup rejects a damaged autosave, preserve it
under a different name to reopen the demo.

### Master effects

Open **Menu → FX** or press **Select + down** on SEQUENCE.
Use **Select + left/right** or hold **L or R** and press **up/down**
to jump to the first row of Mix, Space,
Dynamics, Comp, Pump or AMP. The highlighted group follows the cursor. The
groups wrap in both directions. Tap **L / R** to leave FX for an adjacent
tab. Move **up/down** one row at a time. Up from the first row
wraps to the last. **Left/right** selects a track. Hold **A** and use
left/right for fine changes or up/down for larger steps. **Select + B** resets
the selected field. Tap **A** on Delay Time, Reverb or either trigger to
open a list. Use the D-pad, then **A** to accept or **B / Menu** to
cancel. **Start** plays or stops. **Y** opens help.

**AMP.** From Mix press **Select + left**. Choose the track with
left/right. Tap **A** on Preset to browse, or use **A + left/right**
to cycle through Off, Cold Tremolo, Tight Rhythm, Low A Chug, Glass
Clean, Crunch, Classic Lead, Clean Chime, Power Chord and Bass Grit.
Choose the matching sound separately in **SOUND → Preset → Pluck** or, for
Bass Grit, **SOUND → Preset → Bass**. With AMP off, press **A + right** on
Drive to start with the matching settings. Try short sixteenths at E2,
drop D2 or low A1
(MIDI 40, 38, 33), or a high line up to E6 (88). Six lanes can play
six simultaneous strings. For a wide sound play separate takes on
two tracks, pan them apart and keep both sends at zero.

Drive 1–100 sets two asymmetric gain stages at 2×. Drive 0 or resetting
Preset switches off the insert and clears its settings. Tight removes
bass before distortion (30–160 Hz). Bass, Mid, Treble and Presence are
neutral at 50. Voicing moves from a broad mid scoop to a more prominent
upper midrange. Try Closed 4x12 for drive or Open Back for clean chords.
Output trims up to 24 dB after the cab. Track volume, pan and sound
level feed Drive. Use Output for a level change that keeps the tone.

**Rock and black metal.** For rock chords, start with Crunch. Its low
Drive, forward mids (Voicing 68) and Open Back cab leave space between
the strings. Pick harder for breakup. Try Classic Lead for a sustained
bend, Clean Chime for a bright arpeggio or Power Chord for tight fifths
with neutral Voicing and a Closed 4×12. Bass Grit keeps Tight at 30 Hz.
For black metal, Cold Tremolo pairs higher Drive with scooped Voicing
and a Closed 4×12. Switch from the bright rock plates to Dusk crash and
Dark bow, or lower cymbal Brightness to soften the wash.

AMP works on any track, including LOOP and Keys. All its voices feed one
stereo insert before sends and ducking. Scenes save it with the mix,
even when borrowing the previous sounds. With **Fade**, an outgoing
track with AMP finishes its sounding notes over 12 ms while the same
track in the next scene fades in. Other tracks keep the full bar fade.
**Y** shows the controls.

**How many amps?** Start with **four** on dense eight-track songs.
This is a provisional handheld guideline. With five or more enabled tracks using AMP,
a message and a gold **CPU RISK** count on **FX → AMP** warn of
possible dropouts. Muted tracks still process audio. The warning
leaves the sound alone. Lower Drive to 0 to bypass an insert, or
centre a mono sound to reduce its cost.

**Mix.** Turn up **To Delay** or **To Reverb** on the tracks you want
to hear through the effects. Delay Out and Reverb Out set the two
returns. Filter cuts highs at negative values and bass at positive
values. Mods targets the sends per track and BUS destinations globally.

- **Delay Time** follows BPM, including scene ramps. Choose 1/16, 1/8,
  1/8 Dot, 1/4 or the triplet versions of 1/16, 1/8 and 1/4 marked T.
  The list shows times at the current tempo. For fixed echoes, pick
  **Free MS** and set **Space → Free Time** to 1–1500 ms. The original
  Dly Time modulation still selects among 1/8, 1/8 Dot and 1/4 when
  one of those three is selected. Other choices ignore that route.
- **Space → Ping-Pong** folds the send to mono for the first echo on
  the left. Raise Feedback to hear repeats alternate right and left.
  Tone controls how much treble comes back.
- **Space → Reverb** offers **Room**, the original and lighter option,
  and **Hall**, a wider stereo tail. Mix → Decay controls both. Hall
  Size sets the spacing of reflections. Pre-Delay adds 0–200 ms before
  the room responds. More Damping softens the highs. Changing type
  clears the previous tail.

**Dynamics.** To make space for a kick on T1, choose T1 on **Duck
Trigger**, set **Amount** to 50%, then go to **Duck Track**. Select
T2 with left/right and press **A + right** to turn ducking on for T2.
Repeat for other tracks. **A + left** turns it off for just that track.
The trigger stays at its own level. Louder hits duck more, up to Amount.
Mute the trigger to stop new hits or pick **Pulse** for a silent trigger
on every quarter note. Attack sets how quickly the level falls, Release
how quickly it recovers. Try 5 ms and 250 ms. This is independent of
Duck Song on Mic.

**Master output.** Low, Mid and High adjust three broad EQ bands by
up to 12 dB each. Glue blends in gentle stereo compression. Warmth
adds tape-style soft saturation. Limiter caps sample peaks at 95% of
full scale with linked stereo gain. With Limiter off, the original
soft clipper still catches peaks. Sample library playback and input
monitoring join after the song master.

**Comp.** Turn Compressor on and watch the reduction meter as you
raise Amount. This lowers the threshold from 0 to −36 dBFS. Above it,
each 2, 4 or 8 dB of input increase gives 1 dB at the output, according
to Ratio. Attack (1–100 ms) and Release (10–2000 ms) set how quickly
gain changes. The louder channel drives both sides. Makeup adds 0–18 dB.
Auto replaces that gain with half the predicted reduction at full scale.
The meter shows compression before makeup. This processor follows
Warmth and precedes the limiter or soft clipper. The original Dynamics
Glue control stays independent of the Compressor preset named Glue.

**Pump.** Set Pump to On and tap **A** on Trigger to choose T1–T8.
On Duck Track use left/right to select a target, **A + right** to
include it and **A + left** to exclude it. Repeat for each target.
Blue marks the trigger and mint marks the tracks that duck. Choose
Off on Trigger for no key. If you start on FX, choose at least
one target and raise Depth above zero.

- **Note** reaches the selected depth on each note-on, including
  rolls, muted notes and MIDI-only tracks. A silent kick can drive the
  mix. The trigger track must be enabled. **Audio** follows the stereo
  peak of the unmuted track, including LOOP audio. A peak of 0.25
  reaches full depth. A sustained signal can hold the mix down.
- **Depth** sets the maximum drop from 0 to 100%. **Release** follows
  the tempo at 1/16, 1/8, 1/4 or 1/2, or choose Free MS and set
  Free Time to 10–3000 ms. **Linear** recovers evenly. **Fast** brings
  the sound back sooner and **Slow** holds it down longer.
- Pump and Dynamics ducking are independent. A track selected for
  both receives both gain changes. The trigger exemption applies to
  each effect's own key. These controls affect the internal mix only.
  Offline WAV, Jam REC and master resampling include Pump and Compressor.
  Track stems include Pump and bypass Compressor.

All scenes share the master settings, including Duck Track choices. Each
scene keeps its own sends, AMP settings and tempo. During Fade both sets of tracks
feed one set of effects, so tails and gain envelopes continue across
the change. Save the song to keep edits.

### Perform and resample

Open [FX](#master-effects) with **Select + down** on SEQUENCE.

Start playback and **hold X on FX** before pressing any of these
controls. Release X to return to editing. The second help screen lists the mapping.
Use left/right while help is open to change help screens.

| While holding X | Effect |
| --- | --- |
| Left / up / right / down | Repeat 1/4, 1/8, 1/16 or 1/32 |
| A | Slow to a stop over one beat. Release to rejoin the running song |
| B | Bit and rate crush |
| Y | Full delay send and feedback. Set DELAY OUT above zero |
| Stick left / right | Low-pass / high-pass sweep |
| Start | Toggle mute for selected track |
| Select | Toggle solo for selected track |

Moves latch on sixteenths. Hold repeat through a full subdivision to capture the
slice at the next matching grid line, then keep holding to repeat it. The sweep uses
left stick X or unassigned raw axis 0 with a centre dead zone. Multiple solo tracks can sound
together. Mute wins. In an arrangement, ordinary mute changes update the
playing scene. Live solo clears at the next scene change.

- **Select + down on FX** starts a replacement automation pass from the top. Stop
  with Start or let one order cycle finish. Save the song to keep the pass. Record
  up to 1024 state changes, including the initial state. During playback live buttons
  add effects, live repeat and sweep override the recorded values while active, and
  mute/solo toggles invert the corresponding recorded bits.
- **Select + up on FX** while playing arms the next bar for master resampling.
  Choose 1–7 TAPE BARS first. Stop early to cancel. Seven 4/4 bars at 40 BPM last 42 seconds.
  Longer passes in other meters stop at the 8 MiB WAV limit (about 43.7 seconds). The editor writes the next free WAV
  in `samples/` and sets up a free sample patch. Hold **Select + X**
  on FX to hear it on C4. Use the displayed patch number in a phrase. Save the song
  to retain its patch assignments. The WAV belongs to the shared bank.

### Export a song or score a video

Open **Menu → Export**. Each visit starts with **Standard**. Press **A** on
**Preset** to choose Standard or USB WAV. **Y** shows help and **B** backs out.

**Standard** keeps the song’s saved settings. Choose Song, Bars, Seconds or Score.
Set the bit depth, rate and stems option. On TIME use left/right for minutes, A +
up/down for seconds and A + left/right for hundredths. Score also uses BPM MIN and
BPM MAX. The page previews the plan. **Start** stops playback and renders to the
next numbered WAV in the data folder under `exports/`. Let the worker finish before
quitting. **B** returns to PLAY.

**USB WAV** renders the full song at the original level. Each file is stereo
16-bit linear PCM at 44.1 kHz with a 44-byte RIFF header. The same order,
tempo changes and arrangement release apply. These choices last for this
visit to Export. They leave the song title, variation history and Standard
settings alone.

1. Move up or down and press **A** to open a row. On **Title** the suggestion
   comes from the variation, built-in song or slot (for example, `Idea 03`).
   Use the D-pad to choose characters, **A** to type, **X** to erase and
   **Start** or **OK** to keep the title. **B** discards the edit.
2. Check **BPM**. Auto uses a steady tempo and omits the number if it changes.
   Select Omit or a manual label from 40 to 300. **X** jumps to the song tempo,
   left/right move ten and up/down move one. A label never changes playback.
3. **Key** starts at Omit. Choose a major or minor key only when you know the
   sounding key. Check tuning, Lift and key changes. Leave ambiguous material
   or drums unlabelled. Accidentals use flats, for example `Bbm`.
4. **Stems** starts off. Enable it for one dry WAV per enabled track alongside
   the master. Use **L/R** to review filenames, duration, file count and total
   size. **Start** confirms the labels and starts export. **B** during USB
   rendering cancels the set. Wait for completion before removing media.

Files land in `exports/` under the app data folder. Download from **Menu →
Transfer** in the browser’s Exports list, then copy to your USB drive. Titles
allow ASCII letters, digits, spaces and hyphens. Leading and trailing separators
drop out and repeated separators collapse. Use 1–43 characters after cleanup
and avoid reserved names such as `AUX`, `CON`, `COM1` and `LPT1`. The name
carries the labels. There are no embedded tags. If any destination is taken,
even with different capitalization, the entire set gets the same take number,
for example `Pulso 129 Am 2.wav` and `Pulso 129 Am 2 T3.wav`.

Each complete file must be under 2,000,000,000 bytes. Keep free space for
twice the displayed set size plus 4 MiB. Restore missing samples, instruments
or the optional pack if prompted. A changed take or file set asks you to
review the new preview and press **Start** again. After an interrupted power
supply, leftover temporary files are skipped on the next export.

### Remap input

The app checks SDL GameController mappings from firmware,
`SDL_GAMECONTROLLERCONFIG` and an optional `gamecontrollerdb.txt` beside
the binary. A saved manual map takes priority.
**Menu → Button Setup** opens a choice. **Sticks** learns
[stick directions and clicks](#sticks-and-the-same-with-buttons).
**Back** or **B** returns to the menu.

1. Choose **Buttons** to redo the whole map. Use the **current** A to
   start or B to cancel. The `--setup` flag starts the prompts directly.
2. Press and release each requested control. If it is already assigned,
   try a different one. For optional X, Y, L or R, wait for the skip
   hint and press the newly assigned A. During a remap, hold **the old
   Menu or B for two seconds** on any prompt to keep the previous map.
3. Check each assignment on the review screen. Tap and release **the
   new A to save** or **the new B to start over**. To keep the old map,
   wait 15 seconds or hold any control for three seconds, including A.

The app copies the previous file to `buttons.cfg.bak` before replacing
`buttons.cfg`. A missing or unreadable map uses the valid backup on
startup. A readable but unwanted map needs manual recovery. Keep a copy,
then move it aside to use the backup. Move **both** files aside to return
to automatic detection. Remapping buttons preserves keyboard bindings
and the [stick mapping](#sticks-and-the-same-with-buttons).

Edit `buttons.cfg` in the data folder and restart. Each non-comment line contains the action,
decimal joystick button (0–255) or axis direction (such as `a5+`), hat 0 direction (`up down left right`) and SDL key name. Use
`-` to disable a binding. Include each action once. Older eleven-action maps work without the new
`l` and `r` rows. Missing shoulders default to buttons 4 and 5 when those bindings are free. The stock button numbers are **provisional**.
With an unmapped joystick
and no manual map, the app opens guided setup. On a first run without
either file it saves after the last prompt. A shipped provisional file
still opens setup automatically on an unmapped pad and gets a review.
Cancelling at startup without a working manual map exits safely.

## Playback and offline export

```sh
build/desktop/tumblefly --demo 16
build/desktop/tumblefly --render app/songs/demo.tfly build/whole.wav
build/desktop/tumblefly --render app/songs/demo.tfly build/ --usb --title "First take" --bpm omit --stems
build/desktop/tumblefly --render app/songs/demo.tfly build/loop.wav --bars 8 --stems
build/desktop/tumblefly --render app/songs/demo.tfly build/cue.wav --seconds 12.5 --rate 44100
build/desktop/tumblefly --render app/songs/demo.tfly build/video.wav \
    --score-to 157.40 --tempo-min 105 --tempo-max 119 --bits 24 --rate 48000 --stems
```

The timed demo opens the window and audio stream, plays automatically and skips autosave.
The exit log counts callbacks exceeding their frame budget. Offline export opens no
window or sound device. Both file arguments use the caller's working directory.
With `--usb`, give an existing output **directory** as the second path.
The renderer prints the planned names and size. Add `--title "Pulso"`,
`--key Am` (or a flat key such as `Db` or `Bbm`), `--bpm 129` or `--bpm omit`
and optionally `--stems`. The same USB defaults and checks apply as on the
handheld. Omit key to leave it unknown and omit the BPM option for Auto.
Length, rate, depth and score options belong to Standard. Interrupting a
USB render with Ctrl+C cancels the set and removes its temporary files.

In Standard the second path names the master WAV. The CLI defaults to one complete order cycle (`--whole`) and the master alone.
The old positional seconds argument still works. Bit depth (16/24), rate (48000/44100)
and score tempo limits default to the song settings. Each stereo RIFF file must fit
the 32-bit chunk size and the duration limit of 21600 seconds.

With scenes, see [Arrange a song](#arrange-a-song) for order, tempo and tail rules.
Without scenes, whole and bar lengths follow phrase tempo commands. Bars and seconds loop the order
as needed. Score locks an integer tempo within the chosen range, favoring the song
tempo and space for about 1.5 seconds of decay. At the last bar it releases the
voices, lets effects ring and fades to zero over at most 200 ms. Very short targets
that cannot fit a bar and release use a partial bar. Time and score targets round to
the nearest output frame. A 157.40-second video at 48 kHz gets 7,555,200 frames.

`--stems` writes one dry file per enabled track, keeping its number.
For example, T1 and T3 produce `-T1.wav` and `-T3.wav` in Standard or ` T1.wav` and ` T3.wav` in USB WAV. All files share
one render pass, clock, sample rate, length and any final fade. Tracks include
patch processing, level, pan, AMP, mute, solo and any per-track ducking including Pump. They
are tapped before sends, master filter, performance processing, EQ, Glue,
Warmth, Compressor and limiting. For a clean sum leave master effects neutral, sends
off and levels below the soft clipper knee (0.75). Hot individual tracks can exceed integer PCM headroom.

The sequencer advances six ticks per step, four steps per quarter note. An integer accumulator carries
the fractional time between frames. Each song row spans its longest enabled chain through the last
linked phrase. Interior gaps take time and an absent phrase releases that track. After the
last linked song row playback returns to row 00. Voices have individual ADSR envelopes,
selectable resonant filters and stereo balance. The soft clipper or limiter bounds the master output.

## File formats

### Samples

Place WAV files in the data folder under `samples/`. Slots `00.wav` and `01.wav` are
reserved for factory sounds. User slots are `02.wav` through `3F.wav` in hex.
Other WAV filenames are assigned free slots at startup. Keep `slots.cfg`
with those files to preserve assignments and `names.cfg` to preserve labels.
Restart after copying by card. [Wi-Fi uploads](#wi-fi-file-transfer) refresh the library while running. Each playable file may be up to 8 MiB, little-endian RIFF/WAVE, integer
PCM format 1, 16-bit mono or stereo, up to 384 kHz. By default samples play once at their native pitch
on C4 and use linear interpolation for rate and note changes. Missing or rejected slots are
silent and marked MISSING on sample instruments.

### Instrument folders

Each folder name uses 1–12 uppercase letters, digits, spaces or dashes,
with no leading or trailing space. The text file `manifest` begins with
`TFMAP 1`, then a line with the number of keys (1–44) and layers (1–3).
Each remaining line gives four decimal numbers separated by single spaces.
They are the MIDI key, velocity, loop start and exclusive loop end in
frames. Two zero points disable looping. Rows ascend by key, then by
velocity, with the same ordered velocities at every key. Each row names a
PCM16 WAV implicitly, for example `060-080.wav` for key 60 at velocity 80.
Generated files are 48 kHz stereo. Keep all the files together.

### Saved sounds

Back up the data folder’s `sounds/` alongside `samples/`. Each `.tfs` is a
text file of at most 4096 bytes. The first line is `TFSOUND 1` for ordinary
patches or `TFSOUND 2` for instrument folders. The second line is the
uppercase display name. The `inst` line stores the original 77 decimal instrument
parameters in enum order. Pack slots start at 64. For nonzero Trim, a
`trim dB` line follows `inst` with an integer from −12 to +24. Earlier
builds skip saved sounds containing this line. The `slices` line holds the
count and, for a nonzero count, the frame boundaries. Each active non-pack
sample zone has a `sample` line with decimal slot, eight-digit hexadecimal
audio fingerprint and original filename. A folder patch has a single
`folder NAME` line in place of sample references. The last line is `end`.
Both versions load. Earlier builds skip version 2.
The app scans at startup and logs skipped files, including invalid files
and duplicate names. Song playback never reads these files.

### Songs

A `.tfly` is a text file with one record per line. Song record numbers are **decimal**.
The grid uses hexadecimal for row, chain, phrase, instrument and sample indices, and effect
values except tempo. Lines may contain up to 255 bytes before newline. Blank lines and lines
starting with `#` are ignored except for the optional tags below.
The writer uses `TUMBLEFLY 7` by default and `TUMBLEFLY 8` when the base
bank contains a one-shot or slice map. Scene-only maps work in either.
Both versions require `mix` and `key` records and finish with `end`. Version 1 loads into lane 1 with all tracks set to Tracker.

Versions 7 and 8 accept chain IDs through 255 and phrase IDs through
2047. Versions 1–6 keep the original 0–127 range for both. To share a
song with TF-M56a, keep all chain and phrase IDs below 128, including
unlinked notes, step rules and saved Vary targets. TF-M56a rejects the
whole file at the first out-of-range record and reports its line number.
This also applies to autosaves, so back up before switching builds.

This minimal song plays middle C and releases it four steps later.

```text
TUMBLEFLY 7
mix 120 80 80 80 80 80 80 80 80
key 50 3 1
enabled 1
order 0 0 0
chain 0 0 0
step 0 0 60 0 90 0 0 0
step 0 4 128 0 100 0 0 0
end
```

| Record | Fields in order |
| --- | --- |
| `mix` | BPM 40–300, eight track levels 0–100 |
| `enabled` | optional v4–v8 track mask 0–255, bit 0 for T1 through bit 7 for T8 |
| `order` | song row 0–255, track 0–7, chain 0–255 |
| `chain` | chain 0–255, position 0–15, phrase 0–2047 |
| `step` | phrase 0–2047, position 0–15, MIDI note 0–127 (−1 empty, 128 off), instrument 0–63, volume 0–100, effect ID, value, tick offset |
| `lane` | phrase, position, additional lane 1–5, then the same note fields as `step` (lane 0) |
| `key` | root MIDI 0–127, scale 0–21, seed 1–20000 |
| `pads` | track 0–7 and one to eight instrument IDs (0–63) in pad order |
| `source` | track 0–7, type 0–10, instrument 0–63, phrase lock 0/1, eight Tumbler settings, seven Butterfly settings, then the v6 settings below |
| `cells` | track and 16 column masks, 0–255 each. Bit 0 plays the bottom note |
| `motion` | track, five groups of tool settings, kick counter and eight stone positions as detailed below |
| `rings` | track and four groups of seven ring settings, outermost first |
| `lfo` | index 0–1, shape 0–4, hundredths of Hz 1–2000, steps per cycle 0–64 |
| `mod` | slot 0–7, source 0–361, target track 0–7, destination 0–30, amount −100 to 100 |
| `inst` | instrument 0–63, type, gain, pan, attack, decay, sustain, release, cutoff, resonance, pulse width, FM ratio, FM index, sample slot, then the v5 fields below |
| `slices` | v8 only, follows a single-zone non-looping sample instrument. Instrument number followed by 2–17 increasing frame boundaries. One interval plays as a one-shot. |
| `bus` | delay division 0–2, feedback 0–95, tone, delay output, room decay and room output each 0–100, filter −100 to 100 |
| `send` | track 0–7, delay and room sends 0–100 |
| `move` | order step 0–65535, repeat division 0–4, effect flags 0–7, sweep −100 to 100, mute and solo masks 0–255 |
| `export` | mode 0–3 (Song, Bars, Seconds, Score), bars 1–20000, hundredths of a second 1–2160000, 24-bit flag, 44.1 kHz flag, stems flag, minimum and maximum tempo 40–300 |

#### Variation recipes

The optional `#tf-vary` comment records the last variation. Its decimal
fields are main seed, group mask, amount (0–2), track locks, drums,
override mask, base hash and ten group seeds, followed by the title.
Group bits and seeds run in order from Key, Tempo, Groove, Notes, Chords,
Sounds, Tools, Mods and FX to Moves. Track 1 is bit zero. The base hash
is 32-bit FNV-1a of the canonical song text without Vary metadata. It
identifies the music and settings, excluding external sample bytes.
Up to 15 earlier steps appear in chronological order as
`#tf-vary-step` with the same numbers, followed by the scope fields
instead of a title. The last step carries its scope fields on
`#tf-vary-scope`. These are scope (0–6 for song, track, sound, phrase,
chain, scene, tool), ID, track, sequence row, chain position, copy mode
(0 direct, 1 Only Here, 2 Everywhere), scene and inherited letter
(0 base, 1–16 A–P), then the result hash. Replay uses the same first
free IDs at each verified input. An older single recipe means song scope.

An optional `#tf-offset` holds a zero-based scene ID, eight signed route
depth adjustments (−100 to 100) and nine whole-step shifts (−4 to 4) for performance
and the eight stick lanes. Shifts stay inside a bar and preserve point
order. Older builds ignore these extra comments. Unvaried songs keep
their format.

#### Step rules and instrument extensions

[Ratchets and step conditions](#ratchets-and-step-conditions) use one optional
v7/v8 comment per edited cell. The form is
`#tf-step phrase position lane hits ramp condition A B`. Phrase runs from
0 to 127, position 0 to 15 and lane 0 to 5. Hits is 0 (Off), 2, 3 or 4.
Ramp is 0 Flat, 1 Up or 2 Down and must be 0 with hits Off.
Condition IDs 0–6 follow Always, Probability, A:B, First, Not First, Fill
and Not Fill. Probability uses A for 1–99 and B for zero. A:B uses
1 ≤ A ≤ B and 2 ≤ B ≤ 8. All other conditions use two zeros.
Omit the record for Off with Always. Missing tags restore those defaults.
Older readers skip the comments and discard them on save.

Three optional v7/v8 comments store [Llanos instruments](#llanos-instruments)
and strokes. Omit neutral records. Earlier readers play simultaneous
gated notes, standard Courses or short Noise hits and lose the comments
on resave.

- `#tf-strum phrase position direction ms stop` follows the ordinary
  cells in the shared grid. Phrase is 0–2047, position 0–15, direction
  0 Down or 1 Up, spread 1–24 and stop 0 or 1.
- `#tf-strings scene instrument snap fret` follows the sound and any
  Courses record. Snap is 0–100. Fret 0 is standard, 1 Cuatro and
  2 Tiple. Only Courses supports 1 and 2.
- `#tf-shaker scene instrument seeds shell drag contrast` follows a
  Noise sound. All four controls are 0–100. For all patch records
  scene −1 selects the base bank, otherwise use the current zero-based
  scene. My Sounds uses `strings` and `shaker` without scene or slot.
- `#tf-courses scene instrument snap fret` follows Courses for
  3 Requinto and 4 Andina. Snap is 0–100. `#tf-perc scene instrument model`
  follows Noise for 9 Furruco, 10 Carraca and 11 Tambora. My Sounds
  uses `courses` and `perc` without scene or slot. Readers from M67a
  keep the written strums but lose these wire layouts and Snap. The
  drums become short Noise taps. Older readers discard the extra
  records on resave.

The optional v7/v8 comment `#tf-map NAME scene instrument` follows the
instrument and any `#tf-sound` tag. Underscores encode spaces in the
folder name. Scene −1 means the song. Other values identify the current
zero-based scene. Older readers use the Triangle fallback and lose
the reference on resave.

Two optional v7/v8 comments extend instruments and track mixes. Both
use scene −1 for the base or the current zero-based scene. Omit
neutral settings. Older readers skip these lines and lose them on save.

- `#tf-piece scene instrument variant amount group [detail]` follows
  the patch and any `#tf-sound`. Variants 1–6 are Crash, Ride Bow, Ride
  Bell, China, Splash and Stack over an Open Hat fallback. Amount is
  brightness and detail is size. Variant 0 uses amount for Pluck palm
  contact, Kick trigger, Snare rimshot or Tom tuning. Only Snare adds
  a trigger in detail. Both values run 0–100. Group 0–4 is Drum choke.
  Unused fields are zero. My Sounds may write `piece variant amount
  group [detail]` before slices. Older apps may skip those sounds.
- `#tf-amp scene track drive tightHz bass mid treble voicing presence cab attenuation`
  follows mix for tracks with AMP (0–7). Drive is 1–100, Tight is 30–160 Hz.
  Cab 0 is closed, 1 open.
  Attenuation is unsigned 0–24. The five tone controls run 0–100.

The optional v7/v8 comment `#tf-trim scene instrument dB` follows the
instrument and any slice and `#tf-sound` records. Scene is −1 for the
song or the current zero-based scene index. The final field is a whole
number from −12 to +24. Omission means 0 dB. Earlier readers ignore
the line and discard it on save.

The optional v7/v8 comment `#tf-pack scene instrument first` follows the
instrument and any `#tf-sound` tag. Scene −1 denotes the song. Other values
identify the current zero-based scene. The final number is the decimal index
of the first WAV in the pack patch. The reader restores the fixed SAMPLE
slots and keeps the saved roots, splits, envelope, loop and filter. Earlier
readers see a Triangle patch. Re-saving with one loses the pack selection.

[Pad moves](#sticks-and-the-same-with-buttons) use optional v7/v8 comments.
`#tf-pad2 track tick lx ly rx ry flags` stores a complete new point.
The original `#tf-pad` has the same fields. Its lanes retain their
original sends, return levels, flick thresholds and Steer routing,
including on resave. Editing a point preserves its lane format.
Recording a replacement pass uses the new mapping for that lane.
A single lane cannot mix the two tags. Older builds skip new lanes
and can still play the rest of the song.
Tracks run from 0 to 7 and ticks from 0 to 393215, strictly increasing
per track, up to 1,024 points each. All axes are −63 to 63. Flag bits
0 and 1 mark left and right latches and bit 2 selects steering.
A single `#tf-pad-cc mask` enables filter CC for the selected tracks
(0–255, bit 0 for T1). Missing lanes and masks are neutral. These tags
are shared by all scenes. Older builds ignore them and drop them on save.

The optional v7/v8 bow comment follows an Ensemble `#tf-sound` record.
Use `#tf-orch target instrument model stroke position rosin body players vibrato ring`.
Target −1 means the base song. A scene uses its own zero-based target.
Model 1 selects the bow. Stroke 0–4 means détaché, spiccato, sautillé,
legato or bridge. Body 0–3 means violin, viola, cello or bass. Players
ranges from 1 to 3. Other controls run from 0 to 100, with Spread stored
in the Ensemble patch. An absent or all-zero payload keeps the original
sound. An older reader skips the comment, plays the fallback patch and
drops the bow settings on save. My Sounds stores the same payload from
model onward on an optional `orch` line before `slices`. Older versions
skip standalone sounds containing the new line.

Winds extend the same model IDs and field count. The writer uses
`#tf-orch-wind target instrument model attack p1 p2 tongue p4 p5 vibrato`
after `#tf-sound`. Attack is 0 for Tongued or 1 for Slurred. The other
controls run from 0 to 100. My Sounds uses `orch` from model onward.

| Model | Fallback | p1 | p2 | p4 | p5 |
|---|---|---|---|---|---|
| 2 | Pipe | Breath | Overblow | Register | 0 |
| 3 | Saw or Pulse | Bore | Reed | Break | Air |
| 4 | Ensemble | Bell | Bloom | Settle | Slide |

The reader also accepts these IDs on `#tf-orch`. M56a and v0.10.0
reject unknown IDs on that tag, so saves use the longer spelling.
Those versions ignore the wind comment, play the underlying sound
and lose the extra controls on resave. Their standalone sound readers
skip patches with unfamiliar models.

Kettle, Hammer and Courses use the same eight model bytes in
`#tf-orch-struck target instrument model 0 p1 p2 p3 p4 p5 0`.
A matching `#tf-sound` must precede the record in the same bank.
Target −1 selects the base bank. Other targets select the current
zero-based scene. Parameters run from 0 to 100.

| Model | Fallback | p1 | p2 | p3 | p4 | p5 |
|---|---|---|---|---|---|---|
| 5 Kettle | Membrane | 0 | 0 | 0 | 0 | 0 |
| 6 Hammer | Pluck | Hammer | Unison | Board | Damping | 0 |
| 7 Courses | Pluck | Course | Split | Pick | Palm | Ring |

Kettle shares Strike and Damping with Membrane. Its fallback uses
Tension 50. The reader also accepts these IDs on `#tf-orch`. Earlier
builds ignore the longer tag and lose it on resave. My Sounds uses
`orch` from model onward. Do not combine these records with a Piece
or keyboard stop. Harp, organ stops and metal bars use ordinary patches.

The Baroque Pluck stops use `#tf-keyboard target instrument stop palm 0 [sensitivity]`.
Stops 7–11 select single, double, octave, tangent and Bebung. Both
percentages run from 0 to 100. Omitted sensitivity means fixed attack.
Ordinary Pluck keeps its original velocity response. The optional record
`#tf-well target id hz reference` stores IDs 14–17 in the order shown in
the tuning picker, with reference 0–11 for C through B. Old readers skip
these comments and play ordinary Pluck in standard tuning.

The optional v7/v8 comment `#tf-tuning target id hz [intervals...]` stores
one [tuning](#choose-a-tuning) per target. Target −1 is the base song.
Targets 0–15 refer to existing scene letters and follow `#tf-order`.
Each omitted target defaults to 12-TET at 440 Hz and saves omit that default.
IDs 0–12 are 12-TET, Just major, Just minor, Pythagorean, 1/4 Meantone,
Rast, Bayati, Hijaz, Slendro, Pelog, 19-EDO, 24-EDO and Bohlen-Pierce.
The reference is an integer from 415 through 466. Only ID 13 (Scala)
takes extra fields, the 1–24 successive absolute pitches in thousandths
of a cent, including the period. For example, `#tf-tuning -1 5 432` sets
Rast at 432 Hz. Older readers skip the tags, play the same key numbers
in standard tuning and discard the tags on save.

[MIDI output](#play-an-external-instrument) uses optional v7/v8 comments.
Each track can have one `#tf-midi` followed by the card and port token
(or `-` for none), track 0–7, mode 0 Internal / 1 MIDI / 2 Both, channel
1–16 and program 0 Keep / 1–128 GM. A single `#tf-clock 1` enables clock
output. For example, `#tf-midi Piano.0 0 2 1 1` routes T1 to Both on
channel 1 with GM grand piano. Default routes and disabled clock require
no records. Older builds ignore these comments, play the tracks internally
and discard routing on resave.

A single optional `#tf-fx` comment in v7 or v8 stores [master effects](#master-effects).
Saves omit the line when all 18 fields match the defaults. An older
reader skips it, uses Room and the division in `bus` (0 eighth, 1 dotted
eighth, 2 quarter), and drops the extra settings on resave.

| Fields in order | Values | Defaults |
| --- | --- | --- |
| Time override, Free Time, Ping-Pong | 0 use `bus`, 1 sixteenth, 2 sixteenth triplet, 3 eighth triplet, 4 quarter triplet, 5 free. Then 1–1500 ms and 0/1 | `0 375 0` |
| Reverb, Size, Pre-Delay, Damping | 0 Room / 1 Hall, 0–100%, 0–200 ms, 0–100% | `0 65 16 45` |
| Trigger, Amount, Attack, Release, Duck Track mask | 0 Off / 1–8 track / 9 Pulse, 0–100%, 0–100 ms, 10–2000 ms, 0–255 with T1 in bit 0 | `0 0 5 250 0` |
| Glue, Limiter, Warmth, Low, Mid, High | 0–100%, 0/1, 0–100%, then three gains from −12 to +12 dB | `0 0 0 0 0 0` |

A separate optional `#tf-dynamics` comment in v7/v8 stores the following
15 integers in order. At defaults the line is omitted. Older readers
skip it and discard these controls on resave. The original 18-field
`#tf-fx` record is unchanged.

| Fields in order | Values | Defaults |
| --- | --- | --- |
| Compressor, Amount, Ratio | 0/1, 0–36 dB below full scale, 0/1/2 for 2:1/4:1/8:1 | `0 12 0` |
| Attack, Release, Makeup, Auto | 1–100 ms, 10–2000 ms, 0–18 dB, 0/1 | `10 150 0 0` |
| Pump, Trigger, Mode, Duck Track mask | 0/1, 0 Off or track 1–8, 0 Note / 1 Audio, 0–255 with T1 in bit 0 | `0 0 0 0` |
| Depth, Release, Free Time, Curve | 0–100%, 0 Free MS or 1–4 for 1/16 through 1/2, 10–3000 ms, 0 Linear / 1 Fast / 2 Slow | `50 2 250 0` |

#### Scenes and captions

An arrangement adds these optional comment records before `end`. Readers
that predate scenes skip them and play the base song. Saving with those
readers drops the arrangement. An unarranged song writes none of them.

| Record | Fields in order |
| --- | --- |
| `#tf-scene` | Starts the next letter A–P. Length 0 Hold or 1–64 bars, exit 0 Cut / 1 Fade / 2 Fill, fade 1–16, ramp 0–16, lift −12 to 12, sounds 0 Previous / 1 Captured, mute and enabled masks 0–255. |
| `#tf-s` | One setting for the current scene, using the normal name and field order. Each scene needs `mix` and `key`. Other settings use song defaults when omitted. Allowed names are `#tf-rhythm`, `#tf-feel`, `#tf-chord`, `#tf-harmony`, `pads`, `send`, `source`, `#tf-loop`, `cells`, `motion`, `rings`, `inst` and `slices`. Scene-local slices work in either version. |
| `#tf-order` | Ends the final scene. First number 0 Stop / 1 Loop, followed by 1–48 zero-based scene indices. For example `#tf-order 1 0 0 1 0 2` loops A A B A C. |
| `#tf-row` | Scene index and SEQUENCE start row (0–255). At most one per letter. Zero is the default and is omitted on save. |
| `#tf-caption` | Scene index, local bar (1–64) and text. Up to four different bars per letter. |

Put these last two extensions after `#tf-order` and before `end` in v7
or v8. Numbers are decimal, with A = 0, B = 1 and so on. For example,
E enters at row 04 and a tip appears on its ninth bar as it reaches 05.

```text
#tf-row 4 4
#tf-caption 4 9 New row! The snare roll speeds up|SEQUENCE row 05 > T2 > CHAIN 12
```

Use one or two nonblank lines of 1–40 printable ASCII characters each,
with one vertical bar between lines. Keep the whole record on one file
line. Repeated letters share tips. Shortening a scene leaves later tips
in the file for when it grows again. Earlier readers ignore both records,
start at row 00 and lose these extensions on resave.

Five further optional comment records extend v7 and v8. Older readers skip them.
Saving from an older build discards these settings. The example gives
T1 a triad following one bar of I and two bars of vi.

```text
#tf-chord 0 0 1
#tf-chord 9 1 2
#tf-harmony 0 1 3 0 2
```

- `#tf-chord` gives the degree as semitones above the tonic (0–11),
  quality (0–7 in picker order) and bars (1, 2 or 4). Up to 16 lines
  play in file order. Omit all for off.
- `#tf-harmony` gives track (0–7), follow (0 Scale, 1 Chord, 2 Chord+Scale),
  harmony (0 Off, 1 Third, 2 Fifth, 3 Triad, 4 Octave, 5 Power),
  role (0 Off, 1 Root, 2 Bass, 3 Drone) and octave (0–5).
  Omitted tracks use `0 0 0 2`.

The optional v7/v8 comment `#tf-arpeg scene track mode input rate octaves gate latch retrigger accent`
appears at most once per track and scene. Scene −1 means the base song.
Scene records use zero-based indices and follow `#tf-order`. Track is 0–7.
Modes 0–7 are Off, Up, Down, Up-Down, Down-Up, Random, As Played and Chord.
Inputs 0–2 are Keys / MIDI, Harmony and Tool. Rates 0–7 are 1/4, 1/4T,
1/8, 1/8T, 1/16, 1/16T, 1/32 and 1/32T. Octaves is 1–4 and Gate is 1–100.
The last three fields are 0 or 1. Missing settings default to
`0 0 4 1 75 0 1 0`. Older builds skip the comment and discard it on save.

Neutral rhythm settings need no extra records. For example,
`#tf-rhythm 4 0 35 0 20 15 5 0` selects 7/8 grouped 2+2+3 with 35%
sixteenth swing, three accent amounts and the click off.
`#tf-feel 0 3 -1 10 12` gives T1 3/2× speed, inherited swing and
humanize at 10 ms and 12%.

| Tag | Fields in order |
| --- | --- |
| `#tf-rhythm` | Meter 0–5 in the table above, group 0-based in listed order, swing 0–75, grid 0 sixteenths or 1 eighths, downbeat, backbeat and offbeat each 0–100, click 0/1 |
| `#tf-feel` | Track 0–7, speed ID 0–5 for 1×, 1/4×, 1/2×, 3/2×, 2×, 4×, swing −1 Use Song or 0–75, timing 0–20 ms, velocity 0–30% |

LOOP is tool ID 11 in memory. Its `source` record uses the Tracker
fallback (0), so previous builds play any underlying phrases. A following
`#tf-loop` line stores the track, active flag and eleven values. For example,
T1 with all defaults uses `#tf-loop 0 1 0 0 0 1000 0 4 100 1 0 4 0`.
Inactive edits use flag 0 and leave the selected tool intact.

| Fields in order | Values |
| --- | --- |
| Length, Fit | 0–6 for Auto through 16 bars, 0 Trim / 1 Stretch / 2 Repitch |
| Start, End | Thousandths 0–999 and 1–1000, Start before End. Negative Start −1 through −16 selects that one-based slice. |
| Restart, N | 0 Every Loop / 1 Every N / 2 Once / 3 Free, 1–64 bars |
| Chance, Skip | 0–100 percent, 1–4 pass interval |
| Follow Key, Crossfade, Join | 0 Off / 1 Song / 2 Chord, 1–10 ms, 0 Next Bar / 1 In Phase |

Detect writes Auto in `#tf-loop` plus an optional `#tf-detect scene track`
after the settings and any arrangement order. Scene −1 selects the base
song. Older readers use Auto. A single WAV from a multi-zone pack sound
uses `#tf-wave scene instrument index` after the fallback instrument.
The index is 0–74 in the pack. Earlier readers keep the Triangle
fallback. Neither addition changes the song version.

The WAV stays in its sample slot, referenced by the usual instrument.
Keep the bank and slot assignments with the song.

#### Legacy song versions and tool IDs

Scale IDs 0–9 are Chromatic, Major, Minor, Dorian, Phrygian, Lydian,
Major Pentatonic, Minor Pentatonic, Hirajoshi and Whole Tone. IDs 10–21 are Mixolydian,
Locrian, Harmonic Minor, Melodic Minor, Blues, In-sen, Iwato, Pelog,
Phrygian Dominant, Hungarian Minor, DIM H-W and DIM W-H, in that order.
Older ten-scale builds reject the whole song if it uses any of these IDs.
This build loads an otherwise valid song with a future scale ID as Chromatic.
Saving that song writes ID 0. Negative scale IDs remain invalid.

The loader accepts v1–v8, including files with the legacy `BRICKSYNTH` header. Files from v1–v3 and the earlier four-level v4
used for recording open with tracks 5–8 empty. Eight-track v4 retains all
tracks. Readers supporting only v7 cannot open v8 saves. Keep copies before upgrading. Without an `enabled` record, a track
starts enabled if it uses a tool other than Tracker or has a linked note in
any lane. An entirely empty legacy song opens on ADD TRACK on PLAY.
New saves and autosaves include eight levels and an explicit mask, so even
empty enabled tracks and disabled tracks with music survive a reload.
Bit 0 of each mix mask controls track 1 and bit 7 controls track 8. Mod sources 0 and 1 select LFOs. Each track then
has six consecutive sources for X, Y, Z and its twin’s X, Y, Z.

Version 6 keeps modulation inputs 0–49 unchanged. For each zero-based
track `t`, add the following offsets to `50 + 22*t`. Offsets 0–15 alternate
sine and cosine for planets 1–8. Offset 16 gives alignment, 17 sync, 18
mean phase, 19 population, 20 births and 21 current column density.
Planet signals are bipolar. The rest run from 0 to 1, with population
and births divided by 128 and column count divided by 8.

TOOL types 0–5 are Tracker, Tumbler, Butterfly, Orrery, Fireflies and
Life. Version 6 appends the groups below to each `source`, including
inactive settings. Older files acquire the defaults. The `cells` record
defaults to an empty grid.

| Group | Fields in order | Defaults |
| --- | --- | --- |
| Orrery | planets 1–8, ratio set 0–4 (3:4:5, 2:3, 4:5:6:7, Fractions, Golden), spread 1–7, pickups 1–4, eccentricity 0–80, swing 0–50 | `3 0 2 1 0 0` |
| Fireflies | count 4–32, coupling and spread 0–100, quantise 0 free / 1 sixteenth / 2 eighth | `12 34 70 1` |
| Life | rule 0 Conway / 1 HighLife / 2 Seeds, density 1–100, generation 0 step / 1 bar / 2 two bars / 3 four bars, cap 1–6, seed 0 random / 1 glider / 2 R-pentomino / 3 mirror, auto re-seed 0/1 | `0 28 1 3 0 1` |
| Actions | scatter counter 0–65535, grid revision 0–65535, start from drawn cells 0/1 | `0 0 0` |

Version 7 adds types 6–10 in the order below. The `source` and `cells`
records retain their v6 widths. The optional `motion` record contains
these fields after the track number. Quantise uses 0 free, 1 sixteenth,
2 eighth. A layout selection in the editor fills the position list.
The stored positions always take precedence.

| Group | Fields in order | Defaults |
| --- | --- | --- |
| Pendulums | count 4–16, cycle 0/1/2 for 8/16/32 bars, spread 1–4, amplitude 10–100, damping 0–100, extremes 0/1 | `8 1 2 80 25 0` |
| Double Pendulum | length and mass ratios 50–200 in hundredths, start angle 30–175 degrees, damping 0–100, notes/s 1–20, twin 0/1 | `100 100 145 0 6 0` |
| Rain | tenths of drops/s 1–60, hundredths of pond heights/s 40–180, stones 3–8, layout 0–2, damping 0–100, quantise | `16 80 5 0 60 0` |
| Swarm | boids 8–48, cohesion 0–100, speed 10–100, zones 4–8, hits/s per zone 1–12, quantise | `24 50 55 6 3 1` |
| Rings | count 1–4, selected ring 1 through count | `3 1` |
| Actions and pond | kick counter 0–65535, eight distinct cells 0–127 numbered left to right from bottom left. The first Stones entries are active | `0 34 92 82 44 71 23 105 54` |

Each group in `rings` stores steps (1–32), hits (0 through steps),
rotation (0 through steps minus one), scale degree (0–24), velocity
(1–100), probability (0–100%) and accent (0–100). The four defaults
are `8 3 0 0 83 100 15`, `16 5 2 4 67 85 20`, `12 5 1 7 55 75 25`
and `16 7 3 10 50 70 20`. Saves include inactive rings.

Inputs 0–225 keep their meanings. Add the following offsets to
`226 + 17*t` for zero-based track `t`. Inactive signals are zero.
Mean angle, arm sines, angular velocities and heading are bipolar.
The others range from zero to one.

| Offsets | Signals in order |
| --- | --- |
| 0–1 | Pendulum alignment, mean angle |
| 2–6 | Inner and outer sine, inner and outer angular velocity, energy |
| 7–8 | Drop rate, ripple energy |
| 9–11 | Flock density, spread, heading |
| 12–16 | Phases of rings 1–4, probability-weighted hit density |

In v7 and v8, `#tf-model scene track type` takes all 27 integers below,
in order. Use −1 for the main song or a zero-based scene after `#tf-order`.
Type 12 selects Bouncing Ball, 13 Logistic Map and 14 1D Automaton.
Type 0 only stores inactive settings. Omit the record when all three are
inactive and at defaults. The ordinary `source` line uses Tracker for
active models. Older readers can play linked phrases and ignore both new
comment records. Saving in an older build loses the model data.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Balls, restitution × 100, height, units, re-drop | 1–4, 50–95, 1–16, 0/1 (100 ms or 1/16), 0–2 (now, beat, bar) | `2 76 3 1 1` |
| Tilt, zones, drift, four starting degrees | −100–100, 2–4, −4–4, each 0–24 | `0 3 0 0 2 4 7` |
| R × 1000, rate, octaves, mode, threshold %, period quantise | 2800–4000, 0–2 (1/4, 1/8, 1/16), 1–4, 0–2 (melody, rhythm, both), 1–99, 0/1 | `3820 2 2 0 60 0` |
| Rule, width, rate, max notes, wrap, seed, drum lanes, previous row low and high halves | 0–255, 8–32, 0–2 as above, 1–6, 0/1, 0–2 (single, random, previous), 0/1, each 0–65535 | `30 16 1 3 1 1 0 256 0` |

Use `#tf-model-mod` in place of `mod` with the same field order for inputs
362–409. Add offsets 0–5 to `362 + 6*t` for zero-based track `t` to read
impact speed, maximum ball height, x, R scaled from 2.8–4.0, fraction
of live cells and fraction changed. All range from zero to one. Unused
signals are zero.

In v7 and v8, `#tf-force scene track type` takes the 15 integers below.
The scene and track numbering and Tracker fallback match `#tf-model`.
Use type 15 for Spring Chain, 16 for Magnet Pendulum, 17 for Sandpile
or 0 for inactive settings. Both records may be present on one track.
An older build ignores force records and loses them on resave. No live
simulation state is saved. Restarting repeats the seeded conditions.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Masses, tension %, damping %, pluck position %, pluck rate, probe position % | 6–24, 1–100, 1–100, 0–100, 0–5 (manual, bar, 1/2, 1/4, 1/8, 1/16), 0–100 | `10 42 45 30 2 50` |
| Magnets, strength %, friction %, release after bars | 3–5, 1–100, 1–100, 1–8 | `3 60 10 2` |
| Grid side, rate, position, max notes, mapping | 6–12, 0–2 (1/4, 1/8, 1/16), 0–2 (centre, random, stick), 1–6, 0–2 (rows, columns, drums) | `8 2 0 3 0` |

`#tf-force-mod` uses the same fields as `mod` for inputs 410–457. For
zero-based track `t`, add offsets 0–5 to `410 + 6*t` for chain energy
(Spring), displacement (Probe), magnet distance (Nearest), bob speed
(Speed), last avalanche size (Topples) and grid fill (Fill). Displacement runs from −1 to 1. The others run from
zero to one, with avalanche size reaching one at a grid's worth of
topples. Unused inputs are zero.

In v7 and v8, `#tf-duet scene track type` takes the 12 integers below.
Use scene −1 for the main song, otherwise a zero-based scene after
`#tf-order`. Type 18 selects Predator-Prey, 19 selects Markov Learner
and 0 preserves inactive edits. Older readers skip these comments and see
Tracker for either active tool. Resaving there loses the extension.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Birth rate, predation, cycle in local bars, prey balance %, noise % | 1–100, 1–100, 4–32, 0–100, 0–100 | `50 50 8 50 0` |
| Mode, order, temperature, window, density %, pause in beats, learned count | 0–2 (Learn, Play, Learn+Play), 1–2, 0–100, 16–256, 0–100, 1–8, 0–window | `0 2 50 64 100 2 0` |

`#tf-memory scene track offset` carries 1–32 decimal words per line in
chronological order, starting at offset 0. Bits 0–7 store pitch minus
song root plus 127 (0–254). Bits 8–11 store the preceding onset gap
in sixteenths rounded to 1–16, minus one. Bits 12–15 hold the high four
bits of MIDI velocity. The first attack uses a one-step gap. Simultaneous
attacks become separate steps. The sequence supplies both transition
orders for pitch, gap and velocity. An unseen pair falls back to one
previous value, then to all observations.

`#tf-duet-mod` uses the fields of `mod` for inputs 458–489. Add offsets
0–3 to `458 + 4*t` for zero-based track `t` to get prey, predators,
novelty (one minus the learned probability of the selected pitch) and
density (fraction of the last 16 local steps played). All are 0–1.
Inactive signals are zero.

In v7 and v8, `#tf-battle scene track type` takes the 23 integers below, with
type 20 for Battle or 0 for inactive settings. Older readers see Tracker and
lose the record on resave.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Nine switches: shot burst, launch, missile hit, small, middle and large blast, station hit, station lost, gate jump | each 0/1 | `1 1 1 1 1 1 1 1 1` |
| Clock, end, snap %, grid, gap, longest in sixteenths | 0/1 (seconds, tempo), 0/1 (stop, repeat), 0–100, 0–5 (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), 1–16, 1–32 | `0 1 100 3 2 4` |
| Pitch, range, octave, distance, width %, feel %, weakest, accent % | 0–3 (figure, left-right, strength, root), 1–24, −3–3, 0–3 (nothing, octave, filter, both), 0–100, 0–100, 1–127, 0–100 | `0 10 0 2 70 70 1 0` |

`#tf-battle-mod` uses the fields of `mod` for inputs 490–505. For zero-based
track `t`, `490 + 2*t` is the intensity of the fight and the next one the last
blow. Both are 0–1 and zero without a list.

One list belongs to the whole song. `#tf-fight count length bpm` holds 1–4096
events, the milliseconds until it repeats (1000–1048575) and the tempo at which
the Tempo clock runs in real time (40–300). `#tf-fight-hits index` lines follow
with up to 18 words each, starting at that event. A word is 12 lowercase hex
digits: five for milliseconds, one for the kind (0–8 as above), two each for
strength 1–127, side 0–127 (64 is the middle) and distance 0–127 (0 is near).
Times never decrease. The fullest list takes about 58 KB. A song with a
damaged or incomplete list does not load.

In v7 and v8, `#tf-machine scene track type` takes the 37 integers below, with type
21 for Gears, 22 for Pinball, 23 for Growing Plant or 0 for inactive settings. Older
readers see Tracker and lose the record on resave.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Gears: wheels, teeth of four wheels, notes of four wheels | 2–4, each 3–16, each 0–24 | `4 3 5 7 8 7 4 2 0` |
| Gears: one tooth, octave, length in sixteenths, accent %, drum lanes | 0–5 (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), −3–3, 1–16, 0–100, 0/1 | `3 0 2 60 0` |
| Pinball: bumpers, table, slope %, kick %, skill % | 3–8, 0–99, 0–100, 0–100, 0–100 | `7 0 50 70 85` |
| Pinball: quantise, next ball, longest in bars, range, octave, calls | 0–2 (free, 1/16, 1/32), 0–2 (beat, bar, two bars), 1–16, 3–24, −3–3, 0–3 (off, start, end, both) | `1 0 4 10 0 3` |
| Plant: rule, branching, grows in bars, then, stays in bars | 0–4 (fern, bush, vine, reed, willow), 2–4, 1–32, 0–2 (hold, prune, again), 0–16 | `0 3 4 1 4` |
| Plant: turn, lift, changes %, rate, octave, length, seedling | 0–4, 0–7, 0–100, 0–5 as above, −3–3, 1–16, 0–99 | `2 2 25 3 0 2 0` |

`#tf-machine-mod` uses the fields of `mod` for inputs 506–553. Add offsets 0–5 to
`506 + 6*t` for zero-based track `t` to get the cycle and the meeting of Gears, the
height and speed of the ball, and the growth and reach of the plant. All are 0–1 and
zero while another tool plays.

In v7 and v8, `#tf-game scene track type` takes the 38 integers below, with type 24 for
Marble Run, 25 for Billiards, 26 for Drum Skin or 0 for inactive settings. Older readers
see Tracker and lose the record on resave.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Marbles: rows, switches, flips after, one row, drop every, chutes | 2–6, 0–99, 1–4, 0–5 (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), 1–8, 0–3 | `4 0 1 3 2 1` |
| Marbles: notes, spread, octave, length in sixteenths, rare accent % | 0–2 (across, from middle, drum lanes), 1–4, −3–3, 1–16, 0–100 | `1 2 0 2 50` |
| Billiards: balls, set up, break, next one, aim in degrees, power %, roll %, cushions % | 3–10, 0–2 (triangle, ring, scattered), 0–99, 0–1 (same, new), −45–45, 0–100, 0–100, 0–100 | `8 0 0 0 0 85 70 70` |
| Billiards: quantise, breaks on, range, octave, length | 0–2 (free, 1/16, 1/32), 0–2 (1, 2, 4 bars), 3–24, −3–3, 1–16 | `1 0 10 0 2` |
| Skin: struck by, strike every, force %, off centre %, wander %, crosses in, ring % | 0–8 (0 is the clock), 1–32, 10–100, 0–100, 0–100, 2–32, 0–100 | `0 8 80 60 30 8 50` |
| Skin: markers, places, hearing %, quantise, spread, octave, length | 2–6, 0–3 (line, ring, spiral, scattered), 0–100, 0–2 as above, 1–4, −3–3, 1–16 | `5 2 50 1 2 0 2` |

`#tf-game-mod` uses the fields of `mod` for inputs 554–601. Add offsets 0–5 to
`554 + 6*t` for zero-based track `t` to get the round and the last exit of the marbles,
the energy and the share of rolling balls, and the strength and the middle of the skin.
All are zero while another tool plays.

In v7 and v8, `#tf-nature scene track type` takes the 40 integers below, with type 27 for
Lightning, 28 for Tides, 29 for Slime Paths or 0 for inactive settings. Older readers
see Tracker and lose the record on resave.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Lightning: sky, charges in, uneven %, strikes on, one step, steps, branches | 0–99, 1–32, 0–100, 0–2 (beat, bar, 2 bars), 1–5 (1/8, 1/8T, 1/16, 1/16T, 1/32), 4–16, 0–6 | `0 8 0 1 5 10 3` |
| Lightning: branch level %, jagged %, return stroke, flicker, range, octave, length, return length | 0–100, 0–100, 0–3 (off, root, octave, chord), 0–3, 3–28, −3–3, 1–8, 1–32 | `45 40 3 1 15 0 1 8` |
| Tides: moon 1, moon 2 in bars, pull %, ahead in sixteenths, wind %, marks, top mark % | 1–32, 1–32, 0–100, 0–15, 0–100, 3–12, 40–100 | `4 5 60 0 20 7 90` |
| Tides: plays, quantise, spread, speed accent %, octave, length | 0–2 (both ways, rising, falling), 0–5 (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), 1–4, 0–100, −3–3, 1–32 | `0 3 2 50 -1 12` |
| Slime: places, food spots, foragers, one cell, follow trail %, trail lasts, food moves | 0–99, 3–8, 1–16, 0–5 as above, 0–100, 1–32, 0–32 (0 is never) | `0 6 4 3 60 4 8` |
| Slime: play by, spread, busy accent %, octave, length | 0–1 (notes, drum lanes), 1–4, 0–100, −3–3, 1–16 | `0 2 70 0 2` |

`#tf-nature-mod` uses the fields of `mod` for inputs 602–649. Add offsets 0–5 to
`602 + 6*t` for zero-based track `t` to get the charge and the flash of the lightning, the
height and the speed of the water, and how settled the paths are and the place of the last
spot. All are zero while another tool plays.

In v7 and v8, `#tf-weather scene track type` takes the 52 integers below, with type 30 for
Bamboo Tube, 31 for Seashore, 32 for Thunderstorm or 0 for inactive settings. Older readers
see Tracker and lose the record on resave.

| Fields in order | Ranges | Defaults |
| --- | --- | --- |
| Tube: tubes, fills in, sizes apart %, uneven %, into the next %, snaps to, pour note % | 1–6, 1–32, 0–100, 0–100, 0–100, 0–6 (free, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), 0–100 | `3 4 60 20 0 4 35` |
| Tube: spread, full accent %, octave, length | 1–4, 0–100, −3–3, 1–16 | `2 70 0 2` |
| Tube: notes, sounds, sound level %, detail, knock | 0–1, 0–1, 0–100, 0–1 (light, full), 0–3 (bamboo, tube, stone, mixed) | `1 1 70 1 0` |
| Sea: weather, moves to, in bars, wave every, wave size %, waves in a set, wind % | 0–5 (calm, breeze, swell, rain, storm, fog), 0–6 (stays, then as weather), 1–64, 1–16, 10–100, 1–9, −100–100 | `1 0 16 8 80 5 40` |
| Sea: one step, range, burst notes, octave, length | 0–5 (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), 5–24, 0–4, −3–3, 1–16 | `3 14 3 0 2` |
| Sea: notes, sounds, sound level %, detail | 0–1, 0–1, 0–100, 0–1 | `1 1 70 1` |
| Storm: sky, distance, moves to, in bars, charges in, uneven %, strikes on | 0–99, 0–12, 0–12, 0–64 (0 stays), 1–32, 0–100, 0–2 (beat, bar, 2 bars) | `0 6 1 16 8 50 1` |
| Storm: steps, rain %, hush %, range, octave, length, thunder length | 4–16, 0–100, 0–100, 5–28, −3–3, 1–16, 1–32 | `10 50 80 15 0 1 8` |
| Storm: notes, sounds, sound level %, detail, thunder | 0–1, 0–1, 0–100, 0–1, 0–3 (rolling, bolt, deep, mixed) | `1 1 80 1 3` |
| Reserved (old X counter, ignored) | 0–65535 | `0` |

`#tf-weather-mod` uses the fields of `mod` for inputs 650–697. Add offsets 0–5 to
`650 + 6*t` for zero-based track `t` to get the water and the knock of the tubes, the height
and the foam of the sea, and the charge and the flash of the storm. All are zero while
another tool plays.

In v7 and v8, `#tf-dna scene track type` stores type 33 (0 if inactive) followed by
gene (0–8 in menu order, 9–24 for file slots), start (1–10000), length (0–10000),
speed (0–5 in menu order), range (2–8 half octaves), second voice (0–2), level and
mutation (each 0–100), next and HBB (each 0–1). Defaults are `0 1 0 1 5 0 58 0 0 0`.
`#tf-dna-mod` uses the fields of `mod`. Position and water are inputs `698 + 2*t` and
`699 + 2*t`. Each referenced slot has ordered `#tf-bases slot letters byte-offset hex`
lines. Slot numbers start at 0. Each byte holds four letters from the low bits up,
with T C A G numbered 0–3. The last byte can include padding.

In v4–v8, append a tick offset (0–5) to every step and lane. It delays a note
within its step. Tempo commands require zero offset. A `pads` record contains
a track followed by one to eight instrument IDs in pad order. The editor
displays the offset in TICK. v1–v3 default to zero offset and no pads.

Version 1 and 2 songs acquire zero sends, a neutral master filter and an empty
performance track. See [v3 fields and defaults](reports/BS-M4-REPORT.md#song-format-v3)
for new records and [the complete v2 field reference](reports/BS-M3-REPORT.md#song-format-v2) for tool
parameters, modulation ranges and defaults. Omitted links are empty. Omitted steps keep the voice playing. Empty notes can still apply
effects. Omitted instruments start with `0 70 0 5 140 60 180 12000 10 50 2 25 0`.
Types 0–6 are sine, variable-width square, saw, triangle, noise, two-operator FM and sample.
Gain, sustain and resonance run 0–100. Pan runs −100 (left) to 100 (right). Envelope times
are 0–5000 ms, cutoff 30–20000 Hz, pulse width 1–99%, FM ratio 1–16, FM index 0–100
in tenths, and sample slot 0–63.

In v5–v8, append **all** the following groups to each `inst` in order, including
controls for inactive engines. The full record has an instrument number and
58 parameters. Omitted instruments and older songs acquire these defaults.
Unless marked otherwise each new control runs from 0 to 100.

| Type | Additional fields in order | Defaults |
| --- | --- | --- |
| 6 Sample | MIDI root 0–127, key tracking, loop 0/1, start and end in thousandths 0–1000 with start below end, zones 1–4 | `60 100 0 0 1000 1` |
| Sample zones 2, 3, 4 | Three triples of ascending split 1–127, slot 0–63 and MIDI root 0–127 | `48 1 48 60 2 60 72 3 72` |
| 7 Pluck | damping, brightness, pick position, stretch | `25 65 30 10` |
| 8 Drum | model 0–7 (kick, snare, closed hat, open hat, tom, clap, rim, cowbell), sweep, click, drive, body, length | `0 65 25 30 55 52` |
| 9 Wavetable | position | `35` |
| 10 Supersaw | saws 1–7, detune, mix, stereo spread | `7 34 65 70` |
| 11 Organ | harmonic levels 1, 2, 3, 4, 6, key click, rotary | `90 54 32 22 12 20 40` |
| 12 Mallet | material 0–3 (marimba, vibes, glass, bell), hardness, ring | `0 60 50` |
| 13 Granular | grain size 10–250 ms, density, position, spray, transpose −24 to +24 semitones. Uses the first sample slot and root. | `80 80 40 20 0` |

An optional v7/v8 comment follows the matching instrument and any slice
map. Its form is `#tf-sound scene instrument type filter ...`. Scene is −1
for the song or the current zero-based scene index inside its block.
Use the tag on its own line, including inside scenes. The type is 0–19.
Filter is 0–4 in LP, HP, BP, Notch, Ladder order. Append all six control
groups below, even for inactive engines. Controls run from 0 to 100
unless specified. The tag is omitted for an original engine with LP and
default extensions. Older readers ignore it and play the fallback type
in the unchanged 58-parameter `inst` record. Saving again in an older
build drops the extensions.

| Type | Fields in order | Defaults | Fallback |
| --- | --- | --- | --- |
| 14 Ensemble | spread, chorus, bite | `38 55 12` | Supersaw |
| 15 Voice | vowel, breath, size | `0 12 55` | Organ |
| 16 Pipe | breath, overblow | `32 15` | Triangle |
| 17 Membrane | tension, damping, strike | `50 40 65` | Mallet |
| 18 Analog | sub, glide 0–500 ms, drive, pitch drop | `50 0 20 0` | Saw |
| 19 Chip | wave 0–2 (pulse, triangle, noise), duty 0–3 (12.5, 25, 50, 75%), crush 0–15 | `0 2 0` | Pulse |

#### Modulation and step effects

Mod destinations 0–12 are cutoff, resonance, gain, pan, pitch, FM index,
pulse width, spin, gravity, chaos, speed, delay send and room send.
IDs 13–19 control delay time, feedback, tone, delay mix, room decay,
room mix and filter on the shared bus. Mod destinations 20–30 target tracks. In order they control pluck brightness
and damping, drum drive and body, wave position, saw detune and mix, rotary,
mallet hardness, grain position and grain density.

| ID | Command | Value and timing |
| --- | --- | --- |
| 0 | None | No effect |
| 1 | ARP | Hex XY cycles root, +X and +Y over three ticks (semitones or degree steps) |
| 2 | PIT | Add signed cents on ticks 1–5, cumulative limit ±48 semitones |
| 3 | VOL | Add signed volume points on ticks 1–5, clamped to 0–100 |
| 4 | RTR | Restart on multiples of the interval 1–5 within this step |
| 5 | CUT | Silence immediately at tick 0–5 |
| 6 | BPM | Set tempo at tick 0, decimal 40–300 |
| 7 | GAT | Release after 1–255 ticks (up to 65535 in v4–v8), 0 disables the gate |

Except for v4–v8 gates, non-tempo values occupy one byte (0–255). Signed slides use two's complement, so
`FC` on screen is 252 in the file and subtracts four per tick. For simultaneous tempo
commands the highest track number wins.

## Code and credits

The C11 engine in `src/engine/` owns the audio clock and voice state. SDL2 code in
`src/platform/` consumes independent lock-free queues from the editor
in `src/ui/` and the raw MIDI reader. A dedicated writer consumes timestamped
outgoing MIDI from a third queue. Only the audio thread mutates the running engine. Samples are immutable during
playback. The callback performs no file access, heap allocation or locking in application code.

Tumblefly is licensed under GPL-3.0-or-later. See [LICENSE](../LICENSE). The original 5×7 glyphs
in [font.h](../src/ui/font.h) are also dedicated to the public domain under CC0 1.0.
Prism Drift, the mono kick and stereo snare were created for Tumblefly and ship under the
project license. Run `python3 tools/demo.py` from the root to regenerate them using the Python
standard library. The original Sounds showcase is generated by
[`tools/sounds.c`](../tools/sounds.c). [`tools/tools.c`](../tools/tools.c) builds the Tools showcase.
[`tools/motion.c`](../tools/motion.c) builds Motion and [`tools/models.c`](../tools/models.c) builds Models.
[`tools/forces.c`](../tools/forces.c) builds Forces and [`tools/dialogue.c`](../tools/dialogue.c) builds Dialogue.
Run `make metal-test` to compare [the generator](../tools/kitdemo.c)
with KIT DEMO and test playback. `make metal-listen` writes the comparisons
and guide under `build/m52a/`. Use `make rock-listen` for the groove,
stems and dry/amp pairs in `build/m53/`. Run `make metal-budget` for the insert and
fade tests or `make metal-budget-aarch64` to cross-build them.
`make amp-test` writes nine stereo A/B pairs to `build/m55/`. A uses
the scalar insert and B exercises the batch path. `make amp-cross` also
checks AArch64 output with user-mode QEMU (`QEMU=/path/to/qemu-aarch64`).

[`tools/tutorial.c`](../tools/tutorial.c) builds Slip Angle. Run `make tutorial-test`
to compare its output with the shipped song and check the render.
[`tools/tutorial2.c`](../tools/tutorial2.c) builds Low Water. Run
`make tutorial2-test` to check regeneration, the master, stems and live
Fill. It writes `build/tutorial2.wav` and eight 24-bit track files.

[`tools/tutorial4.c`](../tools/tutorial4.c) builds Slip Angle Wide from the Slip Angle
score with a stereo placement. `make tutorial4-test` checks regeneration, runs the Slip
Angle checks on it and requires a wide but mono-safe master.

[`tools/battle.c`](../tools/battle.c) builds Proving Ground without its match,
[`tools/fake_battle.py`](../tools/fake_battle.py) invents the match from a seed and
[`tools/battle2tfly.py`](../tools/battle2tfly.py) puts it in. `make battle-song`
writes the song. `make battle-test` checks regeneration, the converter, timing
from every scene and row, stick, accent and format. To measure any song use
`build/battle-test --measure SONG`.

[`tools/machines.c`](../tools/machines.c) builds Greenhouse Clock. `make machines-song`
writes it. `make machines-test` checks regeneration, the exact ratios of the wheels, a
hundred pinball tables, every plant, the sticks, eleven minutes of each tool at the
limits of its settings, the song format and the loudness of the example.

[`tools/games.c`](../tools/games.c) builds Back Room. `make games-song` writes it.
`make games-test` checks regeneration, the marble run against plain counting, a
hundred billiard tables, the energy of the skin at the corners of its settings, the
sticks, eleven minutes of each tool, the song format and the loudness of the example.

[`tools/nature.c`](../tools/nature.c) builds Storm Tide. `make nature-song` writes it.
`make nature-test` checks regeneration, four thousand bolts, the return stroke on the
beat, the water against the formula of two moons, paths that settle, the sticks, eleven
minutes of each tool, the song format and the loudness of the example.

[`tools/weather.c`](../tools/weather.c) builds Harbour Garden. `make weather-song` writes it.
`make weather-test` checks regeneration, the tubes, waves and thunder against their rules,
the three knocks and thunders, the two switches, stems, the sticks, eleven minutes of each
tool, the song format and the loudness of the example. `make weather-listen` builds
[`tools/weather_listen.c`](../tools/weather_listen.c), which writes every sound and tool to WAV
files with a list, or prints what they cost with `--cost`.

[`tools/dna_song.c`](../tools/dna_song.c) builds the load-only DNA duet with `make dna-song`.
`make dna-test` checks regeneration, the two heads, imports, songs and mutations.
`make dna-listen` writes the examples and measurements in `listen/`. The packed
library ships in the source tree. [`tools/dna.py`](../tools/dna.py) regenerates it
from a local copy of the NCBI downloads listed in [Play a gene](#play-a-gene).

[`tools/gamemusic.c`](../tools/gamemusic.c) builds the four songs of AllegianceCore.
`make gamemusic-songs` writes them and `make gamemusic-test` checks regeneration. With a
sound pack it also renders them, and [`tools/gamemusic_mix.c`](../tools/gamemusic_mix.c)
adds a second instrument and closes the loop.

[`tools/tutorial3.c`](../tools/tutorial3.c) builds Rime Meridian.
`make tutorial3-test` checks regeneration, the grid, caption timing,
stems, master and scoped Vary edits. It writes `build/tutorial3.wav`
and eight 24-bit track files.

[`tools/bach.c`](../tools/bach.c) builds both preludes. Run `make baroque-test`
to check the scores and `make bow-test` for string articulations.
`make baroque-listen` uses the desktop build to export the keyboard examples.
`make bow-listen` writes the bow comparisons and studies to `build/m56a/`.

`make wind-test` checks register sweeps, slurs and the score.
`make wind-listen` writes the listening pack to `build/m56b/`.
`make wind-budget` measures desktop costs.
`make struck-test` checks the struck and plucked models and register sweeps.
`make struck-listen` builds the editable [listening studies](reports/TF-M56c-LISTEN.md).
`make struck-budget` times the presets, rolls, tremolo and both Bright Calls scenes.

The nine pieces after BRIGHT CALLS each have a score test, a listening
target and a device probe. For example, [Rameau Prelude](../tools/rameau.c)
uses separate score and performance tables. Run `make rameau-test` to
compare the song and check every attack. After `./build.sh desktop`,
`make rameau-listen` compares two renders and writes the master and stems
to `build/m61/`. It uses FFmpeg to check loudness and true peak.

| Song | Test | Listening files | Device probe |
| --- | --- | --- | --- |
| WINTER | `make winter-test` | `make winter-listen` | `./winter-budget-aarch64` |
| KELLNER FANTASIA | `make kellner-test` | `make kellner-listen` | `./kellner-budget-aarch64` |
| LE VERTIGO | `make vertige-test` | `make vertige-listen` | `./vertige-budget-aarch64` |
| RAMEAU PRELUDE | `make rameau-test` | `make rameau-listen` | `./rameau-budget-aarch64` |
| BACH FUGUE | `make fugue-test` | `make fugue-listen` | `./fugue-budget-aarch64` |
| HORN RONDO | `make horn-rondo-test` | `make horn-rondo-listen` | `./horn-rondo-budget-aarch64` |
| GOLDBERG VAR. 1 | `make goldberg-test` | `make goldberg-listen` | `./goldberg-budget-aarch64` |
| COURANTE | `make courante-test` | `make courante-listen` | `./courante-budget-aarch64` |
| ZUMBA QUE ZUMBA | `make zumba-test` | `make zumba-listen` | `./zumba-budget-aarch64` |

After `./build.sh`, run `make brick-bench-pack`. Extract
`build/brick-bench.tar.gz` in a writable location. From the extracted
`brick-bench/` directory run `./budget-aarch64`,
`./metal-budget-aarch64`, `./bow-budget-aarch64`, `./wind-budget-aarch64`,
`./struck-budget-aarch64` and `./capacity-aarch64`. The third probe measures
bowed strings. The fourth measures winds, brass and the opening tutti.
The fifth checks plucked strings, keys, percussion and both scenes.
The last checks the larger song capacity. The archive includes the songs, samples,
fixtures and recording directory. The second probe sweeps zero through
eight amps on centred and stereo chords, counts late blocks per scene
and compares scalar and batched cost at eight tracks. Allow 5.33 ms
per block. The chord targets are 1.76 ms mean and 2.55 ms p95.
Run the eight song probes above from the same directory for voice counts
and callback times by scene.

The “owner 4 tools” measurement
uses every enabled track in the saved song. The stopped measurement
times silent engine blocks after Stop. The instrument tests measure each
engine, compare filters against the same Saw patch and run the most
expensive new engine with Ladder, full effects and recording. The FX tests compare the heaviest
32-voice mix with effects off and on, then time the owner song through
Cut and Fade with tempo ramps and active sends. The FX measurements include
nanoseconds per stereo frame above a dry eight-track mixer.

Run `make levels` then `build/levels --check` from the repository root
to measure fresh presets. The table gives stereo sample peak in dBFS and
maximum 400 ms K-weighted loudness in LUFS at 50 ms intervals. HP150
repeats the measurement after a first-order 150 Hz high-pass to estimate
small-speaker audibility. It does not model a specific speaker response.
The test uses level 100, track volume 80, no sends, C2 for bass and C4
for other sounds including kits. Pads use the last 1.5 seconds of a
three-second hold. The two weather recordings play for seven seconds.
Other notes last 0.8 seconds with tails included. Cello and Violone also get a C2 check. Each preset must be
within 1.5 LU of its target. Bass and kicks must also reach −24 LUFS
on HP150. See the [level report](reports/TF-M48a-REPORT.md) for
targets and measurements.

The check runs offline in `make test` and includes the 24 pack presets
when `build/soundpack/` is present. Run `make soundpack` to build and
check the full bank, or use `build/levels --check --require-pack` to
require it locally. Add `--kits` to write the Sounds drum pattern with
each kit to `build/kit-*.wav`.

Running `make test` also writes
a four-second audition of every built-in preset to `build/presets/`.
When `build/soundpack/` is present, tests also render pack previews and
run the eight-track pack benchmark with full effects, recording and monitoring.
SDL2 is dynamically linked. No external fonts are needed.
