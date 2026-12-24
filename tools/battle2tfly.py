#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Turn a recorded match into the event list of Tumblefly's BATTLE source.

    battle2tfly.py EXPORT --cuts cuts.txt --into song.tfly -o trailer.tfly
    battle2tfly.py EXPORT --from 142 --to 202 -o list.txt

EXPORT is the folder with battle.json, events.json and the .ndjson.gz files.
Without --into the output holds only the records, which go into a song file
before its line "end". A cut list has one line for each shot of the film:

    song second 41.0 to 54.0 = match second 242.0 to 255.0, sector NAME,
        listener at 0 300 2500 looking at 0 0 0

(on one line). "moving to X Y Z looking at X Y Z" at the end of a line lets
the listener travel, and "listener path FILE" reads lines of
"match-second x y z look-x look-y look-z". # starts a comment.
Nothing that names a player, a ship or a place is written to the output.
"""
import argparse, bisect, gzip, json, math, os, re, sys

KINDS = ["shot burst", "missile launch", "missile hit", "small explosion", "middle explosion",
         "large explosion", "station hit", "station lost", "ship through gate"]
BURST, LAUNCH, HIT, SMALL, MIDDLE, LARGE, STATION_HIT, STATION_LOST, GATE = range(9)
MOST, LINE, LIMIT, LONGEST = 4096, 18, 65536, 0xfffff


def rows(folder, name):
    path = os.path.join(folder, name)
    if not os.path.exists(path):
        return
    with gzip.open(path, "rt", encoding="utf-8") as f:
        for line in f:
            if line.strip():
                yield json.loads(line)


def sub(a, b): return [a[i] - b[i] for i in range(3)]
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def size(a): return math.sqrt(dot(a, a))
def cross(a, b): return [a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]]
def blend(a, b, f): return [x + (y - x) * f for x, y in zip(a, b)]


class Cut:
    """One stretch of the match, where it lies in the song and who listens."""
    def __init__(self, song, match, sector, path):
        self.song, self.match, self.sector, self.path = song, match, sector, path

    def view(self, ms):
        p = self.path
        i = bisect.bisect_right([x[0] for x in p], ms)
        if i == 0: return p[0][1], p[0][2]
        if i == len(p): return p[-1][1], p[-1][2]
        f = (ms - p[i-1][0]) / (p[i][0] - p[i-1][0])
        return blend(p[i-1][1], p[i][1], f), blend(p[i-1][2], p[i][2], f)

    def time(self, ms):
        a, b = self.match
        c, d = self.song
        return c + (ms - a) * (d - c) / (b - a)


NUMBER = r"(-?\d+(?:\.\d+)?)"
POINT = r"\s+".join([NUMBER] * 3)
SHOT = re.compile(rf"song second {NUMBER} to {NUMBER}\s*=\s*match second {NUMBER} to {NUMBER}\s*,"
                  rf"\s*sector (.+?)\s*,\s*listener (.+)$", re.I)
PLACE = re.compile(rf"at {POINT} looking at {POINT}(?: moving to {POINT} looking at {POINT})?$", re.I)


def read_path(name):
    out = []
    with open(name, encoding="utf-8") as f:
        for line in f:
            line = line.split("#")[0].split()
            if not line: continue
            v = [float(x) for x in line]
            if len(v) != 7 or (out and v[0]*1000 <= out[-1][0]):
                raise SystemExit("listener path: seven numbers on each line, later seconds below earlier ones")
            out.append((v[0]*1000, v[1:4], v[4:7]))
    if not out: raise SystemExit("listener path: empty")
    return out


def read_cuts(name, sectors):
    cuts = []
    base = os.path.dirname(os.path.abspath(name))
    with open(name, encoding="utf-8") as f:
        for number, line in enumerate(f, 1):
            line = " ".join(line.split("#")[0].split())
            if not line: continue
            bad = f"cut list line {number}: "
            m = SHOT.match(line)
            if not m: raise SystemExit(bad + "expected 'song second A to B = match second C to D, sector NAME, "
                                       "listener at X Y Z looking at X Y Z'")
            a, b, c, d = (float(x) * 1000 for x in m.groups()[:4])
            if b <= a or d <= c or a < 0: raise SystemExit(bad + "the end must come after the start")
            name = m.group(5).lower()
            if name not in sectors: raise SystemExit(bad + "there is no such sector in this match")
            where = m.group(6)
            if where.lower().startswith("path "):
                path = read_path(os.path.join(base, where[5:].strip()))
            else:
                p = PLACE.match(where)
                if not p: raise SystemExit(bad + "expected 'listener at X Y Z looking at X Y Z' or 'listener path FILE'")
                v = [float(x) for x in p.groups() if x is not None]
                path = [(c, v[0:3], v[3:6])]
                if len(v) == 12: path.append((d, v[6:9], v[9:12]))
            for _, at, look in path:
                if size(sub(look, at)) < 1e-6: raise SystemExit(bad + "the listener looks at its own place")
            cuts.append(Cut((a, b), (c, d), sectors[name], path))
    if not cuts: raise SystemExit("cut list: empty")
    cuts.sort(key=lambda x: x.song)
    for a, b in zip(cuts, cuts[1:]):
        if b.song[0] < a.song[1]: raise SystemExit("cut list: two cuts share song seconds")
    return cuts


def between(x, lo, hi): return lo if x < lo else hi if x > hi else x


def placed(cut, ms, spot, near, far):
    """Left to right and near to far as the listener has them."""
    at, look = cut.view(ms)
    ahead, way = sub(look, at), sub(spot, at)
    right = cross(ahead, [0, 1, 0])
    if size(right) < 1e-6 * size(ahead): right = [1, 0, 0]
    unit = [x / size(right) for x in right]
    front = cross([0, 1, 0], unit)
    r, f = dot(way, unit), dot(way, front)
    flat = math.hypot(r, f)
    side = 64 if flat < 1e-6 else round(64 + 63 * r / flat)
    depth = round(127 * between(math.log(max(size(way), 1) / near) / math.log(far / near), 0, 1))
    return side, depth


def collect(folder, stations):
    """The musical events of the whole match: (ms, sector, kind, weight, place)."""
    out, seen = [], [0] * 9
    bursts, sieges = {}, {}
    def flush(burst, kind):
        start, sector, n, hits, spot = burst[0], burst[2], burst[3], burst[4], burst[5]
        weight = 34 + 13 * math.log2(1 + n) + (9 if hits else 0)
        out.append((start, sector, kind, min(weight + (18 if kind == STATION_HIT else 0), 118), [x / n for x in spot]))
    def join(table, key, ms, sector, spot, hit, kind, gap, longest):
        b = table.get(key)
        if b and (ms - b[1] > gap or ms - b[0] > longest or b[2] != sector):
            flush(b, kind)
            b = None
        if not b: b = table[key] = [ms, ms, sector, 0, 0, [0, 0, 0]]
        b[1] = ms; b[3] += 1; b[4] += hit
        for i in range(3): b[5][i] += spot[i]
    def station(sector, spot):
        for s in stations.get(sector, []):
            if size(sub(spot, s[1])) <= 1.15 * s[2]: return s[0]
        return None
    arrivals = []
    for s in sorted(rows(folder, "shots.ndjson.gz"), key=lambda x: x["startMs"]):
        seen[BURST] += 1
        hit = s["ended"] == "hit"
        join(bursts, s["shooter"], s["startMs"], s["sector"], s["position"], hit, BURST, 180, 420)
        if hit and s.get("endPosition"):
            target = station(s["sector"], s["endPosition"])
            if target is not None: arrivals.append((s["endMs"], s["sector"], target, s["endPosition"]))
    for m in rows(folder, "missiles.ndjson.gz"):
        seen[LAUNCH] += 1
        out.append((m["startMs"], m["sector"], LAUNCH, 72, m["start"]))
        if m["ended"] != "hit": continue
        if m.get("targetType") == "station" or station(m["sector"], m["end"]) is not None:
            for _ in range(4): arrivals.append((m["endMs"], m["sector"], m["target"], m["end"]))
        else:
            seen[HIT] += 1
            out.append((m["endMs"], m["sector"], HIT, 88, m["end"]))
    for ms, sector, target, spot in sorted(arrivals, key=lambda x: x[0]):
        seen[STATION_HIT] += 1
        join(sieges, target, ms, sector, spot, 1, STATION_HIT, 260, 600)
    for b in bursts.values(): flush(b, BURST)
    for b in sieges.values(): flush(b, STATION_HIT)
    # Missiles have their own kind. Blasts in the same tenth of a second and
    # the same neighbourhood are heard as one bigger blast.
    heap = []
    for x in sorted(rows(folder, "explosions.ndjson.gz"), key=lambda x: x["timeMs"]):
        if x["kind"] == "missile": continue
        big = float(x["size"])
        for h in heap[-6:]:
            if x["timeMs"] - h[0] <= 120 and h[1] == x["sector"] and size(sub(x["position"], h[3])) < 600:
                h[2] = math.hypot(h[2], big)
                break
        else: heap.append([x["timeMs"], x["sector"], big, x["position"]])
    for ms, sector, big, spot in heap:
        kind = SMALL if big < 30 else MIDDLE if big < 60 else LARGE
        seen[kind] += 1
        out.append((ms, sector, kind, between(54 + 11 * math.log2(big / 8), 60, 127), spot))
    with open(os.path.join(folder, "events.json"), encoding="utf-8") as f:
        for x in json.load(f)["events"]:
            kind = {"station destroyed": STATION_LOST, "station captured": STATION_LOST, "sector change": GATE}.get(x["kind"])
            if kind is None: continue
            seen[kind] += 1
            out.append((x["timeMs"], x["sector"], kind, 127 if x["kind"] == "station destroyed" else
                        108 if kind == STATION_LOST else 70, x["position"]))
    return sorted(out, key=lambda x: (x[0], x[2])), seen


def thin(events, most, space):
    """Strongest first. Any second holds at most `most` events of the kind."""
    times, kept = [], []
    for e in sorted(events, key=lambda x: (-x[2], x[0])):
        i = bisect.bisect_left(times, e[0])
        if i < len(times) and times[i] - e[0] < space or i and e[0] - times[i-1] < space: continue
        near = times[max(0, i-most):i] + [e[0]] + times[i:i+most]
        if any(near[j+most] - near[j] < 1000 for j in range(len(near) - most)): continue
        times.insert(i, e[0])
        kept.append(e)
    return kept


def around(events, sector, c, d):
    """Without a cut list: stand back from the middle of the fight."""
    spots = [e[4] for e in events if e[1] == sector and c <= e[0] < d]
    if not spots: raise SystemExit("nothing happens there")
    middle = [sorted(p[i] for p in spots)[len(spots)//2] for i in range(3)]
    reach = max(sorted(size(sub(p, middle)) for p in spots)[len(spots)*7//10], 300)
    return [(c, [middle[0], middle[1] + .3*reach, middle[2] + 1.2*reach], middle)]


def records(events, length, bpm):
    out = [f"#tf-fight {len(events)} {length} {bpm}"]
    for i in range(0, len(events), LINE):
        out.append(f"#tf-fight-hits {i} " + " ".join("%05x%x%02x%02x%02x" % e for e in events[i:i+LINE]))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("export", help="folder of the exported match")
    p.add_argument("--cuts", help="cut list, see above")
    p.add_argument("--from", dest="start", type=float, help="match second, instead of a cut list")
    p.add_argument("--to", dest="stop", type=float)
    p.add_argument("--sector", help="only with --from. The busiest one otherwise")
    p.add_argument("--each", type=int, default=8, help="most events in any second for each kind (8)")
    p.add_argument("--space", type=int, default=60, help="smallest distance of one kind in ms (60)")
    p.add_argument("--near", type=float, default=300, help="metres that count as near (300)")
    p.add_argument("--far", type=float, default=6000, help="metres that count as far (6000)")
    p.add_argument("--bpm", type=int, help="tempo at which battle time that follows the tempo is real time "
                                           "(the song's own, or 120)")
    p.add_argument("--length", type=float, help="seconds until the list starts again (end of the last cut)")
    p.add_argument("--into", help="song file to copy with the list inside")
    p.add_argument("-o", "--out", required=True)
    a = p.parse_args()
    if a.each < 1 or a.space < 0 or not 0 < a.near < a.far: p.error("--each, --space, --near or --far out of range")
    with open(os.path.join(a.export, "battle.json"), encoding="utf-8") as f: battle = json.load(f)
    if battle.get("format") != "allegiance-battle-export": raise SystemExit("not an exported match")
    sectors = {s["name"].lower(): s["id"] for s in battle["sectors"]}
    stations = {s["id"]: [(x["id"], x["position"], x["radius"]) for x in s["stations"]] for s in battle["sectors"]}
    events, seen = collect(a.export, stations)
    if a.cuts:
        if a.start is not None or a.stop is not None or a.sector: p.error("--cuts already says when and where")
        cuts = read_cuts(a.cuts, sectors)
    else:
        c = 0 if a.start is None else a.start * 1000
        d = battle["times"]["to"] * 1000 if a.stop is None else a.stop * 1000
        if d <= c: p.error("--to must come after --from")
        inside = [e[1] for e in events if c <= e[0] < d]
        if not inside: raise SystemExit("nothing happens there")
        if a.sector and a.sector.lower() not in sectors: p.error("there is no such sector in this match")
        sector = sectors[a.sector.lower()] if a.sector else max(sorted(set(inside)), key=inside.count)
        cuts = [Cut((0, d - c), (c, d), sector, around(events, sector, c, d))]
    length = round(a.length * 1000 if a.length else cuts[-1].song[1])
    if not 1000 <= length <= LONGEST: raise SystemExit(f"the list must last from 1 to {LONGEST//1000} seconds")

    song, bpm = None, a.bpm
    if a.into:
        with open(a.into, encoding="ascii") as f: song = f.read().split("\n")
        if not song[0].startswith("TUMBLEFLY ") or int(song[0].split()[1]) < 7 or "end" not in song:
            raise SystemExit("--into needs a song saved by Tumblefly (version 7 or later)")
        if not bpm: bpm = next(int(x.split()[1]) for x in song if x.startswith("mix "))
    bpm = bpm or 120
    if not 40 <= bpm <= 300: raise SystemExit("--bpm runs from 40 to 300")

    kept, found = [], [0] * 9
    for kind in range(9):
        heard = []
        for cut in cuts:
            for ms, sector, k, weight, spot in events:
                if k != kind or sector != cut.sector or not cut.match[0] <= ms < cut.match[1]: continue
                time = int(cut.time(ms))
                if time >= length: continue
                side, depth = placed(cut, ms, spot, a.near, a.far)
                heard.append((time, kind, int(between(weight * (1 - .45 * depth / 127), 1, 127)), side, depth))
        found[kind] = len(heard)
        kept += thin(heard, a.each, a.space)
    over = max(0, len(kept) - MOST)
    if over: kept = sorted(kept, key=lambda e: (-(e[2] + (60 if e[1] in (LARGE, STATION_LOST) else 0)), e[0]))[:MOST]
    kept.sort()
    if not kept: raise SystemExit("nothing happens there")
    lines = records(kept, length, bpm)
    if sum(len(x) + 1 for x in lines) > LIMIT: raise SystemExit("the list is too large for a song file")

    print(f"{'kind':18}{'in the match':>14}{'in the cuts':>13}{'kept':>7}{'dropped':>9}")
    for i, name in enumerate(KINDS):
        n = sum(e[1] == i for e in kept)
        print(f"{name:18}{seen[i]:>14}{found[i]:>13}{n:>7}{found[i]-n:>9}")
    print("The first column counts single shots and hits, the second one bursts, both before the limit of "
          f"{a.each} a second.")
    if over: print(f"{over} of the dropped events were the weakest above {MOST}.")
    print(f"{len(kept)} events, {length/1000:.1f} s, {sum(len(x)+1 for x in lines)} bytes")
    if song:
        song = [x for x in song if not x.startswith("#tf-fight")]
        i = song.index("end")
        lines = song[:i] + lines + song[i:]
        if lines[-1]: lines.append("")
        text = "\n".join(lines)
    else: text = "\n".join(lines) + "\n"
    with open(a.out, "w", encoding="ascii", newline="\n") as f: f.write(text)


if __name__ == "__main__":
    main()
