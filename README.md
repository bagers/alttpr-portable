# ALTTPR Portable

An offline, handheld-native **A Link to the Past Randomizer** batch generator with a Classic SNES-themed 640×480 UI, built for the **Anbernic RG35XX-H** running **muOS** (and architected for future PortMaster / multi-handheld support).

Powered by an embedded headless port of [`sporchia/alttp_vt_randomizer`](https://github.com/sporchia/alttp_vt_randomizer) running on a standalone static ARM64 PHP 8.2 runtime, paired with a native C++17 + SDL2 gamepad frontend and a pure-PHP Boss Shuffle ROM patcher.

---

## Features

- **100% Offline ROM Generation:** No Wi-Fi, web server, or PC required once installed.
- **Full Customizer Parity (Handheld-Tailored):**
  - Core generation options (`World State`, `Goal`, `Tower/Ganon Crystals`, `Dungeon Item Shuffle`, `Item Placement`, `Accessibility`, `Swords`, `Boss Shuffle`, `Item Pool Difficulty`, `Item Functionality`, `Hints`, `Spoilers`, `Glitches Required`, `Normal / Race ROM`).
  - **ROM Cosmetics & Feel:** Heart Speed, Heart Color, Menu Speed, Quickswap, Music, MSU-1 Resume, Palette Shuffle, Reduce Flashing, Shuffle SFX.
  - **Advanced Customizer Settings & Individual Glitch Logic Toggles.**
  - **Classic ALttP 2D Starting Equipment Grid:** Toggle/cycle Mail, Sword, Shield, Pearl, Bottles, Pegasus Boots, Rods, Medallions, Hearts, and Rupees with the D-Pad.
  - **Item Pool Tweaks:** 1-click **Half Magic → Quarter Magic** swap, synced **Start with Pegasus Boots** toggle, and Triforce Piece count.
- **Multi-Batch Staging Workflow:**
  - Generate multiple batches with different settings into a temporary staging set.
  - Finalize the whole set into `<SD>/ROMS/Zelda Randomizer/batch##/` with automatic `batch##` numbering (respecting existing padded or unpadded folders; defaults to `batch01` when empty) and alphabetical `1_`, `2_`, `3_` prefixing on paired `.sfc` and `.txt` spoiler files.
- **Readable or JSON Spoiler `.txt` Files:** Toggle between a human-readable plain-text spoiler/playthrough log and standard `alttpr.com` JSON format.
- **Classic ALttP SNES UI & Nintendo Controls:** `A` Confirm/Toggle, `B` Back/Cancel, `L1`/`R1` Switch Tabs, `START` Generate/Finalize.

## Installation on muOS (Anbernic RG35XX-H)

1. Download the latest `alttpr-portable-vX.Y.Z-muos-aarch64.muxzip` from [GitHub Releases](../../releases).
2. Copy the `.muxzip` file to `/mnt/sdcard/ARCHIVE/` (SD2) or `/mnt/mmc/ARCHIVE/` (SD1).
3. On your handheld, open **Applications → Archive Manager** and install `alttpr-portable-...muxzip`.
4. Launch **ALTTPR Portable** from **Applications**.
5. On first launch, choose your target card (**SD2** or **SD1**) and browse to your legally obtained, unheadered Japanese v1.0 *A Link to the Past* ROM (`MD5: 03a63945398191337e896e5771f77173`).

> **Note:** No Nintendo ROMs or copyrighted game assets are included in this repository or release packages.

## Controls

| Button | Action |
| :--- | :--- |
| `D-Pad` | Navigate menus & Starting Equipment grid |
| `Left` / `Right` | Change option value / adjust counters |
| `A` | Confirm / Toggle / Cycle item upgrade |
| `B` | Back / Cancel / Exit |
| `L1` / `R1` | Previous / Next tab |
| `L2` / `R2` | Fast-step numeric values (±10) |
| `X` | Clear tab / Remove staged ROM |
| `Y` | Quick preset / Clear staging set |
| `START` | Add batch to staging / Finalize staged set |

## License

Licensed under the **GNU General Public License v3.0 or later**. See [LICENSE](LICENSE) and [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for full details and upstream attributions.
