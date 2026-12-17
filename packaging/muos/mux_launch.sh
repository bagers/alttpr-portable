#!/bin/sh
# HELP: ALTTPR Portable
# ICON: alttpr
# GRID: ALTTPR Portable
# SPDX-License-Identifier: GPL-3.0-or-later

if [ -f /opt/muos/script/var/stage.sh ]; then
    . /opt/muos/script/var/stage.sh
fi
if [ -f /opt/muos/script/var/retro.sh ]; then
    . /opt/muos/script/var/retro.sh
elif [ -f /opt/muos/script/var/func.sh ]; then
    . /opt/muos/script/var/func.sh
fi

APP_DIR="${1:-$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)}"
APP_BIN="alttpr-portable"

if command -v SETUP_STAGE_OVERLAY >/dev/null 2>&1; then
    SETUP_STAGE_OVERLAY
fi

if command -v SETUP_APP >/dev/null 2>&1; then
    SETUP_APP "$APP_BIN" ""
else
    if command -v SET_VAR >/dev/null 2>&1; then
        SET_VAR "system" "foreground_process" "$APP_BIN"
    fi
    if command -v SETUP_SDL_ENVIRONMENT >/dev/null 2>&1; then
        SETUP_SDL_ENVIRONMENT
    fi
fi

export HOME="${HOME:-/root}"
export ALTTPR_APP_ROOT="$APP_DIR"
export ALTTPR_PHP_BIN="$APP_DIR/bin/php"
export ALTTPR_PLATFORM="muos"
export ALTTPR_ALLOW_UNINSTALL=1
export ALTTPR_FULLSCREEN=1
export SDL_GAMECONTROLLERCONFIG_FILE="${SDL_GAMECONTROLLERCONFIG_FILE:-/usr/lib/gamecontrollerdb.txt}"
if [ -d "$APP_DIR/lib" ]; then
    export LD_LIBRARY_PATH="$APP_DIR/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

cd "$APP_DIR" || exit 1
LOG_DIR="$APP_DIR/data/logs"
CURRENT_LOG="$LOG_DIR/current.log"
mkdir -p "$APP_DIR/data/staging" "$APP_DIR/data/presets" "$LOG_DIR"
chmod +x "$APP_DIR/bin/$APP_BIN" "$APP_DIR/bin/php" 2>/dev/null || true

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

export ALTTPR_LOG_FILE="$CURRENT_LOG"
"$APP_DIR/bin/$APP_BIN" --app-root="$APP_DIR" --php-bin="$APP_DIR/bin/php" --log-file="$CURRENT_LOG" > "$CURRENT_LOG" 2>&1
EXIT_CODE=$?

if [ "$EXIT_CODE" -eq 42 ]; then
    # Self-uninstall confirmed inside the app (finalized ROMs are never touched)
    cd /tmp || cd /
    if [ -n "$APP_DIR" ] && [ -f "$APP_DIR/mux_launch.sh" ] && [ -f "$APP_DIR/bin/$APP_BIN" ]; then
        rm -rf "$APP_DIR"
    fi
    EXIT_CODE=0
else
    # Rotate only if current.log still exists (Save Boot Logs is ON, or app crashed before UI booted)
    ROTATE_BOOT_LOG
fi

# Clear framebuffer to prevent ghosting when returning to MustardOS frontend
if [ -w /dev/fb0 ]; then
    dd if=/dev/zero of=/dev/fb0 bs=1024 count=2500 >/dev/null 2>&1 || true
fi

if command -v sync >/dev/null 2>&1; then
    sync
fi

exit "$EXIT_CODE"
