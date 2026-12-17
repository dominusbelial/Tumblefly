<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# TF-M58 · Android planning evidence

17 December 2026 · `tf-m58` at `ec53e44`

[TF-M58-PLAN.md](../plans/TF-M58-PLAN.md) contains the architecture, control sketches, market research, costs, distribution choices, release gates and owner decisions. This report records the tests behind the plan. These are the only two deliverable files. No source, test, song, device map, workflow, launcher or format changes. No app screens added. The [ASCII studies](../../build/m58/layouts.txt) are also inline in the plan. Build links below refer to ignored local evidence only.

## What built

* Docker image `tumblefly-m58`, JDK 17, NDK r28c, SDL 2.32.10 android-project Java and ndk-build sources, platform 36 and build-tools 35.0.0. Built a private copy of the desktop C file set with a sibling SDL2 include alias. Packaged via aapt2, javac, d8, ZIP and zipalign. No Gradle build or AAB was attempted. No signing material used.
* [First compile](../../build/m58/native.log) stopped at ui/transfer.c:354 because renameat2 was undeclared in this API 29 build. Replaced the throwaway server with disabled functions. Preserving the original no-overwrite guarantee needs a real replacement. SDL's Android base-path function returns NULL. The throwaway main uses internal files and enables joystick input. The Activity copies factory songs and WAVs from assets. In the app.c copy the Linux scheduling branch is excluded and the multi-megabyte UI object moved to static storage. This is a link and packaging probe. Linux MIDI probing and other incomplete paths remain in the throwaway APK.
* [Relink](../../build/m58/native2.log) succeeded. The original build logged Clang misleading indentation at editor.c:1206 and SDL warnings for integer narrowing and deprecated ASensorManager_getInstance. The first Java compile failed on non-ASCII SDL comments. Explicit UTF-8 worked with a Java deprecation note. After an initial platform 35 package the [final package](../../build/m58/apk36.log) reports min 29, target 36. The APK contains classes.dex, libmain.so with exported SDL_main, libSDL2.so and DEMO. Both libraries have 0x4000 LOAD alignment and zipalign -c -P 16 4 passed. [Unsigned APK](../../build/m58/apk/m58-unsigned.apk) is 2,747,171 bytes, SHA-256 `8c89e32b4fa28f026aa5808070ad1d92c810fe73a0d43d1d4d7d97d89aea0a1b`. Do not distribute or treat it as installable.
* [ELF and static stack reports](../../build/m58/elf.log) after the move put run_app at 672 bytes, callback at 37,472 and history_record at 213,680. These exclude callees. Measure full stack peaks before enabling a low-latency callback.
* No /dev/kvm. No Android Activity execution, framework emulator, physical device, real MIDI or live audio. Desktop [offline render](../../build/m58/demo.log) produced 102,857 frames, stereo 48 kHz 16-bit and three stems. The Bullseye desktop toolchain has its own PCM result as expected from the workflow's libm warning.

## Offline render parity

Built an isolated CLI using the offline path of main.c, explicit data root and unchanged engine sources, with the same optimization and contraction flags. Used static NDK API 29 Bionic executables inside `tumblefly-m58-emu`, arm64 via qemu-aarch64 user mode and x86_64 on the host CPU. This runs the target math and file code without an Android framework or APK launch. No latency inference follows. Used the same starting files and the tests/test.c FNV calculation over decoded PCM16.

| Startup DEMO, 102,857 stereo frames | PCM16 hash |
|---|---|
| Ubuntu 26.04 GCC 15.2, glibc 2.43 golden | `63078316` |
| NDK Clang targeting host glibc | `63078316` |
| Bullseye GCC Linux arm64 Cortex-A53, static under QEMU | `63078316` |
| Bullseye GCC Linux x86_64 desktop | `0401fb55` |
| NDK Android arm64 and x86_64 | `fac24714` |
| NDK trial with tanf evaluated via double tan and rounded back to float | `63078316` |

