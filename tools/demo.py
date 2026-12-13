# SPDX-License-Identifier: GPL-3.0-or-later
"""Regenerate the original 'Prism Drift' demo and percussion from the project root."""
import math
import random
import struct
import wave

rng = random.Random(41)
rate = 24000
for slot, length in enumerate([0.29, 0.15]):
    channels = slot + 1
    with wave.open(f"app/samples/{slot:02X}.wav", "wb") as wav:
        wav.setparams((channels, 2, rate, 0, "NONE", ""))
        pcm = bytearray()
        for frame in range(int(rate * length)):
            t = frame / rate
            kick = math.sin(math.tau * (51*t + 3.1*(1-math.exp(-70*t))))
            for ch in range(channels):
                snap = rng.uniform(-1, 1)*0.67 + 0.3*math.sin(math.tau*192*t)
                x = kick*math.exp(-15*t) if slot == 0 else snap*math.exp(-28*t)
                pcm.extend(struct.pack("<h", round(31400*x)))
        wav.writeframes(pcm)

song = ["""BRICKSYNTH 3
# Prism Drift
mix 112 76 58 96 72
key 50 3 7321
bus 1 40 54 35 60 34 0
send 0 28 25
send 1 36 42
send 2 0 9
send 3 13 27
export 0 8 15740 0 0 0 105 119
move 28 0 4 0 0 0
move 30 0 0 0 0 0
move 60 3 0 0 0 0
move 64 0 0 0 0 0
move 122 0 0 -42 0 0
move 126 0 0 0 0 0
source 0 2 0 0 6 6 900 1 70 100 2 0 31 14 1 2 88 1 1
source 1 1 1 0 7 8 1050 4 105 87 3 2 28 5 2 2 100 1 0
source 2 0 2 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0
source 3 0 5 1 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0
lfo 0 0 20 48
lfo 1 1 13 0
mod 0 3 3 0 43
mod 1 0 1 7 18
mod 2 1 1 3 53
mod 3 4 0 1 16
mod 4 1 0 12 12
inst 0 2 46 0 9 150 32 235 940 36 50 2 25 0
inst 1 5 58 0 3 200 33 815 6300 16 50 3 15 0
inst 2 6 100 0 0 0 100 0 9500 0 50 2 25 0
inst 3 6 94 0 0 0 100 0 14000 12 50 2 25 1
inst 4 4 30 24 1 38 0 30 15500 10 50 2 25 0
inst 5 1 34 -14 42 320 43 310 820 28 32 2 25 0
inst 6 3 88 6 12 260 63 290 1800 24 50 2 25 0"""]
for track in range(2):
    song.append(f"order 0 {track+2} {track}")
    for bar in range(8):
        song.append(f"chain {track} {bar} {8*track+bar}")

# Dm9, G6, Cmaj7, Am7. The upper voices answer in syncopation.
changes = [(38, 53, 60, 64), (43, 55, 59, 64), (36, 52, 59, 67), (45, 55, 60, 64)]
for bar in range(8):
    for i in range(0, 16, 2):
        inst = 3 if i in (4, 12) else 2 if i in (0, 8, 10 if bar % 2 else 6) else 4
        song.append(f"step {bar} {i} 60 {inst} {99 if inst == 2 else 78} 0 0")
    if bar % 4 == 3:
        song.append(f"step {bar} 15 63 3 56 4 3")
    bass, *chord = changes[bar % 4]
    song.append(f"step {8+bar} 0 {bass} 6 96 7 84")
    for i, gate in [(0, 32), (7, 15), (11 if bar % 2 else 12, 19)]:
        for lane, note in enumerate(chord, 1):
            if bar >= 4 and lane == 3:
                note += 12
            song.append(f"lane {8+bar} {i} {lane} {note} 5 {78 if i == 0 else 65} 7 {gate}")

with open("tests/fixtures/prism-drift.bsong", "w", encoding="ascii") as out:
    out.write("\n".join(song)+"\nend\n")
