# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert the UI test's 32-bit SDL software surfaces to RGB PNGs."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack_from
from zlib import compress, crc32


def chunk(name, data):
    return pack(">I", len(data)) + name + data + pack(">I", crc32(name + data))


# Match the four display labels in source ID order against the playing guide.
guide = Path("README.md").read_text().split("| Steer source |")[1].splitlines()[2:]
for row, axes in enumerate(Path("build/stick-map.txt").read_text().splitlines()):
    assert axes in guide[row], (row, axes)


# Uncompressed RGB scanlines (filter 0), Bullseye software SDL at 4d4ce6e.
normal = {
    "play": "66fe2b2c91fb8c8276b5d4f7effb1c2b0cab9945be1e44928ee5bb2bd413692d",
    "sound": "28ada535c1bf3cec5589a5f7e18740dc4b1f91d923622802720265c252e8386e",
    "simple-song": "a45782a0d6fc3c7a9d7b76da6cca555877248f2dd94b83152eae6b9734795533",
    "menu": "ee84a5f28b3a38fb433e8c7b6436a1a6cb2d2fb437fb629d4ed89508a601b834",
    "scale-simple": "77a8b61c82b66751758b309b6aa078a2cfc4df815650e7700a05936d13f83335",
    "sample-edit": "8f1a487a0141d2ae3e5c357d8042ae3d3638480c1cd6339a6249544115727730",
    "midi-out": "d21faa4d22538abaf532265de73c4cfbb9cadfb602936ae3b98ac02adf5aeb30",
    "meter": "e59ce4e38610346c5dec0c6952e117f9465be909d772f15a4000995a5229c33c",
    "fx-delay": "e27084952390d20b57e982cfc47a75d95c5bfe70fe2d1bffe47c0166857946b0",
    "chords": "b11f60cda3ca1d06445757efc42b40172e0b775992197aa62b346633cd417491",
    "help": "89a0993232a6274b162a2fd28cb0a5e5d3cd65b8f1950ea1720f5e8dc2790b1b",
    "no-input": "4e14df603f3a3b453b6cd8f9952b11852e10ab7001eadebedde07661040d245b",
}

pages = ("stick-tracker", "stick-loop", "stick-stopped", "stick-filter", "stick-throw", "stick-pluck", "dialogue-play", "dialogue-picker", "predator", "markov", "sound-predator", "sound-markov",
             "dialogue-help", "dialogue-mods", "forces-song", "models-song", "forces-play", "spring", "magnet", "sandpile", "forces-mods", "forces-help",
             "forces-picker-2", "forces-picker-3", "sound-spring", "sound-magnet", "sound-sandpile",
             "models-play", "bounce", "logistic", "automaton", "models-mods", "models-help",
             "models-picker-1", "models-picker-2", "sound-bounce", "sound-logistic", "sound-automaton",
             "transfer", "transfer-off", "transfer-help", "transfer-background",
             "simple-pump", "pump-key", "comp-presets", "sidechain", "compressor",
             "step-sound", "step-simple", "step-condition", "step-help", "step-advanced", "step-phrase", "fill", "fill-advanced",
             "undo-menu", "redo-menu", "undo-edit", "redo-edit", "undo-shortcuts",
             "looper-help", "looper-map", "looper-count", "looper-record", "looper-dub", "looper-play",
             "looper-delete", "looper-clear", "looper-mix", "looper-quit", "looper-load", "tempo-library", "tempo-confirm",
             "tempo-sound", "tempo-source", "tap-bpm", "click-settings", "click-icon", "click-shortcuts", "count-in", "count-notes",
             "auto-row", "auto-setup", "auto-help", "auto-ports", "auto-input", "auto-channel", "auto-keys",
             "auto-timing", "auto-name", "auto-progress", "auto-picker", "auto-sound", "auto-missing",
             "my-save-row", "my-save", "my-sound", "my-rename", "my-delete", "my-patch",
             "my-picker", "my-pack-ready", "my-limit", "my-pack-warning", "my-sample-warning", "my-full",
             "arpeg-sound", "arpeg-source", "arpeg-editor", "arpeg-mode", "arpeg-rate", "arpeg-help", "arpeg-play",
             "pack-picker", "pack-missing", "pack-kit", "pack-patch", "sound-help", "preset-picker", "kit-picker", "sound-tone", "tone-editor", "engine-picker",
             "patch-ensemble", "patch-voice", "patch-pipe", "patch-membrane", "patch-analog", "patch-chip",
             "setup-menu", "setup-choice", "button-confirm", "setup-help", "simple-help",
             "input-remembered", "input-fallback", "simple-midi-row", "simple-midi", "stick-setup", "stick-click", "stick-buttons", "stick-xy", "stick-steer", "stick-help", "stick-editor", "stick-knob",
             "tuning", "tuning-scale", "tuning-phrase", "tuning-scala",
             "midi-out", "midi-devices", "midi-channel", "midi-program", "midi-help", "midi-loop",
             "fx-mix", "fx-space", "fx-dynamics", "fx-delay", "fx-reverb", "fx-key", "fx-help",
             "scene-help", "scene-stopped", "scene-saved", "scene-preset", "scene-fx", "scene-loop", "scene-ends", "scene-end",
             "scene-last-two", "scene-last-bar", "scene-play-end",
             "scene-clear-row", "scene-clear-editor", "scene-clear-song",
             "arrange", "arrange-song", "arrange-empty", "arrange-pick", "arrange-scale", "arrange-live", "arrange-exit", "arrange-play",
             "rhythm-song", "rhythm", "meter", "rhythm-loop", "rhythm-sound", "rhythm-source", "rhythm-phrase",
             "loop-picker", "loop-library", "loop-length", "loop-sound", "loop-timing", "loop-source", "loop-play", "loop-slices", "loop-help",
             "sample-record", "sample-edit", "sample-library", "sample-use", "sample-rename", "sample-delete",
             "mic-listen", "mic-level", "mic-warning", "mic-clip",
             "chords-song", "chords-off", "chords", "chord-presets", "chord-pick", "chords-play",
             "harmony-sound", "harmony-source", "scale-song", "scale-simple", "scale-advanced", "scale-root",
             "picker", "picker-add", "picker-advanced", "picker-off", "picker-remove",
             "motion-play", "pendulums", "double", "rain", "rain-edit", "swarm", "rings", "rings-edit", "motion-mods",
             "sound-pendulums", "sound-double", "sound-rain", "sound-swarm", "sound-rings", "tools-play", "orrery", "fireflies", "life", "life-draw", "tools-mods",
             "sound-orrery", "sound-fireflies", "sound-life", "patch-sample", "patch-pluck", "patch-drum", "patch-wavetable", "patch-supersaw",
             "patch-organ", "patch-mallet", "patch-granular", "three", "remove", "muted", "off-song", "off-source", "eight", "eight-song", "eight-fx", "rec", "input", "no-input", "keys", "slices", "midi", "play", "sound", "simple-song", "menu", "repeat", "sweep", "advanced-menu",
             "song", "chain", "phrase", "patch", "help", "tumbler", "butterfly", "mods", "fx", "export", "help-fx", "progress")
