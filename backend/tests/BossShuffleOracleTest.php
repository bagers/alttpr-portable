<?php
/**
 * ALTTPR Portable — Boss Shuffle Pure-PHP vs Official EnemizerCLI.Core Oracle Test
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Verifies byte-for-byte parity on EVERY boss-shuffle ROM address (sprite pointers,
 * room headers, Trinexx/Kholdstare shell object tables, GT1/GT2 sprite arrays,
 * Arrghus fairy hack, Blind/Maiden/Ice Floor fixes) against upstream EnemizerCLI.Core!
 */

declare(strict_types=1);

namespace AlttprPortable\Tests;

use AlttprPortable\BossShuffle\PurePhpBossShufflePatcher;
use PHPUnit\Framework\TestCase;

final class BossShuffleOracleTest extends TestCase
{
    private function makeSyntheticRom(): string
    {
        $rom = str_repeat("\0", 2 * 1024 * 1024);
        $rom[0x7FC0] = 'V';
        $rom[0x7FC1] = 'T';
        $rom[0x7FC2] = ' ';

        // Populate all 320 room object table pointers with valid empty room tables
        for ($i = 0; $i < 320; $i++) {
            $pc = 0x100000 + ($i * 12);
            $snes = PurePhpBossShufflePatcher::pcToSnesBytes($pc);
            $ptrAddr = 0x0F8000 + ($i * 3);
            $rom[$ptrAddr] = chr($snes[2]);
            $rom[$ptrAddr + 1] = chr($snes[1]);
            $rom[$ptrAddr + 2] = chr($snes[0]);
            $empty = "\x00\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF";
            for ($j = 0; $j < strlen($empty); $j++) {
                $rom[$pc + $j] = $empty[$j];
            }
        }

        // Place Trinexx shell (0xFF2) in room 164 Layer2, and Kholdstare shell (0xF95) in room 222 Layer2
        $writeShellRoom = static function (int $roomId, int $oid) use (&$rom): void {
            $pc = 0x105000 + ($roomId * 16);
            $snes = PurePhpBossShufflePatcher::pcToSnesBytes($pc);
            $ptrAddr = 0x0F8000 + ($roomId * 3);
            $rom[$ptrAddr] = chr($snes[2]);
            $rom[$ptrAddr + 1] = chr($snes[1]);
            $rom[$ptrAddr + 2] = chr($snes[0]);
            $s1 = ((0x0B << 2) & 0xFC) | ($oid & 0x03);
            $s2 = ((0x28 << 2) & 0xFC) | (($oid >> 2) & 0x03);
            $s3 = 0xF0 | (($oid >> 4) & 0x0F);
            $bytes = [0x00, 0x00, 0xFF, 0xFF, $s1, $s2, $s3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF];
            foreach ($bytes as $j => $b) {
                $rom[$pc + $j] = chr($b);
            }
        };
        $writeShellRoom(164, 0xFF2);
        $writeShellRoom(222, 0xF95);

        return $rom;
    }

