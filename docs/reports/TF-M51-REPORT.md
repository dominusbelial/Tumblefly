<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M51 · Vary one part

2026-12-16 · `tf-m51` · baseline `2f7e8ed`

**Hold Select and press Y on the part.** To try a single hat
pattern in Slip Angle, select T2 on sequence row 00, open CHAIN 10,
then press Select + Y and R. Choose **Only Here**, press A to continue,
then A to audition the phrase. The old Select + Y behavior was ordinary
Y help with Select held. Plain Y still opens help, as does the chord
on an empty selection or a tab without a scope.

All 40 scoped Slip Angle renders passed. The largest loudness change
was 0.20 LU and the highest measured true peak was −1.27 dBTP.
[Eight songs and full WAVs](../../build/variations/) are available locally.

## Controls and ownership

| Entry | Groups | What the engine varies |
|---|---|---|
| SONG → Vary | All ten | M49 whole-song behavior, with Key and Tempo initially locked. |
| PLAY | Notes, Groove, Sounds, Tools, Mods, FX, Moves | Selected track across the song. Linked notes, drum feel, private patches, generator and arp, track route depths, sends and that track's stick lane. Shared instruments stay protected. |
| SOUND | Sounds | Selected instrument and Trim. The base edit also reaches captured scenes using the patch through an enabled source, pad or tracker. An edit inside a scene affects just that letter. |
| PHRASE | Notes, Groove | One phrase and its step rules. |
| CHAIN | Notes, Groove | Distinct linked phrases once each. **Target** switches to the cursor's phrase before preview. L/R switches directly on the sharing prompt. |
| ARRANGE | Sounds, Tools, Mods, FX, Moves | The selected letter's stored patches, tools and arps, track route depths, sends and gesture timing. Repeated blocks use the same letter. The row, length, transition, base and other letters stay fixed. |
| TOOL | Tools | Selected track's generator settings and active arp gate in the current letter or base. Type and cost limits follow M49. |

A Previous letter inherits its sound bank. As with normal edits, SOUND
and TOOL capture that bank on a real change. ARRANGE respects the
letter's existing Captured/Previous setting, so stored patches and
sources in a Previous letter remain dormant while it inherits.
Track and scene FX are sends only. Master effects, bus routes, shared
LFOs, key, tempo and chords stay outside part edits.

- **A** previews a new seed or the number just entered. **X** advances
  from the same base. Left/Right adjusts amount, groups and seeds.
  **Select** compares on the next bar. Initial changes in a running
  arrangement wait for scene entry, as in M49.
- From stop, PHRASE and CHAIN loop the selected edge on its track.
  The player resolves it again after an A/B swap, so the new ID and
  original are both audible. SOUND releases a note after about 320 ms.
  ARRANGE cues the selected block directly on start. TOOL starts at the
  current block and PLAY starts the song.
- **Only Here** is preselected for shared content. Reserve the first
  pristine IDs in the track's hex decade, including an outer chain
  copy when its sequence cell is shared. Preserve repeats within a
  chain or track. **Everywhere** edits the shared phrases in place,
  including other users. If either bank is full, the prompt explains
  why only Everywhere is available. **B** discards the staged image.
  **Keep → A** journals the image, links and recipe together. Menu +
  Left undoes them in one step.
- In a compressed mix with Auto or makeup, scoped drum Groove lowers
  accents by up to 4/8/16 and leaves positions intact. Five hat seeds
  exceeded −1 dBTP with the original two-sided groove changes, even
  after excluding track timing. See [the seed 2 probe](../../build/normal-2.log)
  and [its final render](../../build/gate-phrase-2.log). This keeps
  the master and unrelated instruments unchanged.

## Implementation by file

