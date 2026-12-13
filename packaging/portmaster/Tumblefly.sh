#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# PORTMASTER: tumblefly.zip, Tumblefly.sh

XDG_DATA_HOME=${XDG_DATA_HOME:-"$HOME/.local/share"}
if [[ -f /opt/system/Tools/PortMaster/control.txt ]]; then
    controlfolder=/opt/system/Tools/PortMaster
elif [[ -f /opt/tools/PortMaster/control.txt ]]; then
    controlfolder=/opt/tools/PortMaster
elif [[ -f "$XDG_DATA_HOME/PortMaster/control.txt" ]]; then
    controlfolder="$XDG_DATA_HOME/PortMaster"
else
    controlfolder=/roms/ports/PortMaster
fi

# shellcheck source=/dev/null
source "$controlfolder/control.txt" || exit 1
# shellcheck source=/dev/null
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
if [[ -f "$controlfolder/device_info.txt" ]]; then
    # shellcheck source=/dev/null
    source "$controlfolder/device_info.txt"
fi
get_controls

# directory comes from PortMaster control.txt.
# shellcheck disable=SC2154
GAMEDIR="/${directory#/}/ports/tumblefly"
if [[ ! -d "$GAMEDIR" ]]; then
    GAMEDIR="$(cd "$(dirname "$0")" && pwd)/tumblefly"
fi
export GAMEDIR
export TUMBLEFLY_DATA="$GAMEDIR/data"
mkdir -p "$TUMBLEFLY_DATA" || exit 1
cd "$GAMEDIR" || exit 1
# PortMaster convention: overwrite the log on each launch and mirror it to the console.
: > "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1
if [[ -n "${sdl_controllerconfig:-}" ]]; then
    export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
fi
# Only the executable bit may need elevated privileges on some filesystems.
if [[ ! -x ./tumblefly ]]; then
    ${ESUDO:-} chmod +x ./tumblefly
fi
if declare -F pm_platform_helper >/dev/null; then
    pm_platform_helper "$GAMEDIR/tumblefly"
fi
sh ./run.sh
status=$?
if declare -F pm_finish >/dev/null; then
    pm_finish
fi
exit "$status"
