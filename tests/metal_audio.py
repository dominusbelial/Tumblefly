# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the listening pack and measure the two feet on the sixteenth grid."""
from array import array
import csv
import hashlib
import math
from pathlib import Path
import statistics
import sys
import wave

folder = Path("build/m52a")
with (folder / "probes.tsv").open() as file:
    takes = {r["name"]: r for r in csv.DictReader(file, delimiter="\t")}
stems = {f"{name}-T{track}": row for name, row in takes.items()
         if name.startswith(("band-", "blast-")) and not name.endswith("-mono150")
         for track in range(1, 9 if name.startswith("band-") else 4)}
assert len(takes) == 107 and len(stems) == 28


def db(samples):
    return 10 * math.log10(max(1e-12, sum(x*x for x in samples) / len(samples)))


def contrast(name, samples):
    speed = int(name.split("-")[2])
    count = 64 if name.startswith("blast") else 32
    edges = [math.ceil(i * 720000 / speed) for i in range(count + 1)]
    # Compare the first and last 8 ms of each hit. For the edge, use
    # 0-4 ms vs 16-20 ms through a 2.5 kHz high-pass.
    g = math.tan(math.pi * 2500 / 48000)
    high = []
    prev = hp = 0
    for x in samples[:edges[-1]]:
        hp = (x - prev + (1-g)*hp) / (1+g)
        prev = x
        high.append(hp)
    gap = statistics.median(db(samples[i:i+384]) - db(samples[j-384:j])
                            for i, j in zip(edges, edges[1:]))
    edge = statistics.median(db(high[i:i+192]) - db(high[i+768:i+960]) for i in edges[:-1])
    print(f"{name} gap {gap:.2f} dB, attack {edge:.2f} dB")


with (folder / "waves.sha256").open("w") as hashes:
    for name, row in sorted({**takes, **stems}.items()):
        path = folder / (name + ".wav")
        with wave.open(str(path)) as f:
            assert (f.getnchannels(), f.getframerate(), f.getsampwidth()) == (2, 48000, 2)
            assert f.getnframes() == int(row["frames"])
            data = array("h", f.readframes(f.getnframes()))
            if sys.byteorder != "little":
                data.byteswap()
            assert len(data) == f.getnframes()*2 and min(data) < 0 < max(data)
        if name.startswith("kick-") or (name.startswith("blast-") and name.endswith("-T1")):
            assert int(row["starts"]) == (32 if name.startswith("kick-") else 134)
            contrast(name, data[::2])
        print(hashlib.sha256(path.read_bytes()).hexdigest(), path.name, sep="  ", file=hashes)
print(len(takes) + len(stems), "WAVs valid")
