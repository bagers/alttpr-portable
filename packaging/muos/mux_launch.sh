#!/bin/sh
# HELP: ALTTPR Portable
# ICON: alttpr
# GRID: ALTTPR Portable
# SPDX-License-Identifier: GPL-3.0-or-later

APP_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"

if [ -f /opt/muos/script/var/func.sh ]; then
    . /opt/muos/script/var/func.sh
    SET_VAR "system" "foreground_process" "alttpr-portable"
fi

export HOME="${HOME:-/root}"
export ALTTPR_APP_ROOT="$APP_DIR"
export ALTTPR_PHP_BIN="$APP_DIR/bin/php"
export SDL_GAMECONTROLLERCONFIG_FILE="${SDL_GAMECONTROLLERCONFIG_FILE:-/usr/lib/gamecontrollerdb.txt}"
export LD_LIBRARY_PATH="$APP_DIR/lib:${LD_LIBRARY_PATH:-}"

cd "$APP_DIR" || exit 1
chmod +x "$APP_DIR/bin/alttpr-portable" "$APP_DIR/bin/php" 2>/dev/null || true

"$APP_DIR/bin/alttpr-portable" --app-root="$APP_DIR" --php-bin="$APP_DIR/bin/php" > "$APP_DIR/data/last_run.log" 2>&1
EXIT_CODE=$?

if command -v sync >/dev/null 2>&1; then
    sync
fi

exit "$EXIT_CODE"
