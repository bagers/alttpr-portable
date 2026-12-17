#!/bin/bash
# ALTTPR Portable - PM — PortMaster Launcher (aarch64)
# SPDX-License-Identifier: GPL-3.0-or-later

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/alttprportable"
cd "$GAMEDIR" || exit 1

LOG_DIR="$GAMEDIR/data/logs"
CURRENT_LOG="$LOG_DIR/current.log"
mkdir -p "$GAMEDIR/data/staging" "$GAMEDIR/data/presets" "$LOG_DIR"
chmod +x "$GAMEDIR/bin/alttpr-portable" "$GAMEDIR/bin/php" 2>/dev/null || true

ROTATE_BOOT_LOG() {
  if [ -f "$CURRENT_LOG" ]; then
    rm -f "$LOG_DIR/boot_3.log"
    [ -f "$LOG_DIR/boot_2.log" ] && mv -f "$LOG_DIR/boot_2.log" "$LOG_DIR/boot_3.log"
    [ -f "$LOG_DIR/boot_1.log" ] && mv -f "$LOG_DIR/boot_1.log" "$LOG_DIR/boot_2.log"
    mv -f "$CURRENT_LOG" "$LOG_DIR/boot_1.log"
  fi
}

# Preserve any unrotated log from an abrupt power loss
ROTATE_BOOT_LOG

export ALTTPR_APP_ROOT="$GAMEDIR"
export ALTTPR_PHP_BIN="$GAMEDIR/bin/php"
export ALTTPR_ROM_ROOT="/$directory"
export ALTTPR_LOG_FILE="$CURRENT_LOG"
export ALTTPR_PLATFORM="portmaster"
export ALTTPR_FULLSCREEN=1
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

if [ -d "$GAMEDIR/libs.${DEVICE_ARCH:-aarch64}" ]; then
  export LD_LIBRARY_PATH="$GAMEDIR/libs.${DEVICE_ARCH:-aarch64}${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

"$GAMEDIR/bin/alttpr-portable" \
  --app-root="$GAMEDIR" \
  --php-bin="$GAMEDIR/bin/php" \
  --log-file="$CURRENT_LOG" > "$CURRENT_LOG" 2>&1
EXIT_CODE=$?

ROTATE_BOOT_LOG
pm_finish
exit "$EXIT_CODE"
