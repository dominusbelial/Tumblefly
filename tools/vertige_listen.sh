#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run after ./build.sh desktop.
set -eu
out=build/m59
mkdir -p "$out"
tmp=$(mktemp -d "$out/takes.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
for take in le-vertige repeat; do
    build/desktop/tumblefly --render app/songs/le-vertige.tfly "$tmp/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2; do
    cmp "$tmp/le-vertige$suffix.wav" "$tmp/repeat$suffix.wav"
    mv "$tmp/le-vertige$suffix.wav" "$out/"
done
(cd "$out" && sha256sum le-vertige*.wav >takes.sha256)
ffmpeg -nostats -i "$out/le-vertige.wav" -af ebur128=peak=true:framelog=verbose \
    -f null - 2>"$out/meter.log"
grep -E 'I: |LRA: |Peak: ' "$out/meter.log"
