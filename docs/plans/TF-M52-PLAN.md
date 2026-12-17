<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M52 owner review · Rime Meridian

**Revision 2 · changes since the first plan**

- **Tone (§§2–3).** Replace the one-clipper, one-knob amp and fixed cab with two oversampled asymmetric stages, a pre-gain low cut, three-band stack, continuous Voicing, Presence and two cabinets. Four paired guitar/amp presets cover six-string drop D through seven-string drop A. The expanded controls change the save and Brick budgets.
- **Composition (§4).** Keep the 140-bar clock. Rewrite the parts around *Crown of Ice*, *Undertow* and *Frost Signal*. Two climbs resolve into a guitar chorus and a full symphonic return. The guitars play separate dry left and right takes. Strings and choir carry the answers.
- **Tutorial (§§4–8).** Replace the row assignments, phrase key, mix, listening cues, Vary example and review questions. **Section 1 and all 51 probe WAVs are unchanged.** None of those probes demonstrates the proposed amp or score.

**Decision requested — approve an instrument pass first, then listen before committing to Tutorial 3.** Keep the current Pluck string, add palm damping and a switchable track amp. Give Drum a family of cymbals, explicit choke groups and a ringing snare option. Start the double pedal with a preset. Keep the clock, voice allocator, hats, toms and orchestral engines.

Planning on `tf-m52` at `f9d721e`. Only the **current** engine is in the WAVs. No new DSP, controls, presets, file records or tutorial have been implemented. The score, new labels, costs and master below are proposals. Findings come from source, rendered signals and desktop timing. Owner listening on headphones and the Brick is open.

**First listen** at a low, fixed volume. Compare [stock kick](../../build/m52/clay240.wav) and [short kick](../../build/m52/k240.wav), then [blast](../../build/m52/blast.wav), [five cymbal attempts](../../build/m52/plates.wav), [clean double](../../build/m52/double.wav), [tremolo plus synth](../../build/m52/fizz.wav), [chug](../../build/m52/chug.wav), [eight parts](../../build/m52/band.wav) and [orchestra](../../build/m52/hall.wav). Listen for the air between kicks, the repeated snare attack, the difference between bow and bell, and whether the fast strings sound convincingly amplified. The examples vary in level.

## 1. Audit and listening index

All 51 local stereo PCM16 files live in **`build/m52/`**. Each filename below links there. [Probe source](../../build/m52/audit.c) includes [tools/levels.c](../../tools/levels.c) with its main renamed. [Measurements](../../build/m52/probes.tsv) include peak, full, HP150, engine note starts and frames. [Signal checks](../../build/m52/check.log) use [this script](../../build/m52/check.py). [WAV hashes](../../build/m52/waves.sha256) identify the reviewed set. These are disposable worktree files. No optional pack or external assets.

- **Singles** use fresh engines, track volume 80, level 100, no sends, C4 except C2 bass, 0.8 s held in 2 s at 48 kHz. Same stereo master including default soft clip, 400 ms K-weighted maximum every 50 ms, HP150 before K as the small-speaker proxy. Peak is sample dBFS. Numbers precede PCM16 conversion. The header and length checks passed. No playback device was used.
- **Phrases** are short in-memory Tracker songs, seed 5203, straight 4/4, volume 80 unless specified, real lanes, rules and FX, one second of release. The kit uses the exact Sounds test duration instead. All loudness here is momentary maximum in LUFS, including patterns. Integrated loudness and true peak belong to the future master check.
- The unmodified `levels --check` passed [123 built-ins and six kit cases](../../build/m52/factory.tsv). The 20 kinds were available, including the two factory samples for the bank check. Pack-only Clean guitar and Live crash are excluded. The sound choices below use the most relevant models from that bank. All edits are in memory.

### Metal drums

| Single | Peak | Full / HP150 | What the test establishes |
|---|---:|---:|---|
| [clay.wav](../../build/m52/clay.wav) | −8.34 | −15.99 / −22.01 | Clay kick reference. Strong body still present at the next strike. |
| [tight.wav](../../build/m52/tight.wav) | −3.48 | −16.81 / −21.64 | Clay kick with Sweep 54, Click 100, Drive 58, Body 93, Length 10, LP 13500, Trim +4. Short enough to try first. Less peak margin. |
| [snare.wav](../../build/m52/snare.wav) | −4.91 | −19.03 / −19.31 | Ash snare gives a noise crack and pitched body. No independent edge resonance. |
| [rim.wav](../../build/m52/rim.wav) | −3.48 | −22.86 / −23.00 | Stick rim supplies a short high knock. Layering costs a second lane and resets both attacks. |
| [tom.wav](../../build/m52/tom.wav) | −7.55 | −19.02 / −22.04 | Ember tom supplies a pitch sweep and second mode. Keep. |
| [closed.wav](../../build/m52/closed.wav) | −4.26 | −25.04 / −25.07 | Shut hat, short enough for the grid. Keep. |
| [open.wav](../../build/m52/open.wav) | −8.57 | −21.98 / −22.03 | Open hat gives a longer tail. Its lifetime depends on lane choice. |

**Pedal separation.** Thirty-two sixteenths per take, alternating 86/75 on one lane. Measure each interval from its scheduled start rounded up to a frame to the next. On mono PCM compare RMS in its first and last 8 ms. For the attack cue compare 0–4 with 16–20 ms after a first-order 2.5 kHz high-pass. Medians in dB, positive means the start is stronger.

| Take | Gap, ms | Start over end | High attack over body |
|---|---:|---:|---:|
| [k180.wav](../../build/m52/k180.wav) | 83.33 | 13.44 | 15.55 |
| [k220.wav](../../build/m52/k220.wav) | 68.18 | 10.17 | 15.63 |
| [k240.wav](../../build/m52/k240.wav) | 62.50 | 8.24 | 15.45 |
| [clay240.wav](../../build/m52/clay240.wav) | 62.50 | 1.74 | 14.97 |

Most improvement is in **body decay**. The high-band contrast changed by only 0.48 dB at 240. A same-lane attack replaces the old voice outright. Listen for discontinuities and a white tick instead of a hard beater. [kit.wav](../../build/m52/kit.wav) substitutes the short kick, Ash, Shut, Open, Stick and Ember on Sounds T3 with its existing velocities and fills. Peak −1.76, full −14.22, HP150 −17.68. The pattern clears the −15 ±1.5 target.

| Rhythm test | Finding |
|---|---|
| [crack.wav](../../build/m52/crack.wav) · [toms.wav](../../build/m52/toms.wav) | Ash 58/47 with Stick 32 on every odd step at 220, −18.64. Usable backbeat, mechanically identical ring. Ember 72/67/62/57 on rotating lanes at 180, −16.37. Enough pitch separation for fills. |
| [hats.wav](../../build/m52/hats.wav) · [blast.wav](../../build/m52/blast.wav) · [share.wav](../../build/m52/share.wav) | Four bars at 220. Hats on even steps, open every fourth hit. Add constant sixteenth kick and odd-step layered snare. Separate lanes vs a single hat lane give −12.53 vs −12.54, 160 starts each. Subtraction at 0.55–0.63 s leaves −40.24 dBFS RMS of prior open tail. There is no cross-lane choke. Same-lane replacement works for a fixed grid. |
| [rtr.wav](../../build/m52/rtr.wav) · [x2.wav](../../build/m52/x2.wav) · [up.wav](../../build/m52/up.wav) | Two bars of Ash at 220, 64 starts each. RTR 03 and X2 Flat at 72 are byte-identical, −12.71. X2 Up with Velocity 8% gives −14.63. First 3 ms RMS ranges −22.93 to −15.45 dBFS versus constant −16.15. Use deliberate accents even with variation. |
| [eight.wav](../../build/m52/eight.wav) | Eight Pluck tracks, X2, four bars at 220. All 1,024 starts, peak −9.38. A stress chord for the existing string path, without amp. |

Six ticks per sixteenth give **34.091 ms** per 32nd at 220, integer spans of 1,636 or 1,637 frames. `engine.c` plans X2–X4 over the remaining step after offset. Ratchets take priority over RTR, redraw velocity per hit, share bounded step jitter and cap the last gate. RTR 03 restarts at tick 3 with the current level. Don't stack them or engage the arp on those tracks. Timing 0 on feet and rolls, Velocity 3–6% on hands, 1–3 ms delay only on sparse ghost tracks. The regular noise seed restarts by track on Drum and Pluck. Velocity alone leaves the waveform familiar.

