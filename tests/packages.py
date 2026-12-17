# SPDX-License-Identifier: GPL-3.0-or-later
"""Check release payloads, then exercise both launcher contracts with a fake app."""
import json
import os
import time
import re
from pathlib import Path
from subprocess import check_output, run
from tempfile import TemporaryDirectory
from zipfile import ZipFile

build = Path("build")
binary = (build / "Tumblefly/tumblefly").read_bytes()
assert binary[:4] == b"\x7fELF" and binary[18:20] == b"\xb7\x00"
elf = check_output(["readelf", "-dV", build / "Tumblefly/tumblefly"], text=True)
versions = [tuple(map(int, v.split("."))) for v in re.findall(r"GLIBC_([0-9.]+)", elf)]
needed = set(re.findall(r"NEEDED.*?\[(.*?)\]", elf))
assert max(versions) <= (2, 31), versions
assert needed == {"libSDL2-2.0.so.0", "libc.so.6", "libm.so.6"}, needed
print("Highest glibc", max(versions), "libraries", sorted(needed))
assets = [*Path("app/songs").glob("*.tfly"), *Path("app/samples").glob("*.wav")]


def check(archive, root, extras):
    extras=extras | {"CREDITS"}
    assert archive.read(root + "CREDITS") == Path("CREDITS").read_bytes()
    files = {str(p.relative_to("app")) for p in assets} | {"tumblefly", *extras}
    assert {f[len(root):] for f in archive.namelist() if f.startswith(root)} == files
    assert archive.read(root + "tumblefly") == binary
    for p in assets:
        assert archive.read(root + str(p.relative_to("app"))) == p.read_bytes()
    for f in files:
        if f.endswith(".sh") or f == "tumblefly":
            assert (archive.getinfo(root + f).external_attr >> 16) & 0o111


def unpack(name, dest):
    archive = ZipFile(build / name)
    assert archive.testzip() is None
    (build / (name + ".tree")).write_text("\n".join(sorted(archive.namelist())) + "\n")
    archive.extractall(dest)
    return archive


def exercise(launcher, app, data, port):
    fake = app / "tumblefly"
    fake.write_text("""#!/bin/sh
set -eu
test -f "$TUMBLEFLY_DATA/songs/demo.tfly"
test -f "$TUMBLEFLY_DATA/samples/00.wav"
test -d "$TUMBLEFLY_DATA/exports"
echo "${SDL_GAMECONTROLLERCONFIG:-nextui}"
echo saved > "$TUMBLEFLY_DATA/settings.cfg"
exit 17
""")
    env = dict(PATH=os.environ["PATH"], HOME=str(tmp), USERDATA_PATH=str(data.parent),
               XDG_DATA_HOME=str(tmp), directory=str(tmp))
    if port:
        control = tmp / "PortMaster"
        control.mkdir()
        (control / "control.txt").write_text("""
get_controls() { sdl_controllerconfig=virtual; }
pm_finish() { echo finished; }
""")
    for attempt in range(2):
        result = run(["bash" if port else "sh", launcher], env=env, cwd=tmp, timeout=10)
        assert result.returncode == 17
        log = (data.parent if port else data) / "log.txt"  # PortMaster logs in $GAMEDIR via tee
        for _ in range(50):
            if log.exists() and log.read_text().endswith("finished\n" if port else "nextui\n"):
                break
            time.sleep(0.1)
        assert log.read_text() == ("virtual\nfinished\n" if port else "nextui\n")
        assert (data / "settings.cfg").read_text() == "saved\n"
        assert not (app / "settings.cfg").exists()
        sample = data / "samples/00.wav"
        if attempt:
            assert sample.read_bytes() == b"custom"
        sample.write_bytes(b"custom")


common = {"run.sh", "README.md", "LICENSE"}
with TemporaryDirectory(prefix="test packages ", dir=build.resolve()) as directory:
    tmp = Path(directory)
    with unpack("Tumblefly-TrimUI.zip", tmp) as stock:
        root = "Apps/Tumblefly/"
        assert all(f.startswith(root) for f in stock.namelist())
        check(stock, root, {"buttons.cfg", "launch.sh", "config.json", "icon.png"})
        for f in ("buttons.cfg", "launch.sh"):
            assert stock.read(root + f) == (Path("app") / f).read_bytes()
    with unpack("tumblefly.zip", tmp / "ports") as pm:
        check(pm, "tumblefly/", common | {"cover.png", "port.json", "screenshot.png"})
        info = json.loads(pm.read("tumblefly/port.json"))
        assert info["name"] == "tumblefly.zip" and info["attr"]["arch"] == ["aarch64"]
        assert sorted(info["items"]) == ["Tumblefly.sh", "tumblefly/"]
        assert all(f == "Tumblefly.sh" or f.startswith("tumblefly/") for f in pm.namelist())
        for f in ("screenshot.png", "cover.png"):
            assert pm.read("tumblefly/" + f).startswith(b"\x89PNG")
        app = tmp / "ports/tumblefly"
        exercise(tmp / "ports/Tumblefly.sh", app, app / "data", True)
    with unpack("Tumblefly-NextUI.zip", tmp) as pak:
        for platform in ("tg5040",):
            root = f"Tools/{platform}/Tumblefly.pak/"
            check(pak, root, common | {"icon.png", "launch.sh"})
            app = tmp / root
            exercise(app / "launch.sh", app, tmp / ".userdata" / platform / "Tumblefly", False)
print("All three zip trees, identical AArch64 payloads, launchers and upgrades passed")
