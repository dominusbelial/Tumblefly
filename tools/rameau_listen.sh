#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# After ./build.sh desktop. Include the complete four-second room tail.
set -eu
out=build/m61
mkdir -p "$out"
scratch=$(mktemp -d "$out/takes.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
for take in rameau repeat; do
    build/desktop/tumblefly --render app/songs/rameau.tfly "$scratch/$take.wav" --whole --bits 24 --stems
done
for suffix in '' -T1 -T2; do
    cmp "$scratch/rameau$suffix.wav" "$scratch/repeat$suffix.wav"
    format=$(ffprobe -v error -show_entries stream=codec_name,sample_rate,channels,duration_ts \
        -of csv=p=0 "$scratch/rameau$suffix.wav")
    test "$format" = pcm_s24le,48000,2,5049600
    log="$out/meter$suffix.log"
    ffmpeg -nostats -i "$scratch/rameau$suffix.wav" -af ebur128=peak=true:framelog=verbose \
        -f null - 2>"$log"
    echo "rameau$suffix.wav"
    grep -E 'I: |LRA: |Peak: ' "$log"
    # Each staff must sound. Check the master against the release targets.
    awk -v stem="$suffix" '/ I: / {i=$2} / Peak: / {p=$2}
        END {exit !(i && p && i > -40 && p <= -2 && (stem || (i >= -16.5 && i <= -15.5)))}' "$log"
    mv "$scratch/rameau$suffix.wav" "$out/"
done
(cd "$out" && sha256sum rameau*.wav >takes.sha256)