### Cymbals

[plates.wav](../../build/m52/plates.wav) plays crash, ride bell, ride bow, china and splash at **0.00, 1.15, 2.31, 3.46 and 4.62 s**. Notes 60/81/72/53/75. The bell and bow borrow a little of each other. Crash and china add gated band-pass noise. Compare these C4 singles before judging the layers.

| Attempt | Full / HP150 | Patch and limit |
|---|---:|---|
| [crash.wav](../../build/m52/crash.wav) | −21.74 / −21.74 | Open hat Length 100, Body 27, Drive 55, HP 3200. Broad hiss, 27.2 dB fall from first 50 ms to 600–650 ms. Lacks a spreading wash. |
| [bell.wav](../../build/m52/bell.wav) | −22.99 / −23.98 | Hill bell Hardness 97, Ring 43. Sustains a clear pitched ping. Four mallet modes alone suggest a tuned bell. |
| [bow.wav](../../build/m52/bow.wav) | −23.80 / −23.80 | Open hat Length 83, Body 95, HP 1600. Stick definition but no bed of moving partials. |
| [china.wav](../../build/m52/china.wav) | −21.46 / −21.47 | Zap hat Length 100, BP 3900. Narrow rough burst with much the same decay as crash. Weak identity. |
| [splash.wav](../../build/m52/splash.wav) | −21.80 / −21.80 | Open hat Length 17, HP 6500. Quick punctuation, already −86.4 dBFS RMS at 300–350 ms. Too close to a hat. |

The current hat pairs filtered noise with a product of two sines and one main decay. `sound.c` has no cymbal model. Hitting the level target is easy. Separating five playing techniques, varying the attack and stopping one wash while another rings are the gaps.

### Strings, distortion and bass

| Solo patch | Full / HP150 | Existing recipe |
|---|---:|---|
| [bright.wav](../../build/m52/bright.wav) | −17.60 / −18.14 | Fir guitar, Pick Position 6, Brightness 100, HP 170, Trim +1. |
| [mute.wav](../../build/m52/mute.wav) | −18.30 / −19.31 | Mute wire, Damping 100, Ladder 3500, decay 55 ms, sustain 0, release 25 ms, Trim +14. Peak −1.57 dBFS. Too peaky to ship unchanged. |
| [clean.wav](../../build/m52/clean.wav) | −18.04 / −19.05 | Stock Fir guitar. Pick and decay already useful. |
| [palm.wav](../../build/m52/palm.wav) | −16.01 / −22.92 | Palm bass. Existing picked core clears the bass floor. |
| [grit.wav](../../build/m52/grit.wav) | −16.07 / −20.85 | Hot wire without Glide or Pitch Drop. A driven oscillator under the string. |

- **Tremolo.** [pick.wav](../../build/m52/pick.wav) repeats E2–F2–B♭2–G2 in four-hit cells at 220. [fizz.wav](../../build/m52/fizz.wav) adds Brass wing a fifth up, low/high EQ −6/+5, Warmth 100 and a little Room. The high-passed share of mono RMS rises from −3.8 to −2.2 dB at 2.5 kHz. Bright enough, but the extra pitch comes from a synth and the gain stage affects everyone. No isolated high-gain sustain, speaker roll-off or interaction between strings through one amp.
- **Chug.** [chug.wav](../../build/m52/chug.wav) keeps three of four attacks with GAT 03 and maximum Warmth. High share −20.1 dB. The single is silent by 100 ms. The envelope gives the stop, with little sustained rasp or low thump after the initial spike. Pluck's current gain loss and blur don't separately describe palm contact.
- **Clean.** [cluster.wav](../../build/m52/cluster.wav) and [double.wav](../../build/m52/double.wav) measure −17.04 and −17.05. Four three-note chords at 108. Double uses two tracks at 59, pans −28/+37, LFO at 0.52 Hz to second Pitch amount 1, 17 ms delay with zero feedback and Hall. Useful moving unison, costs the second track and shared delay. Chorus is native to Ensemble only. Keep the workaround for exposed passages.
- **Bass.** [low.wav](../../build/m52/low.wav) and [bass.wav](../../build/m52/bass.wav) at E1 and above give −16.12/−23.94 and −14.87/−22.56 full/HP150. A quieter Hot wire helps the middle but the 2.5 kHz share barely changes (−28.6 to −28.5 dB). Try one picked track with mild drive. Keep the low fundamental.
- **Control.** [band.wav](../../build/m52/band.wav) and [warm.wav](../../build/m52/warm.wav) have the same 328 attacks, kit, bass, Pluck, Supersaw, strings, choir and Hall. Warmth 0 → 100 moves peak −1.57 → −5.19 and full −11.66 → −12.77, high share −11.5 dB in both. Global rounding also takes the edge off drum peaks. Gain and Trim scale the filtered voice. Neither drives an independent guitar amp.

### Symphonic voices

| Single | Full / HP150 | Verdict |
|---|---:|---|
| [strings.wav](../../build/m52/strings.wav) | −17.99 / −19.05 | Violas, Ensemble. Slow spread and chorus fit sustained lines. Use faster Rosin for short answers. |
| [choir.wav](../../build/m52/choir.wav) | −18.01 / −18.27 | Open ah, Voice. Three vowel resonances carry a wordless choir. Keep. |
| [organ.wav](../../build/m52/organ.wav) | −17.94 / −18.46 | Chapel, Organ. Harmonics support a held chord. Reduce Rotary toward zero. |
| [pipe.wav](../../build/m52/pipe.wav) | −18.05 / −19.27 | Jet flute, Pipe. Air and overblow suit a quiet upper stop. Alone it lacks the organ's lower ranks. |
| [brass.wav](../../build/m52/brass.wav) | −17.97 / −18.99 | Fanfare, Ensemble. Bite opens the attack enough for punctuating the strings. |
| [kettle.wav](../../build/m52/kettle.wav) | −17.61 / −18.66 | Palm drum, Membrane, Tension 50, Damping 10, Strike 95, release 680 ms, Trim 0. Four skin modes give tuned weight. Limited orchestral bloom. |
| [air.wav](../../build/m52/air.wav) · [noise.wav](../../build/m52/noise.wav) | −20.16 / −20.29 and −20.36 / −20.37 | Whisper with Vowel 31, Breath 100 and Old radio BP 2650. |

[hall.wav](../../build/m52/hall.wav) puts all six orchestral roles together at 108 with Hall and low kettle strikes (−13.52). Keep these engines. [wail.wav](../../build/m52/wail.wav) layers the last pair at −20.49. Voice still injects pitched oscillators, so this is an airy high cry. Leave it out of the first score unless requested.

## 2. Instrument milestone for review

### Amp decision and playing range

**Keep [Pluck](../../src/engine/sound.c) and add an optional per-track insert.** The Ihsahn/Emperor gear summary in the revised brief suggests a tight, dry valve sound with distinctly different midrange characters. Use the speaker response and playing ranges as design targets. The settings below are original audition points. No claim about a historical rig, no artist or manufacturer names on screen.

| Option | Musical effect and placement | Cost, persistence and listening test |
|---|---|---|
| **Pluck + AMP** | Existing extended Karplus–Strong already models pick position, burst, dispersion and damping. Add **Palm Mute** 0–100 in SOUND → All Settings. The selected track's **FX → AMP** processes the sum, so strings in a chord drive one another. A bass can use it too. Keep kits on separate tracks. | One stereo insert per enabled track, about 1.1–2.0 points of a Brick core plus 0.03–0.08 per muted string. Save the contact in the patch and the amp in the scene mix. Compare single strings and the same dyads through a shared amp. |
| Separate GUITAR kind, defer | Engine picker and All Settings with the same controls, amp per string. Convenient one-patch recall, cleaner separation but little chord interaction. | Pluck fallback, extension for type and settings, My Sounds, Vary, fades and validation work. At 0.55–1.0 points per mono path, 32 voices alone add 17.6–32 points. Compare summed and separately driven strings if the shared path smears clean chords. |
| Existing FX only | [Synth fifth](../../build/m52/fizz.wav) and [gated mute](../../build/m52/chug.wav) use another voice or shared master processing. | No format or DSP cost. Keep as listening controls. Neither gives the player independent pre-gain bass control or speaker colour. |

