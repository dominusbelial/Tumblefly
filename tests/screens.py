# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert the UI test's 32-bit SDL software surfaces to RGB PNGs."""
from pathlib import Path
from struct import pack, unpack_from
from zlib import compress, crc32


def chunk(name, data):
    return pack(">I", len(data)) + name + data + pack(">I", crc32(name + data))


for page in ("tuning", "tuning-scale", "tuning-phrase", "tuning-scala",
             "midi-out", "midi-devices", "midi-channel", "midi-program", "midi-help", "midi-loop",
             "fx-mix", "fx-space", "fx-dynamics", "fx-delay", "fx-reverb", "fx-key", "fx-help",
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
             "song", "chain", "phrase", "patch", "help", "tumbler", "butterfly", "mods", "fx", "export", "help-fx", "progress"):
    path = Path("build", page + ".bmp")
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
    header = pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    path.with_suffix(".png").write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                                         + chunk(b"IDAT", compress(rows)) + chunk(b"IEND", b""))
