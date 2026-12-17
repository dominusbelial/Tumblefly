#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run after make bow-test bow-listen and ./build.sh desktop.
set -eu
old=${1:?Pass a pre-bow desktop executable}
current=${2:-build/desktop/tumblefly}
dir=$(mktemp -d build/bow-compare.XXXXXX)
trap 'rm -f "$dir/old.wav" "$dir/plain.wav" "$dir/plain.tfly"; rmdir "$dir"' EXIT
for song in build/bow.tfly build/m56a/solo-line.tfly build/m56a/section-line.tfly \
            build/m56a/group-B.tfly build/m56a/winter-I-1-8.tfly build/m56a/rain-II.tfly; do
    grep -q '^#tf-orch ' "$song"
    sed '/^#tf-orch /d' "$song" >"$dir/plain.tfly"
    "$old" --render "$song" "$dir/old.wav" --bits 24 --whole
    "$current" --render "$dir/plain.tfly" "$dir/plain.wav" --bits 24 --whole
    cmp "$dir/old.wav" "$dir/plain.wav"
    echo "Ensemble fallback matches for $song"
    rm "$dir/old.wav" "$dir/plain.wav"
done
