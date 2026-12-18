#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
out=build/m65
mkdir -p "$out"
scratch=$(mktemp -d "$out/takes.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
for take in goldberg-1 repeat; do
    build/desktop/tumblefly --render app/songs/goldberg-1.tfly "$scratch/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2; do
    cmp "$scratch/goldberg-1$suffix.wav" "$scratch/repeat$suffix.wav"
    mv "$scratch/goldberg-1$suffix.wav" "$out/"
done
meter() {
    ffmpeg -nostats -i "$out/$1.wav" -af "${2-}ebur128=peak=true:dualmono=true:framelog=verbose" \
        -f null - 2>"$out/${3-$1}.log"
    echo "${3-$1}"
    grep -E 'I: |LRA: |Peak: ' "$out/${3-$1}.log"
}
for wav in goldberg-1 goldberg-1-T1 goldberg-1-T2; do meter "$wav"; done
meter goldberg-1 'pan=mono|c0=0.5*c0+0.5*c1,' mono
meter goldberg-1 'highpass=f=150:precision=f64,' hp150
(cd "$out" && sha256sum goldberg-1*.wav >takes.sha256)
