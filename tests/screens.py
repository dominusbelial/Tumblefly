# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert the UI test's 32-bit SDL software surfaces to RGB PNGs."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack_from
from zlib import compress, crc32


def chunk(name, data):
    return pack(">I", len(data)) + name + data + pack(">I", crc32(name + data))


# Match the four display labels in source ID order against the playing guide.
guide = Path("README.md").read_text().split("| Steer tool |")[1].splitlines()[2:]
for row, axes in enumerate(Path("build/stick-map.txt").read_text().splitlines()):
    assert axes in guide[row], (row, axes)


# Uncompressed RGB scanlines (filter 0), Bullseye software SDL for the unified tabs.
normal = {
    "play": "a47405cfd345cd0ab61360606216759b4e04363583524e88a9763de0035e8598",
    "sound": "95574ae213cf9d4f4a196e4cb46281ab4240890cff5549d21540f26a2e4904b9",
    "simple-song": "4b9ddeb6bf80f93a61c618404f8044fa79112463e4bd4461684a1a6e2a271ae4",
    "menu": "321f4db7f80a1d24ebb2bf0125d4b7248b8670c0a4bd38d1bb0b307f75ba7068",
    "scale-simple": "25251e54b89d079b83af2209947cec5958b23f10d76727721f4c6d9ddf7e9c09",
    "sample-edit": "570cfedb0c39911b384f82fce49bb04a35e97622c070c3b7ad6d343bc2d3d796",
    "midi-out": "d225f4fa619c0875371da120ed75f8800922916e8794288daa3c52335455a258",
    "meter": "1b20766927ee60333bf554f6387d90f2bfe62a804fbbc92a46a682bd7bb4ff5e",
    "fx-delay": "3eb784b0b7189c5d356a6450c6b8506ae47e2ad4ceb0c31d032d53946b4091aa",
    "chords": "e04f2e298cb6d4dd686690fa160dd6aea37aedc0b0d7361353299ed3e1fa1074",
    "help": "f480e94960beef69bd00f44d33ef497addc9e39910e29eadf66222cef738d9ee",
    "no-input": "3ee3c1e72b6f390ea9b8eebce6bd9b0deb666120bc5ce5bd74dd8cc61e9968be",
    "patch-pluck": "5686c3a66580ed7c04405e39c0937fc88d73246b43e0760aa3fdf5d70eeb6c9b",
    "patch-granular": "386cdbff41188b0d0472da60d626709e0323c4ee342e06899041867a7a565d90",
    "small-patch-pluck": "dd79d9d7c692c004021db09db42352e657517442b48197d0a66463e4d8a9a737",
    "small-patch-granular": "b118fef58cad21ee1394ce2fc232cfba8a3fab7b01035660a118e6b057aa61b0",
    "play-loop": "ed7c61f44308053b9945589123275eeceb9fa5b69df0a08146a086aacf412a01",
    "header-worst": "3f4b850ae6843a619d22a1ed173b5074b445e98ca77e2d554e0aba3c44ec916f",
    "categories-19": "28c916ebf72a6c0e375e422a890726c7500f451fc0091c205ebf05c9df2199f5",
    "small-play-loop": "df461641c47426c510eb798f5691637b707f195391f6b3c77c18c186bada765c",
    "small-header-worst": "66e76286c5e6c805affa794f12445d75f13e85ca9616e9743da5ca48e101b629",
    "small-categories-19": "bdca3d15979c53d864db4cd5feea377a7555caf656a94e3125d2f3c2ead078de",
    "confirm-new": "38be71dbe020fea9e6ac76722d61f355a50f40cd05b3d62021bea3402e45e67e",
    "confirm-load": "c83dac8cd89353eae17828c0cc700375cd0bce441e07f6fb0e3ee26c8c783155",
    "confirm-save": "a5a184d34d2c2528f8f3c2f48661156b05614af079a7708e0753392e953abe13",
    "confirm-remove": "58a8505975d7ce68ee976044bf0de9f512a646d614ff3323defc59c343acff25",
    "confirm-arrangement": "15ad9c0e1045c19a7c6351b2451d2b8c52b88027b4ffd3cb994ecd1219d22e6f",
    "confirm-loop": "25a0fc03d0c077a4937d23f90c77128bc927ee4994e8a9c0fbe1190cdcdc5031",
    "confirm-layer": "284537220360cbd46125e187f7e0c1001d3665b6246e5f29b65b1b789438b1b7",
    "confirm-quit": "10d05eb02cbf51d50c92f45ceb6915b9d10cd65ba9bf981b43194b4526a4fdfb",
    "confirm-change": "40939d39c54f91bc26c9aa18dbde19551ec27b1bfb1605f45b8644be00c7ee5c",
    "confirm-tempo": "58d74ee3be10b9eb4be4797213362cf14fd75334c6ae02c2809c2e0e6263f627",
    "confirm-markov": "8e73f2899fde41ce80697e1ec8925f049fd0cbd46d6446fff7acd4da08b1905d",
    "confirm-moves": "41e78190890f4ad3ebca5b01b947381f5362c4099bea891a66ee67a671019636",
    "confirm-replace": "d8da26521eaa4340f2160906755951845cd777f127a0c7c4ca50ac15bff713cf",
    "confirm-scene": "e0891a65bab2c6cae4e64359c4088c4a23fa06468deba0abf8aa125482d569f8",
    "confirm-rings": "4fb4cbe5cb0f7bda1ba087866a18f41940498ff8f8094f618a43b2d95ea1eca5",
    "confirm-seed": "f422a196e8d8624c9b7400bf89196287045be0875a11802cddbad56592745943",
    "confirm-buttons": "993ddcd732e2e4f690d0d689aac8650ae4407e3e7bfa78166f468748ac0a519f",
    "confirm-sound": "2512f9547c04686355122202c9bae6e9d80285143aac418402663079a121b942",
    "confirm-sample": "49bc625599679fb11d247d79262dae91f393928aa9c69b09d91c739c8faabf50",
}

