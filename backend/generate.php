#!/usr/bin/env php
<?php
/**
 * ALTTPR Portable — Headless Batch ROM Generator CLI
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Invoked by the C++17 SDL2 UI (or directly from the command line) to validate
 * the JP 1.0 base ROM and generate 1..N randomized .sfc ROMs + paired .txt
 * spoiler/hint files into the staging directory while streaming JSON progress.
 *
 * Usage:
 *   php generate.php --check-rom --base-rom=/path/to/jp10.sfc
 *   php generate.php --config=/path/to/config.json --base-rom=/path/to/jp10.sfc \
 *                    --out-dir=/path/to/staging [--count=3] [--spoiler-format=readable|json]
 */

declare(strict_types=1);

ini_set('memory_limit', '512M');
error_reporting(E_ALL & ~E_DEPRECATED);

require __DIR__ . '/vendor/autoload.php';

use ALttP\Randomizer;
use ALttP\Rom;
use ALttP\Support\WorldCollection;
use AlttprPortable\BossShuffle\EnemizerPatcherInterface;
use AlttprPortable\BossShuffle\PurePhpBossShufflePatcher;
use AlttprPortable\Config\SeedConfigMapper;
use AlttprPortable\Patch\BpsPatcher;
use AlttprPortable\Patch\RomCosmetics;
use AlttprPortable\Spoiler\SpoilerFormatter;

// Start-screen hash byte -> human-readable ALttP icon name (Rom::START_SCREEN_HASH order)
const FILE_SELECT_ICONS = [
    0x00 => 'Bow',          0x01 => 'Boomerang',    0x02 => 'Hookshot',     0x03 => 'Bombs',
    0x04 => 'Mushroom',     0x05 => 'Powder',       0x06 => 'Ice Rod',      0x07 => 'Pendant',
    0x08 => 'Bombos',       0x09 => 'Ether',        0x0A => 'Quake',        0x0B => 'Lamp',
    0x0C => 'Hammer',       0x0D => 'Shovel',       0x0E => 'Flute',        0x0F => 'Bug Net',
    0x10 => 'Book',         0x11 => 'Empty Bottle', 0x12 => 'Green Potion', 0x13 => 'Somaria',
    0x14 => 'Cape',         0x15 => 'Mirror',       0x16 => 'Boots',        0x17 => 'Gloves',
    0x18 => 'Flippers',     0x19 => 'Moon Pearl',   0x1A => 'Shield',       0x1B => 'Tunic',
    0x1C => 'Heart',        0x1D => 'Map',          0x1E => 'Compass',      0x1F => 'Big Key',
];

function emitEvent(array $event): void
{
    fwrite(STDOUT, json_encode($event, JSON_UNESCAPED_SLASHES) . "\n");
    fflush(STDOUT);
}

$opts = getopt('', [
    'check-rom',
    'config:',
    'base-rom:',
    'out-dir:',
    'count::',
    'spoiler-format::',
    'bps-patch::',
    'skip-md5',
    'verbose',
]);

if (isset($opts['verbose'])) {
    \AlttprHeadlessLogger::class; // autoloaded
}

$baseRomPath = isset($opts['base-rom']) ? (string) $opts['base-rom'] : '';

// Mode 1: Validate Base ROM
if (isset($opts['check-rom'])) {
    $res = BpsPatcher::validateBaseRom($baseRomPath);
    emitEvent(array_merge(['event' => 'rom_check', 'path' => $baseRomPath], $res));
    exit($res['valid'] ? 0 : 2);
}

$configPath = isset($opts['config']) ? (string) $opts['config'] : '';
$outDir = isset($opts['out-dir']) ? (string) $opts['out-dir'] : '';
$count = max(1, min(100, (int) ($opts['count'] ?? 1)));
$spoilerFormat = (string) ($opts['spoiler-format'] ?? SpoilerFormatter::FORMAT_READABLE);
$bpsPath = isset($opts['bps-patch']) ? (string) $opts['bps-patch'] : (__DIR__ . '/patches/base.bps');
$skipMd5 = isset($opts['skip-md5']);

