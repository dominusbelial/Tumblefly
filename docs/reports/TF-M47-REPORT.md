<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M47 · Renew the Wi-Fi address after a network switch

2026-12-15 · `tf-m47` · Baseline `e978118`

**BusyBox 1.27.2 kept the wrong address for the full seven seconds
observed on LAN B.** Tumblefly's DHCP code then obtained an address
on B in **0.14 seconds** with the same client PID. This was an isolated
Docker test with two real DHCP servers. The TrimUI hardware and firmware
still need a handoff test.

## Controls

- **Menu → Transfer → A** enables Transfer. Watching continues during
  background playback and while waiting for an address. **A** stops it.
  Opening the page alone leaves it off.
- **Tap X** to check the current address immediately. This still works
  while off and does not start a server.
- **Hold X for 0.6 seconds** on the active Transfer page to request a
  fresh lease on stock TrimUI. A hold fires once, including when the
  release arrives before the next frame. It does not also perform a tap.
  **Y** opens help and **B** returns to music.
- Automatic and manual requests share a 30-second limit. A second switch
  waits for the remaining time. A manual request during that window
  shows a wait message. If no address is available about 15 seconds
  after a request, or renewal is unavailable, turn Wi-Fi off and on.
- On a changed address, scan the new QR or enter the new URL and PIN.
  Old sessions end. Retry interrupted uploads. Use only trusted networks
  because HTTP is unencrypted.

## Design and files

| Files | Change |
| --- | --- |
| `src/ui/transfer.c`, `transfer.h` | Keep the interface belonging to the selected IPv4 address. With no usable address, retain a single unambiguous live wireless interface for renewal. Publish HTTP worker completion. |
| `src/ui/dhcp.c`, `dhcp.h` | Stock checks, link counter, supplicant status, client identification, grace period, signals, cooldown, timeout and test inputs. |
| `src/ui/jobs.c`, `library.c` | Dispatch the Wi-Fi job at the existing address checks and collect its message. Reap workers on later frames during rebind and stop. Discard outgoing listener notices while retaining completed imports. |
| `src/ui/editor.c`, `ui.h`, `draw.c` | Distinguish a tap from a hold, show renewal controls and update help. Fit the full unavailable message on SMALL. |
| `Makefile`, `tests/transfer.c` | Link and exercise the DHCP code in the standalone transfer suite. |
| `tests/ui.c`, `tests/screens.py` | Exercise real button edges, jobs, authentication and address changes with fake time and network data. Capture and check both layouts. |
| `tests/dhcp.sh` | Run the production DHCP code against a BusyBox client and two servers on isolated virtual LANs. |
| `README.md` | Document the saved-network issue, controls, timing and Wi-Fi fallback. |

The UI samples the selected network on start, every two seconds and
on X. A short-lived worker owns the DHCP state. A normal check reads
`carrier_changes` and verifies the known client. A higher count starts
a six-second grace period. A further edge restarts it. A different
client, interface, counter reset or fresh IPv4 address establishes a
new baseline. If MainUI restarts the client there is no nudge.

The worker reads the SSID at baseline and checks it again after the
grace period. It sends `STATUS` on a connected, nonblocking Unix
datagram socket, waits up to 25 ms and removes its private socket and
directory under `/tmp`. Equal readable SSIDs suppress renewal even when
the BSSID changes. With a missing, timed-out or unusable reply, the
carrier change and unchanged client identity suffice. This fallback
cannot distinguish a same-network reconnect from a switch. Missing
carrier data disables automatic detection. Hold X needs no link event.

Renewal requires the Brick build, root, the stock launcher's TrimUI
library path, no alternate package data directory, and
`/etc/wifi/sockets`. NextUI and PortMaster set `TUMBLEFLY_DATA`.
The worker rejects wired interfaces, NetworkManager, connmand and
ambiguous clients. It checks the root-owned process, installed BusyBox
or udhcpc executable path, exact argv[0] basename, and a separate,
unique `-i <selected interface>` in the NUL-delimited command line.
It rescans before release and verifies the PID, start tick, executable
and arguments immediately before each signal. The pair is SIGUSR2,
a 5 ms worker delay, then SIGUSR1. Cancellation prevents a new release.
Once released, the worker completes the pair if the same client still
exists. There is no daemon launch, termination, restart or configuration
write. The stock kernel's numeric PID signal operation leaves a small
race between the final identity check and the system call.

Address changes and stop now request HTTP shutdown and let the UI keep
drawing through the worker's poll or file I/O. Only after cleanup can a
new listener start. Rebinding takes a fresh address snapshot. Manual
stop and idle expiry clear the switch state but retain the cooldown.
Exit joins remaining workers. The M37 private binding, PIN lockout,
origin checks, upload validation and 15-minute idle policy remain in
place. No DHCP work runs in the audio callback.

