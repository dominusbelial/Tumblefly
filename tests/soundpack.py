# SPDX-License-Identifier: GPL-3.0-or-later
"""Offline metadata checks, plus optional full reproducibility and WAV tests."""
from collections import Counter
from copy import deepcopy
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import runpy
import subprocess
import sys
from tempfile import TemporaryDirectory
import wave
from zipfile import ZipFile

pack = runpy.run_path("tools/soundpack.py")
manifest = json.loads(pack["MANIFEST"].read_text())
pack["validate"](manifest)
for path, text in pack["metadata"](manifest).items():
    assert path.read_text() == text, path


def reject(m):
    try:
        pack["validate"](m)
    except ValueError:
        return
    raise AssertionError("Invalid license, URL, hash or map accepted")


for source in manifest["sources"]:
    for field, value in (("license", "CC-BY-4.0"), ("license", "Sampling+"), ("quote", ""),
                         ("quote", "Not CC0"), ("author", ""), ("page", "")):
        m = deepcopy(manifest)
        m["sources"][source][field] = value
        reject(m)
for field in ("sha256", "url"):
    m = deepcopy(manifest)
    next(iter(m["files"].values()))[field] = ""
    reject(m)
for field, value in (("gain", 101), ("gain", 84.5), ("trim", -13), ("trim", 25), ("highpass", 29)):
    m = deepcopy(manifest)
    m["presets"][0][field] = value
    reject(m)
m = deepcopy(manifest)
m["presets"][0]["zones"][1]["root"] = 20
reject(m)
with TemporaryDirectory(dir="build") as folder:
    path = Path(folder, "corrupt")
    path.write_bytes(b"corrupt")
    try:
        pack["fetch"]((path.resolve(), {"sha256": "0"*64}), True)
    except ValueError as error:
        assert "SHA-256" in str(error)
    else:
        raise AssertionError("Corrupt cache accepted")
print("Pack metadata, CC0 allowlist and cache rejection passed")

if "--rebuild" in sys.argv:
    path = pack["OUTPUT"]
    digest = sha256(path.read_bytes()).hexdigest()
    subprocess.run([sys.executable, "tools/soundpack.py", "--offline"], check=True)
    assert sha256(path.read_bytes()).hexdigest() == digest
    channels = Counter()
    with ZipFile(path) as archive:
        assert archive.testzip() is None
        for doc in (pack["MANIFEST"], pack["CREDITS"]):
            assert archive.read("soundpack/"+doc.name) == doc.read_bytes()
        count = sum(len(p["zones"]) for p in manifest["presets"])
        assert len(archive.namelist()) == count+2
        for i in range(count):
            name = f"soundpack/{i:02X}.wav"
            data = archive.read(name)
            assert data == Path("build", name).read_bytes() and 44 < len(data) <= 8388608
            with wave.open(BytesIO(data)) as wav:
                assert wav.getsampwidth() == 2 and wav.getcomptype() == "NONE"
                assert wav.getframerate() == 44100 and wav.getnchannels() in (1, 2)
                channels[wav.getnchannels()] += 1
    print(f"Identical SHA-256 {digest}, {channels[1]} mono and {channels[2]} stereo PCM16 WAVs")
