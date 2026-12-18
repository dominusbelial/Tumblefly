#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# After ./build.sh desktop. All splits are PCM cuts of one continuous take.
set -eu
out=build/m56d
player=build/desktop/tumblefly
mkdir -p "$out"
scratch=$(mktemp -d "$out/takes.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
for take in winter repeat; do
    "$player" --render app/songs/winter.tfly "$scratch/$take.wav" --bits 24 --stems
done
for suffix in '' -T1 -T2 -T3 -T4 -T5 -T6; do
    cmp "$scratch/winter$suffix.wav" "$scratch/repeat$suffix.wav"
    mv "$scratch/winter$suffix.wav" "$out/"
done
split_audio() {
    ffmpeg -v error -y -i "$out/winter.wav" -af "atrim=start_sample=$2:end_sample=$3" \
        -c:a pcm_s24le "$out/$1.wav"
}
split_audio I 0 9549474
split_audio II 9549474 14733474
split_audio III 14733474 24131360
for name in winter werckmeister; do
    "$player" --render "build/$name.tfly" "$scratch/$name-A.wav" --bars 16 --bits 24
    mv "$scratch/$name-A.wav" "$out/"
done
meter() {
    ffmpeg -nostats -i "$out/$1.wav" -af "${2-}ebur128=peak=true:dualmono=true:framelog=verbose" \
        -f null - 2>"$out/${3-$1}.log"
    echo "${3-$1}"
    grep -E 'I: |LRA: |Peak: ' "$out/${3-$1}.log"
}
for wav in winter I II III winter-A werckmeister-A; do meter "$wav"; done
meter winter 'pan=mono|c0=0.5*c0+0.5*c1,' mono
meter winter 'highpass=f=150:precision=f64,' hp150
(cd "$out" && sha256sum winter*.wav werckmeister-A.wav I.wav II.wav III.wav >takes.sha256)