Stock Android disagreed with reference on **12 of 205,714 master channel samples**, all by one 16-bit step. T1, T2 and T3 had 4, 14 and 0 differences. With all substitutions off, a linker-wrapped x86_64 control reproduced the stock result. Replacing just tanf restored this master and three stems. Individual expf, exp2f and sinf substitutions did not change this master. See the filter coefficient at [engine.c](../../src/engine/engine.c#L84) and [throwaway experiment](../../build/m58/experiment.c). This isolates a sensitivity in DEMO. Other workloads still need separate verification.

**A short green test would have missed the remaining problem.** The [opening comparison](../../build/m58/starts.log) covered two seconds of 24-bit 48 kHz audio from all 13 songs and both fixtures, plus the complete 16-bit DEMO. Both Android ABIs agreed across all 94 WAVs. The stock Android builds differed from host on 24. With the tanf experiment all 94 matched across both ABIs and host. [SHA-256 by file](../../build/m58/starts.tsv)

Then I compared full 24-bit, 48 kHz WAVs, all 15 masters and 75 stems on **x86_64**. The complete set includes legacy BRICKSYNTH inputs from the checkout. No synthetic v1/2/4 corpus was added in this pass.

| Compared to [host manifest](../../build/m58/whole/render-host/manifest) | Identical masters | Identical stems | Total |
|---|---:|---:|---:|
| [Stock NDK](../../build/m58/whole/render-x86_64/manifest) | 1/15 | 35/75 | 36/90 |
| [NDK tanf trial](../../build/m58/whole/compare-x86_64/manifest) | 14/15 | 73/75 | 87/90 |

The remaining [differences](../../build/m58/whole.log) were motion.tfly and its T2 and T3 stems. The first master mismatch is frame 411,358, around 8.57 s. 1,872,422 of 2,880,000 channel samples change, with maximum absolute difference 2,320,220 in signed 24-bit units. The [full arm64 tangent trial](../../build/m58/narrow/arm.log) reproduced that same divergent master and all five trial stems. Small rounding tolerances cannot account for the resulting audible-scale differences.

**Localization.** In a diagnostic copy I captured host sin/cos results just in the [double-pendulum derivative](../../src/engine/motion.c#L86), then replayed those results only for bit-matched inputs at that call site alongside the tanf trial. [All 720,000 calls matched in order](../../build/m58/narrow/ndk.log), with 22,766 differing native results along that reference trajectory. The full x86_64 MOTION master and all five stems then matched byte for byte. This experiment depends on a specific input trace and cannot ship. No fix was applied to the engine. Keep the launch gate closed until a general compatible math path passes long renders without traces, on actual Android ABIs and A53, preserving the reference goldens and budget.

## Linux checks

The engine suites ran from clean local archives of the same HEAD in separate ignored build directories. SDL tests used dummy drivers, fakes and pipes.

| Check | Result |
|---|---|
| [make test](../../build/m58/test.log) | Passed, PCM goldens c29d9a0b, d8ff59a9 and 63078316 |
| [make sanitize](../../build/m58/sanitize.log) | Passed with ASan and UBSan, same three goldens |
| [make ui-test](../../build/m58/ui.log) | Passed, 5,301 label layers, zero collisions and overflows |
| [./build.sh](../../build/m58/brick.log) and [./build.sh desktop](../../build/m58/desktop.log) | Passed without warnings. AArch64 ELF needs SDL2, libm and libc, maximum GLIBC_2.29. |

Standalone [tests/budget.c](../../tests/budget.c) on Core Ultra 9 285HX, GCC 15.2, CPU 6, one run each using the same unchanged binary with the normal optimized flags. The initial attempt lacked build/record-fixture. I created the normal fixture directory and reran successfully. Other tests ran concurrently. Rows for VIEW use the mean of two reported means and the larger maximum within each run.

| Workload | [Before](../../build/m58/before.log) | [After](../../build/m58/after.log) |
|---|---:|---:|
| Owner fixture, × real time | 112.40 | 121.45 |
| Budget demo (Prism Drift), × | 123.54 | 134.03 |
| Worst 8 tracks + REC + monitor, × | 42.06 | 43.77 |
| REC + monitor, VIEW off, mean / max µs | 124.23 / 150 | 116.25 / 141 |
| REC + monitor, VIEW on, mean / max µs | 123.45 / 174 | 116.00 / 149 |
| VIEW on/off late callbacks and drops | 0 / 0 | 0 / 0 |

The measurements show run variation. No speed improvement can be attributed to a documentation change. Open hardware checks include A53 timing and RSS, wired contact-to-sound p95 and loopback, heat, XRuns, 16 KiB runtime, USB/BLE attach and removal, mapping, process death, mic routing, touch ergonomics and motion calibration. No store account, pricing checkout, trademark clearance, upload or release was performed.
