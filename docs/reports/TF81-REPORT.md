<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF81 · Weather tools

**Knocks and rolls.** TF79 stole the shortest remaining sound, even an unheard bounce. Twelve slots now fit six pairs. The mixer takes a free slot, then the quietest ringing voice by strike, resonance and pipe energy. It only steals an unheard voice if none has started. Stolen sounds fade over 64 samples (1.33 ms) without advancing the noise stream.

Thunder protects new claps and compares crack and rumble levels. A seventh flash can reuse an arrived roll with the fewest notes left. If all six are in flight, they keep their places. Seashore already retries a called wave when a slot opens.

**Live input.** Restoring a changed X counter used to fire it again. X now sends a live audio command checked against playback, track and tool. Waves and strikes share the stick handlers. The old `#tf-weather` integer round-trips inertly. Calls leave song, scenes, history, Vary and Randomise untouched. Defaults remain Bamboo and Mixed.

**Tests and sound.** On TF79 the six-pair assertion failed and X moved the undo cursor. Tests also cover simultaneous steals, sample continuity, delayed thunder, old counters and redo. All 38 masters, 198 stems and 31 listening WAVs (34,704,000 listening frames) matched TF79 byte for byte. Bundled samples only. No device or listening test.

Six equal tubes, one beat to fill, 120 BPM, sounds only. Every float matched TF79 with **only** the slot count raised to twelve. Times include the whole track.

| Knock | Peak voices | Changed frames vs TF79 out of 576,000 | ns/frame before → after |
| --- | ---: | ---: | ---: |
| Bamboo | 4 → 6 | 276,311 | 61 → 63 |
| Tube | 4 → 6 | 357,903 | 61 → 68 |
| Stone | 4 → 12 | 305,536 | 59 → 73 |

**Cost.** The mixer skips unused slots and selects the pipe or resonator loop once per block. Storage grew by 6,136 bytes per track. Five paired `tests/budget.c` runs on alternating cores had zero drops. Median speeds rose from 35.12× to 36.40× real time for eight heavy tracks, 16.33× to 16.39× with full FX and weather, 22.71× to 22.83× for notes only.

**Checks.** `make test` and `make sanitize` passed. No warnings in final checks. GCC 14 used `-O3` for release engine and budgets, `-O2` for UI and platform to avoid existing `midi_writer.c` warnings.

**Pictures against `ec5018d` (HEAD~1).** I inspected both SDL software layouts. These names apply **both as written and with `small-`**. The picker now counts five pages and the stick example shows the new last tool.

- Changed · `tools-1`, `tools-2`, `tools-3`, `tools-4`, `picker`, `picker-add`, `picker-advanced`, `picker-off`, `loop-picker`, `models-picker-1`, `models-picker-2`, `forces-picker-2`, `forces-picker-3`, `dialogue-picker`, `battle-picker`, `machines-picker`, `games-picker`, `nature-picker`, `stick-tracker`.
- Added · `tools-5`, `weather-load`, `weather-play`, `weather-picker`, `bamboo-source`, `bamboo-source-low`, `bamboo-help`, `seashore-source`, `seashore-source-low`, `seashore-help`, `thunder-source`, `thunder-source-low`, `thunder-help`.

`make ui-test` stopped at `view-eq` on all three builds. All had the same 23 of 427 hash mismatches. Remaining screen, audio, MIDI and drawing checks passed separately. TF79 renewed `tools-1` through `tools-3`. **Renew `small-tools-1`, `small-tools-2`, `small-tools-3`** in the container. TF81 adds no visual changes.
