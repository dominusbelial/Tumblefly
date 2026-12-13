#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
cd "$(dirname "$0")" || exit 1
# NextUI supplies a platform-specific writable directory on the SD card.
# NextUI documents USERDATA_PATH for emulator paks; tool paks may not get it, so fall back to the pak.
if [ -n "${USERDATA_PATH:-}" ]; then
    export TUMBLEFLY_DATA="$USERDATA_PATH/Tumblefly"
else
    export TUMBLEFLY_DATA="$PWD/data"
fi
mkdir -p "$TUMBLEFLY_DATA" || exit 1
exec >"$TUMBLEFLY_DATA/log.txt" 2>&1
[ -x ./tumblefly ] || chmod +x ./tumblefly
exec sh ./run.sh
