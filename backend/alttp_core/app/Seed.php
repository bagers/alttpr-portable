<?php

namespace ALttP;

use Hashids\Hashids;

/**
 * Headless in-memory Seed value object (replaces Laravel Eloquent Model for offline use).
 * Produces authentic 10-character alttpr.com Hashids and 5-icon start screen hashes.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
class Seed
{
    public int $id = 0;
    public int $seed = 0;
    public string $hash = '';
    public string $build = '';
    public string $logic = '';
    public string $rules = '';
    public string $game_mode = '';
    public string $spoiler = '';
    public string $patch = '[]';

    public function __construct()
    {
        $this->id = random_int(100000, 2147483647);
    }

    public function save(): bool
    {
        if ($this->hash === '') {
            $hasher = new Hashids('vt', 10);
            $this->hash = $hasher->encode($this->id);
        }
        return true;
    }

    /**
     * Returns the 5 file-select screen icon bytes matching ALTTPR's start screen hash.
     *
     * @return array<int, int>
     */
    public function hashArray(): array
    {
        return hash_array($this->id);
    }
}
