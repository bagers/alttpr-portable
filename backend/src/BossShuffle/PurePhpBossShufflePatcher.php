<?php
/**
 * ALTTPR Portable — Pure-PHP Boss Shuffle ROM Patcher
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Derived from MIT-licensed zarby89/Enemizer & cassidoxa/Enimizer
 * (EnemizerLibrary/BossRandomizer, DungeonObject, Randomization.cs).
 * See THIRD_PARTY_LICENSES.md for upstream MIT attribution.
 *
 * Applies Boss Shuffle ROM patches directly in pure PHP without Mono or .NET,
 * using the official 2 MB enemizerBasePatch.json + exported_symbols.txt.
 */

namespace AlttprPortable\BossShuffle;

use ALttP\Rom;
use ALttP\World;
use RuntimeException;

final class PurePhpBossShufflePatcher implements EnemizerPatcherInterface
{
    private const ENEMIZER_VERSION = '6.0.32';
    private const OBJECT_DATA_POINTER_TABLE = 0x0F8000;
    private const NOOP = 0xEA;

    private const ROOM_TURTLE_ROCK_TRINEXX = 164;
    private const ROOM_ICE_PALACE_KHOLDSTARE = 222;
    private const SHELL_TRINEXX = 0xFF2;
    private const SHELL_KHOLDSTARE = 0xF95;

    /**
     * Boss metadata ported from EnemizerLibrary/BossRandomizer/Boss/*.cs
     */
    private const BOSSES = [
        'Armos' => [
            'ptr' => [0x87, 0xE8],
            'gfx' => 9,
            'sprites' => [
                0x05, 0x04, 0x53, 0x05, 0x07, 0x53, 0x05, 0x0A, 0x53,
                0x08, 0x0A, 0x53, 0x08, 0x07, 0x53, 0x08, 0x04, 0x53,
                0x08, 0xE7, 0x19,
            ],
        ],
        'Lanmola' => [
            'ptr' => [0xCB, 0xDC],
            'gfx' => 11,
            'sprites' => [0x07, 0x06, 0x54, 0x07, 0x09, 0x54, 0x09, 0x07, 0x54],
        ],
        'Moldorm' => [
            'ptr' => [0xC3, 0xD9],
            'gfx' => 12,
            'sprites' => [0x09, 0x09, 0x09],
        ],
        'Helmasaur' => [
            'ptr' => [0x49, 0xE0],
            'gfx' => 21,
            'sprites' => [0x06, 0x07, 0x92],
        ],
        'Arrghus' => [
            'ptr' => [0x97, 0xD9],
            'gfx' => 20,
            'sprites' => [
                0x07, 0x07, 0x8C,
                0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D,
                0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D,
                0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D, 0x07, 0x07, 0x8D,
                0x07, 0x07, 0x8D,
            ],
        ],
        'Mothula' => [
            'ptr' => [0x31, 0xDC],
            'gfx' => 26,
            'sprites' => [0x06, 0x08, 0x88],
        ],
        'Blind' => [
            'ptr' => [0x54, 0xE6],
            'gfx' => 32,
            'sprites' => [0x05, 0x09, 0xCE],
        ],
        'Kholdstare' => [
            'ptr' => [0x01, 0xEA],
            'gfx' => 22,
            'sprites' => [0x05, 0x07, 0xA3, 0x05, 0x07, 0xA4, 0x05, 0x07, 0xA2],
        ],
        'Vitreous' => [
            'ptr' => [0x57, 0xE4],
            'gfx' => 22,
            'sprites' => [0x05, 0x07, 0xBD],
        ],
        'Trinexx' => [
            'ptr' => [0xBA, 0xE5],
            'gfx' => 23,
            'sprites' => [0x05, 0x07, 0xCB, 0x05, 0x07, 0xCC, 0x05, 0x07, 0xCD],
        ],
    ];

