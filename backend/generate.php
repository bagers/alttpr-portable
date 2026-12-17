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

function emitStep(string $id, string $status, string $label, ?int $elapsedMs = null): void
{
    $ev = [
        'event' => 'step',
        'id' => $id,
        'status' => $status,
        'label' => $label,
        'mem_mb' => round(memory_get_usage(true) / (1024 * 1024), 1),
        'peak_mem_mb' => round(memory_get_peak_usage(true) / (1024 * 1024), 1),
    ];
    if ($elapsedMs !== null) {
        $ev['elapsed_ms'] = $elapsedMs;
    }
    emitEvent($ev);
}

$batchStartNs = hrtime(true);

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
    $t0 = hrtime(true);
    emitStep('base_md5', 'running', 'Validating JP 1.0 base ROM (MD5)');
    $check = BpsPatcher::validateBaseRom($baseRomPath);
    if (!$check['valid']) {
        emitStep('base_md5', 'error', 'Base ROM check failed: ' . $check['reason']);
        emitEvent(['event' => 'error', 'message' => 'Base ROM check failed: ' . $check['reason']]);
        exit(2);
    }
    emitStep('base_md5', 'ok', 'Validated JP 1.0 base ROM (MD5)', (int) round((hrtime(true) - $t0) / 1e6));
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
    $tBps = hrtime(true);
    if (!$skipMd5 && is_readable($bpsPath)) {
        emitStep('base_bps', 'running', 'Applying ALTTPR base BPS patch');
        BpsPatcher::applyFile($baseRomPath, $bpsPath, $basePatchedTemp, true);
        emitStep('base_bps', 'ok', 'Applied ALTTPR base BPS patch', (int) round((hrtime(true) - $tBps) / 1e6));
    } else {
        // Synthetic / pre-patched 2 MB ROM fallback (used in unit tests without copyrighted ROM)
        emitStep('base_bps', 'running', 'Preparing 2 MB base ROM image');
        copy($baseRomPath, $basePatchedTemp);
        emitStep('base_bps', 'ok', 'Prepared 2 MB base ROM image', (int) round((hrtime(true) - $tBps) / 1e6));
    }

    /** @var EnemizerPatcherInterface $enemizerPatcher */
    $enemizerPatcher = class_exists(PurePhpBossShufflePatcher::class)
        ? new PurePhpBossShufflePatcher()
        : null;

    $results = [];

    for ($i = 1; $i <= $count; $i++) {
        $basePct = (int) round((($i - 1) / $count) * 90) + 5;
        $seedTag = $count > 1 ? "Seed {$i}/{$count}: " : "";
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

                $tWorld = hrtime(true);
                emitStep("s{$i}_world", 'running', "{$seedTag}Building world & logic");
                $built = SeedConfigMapper::buildWorld($rawConfig);
                $world = $built['world'];
                $meta = $built['meta'];
                $cfg = $built['config'];
                emitStep(
                    "s{$i}_world",
                    'ok',
                    "{$seedTag}World & logic ({$meta['mode']}/{$meta['goal']})",
                    (int) round((hrtime(true) - $tWorld) / 1e6)
                );

                $tFill = hrtime(true);
                $tryNote = $attempt > 1 ? " (retry {$attempt})" : "";
                emitStep("s{$i}_fill", 'running', "{$seedTag}Randomizing items & prizes{$tryNote}");
                $rand = new Randomizer([$world]);
                $rand->randomize();
                emitStep(
                    "s{$i}_fill",
                    'ok',
                    "{$seedTag}Randomized items & prizes{$tryNote}",
                    (int) round((hrtime(true) - $tFill) / 1e6)
                );

                $tVer = hrtime(true);
                emitStep("s{$i}_verify", 'running', "{$seedTag}Verifying seed winnability");
                $worlds = new WorldCollection($rand->getWorlds());
                if (!$worlds->isWinnable()) {
                    throw new \RuntimeException('Generated seed was unwinnable');
                }
                emitStep(
                    "s{$i}_verify",
                    'ok',
                    "{$seedTag}Seed winnability verified",
                    (int) round((hrtime(true) - $tVer) / 1e6)
                );
                $lastErr = null;
                break;
            } catch (\Throwable $e) {
                $lastErr = $e;
            }
        }
        if ($lastErr !== null || $world === null) {
            emitStep("s{$i}_verify", 'error', "{$seedTag}Failed to generate winnable seed");
            throw new \RuntimeException('Failed to generate winnable seed: ' . ($lastErr ? $lastErr->getMessage() : 'unknown'));
        }

        emitEvent([
            'event' => 'progress',
            'stage' => 'patching_rom',
            'current' => $i,
            'total' => $count,
            'pct' => min(95, $basePct + (int) round(45 / $count)),
        ]);

        $tRom = hrtime(true);
        emitStep("s{$i}_rom", 'running', "{$seedTag}Writing item tables to ROM");
        $rom = new Rom($basePatchedTemp);
        $rom->resize(Rom::SIZE);

        // Apply starting rupees via InitialSram if configured
        $startRupees = (int) ($cfg['start_rupees'] ?? 0);
        if ($startRupees > 0) {
            $rom->initial_sram->setStartingRupees($startRupees);
        }

        $world->writeToRom($rom, true);
        emitStep("s{$i}_rom", 'ok', "{$seedTag}Wrote item tables to ROM", (int) round((hrtime(true) - $tRom) / 1e6));

        // Pure-PHP Boss Shuffle (via pluggable EnemizerPatcherInterface)
        if ($enemizerPatcher !== null && $enemizerPatcher->isNeeded($world)) {
            $tBoss = hrtime(true);
            $bossMode = (string) ($cfg['enemizer']['boss_shuffle'] ?? 'simple');
            emitStep("s{$i}_boss", 'running', "{$seedTag}Applying Boss Shuffle ({$bossMode})");
            $enemizerPatcher->apply($world, $rom, $basePatchedTemp);
            emitStep("s{$i}_boss", 'ok', "{$seedTag}Applied Boss Shuffle ({$bossMode})", (int) round((hrtime(true) - $tBoss) / 1e6));
        }

        $tournament = (bool) ($cfg['tournament'] ?? false);
        if ($tournament) {
            $tTourn = hrtime(true);
            emitStep("s{$i}_tourn", 'running', "{$seedTag}Applying Race ROM rummaging");
            $rom->setTournamentType('standard');
            $rom->rummageTable();
            emitStep("s{$i}_tourn", 'ok', "{$seedTag}Applied Race ROM rummaging", (int) round((hrtime(true) - $tTourn) / 1e6));
        }

        // Apply ROM cosmetics & feel settings
        $tCosm = hrtime(true);
        emitStep("s{$i}_cosm", 'running', "{$seedTag}Applying ROM cosmetics & feel");
        RomCosmetics::apply(
            $rom,
            $cfg['cosmetics'] ?? [],
            $tournament,
            (bool) ($cfg['allow_quickswap'] ?? true)
        );
        emitStep("s{$i}_cosm", 'ok', "{$seedTag}Applied ROM cosmetics & feel", (int) round((hrtime(true) - $tCosm) / 1e6));

        $tSave = hrtime(true);
        emitStep("s{$i}_save", 'running', "{$seedTag}Updating checksum & saving .sfc");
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
            emitStep("s{$i}_save", 'error', "{$seedTag}Failed to save ROM file");
            throw new \RuntimeException("Failed to save generated ROM: {$romOutPath}");
        }
        emitStep("s{$i}_save", 'ok', "{$seedTag}Saved {$romFilename}", (int) round((hrtime(true) - $tSave) / 1e6));

        $spoilerOutPath = '';
        $spoilerSetting = (string) ($cfg['spoilers'] ?? 'on');
        if ($spoilerSetting !== 'off') {
            $tSp = hrtime(true);
            $fmtLabel = $spoilerFormat === SpoilerFormatter::FORMAT_JSON ? 'JSON' : 'Readable';
            emitStep("s{$i}_spoiler", 'running', "{$seedTag}Writing {$fmtLabel} spoiler (.txt)");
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
            emitStep("s{$i}_spoiler", 'ok', "{$seedTag}Wrote {$fmtLabel} spoiler (.txt)", (int) round((hrtime(true) - $tSp) / 1e6));
        }

        emitStep("s{$i}_hash", 'ok', "{$seedTag}Hash: [" . implode(' | ', $iconNames) . ']');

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
            'mem_mb' => round(memory_get_usage(true) / (1024 * 1024), 1),
            'peak_mem_mb' => round(memory_get_peak_usage(true) / (1024 * 1024), 1),
        ];
        $results[] = $entry;
        emitEvent($entry);
    }

    emitEvent([
        'event' => 'batch_complete',
        'count' => count($results),
        'seeds' => $results,
        'elapsed_ms' => (int) round((hrtime(true) - $batchStartNs) / 1e6),
        'mem_mb' => round(memory_get_usage(true) / (1024 * 1024), 1),
        'peak_mem_mb' => round(memory_get_peak_usage(true) / (1024 * 1024), 1),
    ]);
    exit(0);
} catch (\Throwable $e) {
    emitEvent([
        'event' => 'error',
        'message' => $e->getMessage(),
    ]);
    exit(10);
}
