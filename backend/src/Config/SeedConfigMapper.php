<?php
/**
 * ALTTPR Portable — Seed Configuration Mapper
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Maps our unified ALTTPR-compatible JSON preset schema into ALttP\World
 * configuration, starting equipment, customizer settings, glitch logic,
 * and Item Pool tweaks (including Half Magic -> Quarter Magic).
 */

namespace AlttprPortable\Config;

use ALttP\Item;
use ALttP\Support\ItemCollection;
use ALttP\World;
use Exception;
use Illuminate\Support\Arr;

final class SeedConfigMapper
{
    public const LOGIC_MAP = [
        'none' => 'NoGlitches',
        'overworld_glitches' => 'OverworldGlitches',
        'hybrid_major_glitches' => 'HybridMajorGlitches',
        'major_glitches' => 'MajorGlitches',
        'no_logic' => 'NoLogic',
    ];

    /**
     * Default configuration matching alttpr.com Open/Standard customizer defaults.
     */
    public static function defaults(): array
    {
        return [
            'mode' => 'open',
            'goal' => 'ganon',
            'glitches' => 'none',
            'item_placement' => 'advanced',
            'dungeon_items' => 'standard',
            'accessibility' => 'items',
            'weapons' => 'randomized',
            'hints' => 'on',
            'spoilers' => 'on',
            'tournament' => false,
            'allow_quickswap' => true,
            'pseudoboots' => false,
            'crystals' => [
                'tower' => '7',
                'ganon' => '7',
            ],
            'item' => [
                'pool' => 'normal',
                'functionality' => 'normal',
            ],
            'enemizer' => [
                'boss_shuffle' => 'none',
                'enemy_shuffle' => 'none',
                'enemy_damage' => 'default',
                'enemy_health' => 'default',
                'pot_shuffle' => 'off',
            ],
            'entrances' => 'none',
            'pool_tweaks' => [
                'quarter_magic' => false,
                'triforce_pieces_total' => 30,
            ],
            'eq' => [],
            'custom' => [
                'prize.crossWorld' => true,
                'prize.shufflePendants' => true,
                'prize.shuffleCrystals' => true,
                'region.bossNormalLocation' => true,
                'spoil.BootsLocation' => false,
                'rom.mapOnPickup' => false,
                'item.require.Lamp' => false, // UI: "Allow dark room navigation" (inverted for engine)
                'rom.freeItemText' => false,
                'rom.freeItemMenu' => false,
                'region.wildCompasses' => false,
                'region.wildMaps' => false,
                'region.wildKeys' => false,
                'region.wildBigKeys' => false,
                'rom.rupeeBow' => false,
                'rom.genericKeys' => false,
                'rom.dungeonCount' => 'off',
                'rom.timerMode' => 'off',
                'rom.timerStart' => 0,
                'item.value.GreenClock' => 240,
                'item.value.BlueClock' => 120,
                'item.value.RedClock' => -120,
                'item.value.Rupoor' => 10,
                'item.Goal.Required' => 20,
                'rom.logicMode' => 'NoGlitches',
                'canBootsClip' => false,
                'canBunnyRevive' => false,
                'canBunnySurf' => false,
                'canDungeonRevive' => false,
                'canFakeFlipper' => false,
                'canMirrorClip' => false,
                'canMirrorWrap' => false,
                'canOneFrameClipOW' => false,
                'canOneFrameClipUW' => false,
                'canOWYBA' => false,
                'canSuperBunny' => false,
                'canSuperSpeed' => false,
                'canWaterFairyRevive' => false,
                'canWaterWalk' => false,
            ],
            'cosmetics' => [
                'heart_speed' => 'half',
                'heart_color' => 'red',
                'menu_speed' => 'normal',
                'quickswap' => true,
                'music_on' => true,
                'msu1_resume' => true,
                'reduce_flashing' => false,
                'sprite_path' => '',
            ],
        ];
    }

