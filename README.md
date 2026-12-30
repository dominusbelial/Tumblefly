# Tumblefly

![Two Butterfly tracks and a Swarm playing live](docs/tumblefly-live.gif)

**[Download Tumblefly](https://github.com/dominusbelial/Tumblefly/releases/latest)** · [Install on a handheld](#install) · [Player manual](docs/MANUAL.md)

Tumblefly is an eight-track synthesizer and tracker for Linux handhelds and desktop Linux. Write a pattern, let a simulation play an instrument, or record a live part over both.

## Features

- [Sequencer and arrangement](#sequencer-and-arrangement) · Six lanes per track, shared phrases, conditional hits, scene cues and tempo ramps.
- [Generative tools](#generative-tools) · Steer 32 note generators, record their output or vary a part by seed.
- [Instruments and kits](#instruments) · Play 20 engines, edit factory sounds, slice recordings and save your own patches.
- [Amp and effects](#amp-and-effects) · Shape each track with a stereo amp and mix with delay, reverb, ducking, EQ and compression.
- [Tunings and scales](#tunings-and-scales) · Combine 22 scales with chords, arpeggios, historical tunings and imported Scala tables.
- [Songs and tutorials](#songs) · Explore 37 built-in songs, including three full productions with timed playing tips.
- [Performance and recording](#performance-and-recording) · Play pads or MIDI, loop audio, watch the mix and export WAVs and stems.
- [Transfer and platforms](#wi-fi-file-transfer) · Exchange files over Wi-Fi and use the same song files on handheld and desktop.

## What's new

New in **[v0.12.0](https://github.com/dominusbelial/Tumblefly/releases/tag/v0.12.0)**:

- [Play the music of AllegianceCore](#songs-from-a-game), a [space game](https://github.com/dominusbelial/AllegianceCore-public) with songs made in Tumblefly: **ALDERAN MENU**, **READY ROOM**, **LONG WATCH** and **CONTACT**. The first three need the [sound pack](#instruments).
- [Play a gene](#play-a-gene) with **DNA**. Nine strands are built in, from a virus, spider silk and jellyfish glow to haemoglobin and insulin. Load **DNA** to watch two readings of the same letters, or bring a single gene of your own.
- [Fill a tube, watch the sea, wait for thunder](#fill-a-tube-watch-the-sea-wait-for-thunder) with three new tools, the first with **sounds of their own**. **Bamboo Tube** fills with water, tips over and knocks, **Seashore** plays every wave as a phrase and **Thunderstorm** comes closer with rain, a flash and thunder. Notes and sounds have separate switches. Load **WEATHER** to hear all three.
- [Call a bolt, move a moon, feed the paths](#call-a-bolt-move-a-moon-feed-the-paths) with three new tools. **Lightning** runs down into the bar as one fast figure, **Tides** plays the marks that two moons let the water reach and **Slime Paths** finds a melody that settles until its food moves. Load **NATURE** to hear all three.
- [Drop marbles, break a rack, strike a skin](#drop-marbles-break-a-rack-strike-a-skin) with three new tools. **Marble Run** plays a strict pattern that comes back, **Billiards** turns one break into notes until the balls rest and **Drum Skin** lets a beat send waves across markers. Load **GAMES** to hear all three.
- [Build a clock, a table or a plant](#build-a-clock-a-table-or-a-plant) with three new tools. **Gears** plays exact polyrhythms with meshing wheels, **Pinball** turns bumpers into notes and **Growing Plant** branches a small phrase into a long one. Load **MACHINES** to hear all three.
- [Let a battle play the music](#let-a-battle-play) with the new tool **Battle**. Every shot, missile and blast of a recorded space match becomes a note in your key, in time with your beat. Load **BATTLE** to hear it.
- [Play Slip Angle Wide](#tutorial-song) as TUTORIAL 4: the same song as TUTORIAL with hats, keys, lead and bow spread across the stereo field. Kick and bass stay centred, so it still sounds full on the Brick's speaker.
- On the Brick Pro, switch [HW Compressor](docs/MANUAL.md#hardware-compressor) to **OFF** to hear the dynamics of your WAV export during playback. The default, **DEVICE**, keeps the firmware's punchier sound.
- [Play Zumba que zumba](#zumba-que-zumba) and write a harp line over three joropo starters.

Earlier, in **[v0.11.0](https://github.com/dominusbelial/Tumblefly/releases/tag/v0.11.0)**:

- [Load eight more pieces](#winter) from Vivaldi, Kellner, Royer, [Rameau](#rameau-prelude), Bach and Mozart. Follow the captions in VIEW for [Goldberg Var. 1](#goldberg-var-1) and [Courante](#courante).
- [Play 17 plucked, keyboard and percussion sounds](#plucked-strings-keys-and-percussion). Compare 8′ harpsichord and theorbo in [BRIGHT CALLS](#bright-calls).
- [Play 14 winds and brass sounds](#winds-and-brass) with linked slurs, pressure control and a trombone slide.
- [Bigger songs](#write-a-pattern): 2,048 phrases and 256 chains, up from 128 each. Existing songs load, play and save exactly as before.

And in **[v0.10.0](https://github.com/dominusbelial/Tumblefly/releases/tag/v0.10.0)**:

- [Vary one part](#vary-one-part) with **Select + Y**. Audition a track, sound, phrase, chain, scene or tool and keep the result as one edit.
- [Build a metal kit](#kit-demo) with triggered kicks, snares, toms, cymbals and choke groups. Try Palm Mute and four guitar presets with the new per-track [AMP](#amp-and-effects).
- [Play Rime Meridian](#tutorial-song) in TUTORIAL 3. Follow two guitar parts through four meters to a 228 BPM climax.
- [Try Kit Rock](#kits) and five new guitar and bass pairs in KIT DEMO scenes M and N. Browse all nine AMP presets on FX.
- [Play eight Baroque keyboards](#baroque-keyboards) with four well temperaments and a 415 Hz shortcut. Hear two preludes in BACH and BACH WTC.
- [Run more efficient amps](#amp-and-effects) with a 12 ms handoff on Fade and a CPU warning above four active inserts.
- [Bow ten new string sounds](#bowed-strings) with stroke and pressure control. [Undo history](#undo-and-redo) now has a 64 MiB budget for up to 100 edits.

## Contents

Reading a copy from a ZIP? [Open this guide online](https://github.com/dominusbelial/Tumblefly#readme) to follow links to files in the repository.

[Install](#install) · [First play](#tabs-and-controls) · [Songs](#songs) · [Instruments](#instruments) · [Sequencer](#sequencer-and-arrangement) · [Tools](#generative-tools) · [Tuning](#tunings-and-scales) · [FX](#amp-and-effects) · [Recording](#performance-and-recording) · [Transfer](#wi-fi-file-transfer) · [Build](#build-and-play) · [Formats](#file-formats) · [Credits](#code-and-credits)

## Install

Back up your data folder before upgrading. All three handheld packages use the same 64-bit ARM executable and require Linux, glibc and SDL2. Support outside the stock firmware is experimental.

<a id="stock-trimui"></a>

### Stock firmware

Extract **Tumblefly-TrimUI.zip** at the card root. Check for
`Apps/Tumblefly/launch.sh`, then open **Apps → Tumblefly**. Keep your
`buttons.cfg` when merging updates. The app folder holds your data.

### PortMaster

Install or update the port manager on a 64-bit system. Extract **tumblefly.zip** into the firmware's ports folder. Keep `Tumblefly.sh` alongside `tumblefly/`. Refresh the ports list and launch **Tumblefly**. Data lives in `tumblefly/data/`.

### NextUI

Extract **Tumblefly-NextUI.zip** at the card root. Merge the Tools directory and check for `Tools/tg5040/Tumblefly.pak/`. Open **Tools → Tumblefly**. Data lives in `$USERDATA_PATH/Tumblefly/` or, if unset, `data/` inside the pak.

Both alternative launchers copy missing factory songs and samples on startup. See the [installation and display guide](docs/MANUAL.md#install) and [porting notes](docs/PORTING.md).

### Sound pack

For the optional [PACK presets](#instruments), quit and extract **Tumblefly-SoundPack-CC0.zip** beside the executable. Restart with `soundpack/00.wav` through `4A.wav` in place. See [paths, memory and missing samples](docs/MANUAL.md#sound-pack) and [recording credits](CREDITS-SOUNDPACK.md).

## Tabs and controls

### First launch and display

1. Press **Start** to hear DEMO. Move with the **D-pad** and tap **A** to mute a track. Tap **X** to try a different tool. Press **A** to keep it or **B** to cancel.
2. Tap **R** from PLAY for SOUND. Choose **Preset**, press **A**, change category with **Left/Right** and sound with **Up/Down**, then press **A**.
3. Tap **L/R** for adjacent tabs or **Menu** to jump. **Y** opens help. **B** takes you back. [All tabs and shortcuts](docs/MANUAL.md#tabs-and-controls)
4. Choose **Menu → Save Song**, pick a slot from **01–16** and press **A** twice. Saving replaces that slot. Hold **Menu** for one second and press **A** to quit. The next launch restores the exit autosave.

Use **Menu → Display Size** for AUTO, NORMAL or SMALL. [Display and paging](docs/MANUAL.md#first-launch-and-display)

![Eight tracks recording a jam to WAV](docs/play-brick-pro-8tools.png)

*An earlier PLAY layout during an eight-track recording. In the current version **Y** opens help and **R** opens SOUND from PLAY.*

### Remap input

Choose **Menu → Button Setup** for Buttons or Sticks. [Setup and recovery](docs/MANUAL.md#remap-input)

### Undo and redo

Hold **Menu** and tap **Left** to undo or **Right** to redo. The editor keeps up to **100 edits** within **64 MiB plus one current song image**. Large changes can evict the oldest edits sooner. Saving keeps history in memory. Loading, creating a song or quitting clears it. [What undo covers](docs/MANUAL.md#undo-and-redo)

## Songs

[Song file format and IDs](docs/MANUAL.md#songs) · [Scene and caption records](docs/MANUAL.md#scenes-and-captions)

Save your edits first. Open **Menu → Load Song** and find **DEMO**. The table follows **Right** from DEMO through slots 1–16 and then the built-in songs. The last two columns count presses from slot 16 or from DEMO. Press **A** twice to load, then **Start**. Factory songs are read-only. Save a numbered copy to keep changes.

For captioned songs, switch on **Menu → System → Captions** and tap **L** from PLAY to see both lines in VIEW.

| Load Song | File | Style | What to listen for | Length | Pack needed | Right from 16 | Left from DEMO |
| --- | --- | --- | --- | ---: | --- | ---: | ---: |
| DEMO | [demo.tfly](app/songs/demo.tfly) | Generative loop | Two Butterfly tracks over Tumbler on first launch | 0:02.143 | No | 37 | 0 |
| [TUTORIAL](#tutorial-song) | [tutorial.tfly](app/songs/tutorial.tfly) | Techno | Slip Angle builds an eight-track arrangement over 92 bars | 2:56.182 | No | 1 | 36 |
| [TUTORIAL 2](#tutorial-song) | [tutorial2.tfly](app/songs/tutorial2.tfly) | Dub techno | Low Water teaches space, dynamics and a live Fill | 3:15.770 | No | 2 | 35 |
| [TUTORIAL 3](#tutorial-song) | [tutorial3.tfly](app/songs/tutorial3.tfly) | Melodic black metal | Rime Meridian builds from clean guitar in 7/8 to a blast beat | 3:25.576 | No | 3 | 34 |
| [TUTORIAL 4](#tutorial-song) | [tutorial4.tfly](app/songs/tutorial4.tfly) | Techno, stereo mix | Slip Angle Wide places hats, keys, lead and bow across the stereo field around a centred kick and bass | 2:56.182 | No | 4 | 33 |
| [BATTLE](#let-a-battle-play) | [battle.tfly](app/songs/battle.tfly) | Cinematic electronica | Proving Ground lets one invented space battle play four tracks over a pad, bass and kit | 1:04.000 | No | 5 | 32 |
| [MACHINES](#build-a-clock-a-table-or-a-plant) | [machines.tfly](app/songs/machines.tfly) | Clockwork miniature | Greenhouse Clock plays a train of wheels, a kit of gears, a pinball table and a growing fern over a pad and bass | 1:32.889 | No | 6 | 31 |
| [GAMES](#drop-marbles-break-a-rack-strike-a-skin) | [games.tfly](app/songs/games.tfly) | Late-night groove | Back Room plays a marble run, breaks on a billiard table and a skin struck by the drums over a pad and bass | 1:40.000 | No | 7 | 30 |
| [NATURE](#call-a-bolt-move-a-moon-feed-the-paths) | [nature.tfly](app/songs/nature.tfly) | Slow weather | Storm Tide lets two moons play a harp and a bass, foragers find a melody on marimba and a bolt run into the bar | 1:48.348 | No | 8 | 29 |
| [ALDERAN MENU](#songs-from-a-game) | [game-menu.tfly](app/songs/game-menu.tfly) | Slow orchestral theme | Horn and strings state the tune that all four songs share | 2:02.154 | Yes | 9 | 28 |
| [READY ROOM](#songs-from-a-game) | [game-hangar.tfly](app/songs/game-hangar.tfly) | Workshop groove | Keys and marimba work over a light kit, with the tune on top | 1:41.959 | Yes | 10 | 27 |
| [LONG WATCH](#songs-from-a-game) | [game-patrol.tfly](app/songs/game-patrol.tfly) | Quiet space | The tune far away over a deep bass, a drum skin, a tide and billiard bells | 2:02.154 | Yes | 11 | 26 |
| [CONTACT](#songs-from-a-game) | [game-battle.tfly](app/songs/game-battle.tfly) | Cinematic techno | Long Watch at double tempo: the same chords and tune over a full kit | 2:02.154 | No | 12 | 25 |
| [WEATHER](#fill-a-tube-watch-the-sea-wait-for-thunder) | [weather.tfly](app/songs/weather.tfly) | Quiet garden | Harbour Garden lets waves play a harp and bamboo tubes a marimba while a thunderstorm comes in from the sea | 2:09.714 | No | 13 | 24 |
| [DNA](#play-a-gene) | [dna.tfly](app/songs/dna.tfly) | Two reading frames | Gene E joins gene D above a slower collagen marimba | 0:40.000 | No | 14 | 23 |
| [KIT DEMO](#kit-demo) | [kit-demo.tfly](app/songs/kit-demo.tfly) | Metal and rock | Drum articulations, isolated amp pairs and full band | 1:36.873 | No | 15 | 22 |
| [BACH](#bach-on-the-baroque-keyboards) | [bach.tfly](app/songs/bach.tfly) | Baroque suite prelude | Harpsichord registers and a clavichord comparison in A minor | 3:54.004 | No | 16 | 21 |
| [BACH WTC](#bach-on-the-baroque-keyboards) | [bach-wtc.tfly](app/songs/bach-wtc.tfly) | Baroque prelude | Two independent lines and held notes in D minor | 1:42.473 | No | 17 | 20 |
| [BRIGHT CALLS](#bright-calls) | [bright-calls.tfly](app/songs/bright-calls.tfly) | Baroque concerto | Opening tutti with harpsichord, then theorbo | 0:45.538 | No | 18 | 19 |
| [WINTER](#winter) | [winter.tfly](app/songs/winter.tfly) | Baroque concerto | Vivaldi’s three movements, from shivering strings to the storm | 8:22.737 | No | 19 | 18 |
| [KELLNER FANTASIA](#kellner-fantasia) | [kellner.tfly](app/songs/kellner.tfly) | Solo Baroque lute | A rising D chord, repeated chords and a bell-like Vivace | 2:42.619 | No | 20 | 17 |
| [LE VERTIGO](#le-vertigo) | [le-vertigo.tfly](app/songs/le-vertigo.tfly) | Baroque rondeau | Royer’s climbing scales and hammered harpsichord chords | 4:32.402 | No | 21 | 16 |
| [RAMEAU PRELUDE](#rameau-prelude) | [rameau.tfly](app/songs/rameau.tfly) | French Baroque prelude | Free chord spreads give way to four steady groups of three | 1:45.200 | No | 22 | 15 |
| [BACH FUGUE](#bach-fugue) | [bach-fugue.tfly](app/songs/bach-fugue.tfly) | Three-voice fugue | Follow one subject from the middle to the top and down to the bass | 2:28.000 | No | 23 | 14 |
| [HORN RONDO](#horn-rondo) | [horn-rondo.tfly](app/songs/horn-rondo.tfly) | Classical concerto | Mozart’s hunting call and the oboes’ reply | 3:44.714 | No | 24 | 13 |
| [GOLDBERG VAR. 1](#goldberg-var-1) | [goldberg-1.tfly](app/songs/goldberg-1.tfly) | Baroque variation | Two hands trade running sixteenths on one harpsichord | 1:40.000 | No | 25 | 12 |
| [COURANTE](#courante) | [courante.tfly](app/songs/courante.tfly) | Baroque dance | Bach’s cello line on 11-string guitar with open basses | 1:50.667 | No | 26 | 11 |
| [ZUMBA QUE ZUMBA](#zumba-que-zumba) | [zumba.tfly](app/songs/zumba.tfly) | Joropo llanero | Harp runs, low snapped strings and a bandola reply | 2:07.429 | No | 27 | 10 |
| SEIS DERECHO | [seis-derecho.tfly](app/songs/seis-derecho.tfly) | Joropo starter | D major, stops on 1 and 4 | 0:04.000 | No | 28 | 9 |
| GABAN | [gaban.tfly](app/songs/gaban.tfly) | Joropo starter | D minor, stops on 3 and 6 | 0:04.615 | No | 29 | 8 |
| ZUMBA START | [zumba-start.tfly](app/songs/zumba-start.tfly) | Joropo starter | The full 16-bar cycle with room for your tune | 0:13.714 | No | 30 | 7 |
| DIALOGUE | [dialogue.tfly](app/songs/dialogue.tfly) | Call and response | Predator-Prey and Markov Learner with a 32-note example | 0:25.714 | No | 31 | 6 |
| FORCES | [forces.tfly](app/songs/forces.tfly) | Physics improvisation | Spring Chain plucks, Magnet Pendulum bells and Sandpile bursts | 0:27.692 | No | 32 | 5 |
| MODELS | [models.tfly](app/songs/models.tfly) | Pentatonic miniature | Bouncing Ball on marimba, Logistic Map on keys and 1D Automaton on pluck | 0:25.714 | No | 33 | 4 |
| MOTION | [motion.tfly](app/songs/motion.tfly) | Polyrhythm | Pendulums and Double Pendulum against Rain, Swarm and Rings | 0:30.000 | No | 34 | 3 |
| TOOLS | [tools.tfly](app/songs/tools.tfly) | Generative counterpoint | Orrery, Fireflies and Life over Butterfly bass | 0:30.000 | No | 35 | 2 |
| SOUNDS | [sounds.tfly](app/songs/sounds.tfly) | Downtempo tracker | Koto and Hill bell trade phrases over a layered drum part | 0:18.113 | No | 36 | 1 |
| Test only | [owner-4tools.tfly](tests/fixtures/owner-4tools.tfly) | Generative stress test | Eight enabled tracks despite the filename | 0:02.143 | No | — | — |
| Test only | [prism-drift.tfly](tests/fixtures/prism-drift.tfly) | Original demo | Butterfly and Tumbler with two Tracker parts | 0:17.143 | No | — | — |

**Length** is the [desktop whole-song export](#playback-and-offline-export) in minutes and seconds, measured as WAV frames divided by 48,000. Arrangements include a four-second release. Loops show one order cycle. DEMO keeps playing and the generators keep moving across that short cycle. The two test songs are outside the load list.

### Songs from a game

From 16 go **Right** nine to twelve times for the music of the space game AllegianceCore: **ALDERAN MENU**, **READY ROOM**, **LONG WATCH** and **CONTACT**. One melody runs through all four, and each of the nine newest note tools plays in one of them. LONG WATCH and CONTACT have the same length, chords and tune at 65 and 130 BPM, so the game can fade from one to the other on the beat. The first three need the [sound pack](#instruments). In the game a second instrument plays along; these are the Tumblefly parts alone. [What plays where](docs/MANUAL.md#songs)

### Tutorial song

From 16 go **Right** one to three times for the lessons in order. Follow the scene tips while playing or use ARRANGE to inspect a block. TUTORIAL 4, four steps right, is Slip Angle Wide: the first lesson with a stereo mix. Compare the two on headphones. [Slip Angle](docs/TUTORIAL.md) · [Low Water](docs/TUTORIAL.md#tutorial-20) · [Rime Meridian](docs/TUTORIAL.md#tutorial-3) · [Editing captions](docs/MANUAL.md#tutorial-song)

### KIT DEMO

From 16 go **Right** fifteen times. Scenes A–G isolate the kit, H–K pair guitars and amps, L plays the metal band, M switches to rock and N solos five sounds. [Scene and pad map](docs/MANUAL.md#kit-demo)

<a id="bach-on-the-baroque-keyboards"></a>

### Baroque preludes

From slot 16 go **Right** sixteen times for BACH or seventeen for BACH WTC. Compare the octave register in scene H of the suite prelude with the four-bar clavichord ending in L. Both songs use Werckmeister III at 415 Hz. [Listening guide](docs/MANUAL.md#bach-on-the-baroque-keyboards) · [Score credits](CREDITS)

### Bright Calls

From slot 16 press **Right** eighteen times. Listen for the trumpet over recorder and oboe. In scene B the same eight chains repeat with Theorbo on T8, an editorial substitute for the keyboard. Both scenes use Vallotti at 415 Hz. [Score credits](CREDITS)

### Winter

From slot 16 press **Right** nineteen times, once past BRIGHT CALLS. Vivaldi’s complete F minor concerto RV 297 plays through scenes A–O in Vallotti at 415 Hz. Jump to E for the Largo’s pizzicato rain or G for the first steps on ice. [Scene and track guide](docs/MANUAL.md#winter) · [Score credits](CREDITS)

WINTER, LE VERTIGO, BACH FUGUE and HORN RONDO need the expanded song capacity. Version 0.10.0 rejects phrase or chain IDs of 128 and above.

### Kellner Fantasia

From slot 16 press **Right** twenty times, once past WINTER. David Kellner’s D major Fantasia opens with a single chord spread over six courses. Follow the melody on T1 and mute T2 to hear where the deep bass strings drop out. Cue C for the Adagio or E for the Vivace. [Tablature and track guide](docs/MANUAL.md#kellner-fantasia) · [Score credits](CREDITS)

### Le Vertigo

From 16 go **Right** twenty-one times. Follow Royer’s G minor rondeau on two harpsichord tracks in Vallotti at 415 Hz. Compare the hammered chords in D with the muted answer in G and the octave-bright finish in P. The 1746 print calls it *Le Vertigo*. [Playing guide](docs/MANUAL.md#le-vertigo) · [Score credits](CREDITS)

### Rameau Prelude

From 16 go **Right** twenty-two times. In Rameau’s 1706 A minor Prélude, listen for two 8′ choirs ringing under the opening runs. In scene B a single 8′ takes up the steady 12/8 pulse. [Playing and timing notes](docs/MANUAL.md#rameau-prelude) · [Score credits](CREDITS)

### Bach Fugue

From 16 go **Right** twenty-three times. The last movement of Bach’s E minor Toccata, BWV 914, opens with T2 alone. Listen for T1 answering higher, then T3 below. On PLAY select a track and press **A** to mute it. Mute the other two to follow one voice. The last entries add a bright 4′ choir. [Track guide](docs/MANUAL.md#bach-fugue) · [Entry times](docs/reports/TF-M62-LISTEN.md) · [Score credits](CREDITS)

### Horn Rondo

From 16 go **Right** twenty-four times. Mozart’s Horn Concerto No. 4, K. 495, ends with this 6/8 Rondo. Listen for the change from open to covered horn notes on T1. Cue I for the minor episode or L for the last return. Like WINTER, this song needs expanded song capacity. [Track guide](docs/MANUAL.md#horn-rondo) · [Listening times](docs/reports/TF-M63-LISTEN.md)

### Goldberg Var. 1

From 16 go **Right** twenty-five times for Bach’s first variation from BWV 988. Follow T1 and T2 through the crossings on a single 8′ stop, with Werckmeister III at 415 Hz. Both halves repeat. Compare the long B in scene C with the short shake in D. [Scene guide](docs/MANUAL.md#goldberg-var-1) · [Listening times](docs/reports/TF-M65-LISTEN.md) · [Score credits](CREDITS)

### Courante

From slot 16 press **Right** twenty-six times. Bach’s Courante from Cello Suite No. 2 in D minor, BWV 1008, runs an octave higher on 11-String Guitar. Both halves repeat. Mute T2 to remove the added bass notes. Try both new guitars under **SOUND → Pluck**. [Playing guide](docs/MANUAL.md#courante) · [Listening times](docs/reports/TF-M66-LISTEN.md) · [Sources](CREDITS)

### Zumba que zumba

Press **Right** once from COURANTE. Count six as the cuatro and maracas come in. Their two dry accents land on **3 and 6**. When the harp enters, tap along with the bass on **1 and 5**. Our original tune follows the traditional golpe in D minor through nine turns at a steady 210 BPM. In D, solo T5 to hear how Snap changes the low harp. In E, listen for the bandola.

The next three choices leave T1 empty for your own tune. [Start a joropo](docs/TUTORIAL.md#start-a-joropo) · [Cycle and controls](docs/MANUAL.md#zumba-que-zumba) · [Listening times](docs/reports/TF-M67b-LISTEN.md) · [Sources](CREDITS)

## Instruments

Select a track on PLAY and use **SOUND → Preset**. The catalogue follows picker order. PACK entries appear only with the [sound pack](#sound-pack). LOOP has its own sample picker.

<!-- BEGIN generated presets -->
**231 built-in presets** in 19 categories. The [optional sound pack](#sound-pack) adds 24 presets.

| SOUND category | Built-in | Presets |
| --- | ---: | --- |
| Bass | 15 | Reed bass, Deep bass, Rubber bass, Palm bass, Tide bass, Wire bass, 808 bloom, Port bass, Dub step, Hot wire, Byte bass, Coin slot, Reef, Bass Grit, Bajo Llanero<br>**PACK (1)** Lately bass |
| Lead | 16 | Arc lead, Air lead, Ember, Brass wing, Sea reed, Sunbeam, Jet flute, Bamboo, Piccolo, Clay pipe, Gliss, Orbit lead, Star jump, Bit sprint, Save point, Chip arpeg<br>**PACK (3)** Air flute, Clarinet, Oboe |
| Pad | 6 | Dusk pad, Haze pad, Rain silk, Warm mist, Slow air, North star |
| Keys | 11 | Soft keys, Porch keys, Chapel, Tin pipes, Rose keys, Fortepiano, Grand, Gedackt 8', Principal 4', Fifteenth 2', Chamber Plenum<br>**PACK (1)** KW upright |
| Pluck | 26 | Oak pluck, Fir guitar, Moon harp, Koto, Mute wire, Pluck cascade, Cold Tremolo, Tight Rhythm, Low A Chug, Glass Clean, Crunch, Classic Lead, Clean Chime, Power Chord, Mandolin, Theorbo, Archlute, Harp, 11-String Guitar, Classical Guitar, Arpa Llanera, Cuatro, Tiple, Bandola Llanera, Requinto, Bandola Andina<br>**PACK (2)** Concert harp, Clean guitar |
| Mallet | 18 | Sun bell, Ice bell, Marimba, Wood rain, Still pool, Glass drop, Hill bell, Warm bars, Palm drum, Tabla, Frame drum, Log tap, Arpeg bells, Timpani, Timpani Soft, Timpani Hard, Celesta, Glockenspiel<br>**PACK (3)** Wood marimba, Xylophone, Tubular bells |
| Drums | 41 | Kick, Snare, Hat, Clay kick, Ash snare, Shut hat, Open hat, Ember tom, Hand clap, Stick rim, Yard bell, Twin kick, Alloy 14, Dry 13, Octoban, Rack 8, Rack 10, Rack 12, Rack 14, Floor 16, Floor 18, X-hat, Ice crash, Thin crash, Mist crash, Rain crash, Dusk crash, Deep crash, Dark bow, Dark bell, Ping bow, Ping bell, Dark china, Pin splash, Rain splash, Low splash, Short stack, Maracas, Furruco, Carraca, Tambora |
| FX | 5 | Bent tine, Beacon, Jet stream, Frost dust, Undertow |
| Strings | 17 | Violas, Cello dark, High silk, Rosin, Wide swell, Pizzicato, String box, Solo Violin, Violin Spiccato, Violin Sautille, Violin Legato, Violin Bridge, Violin Section, Viola, Cello, Violone 16', Viola d'amore<br>**PACK (3)** Orch strings, Solo violin, Solo cello |
| Choir | 7 | Open ah, Evening, Silver ee, Round oh, Low oo, Whisper, Vespers |
| Brass | 11 | Fanfare, Velvet horn, Short stab, Cup mute, Tuba, Parade, Natural Trumpet, Natural Horn, Trumpet, Horn, Trombone<br>**PACK (4)** French horn, Trumpet, Trombone, Brass section |
| Texture | 8 | Cloud bank, Steam, Ice shelf, Dark stars, Old radio, Tin ocean, Dust halo, Soft prism<br>**PACK (2)** Rainfall, Strong wind |
| Baroque | 8 | Harpsichord 8', Harpsichord 8'+8', Harpsichord 8'+4', Harpsichord Lute, Clavichord, Clavichord Bebung, Spinet, Virginal |
| Winds | 9 | Sopranino Recorder, Alto Recorder, Traverso, Flute, Concert Piccolo, Oboe, Bassoon, Clarinet, Contrabassoon |
| Kit 808 | 5 | 808 kick, 808 snare, 808 hat, 808 tom, 808 clap |
| Kit Room | 5 | Room kick, Room snare, Room hat, Room tom, Room rim |
| Kit Lo-fi | 5 | Dust kick, Dust snare, Dust hat, Dust tom, Dust bell |
| Kit Glitch | 5 | Zap kick, Zap snare, Zap hat, Zap tom, Zap rim |
| Kit Rock | 13 | Natural Kick, Rock Snare, Rock Pedal, Rock 12, Bright Crash 1, Rock Open, Rock 8, Rock 10, Rock 14, Rock 16, Rock 18, Bright Crash 2, Bright Ride |
| Kit Live | 0 | **PACK (5)** Live kick, Live snare, Live hat, Live tom, Live crash |

**FX → AMP (9 presets)** Cold Tremolo, Tight Rhythm, Low A Chug, Glass Clean, Crunch, Classic Lead, Clean Chime, Power Chord, Bass Grit.
<!-- END generated presets -->

### Kits

Kit 808, Room, Lo-fi, Glitch, Rock and the optional Live kit start with kick, snare, hat, tom and accent. Switch between kits to compare the same part. Load one hit per instrument and select it on each PHRASE step. The metal pieces live under **Drums**. [Drum and choke controls](docs/MANUAL.md#edit-an-instrument)

### Edit an instrument

Scroll past **All Settings** on SOUND to edit the engine, envelope, filter and Trim (−12 to +24 dB). **Select + X** on a Tracker step opens its instrument. [Engine controls](docs/MANUAL.md#edit-an-instrument)

### Bowed strings

Load **Strings → Solo Violin**. Try Violin Section for two players or Violin Legato for linked notes. In Keys, hold a pad and raise the left stick for vibrato. [Strokes, pressure and legato timing](docs/MANUAL.md#bowed-strings)

### Llanos instruments

In **SOUND → Pluck**, try Arpa Llanera for the lead. Give a second low copy Trim +4 dB and raise **Snap** for a harder pull. Try a short, loud Bandola Llanera answer against **Bass → Bajo Llanero**. **Drums → Maracas** puts both hands on [eight Keys pads](docs/MANUAL.md#maracas-map).

Choose **Requinto** for the small melodic tiple also called bandolín, or **Bandola Andina** for six courses. Try **Classical Guitar** for guitarra and **Tiple** for guitarro accompaniment. In **Drums**, hold **Furruco** for a bass stroke. Alternate **Up/Down** for **Carraca** strike/scrape or **Tambora** head/aro. [Pad map](docs/MANUAL.md#llanos-percussion) · [Second study](docs/reports/TF-M67c-LISTEN.md)

On Cuatro, Tiple, Requinto, Bandola Andina or guitar, open Advanced **PHRASE → Select + A → Strum**. Press **A** to choose a shape, **X** to hear it and **A** to write one stroke. For live chords set **SOUND → All Settings → Track Keys** to **Strum** and open **Menu → Keys**. [Tunings, Snap and controls](docs/MANUAL.md#llanos-instruments) · [Listening exercises](docs/reports/TF-M67a-LISTEN.md)

### Plucked strings, keys and percussion

In **SOUND**, select **Mallet → Timpani**. Put F2 on alternating lanes with **X2** or **X3** and ramp Level for a roll. In **Pluck**, try Mandolin with the same repeats, or let Theorbo, Archlute and Harp ring on separate lanes. In **Keys**, compare Fortepiano and Grand at three levels or play the four chamber organ stops. Celesta and Glockenspiel are in Mallet. [All Settings and playing tips](docs/MANUAL.md#plucked-strings-keys-and-percussion)

### Winds and brass

On **SOUND → Preset**, choose **Winds** for recorders, flutes and reeds or **Brass** for trumpets, horns and trombone. In Keys, raise the left stick to add pressure. For a slur, set the first note to **GAT 7** and use a second instrument slot with **Attack Type → Slurred** on the next sixteenth. [Controls and examples](docs/MANUAL.md#winds-and-brass)

### Baroque keyboards

Pick **Baroque** on SOUND. Compare a single harpsichord choir with the doubled and octave stops, then try left-stick pressure on Clavichord Bebung. [Registers and touch](docs/MANUAL.md#baroque-keyboards)

### My Sounds

Use **SOUND → Save As My Sound** to keep a patch across songs. Copy any referenced samples separately. [Library and file dependencies](docs/MANUAL.md#my-sounds)

## Sequencer and arrangement

Each of eight tracks has six note lanes. The sequencer shares 32 sounding voices, releasing harmony parts first. Keys and MIDI share six additional live voices. Each LOOP track has an independent player.

### Grid controls

Hold **A** with **Left/Right** for small changes or **Up/Down** for larger ones. **A + B** or **Select + B** clears or resets a field. [Grid shortcuts](docs/MANUAL.md#grid-controls)

### Write a pattern

On SEQUENCE, link a chain with **A + Right**. Press **Select + Right** to enter CHAIN, link a phrase the same way and open PHRASE. Enter notes with **A + D-pad**. **Select + Up/Down** changes lane. [First pattern](docs/MANUAL.md#write-a-pattern)

The 256 sequence rows (00–FF) share 256 chains (00–FF) and 2,048 phrases (000–7FF). A chain has 16 positions, a phrase has 16 steps and a song has 64 instrument slots (00–3F). Editing a shared phrase changes every occurrence.

### Enable or disable a track

Press **A** on ADD TRACK to restore the lowest disabled track. Choose **Menu → Remove Track** to disable one while keeping its notes and settings. [Track controls](docs/MANUAL.md#enable-or-disable-a-track)

### Set the rhythm

**SONG → Rhythm** offers 4/4, 3/4, 6/8, 5/4, 7/8 and 12/8. Set swing, accents and per-track speed, timing and velocity. [Meter and grouping](docs/MANUAL.md#set-the-rhythm)

### Metronome

Tap **Menu + Up** to toggle, hold for settings or use **Menu + Down** to tap tempo. [Practice, count-in and recording](docs/MANUAL.md#metronome)

### Ratchets and step conditions

Press **Select + A** on PHRASE to repeat a hit up to four times or set a condition. Hold **Menu + A** to play Fill steps. [Rolls and conditions](docs/MANUAL.md#ratchets-and-step-conditions)

### Arrange a song

Press **X** on ARRANGE to capture a scene and **Select + A** to repeat its letter. Chain up to 48 blocks from 16 scenes. Each scene can start on its own row, play for 1–64 bars or hold until cued. [Scenes, transitions and shared settings](docs/MANUAL.md#arrange-a-song)

## Generative tools

### Explore the new tools

Press **X** on PLAY. **L/R** changes page, **X** toggles preview and **A** accepts. Choose Tracker, Loop or one of the [32 note generators](docs/MANUAL.md#explore-the-new-tools). Try DIALOGUE and set T2 to Learn+Play to hear a reply to your own phrase.

### Let a battle play

Load **BATTLE**, five steps right of 16, and open TOOL on T1 to T4. All four tracks listen to the same invented match, each to something else.

![The Battle tool: shots of the match fall onto the line and play](docs/tools/battle.png)

- **How it works.** A song can carry the event list of one match: when something happened, what it was, how strong, how far left or right and how near. A Battle track picks the kinds it hears, moves them to the grid and gives them a note of your scale or chord. Where nothing happens it stays quiet.
- **How it sounds.** Fire turns into a plucked figure with holes that repeats with the bar. Missiles answer it, big blasts land as low notes in the middle and push the other tracks down for a moment. Left and right follow the listener, far away is darker or an octave higher.
- **Try it.** On T2 press **X** to hear the next group of events, set Grid to 1/8T, or pull Snap to 0% for the true timing. In Steer flick a stick up for one big blow. Press **Menu + Left** to undo.

To use a match of your own on a computer, see [Convert a match](docs/MANUAL.md#convert-a-match).

### Build a clock, a table or a plant

Load **MACHINES**, six steps right of 16, and open TOOL on T1 to T4. T1 and T2 are Gears, T3 is Pinball and T4 is Growing Plant.

![MACHINES on PLAY, with Gears, Pinball and Growing Plant](docs/tools/machines.png)

**Gears**

- **How it works.** Two to four wheels mesh. Each has 3 to 16 teeth and one marked tooth, and a wheel sounds when its mark passes the top. Teeth in contact move at the same speed, so a wheel with 5 teeth plays every fifth step for ever. TOOL shows after how many bars all marks meet again.
- **How it sounds.** Like several clocks in one room: a pattern that never quite repeats, held together by one pulse. When wheels meet the chord is louder than the single notes.
- **Try it.** Press **X** for other teeth, or set Wheels to 2 with 3 and 4 teeth for a plain three against four. In Steer push sideways to hold one wheel, let go and hear the gap it leaves. Set Play By to Drum Lanes on a kit.

**Pinball**

- **How it works.** A ball falls through a small table made from a seed. Bumpers are the notes of your scale, higher ones higher up. The two slingshots above the flippers are loud root notes. When the ball drains the line ends, and the next ball starts on a beat. The table plays itself until you touch a stick.
- **How it sounds.** Quick clusters between bumpers, then a gap while the ball falls and one hit from below. It is lively and uneven, but it sits on your grid and always comes home to the root.
- **Try it.** Turn Skill down to 0% for short lines with many starts, or up to 100% for long ones. Press **X** for the next table. In Steer push a stick up for the flipper on its side.

**Growing Plant**

- **How it works.** A rule replaces every bud by a small branch that looks like the whole plant. Read from left to right each stem is one step of the phrase. Branches repeat the same idea a little higher and with small changes. The plant starts as a few stems and grows over some bars. Then it stays, is pruned or starts again from a new seed.
- **How it sounds.** A few notes with long rests that fill up into a flowing arpeggio of related figures. It is a melody that grows, not a random one.
- **Try it.** Set Rule to Willow for falling lines with rests, or Grows In to 16 bars for a slow build. In Steer push sideways to bend the intervals and flick up to prune.

[Every setting of the three tools](docs/MANUAL.md#build-a-clock-a-table-or-a-plant)

### Drop marbles, break a rack, strike a skin

Load **GAMES**, seven steps right of 16, and open TOOL on T1, T3 and T4. T1 is Marble Run, T3 is Billiards and T4 is Drum Skin, struck by the drums on T2.

![GAMES on PLAY, with Marble Run, Billiards and Drum Skin](docs/tools/games.png)

**Marble Run**

- **How it works.** Marbles fall through rows of switches. Each switch sends a marble left or right and then flips, so the next one goes the other way. Every exit is a note. Nothing here is left to chance: with four rows all switches are back where they began after 16 marbles, and the melody starts again.
- **How it sounds.** Like a music box with a long memory. The middle exits come often and carry the tune, the outer ones come once a round and stand out.
- **Try it.** Set Rows to 3 for a short figure or to 6 for one that takes 64 marbles. Press **X** for another setting of the switches. In Steer push a stick up to drop one more marble, or another way to flip a switch.

**Billiards**

- **How it works.** The cue ball breaks a rack on a table without pockets. Every collision is a note until all balls rest, and the next break waits for the bar. The ball that was hit gives the pitch, a harder hit is louder. The same song seed and break number always play the same break.
- **How it sounds.** A burst on the bar that thins out into single, softer notes, then quiet.
- **Try it.** Turn Roll down to 30% for a short burst, or set Next One Is to The Same for a break that repeats. In Steer aim the next break with left and right and set its strength with up and down.

**Drum Skin**

- **How it works.** A strike sends a wave over a round skin. The wave runs outwards, comes back from the rim and crosses itself. A marker sounds its note when a wave passes. The clock strikes the skin, or the notes of another track do.
- **How it sounds.** One drum hit answers with a small run of notes, first the near markers, then softer echoes from the rim. With a kit as the striker the melody follows the drums.
- **Try it.** Set Struck By to the track of your drums. Turn Crosses In from 8/16 to 24/16 for slow waves. In Steer push a stick to strike right there.

[Every setting of these three tools](docs/MANUAL.md#drop-marbles-break-a-rack-strike-a-skin)

### Call a bolt, move a moon, feed the paths

Load **NATURE**, eight steps right of 16, and open TOOL on T1, T3 and T4. T1 is Tides, T3 is Slime Paths and T4 is Lightning. T5 is a second, slower tide in the bass.

![NATURE on PLAY, with Lightning, Tides and Slime Paths](docs/tools/nature.png)

**Lightning**

- **How it works.** Charge builds up in a cloud. When it is full, a bolt runs down a jagged path to the ground, and every step is a note. Branches leave the path and follow a line later. The ground answers with the return stroke. The bolt leaves just early enough for this answer to land on the beat.
- **How it sounds.** Silence, then one fast run from high to low with quieter echoes, and a loud chord on the bar that flickers out.
- **Try it.** Set Charges In to 4 beats for a bolt in every bar, or Branches to 0 for a bare run. Press **X** for another sky. In Steer flick a stick to call the bolt at once. A cloud that is only half full gives a softer one.

**Tides**

- **How it works.** Two moons pull the water, each with its own round. The water rises and falls along a pole, and every mark it passes is a note. When both moons pull together a spring tide reaches the outer marks. Against each other they leave a neap tide, and those marks stay silent.
- **How it sounds.** Slow and long: a line that climbs and sinks, wide for some bars and narrow for others. Notes come closer together and louder while the water runs fast.
- **Try it.** Set the moons to 4 and 5 bars for a spring tide every 20 bars. Set Plays to Rising for lines that only climb. In Steer push sideways to carry moon 2 along, or up and down for moon 1.

**Slime Paths**

- **How it works.** Foragers walk between spots of food and leave a trail. They like the paths that are used most, so some paths grow and the others fade. A spot is a note, and the time between two notes is the distance between the spots. The busiest path is the loudest.
- **How it sounds.** It wanders at first, then settles into a short figure that goes round. When a piece of food moves, the figure breaks up and a new one forms.
- **Try it.** Set Foragers to 1 to hear one clear line. Turn Follow Trail down to 0% and it never settles. In Steer push a stick to take the food of the busiest path and put it somewhere else.

[Every setting of these tools](docs/MANUAL.md#call-a-bolt-move-a-moon-feed-the-paths)

### Fill a tube, watch the sea, wait for thunder

Load **WEATHER**, thirteen steps right of 16, and open TOOL on T1, T2 and T3. T1 is Seashore, T2 is Bamboo Tube and T3 is Thunderstorm.

![WEATHER on PLAY, with Bamboo Tube, Seashore and Thunderstorm](docs/tools/weather.png)

These three also make sounds of their own: water, wind, knocks and thunder, all calculated while you play. **Notes** and **Sounds** are two switches, so you can use a tool as an instrument, as a landscape or as both. **Sound Level** sets the balance. The sounds follow the level, pan, effects, mute and solo of the track and are part of its stem.

**Bamboo Tube**

- **How it works.** Water from a garden pipe runs into a tube. When it is full enough it tips, empties, swings back and knocks on a stone. Up to six tubes of different size fill at the same time, so they drift apart and meet again. The fuller the tube, the harder the knock.
- **How it sounds.** Calm and hollow. A knock now and then, a soft note while the water pours out, and sometimes two or three knocks together. The sounds are a trickle, a gush and the wooden knock.
- **Try it.** Set Into The Next to 60% and one knock can set off a run through all tubes. Set Snaps To to Free for a real garden. In Steer push up for more water and sideways to pick one tube.

**Seashore**

- **How it works.** Each wave is a phrase. Notes climb while it rises, a burst sounds when it breaks and a few quiet notes run back over the pebbles. Big waves reach higher notes. Waves come in sets that build up and fade. **Weather** decides the rest: Calm, Breeze, Swell, Rain, Storm or Fog.
- **How it sounds.** Like breathing: up, a splash, and back. Calm leaves long gaps, Storm crowds the waves together and Fog adds a low horn now and then. The wind carries every wave from one side to the other.
- **Try it.** Set Weather to Calm, Moves To to Storm and In Bars to 16. In Steer flick a stick for one very big wave.

**Thunderstorm**

- **How it works.** Charge builds up in the clouds, and a longer wait gives a bigger strike. Far away you see the flash first and hear the thunder later, half a beat for each kilometre. Close by a bolt runs down into the beat and both come together. Rain gets denser as the storm comes near and holds its breath just before a big strike.
- **How it sounds.** Light high drops, a low chord that falls apart into single notes, and close by one fast run before it. The sounds are rain, a crack and a rolling rumble.
- **Try it.** Set Distance to 9 km, Moves To to Right Here and In Bars to 16. Try the three kinds of Thunder. In Steer flick a stick to call a strike at once.

On a slow device **Sound Detail → Light** makes the sounds cheaper. [Every setting of these tools](docs/MANUAL.md#fill-a-tube-watch-the-sea-wait-for-thunder)

### Play a gene

![The nine built-in DNA strands](docs/tools/dna.png)

Nine DNA strands are built in, each with its own tune:

| Strand | What it does | Listen for |
| --- | --- | --- |
| phiX174 D | Helps build the shell of a virus | Gene E hidden inside it, one letter later |
| phiX174 G | Makes the spikes on that shell | A long melody, 176 codons before it comes round |
| phiX174 J | Packs the virus DNA | A short loop with many low, accented notes |
| Spider silk | Makes dragline silk | Short figures that keep coming back |
| Collagen | Strengthens tissue | The same note on every third step |
| Jellyfish glow | Emits green light | The strands turn green |
| Haemoglobin | Carries oxygen | Codon 7: one changed letter, GAG to GTG, is associated with sickle cell disease |
| Insulin | Controls blood sugar | A complete gene, from its start to its stop |
| Chromosome end | Protects the ends | Two notes in turn, eight times over |

Or [bring a single gene of your own](docs/MANUAL.md#bring-a-sequence) as a small text or FASTA file. It stays on your device, but a saved song contains the letters it plays.
- **How it works.** Three DNA letters make one codon. The amino acid picks a pitch in your scale. Watch the gold head on gene D of phiX174. After 59 codons a purple head starts one letter later and reads gene E from the same strand.
- **How it sounds.** Spider silk repeats short figures with gaps and quick pairs. Collagen returns to glycine every third step. In **DNA**, the two frames share a harp over a slower marimba.
- **Try it.** Pick **Write → DNA** on page five. Set **Length** to 16 and raise **Mutation** a little. A mint dot means a changed spelling kept the same amino acid. [Settings and private files](docs/MANUAL.md#play-a-gene)

| Steer tool | Left X / Y | Right X / Y | Live buttons on TOOL or SOUND |
| --- | --- | --- | --- |
| DNA | MUTATE / MUTATE | MUTATE / MUTATE | X changes one letter. Select + X restores. Flick down to restore or any other way to mutate. |

### Play and record a tool

Adjust the selected tool on TOOL. During playback use **Select + Down** to capture the chosen number of steps. Switch to Tracker to play the resulting notes. [Tool recording and modulation](docs/MANUAL.md#play-and-record-a-tool)

### Vary a song

Open **SONG → Vary** to make a seeded variation. Lock tracks or groups to preserve them. [Seeds and comparison](docs/MANUAL.md#vary-a-song)

#### Vary one part

Press **Select + Y** on PLAY, SOUND, PHRASE, CHAIN, ARRANGE or TOOL. **Only Here** copies shared links into free slots. **Everywhere** edits them in place. **A** previews, **X** tries another seed, **Select** compares and **B** discards. Choose **Keep** with **A** for one undoable edit. [Scopes and sharing](docs/MANUAL.md#vary-one-part)

#### Make a listening batch on Linux

Use `make vary` and the [batch commands](docs/MANUAL.md#make-a-listening-batch-on-linux) to compare seeds offline.

## Tunings and scales

### Choose a scale

Press **A** on **SONG → Scale** to browse six groups. [All 22 scales](docs/MANUAL.md#choose-a-scale)

### Choose a tuning

Press **X** in the scale picker for 17 built-in tunings and Scala files. A4 ranges from 415 to 466 Hz. On a well temperament, **L** jumps from 440 to 415 Hz and **X** changes the reference note. [Tables, ratios and import](docs/MANUAL.md#choose-a-tuning)

### Make a chord progression

Open **SONG → Chords** and press **X** for presets or build up to 16 chord slots. [Progression editor](docs/MANUAL.md#make-a-chord-progression)

#### Track settings

Use **TOOL → Follow** to choose Scale, Chord or Chord+Scale for each part. [Harmony and roles](docs/MANUAL.md#track-settings)

### Arpeggiator

Open **TOOL → Arpeggiator** to turn held keys, chords or generated notes into patterns in seven modes. [Inputs, rates and latch](docs/MANUAL.md#arpeggiator)

## Amp and effects

From Mix on FX, press **Select + Left** for AMP. Choose a track with **Left/Right**. Tap **A** on Preset to browse, or use **A + Right** on Drive from Off for the matching guitar or bass settings. Changing a SOUND preset leaves AMP alone.

A Fade hands off each amplified outgoing track in **12 ms**. Other tracks keep the bar fade. **CPU RISK** warns at five or more enabled tracks with Drive above zero, including muted tracks. Drive 0 bypasses the insert. [Amp settings and performance guidance](docs/MANUAL.md#master-effects)

### Master effects

**Select + Left/Right** on FX jumps between Mix, Space, Dynamics, Comp, Pump and AMP. [Sends, ducking, EQ and limiting](docs/MANUAL.md#master-effects)

### Make the pads breathe

Turn on **SONG → Pump** with **A**, choose the kick with **X** and adjust Depth. [Pump and compressor walkthrough](docs/MANUAL.md#make-the-pads-breathe)

### Perform and resample

Hold **X** on FX to play effects. **Select + Up** during playback arms a master sample for the next bar. [Live controls and automation](docs/MANUAL.md#perform-and-resample)

## Performance and recording

### VIEW

Tap **L** from PLAY. Use **Left/Right** for EQ, Waterfall, Scope or Orbit and **X** for fullscreen. [Reading the displays](docs/MANUAL.md#view)

### Sticks (and the same with buttons)

On PLAY or VIEW, **Menu + X** switches between FX and steering. Use **Menu + L/R** for D-pad control and **Menu + Y** for Moves. [Gestures by tool](docs/MANUAL.md#sticks-and-the-same-with-buttons)

### Record a performance

Toggle jam WAV recording with **Menu + Start**. To record notes instead, select a Tracker track and use **Menu → Keys**, then **Select** during playback. [Keys, MIDI and overdubs](docs/MANUAL.md#record-a-performance)

### Live audio looper

Open **Menu → Looper** and press **X** to record input or overdub. Bounce the layers to a sample before changing songs or quitting. [Layer controls](docs/MANUAL.md#live-audio-looper)

### Play a recording with LOOP

Choose Loop in the PLAY tool picker to fit a WAV to the song. [Tempo detection, stretch and repitch](docs/MANUAL.md#play-a-recording-with-loop)

### SAMPLE

Use **Select + Up/Down** on SAMPLE for Record, Library, Edit and Use. Record up to 87 seconds in mono or save about 43.69 seconds in stereo per sample. [Recording, trimming and slicing](docs/MANUAL.md#sample)

### Sample your keyboard

Press **Select + X** on SAMPLE → RECORD to capture a range of MIDI notes and velocity layers. [Auto-Sample setup](docs/MANUAL.md#sample-your-keyboard)

### Play an external instrument

Open **SONG → MIDI OUT** to route a track to a device and channel. [MIDI routing and clock](docs/MANUAL.md#play-an-external-instrument)

### Export a song or score a video

**Menu → Export** opens in **Standard** for Song, Bars, Seconds or Score with your saved depth, rate and stem settings. For a named full song, press **A** on **Preset** and choose **USB WAV**. Check the title, BPM and optional key, then press **Start**. The original-level stereo mix goes to `exports/` as 16-bit PCM at 44.1 kHz. Turn on Stems for individual tracks and use **L/R** to preview each filename. Download the files from **Transfer → Exports**. [Export controls and limits](docs/MANUAL.md#export-a-song-or-score-a-video)

## Wi-Fi file transfer

On a trusted network open **Menu → Transfer**, start with **A** and scan the QR code. Use the PIN to transfer songs, samples and saved sounds or download exports. HTTP is unencrypted. Press **A** on Transfer again when finished. [Folders, limits and network changes](docs/MANUAL.md#wi-fi-file-transfer)

## Build and play

Run from the checkout with Docker available. The desktop build uses the host SDL2 runtime. The handheld build goes to `build/Tumblefly/`. [Build, test and package instructions](docs/MANUAL.md#build-and-play)

```sh
./build.sh desktop
build/desktop/tumblefly --joystick
./build.sh
```

### Playback and offline export

```sh
build/desktop/tumblefly --render app/songs/demo.tfly build/demo.wav --whole --rate 48000 --bits 24 --stems
build/desktop/tumblefly --render app/songs/demo.tfly build/ --usb --title "First take"
```

The renderer opens no audio device. See [duration, score and stem options](docs/MANUAL.md#playback-and-offline-export).

## File formats

- [Songs and captions](docs/MANUAL.md#songs) · Decimal text records, optional tags, IDs and backward compatibility.
- <a id="samples"></a>[Samples](docs/MANUAL.md#samples) · PCM16 mono or stereo, up to 8 MiB per playable WAV, user slots 02–3F.
- <a id="instrument-folders"></a>[Instrument folders](docs/MANUAL.md#instrument-folders) · Auto-Sample maps and recordings.
- <a id="saved-sounds"></a>[Saved sounds](docs/MANUAL.md#saved-sounds) · Standalone patches and dependencies.

## Code and credits

Tumblefly is [GPL-3.0-or-later](LICENSE). See the [score credits](CREDITS), [sound pack credits](CREDITS-SOUNDPACK.md) and [engine, song generators and benchmarks](docs/MANUAL.md#code-and-credits).

The four songs written for AllegianceCore (`app/songs/game-menu.tfly`, `game-hangar.tfly`, `game-patrol.tfly` and `game-battle.tfly`) may also be used under the MIT licence.

Run `make readme-update` after changing factory presets and `make readme-check` to check the catalogue and local links.
