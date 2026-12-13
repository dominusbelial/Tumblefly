#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
progdir=`dirname "$0"`
cd "$progdir"
export LD_LIBRARY_PATH=/usr/trimui/lib:$LD_LIBRARY_PATH:$progdir
echo 1 > /tmp/stay_awake

# Audio needs steady CPU speed: the stock "ondemand" setting drops to 816 MHz between bursts.
# Keep the governor but raise its floor while Tumblefly runs, like the emulator launchers do,
# then put the previous values back. Skipped quietly where these files do not exist.
cpufreq=/sys/devices/system/cpu/cpu0/cpufreq
old_governor=`cat $cpufreq/scaling_governor 2>/dev/null`
old_min=`cat $cpufreq/scaling_min_freq 2>/dev/null`
if [ -w $cpufreq/scaling_min_freq ]; then
    echo ondemand > $cpufreq/scaling_governor 2>/dev/null
    echo 1416000 > $cpufreq/scaling_min_freq 2>/dev/null
fi

./tumblefly > log.txt 2>&1

if [ -n "$old_min" ]; then
    echo "$old_min" > $cpufreq/scaling_min_freq 2>/dev/null
    echo "$old_governor" > $cpufreq/scaling_governor 2>/dev/null
fi
rm -f /tmp/stay_awake
