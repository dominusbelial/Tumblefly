#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Invent a small space battle in the format of an exported match.

    fake_battle.py FOLDER [--seed 74] [--seconds 60]

Nothing in it was ever played: every place, ship and shot comes from the seed.
The example song and the tests are made from it, so no real match is needed.
cuts.txt in the folder covers the whole of it. The story: two scouts meet, a
first skirmish, a breath, then a siege that ends with the loss of a station,
and the winners leave through the gate.
"""
import argparse, gzip, json, math, os, random

# Start, end (parts of the whole), fighters in action, missiles and blasts for each second.
ACTS = [(.03, .13, 2, .25, .1), (.13, .33, 5, .6, .35), (.38, .43, 1, 0, .0),
        (.43, .60, 6, .8, .45), (.60, .83, 9, 1.1, .8), (.90, .95, 1, 0, .1)]
STATION = [900.0, 0.0, -500.0]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("folder")
    p.add_argument("--seed", type=int, default=74)
    p.add_argument("--seconds", type=float, default=60)
    a = p.parse_args()
    if not 5 <= a.seconds <= 1000: p.error("--seconds runs from 5 to 1000")
    r = random.Random(a.seed)
    total = a.seconds * 1000
    pick = lambda lo, hi: lo + (hi - lo) * r.random()
    spot = lambda reach: [round(pick(-reach, reach), 2), round(pick(-.3, .3) * reach, 2), round(pick(-reach, reach), 2)]
    shots, missiles, blasts, events = [], [], [], []
    number = 100

    def event(ms, kind, strength, at):
        events.append({"timeMs": int(ms), "sector": 0, "kind": kind, "strength": strength, "position": at, "side": 0, "id": 1})

    def blast(ms, size, at, kind):
        blasts.append({"timeMs": int(ms), "sector": 0, "position": at, "size": size, "shockRadius": 2*size,
                       "kind": kind, "blewUp": kind, "id": len(blasts) + 1, "type": 1})

    for n, (start, end, ships, rockets, booms) in enumerate(ACTS):
        start *= total; end *= total
        siege = n == 4
        for ship in range(ships):
            number += 1
            at = spot(1800)
            ms = start + pick(0, 900)
            while ms < end:
                # A pilot fires in short bursts and drifts between them.
                for _ in range(int(pick(3, 11))):
                    hit = r.random() < .3
                    target = [round(STATION[i] + pick(-200, 200), 2) for i in range(3)] if siege and ship % 2 else spot(1500)
                    shots.append({"startMs": int(ms), "sector": 0, "shooter": number, "shooterKind": "ship", "side": ship % 2,
                                  "type": 1, "position": [round(x, 2) for x in at], "velocity": [0, 0, -1000], "life": .5,
                                  "endMs": int(ms + pick(80, 500)), "ended": "hit" if hit else "ran out", "endPosition": target})
                    ms += pick(70, 130)
                ms += pick(350, 1700)
                at = [x + y / 5 for x, y in zip(at, spot(1800))]
        for i in range(int((end - start) / 1000 * rockets)):
            ms = pick(start, end)
            at, to = spot(2200), spot(1300)
            stop = ms + pick(700, 2600)
            at_station = siege and i % 3 == 0
            if at_station: to = [x + pick(-150, 150) for x in STATION]
            hit = r.random() < .8
            missiles.append({"id": len(missiles) + 1, "launcher": 101, "target": 7 if at_station else 102, "type": 1,
                             "targetType": "station" if at_station else "ship", "sector": 0, "side": 0, "startMs": int(ms),
                             "endMs": int(stop), "ended": "hit" if hit else "expired", "start": at, "end": to})
            if hit:
                event(stop, "missile hit", .6, to)
                blast(stop, 1, to, "missile")
        for i in range(int((end - start) / 1000 * booms)):
            big = r.random()
            blast(pick(start, end), 80 if big > .86 else 40 if big > .45 else 22, spot(1500), "ship")
    end = .855 * total
    for ms, size in ((end - 2300, 40), (end - 1100, 50), (end, 400)): blast(ms, size, STATION, "station")
    event(end, "station destroyed", 1.0, STATION)
    for i in range(4): event(.93 * total + i * 600, "sector change", .3, [-2500.0, 100.0, 300.0])
    os.makedirs(a.folder, exist_ok=True)

    def table(name, data, key):
        # No time stamp inside, so that one seed always gives the same bytes.
        with open(os.path.join(a.folder, name), "wb") as raw, gzip.GzipFile("", "wb", mtime=0, fileobj=raw) as f:
            for x in sorted(data, key=lambda x: x[key]): f.write((json.dumps(x) + "\n").encode())

    table("shots.ndjson.gz", shots, "startMs")
    table("missiles.ndjson.gz", missiles, "startMs")
    table("explosions.ndjson.gz", blasts, "timeMs")
    battle = {"format": "allegiance-battle-export", "version": 1, "map": "Invented", "times": {"from": 0, "to": a.seconds,
              "duration": a.seconds}, "sectors": [{"id": 0, "name": "Proving Ground", "asteroids": [], "alephs": [],
              "stations": [{"id": 7, "side": 1, "position": STATION, "radius": 300}]}]}
    for name, data in (("battle.json", battle), ("events.json", {"events": sorted(events, key=lambda x: x["timeMs"])})):
        with open(os.path.join(a.folder, name), "w", encoding="utf-8") as f: json.dump(data, f)
    with open(os.path.join(a.folder, "cuts.txt"), "w", encoding="utf-8") as f:
        f.write(f"song second 0 to {a.seconds:g} = match second 0 to {a.seconds:g}, sector Proving Ground, "
                "listener at 0 300 2600 looking at 0 0 0\n")


if __name__ == "__main__":
    main()
