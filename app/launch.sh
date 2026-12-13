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

# The Brick clips nearby speech at the stock MIC1 gain of 18/31.
# Only change a readable, single integer control so we can put it back.
mic_control="name='MIC1 gain volume'"
if command -v amixer >/dev/null 2>&1; then
    mic_info=$(amixer -c 0 cget "$mic_control" 2>/dev/null) && {
        old_mic=$(printf '%s\n' "$mic_info" | sed -n 's/^[[:space:]]*: values=\([0-9][0-9]*\)[[:space:]]*$/\1/p')
        case "$old_mic" in
            ''|*[!0-9]*) ;;
            *)
                trap 'amixer -c 0 cset "$mic_control" "$old_mic" >/dev/null 2>&1 || :' 0
                trap 'exit 1' HUP INT TERM
                amixer -c 0 cset "$mic_control" 10 >/dev/null 2>&1 || :
                ;;
        esac
    }
fi

./tumblefly > log.txt 2>&1

if [ -n "$old_min" ]; then
    echo "$old_min" > $cpufreq/scaling_min_freq 2>/dev/null
    echo "$old_governor" > $cpufreq/scaling_governor 2>/dev/null
fi
rm -f /tmp/stay_awake
