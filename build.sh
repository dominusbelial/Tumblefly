#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
cd "$(dirname "$0")"
mkdir -p build
export BUILDX_CONFIG="$PWD/build/buildx"
case "${1:-brick}" in
    brick) image=bricksynth-toolchain; dest=build/BrickSynth; cc=aarch64-linux-gnu-gcc; flags="-DBRICK -mcpu=cortex-a53" ;;
    desktop) image=bricksynth-desktop; dest=build/desktop; cc=gcc; flags= ;;
    *) echo "Usage: ./build.sh [brick|desktop]" >&2; exit 2 ;;
esac
if ! docker image inspect bricksynth-toolchain >/dev/null 2>&1; then
    docker build -t bricksynth-toolchain docker/
fi
if [ "$image" = bricksynth-desktop ] && ! docker image inspect "$image" >/dev/null 2>&1; then
    docker build -t "$image" -f docker/Dockerfile.desktop docker/
fi
mkdir -p "$dest/samples" "$dest/songs"
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/src" "$image" \
    make -B CC="$cc" CPPFLAGS="$flags" OUT="$dest/bricksynth"
cp app/config.json app/launch.sh app/buttons.cfg "$dest/"
cp app/samples/*.wav "$dest/samples/"
cp app/songs/demo.bsong "$dest/songs/"