**Playable compass.** Assume 24 frets for audition coverage, MIDI 60 = C4. Six-string standard E2 A2 D3 G3 B3 E4 spans 40–88 (E2–E6), drop D lowers the bottom to D2 (38). Seven-string standard adds B1 (35), drop A adds **A1 (33, 55 Hz)** below the standard six, top still E6. Test a taut long-scale seven-string response through damping and pick attack. Keep pitches literal, no retuning of existing songs. These are ranges for writing and testing. The six lanes can sound up to six strings together even on a seven-string part. A1 needs about 873 samples at 48 kHz, within the current 2,048-sample delay. Check tuning at both ends, bends and fast repeated lows.

### Sound and controls after approval

1. **Pick and palm.** Preserve the first bright attack, then increase frequency-dependent feedback loss with contact, damping upper modes faster while leaving a short low thump. Recheck delay compensation. Zero mute runs the old string path exactly.
2. **Tight** sets a 12 dB/octave high-pass **before** distortion, 30–160 Hz. Keep the clean body at the low end. For drop A reduce the 55 Hz energy driving the clipper while keeping the 110/165 Hz attack audible. T4 carries the low weight. Increasing post-gain Bass cannot undo muddy intermodulation.
3. **Drive** 0 bypasses the whole insert. At 1–100 split gain across **two cascaded asymmetric soft clippers**. Interpolate to 96 kHz with anti-imaging filtering, bias and saturate the first stage gently, block DC and attenuate between stages, then use a different knee and opposite bias in the second. Filter before decimating to 48 kHz and remove residual DC. Keep both nonlinearities inside one 2× loop. Test high notes, low dyads and sweeps against an offline higher-rate reference before accepting 2×.
4. **Bass, Mid, Treble** 0–100, 50 flat, roughly ±9 dB around 110 Hz, the swept mid centre and 3 kHz. **Voicing** 0–100 continuously moves a broad scoop (about −6 dB at 500 Hz) through neutral to a forward growl (+5 dB at 950 Hz). Combine that offset with Mid in one bounded bell. **Presence** 0–100 adds a separate post-stack upper shelf around 4 kHz, 50 neutral, ±6 dB. Keep the pick audible without boosting the whole master.
5. **Cab** selects one fixed filter set at a time. Default **Closed 4×12** has tight resonance near 100 Hz, recessed 300–500 Hz, a 2–4 kHz peak and a steep roll-off above 5–6 kHz. **Open Back** has less low resonance, fuller low mids, softer presence and a gentler top for clean chords. **Output** attenuates 0–24 dB after the cab for level matching. Smooth gains and coefficient changes, de-click switching and drain short tails. Compute targets at control rate.

**Four paired presets.** Provide matching Pluck presets and AMP starting settings with the same name. Loading a sound alone keeps the track's FX intact. Offer the matching amp choice in the new FX group. Values below are decimal. The optional chorus effect uses the existing slow pitch modulation on the right take only, with no echo send.

| Preset | Pick / Palm Mute | Tight Hz / Drive | Bass / Mid / Treble | Voicing / Presence | Cab / Output | Audition |
|---|---|---|---|---|---|---|
| Cold Tremolo | 6 / 5 | 145 / 82 | 25 / 42 / 74 | 32 / 72 | Closed 4×12 / −15 dB | Thin, cold, fizzy sixteenths with a singing upper edge. Check E2 and the high hook through strings. |
| Tight Rhythm | 13 / 68 | 92 / 72 | 51 / 58 / 62 | 63 / 57 | Closed 4×12 / −13 dB | Short palm-muted drop-D fifths, hard stops and a defined midrange. |
| Low A Chug | 10 / 82 | 80 / 68 | 44 / 61 / 58 | 70 / 60 | Closed 4×12 / −13 dB | A1–E2 punches. Compare Tight at 30/80/110 Hz against the double pedal and on mono speakers. |
| Glass Clean | 26 / 0 | 42 / 14 | 50 / 54 / 59 | 55 / 43 | Open Back / −4 dB | Hear the semitone in a clean shell. Compare dry and lightly chorused doubles at equal level. |

**Routing and proof.** Sum sequenced, LOOP, audition and live voices per track. Insert before sends, duck detection, fade summing and the stem tap. The existing volume and patch pan feed Drive, so match at the actual pans and rebalance with Output. Hard-pan the two guitar takes to avoid nonlinear gain narrowing the image. Stems include the amp and exclude shared returns and master. Keep independent state for outgoing audio in `engine_render`, `outgoing_block` and [arrangement.c](../../src/engine/arrangement.c). Clear on stop. Verify bypass null, latency, block splits, DC, foldback, switching noise and mono fold. Re-render §1 pick/fizz/chug, cluster/double, bass, band and eight at matched levels. Add D2 and A1 sixteenths at 180/220/240, adjacent low fifths, six-note clean chords and E6. Compare attacks, low-band decay and kick separation with dry, both cabs and the Voicing extremes. Keep all comparisons under `build/`.

### Percussion decisions

All new piece choices below use **SOUND → ALL SETTINGS → MODEL** on Drum, with an A picker for the expanded list. Existing controls keep their meanings on old models. New names below are proposed. Use a few inharmonic damped modes excited by a short stick burst plus shaped noise with separate fast and slow envelopes. Vary excitation deterministically per new strike, without changing legacy RNG. Bound active modes and terminate inaudible tails. Starting decays are listening targets.

| Piece | Controls and first sound | Brick estimate and future test |
|---|---|---|
| Crash | Length 0–100 around 1.5 s, Body for wash, Click for stick, Drive for edge. Broad, delayed bloom. | 6–8 modes, 0.4–0.8 points per ringing voice total. Compare plates at 0 s, then crash over double kick, free and choked. |
| Ride Bow / Ride Bell | Two Model choices sharing a plate. Length around 1.1 s, Body balances bed/ping, Click and Drive. Bow has a thin tap over wash, bell a strong high cluster on top. | 4–6 modes, 0.3–0.6 each. Alternate continuous eighths with bell accents, then switch zones with the prior wash ringing. |
| China / Splash | China uses a low, uneven noisy cluster and quick bend, around 0.8 s. Splash has high, light modes at 0.25–0.4 s. Same controls plus Sweep for bend. | 4–6 modes, 0.3–0.6 each. Blind comparison against crash at matched level, then splash pickup and china choke over the riff. |
| Snare rimshot | Keep Ash. **RIMSHOT** 0–100 on Snare adds two short edge resonances tied to the head. Click, Body and Length still govern the hit. | +0.1–0.25 points per active shot. Compare [crack](../../build/m52/crack.wav) with one-lane rimshot, soft ghost, full blast, RTR and X2. Off must null. |
| Kick | Ship the tight recipe first, pending listening and four-note peak test. If click disappears in the mix, trial a **BEATER** amount 0–100 on Kick for a 2–5 ms band-limited woody strike. | Preset costs the existing Drum voice. Optional beater +0.03–0.10 points during attack. Repeat all three speeds, stock vs preset vs beater, kit and band. Require distinct hits on speaker, no hard-reset pops. |
| Hat and cymbal choke | **CHOKE** Off or 1–4 in Drum settings. Same nonzero group on the same track cuts older members across lanes with a 2–4 ms decay. Last attack in existing dispatch order wins ties. Hats group 1, splash/china group 2 when a hand stop is intended. Leave crash and alternating ride voices free otherwise. | Scan at note start only, including live notes of that track. Budget <0.1 point at 240 for typical groups. Compare blast/share and explicit open → shut, cross-lane, different group/track, simultaneous hits, Keys and releases. Same-lane replacement still needs a short de-click for opted-in sounds. |

A hand stop without a new strike can use a gated short release on its own lane. Keep chokes local to each engine across fades. Respect MIDI note ownership and test for stuck notes. Use existing toms, hats and orchestral patches, no new cost beyond their active voices. **No new scheduler or larger pool.** Six fixed lanes per track, 32 sequenced voices per engine, separate live pool. Same-lane restarts replace the old voice. At capacity `reserve_voice` drops older harmony extras first, then balances busy tracks, protects their newest notes and prefers quiet voices and tails. Give bell and wash separate lanes. Trace steals at reservation time, including increasingly dense rolls and a forced 33rd voice. Require zero unintended steals in the tutorial.

