# SPDX-License-Identifier: GPL-3.0-or-later
"""Loopback only. The test binary injects clock offsets and disk exhaustion."""
import http.client
import json
import socket
import struct
import subprocess
import tempfile
import time
from pathlib import Path
from urllib.parse import urlsplit

binary = Path("build/transfer-test").resolve()
song = Path("tests/fixtures/owner-4tools.tfly").read_bytes()
wav = Path("app/samples/00.wav").read_bytes()
sound = (b"TFSOUND 1\nCHIME\ninst 0 70 0 5 140 60 180 12000 10 50 2 25 0 "
         b"60 100 0 0 1000 1 48 1 48 60 2 60 72 3 72 25 65 30 10 0 65 25 30 55 52 "
         b"35 7 34 65 70 90 54 32 22 12 20 40 0 60 50 80 80 40 20 0 "
         b"0 38 55 12 0 12 55 32 15 50 40 65 50 0 20 0 0 2 0\nslices 0\nend\n")


def start(mode="normal"):
    global proc, port, pin, cookie
    proc = subprocess.Popen([binary, mode], cwd=root, text=True,
                            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    url, pin = proc.stdout.readline().split()
    assert urlsplit(url).hostname == "127.0.0.1" and len(pin) == 6 and pin.isdigit()
    port, cookie = urlsplit(url).port, ""


def tick(delta=0):
    print(delta, file=proc.stdin, flush=True)
    return tuple(map(int, proc.stdout.readline().split()))


def stop():
    proc.stdin.close()
    assert proc.wait(timeout=5) == 0


def call(status, path, method="GET", body=None, **headers):
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
    if cookie:
        headers["Cookie"] = cookie
    conn.request(method, path, body, headers)
    resp = conn.getresponse()
    data = resp.read()
    conn.close()
    assert resp.status == status, (path, resp.status, status, data[:100])
    if method != "HEAD":
        assert int(resp.headers["Content-Length"]) == len(data)
    else:
        assert not data
    return data, resp.headers


def login():
    global cookie
    _, r = call(200, "/login", "POST", pin)
    cookie = r["Set-Cookie"].split(";")[0]
    assert len(cookie) == 35 and "HttpOnly" in r["Set-Cookie"] and "SameSite=Strict" in r["Set-Cookie"]


with tempfile.TemporaryDirectory(dir="build") as tmp:
    root = Path(tmp).resolve()
    for d in ["exports", "samples", "songs", "instruments/PIANO", "outside"]:
        (root/d).mkdir(parents=True)
    data = bytes(range(256))*513
    (root/"exports/jam-0009.wav").write_bytes(data)
    (root/"instruments/PIANO/manifest").write_text("TFMAP 1\n")
    (root/"instruments/PIANO/060-080.wav").write_bytes(wav)
    (root/"outside/private.wav").write_bytes(wav)
    (root/"samples/leak.wav").symlink_to("../outside/private.wav")
    (root/"instruments/BAD").symlink_to("../outside")
    (root/"sounds").symlink_to("outside")
    for name in ["settings.cfg", "buttons.cfg", ".secret.wav", "tumblefly", "launch.sh"]:
        (root/"samples"/name).write_bytes(wav)
    start()
    assert b"Brick PIN" in call(200, "/")[0]
    for path, method in [("/file/exports/jam-0009.wav", "GET"), ("/list/0/samples", "HEAD"),
                         ("/file/songs/01.tfly", "PUT"), ("/ping", "GET"), ("/unknown", "GET")]:
        call(401, path, method)
    for i in range(5):
        call(401 if i < 4 else 429, "/login", "POST", "111111" if pin != "111111" else "222222")
    tick(55)
    call(429, "/login", "POST", pin)
    tick(6)
    login()
    assert tick()[1] == 1
    page = call(200, "/")[0]
    for term in (b"Replace?", b"ondrop", b"upload.onprogress", b"type=file"):
        assert term in page
    call(403, "/", Host="wrong.host")
    call(403, "/file/songs/01.tfly", "PUT", song, Origin="http://other.invalid")
    call(400, "/file/samples/a.wav", "DELETE")
    call(400, "/", **{"Transfer-Encoding": "chunked"})
    for path in ("../private.wav", "%2e%2e/private.wav", "samples/../outside/private.wav",
                 "samples/%2E%2E%2foutside%2fprivate.wav", "/etc/passwd", "samples/%00.wav",
                 "samples/.secret.wav", "samples/a%00.wav", "samples/%252e%252e",
                 "samples/settings.cfg", "samples/buttons.cfg", "samples/tumblefly",
                 "samples/launch.sh", "samples/%5c..%5cprivate.wav", "samples/%", "samples/%a",
                 "instruments/../private.wav", "samples/a.zip", "samples/other/child.wav"):
        call(403, "/file/"+path)
        call(403, "/file/"+path, "PUT", wav)
    call(404, "/file/samples/leak.wav")
    call(403, "/file/samples/leak.wav", "PUT", wav, **{"X-Replace": "yes"})
    call(404, "/file/instruments/BAD/private.wav")
    call(403, "/file/sounds/a.tfs", "PUT", sound)
    assert not (root/"outside/a.tfs").exists()
    (root/"sounds").unlink()
    assert json.loads(call(200, "/list/0/samples")[0]) == []
    assert len(json.loads(call(200, "/list/0/instruments")[0])) == 1
    assert len(json.loads(call(200, "/list/0/instruments/PIANO")[0])) == 2
    assert call(200, "/file/instruments/PIANO/060-080.wav")[0] == wav
    call(403, "/file/instruments/PIANO/060-080.wav", "PUT", wav)
    leaf = "Pulso-A 129 Bbm 2 T3.wav"
    exported = root/"exports"/leaf
    exported.write_bytes(wav)
    assert leaf in {row[0] for row in json.loads(call(200, "/list/0/exports")[0])}
    path = "/file/exports/"+leaf.replace(" ", "%20")
    for status, args in [(200, {}), (206, {"Range": "bytes=4-"})]:
        payload, headers = call(status, path, **args)
        assert payload == (wav[4:] if args else wav)
        assert headers["Content-Disposition"] == f'attachment; filename="{leaf}"'
    call(403, path, "PUT", wav)
    exported.unlink()
    jam = "/file/exports/jam-0009.wav"
    assert call(200, jam)[0] == data
    assert int(call(200, jam, "HEAD")[1]["Content-Length"]) == len(data)
    for spec, part in [("5-35000", data[5:35001]), ("11-", data[11:]), ("-97", data[-97:]),
                       ("131300-200000", data[131300:]), ("0-0", data[:1])]:
        got, r = call(206, jam, Range="bytes="+spec)
        assert got == part and r["Content-Range"].endswith("/"+str(len(data)))
    for spec in ("7-1", "0-1,4-5", "-0", "999999-", "999999999999999999999-"):
        call(416, jam, Range="bytes="+spec)
    call(403, jam, "PUT", wav)
    path = "/file/samples/New%20one.wav"
    call(413, path, "PUT", **{"Content-Length": str(200*1024*1024+1)})
    for file, content in [("samples/1.wav", song), ("songs/01.tfly", b"#!/bin/sh\n"+song), ("samples/1.wav", wav[:-1]),
                          ("songs/01.tfly", b"TUMBLEFLY 7\nend\n"), ("sounds/a.tfs", b"TFSOUND 1\njunk")]:
        call(422, "/file/"+file, "PUT", content)
        assert not (root/file).exists()
    call(201, "/file/songs/01.tfly", "PUT", song)
    call(201, "/file/sounds/key.tfs", "PUT", sound)
    call(201, path, "PUT", wav)
    assert call(200, path)[0] == wav
    size = 9*1024*1024
    large = struct.pack("<4sI8sIHHIIHH4sI", b"RIFF", size+36, b"WAVEfmt ", 16, 1,
                        1, 48000, 96000, 2, 16, b"data", size) + bytes(size)
    assert b"Stored only" in call(201, "/file/samples/Large.wav", "PUT", large)[0]
    assert call(206, "/file/samples/Large.wav", Range="bytes=-4097")[0] == large[-4097:]
    for i in range(70):
        (root/f"exports/{i}.wav").write_bytes(wav)
    first, second = [json.loads(call(200, f"/list/{i}/exports")[0]) for i in range(2)]
    assert len(first) == 64 and len(second) == 7
    assert len({name for name, size, date in first+second if size and date}) == 71
    target = root/"songs/01.tfly"
    call(409, "/file/songs/01.tfly", "PUT", b"anything")
    call(422, "/file/songs/01.tfly", "PUT", b"anything", **{"X-Replace": "yes"})
    assert target.read_bytes() == song
    partial = socket.create_connection(("127.0.0.1", port), 5)
    partial.sendall((f"PUT /file/songs/01.tfly HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\n"
                     f"Cookie: {cookie}\r\nX-Replace: yes\r\nContent-Length: 5000\r\n\r\nabc").encode())
    for _ in range(100):
        if list(target.parent.glob(".incoming-*")):
            break
        time.sleep(.01)
    assert list(target.parent.glob(".incoming-*")) and target.read_bytes() == song
    partial.close()
    updated = b"# new\n"+song
    call(201, "/file/songs/01.tfly", "PUT", updated, **{"X-Replace": "yes"})
    assert target.read_bytes() == updated and not list(root.glob("*/.incoming-*"))
    old = cookie
    tick(901)
    time.sleep(.25)
    assert tick() == (0, 0)
    stop()
    start("full")
    cookie = old
    call(401, jam)
    login()
    call(507, path+"2.wav", "PUT", wav)
    stop()
    print("PIN, lockout, session renewal, idle, private paths, HEAD, ranges and atomic uploads passed")
