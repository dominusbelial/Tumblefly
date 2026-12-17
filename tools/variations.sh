#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
export LC_ALL=C
if [ "$#" -lt 2 ] || [ "$#" -gt 3 ]; then echo "Usage: $0 song.tfly N [first-seed]" >&2; exit 2; fi
song=$1
count=$2
seed=${3:-1}
for n in "$count" "$seed"; do case "$n" in ''|*[!0-9]*) exit 2;; esac; done
[ "$count" -gt 0 ] && [ "$seed" -le 4294967295 ] || exit 2
command -v ffmpeg >/dev/null
make -s build/vary
dir=build/variations
mkdir -p "$dir"
name=$(basename "$song" .tfly)
sheet=$dir/variations.md
printf '# %s listening sheet\n\nCPU estimates use offline export time on this host.\n\n' "$name" >"$sheet"
printf '| Seed | Key | BPM | CPU | Changed groups | LUFS | dBTP | Listen | Notes |\n|---|---|---|---|---|---|---|---|---|\n' >>"$sheet"
while [ "$count" -gt 0 ]; do
    base=$name-v$seed
    file=$dir/$base
    line=$(build/vary "$song" --seed "$seed" -o "$file.tfly" --wav "$file.wav")
    meter=$(ffmpeg -hide_banner -nostats -i "$file.wav" -filter:a ebur128=peak=true:framelog=verbose -f null - 2>&1)
    values=$(printf '%s\n' "$meter" | awk '/ I: /{i=$2} / Peak: /{p=$2} END{if(i=="" || p=="")exit 1; print i " | " p}')
    printf '%s | %s\n' "$line" "$values"
    printf '| %s | %s | [WAV](<%s.wav>) [song](<%s.tfly>) | |\n' "$line" "$values" "$base" "$base" >>"$sheet"
    count=$((count-1))
    seed=$((seed+1))
done
