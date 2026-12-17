#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# After make struck-listen and ./build.sh desktop, pass old desktop builds.
set -eu
previous=${1:?Pass M56b and v0.10.0 desktop binaries}
release=${2:?Pass the v0.10.0 desktop binary}
current=${3:-build/desktop/tumblefly}
dir=$(mktemp -d build/struck-compare.XXXXXX)
trap 'rm -f "$dir/old.wav" "$dir/plain.wav" "$dir/plain.tfly"; rmdir "$dir"' EXIT
for song in build/m56c/*.tfly; do
    for old in "$previous" "$release"; do
        # v0.10.0 also predates the wind tag used by Bright Calls.
        tag=struck
        if [ "$old" = "$release" ]; then tag='struck|wind'; fi
        sed -E "/^#tf-orch-($tag) /d" "$song" >"$dir/plain.tfly"
        "$current" --render "$dir/plain.tfly" "$dir/plain.wav" --bits 24 --whole
        "$old" --render "$song" "$dir/old.wav" --bits 24 --whole
        cmp "$dir/old.wav" "$dir/plain.wav"
        rm "$dir/old.wav" "$dir/plain.wav"
    done
    echo "Both readers match for $song"
done
