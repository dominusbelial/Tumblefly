#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run ./build.sh desktop first. No post-render normalization.
set -eu
out=build/m66
player=build/desktop/tumblefly
mkdir -p "$out"
tmp=$(mktemp -d "$out/render.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
for take in first second; do
    "$player" --render app/songs/courante.tfly "$tmp/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2; do
    cmp "$tmp/first$suffix.wav" "$tmp/second$suffix.wav"
    mv "$tmp/first$suffix.wav" "$out/courante$suffix.wav"
done
for part in guitar cello; do
    "$player" --render "build/courante-$part.tfly" "$tmp/$part.wav" --bits 24
    mv "$tmp/$part.wav" "$out/courante-$part.wav"
done
meter() {
    ffmpeg -nostats -i "$out/$1.wav" -af "${2-}ebur128=peak=true:dualmono=true:framelog=verbose" \
        -f null - 2>"$out/${3-$1}.log"
    echo "${3-$1}"
    grep -E 'I: |LRA: |Peak: ' "$out/${3-$1}.log"
}
for wav in courante courante-T1 courante-T2 courante-guitar courante-cello; do meter "$wav"; done
meter courante 'pan=mono|c0=0.5*c0+0.5*c1,' mono
meter courante 'highpass=f=150:precision=f64,' hp150
(cd "$out" && sha256sum courante*.wav >takes.sha256)