if ($configPath === '' || !is_readable($configPath)) {
    emitEvent(['event' => 'error', 'message' => 'Config JSON file is missing or unreadable']);
    exit(1);
}
if ($baseRomPath === '' || !is_readable($baseRomPath)) {
    emitEvent(['event' => 'error', 'message' => 'Base JP 1.0 ROM file is missing or unreadable']);
    exit(2);
}
if ($outDir === '' || (!is_dir($outDir) && !@mkdir($outDir, 0775, true))) {
    emitEvent(['event' => 'error', 'message' => 'Output staging directory could not be created']);
    exit(3);
}

$rawConfig = json_decode((string) file_get_contents($configPath), true);
if (!is_array($rawConfig)) {
    emitEvent(['event' => 'error', 'message' => 'Invalid JSON in configuration file']);
    exit(1);
}

if (!$skipMd5) {
    $check = BpsPatcher::validateBaseRom($baseRomPath);
    if (!$check['valid']) {
        emitEvent(['event' => 'error', 'message' => 'Base ROM check failed: ' . $check['reason']]);
        exit(2);
    }
}

// Prepare base-patched 2 MB ROM once for the entire batch
$basePatchedTemp = tempnam(sys_get_temp_dir(), 'alttpr_base_');
if ($basePatchedTemp === false) {
    emitEvent(['event' => 'error', 'message' => 'Could not allocate temporary file for base patch']);
    exit(4);
}

register_shutdown_function(static function () use ($basePatchedTemp): void {
    if (is_file($basePatchedTemp)) {
        @unlink($basePatchedTemp);
    }
});

