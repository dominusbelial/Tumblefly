#!/bin/sh
# Build build/bricksynth (aarch64) in Docker and stage the app folder in build/BrickSynth/.
set -e
cd "$(dirname "$0")"
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/src bricksynth-toolchain make CC=aarch64-linux-gnu-gcc
rm -rf build/BrickSynth && mkdir -p build/BrickSynth
cp -r app/config.json app/launch.sh app/fonts build/bricksynth build/BrickSynth/