**Sample fallback.** Prefer synthesis for compact tuning, velocity and choke control. If metallic modes still read as hats, compare newly self-recorded or documented CC0 cymbal one-shots at matched levels against the same plates/ride/choke tests. Bundle any required assets in the base distribution, check provenance, hashes, credits, RAM and packaging. Never occupy user slots or depend on Kit Live. A possible design uses a private immutable bank keyed by the same optional piece record with synthesized fallback. Two 2 s mono 48 kHz PCM16 strikes per five articulations cost about 1.92 MB, playback roughly 0.1–0.25 points per voice. No additional picker or file version. Defer until listening.

### Compatibility and controls

- Keep v7/v8 and the existing 58-field `inst`, `#tf-sound`, `#tf-trim`, slot numbers and type/model ranges. New cymbal Model choices select an extension over a valid Open Hat fallback. Keep the original drum indices and valid old control values in the ordinary patch. New readers accept a top-level optional `#tf-piece scene instrument variant amount group` after that patch. Variant 0 means ordinary, 1–5 crash/bow/bell/china/splash. Amount is type-specific Palm Mute, Rimshot or optional Beater, otherwise zero. Group is 0–4 for Drum, otherwise zero. Omit all-neutral records. Reset incompatible extensions on model/type change. My Sounds keeps the 77 original fields and may add an analogous `piece` line before slices. Older standalone readers can skip such a file. The track amp stays with the track.
- Optional top-level `#tf-amp scene track drive tightHz bass mid treble voicing presence cab attenuation` after mix, one per enabled insert. Scene −1 is base, IDs zero-based. Store nine unsigned bytes per track, cab 0 closed or 1 open, attenuation 0–24, remaining ranges as above. Absent or bypassed means all zeros in memory and omitted on write. Initialize controls from the selected preset when enabling. Capture/restore with volume even for Previous sounds. Older readers skip unknown comments, hear safe dry/fallback patches and drop extensions on save. Check M51 explicitly. Reject duplicates, malformed or out-of-range fields, wrong scope/order, unsupported combinations and missing patches. Test null-output validation, base and scene round trips, canonical hash, replay and bit-identical old audio.
- **Memory revision.** [M51](../reports/TF-M51-REPORT.md) leaves 52,232 bytes below the 110 MB history ceiling for 101 copies. Keep the three patch bytes in space recovered by changing `folder[16]` to `folder[MAP_NAME+1]` (12 plus NUL). The expanded amp now needs **9 × 8 × 17 = 1,224 bytes per Song**, too much by itself. Propose storing each Chord's degree, quality and bars in three explicit bytes in memory. [song.c](../../src/engine/song.c) already validates 0–11, 0–7 and 1/2/4 before assignment. Keep integer parsing and text unchanged. At 16 chords × 17 progressions, 12 → 3 bytes saves 2,448 bytes, net **1,224 bytes smaller** before alignment. Check actual sizes, 12-character names, chord editor and Vary arithmetic, canonical hashes, command queue, snapshot copies and 100-step history. No extra queue slot.
- Add presets without reassigning the original built-in IDs. Preserve pack slot mapping. Narrow the current `load_preset` arpeggiator range to the three intended presets before appending any. Audit kit-count/index assumptions in `levels.c`, preset groups, patch naming, Vary's frozen level responses, Simple randomization and tests. Keep FX scope in scoped Vary at sends only, carry inserts unchanged. Preserve type and choke during variations. Calibrate any new variation responses independently. Reuse existing picker conventions, keep Simple unchanged, add hints, Y help and README for new controls.

### Level gates

Apply [M48a](../reports/TF-M48a-REPORT.md) to **every** fresh preset, including alternative articulations. Keep the existing target table and use explicit role metadata for additions. Kicks and picked bass −16, snare including rimshot and toms −19, guitars clean/bright/muted −18, orchestral pitches and pitched kettle −18, crash/bell/china/splash/open hat −22, continuous ride bow and closed hat −24, texture −20 LUFS. Apply ±1.5 LU, absolute HP150 ≥−24 for kick and bass. Check the guitar dry and at the documented insert setting separately. Recheck actual E1/A1/D2/E2, low chugs and high dyads. Set gain first, then small Trim. Require finite audio, four-note audition peak below 0.75 as in `tests/sounds.c`, and each kit on Sounds T3 at −15 ±1.5 with peak below 0 dBFS. Keep old kit checks independent. Include a second 220/240 blast pass with stem peaks, onset counts, gap contrast and mono high-pass listening. The edited mute is a warning about meeting LUFS by boosting a spike.

## 3. Cost and feasibility

[Unmodified desktop budget](../../build/m52/budget.log), one local run of `tests/budget.c`, GCC C11 -O3 -fno-math-errno -ffp-contract=off, bundled samples, synthetic capture and REC. Eight heavy tracks + REC + monitor **46.37×**, about 2.16% of a desktop core. VIEW on means 112.651/112.476 µs, maxima 142/158 µs, zero late or dropped blocks. Full FX + Motion + 32 Granular **27.65×**. Full FX + 32 Ladder Saw voices at 240 went from 39.20× to 38.78× with X4 (10,240 → 40,960 starts). Slip Angle and Low Water VIEW on averaged 37.443 and 26.926 µs. [Eight Plucks](../../build/m52/eight.log) averaged 25.87 µs CPU, max 46 µs in ten render-only runs, 256 frames with a short final block. This simpler probe omits the callback, REC and VIEW. No implementation means no after figure.

**Brick estimates only.** At the 1.416 GHz reference in [M12](../reports/TF-M12-REPORT.md), one percentage point of one core is about 295 cycles per stereo 48 kHz frame. Budget the following per active stereo insert. Bounds are engineering estimates for the whole path including control smoothing. They are not ARM measurements.

| Work | Cycles/frame | Core points |
|---|---:|---:|
| 2× interpolation/decimation, two asymmetric stages, interstage coupling and DC blocking | 160–280 | 0.54–0.95 |
| Tight high-pass | 20–35 | 0.07–0.12 |
| Bass, swept Mid with Voicing and Treble | 55–100 | 0.19–0.34 |
| Presence | 20–35 | 0.07–0.12 |
| One cabinet, output and smoothing | 65–140 | 0.22–0.47 |
| **Total** | **320–590** | **1.08–2.00** |

- The adjustable filters alone account for 95–170 cycles, about 0.32–0.58 points per track. Voicing shares Mid's coefficients. Switching cabinets needs a separate transient benchmark. **Two guitars** add about 2.2–4.0 points. With a third insert on bass, two crashes and one rimshot, allow roughly 4.15–7.85 points before palm damping. **Eight active amps** add 8.7–16.0 points, roughly 0.46–0.85 ms per 256 frames. Stacking that onto the 33% reference would exceed it. Fades can double the active paths. No margin inferred from desktop timing.
- Stress all eight at 220/240 with 32nds, full chords, X4, REC + monitor, keys, VIEW and a forced fade. Benchmark bypass, one, two, three and eight active, sparse attacks, sustain, controls moving, cold starts and scene changes. Avoid heap, locks, file access and transcendental functions in the sample loop. Skip drained states, precompute coefficients, optimize half-band filters and verify a silent channel stays silent. If needed leave T4 clean, shorten overlapping plates and reduce mode count first. Keep both guitar takes, oversampling and attacks. Return measured options for review if the stress case misses budget. No automatic sound changes under load.
- Repeat the stock desktop baseline before/after with the same bank, flags and affinity. Report medians, worst blocks, per-scene mean/p95/max, entry costs, voices/steals, overruns and REC drops. Include UI draw and VIEW analysis separately. Later orchestrator checks on Brick must preserve about **33% audio, 2.55 ms max, zero overruns/drops, UI 7–16%** at 48 kHz/256 (5.333 ms deadline).

## 4. Tutorial 3 score · Rime Meridian

**Original instrumental, E minor.** The first guitar reaches from E up to B and falls onto F. Wait a bar for the answer. The verse turns that F into a sigh. At the first chorus the melody finally climbs past B to high C. When the drums drop out, the choir doubles the length of each note in that ascent. Save the highest octave and the brass together for the last return.

### Three themes to sing

Scientific pitch, C4 = MIDI 60. Durations after each pitch are **e** eighth, **q** quarter, **h** half, **dq** dotted quarter and **dh** dotted half. Each row is one bar. Intervals are signed semitones from the previous attack, including the join between bars. The first pitch of each theme is the reference. On tremolo guitar these are melody durations, with repeated sixteenths inside each note.

