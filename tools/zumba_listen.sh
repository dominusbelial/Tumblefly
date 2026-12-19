#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run ./build.sh desktop first. Use the saved mix with no normalization.
set -eu
out=build/m67b
player=build/desktop/tumblefly
mkdir -p "$out"
tmp=$(mktemp -d "$out/render.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
for take in first second; do
    "$player" --render app/songs/zumba.tfly "$tmp/$take.wav" --whole --bits 24 --stems
done
for suffix in '' -T1 -T2 -T3 -T4 -T5 -T6; do
    cmp "$tmp/first$suffix.wav" "$tmp/second$suffix.wav"
    mv "$tmp/first$suffix.wav" "$out/zumba$suffix.wav"
done
for song in seis-derecho gaban zumba-start; do
    "$player" --render "app/songs/$song.tfly" "$out/$song.wav" --whole --bits 24
done
# Only change the spread field. Compare the same cuatro part at 210 BPM.
sed '/^#tf-strum /s/ 6 \([01]\)$/ 9 \1/' app/songs/zumba-start.tfly >"$tmp/nine.tfly"
"$player" --render "$tmp/nine.tfly" "$out/zumba-nine.wav" --whole --bits 24
mix() {
    ffmpeg -nostats -loglevel error -y -i "$out/zumba.wav" -af "$2" -c:a pcm_s24le "$out/zumba-$1.wav"
}
mix mono 'pan=mono|c0=0.5*c0+0.5*c1'
mix hp150 'highpass=f=150:precision=f64'
for wav in zumba zumba-T1 zumba-T2 zumba-T3 zumba-T4 zumba-T5 zumba-T6 zumba-mono zumba-hp150 zumba-nine seis-derecho gaban zumba-start; do
    ffmpeg -nostats -i "$out/$wav.wav" -af ebur128=peak=true:dualmono=true:framelog=verbose \
        -f null - 2>"$out/$wav.log"
    echo "$wav"
    grep -E 'I: |LRA: |Peak: ' "$out/$wav.log"
done
awk '/ I: / {i=$2} / Peak: / {p=$2} END {exit !(i>=-16.5 && i<=-15.5 && p<=-2 && p<0)}' "$out/zumba.log"
(cd "$out" && sha256sum zumba*.wav seis-derecho.wav gaban.wav >takes.sha256)
