# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare both CLI routes using only bundled data and a private destination."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import time

binary = Path("build/desktop/tumblefly").resolve()
demo = Path("app/songs/demo.tfly").resolve()


def render(path, *args, song=demo, ok=True):
    proc = subprocess.run([binary, "--render", song, path, *args], cwd=root,
                          env=dict(os.environ, TUMBLEFLY_DATA=str(root)),
                          capture_output=True, text=True)
    assert (proc.returncode == 0) == ok, (args, proc)
    return proc


with tempfile.TemporaryDirectory(dir="build") as tmp:
    root = Path(tmp).resolve()
    shutil.copytree("app/samples", root/"samples")
    shutil.copy(root/"samples/00.wav", root/"samples/New.wav")
    out = root/"Export Set"
    out.mkdir()
    for args in [("--title", ""), ("--title", "NUL"), ("--title", "../Song"), ("--title", "A"*44),
                 ("--key", "G#m"), ("--key", "A#",), ("--bpm", "301"), ("--bpm", "40.5"),
                 ("--rate", "48000"), ("--seconds", "1"), ("--bits", "24"), ("--title",)]:
        render(out, "--usb", *args, ok=False)
    render(out, "--title", "Song", ok=False)
    render(root/"absent", "--usb", ok=False)
    assert not (root/"absent").exists() and not list(out.iterdir())
    assert not (root/"samples/slots.cfg").exists()
    render(out, "--usb")
    assert [p.name for p in out.iterdir()] == ["DEMO 112.wav"]
    render(out, "--usb", "--title", "One", "--bpm", "omit")
    assert (out/"One.wav").read_bytes() == (out/"DEMO 112.wav").read_bytes()
    (out/"pulso-A 129 bbM t3.WAV").write_bytes(b"taken")
    (out/"PULSO-A 129 Bbm 2.wav").write_bytes(b"taken")
    result = render(out, "--stems", "--title", " Pulso--A ", "--key", "Bbm", "--bpm", "129", "--usb")
    assert "94500 frames" in result.stdout and "1512176 bytes" in result.stdout
    render("std.wav", "--rate", "44100", "--bits", "16", "--stems")
    frames = 94500
    header = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", 36+frames*4, b"WAVEfmt ", 16,
                         1, 2, 44100, 176400, 4, 16, b"data", frames*4)
    for suffix in ("", " T1", " T2", " T3"):
        path = out/f"Pulso-A 129 Bbm 3{suffix}.wav"
        assert path.name in result.stdout
        data = path.read_bytes()
        assert len(data) == len(header)+frames*4 and data[:44] == header
        assert data == (root/("std"+suffix.replace(" ", "-")+".wav")).read_bytes()
    assert (out/"pulso-A 129 bbM t3.WAV").read_bytes() == b"taken"
    assert (out/"PULSO-A 129 Bbm 2.wav").read_bytes() == b"taken"
    assert not list(out.glob("*.tmp"))
    tutorial = Path("app/songs/tutorial.tfly").resolve()
    with subprocess.Popen([binary, "--render", tutorial, out, "--usb", "--stems"],
                          cwd=root, env=dict(os.environ, TUMBLEFLY_DATA=str(root)),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE) as child:
        deadline = time.monotonic()+10
        while not list(out.glob("TUTORIAL*.tmp")):
            assert child.poll() is None and time.monotonic() < deadline
            time.sleep(.005)
        child.terminate()
        _, errors = child.communicate(timeout=10)
        assert child.returncode == 1 and b"cancelled" in errors
        assert not list(out.glob("TUTORIAL*"))
    result = render(out, "--usb", song=tutorial)
    assert "Tempo changes" in result.stderr and "7769629 frames" in result.stdout
    render("arranged.wav", "--rate", "44100", "--bits", "16", song=tutorial)
    assert (out/"TUTORIAL.wav").read_bytes() == (root/"arranged.wav").read_bytes()
print("USB CLI validation, takes, header and resampled Standard master/stem equality passed")
