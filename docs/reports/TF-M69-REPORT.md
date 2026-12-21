# TF-M69 · Brick Pro hardware compressor

Implemented on `tf-m69` from `875f70f`. **Acceptance remains open.** Docker access and loopback sockets were denied in this sandbox. The local fallback checks below cover the feature, but the release builds, full suites and physical Brick verification remain outstanding. Changes are uncommitted because the worktree's Git metadata is read-only.

## Changes

| Files | Behaviour |
| --- | --- |
| `src/platform/codec_drc.c`, `src/platform/codec_drc.h` | Detect the configured A133 DAC, map its page lazily, update only bit 29, track ownership, poll, log and restore. Builds without both Linux and `BRICK` use stubs. |
| `src/platform/app.c`, `src/platform/setup.c`, `src/platform/setup.h` | Load preferences before opening playback. Apply immediately after the successful output open, including the ALSA fallback. Service the codec in the main loop and both modal button setup loops. Restore before closing playback. |
| `src/ui/ui.h`, `src/ui/record.c`, `src/ui/editor.c`, `src/ui/draw.c` | Persist `hw_compressor off\|device` in `settings.cfg`. Missing and unknown values select OFF. The conditional System row follows Display Size. A applies and saves once. The hint shows OFF or DEVICE. Y then Right shows page help. Hidden rows are skipped in both directions and across columns. |
| `Makefile`, `tests/codec_drc.c`, `tests/ui.c`, `tests/screens.py` | Add fake-register checks to `make test`, exercise menu navigation, prefs and immediate changes at both sizes, and capture OFF, DEVICE and help. Test builds replace detection and mapping at compile time. |
| `README.md`, `docs/MANUAL.md`, `docs/PORTING.md`, this report | Document the default, reason, hardware contract and recovery. |

No changes under `app/songs/` or `src/engine/`. The render callback, presets, mixer, capture and export code are unchanged.

## Scheduling and failures

- On Linux with `BRICK`, look for a nonzero four-byte big-endian `dacdrc_cfg` at the exact path below. A missing or zero property quietly hides the row. Other read errors and malformed values log once. None of these cases opens `/dev/mem`.
- DEVICE at startup leaves the register unmapped. OFF opens `/dev/mem` with read/write, synchronous and close-on-exec flags, maps 4096 bytes shared at `0x05096000`, then closes the descriptor. Permission, open or mapping failure logs once and disables the feature for this run. Audio continues. A failed settings save uses the existing settings warning and the live selection remains in effect.
- Each write uses the current volatile 32-bit value at offset `0xF0`. With DAP bit 31 clear, skip the write and warn once. Subsequent OFF checks can recover if DAP returns. DEVICE or clean exit sets bit 29 only if the app cleared it and DAP is enabled. If DAP stays disabled, restoration is skipped. Exit releases the mapping.
- The main thread polls only with playback open and OFF selected. Unsigned SDL tick differences enforce at least 1,000 ms between periodic reads, including across wraparound. A new playback open or an explicit OFF selection checks immediately and resets that interval. There is one output open site today. Capture opens do not trigger this work. A re-enable is cleared immediately on observation. The log records Unix time and a cumulative count, limited to one line per second including rapid reopens.
- On detected hardware SIGTERM, SIGINT and SIGHUP only set a `sig_atomic_t` flag. The event loops unwind through ordinary audio and MIDI cleanup. A crash or `kill -9` may leave DRC off until reboot.

## Verification

