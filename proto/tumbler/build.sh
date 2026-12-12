#!/bin/sh
# Build the Tumbler prototype for the device and stage it in build/Tumbler/.
set -e
cd "$(dirname "$0")"
root="$(cd ../.. && pwd)"
docker run --rm -u "$(id -u):$(id -g)" -v "$root":/src -w /src/proto/tumbler bricksynth-toolchain make CC=aarch64-linux-gnu-gcc
rm -rf build/Tumbler && mkdir -p build/Tumbler
cp -r app/config.json app/launch.sh "$root/proto/fonts" build/tumbler build/Tumbler/