| Theme and bar | Harmony underneath | Lead with rhythm | Intervals |
|---|---|---|---|
| **Crown of Ice** · main 1, 4/4 | Em | E4 q, G4 e, A4 e, B4 q, A4 q | start, +3, +2, +2, −2 |
| Main 2 | C | C5 dq, B4 e, G4 q, E4 q | +3, −1, −4, −3 |
| Main 3 | G | D4 q, G4 q, B4 q, D5 q | −2, +5, +4, +3 |
| Main 4 | B7 | C5 e, B4 e, A4 q, F♯4 q, D♯4 q | −2, −1, −2, −3, −3 |
| **Undertow** · second 1, 5/4 | Em7 | B4 dq, A4 e, G4 q, F4 q, E4 q | start, −2, −2, −2, −1 |
| Second 2 | Fmaj7 | C5 h, B4 q, A4 q, E4 q | +8, −1, −2, −5 |
| Second 3 | B diminished | D5 q, C5 q, B4 q, F4 h | +10, −2, −1, −6 |
| Second 4 | B7 | F♯4 q, A4 q, G4 q, F♯4 q, D♯4 q | +1, +3, −2, −1, −3 |
| **Frost Signal** · motif 1, 7/8 | Em | E4 q, B4 q, F4 dq | start, +7, −6 |
| Motif 2 | Fmaj7 | E4 q, B4 q, F4 e, E4 q | −1, +7, −6, −1 |

The three hooks have different shapes. Listen for the **third and two steps up** in Crown, the **long descent and semitone sigh** in Undertow and the **fifth up, tritone down** in Frost. The F against Em7 falls to E, the diminished fifth B–F opens to B–F♯, and C above B7 falls to B. At each build's end keep D♯ exposed until E arrives on the next downbeat. The last reprise resolves the opening F over tonic harmony.

### Form and energy over time

Twelve captured letters A–L, once, End Stop. Root E3 (52), 12-TET A440, seed 5203. All Tracker, 1×, Cut exits with short smoothing, shared Hall. Energy is a listening target from 1 to 10 combining density, register and dynamics. LUFS-I goals are per scene with one fixed master.

| Section · scene and global bars | Start | Row | Meter · quarter BPM | Lead and arrangement | Energy | LUFS-I |
|---|---|---|---|---|---:|---:|
| Intro · A Frost line 1–8 | 0:00.000 | 00 | 7/8 2+2+3 · 112 | Glass Clean pair, quiet hat ticks | 2→3 | −16 |
| Verse 1 · B Fault 9–16 | 0:15.000 | 01 | 5/4 3+2 · 150 | Clean descent, picked bass, broken kick and swung ride | 4→5 | −12 |
| Pre-chorus build · C Flint 17–24 | 0:31.000 | 02 | 4/4 · 150→180 | Rising strings above muted low guitars, roll and swell | 5→7 | −9.5 |
| Chorus · D Teeth 25–40 | 0:42.169 | 03 | 4/4 · 220 | Full guitar theme, contrary strings, alternating blast | 8 | −8 |
| Chorus extension · E Arch 41–56 | 0:59.623 | 04 | 4/4 · 220 | New bass harmony, choir joins the hook over double kick | 9 | −8 |
| Verse 2 · F Tilt 57–64 | 1:17.078 | 05 | 5/4 2+3 · 132 | Slower dry guitar pair, ghosts and a displaced bell accent | 5→4 | −12 |
| Bridge / break · G Vault 65–76 | 1:35.260 | 06 | 6/8 3+3 · 90 | Choir stretches Crown above organ and pipe, no kit | 2 | −17 |
| Long build I · H Procession 77–84 | 1:59.260 | 07 | 6/8 3+3 · 90→144 | Bowed lead takes the choir line, timpani enter | 3→5 | −11 |
| Long build II · I Black ice 85–92 | 2:10.530 | 08 | 7/8 2+2+3 · 168 | Frost returns over E pedal, driven pair and hats | 5→6 | −11 |
| Long build III · J Ascent 93–116 | 2:20.530 | 09→0A | 4/4 · 168→208 | Low A, rising strings, choir above rolls, final breath | 6→9→brief gap | −8 |
| Climax · K Crown 117–132 | 2:48.734 | 0B | 4/4 · 228 | Complete Crown with high choir, brass, strings and blast | 10 | −7.6 |
| Outro reprise · L Remnant 133–140 | 3:05.576 | 0C | 6/8 3+3 · 90 | Frost in choir and pipe, organ closes on Em | 3→1 | −15 |

C, H and J ramp over four **incoming** bars. All other changes are immediate. Following [arrangement.c](../../src/engine/arrangement.c) with six ticks per sixteenth, integer BPM rounded per tick, 120,000 tempo units per tick and carried frame overshoot gives **140 bars, 9,675,643 frames, 3:21.576 of music**. Add 192,000 frames including the usual last 200 ms fade for **3:25.576 whole**. Time-weighted ungated energy of the goals is about −10.17 LUFS. Confirm starts, carries and loudness gates on the future render.

### Lead sheet for every section

One chord per bar. Repeat the indicated cycle to fill the letter. For an exact return, the named theme above supplies the full rhythm. Slashes below denote a pedal bass. For [SONG → Chords](../../src/engine/harmony.c) enter the upper chord and write pedals, passing tones and extensions in the lanes. Use the eight available qualities, including DIMINISHED for B diminished and DOM7 for B7. Turn Phrase Lock off, Follow Scale for literal notes, roles, automatic harmony and arps off. T4 alone uses Follow Chord in B/F with roots already written.

| Scene | Progression and cycles | Lead sketch, change and answer |
|---|---|---|
| A | Em – Fmaj7 ×4 | T5/6 play Frost, E4 B4 F4 / E4 B4 F4 E4. Let the top note ring over the moving low pair. |
| B | Em7 – Fmaj7 – B diminished – B7 ×2 | Undertow on T5/6, B4 A4 G4 F4 E4 / C5 B4 A4 E4 / D5 C5 B4 F4 / F♯4 A4 G4 F♯4 D♯4. Leave the long F bare against B. |
| C | Am – B diminished/A – C/A – B7 ×2 | T7 in quarters, E4 G4 A4 E4 / F4 A4 B4 F4 / G4 B4 C5 G4 / F♯4 A4 F♯4 D♯4. The opening third of Crown rises in sequence. Double the upper line in choir an octave higher on the second pass. |
| D | Em – C – G – B7 ×4 | Crown in full, E4 G4 A4 B4 A4 / C5 B4 G4 E4 / D4 G4 B4 D5 / C5 B4 A4 F♯4 D♯4. Under the climb T7 descends in halves, B3 G3 / G3 E3 / D4 B3 / A3 F♯3. |
| E | Em – Am7 – Em7 – B7 ×4 | Same E4 G4 A4 B4 opening and complete four bars. Keep C and G upper structures against new A and E bass notes. T8 sings the guitar pitches in their written long values, T7 keeps the lower answer. |
| F | Em7 – Fmaj7 – B diminished – B7 ×2 | B4 A4 G4 F4 E4 returns. Keep all four Undertow bars, move the group accent from beat four to beat three and let the darker right pick expose G4. |
| G | Em – C – G – B7 ×3 | T8 choir, E4 h G4 q / A4 q B4 h / A4 h G4 q / F♯4 dq D♯4 dq. The first four Crown notes double in duration across two 6/8 bars. B over C delays the descent. |
| H | Em – C – G – B7 ×2 | T8 strings inherit E4 G4 / A4 B4 / A4 G4 / F♯4 D♯4 in G's rhythm. Kettle answers the second group under the held B. |
| I | Em – Fmaj7/E ×4 | E4 B4 F4 / E4 B4 F4 E4, Frost on tighter guitars. The new pedal denies the second chord a change of bass. |
| J | Am – B diminished/A – C/A – B7 ×6 | Repeat C's quarter sequence. At J9 T8 answers E5 G5 A5 E5 / F5 A5 B5 F5 / G5 B5 C6 G5 / F♯5 A5 F♯5 D♯5 above T7. Leave the last D♯ ringing alone above the lower voices as the kit cuts. |
| K | Em – C – G – B7 ×4 | Both guitars play **every note of Crown**, E4 through D♯4 as in D. T8 takes all four bars an octave up in choir, brass punctuates the roots, strings sing D's descending answer. In passes two and three the opening leap of Frost rises against Crown. The last D♯ resolves to L's E. |
| L | Em – Fmaj7 – B7 – Em ×2 | T8 restates Frost in six, E4 q B4 q F4 q / E4 q B4 q F4 e E4 e / F♯4 dq D♯4 dq / E4 dh. Pipe shadows the opening leap. Let the last E decay into Hall. |

