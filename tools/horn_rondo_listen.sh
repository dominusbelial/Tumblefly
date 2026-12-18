#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run ./build.sh desktop first.
set -eu
out=build/m63
mkdir -p "$out"
scratch=$(mktemp -d "$out/takes.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
for take in horn-rondo repeat; do
    build/desktop/tumblefly --render app/songs/horn-rondo.tfly "$scratch/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2 -T3 -T4 -T5 -T6 -T7; do
    name=horn-rondo$suffix
    cmp "$scratch/$name.wav" "$scratch/repeat$suffix.wav"
    mv "$scratch/$name.wav" "$out/"
    ffmpeg -nostats -i "$out/$name.wav" -af ebur128=peak=true:framelog=verbose \
        -f null - 2>"$out/$name.log"
    echo "$name"
    grep -E 'I: |LRA: |Peak: ' "$out/$name.log"
done
(cd "$out" && sha256sum horn-rondo*.wav >takes.sha256)
