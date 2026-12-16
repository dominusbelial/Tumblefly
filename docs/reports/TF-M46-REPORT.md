<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M46 · Wi-Fi Transfer follows the active IPv4 address

2026-12-15 · Worktree and branch `tf-m46` · Baseline `f0ea30b`

Transfer now follows address changes on its own, including during
background playback. The desktop controller test switched from
192.168.0.117 to 192.168.0.118 with an authenticated upload open.
The connection closed, the incomplete file disappeared, and the old
cookie and PIN both failed at the new address. The new PIN worked.

## Controls and behaviour

- **Menu → Transfer → A** enables Transfer in Simple or Advanced.
  An unavailable private address shows **NO NETWORK - WAITING**, with
  no URL, PIN or QR code. The header shows gold **WAIT** until the server
  starts, then mint **WIFI**. **A** also stops Transfer while waiting.
- **X** checks immediately. While off, it reports the address without
  opening a socket. **Y** opens help. **B** or **Menu** returns to music.
  **Start** and **Menu + Start** retain song playback and jam REC.
- A new address appears on the shared 3.2-second message line. Scan
  again or open the displayed URL and enter the new PIN. Retry interrupted
  transfers. A disconnect followed by the same address also starts a new
  session if the UI observed the loss. A fresh manual start issues a new
  PIN. Checking an unchanged address keeps the listener, PIN, cookies,
  login failure count and lockout deadline.
- Use trusted networks only. HTTP remains unencrypted. Stop Transfer
  before moving to an untrusted network. The server starts off and
  shuts down on exit or after 15 minutes idle, including time waiting.
  Polling and changing addresses do not extend the idle timer.

## Design and file changes

| Files | Changes |
| --- | --- |
| `src/ui/transfer.c`, `src/ui/transfer.h` | Filter private IPv4 interfaces, read default routes, inject discovery data in tests, bind the selected address, and retain idle and login limits across worker lifetimes. |
| `src/ui/jobs.c`, `src/ui/library.c` | Poll, stop, join, wait, retry, bind and notify from the UI jobs loop. Keep completed sample and sound imports queued through a change. |
| `src/ui/editor.c`, `src/ui/ui.h`, `src/ui/draw.c` | Handle X, show waiting and serving states, update the header, help and both hint layouts. |
| `tests/transfer.c` | Test synthetic interfaces, route metrics, flags, private ranges and fallback. Retain the standalone loopback server for `tests/transfer.py`. |
| `tests/ui.c`, `tests/screens.py` | Drive address changes, lockout, interrupted upload, restart, idle expiry, QR and toast assertions with a controlled UI clock. Add four RGB goldens and capture both layouts after rebinding. |
| `README.md` | Explain automatic and manual refresh, the badge, PIN rotation and reconnecting. |

The UI checks at start and every 2,000 ms while enabled. X restarts
the interval. Unsigned tick subtraction handles wraparound. Discovery
uses `getifaddrs` and a local read of `/proc/net/route`, with no DNS.
The lowest-metric usable IPv4 default wins. The fallback is the first
eligible `wl*`, then the first `eth*` or `en*`. Candidates must be up
and running, in RFC 1918 or 169.254/16, and outside loopback and
point-to-point interfaces. A failed interface query is retried without
treating the error as a change of audience.

On a change, the UI signals the worker and joins it before writing a
new URL or PIN. Worker cleanup closes accepted sockets and the listener,
unlinks partial uploads, drops its session table and resets the client
count. Waiting uses no worker or listener. Bind failures retry on the
next check. Login failures and the one-minute lockout survive a same-IP
stop/start. A changed address or observed loss resets them. Successful
login and lockout expiry retain the existing M37 rules.

The release build binds one selected address on an OS-assigned port.
Numeric Host and same-origin Origin checks, private peers, HttpOnly and
SameSite Strict cookies, fixed roots, no-follow traversal, validation,
atomic publication and read-only exports and instruments remain in
place. No HTTP parser or browser page changes were needed.

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/final-test.log) | Passed, including the seeded 100,000 HTTP mutations, route cases, Python loopback suite, render goldens and recording budget. |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan. |
| [make ui-test](../../build/ui.log) and [make sanitize-ui](../../build/sanitize-ui.log) | Both passed with 4,303 label layers, zero collisions or overflows and 127 RGB hashes. |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 1,067,592 bytes, zero warnings. |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 1,139,072 bytes, zero warnings. |
| [ELF inspection](../../build/elf.log) | Both top out at GLIBC_2.29. Direct dependencies remain SDL2, libm and libc. |
| `git diff --check` | Passed. |

The engine suites reused native engine objects compiled separately with
the corresponding optimized or sanitizer flags. The UI suites used the
desktop container, dummy SDL, fakes and local MIDI fixtures. After an
interrupted first verification run, the suites were rerun to completion.
Tests inject interface lists and route text, advertise the simulated
address and connect exclusively to loopback. The UI test checks 1,999
and 2,000 ms, preserves four wrong guesses across a poll and X, verifies
the fifth locks login, and tests a forced address change before the next
poll. It waits for HTTP 100 Continue before changing address during an
upload. Directory removal at teardown also checks for leftover temp files.

