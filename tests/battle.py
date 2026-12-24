#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the converter on invented matches: places, cuts, limits and privacy."""
import filecmp, gzip, json, os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def run(name, *args, fails=None):
    p = subprocess.run([sys.executable, os.path.join(HERE, "tools", name), *map(str, args)], capture_output=True, text=True)
    if fails:
        assert p.returncode and fails in p.stderr, (args, p.stderr)
    else:
        assert not p.returncode, p.stderr
    return p.stdout


def read(path):
    head, out = None, []
    with open(path, encoding="ascii") as f:
        for line in f:
            w = line.split()
            if w and w[0] == "#tf-fight": head = [int(x) for x in w[1:]]
            elif w and w[0] == "#tf-fight-hits":
                assert int(w[1]) == len(out) and len(w) <= 20
                out += [(int(x[:5], 16), int(x[5], 16), int(x[6:8], 16), int(x[8:10], 16), int(x[10:], 16)) for x in w[2:]]
    assert head[0] == len(out) and out == sorted(out)
    assert all(t < head[1] and k < 9 and 0 < s < 128 and l < 128 and d < 128 for t, k, s, l, d in out)
    return head, out


def match(folder, shots=(), blasts=(), missiles=(), events=()):
    """A tiny match written by hand."""
    os.makedirs(folder, exist_ok=True)
    for name, data in (("shots", shots), ("explosions", blasts), ("missiles", missiles)):
        with gzip.open(os.path.join(folder, name + ".ndjson.gz"), "wt") as f:
            for x in data: f.write(json.dumps(x) + "\n")
    with open(os.path.join(folder, "events.json"), "w") as f: json.dump({"events": list(events)}, f)
    with open(os.path.join(folder, "battle.json"), "w") as f:
        json.dump({"format": "allegiance-battle-export", "times": {"from": 0, "to": 20},
                   "sectors": [{"id": 0, "name": "Here", "stations": []}, {"id": 1, "name": "There", "stations": []}]}, f)


def boom(ms, x, y, z, size=80, sector=0):
    return {"timeMs": ms, "sector": sector, "position": [x, y, z], "size": size, "kind": "ship"}


def main():
    with tempfile.TemporaryDirectory() as top:
        at = lambda name: os.path.join(top, name)
        # One seed always gives the same match and list, another a new one.
        for name, seed in (("a", 74), ("b", 74), ("c", 75)): run("fake_battle.py", at(name), "--seed", seed)
        files = sorted(os.listdir(at("a")))
        assert filecmp.cmpfiles(at("a"), at("b"), files, shallow=False)[0] == files
        for name in "abc": run("battle2tfly.py", at(name), "--cuts", at(name + "/cuts.txt"), "-o", at(name + ".txt"))
        text = [open(at(x + ".txt"), encoding="ascii").read() for x in "abc"]
        assert text[0] == text[1] != text[2]
        head, full = read(at("a.txt"))
        assert head[1:] == [60000, 120] and {e[1] for e in full} == set(range(9))
        # Only numbers leave the converter.
        assert all(line.split()[0] in ("#tf-fight", "#tf-fight-hits") for line in text[0].splitlines())
        assert "Proving" not in text[0]
        # The cap holds in every second, not only between whole seconds.
        for most in (8, 3):
            run("battle2tfly.py", at("a"), "--cuts", at("a/cuts.txt"), "--each", most, "-o", at("cap.txt"))
            for kind in range(9):
                times = [e[0] for e in read(at("cap.txt"))[1] if e[1] == kind]
                assert all(y - x >= 1000 for x, y in zip(times, times[most:]))
        # A long wild match still fits.
        run("fake_battle.py", at("long"), "--seconds", 900)
        out = run("battle2tfly.py", at("long"), "--cuts", at("long/cuts.txt"), "--each", 40, "--space", 0, "-o", at("long.txt"))
        assert len(read(at("long.txt"))[1]) <= 4096 and os.path.getsize(at("long.txt")) <= 65536, out

        # Ahead of the listener is the middle, its right hand is right, and
        # further is weaker. Turning round swaps the sides.
        match(at("m"), blasts=[boom(1000, 0, 0, 0), boom(3000, 900, 0, 1000), boom(5000, -900, 0, 1000), boom(7000, 0, 0, -9000),
                               boom(8000, 0, 0, 0, sector=1)])
        def cut(line, name="cuts.txt", **more):
            with open(at("m/" + name), "w") as f: f.write(line + "\n")
            return run("battle2tfly.py", at("m"), "--cuts", at("m/" + name), "-o", at("m.txt"), **more)
        cut("song second 0 to 10 = match second 0 to 10, sector Here, listener at 0 0 1000 looking at 0 0 0")
        e = read(at("m.txt"))[1]
        assert [x[3] for x in e] == [64, 127, 1, 64] and [x[0] for x in e] == [1000, 3000, 5000, 7000]
        assert e[3][4] > e[0][4] and e[3][2] < e[0][2]
        cut("song second 0 to 10 = match second 0 to 10, sector Here, listener at 0 0 1000 looking at 0 0 2000")
        assert [x[3] for x in read(at("m.txt"))[1]] == [64, 1, 127, 64]
        # The listener travels from the left of the first place to its right.
        line = "song second 0 to 10 = match second 0 to 10, sector Here, listener at -900 0 1000 looking at -900 0 0 "
        cut(line + "moving to 900 0 1000 looking at 900 0 0")
        moved = read(at("m.txt"))[1]
        with open(at("m/way"), "w") as f: f.write("0 -900 0 1000 -900 0 0 # start\n10 900 0 1000 900 0 0\n")
        cut("song second 0 to 10 = match second 0 to 10, sector Here, listener path way")
        assert read(at("m.txt"))[1] == moved and moved[0][3] > 64 > moved[2][3]
        # Cuts move match time to song time, stretch it, and leave out the rest.
        with open(at("m/two"), "w") as f:
            f.write("# two shots\nsong second 5 to 6 = match second 7.5 to 8.5, sector There, listener at 0 0 1000 looking at 0 0 0\n"
                    "song second 0 to 4 = match second 0 to 2, sector Here, listener at 0 0 1000 looking at 0 0 0\n")
        run("battle2tfly.py", at("m"), "--cuts", at("m/two"), "--length", 8, "-o", at("m.txt"))
        head, e = read(at("m.txt"))
        assert head[1] == 8000 and [x[0] for x in e] == [2000, 5500]
        # Errors say what is wrong instead of a traceback.
        cut("song second 0 to 10 = match second 0 to 10, sector Nowhere, listener at 0 0 1 looking at 0 0 0", fails="no such sector")
        cut("song second 4 to 2 = match second 0 to 10, sector Here, listener at 0 0 1 looking at 0 0 0", fails="end must come after")
        cut("song second 0 to 10 = match second 0 to 10, sector Here, listener at 0 0 0 looking at 0 0 0", fails="its own place")
        cut("something else", fails="expected 'song second")
    print("battle converter ok")


if __name__ == "__main__":
    main()