    /**
     * Dungeon boss room metadata ported from EnemizerLibrary/BossRandomizer/Dungeons/*.cs
     * Order matches DungeonPool order in BossRandomizer.cs.
     */
    private const DUNGEONS = [
        'EasternPalace' => [
            'region' => 'Eastern Palace', 'slot' => '',
            'room' => 200, 'ptr_addr' => 0x04D7BE, 'shell_x' => 0x2B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
        'DesertPalace' => [
            'region' => 'Desert Palace', 'slot' => '',
            'room' => 51, 'ptr_addr' => 0x04D694, 'shell_x' => 0x0B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
        'TowerOfHera' => [
            'region' => 'Tower of Hera', 'slot' => '',
            'room' => 7, 'ptr_addr' => 0x04D63C, 'shell_x' => 0x18, 'shell_y' => 0x16, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
        'PalaceOfDarkness' => [
            'region' => 'Palace of Darkness', 'slot' => '',
            'room' => 90, 'ptr_addr' => 0x04D6E2, 'shell_x' => 0x2B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
        'SwampPalace' => [
            'region' => 'Swamp Palace', 'slot' => '',
            'room' => 6, 'ptr_addr' => 0x04D63A, 'shell_x' => 0x0B, 'shell_y' => 0x28, 'clear_l2' => true,
            'extra_sprites' => [],
        ],
        'SkullWoods' => [
            'region' => 'Skull Woods', 'slot' => '',
            'room' => 41, 'ptr_addr' => 0x04D680, 'shell_x' => 0x2B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
        'ThievesTown' => [
            'region' => 'Thieves Town', 'slot' => '',
            'room' => 172, 'ptr_addr' => 0x04D786, 'shell_x' => 0x2B, 'shell_y' => 0x28, 'clear_l2' => true,
            'extra_sprites' => [],
        ],
        'IcePalace' => [
            'region' => 'Ice Palace', 'slot' => '',
            'room' => 222, 'ptr_addr' => 0x04D7EA, 'shell_x' => 0x2B, 'shell_y' => 0x08, 'clear_l2' => true,
            'extra_sprites' => [],
        ],
        'MiseryMire' => [
            'region' => 'Misery Mire', 'slot' => '',
            'room' => 144, 'ptr_addr' => 0x04D74E, 'shell_x' => 0x0B, 'shell_y' => 0x28, 'clear_l2' => true,
            'extra_sprites' => [],
        ],
        'TurtleRock' => [
            'region' => 'Turtle Rock', 'slot' => '',
            'room' => 164, 'ptr_addr' => 0x04D776, 'shell_x' => 0x0B, 'shell_y' => 0x28, 'clear_l2' => true,
            'extra_sprites' => [],
        ],
        'GanonsTower1' => [
            'region' => 'Ganons Tower', 'slot' => 'bottom',
            'room' => 28, 'ptr_addr' => 0x04D666, 'shell_x' => 0x2B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [0x07, 0x07, 0xE3, 0x07, 0x08, 0xE3, 0x08, 0x07, 0xE3, 0x08, 0x08, 0xE3],
        ],
        'GanonsTower2' => [
            'region' => 'Ganons Tower', 'slot' => 'middle',
            'room' => 108, 'ptr_addr' => 0x04D706, 'shell_x' => 0x0B, 'shell_y' => 0x28, 'clear_l2' => false,
            'extra_sprites' => [0x18, 0x17, 0xD1, 0x1C, 0x03, 0xC5],
        ],
        'GanonsTower3' => [
            'region' => 'Ganons Tower', 'slot' => 'top',
            'room' => 77, 'ptr_addr' => 0x04D6C8, 'shell_x' => 0x18, 'shell_y' => 0x16, 'clear_l2' => false,
            'extra_sprites' => [],
        ],
    ];

    private string $basePatchPath;
    private string $symbolsPath;
    /** @var array<string, int>|null */
    private ?array $symbols = null;

    public function __construct(?string $basePatchPath = null, ?string $symbolsPath = null)
    {
        $patchDir = realpath(__DIR__ . '/../../patches') ?: (__DIR__ . '/../../patches');
        $this->basePatchPath = $basePatchPath ?? ($patchDir . '/enemizerBasePatch.json');
        $this->symbolsPath = $symbolsPath ?? ($patchDir . '/enemizer_symbols.txt');
    }

    public function isNeeded(World $world): bool
    {
        return $world->config('enemizer.bossShuffle', 'none') !== 'none';
    }

    public function apply(World $world, Rom $rom, string $basePatchedPath): array
    {
        $manualBosses = [];
        foreach (self::DUNGEONS as $key => $info) {
            $manualBosses[$key] = $world->getRegion($info['region'])->getBoss($info['slot'])->getEName();
        }

        // Reconstruct current ROM image (base + randomizer writes) so room object pointers can be read accurately
        $romBytes = file_get_contents($basePatchedPath);
        if ($romBytes === false) {
            throw new RuntimeException("Unable to read base ROM for Boss Shuffle: {$basePatchedPath}");
        }
        if (strlen($romBytes) < Rom::SIZE) {
            $romBytes = str_pad($romBytes, Rom::SIZE, "\0");
        }
        foreach ($rom->getWriteLog() as $write) {
            foreach ($write as $addr => $bytes) {
                $addr = (int) $addr;
                foreach ($bytes as $i => $b) {
                    $romBytes[$addr + $i] = chr($b & 0xFF);
                }
            }
        }

        $seed = random_int(1, 999999999);
        $patchChunks = $this->generateBossPatch($romBytes, $manualBosses, $seed, applyBasePatch: true);

        foreach ($patchChunks as $chunk) {
            foreach ($chunk as $addr => $bytes) {
                $rom->write((int) $addr, pack('C*', ...$bytes));
            }
        }

        return $patchChunks;
    }

    /**
     * Generate deterministic Boss Shuffle patch chunks for a given ROM buffer and 13-dungeon boss map.
     * Exposed publicly for direct byte-for-byte comparison against EnemizerCLI.Core in unit tests.
     *
     * @param string                $romBytes       2 MB ROM buffer (after base + randomizer patches)
     * @param array<string, string> $manualBosses   Map of dungeon key => Enemizer boss name
     * @param int                   $enemizerSeed   Numeric Enemizer seed written to info table
     * @param bool                  $applyBasePatch Include enemizerBasePatch.json chunks
     * @return array<int, array<int, array<int, int>>>
     */
    public function generateBossPatch(
        string $romBytes,
        array $manualBosses,
        int $enemizerSeed = 12345,
        bool $applyBasePatch = true
    ): array {
        $symbols = $this->loadSymbols();
        $baseChunks = $this->loadBasePatch();

        // Work on a mutable copy of the 2 MB ROM buffer and track modified offsets
        $buf = strlen($romBytes) < Rom::SIZE ? str_pad($romBytes, Rom::SIZE, "\0") : $romBytes;
        $writes = [];

        $setByte = static function (int $addr, int $val) use (&$buf, &$writes): void {
            $val &= 0xFF;
            $buf[$addr] = chr($val);
            $writes[$addr] = $val;
        };

        $setBytes = static function (int $addr, array $bytes) use ($setByte): void {
            foreach ($bytes as $i => $b) {
                $setByte($addr + $i, $b);
            }
        };

        // 1. Apply enemizerBasePatch.json to working buffer
        foreach ($baseChunks as $chunk) {
            $addr = (int) $chunk['address'];
            foreach ($chunk['patchData'] as $i => $b) {
                $buf[$addr + $i] = chr(((int) $b) & 0xFF);
            }
        }

        // 2. ROM header size (2 MB = 0x0C) & Enemizer Info Table / Flags
        $setByte(0x007FD7, 0x0C);

        $infoBase = $symbols['enemizer_info_table'];
        $seedStr = str_pad('EN' . (string) $enemizerSeed, 12, "\0");
        $verStr = str_pad(self::ENEMIZER_VERSION, 8, "\0");
        for ($i = 0; $i < 12; $i++) {
            $setByte($infoBase + $i, ord($seedStr[$i]));
        }
        for ($i = 0; $i < 8; $i++) {
            $setByte($infoBase + 12 + $i, ord($verStr[$i]));
        }

        // EnemizerFlags
        $setByte($symbols['EnemizerFlags_close_blind_door'], 0x01);
        $setByte($symbols['EnemizerFlags_randomize_sprites'], 0x00);
        $setByte($symbols['EnemizerFlags_agahnim_fun_balls'], 0x00);

        // 3. Boss Shuffle per-dungeon writes (BossRandomizer.cs::WriteRom)
        $roomHeaderBase = $symbols['room_header_table'];
        $modifiedRooms = []; // roomId => parsed DungeonObjectDataTable

        $loadRoomObjects = function (int $roomId) use (&$buf, &$modifiedRooms): array {
            if (!isset($modifiedRooms[$roomId])) {
                $ptrAddr = self::OBJECT_DATA_POINTER_TABLE + ($roomId * 3);
                $snesAddr = ord($buf[$ptrAddr]) | (ord($buf[$ptrAddr + 1]) << 8) | (ord($buf[$ptrAddr + 2]) << 16);
                $pcAddr = self::snesToPc($snesAddr);
                $modifiedRooms[$roomId] = [
                    'ptr_addr' => $ptrAddr,
                    'table' => $this->parseRoomObjectTable($buf, $pcAddr),
                ];
            }
            return $modifiedRooms[$roomId];
        };

        foreach (self::DUNGEONS as $dungeonKey => $d) {
            $bossName = $manualBosses[$dungeonKey] ?? null;
            if ($bossName === null || !isset(self::BOSSES[$bossName])) {
                throw new RuntimeException("Invalid boss '{$bossName}' assigned to {$dungeonKey}");
            }
            $boss = self::BOSSES[$bossName];
            $roomId = $d['room'];

            // 3a. Update boss room sprite pointer (2 bytes)
            $setByte($d['ptr_addr'], $boss['ptr'][0]);
            $setByte($d['ptr_addr'] + 1, $boss['ptr'][1]);

            // 3b. Update boss room header graphics sheet byte (+3)
            $setByte($roomHeaderBase + ($roomId * 14) + 3, $boss['gfx']);

            // 3c. Add Trinexx shell if Trinexx moved outside Turtle Rock
            if ($bossName === 'Trinexx' && $roomId !== self::ROOM_TURTLE_ROCK_TRINEXX) {
                $loadRoomObjects($roomId);
                $this->addShell($modifiedRooms[$roomId]['table'], $d['shell_x'], $d['shell_y'] - 2, $d['clear_l2'], self::SHELL_TRINEXX);
                $setByte($roomHeaderBase + ($roomId * 14) + 0, 0x60);
                $setByte($roomHeaderBase + ($roomId * 14) + 4, 0x04);
            }

            // 3d. Add Kholdstare shell if Kholdstare moved outside Ice Palace
            if ($bossName === 'Kholdstare' && $roomId !== self::ROOM_ICE_PALACE_KHOLDSTARE) {
                $loadRoomObjects($roomId);
                $this->addShell($modifiedRooms[$roomId]['table'], $d['shell_x'], $d['shell_y'], $d['clear_l2'], self::SHELL_KHOLDSTARE);
                $setByte($roomHeaderBase + ($roomId * 14) + 0, 0xE0);
                $setByte($roomHeaderBase + ($roomId * 14) + 4, 0x01);
            }

            // 3e. Remove Trinexx shell from Turtle Rock if Trinexx left
            if ($bossName !== 'Trinexx' && $roomId === self::ROOM_TURTLE_ROCK_TRINEXX) {
                $loadRoomObjects($roomId);
                $this->removeShell($modifiedRooms[$roomId]['table'], self::SHELL_TRINEXX);
            }

            // 3f. Remove Kholdstare shell from Ice Palace if Kholdstare left
            if ($bossName !== 'Kholdstare' && $roomId === self::ROOM_ICE_PALACE_KHOLDSTARE) {
                $loadRoomObjects($roomId);
                $this->removeShell($modifiedRooms[$roomId]['table'], self::SHELL_KHOLDSTARE);
            }

            // 3g. Ganon's Tower 1 & 2 custom sprite lists (with fairies / bunny beam + medusa)
            if ($dungeonKey === 'GanonsTower1' || $dungeonKey === 'GanonsTower2') {
                $startAddr = ($dungeonKey === 'GanonsTower1') ? 0x04D87E : 0x04D8B6;
                $setByte($d['ptr_addr'], $startAddr & 0xFF);
                $setByte($d['ptr_addr'] + 1, ($startAddr >> 8) & 0xFF);

                $cursor = $startAddr;
                $setByte($cursor++, 0x00);
                $setBytes($cursor, $boss['sprites']);
                $cursor += count($boss['sprites']);

                // Enemizer Arrghus GT1 hack: only 2 fairies (6 bytes) to avoid sprite limit overflow
                if ($dungeonKey === 'GanonsTower1' && $bossName === 'Arrghus') {
                    $extra = array_slice($d['extra_sprites'], 0, 6);
                } else {
                    $extra = $d['extra_sprites'];
                }
                $setBytes($cursor, $extra);
                $cursor += count($extra);
                $setByte($cursor, 0xFF);
            }
        }

        // 4. Relocate any modified room object tables in ascending roomId order (matching Dictionary order 0..319)
        ksort($modifiedRooms, SORT_NUMERIC);
        $objCursor = $symbols['modified_room_object_table'];
        foreach ($modifiedRooms as $roomEntry) {
            $snesPtr = self::pcToSnesBytes($objCursor);
            // Pointer table stores little-endian 24-bit SNES address (low, high, bank)
            $setByte($roomEntry['ptr_addr'], $snesPtr[2]);
            $setByte($roomEntry['ptr_addr'] + 1, $snesPtr[1]);
            $setByte($roomEntry['ptr_addr'] + 2, $snesPtr[0]);

            $encoded = $this->encodeRoomObjectTable($roomEntry['table']);
            $setBytes($objCursor, $encoded);
            // Match Enemizer's DungeonObjectDataTable.Length (excludes the redundant trailing 0xFF 0xFF)
            $objCursor += count($encoded) - 2;
        }

        // 5. Critical Boss Shuffle ASM gameplay fixes
        // Remove Trinexx Ice Floor (4x NOP at 0x04B37E)
        $setBytes(0x04B37E, array_fill(0, 4, self::NOOP));
        // Remove Blind Spawn Code (15x NOP at 0x0EA081)
        $setBytes(0x0EA081, array_fill(0, 15, self::NOOP));
        // Remove Maiden in Thieves' Town Basement
        $setByte(0x04DE81, 0x00);

        // Retro mode bush arrow -> rupee table sync
        if (ord($buf[0x301FC]) === 0xDA && isset($symbols['sprite_bush_spawn_item_table'])) {
            $bushTable = $symbols['sprite_bush_spawn_item_table'];
            for ($i = 0; $i < 22; $i++) {
                if (ord($buf[$bushTable + $i]) === 0xE1) {
                    $setByte($bushTable + $i, 0xDA);
                }
            }
        }

        // Assemble final patch list: base patch first (if requested), then dynamic boss writes
        $patchList = [];
        if ($applyBasePatch) {
            foreach ($baseChunks as $chunk) {
                $patchList[] = [(int) $chunk['address'] => array_map('intval', $chunk['patchData'])];
            }
        }

        ksort($writes, SORT_NUMERIC);
        $curStart = null;
        $curPrev = null;
        $curData = [];
        foreach ($writes as $addr => $byte) {
            if ($curStart === null) {
                $curStart = $addr;
                $curData = [$byte];
            } elseif ($addr === $curPrev + 1) {
                $curData[] = $byte;
            } else {
                $patchList[] = [$curStart => $curData];
                $curStart = $addr;
                $curData = [$byte];
            }
            $curPrev = $addr;
        }
        if ($curStart !== null) {
            $patchList[] = [$curStart => $curData];
        }

        return $patchList;
    }

    /**
     * Parse an ALttP room object table (Header + Layers 1..3 + Doors).
     */
    private function parseRoomObjectTable(string $buf, int $pcAddr): array
    {
        $table = [
            'h0' => ord($buf[$pcAddr]),
            'h1' => ord($buf[$pcAddr + 1]),
            'layers' => [
                0 => ['objs' => [], 'doors' => []],
                1 => ['objs' => [], 'doors' => []],
                2 => ['objs' => [], 'doors' => []],
            ],
        ];

        $idx = $pcAddr + 2;
        $layer = 0;
        $isDoor = false;
        $len = strlen($buf);

        while ($idx + 1 < $len) {
            $b0 = ord($buf[$idx]);
            $b1 = ord($buf[$idx + 1]);

            if ($b0 === 0xF0 && $b1 === 0xFF) {
                $isDoor = true;
                $idx += 2;
                continue;
            }
            if ($b0 === 0xFF && $b1 === 0xFF) {
                if ($layer >= 2) {
                    break;
                }
                $layer++;
                $isDoor = false;
                $idx += 2;
                continue;
            }

            if ($isDoor) {
                $table['layers'][$layer]['doors'][] = [$b0, $b1];
                $idx += 2;
            } else {
                $b2 = ord($buf[$idx + 2]);
                $table['layers'][$layer]['objs'][] = [$b0, $b1, $b2];
                $idx += 3;
            }
        }

        return $table;
    }

    private function addShell(array &$table, int $x, int $y, bool $clearLayer2, int $oid): void
    {
        $table['h0'] = 0xF0;
        if ($clearLayer2) {
            $table['layers'][1]['objs'] = [];
        }
        $b1 = (($x << 2) & 0xFC) | ($oid & 0x03);
        $b2 = (($y << 2) & 0xFC) | (($oid >> 2) & 0x03);
        $b3 = 0xF0 | (($oid >> 4) & 0x0F);
        $table['layers'][1]['objs'][] = [$b1, $b2, $b3];
    }

    private function removeShell(array &$table, int $oid): void
    {
        $filtered = [];
        foreach ($table['layers'][1]['objs'] as $obj) {
            // Match SubType3Object OID decoding in EnemizerLibrary/DungeonObject/SubType3Object.cs
            if ($obj[0] < 0xFC && $obj[2] >= 0xF8) {
                $decodedOid = ($obj[2] << 4) | 0x80 | (($obj[1] & 0x03) << 2) | ($obj[0] & 0x03);
                if ($decodedOid === $oid) {
                    continue;
                }
            }
            $filtered[] = $obj;
        }
        $table['layers'][1]['objs'] = $filtered;
    }

    /**
     * Serialize DungeonObjectDataTable back into ROM bytes (matching DungeonObjectDataTable.cs::WriteRom).
     *
     * @return array<int, int>
     */
    private function encodeRoomObjectTable(array $table): array
    {
        $out = [$table['h0'], $table['h1']];
        for ($layer = 0; $layer < 3; $layer++) {
            $objs = $table['layers'][$layer]['objs'];
            $doors = $table['layers'][$layer]['doors'];
            foreach ($objs as $o) {
                $out[] = $o[0];
                $out[] = $o[1];
                $out[] = $o[2];
            }
            if ($layer === 2 || count($doors) > 0) {
                $out[] = 0xF0;
                $out[] = 0xFF;
            }
            foreach ($doors as $d) {
                $out[] = $d[0];
                $out[] = $d[1];
            }
            $out[] = 0xFF;
            $out[] = 0xFF;
        }
        $out[] = 0xFF;
        $out[] = 0xFF;
        return $out;
    }

    /**
     * Convert 24-bit SNES LoROM address (including FastROM banks $80-$FF) to PC offset.
     */
    public static function snesToPc(int $snesAddr): int
    {
        $masked = $snesAddr & 0x7FFFFF;
        return ($masked & 0x7FFF) + (($masked >> 1) & 0xFF8000);
    }

    /**
     * Convert PC ROM offset to SNES LoROM 3-byte array [bank, high, low] (matching Utilities.PCAddressToSnesByteArray).
     *
     * @return array{0:int, 1:int, 2:int}
     */
    public static function pcToSnesBytes(int $pcAddr): array
    {
        $b0 = $pcAddr & 0xFF;
        $b1 = ($pcAddr >> 8) & 0xFF;
        $b2 = (($pcAddr >> 16) & 0xFF) * 2;
        if ($b1 >= 0x80) {
            $b2 += 1;
        } else {
            $b1 += 0x80;
        }
        return [$b2 & 0xFF, $b1 & 0xFF, $b0 & 0xFF];
    }

    private function loadSymbols(): array
    {
        if ($this->symbols !== null) {
            return $this->symbols;
        }
        if (!is_readable($this->symbolsPath)) {
            throw new RuntimeException("Enemizer symbols file not readable: {$this->symbolsPath}");
        }
        $map = [];
        foreach (file($this->symbolsPath, FILE_IGNORE_NEW_LINES | FILE_SKIP_EMPTY_LINES) as $line) {
            $parts = explode(' = $', trim($line), 2);
            if (count($parts) === 2) {
                $map[$parts[0]] = self::snesToPc(hexdec($parts[1]));
            }
        }
        $this->symbols = $map;
        return $map;
    }

    private function loadBasePatch(): array
    {
        if (!is_readable($this->basePatchPath)) {
            throw new RuntimeException("Enemizer base patch not readable: {$this->basePatchPath}");
        }
        $decoded = json_decode((string) file_get_contents($this->basePatchPath), true);
        if (!is_array($decoded)) {
            throw new RuntimeException('Invalid JSON in enemizerBasePatch.json');
        }
        return $decoded;
    }
}
