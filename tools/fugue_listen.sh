#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run after ./build.sh desktop. Keep stem starts aligned to the master.
set -eu
out=build/m62
mkdir -p "$out"
tmp=$(mktemp -d "$PWD/$out/takes.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
for name in bach-fugue repeat; do
    build/desktop/tumblefly --render app/songs/bach-fugue.tfly "$tmp/$name.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2 -T3; do
    cmp "$tmp/bach-fugue$suffix.wav" "$tmp/repeat$suffix.wav"
    mv "$tmp/bach-fugue$suffix.wav" "$out/"
done
cd "$out"
sha256sum bach-fugue*.wav >takes.sha256
ffmpeg -nostats -i bach-fugue.wav -af ebur128=peak=true:framelog=verbose -f null - 2>meter.log
grep -E 'I: |LRA: |Peak: ' meter.log
