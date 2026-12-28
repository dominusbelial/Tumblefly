#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
cd "$(dirname "$0")"
mkdir -p build
export BUILDX_CONFIG="$PWD/build/buildx"
case "${1:-brick}" in
    brick) image=tumblefly-toolchain; dest=build/Tumblefly; cc=aarch64-linux-gnu-gcc; flags="-DBRICK -mcpu=cortex-a53" ;;
    desktop) image=tumblefly-desktop; dest=build/desktop; cc=gcc; flags= ;;
    *) echo "Usage: ./build.sh [brick|desktop]" >&2; exit 2 ;;
esac
if ! docker image inspect tumblefly-toolchain >/dev/null 2>&1; then
    docker build -t tumblefly-toolchain docker/
fi
if [ "$image" = tumblefly-desktop ] && ! docker image inspect "$image" >/dev/null 2>&1; then
    docker build -t "$image" -f docker/Dockerfile.desktop docker/
fi
mkdir -p "$dest/samples" "$dest/songs" "$dest/dna"
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/src" "$image" \
    make -B CC="$cc" CPPFLAGS="$flags" OUT="$dest/tumblefly"
cp CREDITS app/config.json app/launch.sh app/buttons.cfg app/icon.png "$dest/"
cp app/samples/*.wav "$dest/samples/"
cp app/songs/demo.tfly app/songs/sounds.tfly app/songs/tools.tfly app/songs/motion.tfly app/songs/models.tfly app/songs/forces.tfly app/songs/dialogue.tfly app/songs/tutorial.tfly app/songs/tutorial2.tfly app/songs/tutorial3.tfly app/songs/tutorial4.tfly app/songs/battle.tfly app/songs/machines.tfly app/songs/games.tfly app/songs/nature.tfly app/songs/game-menu.tfly app/songs/game-hangar.tfly app/songs/game-patrol.tfly app/songs/game-battle.tfly app/songs/weather.tfly app/songs/dna.tfly app/songs/kit-demo.tfly app/songs/bach.tfly app/songs/bach-wtc.tfly app/songs/bright-calls.tfly app/songs/winter.tfly app/songs/kellner.tfly app/songs/le-vertigo.tfly app/songs/rameau.tfly app/songs/bach-fugue.tfly app/songs/horn-rondo.tfly app/songs/goldberg-1.tfly app/songs/courante.tfly app/songs/zumba.tfly app/songs/seis-derecho.tfly app/songs/gaban.tfly app/songs/zumba-start.tfly "$dest/songs/"
