<?php
/**
 * ALTTPR Portable — ROM Cosmetics & QoL Applier
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Mirrors alttpr.com's client-side Rom.js cosmetic patches directly in PHP so
 * generated .sfc files are immediately playable on handhelds with user feel settings.
 */

namespace AlttprPortable\Patch;

use ALttP\Rom;
use ALttP\Support\Zspr;

final class RomCosmetics
{
    /**
     * Apply cosmetic and QoL ROM settings prior to final checksum calculation.
     *
     * @param Rom   $rom
     * @param array $cosmetics Keys: heart_speed, heart_color, menu_speed, quickswap,
     *                         music_on, msu1_resume, reduce_flashing, sprite_path
     * @param bool  $tournament
     * @param bool  $allowQuickswap
     */
    public static function apply(Rom $rom, array $cosmetics, bool $tournament = false, bool $allowQuickswap = true): void
    {
        $heartSpeed = (string) ($cosmetics['heart_speed'] ?? 'half');
        $rom->setHeartBeepSpeed($heartSpeed);

        $heartColor = (string) ($cosmetics['heart_color'] ?? 'red');
        if ($heartColor === 'random') {
            $colors = ['red', 'blue', 'green', 'yellow'];
            $heartColor = $colors[random_int(0, count($colors) - 1)];
        }
        $rom->setHeartColors($heartColor);

        $menuSpeed = (string) ($cosmetics['menu_speed'] ?? 'normal');
        $rom->setMenuSpeed($menuSpeed);

        $quickswap = (bool) ($cosmetics['quickswap'] ?? false);
        if (!$tournament || $allowQuickswap) {
            $rom->setQuickSwap($quickswap);
        } else {
            $rom->setQuickSwap(false);
        }

        // Background Music (Rom.js: 0x18021A = 0x01 mute, 0x00 enabled)
        $musicOn = (bool) ($cosmetics['music_on'] ?? true);
        $rom->write(0x18021A, pack('C', $musicOn ? 0x00 : 0x01));

        // MSU-1 Resume (Rom.js: write 0x00, 0x00 to 0x18021D..1E when disabled)
        $msu1Resume = (bool) ($cosmetics['msu1_resume'] ?? true);
        if (!$msu1Resume) {
            $rom->write(0x18021D, pack('CC', 0x00, 0x00));
        }

        // Reduce Flashing (Rom.js: 0x18017F = 0x01 enabled, 0x00 disabled)
        $reduceFlashing = (bool) ($cosmetics['reduce_flashing'] ?? false);
        $rom->write(0x18017F, pack('C', $reduceFlashing ? 0x01 : 0x00));

        // Optional custom .zspr sprite (Default Link if omitted or missing)
        $spritePath = (string) ($cosmetics['sprite_path'] ?? '');
        if ($spritePath !== '' && is_file($spritePath) && is_readable($spritePath)) {
            $zspr = new Zspr($spritePath);
            $rom->write(0x80000, $zspr->getPixelBytes(), false);
            $rom->write(0xDD308, $zspr->getPaletteBytes(), false);
            $rom->write(0xDEDF5, $zspr->getGlovesBytes(), false);
        }
    }
}
