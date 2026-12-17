<?php
/**
 * ALTTPR Portable — Spoiler & Hint File Formatter
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Supports both:
 *  - 'json'     : Standard alttpr.com pretty-printed JSON saved as .txt
 *  - 'readable' : Clean, structured plain-text spoiler/hint log easy to scan
 */

namespace AlttprPortable\Spoiler;

final class SpoilerFormatter
{
    public const FORMAT_READABLE = 'readable';
    public const FORMAT_JSON = 'json';

    /**
     * Format a spoiler array into the requested text representation.
     */
    public static function format(array $spoiler, string $format = self::FORMAT_READABLE, array $extraMeta = []): string
    {
        if ($format === self::FORMAT_JSON) {
            return json_encode($spoiler, JSON_PRETTY_PRINT | JSON_UNESCAPED_SLASHES) . "\n";
        }

        return self::formatReadable($spoiler, $extraMeta);
    }

    private static function formatReadable(array $spoiler, array $extraMeta): string
    {
        $lines = [];
        $meta = $spoiler['meta'] ?? [];

        $lines[] = '========================================================================';
        $lines[] = '  A LINK TO THE PAST RANDOMIZER — SPOILER & HINT LOG';
        $lines[] = '========================================================================';
        if (!empty($extraMeta['filename'])) {
            $lines[] = 'ROM File    : ' . $extraMeta['filename'];
        }
        if (!empty($extraMeta['hash'])) {
            $lines[] = 'Seed Hash   : ' . $extraMeta['hash'];
        }
        if (!empty($extraMeta['file_select_hash']) && is_array($extraMeta['file_select_hash'])) {
            $lines[] = 'File Select : [ ' . implode(' | ', $extraMeta['file_select_hash']) . ' ]';
        }
        $lines[] = 'Mode / Goal : ' . ($meta['mode'] ?? '?') . ' / ' . ($meta['goal'] ?? '?');
        $lines[] = 'Logic       : ' . ($meta['logic'] ?? '?') . ' | Weapons: ' . ($meta['weapons'] ?? '?');
        $lines[] = 'Placement   : ' . ($meta['item_placement'] ?? '?') . ' | Dungeon Items: ' . ($meta['dungeon_items'] ?? '?');
        $lines[] = 'Accessibility: ' . ($meta['accessibility'] ?? '?') . ' | Pool: ' . ($meta['item_pool'] ?? '?');
        $lines[] = 'Crystals    : Tower=' . ($meta['entry_crystals_tower'] ?? '?') . ', Ganon=' . ($meta['entry_crystals_ganon'] ?? '?');
        if (!empty($meta['enemizer.boss_shuffle']) && $meta['enemizer.boss_shuffle'] !== 'none') {
            $lines[] = 'Boss Shuffle: ' . $meta['enemizer.boss_shuffle'];
        }
        if (!empty($extraMeta['quarter_magic'])) {
            $lines[] = 'Pool Tweak  : Quarter Magic (replaces Half Magic)';
        }
        if (!empty($meta['build'])) {
            $lines[] = 'Build       : ' . $meta['build'];
        }
        $lines[] = '';

        // Starting Equipment
        if (!empty($spoiler['Equipped']) && is_array($spoiler['Equipped'])) {
            $lines[] = '------------------------------------------------------------------------';
            $lines[] = '  STARTING EQUIPMENT';
            $lines[] = '------------------------------------------------------------------------';
            foreach ($spoiler['Equipped'] as $k => $v) {
                $lines[] = sprintf('  %-36s : %s', (string) $k, self::cleanKey(self::stringify($v)));
            }
            $lines[] = '';
        }

        // Bosses (especially handy when Boss Shuffle is active!)
        if (!empty($spoiler['Bosses']) && is_array($spoiler['Bosses'])) {
            $lines[] = '------------------------------------------------------------------------';
            $lines[] = '  DUNGEON BOSSES';
            $lines[] = '------------------------------------------------------------------------';
            foreach ($spoiler['Bosses'] as $dungeon => $boss) {
                $lines[] = sprintf('  %-36s : %s', (string) $dungeon, self::cleanKey(self::stringify($boss)));
            }
            $lines[] = '';
        }

        // Special (Medallions, Prizes, Crystals)
        if (!empty($spoiler['Special']) && is_array($spoiler['Special'])) {
            $lines[] = '------------------------------------------------------------------------';
            $lines[] = '  SPECIAL (MEDALLIONS & PRIZES)';
            $lines[] = '------------------------------------------------------------------------';
            foreach ($spoiler['Special'] as $k => $v) {
                $lines[] = sprintf('  %-36s : %s', self::cleanKey((string) $k), self::cleanKey(self::stringify($v)));
            }
            $lines[] = '';
        }

        // Playthrough Spheres (Logical Progression Path)
        if (!empty($spoiler['playthrough']) && is_array($spoiler['playthrough'])) {
            $lines[] = '========================================================================';
            $lines[] = '  PLAYTHROUGH (SPHERE BY SPHERE)';
            $lines[] = '========================================================================';
            foreach ($spoiler['playthrough'] as $sphereKey => $sphereData) {
                if (!is_array($sphereData)) {
                    $lines[] = sprintf('  %s: %s', (string) $sphereKey, self::stringify($sphereData));
                    continue;
                }
                $lines[] = sprintf('[Sphere %s]', (string) $sphereKey);
                foreach ($sphereData as $region => $locs) {
                    if (is_array($locs)) {
                        $lines[] = '  ' . (string) $region . ':';
                        foreach ($locs as $loc => $item) {
                            $lines[] = sprintf('    %-40s -> %s', self::cleanKey((string) $loc), self::cleanKey(self::stringify($item)));
                        }
                    } else {
                        $lines[] = sprintf('  %-42s -> %s', self::cleanKey((string) $region), self::cleanKey(self::stringify($locs)));
                    }
                }
                $lines[] = '';
            }
        }

        // Shops (if present)
        if (!empty($spoiler['Shops']) && is_array($spoiler['Shops'])) {
            $lines[] = '------------------------------------------------------------------------';
            $lines[] = '  SHOPS';
            $lines[] = '------------------------------------------------------------------------';
            foreach ($spoiler['Shops'] as $shop) {
                if (!is_array($shop)) {
                    continue;
                }
                $loc = $shop['location'] ?? 'Shop';
                $items = [];
                foreach (['item_0', 'item_1', 'item_2'] as $slot) {
                    if (!empty($shop[$slot]['item'])) {
                        $price = $shop[$slot]['price'] ?? 0;
                        $items[] = self::cleanKey((string) $shop[$slot]['item']) . " ({$price}r)";
                    }
                }
                $lines[] = sprintf('  %-30s : %s', $loc, implode(', ', $items));
            }
            $lines[] = '';
        }

        // Full Region Location Dump
        $skipSections = ['meta', 'playthrough', 'Bosses', 'Special', 'Equipped', 'Shops', 'Drops'];
        $lines[] = '========================================================================';
        $lines[] = '  ALL ITEM LOCATIONS BY REGION';
        $lines[] = '========================================================================';
        foreach ($spoiler as $section => $entries) {
            if (in_array($section, $skipSections, true) || !is_array($entries)) {
                continue;
            }
            $lines[] = '[' . (string) $section . ']';
            foreach ($entries as $loc => $item) {
                $lines[] = sprintf('  %-44s : %s', self::cleanKey((string) $loc), self::cleanKey(self::stringify($item)));
            }
            $lines[] = '';
        }

        return implode("\n", $lines) . "\n";
    }

    private static function cleanKey(string $s): string
    {
        return preg_replace('/:\d+$/', '', $s);
    }

    private static function stringify($val): string
    {
        if (is_bool($val)) {
            return $val ? 'true' : 'false';
        }
        if (is_array($val)) {
            return json_encode($val, JSON_UNESCAPED_SLASHES);
        }
        return (string) $val;
    }
}