| Files | Changes |
|---|---|
| `src/engine/engine.h`, `vary.c` | Scope and field masks, usage and sharing scans, transactional relinks, bounded history, hash-checked replay, route and timing offsets. |
| `src/engine/song.c` | Validated optional recipe and scene records. The musical hash includes scene offsets and excludes recipe data. |
| `src/engine/arrangement.c`, `engine.c` | Start at a block with Previous resolved, preserve outgoing modulation through fades, loop a link or whole chain at local track speed. |
| `src/engine/bus.c`, `pads.c`, `generators.c` | Apply precomputed timing and route adjustments at playback. No allocation, locks or generation in the callback. |
| `src/platform/queue.h` | Scene context for audition snapshots, starting slot and sounding bank feedback. |
| `src/ui/ui.h`, `editor.c`, `draw.c` | Shortcut, sharing choice, common filtered row list, scoped titles, help and hints, audition, compare, Keep and rebuild. |
| `tools/vary.c`, `tools/variations.sh`, `Makefile` | Scope parser, named listening batches and `make scope-gates`. |
| `tests/vary.c`, `tutorial.c`, `ui.c`, `screens.py` | Isolation, copies, replay, musical and stem checks, audio gates, virtual controller and 27 new RGB goldens. |
| `README.md` | [Controls](../../README.md#vary-one-part), CLI, history and file fields. |

## Recipe and compatibility

No version bump. The last step keeps the M49 `#tf-vary` line.
`#tf-vary-scope` supplies its target, copy mode, track, row, link,
scene context and output hash. Up to 15 earlier `#tf-vary-step`
lines carry the same numeric fields including masks, locks, overrides,
amount and hashes. The copy mode and source coordinates reproduce
the first-free allocation against the verified input at each step.
**From Original + Seed** finds the earliest matching input in memory
or the song library and replays in order. A manual musical change
starts a new list on the next Keep. At step 17 the base advances.
After a reload, rebuilding needs the input to the oldest retained
step and the same external samples. A lone M49 record is song scope.

The base pass and mod matrix were shared. The optional musical
`#tf-offset` record stores eight signed depth deltas and one signed
step shift per lane, performance first, then T1–T8. Playback checks
current neighbours, bar and scene bounds, and keeps time zero and
sub-step offsets. This avoids duplicating large automation arrays
in each scene. Older builds skip the extensions and play the shared
timings and depths. They can read the last seed but cannot replay
the scoped sequence.

CLI IDs follow the screen. Phrase, chain and sound are hex, scene is a
letter, track and tool are one-based. A direct phrase or chain ID edits
all uses. A track batch protects cross-track links. TOOL uses the base.
For example, run `tools/variations.sh app/songs/tutorial.tfly 2 1 --scope scene:G`.

## Listening list and audio checks

Medium, seeds 1–10, 48 kHz. Original [Slip Angle](../../build/test-final.log)
measured −9.01 LUFS and −1.43 dBTP. Measurements below use the M48
integrated meter and 4× true-peak estimate. The linked sheets use
FFmpeg EBU R128 on the exported 24-bit WAVs.

| Target | LUFS range | Highest dBTP | WAVs | Sheet |
|---|---:|---:|---|---|
| Track T3 | −9.21 to −9.16 | −1.27 | [1](../../build/variations/tutorial-track-3-v1.wav), [2](../../build/variations/tutorial-track-3-v2.wav) | [T3](../../build/variations/variations-track-3.md) |
| Scene G | −9.10 to −9.08 | −1.43 | [1](../../build/variations/tutorial-scene-G-v1.wav), [2](../../build/variations/tutorial-scene-G-v2.wav) | [G](../../build/variations/variations-scene-G.md) |
| Acid sound 10 | −9.21 to −9.15 | −1.43 | [1](../../build/variations/tutorial-sound-10-v1.wav), [2](../../build/variations/tutorial-sound-10-v2.wav) | [Acid](../../build/variations/variations-sound-10.md) |
| Hat phrase 10 | −9.02 to −9.02 | −1.43 | [1](../../build/variations/tutorial-phrase-10-v1.wav), [2](../../build/variations/tutorial-phrase-10-v2.wav) | [Hats](../../build/variations/variations-phrase-10.md) |

Listening cues from the scores and render probes, without speaker playback.

- At **0:00** the first four closed-hat levels in phrase v1 go from
  38/51/32/57 to 30/43/30/52. Compare the soft hits against the kick.
- At **0:22.500** compare T3 v1's bass pickup, G then D instead of
  A then C, with sound v2's unchanged notes. The acid cutoff in C
  goes from 660 to 647 and Trim from +7 to +5 dB.
- At **1:22.182** scene G v1 moves the T3 stick lane one step earlier
  where space permits. Compare against the unchanged break before G
  and the return to the shared pass at H, **1:37.182**.

## Verification

| Check | Result |
|---|---|
| [make test](../../build/test-final.log) | Passed. Six part scopes × ten inputs × 20 seeds, plus M49's song checks. The field whitelist compares the entire remaining image, including unused storage. Tests add two letters to unarranged inputs to exercise scene ownership. |
| [make sanitize](../../build/sanitize.log) | ASan and UBSan passed in an isolated copy under build. Both test targets used a local GCC wrapper to reuse engine objects compiled with the same flags. |
| [Final Vary tests](../../build/vt.log) and [sanitized rerun](../../build/san-extra.log) | Passed, including added checks for repeated notes, scale, overrides, inherited bank capture and paired renders. Mod and move changes leave the preceding letter's master and stems identical, then change the selected letter. Tests cover one-position and whole-chain copies, Everywhere, ID exhaustion, mixed replay, history bound, old recipes, hits and downbeat kicks. |
| [make ui-test](../../build/ui-final.log) | Passed with dummy SDL, virtual pad, fake audio and MIDI tests. 4,513 label layers, zero collisions or overflows. All existing goldens retained. Covers all six shortcuts, chain toggle, full bank, stopped auditions, bar A/B, B, Keep, single undo, mixed SOUND + TOOL rebuild and M49 original lookup. |
| [Scoped gates](../../build/gates.log) | Ran the 40 cases of `make scope-gates` in parallel. All passed the ±1.5 LU and −1 dBTP limits and the full coverage suite. [Example trace](../../build/gate-scene-1.log) includes attacks, part energy checks, finite stems, instrument kinds, generators, gestures, roles, routes and bypass comparisons. |
| [Native and ARM](../../build/arm.log) | 201 byte-identical save pairs across the ten inputs and three amounts. Seed 4294967295, all applicable groups, Sounds 13 and Groove 11. Bullseye Cortex-A53 cross compiler and QEMU user mode unpacked under build. Scene cases use Slip Angle, the arranged input. |
| [Compatibility](../../build/comparisons.log) | Compared with an archive of 2f7e8ed. Eight bundled songs including demo, two fixtures including BRICKSYNTH 3 and a BRICKSYNTH 1 song. All 11 canonical saves, 11 whole 24-bit masters and 49 dry stems byte-identical. The old reader also loaded all eight listening versions. |
| [Brick](../../build/brick.log), [desktop](../../build/desktop.log) and [ELF](../../build/releases.log) | `./build.sh` and `./build.sh desktop` passed with no warnings. PIE AArch64 1,135,344 bytes and x86-64 1,201,968 bytes. Both require at most GLIBC 2.29 and link only SDL2, libm and libc directly. |

### Desktop budget

Sequential `tests/budget.c` release runs pinned to CPU 2, 48 kHz,
256-frame callbacks. [Before](../../build/before-pinned.log) and
[after](../../build/after-pinned.log). The sanitizer suite ran separately
at the same time. Desktop scheduling affects isolated maxima.

| Workload | Before | After |
|---|---:|---:|
| Owner four tools | 106.33× | 112.97× |
| Eight heavy tracks + REC + monitor | 42.89× | 43.49× |
| Full FX + Motion + Granular 32 + REC | 25.02× | 25.65× |
| Eight tracks + REC + monitor + VIEW, first on pass, mean / max µs | 118.592 / 373 | 117.172 / 148 |
| Slip Angle VIEW off, mean / p95 / max µs | 39.834 / 55.737 / 4071.607 | 39.817 / 55.903 / 363.829 |
| Slip Angle VIEW on, mean / p95 / max µs | 39.409 / 55.278 / 354.454 | 39.688 / 55.584 / 361.801 |

Zero late callbacks or drops in these runs. The longest after block
across the four eight-track VIEW passes was 3.932 ms with VIEW off.
These numbers do not establish handheld timing. Song size grew by
1,984 bytes to 1,088,544. The 100-step history ceiling is 109,947,768
bytes, within the existing 110 MB limit. No new audio queue slot.

### Screenshots

| Screen | NORMAL | SMALL | Square |
|---|---|---|---|
| Track | [1024×768](../../build/vary-track.png) | [640×480](../../build/small-vary-track.png) | [720×720](../../build/square-vary-track.png) |
| Sound | [1024×768](../../build/vary-sound.png) | [640×480](../../build/small-vary-sound.png) | [720×720](../../build/square-vary-sound.png) |
| Phrase preview | [1024×768](../../build/vary-phrase.png) | [640×480](../../build/small-vary-phrase.png) | [720×720](../../build/square-vary-phrase.png) |
| Chain target | [1024×768](../../build/vary-chain.png) | [640×480](../../build/small-vary-chain.png) | [720×720](../../build/square-vary-chain.png) |
| Scene | [1024×768](../../build/vary-scene.png) | [640×480](../../build/small-vary-scene.png) | [720×720](../../build/square-vary-scene.png) |
| Tool | [1024×768](../../build/vary-tool.png) | [640×480](../../build/small-vary-tool.png) | [720×720](../../build/square-vary-tool.png) |
| Sharing | [1024×768](../../build/vary-share.png) | [640×480](../../build/small-vary-share.png) | [720×720](../../build/square-vary-share.png) |
| No free ID | [1024×768](../../build/vary-full.png) | [640×480](../../build/small-vary-full.png) | [720×720](../../build/square-vary-full.png) |
| Shared help | [1024×768](../../build/vary-part-help.png) | [640×480](../../build/small-vary-part-help.png) | [720×720](../../build/square-vary-part-help.png) |

### Handheld follow-up

1. Check Select + Y on PLAY while delay Throw is available. Does the
   short Select hold produce an audible throw before the picker opens?
2. Measure callback maxima and UI cost while changing seeds through
   scene fades, comparing at bars, then keeping and undoing a copy.
3. Check the acid level on the internal speaker, the softer hats and
   the chain/phrase toggle on the small display.

No device connection, hardware listening or real audio input was used.
The tutorial scores, parallel worktree, setup, launcher and capture
configuration were left untouched.

The worktree's Git index directory was read-only. Staging failed at
`index.lock`, so the changes remain uncommitted. A [patch against
2f7e8ed](../../build/TF-M51.patch) includes this report and all source,
test and documentation changes.
