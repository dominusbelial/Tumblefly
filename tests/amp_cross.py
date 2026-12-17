# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the nine listening takes before PCM quantization."""
from array import array
from math import log10
from pathlib import Path
from wave import open as wav

folder = Path("build/m55")
with (folder / "desktop.f32").open("rb") as host, (folder / "arm.f32").open("rb") as arm:
    for k in range(1, 10):
        with wav(str(folder / f"amp-{k}-B.wav")) as take:
            n = 2 * take.getnframes()
        x, y = array("f"), array("f")
        x.fromfile(host, n)
        y.fromfile(arm, n)
        delta = [a-b for a, b in zip(x, y)]
        peak = max(map(abs, delta))
        error = sum(d*d for d in delta)
        db = 10*log10(error / sum(a*a for a in x)) if error else float("-inf")
        print(f"AMP {k} desktop vs AArch64 {db:.2f} dB, peak difference {peak:.8f}")
        assert db <= -70 and peak <= .001
    assert not host.read(1) and not arm.read(1)