### Screenshots and goldens

Links under `build/` are local, ignored artifacts. The test sessions
have stopped. The port and PIN vary on each run.

| Screen | NORMAL 1024×768 | SMALL 640×480 |
| --- | --- | --- |
| Waiting | [Normal](../../build/transfer-waiting.png) | [Small](../../build/small-transfer-waiting.png) |
| New address during PLAY | [Normal](../../build/transfer-new-address.png) | [Small](../../build/small-transfer-new-address.png) |
| New URL, PIN, QR and toast | [Normal](../../build/transfer-rebound.png) | [Small](../../build/small-transfer-rebound.png) |
| Serving before the change | [Normal](../../build/transfer.png) | [Small](../../build/small-transfer.png) |
| Off | [Normal](../../build/transfer-off.png) | [Small](../../build/small-transfer-off.png) |
| Help | [Normal](../../build/transfer-help.png) | [Small](../../build/small-transfer-help.png) |

No existing golden changed. The four new RGB SHA-256 prefixes are
`09177af7f8` and `7dda8acb85` for waiting, and `2b1ea61a6e` and
`94b165f0a5` for the PLAY toast, NORMAL then SMALL. Existing unpinned
Transfer, Transfer-off and Transfer-help captures in both sizes show
the updated controls. The UI test compares the live QR matrix to the
current URL and PIN. An independent [ZBar check](../../build/decode.log)
decoded matching links at both sizes for .117 and .118, and no code
while waiting. ZBar is only a local verification aid.

### Audio and compatibility

No engine, audio callback, song format, preferences or factory data
changed. No version bump. The [baseline](../../build/old.sha) and
[final](../../build/new.sha) desktop releases ran on the same host with
the same samples and `--whole --stems`. All 25 masters and 69 dry stems
matched byte for byte, including WAV headers. Inputs were all seven
shipped songs, both fixtures, generated one-note BRICKSYNTH versions
1–8, and rolls, old-pads, mixed-pads, pass, sticks, arpeg, pump and clip
from the tests. Startup demo SHA-256 remained
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Native PCM goldens remained `c29d9a0b`, `d8ff59a9`, `63078316` and
`8f244947`.

## Desktop performance

Intel Core Ultra 9 285HX, CPUs 2 and 4, GCC 15.2.0 with
`-O3 -fno-math-errno -ffp-contract=off`. Each throughput case in
`tests/budget.c` renders 20 seconds in 256-frame blocks at 48 kHz.
Higher multiples mean faster rendering.

| Workload | [Before](../../build/before.log) | [Final test](../../build/final-test.log) |
| --- | ---: | ---: |
| Owner as saved | 119.80× | 117.62× |
| Prism Drift | 135.57× | 136.01× |
| Eight heavy tracks + REC + monitor | 45.99× | 46.02× |
| Same plus eight live layers | 44.92× | 44.99× |
| Full FX + Motion + 32 Granular voices + REC | 27.25× | 27.22× |
| Full FX + Dialogue + 32 Granular voices + REC | 28.25× | 28.14× |
| Owner arrangement FADE + FX + ramp | 54.56× | 54.53× |

The eight-track workload took 434.9 ms before and 434.6 ms after,
about 2.17% of the audio interval. Both counted 3,650 full blocks,
5,263 attacks and zero recording drops. The four VIEW callback trials
had zero late blocks or drops. Their largest block was 0.461 ms before
and 0.356 ms after. A [separate run](../../build/after.log) overlapping
sanitizer work measured 45.52× on the eight-track workload. The native
benchmark executables matched byte for byte. These small timing
differences are consistent with host load.

The engine benchmark excludes the UI. A [separate timing harness](../../build/discovery.c)
called the production discovery function 500 times on desktop without
opening a listener. [Mean thread CPU](../../build/discovery.log) was
105.59 µs per lookup, approximately 0.0053% of one core at one check
per two seconds. Median wall time was 103.93 µs, P95 112.39 µs and
maximum 387.68 µs. This excludes shutdown and rebinding.

## Device questions and limits

1. Does the Brick expose the expected default route when both Wi-Fi and
   wired networking are active? Check DHCP changes, starting offline,
   roaming, reconnecting and X on both layouts. A switch that retains
   the same IPv4 address with no observed gap is invisible to this poll.
2. Can the owner scan the updated QR on both layouts and reconnect from
   a phone? Verify the old session fails, the waiting badge is clear,
   and an interrupted upload leaves the prior file intact on the card.
3. How long does the UI pause when a change coincides with card I/O?
   Joining the worker can wait for its 100 ms poll or ongoing file work.
   Measure UI and callback CPU, P95, maximum, overruns and REC drops on
   eight heavy tracks during a transfer and address change. Compare to
   the Brick reference of roughly 33% audio, 7–16% UI, 2.55 ms maximum
   and zero overruns.

No handheld, physical audio or MIDI device, external storage, real
network handoff, phone or listening test was used. ARM was built and
inspected only. Cross-architecture PCM identity and historical songs
outside the comparison set remain unverified. Platform setup, launcher,
button mappings, realtime and capture code, and `proto/` are untouched.
Changes remain local and uncommitted in `tf-m46`.
