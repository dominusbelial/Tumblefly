#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run after ./build.sh desktop. Compare unnormalised 48 kHz PCM24 takes.
set -eu
out=build/m60
player=build/desktop/tumblefly
mkdir -p "$out"
tmp=$(mktemp -d "$out/takes.XXXXXXXX")
for take in kellner repeat; do
    "$player" --render app/songs/kellner.tfly "$tmp/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2; do
    cmp "$tmp/kellner$suffix.wav" "$tmp/repeat$suffix.wav"
    mv "$tmp/kellner$suffix.wav" "$out/"
    rm "$tmp/repeat$suffix.wav"
done
# The first eleven bars with either sound on both tracks, then the split.
for patch in archlute theorbo split; do
    song=build/kellner-$patch.tfly
    if [ "$patch" = split ]; then song=app/songs/kellner.tfly; fi
    "$player" --render "$song" "$tmp/$patch.wav" --bars 11 --bits 24
    mv "$tmp/$patch.wav" "$out/"
done
rmdir "$tmp"
meter() {
    ffmpeg -nostats -i "$out/$1.wav" -af "${2-}ebur128=peak=true:dualmono=true:framelog=verbose" \
        -f null - 2>"$out/${3-$1}.log"
    echo "${3-$1}"
    grep -E 'I: |LRA: |Peak: ' "$out/${3-$1}.log"
}
for name in kellner kellner-T1 kellner-T2 archlute theorbo split; do meter "$name"; done
meter kellner 'pan=mono|c0=0.5*c0+0.5*c1,' mono
meter kellner 'highpass=f=150:precision=f64,' hp150
awk '$1=="I:" {i=$2} $1=="Peak:" {p=$2}
     END {exit !(i>=-16.5 && i<=-15.5 && p<=-2)}' "$out/kellner.log"
(cd "$out" && sha256sum kellner.wav kellner-T[12].wav archlute.wav theorbo.wav split.wav >takes.sha256)