paths = [Path("build", p + ".bmp") for p in pages]
paths += [Path("build", "small-" + p + ".bmp") for p in pages]
paths += [Path("build", "small-" + p + ".bmp") for p in ("play-1", "play-2", "ui-scale", "message", "confirm")]
paths += [Path("build", p + ".bmp") for p in ("button-prompt", "button-duplicate", "button-review")]
paths += list(Path("build").glob("layout-*.bmp"))
for path in paths:
    bmp = path.read_bytes()
    offset, _, w, h, planes, bits = unpack_from("<IIIIHH", bmp, 10)
    assert (planes, bits) == (1, 32)
    rows = bytearray()
    for y in reversed(range(h)):
        start = offset + y * w * 4
        row = bmp[start:start + w * 4]
        rgb = bytearray(3 * w)
        for c in range(3):
            rgb[c::3] = row[2-c::4]
        rows.append(0)
        rows.extend(rgb)
    if path.stem in ("play", "small-play", "stick-stopped", "small-stick-stopped"):
        # Every visible track has the appropriate solid badge border.
        small = w == 640
        steer = "stopped" in path.stem
        ink = bytes.fromhex("ffc96a" if steer else "8cbaff")
        for t in range(4):
            x, y = (238+312*(t%2), 59+171*(t//2)) if small else (78+248*t, 311)
            at = y*(1+3*w)+1+3*x
            size = 70 if steer else 34
            assert rows[at:at+3*size] == ink*size, (path, t)
    if path.stem == "play":
        # Check the entire composite, then the original PLAY golden. The five
        # additions occupy flat backgrounds contiguous with the pixel at left.
        assert sha256(rows).hexdigest() == "d7ed78ac85bef8e54cedef7652e6a19306814c6ecabb02c05805acfd4f176eac"
        base = rows.copy()
        for x, y, width, height in [(661, 62, 160, 14)] + [(78+248*i, 311, 34, 22) for i in range(4)]:
            for line in range(y, y+height):
                at = line*(1+3*w)+1+3*x
                base[at:at+3*width] = rows[at-3:at]*width
        assert sha256(base).hexdigest() == normal[path.stem], path
    elif path.stem in normal:
        assert sha256(rows).hexdigest() == normal[path.stem], path
    if path.stem.startswith("small-"):
        assert (w, h) == (640, 480)
        for y in range(421, h):
            end = (y + 1) * (1 + 3*w)
            assert rows[end-3:end] == b"\x08\x0e\x19", (path, y)
    header = pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    path.with_suffix(".png").write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                                         + chunk(b"IDAT", compress(rows)) + chunk(b"IEND", b""))