try {
    emitEvent(['event' => 'progress', 'stage' => 'base_patch', 'current' => 0, 'total' => $count, 'pct' => 5]);
    if (!$skipMd5 && is_readable($bpsPath)) {
        BpsPatcher::applyFile($baseRomPath, $bpsPath, $basePatchedTemp, true);
    } else {
        // Synthetic / pre-patched 2 MB ROM fallback (used in unit tests without copyrighted ROM)
        copy($baseRomPath, $basePatchedTemp);
    }

    /** @var EnemizerPatcherInterface $enemizerPatcher */
    $enemizerPatcher = class_exists(PurePhpBossShufflePatcher::class)
        ? new PurePhpBossShufflePatcher()
        : null;

    $results = [];

    for ($i = 1; $i <= $count; $i++) {
        $basePct = (int) round((($i - 1) / $count) * 90) + 5;
        emitEvent([
            'event' => 'progress',
            'stage' => 'randomizing',
            'current' => $i,
            'total' => $count,
            'pct' => $basePct,
        ]);

        // Retry loop for rare unwinnable custom seeds (up to 5 attempts)
        $world = null;
        $rand = null;
        $meta = [];
        $cfg = [];
        $lastErr = null;
        for ($attempt = 1; $attempt <= 5; $attempt++) {
            try {
                // Reset static caches and single-player world ID counter between seeds
                \ALttP\Item::clearCache();
                \ALttP\Boss::clearCache();
                $refMaxWorld = new \ReflectionProperty(\ALttP\World::class, 'max_world');
                $refMaxWorld->setAccessible(true);
                $refMaxWorld->setValue(null, 1);

                $built = SeedConfigMapper::buildWorld($rawConfig);
                $world = $built['world'];
                $meta = $built['meta'];
                $cfg = $built['config'];

                $rand = new Randomizer([$world]);
                $rand->randomize();

                $worlds = new WorldCollection($rand->getWorlds());
                if (!$worlds->isWinnable()) {
                    throw new \RuntimeException('Generated seed was unwinnable');
                }
                $lastErr = null;
                break;
            } catch (\Throwable $e) {
                $lastErr = $e;
            }
        }
        if ($lastErr !== null || $world === null) {
            throw new \RuntimeException('Failed to generate winnable seed: ' . ($lastErr ? $lastErr->getMessage() : 'unknown'));
        }

        emitEvent([
            'event' => 'progress',
            'stage' => 'patching_rom',
            'current' => $i,
            'total' => $count,
            'pct' => min(95, $basePct + (int) round(45 / $count)),
        ]);

        $rom = new Rom($basePatchedTemp);
        $rom->resize(Rom::SIZE);

        // Apply starting rupees via InitialSram if configured
        $startRupees = (int) ($cfg['start_rupees'] ?? 0);
        if ($startRupees > 0) {
            $rom->initial_sram->setStartingRupees($startRupees);
        }

        $world->writeToRom($rom, true);

        // Pure-PHP Boss Shuffle (via pluggable EnemizerPatcherInterface)
        if ($enemizerPatcher !== null && $enemizerPatcher->isNeeded($world)) {
            $enemizerPatcher->apply($world, $rom, $basePatchedTemp);
        }

        $tournament = (bool) ($cfg['tournament'] ?? false);
        if ($tournament) {
            $rom->setTournamentType('standard');
            $rom->rummageTable();
        }

        // Apply ROM cosmetics & feel settings
        RomCosmetics::apply(
            $rom,
            $cfg['cosmetics'] ?? [],
            $tournament,
            (bool) ($cfg['allow_quickswap'] ?? true)
        );

        $rom->updateChecksum();

        $seedRecord = $world->getSeedRecord();
        $hash = $seedRecord->hash;
        $hashBytes = $seedRecord->hashArray();
        $iconNames = array_map(
            static fn (int $b): string => FILE_SELECT_ICONS[$b & 0x1F] ?? sprintf('0x%02X', $b),
            $hashBytes
        );

        // Exact alttpr.com filename format:
        //   alttpr - NoGlitches-open-ganon_8vwe7gaXGA.sfc
        //   alttpr - NoGlitches-open-ganon_8vwe7gaXGA.txt
        $stem = sprintf(
            'alttpr - %s-%s-%s_%s',
            $meta['logic'],
            $meta['mode'],
            $meta['goal'],
            $hash
        );
        $romFilename = $stem . '.sfc';
        $romOutPath = rtrim($outDir, '/') . '/' . $romFilename;

        if (!$rom->save($romOutPath)) {
            throw new \RuntimeException("Failed to save generated ROM: {$romOutPath}");
        }

        $spoilerOutPath = '';
        $spoilerSetting = (string) ($cfg['spoilers'] ?? 'on');
        if ($spoilerSetting !== 'off') {
            $spoilerData = $world->getSpoiler([
                'entry_crystals_ganon' => $meta['entry_crystals_ganon'],
                'entry_crystals_tower' => $meta['entry_crystals_tower'],
                'worlds' => 1,
                'difficulty' => $meta['difficulty'],
            ]);
            if ($tournament && $spoilerSetting === 'mystery') {
                $spoilerData = ['meta' => $spoilerData['meta'] ?? []];
            } elseif ($tournament && in_array($spoilerSetting, ['on', 'generate'], true)) {
                unset($spoilerData['playthrough']);
            }

            $spoilerText = SpoilerFormatter::format($spoilerData, $spoilerFormat, [
                'filename' => $romFilename,
                'hash' => $hash,
                'file_select_hash' => $iconNames,
                'quarter_magic' => $meta['quarter_magic'],
            ]);

            $spoilerOutPath = rtrim($outDir, '/') . '/' . $stem . '.txt';
            file_put_contents($spoilerOutPath, $spoilerText);
        }

        $entry = [
            'event' => 'seed_done',
            'current' => $i,
            'total' => $count,
            'pct' => (int) round(($i / $count) * 95) + 5,
            'hash' => $hash,
            'file_select_hash' => $iconNames,
            'rom_file' => $romFilename,
            'rom_path' => $romOutPath,
            'spoiler_file' => $spoilerOutPath !== '' ? basename($spoilerOutPath) : '',
            'spoiler_path' => $spoilerOutPath,
            'mode' => $meta['mode'],
            'goal' => $meta['goal'],
            'logic' => $meta['logic'],
            'boss_shuffle' => (string) ($cfg['enemizer']['boss_shuffle'] ?? 'none'),
        ];
        $results[] = $entry;
        emitEvent($entry);
    }

    emitEvent([
        'event' => 'batch_complete',
        'count' => count($results),
        'seeds' => $results,
    ]);
    exit(0);
} catch (\Throwable $e) {
    emitEvent([
        'event' => 'error',
        'message' => $e->getMessage(),
    ]);
    exit(10);
}