## Real-client proof

Run [tests/dhcp.sh](../../tests/dhcp.sh) from the repository root
after `./build.sh desktop`. It builds `tumblefly-dhcp`, runs with
`--network none --cap-add NET_ADMIN` and no host mounts, and moves the
peer of a virtual wlan0 between two bridges. The client event script
clears and sets the interface address inside the container. The harness
drives the poll timestamps and simulates the stock launch environment.
An empty temporary socket directory exercises the missing-SSID path.
The production code reads real sysfs and procfs and sends both signals.
The clock below starts immediately before requesting the post-grace
check. It excludes detection and the grace period.

[Run log](../../build/dhcp-final.log)

```text
sha256:d750073b54b76d9978ed997aec54c789834addc35be890f82aac7ed95541ad04
BusyBox v1.27.2 (2017-11-01 22:58:00 UTC) multi-call binary.
udhcpd: started, v1.27.2
udhcpd: started, v1.27.2
udhcpc: started, v1.27.2
deconfig
udhcpc: sending discover
udhcpd: sending OFFER of 10.47.1.100
udhcpc: sending select for 10.47.1.100
udhcpd: sending ACK to 10.47.1.100
udhcpc: lease of 10.47.1.100 obtained, lease time 3600
bound 10.47.1.100
LAN A: PID 39, 10.47.1.100/24
Tracking udhcpc PID 39, carrier_changes=2
LAN B after 7s: PID 39, 10.47.1.100/24, carrier_changes=4
Sending USR2, then USR1 after 5 ms
udhcpc: unicasting a release of 10.47.1.100 to 10.47.1.1
udhcpc: sending release
udhcpc: entering released state
deconfig
udhcpc: performing DHCP renew
NEW NETWORK - ASKING FOR ADDRESS
udhcpc: sending discover
udhcpd: sending OFFER of 10.47.2.100
udhcpc: sending select for 10.47.2.100
udhcpd: sending ACK to 10.47.2.100
udhcpc: lease of 10.47.2.100 obtained, lease time 3600
bound 10.47.2.100
LAN B: PID 39, 10.47.2.100/24
New address in 0.14 seconds
```

## Verification

| Check | Result |
| --- | --- |
| [make test](../../build/test.log) | Passed, including HTTP mutations, loopback, engine goldens and budget. |
| [make sanitize](../../build/sanitize.log) | Passed under ASan and UBSan. |
| [make ui-test](../../build/ui-final.log) and [make sanitize-ui](../../build/sanitize-ui.log) | Passed with 4,321 label layers, zero collisions or overflows and 141 RGB hashes. |
| [Transfer](../../build/transfer-final.log) and [sanitized Transfer](../../build/transfer-asan.log) | Passed, including 100,000 seeded HTTP mutations and the existing Python suite. |
| [./build.sh](../../build/arm.log) | AArch64 Cortex-A53 PIE, 1,076,472 bytes, zero warnings. |
| [./build.sh desktop](../../build/desktop.log) | x86-64 PIE, 1,143,344 bytes, zero warnings. |
| [ELF inspection](../../build/elf.log) | Highest version GLIBC_2.29 on both. Direct dependencies remain SDL2, libm and libc. |
| ShellCheck and `git diff --check` | Passed. |

Native tests reused separate engine objects built with the Makefile's
optimized and sanitizer flags. The UI ran in the desktop container with
dummy SDL and local fixtures. After adding a guard for an initial lease
arriving during grace, I repeated both Transfer suites, the optimized
UI suite, both builds, the render comparison and the Docker proof.

Tests cover the exact grace and cooldown boundaries, clock wrap,
PID replacement and reuse, malformed or missing status, carrier read
failure, other interfaces, shell arguments, truncated command lines,
duplicate clients, a disappearing PID, a replacement between signals,
and non-stock or non-root operation. The controller tests cover 599
and 600 ms, release without a frame, a background switch, delayed and
absent addresses, no DHCP reads while off, rapid stop/start, lockout,
PIN rotation, old cookies and partial upload cleanup.

A separate [Unix socket check](../../build/wpa-test.log) redirected
only the control directory to a local fixture. It read a valid SSID,
rejected garbage, returned unknown for a missing socket, and timed
out in 25.139 ms on the silent peer. It verified private directory
permissions and cleanup. A real wpa_supplicant was not used.

### Screenshots

These are local ignored PNGs. The test listeners have stopped.
The only changed existing hashes are `transfer-waiting` and
`small-transfer-waiting`, both for the hint bar. The two existing
new-address hashes stayed unchanged. Fourteen new hashes cover the
six messages and help in NORMAL and SMALL.

