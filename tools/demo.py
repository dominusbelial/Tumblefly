# SPDX-License-Identifier: GPL-3.0-or-later
"""Regenerate the original 'Night Relay' demo and percussion from the project root."""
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

song = ["""BRICKSYNTH 1
# Night Relay
mix 124 80 66 72 90
inst 0 3 95 0 3 125 48 80 820 26 50 2 25 0
inst 1 1 43 -32 3 90 12 60 3400 18 28 2 25 0
inst 2 5 63 25 2 230 12 240 6400 20 50 3 14 0
inst 3 6 100 0 0 0 100 0 9500 0 50 2 25 0
inst 4 6 84 0 0 0 100 0 14000 12 50 2 25 1
inst 5 4 25 20 1 36 0 30 15500 10 50 2 25 0
inst 6 2 44 -21 12 140 16 120 1600 40 50 2 25 0
inst 7 0 82 36 5 180 20 180 5000 0 50 2 25 0"""]
for track in range(4):
    song.append(f"order 0 {track} {track}")
    for bar in range(8):
        song.append(f"chain {track} {bar} {8*track+bar}")


def step(track, i, note, inst, vol=90, fx=0, value=0):
    song.append(f"step {8*track+bar} {i} {note} {inst} {vol} {fx} {value}")


for bar in range(8):
    root, third = [(38, 3), (34, 4), (41, 4), (36, 4)][bar % 4]
    for i, pitch in [(0, 0), (3, 12), (6, 7), (8, 0), (11, 12), (14, 7)]:
        step(0, i, root+pitch, 0, 95 if not pitch else 76, 5, 3 if pitch else 5)
    for i in [2, 6, 10, 13]:
        step(1, i, root+24, 1 if bar < 4 else 6, 78, 1, third*16+7)
    melody = [[74, 77, 81, 79, 77], [74, 72, 70, 74, 77],
              [72, 69, 72, 77, 81], [79, 76, 74, 72, 69]][bar % 4]
    for i, note in zip([0, 3, 7, 10, 14], melody):
        step(2, i, note, 7 if bar >= 4 and i in (3, 10) else 2,
             76 if i == 3 else 92, 2 if i == 14 else 0, 251 if i == 14 else 0)
    for i in range(0, 16, 2):
        inst = 4 if i in (4, 12) else 3 if i % 8 == 0 or i == 6 else 5
        step(3, i, 60, inst, 95 if inst == 3 else 82)
    if bar % 4 == 3:
        step(3, 15, 63, 4, 54, 4, 3)

with open("app/songs/demo.bsong", "w", encoding="ascii") as out:
    out.write("\n".join(song)+"\nend\n")
