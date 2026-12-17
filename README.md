# ALTTPR Portable

An offline, handheld-native **A Link to the Past Randomizer** batch generator with a Classic SNES-themed UI, built for **PortMaster (`aarch64`)** (muOS, ArkOS, KNULLI, ROCKNIX, JELOS, AmberELEC, CrossMix, Batocera) and **muOS** native Applications.

Powered by an embedded headless port of [`sporchia/alttp_vt_randomizer`](https://github.com/sporchia/alttp_vt_randomizer) running on a standalone static ARM64 PHP 8.2 runtime, paired with a zero-extra-dep C++17 + SDL2 (`stb_truetype`) gamepad frontend and a pure-PHP Boss Shuffle ROM patcher derived from [`zarby89/Enemizer`](https://github.com/zarby89/Enemizer).

> [!NOTE]
> **Transparency & Non-Commercial Notice:** This is an early-alpha, free, non-commercial hobby project built with AI-assisted coding by a non-programmer for personal handheld use and shared openly under GNU GPL v3.0 in case others find it useful. No donations, tips, or monetization are accepted or requested, and all credit for the underlying randomizer logic and patching goes to the upstream [`alttp_vt_randomizer`](https://github.com/sporchia/alttp_vt_randomizer), [`z3randomizer`](https://github.com/KatDevsGames/z3randomizer), and [`Enemizer`](https://github.com/zarby89/Enemizer) contributors.

---

## Features

- **100% Offline ROM Generation:** No Wi-Fi, web server, or PC required once installed.
- **Full Customizer Parity (Handheld-Tailored):**
  - Core generation options (`World State`, `Goal`, `Tower/Ganon Crystals`, `Dungeon Item Shuffle`, `Item Placement`, `Accessibility`, `Swords`, `Boss Shuffle`, `Item Pool Difficulty`, `Item Functionality`, `Hints`, `Spoilers`, `Glitches Required`, `Normal / Race ROM`).
  - **ROM Cosmetics & Feel:** Heart Speed, Heart Color, Menu Speed, Quickswap, Background Music, MSU-1 Resume, Reduce Flashing, and optional custom `.zspr` sprites.
  - **Live Patch Checklist & Telemetry:** Spoiler-safe, Morphe-style step-by-step live patching log with per-step timing and PHP memory usage (toggleable between Detailed and Compact views with `Y`).
  - **Advanced Customizer Settings & Individual Glitch Logic Toggles.**
  - **Classic ALttP 2D Starting Equipment Grid:** Toggle/cycle Mail, Sword, Shield, Pearl, Bottles, Pegasus Boots, Rods, Medallions, Hearts, and Rupees with the D-Pad.
  - **Item Pool Tweaks:** 1-click **Half Magic → Quarter Magic** swap, synced **Start with Pegasus Boots** toggle, and Triforce Piece count.
- **Multi-Batch Staging Workflow:**
  - Generate multiple batches with different settings into a temporary staging set.
  - Finalize the whole set into `<SD>/ROMS/Zelda Randomizer/batch##/` with automatic `batch##` numbering (respecting existing padded or unpadded folders; defaults to `batch01` when empty), alphabetical `1_`, `2_`, `3_` prefixing on `.sfc` ROMs, and unnumbered `.txt` spoiler files so ROMs stay grouped cleanly at the top.
- **Readable or JSON Spoiler `.txt` Files:** Toggle between a human-readable plain-text spoiler/playthrough log and standard `alttpr.com` JSON format.
- **Classic ALttP SNES UI & Nintendo Controls:** `A` Confirm/Toggle, `B` Back/Cancel, `L1`/`R1` Switch Tabs, `START` Generate/Finalize.

## Installation

### Option 1: PortMaster (muOS, ArkOS, KNULLI, ROCKNIX, JELOS, AmberELEC, CrossMix, Batocera — `aarch64`)
1. Download `alttpr-portable-vX.Y.Z-portmaster-aarch64.zip` from [GitHub Releases](../../releases).
2. Drop the `.zip` into PortMaster's `autoinstall/` folder and open **PortMaster** (or unzip `ALTTPR Portable - PM.sh` and `alttprportable/` into your device's `ports/` folder).
3. Launch **ALTTPR Portable - PM** from **Ports**.
4. On first launch, confirm your detected storage root / output folder and browse to your legally obtained, unheadered Japanese v1.0 *A Link to the Past* ROM (`MD5: 03a63945398191337e896e5771f77173`).

### Option 2: Native muOS Application (`.muxapp`)
1. Download `alttpr-portable-vX.Y.Z-muos-aarch64.muxapp` from [GitHub Releases](../../releases).
2. Copy the `.muxapp` file to `/mnt/sdcard/ARCHIVE/` (SD2) or `/mnt/mmc/ARCHIVE/` (SD1).
3. On your handheld, open **Applications → Archive Manager** and install `alttpr-portable-...muxapp`.
4. Launch **ALTTPR Portable** from **Applications**.
5. On first launch, choose your storage root / output folder and browse to your legally obtained, unheadered Japanese v1.0 *A Link to the Past* ROM (`MD5: 03a63945398191337e896e5771f77173`).
6. To uninstall the muOS app cleanly later (with an optional backup of custom presets, never touching your generated ROMs), open the **`APP`** tab and select **`[ UNINSTALL ALTTPR PORTABLE ]`**.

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

## About & Credits

- **AI-Assisted Hobby Project:** Written with an AI coding assistant while directed and hardware-tested on an Anbernic RG35XX-H running muOS. Bug reports, feedback, and pull requests from the community are very welcome!
- **Strictly Non-Commercial:** Free and open source forever — no donations, sponsorships, or monetization.
- **Upstream Credits:** Huge thanks to [`sporchia/alttp_vt_randomizer`](https://github.com/sporchia/alttp_vt_randomizer), [`KatDevsGames/z3randomizer`](https://github.com/KatDevsGames/z3randomizer), [`zarby89/Enemizer`](https://github.com/zarby89/Enemizer), [PortMaster](https://portmaster.games/), and [muOS](https://muos.dev/). See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for all licenses and attributions.

## License

Licensed under the **GNU General Public License v3.0 or later**. See [LICENSE](LICENSE) and [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for full details and upstream attributions.
