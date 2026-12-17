<?php
/**
 * ALTTPR Portable — Pluggable Enemizer Patcher Interface
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Abstracts Enemizer ROM patching so v1.0 can use our lean Pure-PHP Boss Shuffle
 * implementation while keeping clean extension points for Enemy Health, Enemy Damage,
 * Enemy Shuffle, or a native EnemizerCLI backend in future releases.
 */

namespace AlttprPortable\BossShuffle;

use ALttP\Rom;
use ALttP\World;

interface EnemizerPatcherInterface
{
    /**
     * Whether this patcher needs to run for the given World's configuration.
     */
    public function isNeeded(World $world): bool;

    /**
     * Apply patches to the given Rom instance.
     *
     * @param World  $world            Fully randomized ALttP World (bosses assigned)
     * @param Rom    $rom              Target Rom instance (already containing base + randomizer writes)
     * @param string $basePatchedPath  Path to the 2 MB base-patched ROM (pre-randomizer)
     * @return array<int, array<int, array<int, int>>> Patch chunks written (address => byte array)
     */
    public function apply(World $world, Rom $rom, string $basePatchedPath): array;
}
