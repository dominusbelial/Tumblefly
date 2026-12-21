<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Testing Tumblefly on another handheld

Use a Linux aarch64 userspace with SDL2, glibc and a writable card.
The ARM CPU alone does not tell you whether the firmware runs 64-bit apps.
Start with the [package for your firmware](../README.md#install).

1. Back up the data folder. Try a fresh launch, then restart after changing
   a setting and saving a song. Confirm that your bank and settings survive
   an update. Keep the launcher log from each run.
2. Check the reported output dimensions and AUTO choice. Try both overrides
   with **A** on **Menu → Display Size**. Look for centred bars, readable hints,
   complete pickers and a visible selection. In SMALL add tracks up to T8,
   mute it and cross tile pages with the D-pad. Tap L/R to change tabs,
   then hold a shoulder with up/down to jump through SOUND or FX.
   Check Menu + Up for both a tap and a hold, then record and export.
3. Try Start, Menu, Select and both shoulders. Report SDL's controller
   name, GUID and which printed labels disagree. Test the wizard too.
   Prefer an upstream SDL mapping or a local database next to the binary.
4. Listen for dropouts during playback and jam recording. Collect the
   callback log, CPU meter, P95, maximum and drops. Check input with
   nothing connected, then an available mic or USB interface. Use headphones
   before monitoring. Try MIDI only if you have a suitable device.
5. Quit normally. Check that the frontend returns, audio still works and
   the firmware's power settings are unchanged.

Open a GitHub issue with the device, firmware version, architecture, SDL
version, output size, package or commit, steps, expected result and actual
result. Attach a photo or screenshot and a redacted log. Share a minimal
song only if you have permission to distribute it.

## Brick Pro output compressor

Linux `BRICK` builds check the stock A133 device-tree property
`/sys/firmware/devicetree/base/soc@03000000/codec@0x05096000/dacdrc_cfg`.
Only a nonzero big-endian u32 enables the control. Other builds and devices
without that configuration skip it. With **OFF**, the app maps the 4 KiB
codec page at physical `0x05096000` through `/dev/mem`. It requires DAP
enable (bit 31) and clears only DRC enable (bit 29) in `DAC_DAP_CTL`
at offset `0xF0`. The firmware’s parameters and mixer settings stay intact.
Check the launcher log if access fails or the firmware turns DRC back on.

The main thread checks after playback opens and once a second while **OFF**.
Choosing **DEVICE** or quitting normally (including SIGTERM, SIGINT and SIGHUP)
sets bit 29 again only if Tumblefly cleared it and DAP remains enabled.
A crash or `kill -9` can leave compression off until reboot.

## Contributing

Run `make test`, `make sanitize`, `./build.sh`, `./build.sh desktop`,
`make ui-test` and `make packages`. The last command uses Python 3,
ShellCheck and binutils. The UI tests write `build/small-*.png` and
`build/layout-*.png` using software SDL. A desktop run can use a separate
`TUMBLEFLY_DATA` directory containing copies of `app/songs` and
`app/samples`. For automated runs use dummy SDL drivers and point
`TUMBLEFLY_MIDI_GLOB` at an empty test directory or fake nodes.

Send a focused pull request to main with the test results, firmware details
and before/after screenshots for UI changes. Keep device policies in the
launcher, reuse runtime detection and include a regression test. Preserve
manual maps, songs and sample slots. Add GPL-3.0-or-later SPDX headers to
new source files. Pull requests and manual builds produce downloadable
archives. Only a pushed `v*` tag publishes them to a release.
