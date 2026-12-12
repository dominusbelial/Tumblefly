#!/bin/sh
# Build the Butterfly prototype for the device and stage it in build/Butterfly/.
set -e
cd "$(dirname "$0")"
root="$(cd ../.. && pwd)"
docker run --rm -u "$(id -u):$(id -g)" -v "$root":/src -w /src/proto/butterfly bricksynth-toolchain make CC=aarch64-linux-gnu-gcc
rm -rf build/Butterfly && mkdir -p build/Butterfly
cp -r app/config.json app/launch.sh "$root/proto/fonts" build/butterfly build/Butterfly/
