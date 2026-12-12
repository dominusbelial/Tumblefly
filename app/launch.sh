#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
progdir=`dirname "$0"`
cd "$progdir"
export LD_LIBRARY_PATH=/usr/trimui/lib:$LD_LIBRARY_PATH:$progdir
echo 1 > /tmp/stay_awake
./bricksynth > log.txt 2>&1
rm -f /tmp/stay_awake
