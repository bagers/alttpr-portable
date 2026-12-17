# Changelog

All notable changes to **ALTTPR Portable** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Initial project scaffold under GNU GPL v3.0 (`LICENSE`, `THIRD_PARTY_LICENSES.md`, `VERSION`, `CHANGELOG.md`, `CONTRIBUTING.md`).
- Headless PHP 8.2 backend wrapping `sporchia/alttp_vt_randomizer` for fully offline ROM generation.
- Pure-PHP Boss Shuffle ROM patcher (`EnemizerPatcherInterface`) derived from MIT-licensed `zarby89/Enemizer` and byte-for-byte verified against upstream `EnemizerCLI.Core`.
- Spoiler/Hint `.txt` formatter supporting both **Readable Text** and **ALTTPR Default JSON** formats.
- Classic *A Link to the Past* 640×480 C++17 + SDL2 frontend with Nintendo (`A` Confirm / `B` Back) gamepad controls.
- Multi-batch staging workflow with smart `batch##` detection and paired `n_` prefixing into `<SD>/ROMS/Zelda Randomizer/batch##/`.
- One-time JP 1.0 Base ROM setup wizard (auto-triggers if ROM is missing) and SD1/SD2 target selection for muOS.
- Packaging for muOS (`.muxapp`) with static ARM64 (`aarch64`) PHP 8.2 runtime and GitHub Actions CI/release workflows.