    /**
     * Build a configured ALttP\World from user JSON settings.
     *
     * @return array{world:World, meta:array, config:array}
     */
    public static function buildWorld(array $rawConfig): array
    {
        $cfg = array_replace_recursive(self::defaults(), $rawConfig);

        $crystalsGanon = $cfg['crystals']['ganon'] ?? '7';
        $crystalsGanonVal = ($crystalsGanon === 'random') ? get_random_int(0, 7) : (int) $crystalsGanon;

        $crystalsTower = $cfg['crystals']['tower'] ?? '7';
        $crystalsTowerVal = ($crystalsTower === 'random') ? get_random_int(0, 7) : (int) $crystalsTower;

        $glitchesKey = (string) ($cfg['glitches'] ?? 'none');
        $logic = self::LOGIC_MAP[$glitchesKey] ?? 'NoGlitches';

        $tournament = (bool) ($cfg['tournament'] ?? false);
        $spoilers = (string) ($cfg['spoilers'] ?? 'on');
        if (!$tournament && $spoilers === 'off') {
            // Allow user to still choose spoilers off locally if explicitly desired
        } elseif (!in_array($spoilers, ['on', 'off', 'generate', 'mystery'], true)) {
            $spoilers = 'on';
        }

        // Flatten custom settings (handles both nested and dot-key formats from alttpr.com JSON)
        $customData = Arr::dot($cfg['custom'] ?? []);

        // Sync dungeon_items preset with wild* flags unless explicitly customized
        $dungeonItems = (string) ($cfg['dungeon_items'] ?? 'standard');
        $wildMaps = (bool) ($customData['region.wildMaps'] ?? false);
        $wildCompasses = (bool) ($customData['region.wildCompasses'] ?? false);
        $wildKeys = (bool) ($customData['region.wildKeys'] ?? false);
        $wildBigKeys = (bool) ($customData['region.wildBigKeys'] ?? false);

        if ($dungeonItems === 'mc') {
            $wildMaps = true;
            $wildCompasses = true;
        } elseif ($dungeonItems === 'mcs') {
            $wildMaps = true;
            $wildCompasses = true;
            $wildKeys = true;
        } elseif ($dungeonItems === 'full') {
            $wildMaps = true;
            $wildCompasses = true;
            $wildKeys = true;
            $wildBigKeys = true;
        }
        $customData['region.wildMaps'] = $wildMaps;
        $customData['region.wildCompasses'] = $wildCompasses;
        $customData['region.wildKeys'] = $wildKeys;
        $customData['region.wildBigKeys'] = $wildBigKeys;

        // Mirror CustomizerController.php lines 155-170
        $customData['spoil.Hints'] = (string) ($cfg['hints'] ?? 'on');
        $allowDark = (bool) ($customData['item.require.Lamp'] ?? false);
        $customData['item.require.Lamp'] = $allowDark ? 0 : 1;

        if (!empty($customData['rom.freeItemMenu'])) {
            $customData['rom.freeItemMenu'] = 0x00
                | (($wildCompasses ? 1 : 0) << 3)
                | (($wildMaps ? 1 : 0) << 2)
                | (($wildBigKeys ? 1 : 0) << 1)
                | ($wildKeys ? 1 : 0);
        } else {
            $customData['rom.freeItemMenu'] = 0x00;
        }

        if (!empty($customData['rom.freeItemText'])) {
            $customData['rom.freeItemText'] = 0x10
                | (($wildBigKeys ? 1 : 0) << 3)
                | (($wildMaps ? 1 : 0) << 2)
                | (($wildCompasses ? 1 : 0) << 1)
                | ($wildKeys ? 1 : 0);
        } else {
            $customData['rom.freeItemText'] = 0x00;
        }

        // Sync rom.logicMode with selected logic unless customizer overrode it
        if (empty($customData['rom.logicMode'])) {
            $customData['rom.logicMode'] = $logic;
        }

        // Item pool difficulty + custom pool tweaks (Half Magic -> Quarter Magic!)
        $itemPoolDiff = (string) ($cfg['item']['pool'] ?? 'normal');
        $quarterMagic = (bool) ($cfg['pool_tweaks']['quarter_magic'] ?? false);
        if ($quarterMagic) {
            $customData['item.count.HalfMagic'] = 0;
            $customData['item.count.QuarterMagic'] = 1;
        }

        // Triforce Hunt / Ganonhunt validation & counts
        $goal = (string) ($cfg['goal'] ?? 'ganon');
        if (in_array($goal, ['triforce-hunt', 'ganonhunt'], true)) {
            $reqPieces = max(1, (int) ($customData['item.Goal.Required'] ?? 20));
            $totalPieces = max($reqPieces, (int) ($cfg['pool_tweaks']['triforce_pieces_total'] ?? 30));
            $customData['item.Goal.Required'] = $reqPieces;
            $customData['item.count.TriforcePiece'] = $totalPieces;
        } else {
            // Ensure non-Triforce goals (ganon, fast_ganon, dungeons, pedestal) do not
            // inherit the default 20 and accidentally activate the Triforce HUD counter.
            $customData['item.Goal.Required'] = 0;
            unset($customData['item.count.TriforcePiece']);
        }

        // Determine if any custom item count override requires custom difficulty mode
        $useCustomDifficulty = $quarterMagic
            || in_array($goal, ['triforce-hunt', 'ganonhunt'], true)
            || self::hasCustomOverrides($cfg);

        $worldConfig = array_merge([
            'difficulty' => $useCustomDifficulty ? 'custom' : $itemPoolDiff,
            'itemPlacement' => (string) ($cfg['item_placement'] ?? 'advanced'),
            'dungeonItems' => $dungeonItems,
            'accessibility' => (string) ($cfg['accessibility'] ?? 'items'),
            'goal' => $goal,
            'crystals.ganon' => $crystalsGanonVal,
            'crystals.tower' => $crystalsTowerVal,
            'entrances' => 'none', // Deferred in v1.0
            'mode.weapons' => (string) ($cfg['weapons'] ?? 'randomized'),
            'tournament' => $tournament,
            'spoilers' => $spoilers,
            'allow_quickswap' => (bool) ($cfg['allow_quickswap'] ?? true),
            'override_start_screen' => false,
            'pseudoboots' => (bool) ($cfg['pseudoboots'] ?? false),
            'logic' => $logic,
            'item.pool' => $itemPoolDiff,
            'item.functionality' => (string) ($cfg['item']['functionality'] ?? 'normal'),
            'enemizer.bossShuffle' => (string) ($cfg['enemizer']['boss_shuffle'] ?? 'none'),
            'enemizer.enemyShuffle' => 'none',     // Deferred in v1.0
            'enemizer.enemyDamage' => 'default',   // Deferred in v1.0
            'enemizer.enemyHealth' => 'default',   // Deferred in v1.0
            'enemizer.potShuffle' => 'off',
            'customPrizePacks' => false,
        ], $customData);

        $mode = (string) ($cfg['mode'] ?? 'open');
        $world = World::factory($mode, $worldConfig);

        // Baseline bomb/arrow capacities (matching CustomizerController.php lines 215-220)
        $world->setPreCollectedItems(new ItemCollection([
            Item::get('BombUpgrade10', $world),
            Item::get('ArrowUpgrade10', $world),
            Item::get('ArrowUpgrade10', $world),
            Item::get('ArrowUpgrade10', $world),
        ]));

        // Starting Equipment (eq array of ALTTPR item names, e.g. ['PegasusBoots', 'MoonPearl'])
        $eqList = $cfg['eq'] ?? [];
        if (is_array($eqList)) {
            foreach ($eqList as $itemName) {
                $itemName = (string) $itemName;
                if ($itemName === '' || $itemName === 'BossHeartContainer') {
                    // Heart containers handled below or directly
                }
                try {
                    $placeItem = Item::get($itemName, $world);
                    if ($world->config('mode.weapons') === 'swordless' && $placeItem instanceof Item\Sword) {
                        $placeItem = Item::get('TwentyRupees2', $world);
                    }
                    $world->addPreCollectedItem($placeItem);
                } catch (Exception $e) {
                    // Skip unknown equipment identifiers gracefully
                }
            }
        }

        // Starting Rupees (if > 0)
        $startRupees = (int) ($cfg['start_rupees'] ?? 0);
        if ($startRupees > 0) {
            // Handled via initial_sram after World::writeToRom
        }

        $meta = [
            'entry_crystals_ganon' => (string) $crystalsGanon,
            'entry_crystals_tower' => (string) $crystalsTower,
            'worlds' => 1,
            'difficulty' => $itemPoolDiff,
            'mode' => $mode,
            'goal' => $goal,
            'logic' => $logic,
            'quarter_magic' => $quarterMagic,
        ];

        return [
            'world' => $world,
            'meta' => $meta,
            'config' => $cfg,
        ];
    }

    private static function hasCustomOverrides(array $cfg): bool
    {
        return !empty($cfg['eq']) || !empty($cfg['custom']['rom.rupeeBow']) || !empty($cfg['custom']['rom.genericKeys']);
    }
}