| Check | Result |
| --- | --- |
| `make codec-drc-test`, `make readme-check`, `git diff --check` | Passed. 404 local links checked. The register test also passed ASan and UBSan with leak detection disabled because LeakSanitizer could not run under ptrace. |
| Production mapping code | A local host harness wrapped file and memory calls. Missing, malformed and zero properties made no memory accesses. Simulated open and mmap failures were handled. The successful case checked flags, page address, all 1,024 words and unmap. Clang produced an AArch64 codec object with host header substitutions. This does not verify target linkage or ABI. |
| `./build.sh brick`, `./build.sh desktop`, `make ui-test` | Blocked by Docker socket permission denial. Native SDL2 development headers were absent and package download failed. |
| Desktop fallback | GCC 15.2 linked the installed SDL2 classic runtime using temporary SDL declarations under `build/m69/`. Existing MIDI writer warnings appeared. Dummy SDL demo passed with zero callback overruns. `make usb-cli-test` passed including Standard master and stem equality. A separate dummy-SDL host build with a fake DAC returned `0xa0000000` after demo expiry, TERM, INT and HUP. |
| `make -j10 test` | The transfer C checks passed. The Python integration test stopped at loopback bind. Creating an IPv4 socket independently returned EPERM. The [rerun](../../build/m69/test-local.log) with `make -j10 test -o transfer-test` passed. The three PCM hashes stayed at `c29d9a0b`, `d8ff59a9` and startup `63078316`. |
| UI fallback | A temporary copy omitted the socket-dependent transfer test. 5,569 label layers, zero collisions or overflows. UI smoke, ALSA fallback, MIDI PTY and draw-call checks passed. Of 409 non-transfer pixel goldens checked, 387 matched and 22 differed. All 22 mismatches reproduced byte-for-byte on unchanged `875f70f` with the same local runtime. No golden was changed. |

[OFF](../../build/compressor-off.png) · [DEVICE](../../build/compressor-device.png) · [Help](../../build/compressor-help.png) · [Small OFF](../../build/small-compressor-off.png) · [Small DEVICE](../../build/small-compressor-device.png) · [Small help](../../build/small-compressor-help.png)

## Brick verification for Claude

1. On the normal build host, run `make test`, `./build.sh desktop`, `make ui-test`, `make usb-cli-test` and `./build.sh brick`. Use the newly cross-built `build/Tumblefly/tumblefly`. With the app stopped, back up the installed executable and `settings.cfg` in the card's `Apps/Tumblefly/` directory. Replace only the executable and retain its execute permission. Leave songs, samples and the button map in place.
2. In a root shell on the stock Brick Pro, run the following read-only checks. Use the owner's existing mmap reader at the same address if BusyBox lacks the devmem applet. Do not supply a write value.

   ```sh
   od -An -tx1 /sys/firmware/devicetree/base/soc@03000000/codec@0x05096000/dacdrc_cfg
   read_dac() { busybox devmem 0x050960f0 32; }
   read_dac
   ```

   Expect `00 00 00 02` and `0xa0000000`. Start from a stock reboot if the bit was left off previously. The app preserves an already-off bit.
3. With no `hw_compressor` entry in the test settings, launch **Apps → Tumblefly** and press **Start**. Run `read_dac` again. Expect `0x80000000`. Tap **Menu**, find **System → HW Compressor** just below Display Size and check the **OFF** hint. Press **Y**, then **Right** for menu help and **B** to return.
4. Press **A** once. Expect **DEVICE**, `0xa0000000` immediately and `hw_compressor device` in the app's `settings.cfg`. Listen to the same passage. Hold **Menu** for one second, confirm with **A**, then relaunch. DEVICE should persist with the stock register. Switch back to OFF and check for `hw_compressor off` and `0x80000000`.
5. While OFF, load another song, try volume buttons and enter and leave button setup. Run `read_dac` again after each action and again after two seconds. Save the app's `log.txt` before relaunch. Compare any `codec DRC re-enabled` timestamps with the actions. If the firmware re-enables DRC, expect bit 29 clear again on the next poll. A run without a firmware event cannot confirm the trigger.
6. Quit normally from OFF and verify `0xa0000000`. In three fresh OFF runs, verify a single app PID with `pidof tumblefly`, then send `kill -TERM PID`, `kill -INT PID` or `kill -HUP PID` to that process, one per run. Wait for the app to exit and check for `0xa0000000` each time. Preserve logs before launching again. Restore the owner's settings after testing.

## Owner decision after device listening (2026-12-21, applied by Claude)

The owner compared both states on the Brick and preferred the firmware compressor ("I could hear the punchy
lines"). The default is now **DEVICE**: the preference is stored as `hw_compressor_off` (missing or unknown
values select DEVICE), MANUAL and README describe OFF as the choice that matches exports, and the UI test
covers missing, unknown and `off` values. With DEVICE at startup the register is never mapped.