confirmations = tuple("confirm-" + name for name in (
    "new", "load", "save", "remove", "arrangement", "loop", "layer", "quit", "change", "tempo",
    "markov", "moves", "replace", "scene", "rings", "seed", "buttons", "sound", "sample"))
status = ("play-loop", "header-worst", "categories-19")
pages = ("tab-play", "tab-sound", "tab-tool", "tab-sample", "tab-song", "tab-arrange", "tab-sequence",
         "tab-chain", "tab-phrase", "tab-mods", "tab-fx", "menu-export", "quit",
         "stick-tracker", "stick-loop", "stick-stopped", "stick-filter", "stick-throw", "stick-pluck", "dialogue-play", "dialogue-picker", "predator", "markov", "sound-predator", "sound-markov",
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
pages += confirmations + status
paths = [Path("build", p + ".bmp") for p in pages]
paths += [Path("build", "square-" + p + ".bmp") for p in pages if p.startswith("tab-")]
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
        # Only STEER has a chip. Plain tiles must lose the old blue FX tag.
        small = w == 640
        steer = "stopped" in path.stem
        ink = bytes.fromhex("ffc96a" if steer else "8cbaff")
        for t in range(4):
            x, y = (238+312*(t%2), 75+163*(t//2)) if small else (78+248*t, 311)
            at = y*(1+3*w)+1+3*x
            size = 70 if steer else 34
            assert (rows[at:at+3*size] == ink*size) == steer, (path, t)
    if path.stem.startswith("square-"):
        assert (w, h) == (720, 720)
        for y in (*range(90), *range(630, h)):
            start = y * (1 + 3*w) + 1
            assert rows[start:start+3*w] == bytes.fromhex("101622") * w, (path, y)
    if path.stem in normal:
        assert sha256(rows).hexdigest() == normal[path.stem], path
    if path.stem.startswith("small-"):
        assert (w, h) == (640, 480)
        for y in range(421, h):
            end = (y + 1) * (1 + 3*w)
            assert rows[end-3:end] == b"\x08\x0e\x19", (path, y)
    header = pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    path.with_suffix(".png").write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                                         + chunk(b"IDAT", compress(rows)) + chunk(b"IEND", b""))
