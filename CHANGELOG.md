# Changelog

All notable changes to **ALTTPR Portable** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.2.0-alpha.5] - 2026-12-17

### Fixed
- **Firmware-Aware Storage Root Detection:** Detect active firmware first (`/opt/muos`, `/userdata/roms`, `/storage/roms`, `/mnt/SDCARD/Roms`, `/roms`) so muOS only shows real mounts (`SD2 (/mnt/sdcard)` and `SD1 (/mnt/mmc)`) and ignores the empty `/roms` compatibility stub. When launched from PortMaster, promote the matching firmware root cleanly as the default instead of duplicating it under a long `PortMaster (...)` label.

## [0.2.0-alpha.4] - 2026-12-17

### Fixed
- **PortMaster Launcher Name Preserved Under Clean-Name Mode:** Renamed PortMaster launcher & title from `ALTTPR Portable (PortMaster)` to **`ALTTPR Portable - PM`** (and top bar `ALTTPR PORTABLE - PM`) so muOS and EmulationStation Clean Name filters never strip the PortMaster tag.

## [0.2.0-alpha.3] - 2026-12-17

### Added
- **PortMaster App Name Appendage:** PortMaster package now displays as **`ALTTPR Portable (PortMaster)`** in the Ports list and `port.json`, and displays **`ALTTPR PORTABLE (PM)`** in the top header bar when launched via PortMaster.
- **Built-In muOS App Uninstaller (with Preset Backup):** Added **`[ UNINSTALL ALTTPR PORTABLE ]`** inside the `APP` tab on muOS `.muxapp` installs (keeping the muOS Applications list clean with a single icon). Opens a safe confirmation modal (defaulting to Cancel) with an optional **Backup Custom Presets** toggle (`<outputDir>/alttpr_presets_backup/`), then cleanly deletes the entire `ALTTPR Portable` muOS app folder on exit without ever touching finalized ROMs.

## [0.2.0-alpha.2] - 2026-12-17

### Added
- **Morphe-Style Live Patch Checklist & Telemetry:** `backend/generate.php` now streams spoiler-safe real-time step events (`[..]` / `[OK]` / `[ERR]`) with per-step timing and live/peak PHP RAM usage for Base ROM MD5, BPS patch, world/logic build, item placement, winnability verification, ROM table writes, Boss Shuffle, cosmetics, checksum/save, and spoiler `.txt` creation.
- **Scrollable Patch Log & Live View Toggle:** Generating overlay stays on the scrollable live checklist with an `ALL DONE!` summary banner (D-Pad / L2 / R2 scrolls, `[Y]` toggles Detailed vs. Compact live, `[A]` adds more, `[START]` goes to Staging). Configurable both in the **First-Time Setup Wizard** and in the **`APP` tab** (`Live Patch Output: Detailed (Morphe) / Compact`, default `Detailed`).

## [0.2.0-alpha.1] - 2026-12-16

### Added
- **Multi-Handheld PortMaster Ready-to-Run Support (`aarch64`):** Added `packaging/portmaster/` (`ALTTPR Portable.sh`, `port.json`, `cover.png`, `screenshot.png`) and `scripts/build_portmaster.sh` targeting PortMaster across muOS, ArkOS, KNULLI, ROCKNIX, JELOS, AmberELEC, CrossMix (TrimUI), and Batocera ARM64, while keeping the native muOS `.muxapp` package using the exact same core binaries.
- **Firmware-Agnostic Storage Detection & Output Folder Browser:** Auto-detects mounted ROM roots across handheld firmwares (PortMaster `$directory`, muOS `/mnt/sdcard` & `/mnt/mmc`, ArkOS `/roms` & `/roms2`, KNULLI/Batocera `/userdata/roms`, ROCKNIX/JELOS `/storage/roms`, TrimUI `/mnt/SDCARD/Roms`) and adds an interactive **Output Folder Browser** in both the Setup Wizard and `APP` tab.
- **Expected JP 1.0 MD5 Display:** Shows `Expected MD5: 03a63945398191337e896e5771f77173` directly on both the Base ROM Setup screen and the ROM File Browser, plus displays the actual MD5 on validation mismatch.
- **Universal Display Scaling & Raw Joystick Fallback:** Uses `SDL_WINDOW_FULLSCREEN_DESKTOP` + logical `640×480` scaling with linear filtering on handhelds (supporting 640×480, 720×480, 720×720, 720p, and 1080p HDMI) and adds raw joystick/hat fallback for unmapped controllers.

### Changed
- **Zero External Font Library Dependencies:** Replaced `SDL2_ttf` with bundled public-domain `stb_truetype.h` glyph-atlas rendering so `libSDL2-2.0.so.0` (`GLIBC_2.17`) is the **only** external runtime library required across all Linux handheld firmwares.
- Generalized UI wording (`Exit App`, dynamic storage root badges) so the interface fits any firmware cleanly.

## [0.1.0-alpha.4] - 2026-12-16

