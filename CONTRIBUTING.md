# Contributing to ALTTPR Portable

Thank you for your interest in contributing to **ALTTPR Portable**!

## Development Setup

### Requirements
- Linux `x86_64` host (Ubuntu/Debian recommended)
- `g++` (C++17), `cmake`, `libsdl2-dev`, `libsdl2-ttf-dev` (or local sysroot via `scripts/setup_dev_tools.sh`)
- PHP 8.2+ CLI with `bcmath`, `mbstring`, `zlib`, `openssl` (auto-fetched via `scripts/fetch_php.sh`)
- Docker (optional, for reproducible `aarch64` muOS release builds)

### Running Tests
```bash
# Backend PHP unit & Boss Shuffle parity tests
./scripts/test_backend.sh

# C++17 UI & storage/finalizer unit tests
./scripts/test_ui.sh
```

### Pull Request Guidelines
1. Keep UI changes testable at native 640×480 desktop resolution using keyboard bindings (`Arrow keys`, `Z`=A, `X`=B, `A`=Y, `S`=X, `Q`/`E`=L1/R1, `Enter`=Start).
2. Preserve GPLv3 license headers on new source files and MIT notices on any upstream-derived PHP code.
3. Update `CHANGELOG.md` under `[Unreleased]` for user-visible changes.
4. Keep preset JSON schemas backward-compatible with `alttpr.com` Customizer JSON exports.
