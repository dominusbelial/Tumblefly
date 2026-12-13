#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Run from the immutable application directory. Never replace an existing bank,
# song or user setting, even after interrupted setup or a package upgrade.
set -eu
: "${TUMBLEFLY_DATA:?Missing writable data directory}"
mkdir -p "$TUMBLEFLY_DATA/songs" "$TUMBLEFLY_DATA/samples" "$TUMBLEFLY_DATA/exports"
for file in songs/*.tfly samples/*.wav; do
    dest="$TUMBLEFLY_DATA/$file"
    if [ ! -e "$dest" ]; then
        cp "$file" "$dest.tmp"
        mv "$dest.tmp" "$dest"
    fi
done
exec ./tumblefly
