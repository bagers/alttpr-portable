<?php
/**
 * ALTTPR Portable — End-to-End Backend Integration Tests
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

declare(strict_types=1);

namespace AlttprPortable\Tests;

use AlttprPortable\Config\SeedConfigMapper;
use AlttprPortable\Patch\BpsPatcher;
use AlttprPortable\Spoiler\SpoilerFormatter;
use PHPUnit\Framework\TestCase;

final class BackendIntegrationTest extends TestCase
{
    public function testBpsPatcherRoundTripOnSyntheticData(): void
    {
        $source = "ABCD1234EFGH5678";
        $target = "ABCD9999EFGH5678XYZ!";

        // Build minimal valid BPS1 patch: SourceRead(4) + TargetRead("9999") + SourceRead(8) + TargetRead("XYZ!")
        $encodeVarInt = static function (int $val): string {
            $out = '';
            while (true) {
                $x = $val & 0x7F;
                $val >>= 7;
                if ($val === 0) {
                    $out .= chr(0x80 | $x);
                    return $out;
                }
                $out .= chr($x);
                $val--;
            }
        };

        $body = 'BPS1'
            . $encodeVarInt(strlen($source))
            . $encodeVarInt(strlen($target))
            . $encodeVarInt(0)
            // SourceRead 4 bytes: ((4-1)<<2)|0 = 12
            . $encodeVarInt((3 << 2) | 0)
            // TargetRead 4 bytes: ((4-1)<<2)|1 = 13
            . $encodeVarInt((3 << 2) | 1) . '9999'
            // SourceRead 8 bytes: ((8-1)<<2)|0 = 28
            . $encodeVarInt((7 << 2) | 0)
            // TargetRead 4 bytes: ((4-1)<<2)|1 = 13
            . $encodeVarInt((3 << 2) | 1) . 'XYZ!';

        $body .= pack('VV', crc32($source) & 0xFFFFFFFF, crc32($target) & 0xFFFFFFFF);
        $patch = $body . pack('V', crc32($body) & 0xFFFFFFFF);

        $patched = BpsPatcher::applyBytes($source, $patch, true);
        $this->assertSame($target, $patched);
    }

    public function testGenerateCliWithBossShuffleQuarterMagicAndBothSpoilerFormats(): void
    {
        $tmpDir = sys_get_temp_dir() . '/alttpr_int_' . getmypid();
        @mkdir($tmpDir . '/stage', 0775, true);

        // Minimal 2 MB stub ROM with valid empty dungeon object pointers so Boss Shuffle runs cleanly
        $rom = str_repeat("\0", 2 * 1024 * 1024);
        $rom[0x7FC0] = 'V';
        $rom[0x7FC1] = 'T';
        $rom[0x7FC2] = ' ';
        for ($i = 0; $i < 320; $i++) {
            $pc = 0x100000 + ($i * 12);
            $snes = \AlttprPortable\BossShuffle\PurePhpBossShufflePatcher::pcToSnesBytes($pc);
            $ptrAddr = 0x0F8000 + ($i * 3);
            $rom[$ptrAddr] = chr($snes[2]);
            $rom[$ptrAddr + 1] = chr($snes[1]);
            $rom[$ptrAddr + 2] = chr($snes[0]);
            $empty = "\x00\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF";
            for ($j = 0; $j < strlen($empty); $j++) {
                $rom[$pc + $j] = $empty[$j];
            }
        }
        $stubRom = $tmpDir . '/stub.sfc';
        file_put_contents($stubRom, $rom);

        $cfg = [
            'mode' => 'open',
            'goal' => 'ganon',
            'glitches' => 'none',
            'spoilers' => 'on',
            'enemizer' => ['boss_shuffle' => 'full'],
            'pool_tweaks' => ['quarter_magic' => true],
            'custom' => ['item.Goal.Required' => 20],
            'eq' => ['PegasusBoots'],
            'cosmetics' => ['heart_color' => 'green', 'menu_speed' => 'instant', 'quickswap' => true],
        ];
        $cfgFile = $tmpDir . '/cfg.json';
        file_put_contents($cfgFile, json_encode($cfg));

        $phpBin = PHP_BINARY;
        $genScript = realpath(__DIR__ . '/../generate.php');

        foreach ([SpoilerFormatter::FORMAT_READABLE, SpoilerFormatter::FORMAT_JSON] as $fmt) {
            $stageDir = $tmpDir . '/stage_' . $fmt;
            @mkdir($stageDir, 0775, true);
            $cmd = sprintf(
                '%s %s --config=%s --base-rom=%s --out-dir=%s --count=2 --spoiler-format=%s --skip-md5',
                escapeshellarg($phpBin),
                escapeshellarg((string) $genScript),
                escapeshellarg($cfgFile),
                escapeshellarg($stubRom),
                escapeshellarg($stageDir),
                escapeshellarg($fmt)
            );
            exec($cmd, $outLines, $exitCode);
            $this->assertSame(0, $exitCode, "generate.php failed ({$fmt}): " . implode("\n", $outLines));

            $sawStepOk = false;
            $sawBatchCompleteMetrics = false;
            foreach ($outLines as $line) {
                $ev = json_decode($line, true);
                if (!is_array($ev)) {
                    continue;
                }
                if (($ev['event'] ?? '') === 'step' && ($ev['status'] ?? '') === 'ok' && isset($ev['peak_mem_mb'])) {
                    $sawStepOk = true;
                }
                if (($ev['event'] ?? '') === 'batch_complete' && isset($ev['elapsed_ms'], $ev['peak_mem_mb'])) {
                    $sawBatchCompleteMetrics = true;
                }
            }
            $this->assertTrue($sawStepOk, 'Expected live step events with memory telemetry');
            $this->assertTrue($sawBatchCompleteMetrics, 'Expected batch_complete telemetry');

            $sfcs = glob($stageDir . '/*.sfc') ?: [];
            $txts = glob($stageDir . '/*.txt') ?: [];
            $this->assertCount(2, $sfcs);
            $this->assertCount(2, $txts);

            foreach ($sfcs as $sfc) {
                $this->assertSame(2 * 1024 * 1024, filesize($sfc));
                $sfcBytes = (string) file_get_contents($sfc);
                $goalRequired = unpack('v', substr($sfcBytes, 0x180167, 2))[1];
                $this->assertSame(0, $goalRequired, 'Ganon ROM must have goal required count 0 (no Triforce HUD)');
                $stem = basename($sfc, '.sfc');
                $this->assertMatchesRegularExpression('/^alttpr - NoGlitches-open-ganon_[A-Za-z0-9]{10}$/', $stem);
                $txtFile = $stageDir . '/' . $stem . '.txt';
                $this->assertFileExists($txtFile);
                $txt = (string) file_get_contents($txtFile);
                if ($fmt === SpoilerFormatter::FORMAT_JSON) {
                    $decoded = json_decode($txt, true);
                    $this->assertIsArray($decoded);
                    $this->assertArrayHasKey('Bosses', $decoded);
                    $this->assertSame('full', $decoded['meta']['enemizer.boss_shuffle'] ?? null);
                } else {
                    $this->assertStringContainsString('DUNGEON BOSSES', $txt);
                    $this->assertStringContainsString('QuarterMagic', $txt);
                    $this->assertStringNotContainsString('HalfMagic', $txt);
                    $this->assertStringNotContainsString(':2', $txt);
                }
            }
            $outLines = [];
        }
    }

    public function testGoalRequiredCountOnlyActiveForTriforceGoals(): void
    {
        $ganonBuilt = SeedConfigMapper::buildWorld([
            'mode' => 'open',
            'goal' => 'ganon',
            'custom' => ['item.Goal.Required' => 20],
            'pool_tweaks' => ['triforce_pieces_total' => 30],
        ]);
        $this->assertSame(0, $ganonBuilt['world']->config('item.Goal.Required'));

        $tfBuilt = SeedConfigMapper::buildWorld([
            'mode' => 'open',
            'goal' => 'triforce-hunt',
            'custom' => ['item.Goal.Required' => 20],
            'pool_tweaks' => ['triforce_pieces_total' => 30],
        ]);
        $this->assertSame(20, $tfBuilt['world']->config('item.Goal.Required'));
        $this->assertSame(30, $tfBuilt['world']->config('item.count.TriforcePiece'));
    }
}
