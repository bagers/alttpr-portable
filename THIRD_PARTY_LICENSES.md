# Third-Party Licenses & Notices

**ALTTPR Portable** is licensed under the **GNU General Public License v3.0 or later** (`LICENSE`).
This project incorporates and bundles the following open-source components, each retaining its original copyright notice and license terms:

---

## 1. ALttP VT Randomizer (`sporchia/alttp_vt_randomizer`)
- **Upstream:** https://github.com/sporchia/alttp_vt_randomizer
- **License:** MIT License
- **Copyright:** Copyright (c) 2016 sporchia and contributors
- **Usage:** Core offline PHP item randomization, logic engine, customizer rules, and ROM patching.

## 2. Z3 Randomizer ASM / Base Patch (`KatDevsGames/z3randomizer`)
- **Upstream:** https://github.com/KatDevsGames/z3randomizer
- **License:** MIT License
- **Usage:** Base ROM BPS/JSON patch and ASM definitions used by `alttp_vt_randomizer`.

## 3. Enemizer Boss Randomizer Logic & Base Patch (`zarby89/Enemizer`)
- **Upstream:** https://github.com/zarby89/Enemizer
- **License:** MIT License
- **Copyright:** Copyright (c) Zarby89, Sosuke3, and contributors
- **Usage:** Pure-PHP Boss Shuffle ROM patcher (`backend/src/BossShuffle/`) derived from `EnemizerLibrary/BossRandomizer` and `enemizerBasePatch.json`.

## 4. SDL2
- **Upstream:** https://www.libsdl.org/
- **License:** zlib License
- **Usage:** Native handheld/desktop rendering and gamepad input handling.

## 5. stb_truetype (`nothings/stb`)
- **Upstream:** https://github.com/nothings/stb
- **License:** Public Domain / MIT License (dual-licensed)
- **Usage:** Zero-dependency TrueType font rasterization (eliminating `SDL2_ttf` / `freetype` / `harfbuzz` runtime dependencies across handheld firmwares).

## 6. nlohmann/json
- **Upstream:** https://github.com/nlohmann/json
- **License:** MIT License
- **Copyright:** Copyright (c) 2013-2026 Niels Lohmann
- **Usage:** JSON configuration, preset serialization, and UI-to-backend IPC.

## 7. PHP CLI Runtime (Standalone Bundled Subprocess)
- **Upstream:** https://www.php.net/ (built via [`static-php-cli`](https://github.com/crazywhalecc/static-php-cli), MIT License)
- **License:** PHP License, version 3.01 (https://www.php.net/license/3_01.txt)
- **Usage:** Executed strictly as an unmodified, standalone external CLI binary via OS subprocess (`exec`) ("mere aggregation"). Not linked into the GPLv3 frontend binary.

## 8. GNU FreeFont (`FreeSansBold.ttf`, `FreeMonoBold.ttf`)
- **Upstream:** https://www.gnu.org/software/freefont/
- **License:** GNU GPL v3.0 or later with font embedding exception
- **Usage:** Crisp 640×480 handheld UI typography.

## 9. Nintendo / Game Assets Notice
- **No copyrighted ROMs, game graphics, music, or Nintendo intellectual property are distributed with this project.**
- Users must supply their own legally obtained, unheadered Japanese v1.0 *The Legend of Zelda: A Link to the Past* ROM (`MD5: 03a63945398191337e896e5771f77173`).
