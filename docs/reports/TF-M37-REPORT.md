<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M37 · Wi-Fi file transfer

2026-12-14 · `tf-m37` · baseline `62904fb`

**Menu → Transfer → A** starts a private IPv4 HTTP server in Simple or
Advanced. Scan the QR code or enter the displayed URL and six-digit PIN.
**Use only on a trusted home network.** HTTP exposes the PIN, cookie and
files to anyone who can observe the traffic.

The desktop and Brick builds passed without warnings. All 12 comparison
masters and 38 stems matched the baseline byte for byte. The desktop
transfer, browser and controller tests used loopback. Hardware and real
Wi-Fi performance remain unverified.

## Controls and workflow

- **A** starts or stops the server. Opening the screen alone leaves it off.
  **Y** opens help from the screen or the highlighted menu row. **B** closes
  help. **B** or **Menu** from Transfer returns to the instrument, leaving
  an active server running. The header shows **WIFI** until stop.
- **Start** controls playback. **Menu + Start** toggles jam REC. A transfer
  can continue while changing pages or playing. The Transfer screen shows
  the address, PIN, QR code, client count and last action.
- The browser lists file sizes and local dates, with 64 entries per page.
  Tap a file to download. Choose files or drop them into the page to send
  them to the selected writable folder. A progress bar follows each upload.
  The browser checks the destination with HEAD and asks **Replace?** if it
  exists. Refresh after finishing a jam or export.
- Server state, PIN and cookies are session-only. Every start uses a new
  port assignment and a fresh PIN. Stop joins the worker and closes its
  sockets. An idle server stops after 900 seconds. An authenticated page
  checks in every 15 seconds for the client count. Check-ins alone cannot
  extend the idle timer. Clients are signed-in browser sessions seen in the
  last 45 seconds, so a closed tab can remain visible briefly.

## Design and limits

The release build selects an up, running private IPv4 address on a
`wl*` interface, falling back to `eth*` or `en*`. It binds just that
address on an OS-assigned port and fails closed if none is available.
The test build selects 127.0.0.1. The accept path allows RFC 1918,
169.254/16 and loopback sources. Each request checks the numeric Host
including port and, when supplied, an exact same-origin Origin.

Only the login page and PIN submission are public. The QR encoder uses
Model 2 version 3-L in byte mode, one Reed-Solomon block and mask 0.
The URL fragment holds the PIN. The login page removes the fragment
from browser history and posts the PIN. Five failed PIN comparisons lock
new logins globally for 60 seconds. Linux `getrandom` supplies the PIN,
128-bit session tokens and temporary names. The server keeps 12 sessions
in memory. Cookies use HttpOnly, SameSite Strict and path /. Responses
disable caching and MIME sniffing. The HTML, CSS and JavaScript are
compiled into the executable. There are no outbound requests or external
assets.

| Data root | Browser access |
| --- | --- |
| `exports/` | Read WAV exports, stems and final jam recordings. Jam temporary files stay hidden. |
| `samples/` | Read and write PCM16 WAVs. Use named files for new samples or keep the original slot filenames when restoring a library. |
| `songs/` | Read and write validated Tumblefly or BRICKSYNTH songs. The picker still uses 01–16 and the shipped names. Uploading does not load or replace the current in-memory song. Normal exit writes autosave. |
| `sounds/` | Read and write My Sounds patches. The existing 4 KiB, 128-patch and unique display name rules apply. |
| `instruments/<name>/` | Read manifests and WAVs in valid instrument folders. No ZIP extraction or instrument upload. |

My Sounds and instrument folders use their actual sibling directories in
the app data folder. The server decodes each component once and rejects
absolute or hidden components, dot traversal, encoded separators, NUL,
control characters and ambiguous delimiters. The root and optional
instrument directory are opened separately with O_DIRECTORY and
O_NOFOLLOW. Only single-link regular files with allowed names are served.
Configuration, sidecars, scripts, binaries and arbitrary subdirectories
are outside the file routes. No delete endpoint exists.

Uploads require Content-Length, at most 200 MiB and at least 1 MiB of
extra free space. Each upload goes to an exclusive hidden file in its
destination directory. The worker syncs it and passes the opened file
to the existing format reader before publishing it with `renameat2`.
RENAME_NOREPLACE protects a new file even if a competing writer wins
during upload. An existing destination also requires an explicit
replacement header. Interrupted, invalid and rejected writes discard the
temporary file. The browser has no recovery or undo for a confirmed
replacement. Back up shared sounds before replacing them.

A low-priority SDL thread uses nonblocking sockets and poll, with six
connection slots, 8 KiB headers, 32 KiB per connection and a 15-second
stall timeout. A single byte range can be closed, open-ended or a suffix.
The worker sleeps 8 ms per file chunk during song playback, live looping
or jam REC. Downloads and uploads share this budget. Listing and serving
a large WAV do not allocate a file-sized buffer.

