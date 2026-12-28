#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Assemble only distribution files, never a developer's working sample bank."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

out = Path("build")
app = Path("app")
binary = out / "Tumblefly/tumblefly"
assets = ["songs/demo.tfly", "songs/motion.tfly", "songs/models.tfly", "songs/forces.tfly", "songs/dialogue.tfly", "songs/tutorial.tfly", "songs/tutorial2.tfly", "songs/tutorial3.tfly", "songs/tutorial4.tfly", "songs/battle.tfly", "songs/machines.tfly", "songs/games.tfly", "songs/nature.tfly", "songs/game-menu.tfly", "songs/game-hangar.tfly", "songs/game-patrol.tfly", "songs/game-battle.tfly", "songs/weather.tfly", "songs/dna.tfly", "songs/kit-demo.tfly", "songs/bach.tfly", "songs/bach-wtc.tfly", "songs/bright-calls.tfly", "songs/winter.tfly", "songs/kellner.tfly", "songs/le-vertigo.tfly", "songs/rameau.tfly", "songs/bach-fugue.tfly", "songs/horn-rondo.tfly", "songs/goldberg-1.tfly", "songs/courante.tfly", "songs/zumba.tfly", "songs/seis-derecho.tfly", "songs/gaban.tfly", "songs/zumba-start.tfly", "songs/sounds.tfly", "songs/tools.tfly",
          "samples/00.wav", "samples/01.wav"]


def payload(archive, root, stock=False):
    archive.write(binary, root + "tumblefly")
    archive.write("CREDITS", root + "CREDITS")
    for asset in assets:
        archive.write(app / asset, root + asset)
    if stock:
        for name in ("launch.sh", "icon.png", "buttons.cfg", "config.json"):
            archive.write(app / name, root + name)
    else:
        archive.write("packaging/run.sh", root + "run.sh")
        archive.write("README.md", root + "README.md")
        archive.write("LICENSE", root + "LICENSE")


with ZipFile(out / "Tumblefly-TrimUI.zip", "w", ZIP_DEFLATED) as archive:
    payload(archive, "Apps/Tumblefly/", stock=True)

with ZipFile(out / "tumblefly.zip", "w", ZIP_DEFLATED) as archive:
    archive.write("packaging/portmaster/Tumblefly.sh", "Tumblefly.sh")
    payload(archive, "tumblefly/")
    archive.write("packaging/portmaster/port.json", "tumblefly/port.json")
    archive.write("build/small-play-1.png", "tumblefly/screenshot.png")
    archive.write("app/icon.png", "tumblefly/cover.png")

with ZipFile(out / "Tumblefly-NextUI.zip", "w", ZIP_DEFLATED) as archive:
    for platform in ("tg5040",):
        root = f"Tools/{platform}/Tumblefly.pak/"
        payload(archive, root)
        archive.write("packaging/nextui/launch.sh", root + "launch.sh")
        archive.write("app/icon.png", root + "icon.png")