### Two builds and their landings

**C → D, 0:31–0:42.169.** Start with quarters on the kick, snare backbeats and closed eighths. The four-bar BPM Ramp adds 30 BPM. Hold A under three rising string shapes, then turn to B7. On bar 5 add paired feet, choir and more open hats. Bar 7 tightens to sixteenths on the hands. In bar 8 finish the roll with RTR 03 and let alternating crash taps swell up to a short cut. D lands at 220 with E1 replacing B1, D♯4 rising to E4, a full crash, alternating kick/snare and the first unbroken high guitar statement. E widens the harmony before the sudden drop to F.

**H → I → J → K, 1:59.260–2:48.734.** Add kettle strikes then rolls to G's choir melody, now bowed over the organ. Open the pulse from 90 to 144, change to seven at 168 and transfer the beat to hats, E1 and the guitar pair. At J switch to four, ramp to 208, start the A pedal sequence with paired kicks. At **J9, 2:30.272**, add the octave choir and alternating blast. At **J17, 2:39.503**, row 0A brings constant sixteenths, ride and a brief darkening, then opens the filter over eight bars. End with a rising cymbal roll and X2 snare, leaving the last quarter free of drums and low guitars. At K hit **228**, crash, E1, both treble guitars and the full choir octave together. Let the brass answer after the crash. The open filter and return from D♯ to E supply the release without a master gain jump.

For J's shared FX pass write neutral at step 0, then sweep −38, −30, −22, −14, −7, 0 at 256, 280, 304, 328, 352, 376. [bus.c](../../src/engine/bus.c) uses negative sweep for low-pass. The scene step restarts at entry and only J exceeds 256 steps. Keep scene shifts zero and compare to a neutral render. Verify the bar-17 colour change leaves the upper line audible.

### Rows, chains and phrase contents

Hex IDs, decimal counts. Dots are empty. T1 feet, T2 hands/kettle, T3 hats and cymbals, T4 picked bass, T5/6 left/right guitars, T7 strings or organ/pipe, T8 choir, bowed lead or choir/brass. As in [song.c](../../src/engine/song.c), count **16-step links**. Eight bars of seven use 112 steps or seven links. Bar starts in A are 0, 14, 28, 42, 56, 70, 84 and 98. Four bars of five take five links, four of six take three. Split continuous parts at 16-step boundaries without restarting the bar or retriggering held notes.

| Row | Scene | Slots | T1 | T2 | T3 | T4 | T5 | T6 | T7 | T8 |
|---|---|---:|---|---|---|---|---|---|---|---|
| 00 | A | 7 | . | . | 20 | . | 40 | 50 | . | . |
| 01 | B | 10 | 00 | 10 | 21 | 30 | 41 | 51 | . | . |
| 02 | C | 8 | 01 | 11 | 22 | 31 | 42 | 52 | 60 | 70 |
| 03 | D | 16 | 02 | 12 | 23 | 32 | 43 | 53 | 61 | . |
| 04 | E | 16 | 03 | 13 | 24 | 33 | 43 | 53 | 61 | 71 |
| 05 | F | 10 | 00 | 10 | 21 | 30 | 41 | 51 | . | . |
| 06 | G | 9 | . | . | . | . | . | . | 62 | 72 |
| 07 | H | 6 | . | 14 | . | . | . | . | 63 | 73 |
| 08 | I | 7 | . | . | 20 | 34 | 40 | 50 | . | . |
| 09 | J 1–16 | 16 | 04 | 15 | 25 | 35 | 44 | 54 | 64 | 74 |
| 0A | J 17–24 | 8 | 05 | 16 | 26 | 31 | 42 | 52 | 60 | 75 |
| 0B | K | 16 | 03 | 13 | 27 | 32 | 43 | 53 | 66 | 76 |
| 0C | L | 6 | . | . | . | . | . | . | 65 | 77 |

**Complete link key.** Each space starts the next chain in the range. Each character is one phrase suffix. Normally prefix it with the track decade, so chain 43 starts 47 48 49 4A. Three exceptions use spare locations in the shared 128-phrase bank. For chain **41** prefix with **0**, for **51** prefix with **3**, and for **71** replace each `0123` with **4C 4D 5C 5D**. The order column still selects the track. Chain numbers and phrase numbers are separate.

| Track | Chains | Phrase suffix strings in chain order |
|---|---|---|
| T1 | 00–05 | `0123401234 55556669 7777777777777777 8888888988888889 6666666677777777 88888889` |
| T2 | 10–16 | `0123401234 555555DF 7778777877787778 7779777977797779 ABCABC 5556555677787778 777877DE` |
| T3 | 20–27 | `5555555 0123401234 66667778 A9999999A9999999 BBBCBBBCBBBCBBBC 77777777A9999999 BBBCBBBE DBBBCBBBDBBBCBBC` |
| T4 | 30–35 | `0123401234 99989998 5678567856785678 5958595859585958 5555555 9998999899989998` |
| T5 | 40–44 | `0123456 ABCDEABCDE BBBEBBBE 789A789A789A789A BBBEBBBEBBBEBBBE` |
| T6 | 50–54 | `0123456 BCDEFBCDEF BBBEBBBE 789A789A789A789A BBBEBBBEBBBEBBBE` |
| T7 | 60–66 | `45674567 0123012301230123 89A89A89A 89A89A 4567456745674567 BCDBCD 0123E123E1230123` |
| T8 | 70–77 | `EEEEABCD 0123012301230123 456456456 456456 EEEEEEEEABCDABCD ABCDABCD 0123012301230123 789789` |

The 13 rows use 52 chains and 121 distinct phrase slots, including the blank. They span 135 links in time, or 2,160 sixteenths. Each written chain reaches its row length. Use a deliberate blank **7E** for waiting choir links. Populate all referenced instruments in the dry base and A. Enable all eight there and the written tracks in later scenes. Clearing ARRANGE gives a navigation exercise with shared sounds, meter and tempo. Use the arranged song for the musical lesson.

### How the phrases play

1. **Frost and Undertow.** A/I use 40–46 and 50–56. Lane 1 takes the lead sheet. Under it pick E3 G3 B3, then F3 A3 C4, on lanes 2–4, staggered by two sixteenths and held to bar end. In I shorten the backing's decay and increase the bite via the scene's mute. T3 25 ticks on even steps. B/F use **0A–0E and 3B–3F**, each five-link run covering four 20-step bars. Hold shells E3 G3 D4 / F3 A3 E4 / B2 D3 F3 / B2 A3 D♯4 behind Undertow. T4 30–34 plays E1 F1 B1 B1 in eighths. T1 00–04 plays steps 0, 7, 12, 18 per bar. T2 10–14 places rimshots on 4 and 12, ghosts on 9 and 17, descending toms in bar four's last two beats. T3 20–24 rides eighths, bell on 0, 8 and 12, soft taps on 5 and 15, splash at the turnaround. Set T3 Swing 14% on sixteenths, Timing 2 ms. Backbeat +20 moves emphasis from 12 in B to 8 in F.
2. **Pedals and hooks.** T4 35–39 play E1, C2, G1, B1, A1 respectively on even steps. In C/J the low A sits under Am, B diminished and C, changing to B1 for B7. T5/6 4B/5B pick A1 with E2 on the accents, three sixteenths on then one off per beat, GAT 03. 4E/5E move to B1 and F♯2, leaving beat four free. **47–4A and 57–5A** pick the four Crown bars at GAT 05. In 47 the E, G, A, B and A groups last 4, 2, 2, 4 and 4 attacks. Repeat the same subdivision rule through 4A. Left accents 78/64/70/62, right 73/66/68/60. No separate counter-riff on the right.
3. **Hands and feet.** T1 05 quarters, 06 pairs on 0/1, 4/5, 8/9, 12/13, 07 evens, 08 full sixteenths, 09 full except the last beat. Start at alternating 66/55. T2 15 backbeats at 04/0C, 16 adds lane 1 **RTR 03** at 0E. 17 on odds interlocks with 07. 18 ends that blast with **X2 Up** on lane 1 at 0E and 0F. 19 hands the last beat to descending toms on lanes 2–4. 1D rolls in sixteenths with rising levels. 1F continues that roll through 0E with RTR 03 on the last strike, then leaves 0F clear. 1E uses X2 Up through 0B and rests. H uses 1A–1C twice, kettle E2/B2 on group starts, tightening to a roll in bar four. Keep hands at 50–64, ghosts 25–38, Velocity 3–6%, feet and roll Timing zero.
4. **Metal.** T3 26 shut eighths, 27 and 29 open at 06 and 0E, 2A adds crash on 00 to 29. In 2B put bell on lane 1 at 00 and 08, bow on lanes 2/3 between them. 2C adds china at 0C, 2D opens the ride with crash. In 28 and 2E alternate two separate unchoked crash lanes with overlapping decays and rising levels 22→64. In 28 use eighths then sixteenths through 0E, in 2E stop at 0B. Gate and damp the last tails for the breath. Ordinary hats 38–55, accents 60–72.
5. **Orchestra.** T7 60–63 sustain G3 B3 / C4 E4 / G3 B3 / D♯3 A3 under the moving half notes in D/E/K, merging coincident unisons where possible. In K5 and K9 substitute 6E for 60. Keep the Em backing and let the violas play E3 q, B3 q, F3 q, E3 q against the ascending guitars. The F resolves on beat four, one beat before the chord changes. Return to 60 at K13 for a final clear statement. 64–67 carry C/J's quarter line over A3 C4 E4 / B3 D4 F4 / C4 E4 G4 / B3 D♯4 A4. 68–6A voice G/H on Chapel, three-note inversions with quiet Jet flute in G. Set the flute patch gain to zero in H so the bow takes its place. 6B–6D voice L, adding the pipe an octave above the first two notes. T8 74–76 play the augmented line in Open ah for G, swapping that patch to Rosin for H. 77–79 play L's resolution. Release before the final bar line. 7A–7D sing the rising quarter line one octave above T7 in C/J. **4C 4D 5C 5D** sing Crown at pitch in E. **70–73** sing it an octave higher in K with Fanfare on beat two, E3 C3 G3 B2 respectively. Keep brass on its own lane. At J24 the diminished tension has given way to B7. Sustain the final D♯ in both octaves across the percussion gap.