The worker validates WAVs, decodes up to the existing 8 MiB bank limit,
computes peaks and estimates tempo. One pending decoded sample can wait
for the UI. The UI defers installation during pickers and conflicting
jobs, then updates library metadata, order and the slot map. Replacement
uses the existing queued removal and installation commands and waits for
the audio acknowledgement before freeing retired PCM. My Sounds uploads
trigger a fresh scan. No HTTP code runs on the audio thread. No change
to the render path, song version, persisted preferences or DSP defaults.

WAVs above 8 MiB are validated and stored for transfer only. A full bank
or a numbered filename colliding with another assigned file can also
leave a WAV stored only. A second WAV while a previous import is blocked
can report Library busy. Finish the picker, job or export and retry.
My Sounds still skips duplicate display names and excess patches.
Installing complete mapped instruments remains a card operation.

## Changes by file

| Files | Work |
| --- | --- |
| `src/ui/transfer.c`, `transfer.h` | Address choice, lifecycle, session limits, request routing, storage, polling, pacing and UI handoff |
| `src/ui/http.c`, `http.h` | Bounded HTTP/1.1 parsing, component validation and single-range arithmetic |
| `src/ui/qr.c`, `transfer_page.h` | Original QR encoder and self-contained login and file views |
| `src/ui/editor.c`, `ui.h`, `jobs.c` | Menu actions, controls, worker start, idle reaping and shutdown |
| `src/ui/draw.c`, `small.h` | Menu spacing, two screen sizes, help, hints and background badge |
| `src/ui/library.c`, `my_sounds.c`, `my_sounds.h` | Live sample publication, refresh and descriptor-based patch validation |
| `src/engine/engine.h`, `song.c`, `wav.c`, `bank.c` | Reentrant song tokenization, stream validation, WAV metadata-only check, shared slot numbering and atomic slot-map writer |
| `Makefile`, `tests/transfer.c`, `tests/transfer.py` | Local test server, clock and free-space hooks, parser mutations and HTTP integration tests |
| `tests/ui.c`, `tests/screens.py` | Controller, live bank, replacement, restart, PNGs and menu image check |
| `README.md` | [How to transfer files](../../README.md#wi-fi-file-transfer), safety and storage limits |

## Verification

- [make test](../../build/test.log) and [make sanitize](../../build/sanitize.log)
  passed. Each reused a separate set of engine objects built with the
  corresponding Makefile flags. After the final server refinements,
  [optimized](../../build/transfer-final.log) and
  [ASan + UBSan](../../build/transfer-asan.log) transfer suites passed again.
  The randomized harness ran 100,000 seeded parser mutations per run,
  checked address boundaries and verified a fixed QR matrix hash.
- The loopback tests exercised cookie enforcement, lockout and expiry,
  stale cookies, wrong Host and Origin, idle shutdown, plain and encoded
  traversal, hidden files, NULs, file and directory symlinks, forbidden
  types, delete refusal, size and free-space rejection, invalid bodies,
  interrupted uploads, replacement confirmation, pagination, HEAD and
  byte-exact single ranges including 416 errors. Timer tests advanced a
  test clock. Disk exhaustion used a wrapped free-space query.
- [make ui-test](../../build/ui-final.log) and a separate
  [sanitized controller test](../../build/ui-asan.log) passed using dummy
  SDL and test MIDI. Both layouts exercised the new screen. The controller
  test uploaded and replaced PCM during playback, checked the installed
  audio slot, retirement, persisted mapping, My Sounds refresh, last sent
  name, PIN rotation, manual stop and exit with the server on. Reinitializing
  the UI left Transfer off. The existing four-tile PLAY test measured
  248 peak submissions and 708.9 µs per frame.
- [Headless Chrome](../../build/browser-final.log) at 390 × 844 followed a
  fragment login and listed a jam. Synthetic drag and picker events uploaded
  a song. The progress bar reached completion and the confirmation callback
  exercised cancel and replace. [Browser screenshot](../../build/browser.png).
  The host's [ZBar check](../../build/decode.log) decoded both gamepad screen
  images to the same URL and PIN. This decoder is only a local test aid.
- [Whole-song comparisons](../../build/compare.log) ran the baseline and
  final desktop binaries with the same app data and `--whole --stems`.
  The four shipped songs, two fixtures and generated BRICKSYNTH v1–6
  examples produced 50 byte-identical WAVs, including headers. Demo master
  SHA-256 remained `7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
  Audio goldens stayed `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`.
  The **menu screenshot hash changed** because Transfer appears above Quit.
  I inspected the [menu](../../build/menu.png) and updated just that image
  expectation. All other existing screenshot hashes passed unchanged.

## Desktop audio budget

Native GCC 15.2.0, Intel Core Ultra 9 285HX, CPUs 2 and 4,
`-O3 -fno-math-errno -ffp-contract=off`. The unchanged
[budget test](../../tests/budget.c) renders 20 seconds per case at
48 kHz in 256-frame calls. These are individual workstation runs.
Larger multiples mean faster rendering.

| Workload | [Baseline](../../build/before.log) | [M37 off](../../build/after.log) | [Downloading](../../build/downloading.log) |
| --- | ---: | ---: | ---: |
| Owner as saved | 120.06× | 119.60× | 118.55× |
| Prism Drift | 136.32× | 135.84× | 135.79× |
| Eight heavy tracks + REC + monitor | 45.94× | 45.94× | 45.95× |
| Granular 32 + eight heavy + REC + monitor | 29.56× | 29.47× | 29.16× |
| Full FX + compressor + Note pump | 38.94× | 39.09× | 39.06× |
| Full FX + compressor + Audio pump | 38.82× | 39.02× | 39.08× |
| Eight stereo LOOP Stretch + sends | 155.73× | 156.80× | 157.40× |

The eight-track case used 435.3 ms in each run to the printed precision,
about 2.18% of the audio interval. All three counted 3,650 full blocks,
5,263 attacks and zero REC drops. Variations on the other cases are small
enough that a single trial cannot distinguish them from host load.

The [download trial](../../build/benchmark.log) ran the release-optimized
test server in a separate process on the same CPU pair with its playback
flag set. The loopback client began the benchmark after receiving the
first 32 KiB and had received 132,120,576 bytes when the benchmark ended.
The complete 209,715,200-byte WAV took 52.36 s, about 3.82 MiB/s. Sender
user plus system CPU time from wait4 was 0.370 s, **0.71% of one desktop
core** over the transfer. Client CPU is excluded. SHA-256 matched the
source, `aeb3af65e11c8fee90745d5914830b19130603ac3c05b0763623fc4db4ffdacb`.
This measures the throttled server and desktop rendering under concurrent
load. Callback latency and SD-card contention require the device test.

## Release builds and screenshots

[ELF inspection](../../build/elf.log) showed PIE binaries with the same
three direct dependencies on each target, `libSDL2-2.0.so.0`, `libm.so.6`
and `libc.so.6`.

| Command | Target | Bytes | Highest glibc | Warnings |
| --- | --- | ---: | ---: | ---: |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 | 953,432 | 2.29 | 0 |
| [./build.sh desktop](../../build/desktop.log) | x86-64 | 1,013,200 | 2.29 | 0 |

The screenshots use a stopped loopback test session. `make ui-test`
regenerates them with a new port and PIN. Links under `build/` are ignored
local artifacts.

| View | 1024 × 768 | 640 × 480 |
| --- | --- | --- |
| Off | [Normal](../../build/transfer-off.png) | [Small](../../build/small-transfer-off.png) |
| Running after upload | [Normal](../../build/transfer.png) | [Small](../../build/small-transfer.png) |
| Help | [Normal](../../build/transfer-help.png) | [Small](../../build/small-transfer-help.png) |
| PLAY with WIFI | [Normal](../../build/transfer-background.png) | [Small](../../build/small-transfer-background.png) |

## Handheld checks

1. Does the stock firmware expose Wi-Fi under the expected interface name?
   Verify the correct address with wired LAN also present. Try absent Wi-Fi,
   disconnection, reconnect and a new session on a different subnet.
2. Can phone cameras scan both layouts on the physical display? Try manual
   PIN entry, background tabs, browser downloads and replacement on the
   owner's phone and PC. Confirm the real 15-minute timeout and 60-second
   lockout. Plain HTTP requires a trusted home LAN.
3. Check free space and atomic rename support on the actual SD filesystem,
   especially RENAME_NOREPLACE. Test interrupted uploads, low space and
   simultaneous jam recording on a disposable test data folder. Check
   latency on stop during a sync. Verify imports after a restart.
4. Measure audio and UI CPU, callback P95 and maximum, overruns, REC drops,
   RAM and thermals with eight heavy tracks plus REC during a large transfer.
   Compare to roughly 33% of one audio core, 2.55 ms maximum, zero overruns
   and 7–16% UI. Listen for dropouts and audition replacements.

No device access, deployment, ARM execution, physical audio or MIDI,
external storage, real phone, real network transfer, power-loss test or
listening test. Other historical songs and cross-architecture PCM identity
remain unverified. Platform setup, realtime request, capture selection,
launcher, button configuration, factory assets and `proto/` are unchanged.
Changes are local and uncommitted in `tf-m37`.
