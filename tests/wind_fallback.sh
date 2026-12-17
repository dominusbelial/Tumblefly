#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# After make wind-listen and ./build.sh desktop, pass the two old builds.
set -eu
m56a=${1:?Pass M56a and v0.10.0 desktop binaries}
release=${2:?Pass the v0.10.0 desktop binary}
current=${3:-build/desktop/tumblefly}
dir=$(mktemp -d build/wind-compare.XXXXXX)
trap 'rm -f "$dir/old.wav" "$dir/plain.wav" "$dir/plain.tfly"; rmdir "$dir"' EXIT
for song in build/m56b/*.tfly; do
    grep -q '^#tf-orch-wind ' "$song" || continue
    sed '/^#tf-orch-wind /d' "$song" >"$dir/plain.tfly"
    "$current" --render "$dir/plain.tfly" "$dir/plain.wav" --bits 24 --whole
    for old in "$m56a" "$release"; do
        "$old" --render "$song" "$dir/old.wav" --bits 24 --whole
        cmp "$dir/old.wav" "$dir/plain.wav"
        rm "$dir/old.wav"
    done
    echo "Both readers match for $song"
    rm "$dir/plain.wav"
done