### Fixed
- **Ganon ROM Triforce HUD Bug:** Zero `item.Goal.Required` (and unset `item.count.TriforcePiece`) in `SeedConfigMapper` for all non-Triforce goals (`ganon`, `fast_ganon`, `dungeons`, `pedestal`) so Ganon ROMs no longer write `setGoalRequiredCount(20)` or enable the Triforce Piece counter HUD.
- **Unnumbered `.txt` Spoilers on Finalize:** Keep finalized `.txt` spoiler files without a leading `1_`, `2_`, `3_` prefix while numbering `.sfc` ROMs, so ROMs group cleanly together at the top of muOS folder listings.

### Changed
- **Spoilers Option Cleanup:** Removed the redundant `On Generate` option (imported presets using `"generate"` safely normalize to `"on"`) and added live notes on the `Spoilers (.txt)` option showing the active `APP` tab spoiler format (`Readable Text` or `ALTTPR JSON`).
- **Batch Folder Zero-Padding Setting:** Added `Zero-Pad Batch Folders` (`Auto` / `Padded` / `Unpadded`, default `Auto`) in the `APP` tab. Defaults to zero-padded folders (`batch01`) unless legacy unpadded `batch1`..`batch9` folders are detected, in which case `Auto` switches to unpadded and shows a visible `[Legacy!]` notice.

## [0.1.0-alpha.3] - 2026-12-16

### Added
- **Rolling 3-Boot Logging & Opt-Out Setting:** `mux_launch.sh` logs each launch temporarily to `data/logs/current.log` and rotates up to the last 3 boots (`boot_1.log`–`boot_3.log`). Added a **Save Boot Logs (Last 3)** toggle in the `APP` tab (default `ON`); when toggled `OFF`, startup is still logged temporarily so boot failures are never lost, then the log is silenced and deleted as soon as the UI renders its first frame.

### Fixed
- Track `APP` tab preset start index dynamically so deleting custom presets stays aligned when new app settings are added.

## [0.1.0-alpha.2] - 2026-12-16

### Fixed
- **muOS Launch Failure:** Ensure `data/staging` and `data/presets` exist both in the `.muxapp` archive and via `mkdir -p` in `mux_launch.sh` before redirecting `last_run.log` (previously shell redirection failed before the binary started).
- **muOS Andromeda Launcher Integration:** Update `mux_launch.sh` to source `/opt/muos/script/var/stage.sh` and `retro.sh`, invoke `SETUP_STAGE_OVERLAY` and `SETUP_APP "alttpr-portable" ""` (with legacy `func.sh` fallback), accept `$1` app dir from `frontend.sh`, and clear `/dev/fb0` on exit to prevent ghosting.
- **Missing Launcher Icon:** Add an 80×80 Triforce vector icon (`packaging/muos/alttpr.svg`) packaged at `glyph/alttpr.svg` (plus PNG fallbacks at `glyph/alttpr.png` and `glyph/640x480/alttpr.png`) matching muOS Andromeda's app glyph loader.
- **muOS Gamepad Face Buttons:** Align `SDL_CONTROLLER_BUTTON_A/B/X/Y` with muOS `gamecontrollerdb.txt` (`retro.txt` / `modern.txt`) so A/B and X/Y are no longer inverted on RG35XX-H.
- **Trigger Input & UI Polish:** Add edge-detection latching for `L2`/`R2` trigger axes, stop re-scanning the SD card every frame while the post-generation summary modal is open, and drain any final buffered IPC bytes after the PHP subprocess exits.
- **Startup Diagnostics:** Log SDL video driver, renderer, fonts, gamecontrollerdb, opened gamepad, and any `SDL_GetError()` / `TTF_GetError()` details to `data/last_run.log`.

## [0.1.0-alpha.1] - 2026-12-16

### Added
- Initial project scaffold under GNU GPL v3.0 (`LICENSE`, `THIRD_PARTY_LICENSES.md`, `VERSION`, `CHANGELOG.md`, `CONTRIBUTING.md`).
- Headless PHP 8.2 backend wrapping `sporchia/alttp_vt_randomizer` for fully offline ROM generation.
- Pure-PHP Boss Shuffle ROM patcher (`EnemizerPatcherInterface`) derived from MIT-licensed `zarby89/Enemizer` and byte-for-byte verified against upstream `EnemizerCLI.Core`.
- Spoiler/Hint `.txt` formatter supporting both **Readable Text** and **ALTTPR Default JSON** formats.
- Classic *A Link to the Past* 640×480 C++17 + SDL2 frontend with Nintendo (`A` Confirm / `B` Back) gamepad controls.
- Multi-batch staging workflow with smart `batch##` detection and paired `n_` prefixing into `<SD>/ROMS/Zelda Randomizer/batch##/`.
- One-time JP 1.0 Base ROM setup wizard (auto-triggers if ROM is missing) and SD1/SD2 target selection for muOS.
- Packaging for muOS (`.muxapp`) with static ARM64 (`aarch64`) PHP 8.2 runtime and GitHub Actions CI/release workflows.