| Screen | NORMAL 1024×768 | SMALL 640×480 |
| --- | --- | --- |
| Hold X hint | [Normal](../../build/transfer-waiting.png) | [Small](../../build/small-transfer-waiting.png) |
| Background switch | [Normal](../../build/transfer-switch.png) | [Small](../../build/small-transfer-switch.png) |
| Manual request | [Normal](../../build/transfer-renew.png) | [Small](../../build/small-transfer-renew.png) |
| No address | [Normal](../../build/transfer-no-address.png) | [Small](../../build/small-transfer-no-address.png) |
| Unsupported stack | [Normal](../../build/transfer-unavailable.png) | [Small](../../build/small-transfer-unavailable.png) |
| Cooldown | [Normal](../../build/transfer-cooldown.png) | [Small](../../build/small-transfer-cooldown.png) |
| Hold while off | [Normal](../../build/transfer-start-first.png) | [Small](../../build/small-transfer-start-first.png) |
| Help | [Normal](../../build/transfer-help.png) | [Small](../../build/small-transfer-help.png) |
| New address, QR and PIN | [Normal](../../build/transfer-rebound.png) | [Small](../../build/small-transfer-rebound.png) |

### Compatibility and desktop CPU

No engine, format, preference, sample, factory song or version change.
The [baseline](../../build/old.sha) and [final](../../build/new.sha)
desktop builds rendered all seven shipped songs, both fixtures, generated
BRICKSYNTH versions 1–8 and eight test songs with `--whole --stems`.
All **25 masters and 69 stems** matched byte for byte, including headers.
The extra songs were rolls, old-pads, mixed-pads, pass, sticks, arpeg,
pump and clip. Demo master SHA-256 remained
`7a13e999cdf9228c3dfcc2b94a12b78538602e051d6a647e5f4028d35df27342`.
Native PCM hashes stayed `c29d9a0b`, `d8ff59a9`, `63078316` and `8f244947`.

[tests/budget.c](../../tests/budget.c) ran on an Intel Core Ultra 9
285HX, CPUs 2 and 4, GCC 15.2.0, `-O3 -fno-math-errno -ffp-contract=off`.
The throughput cases render 20 seconds at 48 kHz in 256-frame blocks.
Higher multiples indicate faster rendering.

| Workload | [Before](../../build/before.log) | [After](../../build/after.log) |
| --- | ---: | ---: |
| Owner as saved | 117.30× | 111.78× |
| Prism Drift | 135.94× | 134.13× |
| Eight heavy tracks + REC + monitor | 45.87× | 45.91× |
| Same plus eight live layers | 45.15× | 44.62× |
| Full FX + Motion + 32 Granular voices + REC | 27.49× | 26.22× |
| Full FX + Dialogue + 32 Granular voices + REC | 28.42× | 27.69× |
| Owner arrangement FADE + FX + ramp | 54.61× | 53.93× |

Eight heavy tracks took 436.0 ms before and 435.6 ms after, about
2.18% of the interval. Both runs recorded 3,650 full blocks, 5,263
attacks and zero drops. Four VIEW callback trials had zero late blocks
or drops, with largest blocks of 0.651 and 0.428 ms respectively.
The benchmark binaries were byte-identical. The after run overlapped
sanitizer work and the benchmark excludes UI costs.

A [separate desktop harness](../../build/poll.c) measured discovery,
dispatch and completed-worker collection for 500 checks in a networkless
container, using a simulated interface name and no client. [Mean UI CPU](../../build/poll.log)
was 69.97 µs per check. Wall time was 77.05 µs median, 97.62 µs P95
and 174.59 µs maximum. This excludes worker execution, binding, real
traffic and device scheduling.

## Device questions and limits

1. Does the stock launcher expose the expected library path, BusyBox
   executable and client arguments? Verify home → another network →
   saved home with Transfer running in the background, including a
   MainUI client restart and a same-SSID reconnect.
2. Does hold X recover a stale address already present when Transfer
   starts? Automatic detection needs a prior observation. If the address
   stays identical with no observed gap, M46 keeps the current session.
   Check the QR, reconnect and fallback instructions on both layouts.
3. Measure UI and audio CPU, P95, maximum, overruns and recording drops
   during a handoff with eight heavy tracks, REC and an active upload.
   Compare with the Brick reference of roughly 33% audio, 7–16% UI,
   2.55 ms maximum and zero overruns.

No handheld, real audio or MIDI device, external storage, physical
Wi-Fi handoff or phone was used. ARM was built and inspected only.
Device timing, listening, cross-architecture PCM identity and historical
songs outside the comparison set remain unverified. The protected
platform code, launcher, mappings, capture path and `proto/` are unchanged.