**Scoped Vary lesson on a numbered copy.** Stop on D in ARRANGE. Select row 03, T5 in SEQUENCE, open CHAIN 43 and its first link, PHRASE 47. Select + Y → Only Here → A, then A previews Notes/Groove. Select compares, B discards, Keep then A accepts, Menu + Left undoes. [vary.c](../../src/engine/vary.c) searches the local decade. **45 and 4F** are the first free T5 chain and phrase. Check row 03 points to 45 with only its first link redirected to 4F. Later repeats, E/K's 43, T6 and the choir copies remain intact.

### Patches and first mix

Hex instruments, decimal controls. First-bounce volumes T1–T8 **82/72/58/74/70/67/54/50**. Match amp outputs at playing level. No optional pack.

| Track | Patch and placement | Starting treatment |
|---|---|---|
| T1 | 00 tight kick C4 centre | Dry, Sweep 54 and Length 10. |
| T2 | 08 Ash with Rimshot 45, 09 Ember, 0A kettle | Hall send 8, raise to 20 in H. |
| T3 | 10 Shut, 11 Open, 12 crash, 13 bow, 14 bell, 15 china, 16 splash | Seven pads. Hats group 1, swells free. Pan ±15, Hall 6. |
| T4 | 18 Palm bass, Pick Position 25, Brightness 58 | Centre, dry. B/F/I amp Off. Else audition Drive 18, Tight 30, Bass/Mid/Treble 54/56/42, Voicing 58, Presence 40, Closed, Output −6 dB. Check E1 before keeping grit. |
| T5 / T6 | 20 / 28 for exposed figures, 21 / 29 for Crown, 22 / 2A for pedals | Two performances, Pan −100/+100. A/B/F Glass Clean, I Tight Rhythm with lighter contact on the melody, C/J Low A Chug, D/E/K Cold Tremolo. Set the active pair as the scene's main patches. |
| T7 | 30 Violas, 31 Chapel, 32 Jet flute | Pan −10, Hall 22–35. Shorter attack in C/J. G/L organ volume 70, Rotary 0. Pipe half the organ level. |
| T8 | 38 Open ah (Rosin in H), 39 Fanfare | Pan +12, Hall 26–40. Choir volume 68 exposed. Brass velocities 45–58. |

**Dry double tracking.** Zero To Delay and To Reverb on both guitars throughout. Use separate phrases, velocity accents and string excitations. Move right Pick Position up three points and delay selected weak picks by one tick, keeping downbeats locked. For a separate B audition only, try the chorus-like spread of a slow 0.52 Hz pitch LFO on T6, amount 1. Check mono cancellation. Keep the song dry because `scene_depth` in [engine.h](../../src/engine/engine.h) cannot zero a shared nonzero route. The choir, organ and strings supply the depth.

## 5. One master

Aim **−10 LUFS-I** (−10.5 to −9.5), **≤−1 dBTP** everywhere, working margin −1.5 dBTP, LRA around 7–10 LU. The fast music should feel continuous, while the 6/8 suspension and sparse ending clear enough room for the next attack. Let the amp supply the rough edges. Avoid clipping the sum or forcing every kick through long gain recovery.

| Shared controls | Starting point and reason |
|---|---|
| Space and delay | Hall, Size 55, Pre-Delay 20 ms, Damping 64, Decay 46, Reverb Out 28. Delay Out 0, Feedback 0. Reserve Hall for the symphonic parts and light kit sends. Filter 0 outside J automation. |
| EQ and dynamics | Low 0 / Mid +2 / High −1 dB. Glue 0, Warmth 14. Pump and Duck off. Short recurring kicks should not pull down the choir on every sixteenth. |
| Compressor | On, Amount 9 (−9 dBFS), 2:1, attack 6 ms, release 65 ms, Auto off, Makeup 0. Aim 1–3 dB peak reduction on K. Adjust track density and individual velocities first. |
| Limiter | On as insurance, require zero reducing frames including release. Its 0.95 ceiling is about −0.45 dBFS and cannot guarantee true peak. Off still invokes the original soft clip. |

Compare [Slip Angle](../reports/TF-M48-REPORT.md) at −9.01 LUFS, 4.7 LU range and [Low Water](../reports/TF-M50-REPORT.md) at −11.86, 8.94 LU. Use the same playback setting through G and K. In windowed VIEW compare the left EQ bars when E's double pedal gives way to F's broken kick, the smoother G trace in SCOPE and the sharp vertical attacks in K's WATERFALL. SCOPE rescales. Use meters for level.

Render the reloaded score at 48 kHz stereo 24-bit whole plus eight stems, twice. Compare floats and exported PCM, log attacks by lane, repeats, peak occupancy, steals, per-part RMS/peak and matched mute differences. Require finite samples, dry peaks below unity, and signals from every intended part. Measure integrated stereo K-weighted 400 ms windows at 100 ms hop, −70 absolute and −10 relative gates. Track per-letter and continuous whole including release. Check 3 s short-term range, 4× 32-tap true peak across joins, compressor reduction and limiter samples per frame as in `tests/tutorial2.c`. Cross-check FFmpeg ebur128 true peak, inspect mono HP150 and T1/T4 35–90 vs 100–300 Hz, and repeat on representative scoped riff variations. No post-export gain.

## 6. Complete caption draft

Use `#tf-caption` after the order, decimal scene and one-based local bar. Line one gives the audible cue, line two its location. PLAY gives 3.6 seconds per line. Windowed VIEW shows both, fullscreen hides them. Allow at least 7.2 seconds before the next cue or scene.

