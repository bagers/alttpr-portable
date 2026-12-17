<?php
/**
 * ALTTPR Portable — Pure-PHP BPS1 Patch Applier
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Applies official BPS1 delta patches (e.g. alttpr.com's base.bps) to a
 * user-supplied unheadered JP 1.0 ALttP ROM without external binaries.
 */

namespace AlttprPortable\Patch;

use RuntimeException;

final class BpsPatcher
{
    public const JP_10_MD5 = '03a63945398191337e896e5771f77173';
    public const JP_10_SIZE = 1048576;

    /**
     * Validate whether a file is an unheadered Japanese v1.0 ALttP ROM.
     *
     * @return array{valid:bool, md5:string, size:int, reason:string}
     */
    public static function validateBaseRom(string $romPath): array
    {
        if (!is_file($romPath) || !is_readable($romPath)) {
            return ['valid' => false, 'md5' => '', 'size' => 0, 'reason' => 'File not found or not readable'];
        }
        $size = filesize($romPath);
        if ($size === false) {
            return ['valid' => false, 'md5' => '', 'size' => 0, 'reason' => 'Could not determine file size'];
        }
        $md5 = md5_file($romPath);
        if ($size === self::JP_10_SIZE + 512) {
            return ['valid' => false, 'md5' => (string) $md5, 'size' => $size, 'reason' => 'ROM has a 512-byte SMC copier header; an unheadered 1 MB JP 1.0 ROM is required'];
        }
        if ($md5 !== self::JP_10_MD5) {
            return ['valid' => false, 'md5' => (string) $md5, 'size' => $size, 'reason' => 'MD5 mismatch (expected Japanese v1.0 unheadered ROM)'];
        }
        return ['valid' => true, 'md5' => $md5, 'size' => $size, 'reason' => 'OK'];
    }

    /**
     * Apply a BPS1 patch in-memory and return the patched binary string.
     */
    public static function applyBytes(string $source, string $patch, bool $verifyCrc = true): string
    {
        $patchLen = strlen($patch);
        if ($patchLen < 16 || substr($patch, 0, 4) !== 'BPS1') {
            throw new RuntimeException('Invalid BPS1 patch header');
        }

        $footerOffset = $patchLen - 12;
        $footer = unpack('VsrcCrc/VdstCrc/VpatchCrc', substr($patch, $footerOffset, 12));

        if ($verifyCrc) {
            $actualPatchCrc = self::crc32u(substr($patch, 0, $patchLen - 4));
            if ($actualPatchCrc !== $footer['patchCrc']) {
                throw new RuntimeException('BPS patch CRC32 verification failed');
            }
            $actualSrcCrc = self::crc32u($source);
            if ($actualSrcCrc !== $footer['srcCrc']) {
                throw new RuntimeException('Source ROM CRC32 does not match BPS patch');
            }
        }

        $pos = 4;
        $srcSize = self::readVarInt($patch, $pos, $footerOffset);
        $dstSize = self::readVarInt($patch, $pos, $footerOffset);
        $metaSize = self::readVarInt($patch, $pos, $footerOffset);
        $pos += $metaSize;

        if (strlen($source) !== $srcSize) {
            throw new RuntimeException("Source ROM size mismatch (expected {$srcSize}, got " . strlen($source) . ')');
        }

        $output = str_repeat("\0", $dstSize);
        $outOff = 0;
        $srcRel = 0;
        $dstRel = 0;

        while ($pos < $footerOffset) {
            $data = self::readVarInt($patch, $pos, $footerOffset);
            $cmd = $data & 3;
            $len = ($data >> 2) + 1;

            switch ($cmd) {
                case 0: // SourceRead
                    if ($outOff + $len > $srcSize || $outOff + $len > $dstSize) {
                        throw new RuntimeException('BPS SourceRead out of bounds');
                    }
                    $chunk = substr($source, $outOff, $len);
                    for ($i = 0; $i < $len; $i++) {
                        $output[$outOff + $i] = $chunk[$i];
                    }
                    $outOff += $len;
                    break;

                case 1: // TargetRead
                    if ($pos + $len > $footerOffset || $outOff + $len > $dstSize) {
                        throw new RuntimeException('BPS TargetRead out of bounds');
                    }
                    $chunk = substr($patch, $pos, $len);
                    $pos += $len;
                    for ($i = 0; $i < $len; $i++) {
                        $output[$outOff + $i] = $chunk[$i];
                    }
                    $outOff += $len;
                    break;

                case 2: // SourceCopy
                    $delta = self::readVarInt($patch, $pos, $footerOffset);
                    $srcRel += ($delta & 1) ? -($delta >> 1) : ($delta >> 1);
                    if ($srcRel < 0 || $srcRel + $len > $srcSize || $outOff + $len > $dstSize) {
                        throw new RuntimeException('BPS SourceCopy out of bounds');
                    }
                    $chunk = substr($source, $srcRel, $len);
                    for ($i = 0; $i < $len; $i++) {
                        $output[$outOff + $i] = $chunk[$i];
                    }
                    $srcRel += $len;
                    $outOff += $len;
                    break;

                case 3: // TargetCopy (may overlap, must copy byte-by-byte)
                    $delta = self::readVarInt($patch, $pos, $footerOffset);
                    $dstRel += ($delta & 1) ? -($delta >> 1) : ($delta >> 1);
                    if ($dstRel < 0 || $outOff + $len > $dstSize) {
                        throw new RuntimeException('BPS TargetCopy out of bounds');
                    }
                    for ($i = 0; $i < $len; $i++) {
                        $output[$outOff++] = $output[$dstRel++];
                    }
                    break;
            }
        }

        if ($outOff !== $dstSize) {
            throw new RuntimeException("BPS output size mismatch (expected {$dstSize}, produced {$outOff})");
        }

        if ($verifyCrc) {
            $actualDstCrc = self::crc32u($output);
            if ($actualDstCrc !== $footer['dstCrc']) {
                throw new RuntimeException('Patched ROM CRC32 verification failed');
            }
        }

        return $output;
    }

    /**
     * Apply a BPS1 patch from disk to a target file.
     */
    public static function applyFile(string $sourcePath, string $bpsPath, string $destPath, bool $verifyCrc = true): void
    {
        $source = file_get_contents($sourcePath);
        if ($source === false) {
            throw new RuntimeException("Unable to read source ROM: {$sourcePath}");
        }
        $patch = file_get_contents($bpsPath);
        if ($patch === false) {
            throw new RuntimeException("Unable to read BPS patch: {$bpsPath}");
        }
        $output = self::applyBytes($source, $patch, $verifyCrc);
        if (file_put_contents($destPath, $output) === false) {
            throw new RuntimeException("Unable to write patched ROM: {$destPath}");
        }
    }

    private static function readVarInt(string $buf, int &$pos, int $limit): int
    {
        $val = 0;
        $shift = 1;
        while (true) {
            if ($pos >= $limit) {
                throw new RuntimeException('Unexpected EOF while decoding BPS varint');
            }
            $x = ord($buf[$pos++]);
            $val += ($x & 0x7F) * $shift;
            if ($x & 0x80) {
                return $val;
            }
            $shift <<= 7;
            $val += $shift;
        }
    }

    private static function crc32u(string $data): int
    {
        return crc32($data) & 0xFFFFFFFF;
    }
}