    public function testBossShuffleMatchesOfficialEnemizerCliOracleByteForByte(): void
    {
        $oracleBin = realpath(__DIR__ . '/../../.oracle/EnemizerCLI.Core');
        if ($oracleBin === false || !is_executable($oracleBin)) {
            $this->markTestSkipped('Local x64 EnemizerCLI.Core oracle not present');
        }

        $bossCases = [
            // Case 1: Heavy shuffle moving Trinexx, Kholdstare, Arrghus into GT1, Helmasaur into GT2, Kholdstare into GT3
            [
                'EasternPalace' => 'Trinexx',
                'DesertPalace' => 'Kholdstare',
                'TowerOfHera' => 'Moldorm',
                'PalaceOfDarkness' => 'Armos',
                'SwampPalace' => 'Lanmola',
                'SkullWoods' => 'Helmasaur',
                'ThievesTown' => 'Vitreous',
                'IcePalace' => 'Mothula',
                'MiseryMire' => 'Blind',
                'TurtleRock' => 'Arrghus',
                'GanonsTower1' => 'Arrghus',
                'GanonsTower2' => 'Helmasaur',
                'GanonsTower3' => 'Kholdstare',
            ],
            // Case 2: Vanilla Trinexx & Kholdstare staying home + Armos in GT1 + Blind in GT2
            [
                'EasternPalace' => 'Lanmola',
                'DesertPalace' => 'Armos',
                'TowerOfHera' => 'Vitreous',
                'PalaceOfDarkness' => 'Mothula',
                'SwampPalace' => 'Blind',
                'SkullWoods' => 'Arrghus',
                'ThievesTown' => 'Helmasaur',
                'IcePalace' => 'Kholdstare',
                'MiseryMire' => 'Moldorm',
                'TurtleRock' => 'Trinexx',
                'GanonsTower1' => 'Armos',
                'GanonsTower2' => 'Blind',
                'GanonsTower3' => 'Moldorm',
            ],
            // Case 3: Chaos duplicates (Trinexx in Swamp & TT, Kholdstare in PoD & Mire)
            [
                'EasternPalace' => 'Blind',
                'DesertPalace' => 'Trinexx',
                'TowerOfHera' => 'Kholdstare',
                'PalaceOfDarkness' => 'Kholdstare',
                'SwampPalace' => 'Trinexx',
                'SkullWoods' => 'Vitreous',
                'ThievesTown' => 'Trinexx',
                'IcePalace' => 'Armos',
                'MiseryMire' => 'Kholdstare',
                'TurtleRock' => 'Lanmola',
                'GanonsTower1' => 'Mothula',
                'GanonsTower2' => 'Trinexx',
                'GanonsTower3' => 'Vitreous',
            ],
        ];

        $romBytes = $this->makeSyntheticRom();
        $tmpDir = sys_get_temp_dir() . '/alttpr_oracle_' . getmypid();
        @mkdir($tmpDir, 0775, true);
        $baseRomFile = $tmpDir . '/base.sfc';
        $emptyJsonFile = $tmpDir . '/empty.json';
        file_put_contents($baseRomFile, $romBytes);
        file_put_contents($emptyJsonFile, '[]');

        $patcher = new PurePhpBossShufflePatcher();

        foreach ($bossCases as $idx => $manualBosses) {
            $optsFile = $tmpDir . "/opts_{$idx}.json";
            $outFile = $tmpDir . "/out_{$idx}.json";

            $enOpts = [
                'RandomizeEnemies' => false,
                'RandomizeEnemyHealthRange' => false,
                'RandomizeEnemyDamage' => false,
                'RandomizeBosses' => true,
                'RandomizeBossesType' => 1,
                'UseManualBosses' => true,
                'RandomizeDungeonPalettes' => false,
                'RandomizeOverworldPalettes' => false,
                'RandomizeSpritePalettes' => false,
                'RandomizePots' => false,
                'BootlegMagic' => false,
                'ManualBosses' => array_merge($manualBosses, [
                    'AgahnimsTower' => 'Agahnim',
                    'GanonsTower4' => 'Agahnim2',
                    'Ganon' => 'Ganon',
                ]),
            ];
            file_put_contents($optsFile, json_encode($enOpts));

            $oracleDir = dirname($oracleBin);
            $cmd = sprintf(
                'cd %s && ./EnemizerCLI.Core --rom %s --seed 12345 --base %s --randomizer %s --enemizer %s --output %s 2>&1',
                escapeshellarg($oracleDir),
                escapeshellarg($baseRomFile),
                escapeshellarg($emptyJsonFile),
                escapeshellarg($emptyJsonFile),
                escapeshellarg($optsFile),
                escapeshellarg($outFile)
            );
            exec($cmd, $output, $code);
            $this->assertSame(0, $code, "Oracle failed on case {$idx}: " . implode("\n", $output));

            $oraclePatch = json_decode((string) file_get_contents($outFile), true);
            $oracleMap = [];
            foreach ($oraclePatch as $c) {
                $addr = (int) $c['address'];
                foreach ($c['patchData'] as $i => $b) {
                    $oracleMap[$addr + $i] = (int) $b;
                }
            }

            $phpPatch = $patcher->generateBossPatch($romBytes, $manualBosses, 12345, applyBasePatch: false);
            $phpMap = [];
            foreach ($phpPatch as $chunk) {
                foreach ($chunk as $addr => $bytes) {
                    foreach ($bytes as $i => $b) {
                        $phpMap[(int) $addr + $i] = (int) $b;
                    }
                }
            }

            // Compare EVERY Boss Shuffle address written by Pure-PHP against official EnemizerCLI.Core
            // (Excluding Enemizer's unused 0x008000 title screen text / 0x005B97 unchanged sprite groups / 0x180033 heart beep / 0x1B0014 option blob)
            foreach ($phpMap as $addr => $phpByte) {
                $this->assertArrayHasKey(
                    $addr,
                    $oracleMap,
                    sprintf('Case %d: PHP wrote unexpected address 0x%06X = 0x%02X', $idx, $addr, $phpByte)
                );
                $this->assertSame(
                    $oracleMap[$addr],
                    $phpByte,
                    sprintf('Case %d: Byte mismatch at 0x%06X (oracle=0x%02X, php=0x%02X)', $idx, $addr, $oracleMap[$addr], $phpByte)
                );
            }

            // Also confirm we didn't miss ANY boss-related address that oracle wrote
            foreach ($oracleMap as $addr => $oracleByte) {
                $isBossRelated =
                    ($addr >= 0x04B37E && $addr <= 0x04B381) || // Trinexx ice floor
                    ($addr >= 0x04D63A && $addr <= 0x04D8FF) || // Boss sprite ptrs + GT1/GT2 tables
                    ($addr === 0x04DE81) ||                     // TT maiden
                    ($addr >= 0x0EA081 && $addr <= 0x0EA08F) || // Blind spawn
                    ($addr >= 0x0F8000 && $addr <= 0x0F83BF) || // Room object ptrs
                    ($addr >= 0x1B0101 && $addr <= 0x1B0104) || // Enemizer flags
                    ($addr >= 0x1B0375 && $addr <= 0x1B1500) || // Room header table
                    ($addr >= 0x1B377F && $addr <= 0x1B3FFF);   // Relocated room objects

                if ($isBossRelated) {
                    $this->assertArrayHasKey(
                        $addr,
                        $phpMap,
                        sprintf('Case %d: PHP missed oracle boss address 0x%06X = 0x%02X', $idx, $addr, $oracleByte)
                    );
                }
            }
        }
    }
}