```text
#tf-caption 0 1 Count seven under the guitar leap|SONG > Rhythm > A > Meter
#tf-caption 0 5 The last three pulses hang together|SONG > Rhythm > A > Groups
#tf-caption 1 1 Five beats now. The ride swings|SONG > Rhythm > A > T3 Swing
#tf-caption 1 5 F falls to E over Em7|SONG > Chords > A then watch NOW
#tf-caption 2 1 Low A stops short as the strings rise|T5 on SOUND > All Settings > Palm Mute
#tf-caption 3 1 Kick and snare take turns in a blast|SEQUENCE row 03 > T1 and T2
#tf-caption 3 9 The climbing guitar riff repeats|PHRASE 47 > Select + Y for Vary
#tf-caption 4 1 The same riff cuts through the choir|T5 on FX > AMP > Voicing
#tf-caption 4 9 A bright bell rings above the ride|PHRASE 2B > 00 > Select + X > Model
#tf-caption 5 1 Five again. The first group shrinks|SONG > Rhythm > A > Groups
#tf-caption 5 5 The bass follows the changing chords|T4 on TOOL > Follow > Chord
#tf-caption 6 1 Six pulses now. The drums fall away|SONG > Rhythm > A > Meter
#tf-caption 6 5 Choir stretches the guitar tune|SEQUENCE row 06 > T8 > CHAIN 72
#tf-caption 6 9 Organ notes leave a long tail|FX > Space > Reverb
#tf-caption 7 1 Low drums speed up under the strings|ARRANGE > H > BPM Ramp
#tf-caption 8 1 The opening leap returns with grit|T6 on FX > AMP > Drive
#tf-caption 9 1 Two snare hits share one step|PHRASE 16 > 0E > FX RTR > VALUE 03
#tf-caption 9 9 The second hit of each roll is louder|PHRASE 18 > 0E > Select + A > Ratchet
#tf-caption 9 17 The band goes dark then brightens|On FX find FX PASS for recorded moves
#tf-caption 10 1 The whole guitar tune soars again|SEQUENCE row 0B > T5 > CHAIN 43
#tf-caption 10 9 Brass answers under the high choir|SEQUENCE row 0B > T8 > CHAIN 76
#tf-caption 11 1 The opening leap now fits in six|SEQUENCE row 0C > T8 > CHAIN 77
#tf-caption 11 5 The choir comes home to E|PHRASE 79 on T8 holds the last E
```

**Code and score check at f9d721e.** The [planning check](../../build/m52/verify.py) checks links, chain lengths, row timing, ASCII line lengths and card spacing. The revised set has 23 cards, maximum 38 characters per line, minimum 7.5 seconds per card. Recheck each screen against the audio after the song exists.

| Cards | Checked path and musical cue |
|---|---|
| A, B, F, G1, H | [draw.c](../../src/ui/draw.c) 890–955, 2217, 3566 and 3676 and [rhythm.c](../../src/engine/rhythm.c) 5–24 show FOLLOW, CHORD, NOW, CHORDS, RHYTHM, BPM RAMP, METER, GROUPS and SWING. Use L/R in Rhythm for T3. At B5 the displayed Em7 is the backing. The F is lane 1 on 0A/3B. A on a chord opens degree and quality. F changes the accent to 2+3. |
| D, G5, K, L | Row 03 uses 07 against 17, then 18 at turnarounds. D9 starts 47 again. [editor.c](../../src/ui/editor.c) 2423–2456 and 2969–2972 and [draw.c](../../src/ui/draw.c) 4036–4057 confirm Select + Y and Only Here on a linked phrase. K uses the same chain with 76 above it. The last E in L starts at step 04 in 79 (bar four starts 36 steps into each three-link run). |
| E9, J1/J9 | [editor.c](../../src/ui/editor.c) 3170–3182 opens step sound with Select + X and rules with Select + A. Use lane 1. [draw.c](../../src/ui/draw.c) 22–34, 268–323, 2175–2188 and 4172 show MODEL, FX, VALUE, RTR, RATCHET and VELOCITY RAMP. 2B starts E9. J4/J8 end in 16, J12/J16 in 18. At 0E compare RTR 03 with Ratchet X2 and Velocity Ramp Up. |
| G9, J17 | [draw.c](../../src/ui/draw.c) 1416–1451 and 1527 show SPACE, REVERB and FX PASS. The latter is a move count. Hold X on compact FX to see performance. Select + Down replaces the pass, so practise on a copy. |
| **Conditional** C, E1, E9, I | All Settings and Model exist. **Palm Mute, FX → AMP, its Voicing and Drive, and the Ride Bell choice are proposed.** Select T5 or T6 first for the guitar cards and T3 for the bell. C's T5 main patch must be 22. Check these names against M52a before shipping, including small screens. |

## 7. Milestones and evidence after approval

**M52a · instruments and listening gate.** Freeze the actual base and record native budgets. Start with the short kick, plate family, choke and rimshot. Compare against §1 at equal level. Then audition palm damping and the insert with the same phrases. Provide before/after WAV pairs, stems, measurements, patch settings, optional bypasses, UI captures and a Brick benchmark for the orchestrator. Prioritize mono kick definition, snare fatigue, sparkling ride vs splash, a tight A1 and D2 under palm contact, and whether Cold Tremolo stays distinct over strings at both Voicing extremes. Stop for owner listening before scoring. Defer Beater, samples, a new kind and vocal texture unless listening changes the decision.

**M52b · song and guide.** After that gate, generate `app/songs/tutorial3.tfly` from a deterministic `tools/tutorial3.c` using the shared writer and comment sound key. Keep DEMO startup, autosave, both older tutorials and save slots 01–16. Add load-only **Menu → Load Song → TUTORIAL 3**, A twice, Start. Use ID 19 after TUTORIAL 2, before DIALOGUE. Update file labels, paths, Vary title and original lookup, long SEQUENCE label and tight WATERFALL title, package lists and navigation tests. Check Right three times from 16 and Left seven from DEMO. Update instructions for the earlier tutorials. Add the row diagram, copy procedure, listening exercises, amp A/B, Vary edit, caption paths and actual mix comparison to [the walkthrough](../TUTORIAL.md) and README.

- Regenerate under build and compare bytes. Test load/save/load, caption text, bar starts and expiry, REC, help, busy messages, selected-letter preview, captions off and fullscreen. Verify all rows including 0A, 135 slots, 140 musical bars, actual first frames, local meter accents, FX automation isolation, chord following, individual hits, tails and the Only Here copy. Check the unarranged grid separately. Confirm no pack requirement.
- Profile D/E under fast retriggers, G's sustained voices, H/J tempo ramps, J17's automation, and K's full band. First reduce simultaneous plate tails and redundant keyboard unisons. Preserve the riff, blast timing and meter. The 210-second tutorial budget buffer currently fits by a narrow margin. Assert completion and size from the final duration. Measure with and without VIEW plus REC/monitor. Benchmark an edited copy with forced fade separately.
- For each implementation pass compare all previous shipped songs, demo, both fixtures and generated BRICKSYNTH 1–8 including canonical resaves, whole masters with tails, dry stems and split-block playback byte for byte on the same host. Preserve old Vary recipes, rejection tests and goldens. Check new-tag fallback on the old build. Run `make test`, `make sanitize`, `make ui-test`, levels with and without the optional bank, both release builds (`./build.sh` and `./build.sh desktop`), package checks, and capture PNGs for new screens in NORMAL, SMALL and square. Zero warnings, AArch64 glibc ≤2.31, no new shared libraries. GPL-3.0-or-later SPDX, C11, fakes/pipes only. Leave protected platform, launcher, capture, mappings and proto alone. Separate implementation reports should include file changes, compatibility, performance deltas, test evidence and open device checks.

## 8. Owner questions

| Decision for review | Recommended first audition |
|---|---|
| Does Crown earn its full return at K, and should the verse stay as melodic as the chorus? | Keep Undertow exposed twice, hear Crown first on guitars in D, in choir at E and stretched in G, then reserve octave choir plus brass for K. |
| Do the two climbs have enough contrast? | Keep C short and direct. Give G all 24 seconds of quiet before the longer H–J acceleration and the quarter-note breath into K. End with Frost resolving to E. |
| Is the right tonal balance a thin lead and a more mid-forward low A? | Compare the four paired presets, both cabs and the Tight extremes at matched level. Listen for separated A1 attacks and a clearly singable high line. Keep the track insert and both oversampled stages pending Brick results. |
| How dry should the clean verse be? | Start with two dry takes throughout. Audition the optional chorused pair separately against B. Leave ambience to the orchestra. |
| Does the short kick need a harder beater, and do synthesized plates fit? | Compare [k240](../../build/m52/k240.wav) and [band](../../build/m52/band.wav) before M52a. Then judge cymbals and rimshot against the new low pair. Defer samples, Beater and the [high cry](../../build/m52/wail.wav). |
| Approve the split and listening gate? | Review M52a tones, compatibility and costs before authoring M52b. |

**Stop for owner review.** This revision changes the plan only. No song file, new DSP, presets, UI, song-format changes or new audio were produced. Device performance, listening, implementation tests and release builds remain open.
