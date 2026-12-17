#!/usr/bin/env bash
# ALTTPR Portable — Build muOS .muxapp Application Package (aarch64)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Per MustardOS script/mux/extract.sh, Archive Manager extracts *.muxapp directly
# into $MUOS_STORE_DIR/application/ (respecting user SD1/SD2 storage preference).
# Archive root must contain the application folder ("ALTTPR Portable/") with clean
# relative paths (no leading '/' or '..').
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(tr -d '[:space:]' < "$ROOT_DIR/VERSION")"
PHP_ARM64="${PHP_ARM64:-$ROOT_DIR/.tools/aarch64/bin/php}"
if [[ ! -x "$PHP_ARM64" && -x "$HOME/.local/opt/php-8.2.32-aarch64/php" ]]; then
    PHP_ARM64="$HOME/.local/opt/php-8.2.32-aarch64/php"
fi
UI_ARM64="${UI_ARM64:-$ROOT_DIR/build-aarch64/alttpr-portable}"
HOST_PHP="${HOST_PHP:-$(command -v php || echo "$ROOT_DIR/.tools/bin/php")}"
COMPOSER_BIN="${COMPOSER_BIN:-$(command -v composer || echo "$ROOT_DIR/.tools/bin/composer.phar")}"

if [[ ! -x "$UI_ARM64" ]]; then
    echo "ERROR: Missing ARM64 UI binary at $UI_ARM64" >&2
    exit 1
fi
if [[ ! -x "$PHP_ARM64" ]]; then
    echo "ERROR: Missing ARM64 PHP binary at $PHP_ARM64" >&2
    exit 1
fi

STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

APP_NAME="ALTTPR Portable"
APP_DST="$STAGE/$APP_NAME"
mkdir -p "$APP_DST/bin" "$APP_DST/data/staging" "$APP_DST/data/presets" "$APP_DST/data/logs" \
         "$APP_DST/backend" "$APP_DST/assets/fonts" "$APP_DST/presets" \
         "$APP_DST/glyph/640x480"

# 1. Launcher, icons & ARM64 binaries
cp "$ROOT_DIR/packaging/muos/mux_launch.sh" "$APP_DST/mux_launch.sh"
chmod +x "$APP_DST/mux_launch.sh"
cp "$UI_ARM64" "$APP_DST/bin/alttpr-portable"
cp "$PHP_ARM64" "$APP_DST/bin/php"
chmod +x "$APP_DST/bin/alttpr-portable" "$APP_DST/bin/php"

if [[ -f "$ROOT_DIR/packaging/muos/alttpr.svg" ]]; then
    cp "$ROOT_DIR/packaging/muos/alttpr.svg" "$APP_DST/glyph/alttpr.svg"
fi
if [[ -f "$ROOT_DIR/packaging/muos/icon.png" ]]; then
    cp "$ROOT_DIR/packaging/muos/icon.png" "$APP_DST/icon.png"
    cp "$ROOT_DIR/packaging/muos/icon.png" "$APP_DST/glyph/alttpr.png"
    cp "$ROOT_DIR/packaging/muos/icon.png" "$APP_DST/glyph/640x480/alttpr.png"
fi

# 2. Headless PHP backend (production --no-dev vendor install into staging)
cp "$ROOT_DIR/backend/composer.json" "$ROOT_DIR/backend/composer.lock" "$APP_DST/backend/"
cp "$ROOT_DIR/backend/generate.php" "$APP_DST/backend/"
cp -r "$ROOT_DIR/backend/bootstrap" "$APP_DST/backend/"
cp -r "$ROOT_DIR/backend/src" "$APP_DST/backend/"
cp -r "$ROOT_DIR/backend/patches" "$APP_DST/backend/"
cp -r "$ROOT_DIR/backend/alttp_core" "$APP_DST/backend/"

if [[ -x "$HOST_PHP" && -f "$COMPOSER_BIN" ]]; then
    (cd "$APP_DST/backend" && "$HOST_PHP" "$COMPOSER_BIN" install --no-dev --optimize-autoloader --no-interaction --prefer-dist)
elif command -v composer >/dev/null 2>&1; then
    (cd "$APP_DST/backend" && composer install --no-dev --optimize-autoloader --no-interaction --prefer-dist)
else
    echo "ERROR: Need Composer to install production --no-dev vendor directory" >&2
    exit 1
fi

# 3. Assets, presets & GPLv3 documentation
cp -r "$ROOT_DIR/assets/fonts/"* "$APP_DST/assets/fonts/"
cp -r "$ROOT_DIR/presets/"* "$APP_DST/presets/"
cp "$ROOT_DIR/VERSION" "$ROOT_DIR/LICENSE" "$ROOT_DIR/THIRD_PARTY_LICENSES.md" \
   "$ROOT_DIR/README.md" "$ROOT_DIR/CHANGELOG.md" "$APP_DST/"

# 4. Package as .muxapp (standard ZIP archive with clean relative paths & executable modes)
mkdir -p "$ROOT_DIR/dist"
rm -f "$ROOT_DIR/dist/"*.muxzip "$ROOT_DIR/dist/"*.muxapp
OUT_PKG="$ROOT_DIR/dist/alttpr-portable-v${VERSION}-muos-aarch64.muxapp"

python3 - "$STAGE" "$OUT_PKG" <<'PY'
import os, sys, zipfile
stage, out_pkg = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out_pkg, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
    for root, dirs, files in os.walk(stage):
        dirs.sort()
        files.sort()
        if root != stage and not dirs and not files:
            rel_dir = os.path.relpath(root, stage).replace(os.sep, "/") + "/"
            assert not rel_dir.startswith("/") and ".." not in rel_dir.split("/")
            zi = zipfile.ZipInfo(rel_dir)
            zi.external_attr = (0o40755 << 16) | 0x10
            zf.writestr(zi, b"")
        for fn in files:
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, stage).replace(os.sep, "/")
            assert not rel.startswith("/") and ".." not in rel.split("/")
            st = os.stat(full)
            zi = zipfile.ZipInfo(rel)
            zi.external_attr = (st.st_mode & 0xFFFF) << 16
            zi.compress_type = zipfile.ZIP_DEFLATED
            with open(full, "rb") as f:
                zf.writestr(zi, f.read())
PY

(cd "$ROOT_DIR/dist" && sha256sum *.muxapp *.zip 2>/dev/null > SHA256SUMS.txt || sha256sum "$(basename "$OUT_PKG")" > SHA256SUMS.txt)
echo "Built: $OUT_PKG ($(du -h "$OUT_PKG" | cut -f1))"
cat "$ROOT_DIR/dist/SHA256SUMS.txt"
