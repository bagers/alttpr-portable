#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PHP_BIN="${PHP_BIN:-$ROOT_DIR/.tools/bin/php}"
if [[ ! -x "$PHP_BIN" ]]; then PHP_BIN="$(command -v php)"; fi
cd "$ROOT_DIR/backend"
"$PHP_BIN" -d error_reporting="E_ALL & ~E_DEPRECATED" vendor/bin/phpunit tests/
