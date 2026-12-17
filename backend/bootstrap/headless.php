<?php
/**
 * ALTTPR Portable — Headless Laravel-Free Bootstrap
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Provides the minimal global helper functions and Log facade shim expected by
 * sporchia/alttp_vt_randomizer's core randomization classes without pulling in
 * the full Laravel HTTP/DB/Queue stack.
 */

namespace {
    final class AlttprHeadlessLogger
    {
        public bool $verbose = false;

        public function debug($message, array $context = []): void
        {
            if ($this->verbose) {
                fwrite(STDERR, "[DEBUG] " . (string) $message . "\n");
            }
        }

        public function info($message, array $context = []): void
        {
            if ($this->verbose) {
                fwrite(STDERR, "[INFO] " . (string) $message . "\n");
            }
        }

        public function warning($message, array $context = []): void
        {
            fwrite(STDERR, "[WARN] " . (string) $message . "\n");
        }

        public function error($message, array $context = []): void
        {
            fwrite(STDERR, "[ERROR] " . (string) $message . "\n");
        }
    }

    if (!class_exists('Log', false)) {
        class_alias(\Illuminate\Support\Facades\Log::class, 'Log');
    }
    \Illuminate\Support\Facades\Log::swap(new AlttprHeadlessLogger());

    final class AlttprHeadlessContainer
    {
        public static string $corePath = '';
        public static string $storagePath = '';
        public static array $config = [];
        public static array $translations = [];
        public static bool $initialized = false;

        public static function init(?string $corePath = null, ?string $storagePath = null): void
        {
            self::$corePath = $corePath ?? realpath(__DIR__ . '/../alttp_core');
            self::$storagePath = $storagePath ?? realpath(__DIR__ . '/..') . '/storage';
            if (!is_dir(self::$storagePath)) {
                @mkdir(self::$storagePath, 0775, true);
            }

            self::$initialized = true;

            self::$config = [];
            $configDir = self::$corePath . '/config';
            foreach (['alttp', 'item', 'logic', 'enemizer'] as $file) {
                $path = $configDir . '/' . $file . '.php';
                if (is_readable($path)) {
                    self::$config[$file] = require $path;
                }
            }

            self::$translations = [];
        }

        public static function loadTranslationGroup(string $group): array
        {
            if (!isset(self::$translations[$group])) {
                $path = self::$corePath . '/resources/lang/en/' . $group . '.php';
                self::$translations[$group] = is_readable($path) ? (require $path) : [];
            }
            return self::$translations[$group];
        }
    }

    if (!function_exists('env')) {
        function env(string $key, $default = null)
        {
            $val = getenv($key);
            if ($val === false) {
                return $default;
            }
            return $val;
        }
    }

    if (!function_exists('base_path')) {
        function base_path(string $path = ''): string
        {
            if (!AlttprHeadlessContainer::$initialized) {
                AlttprHeadlessContainer::init();
            }
            $base = AlttprHeadlessContainer::$corePath;
            return $path === '' ? $base : $base . '/' . ltrim($path, '/');
        }
    }

    if (!function_exists('storage_path')) {
        function storage_path(string $path = ''): string
        {
            if (!AlttprHeadlessContainer::$initialized) {
                AlttprHeadlessContainer::init();
            }
            $base = AlttprHeadlessContainer::$storagePath;
            return $path === '' ? $base : $base . '/' . ltrim($path, '/');
        }
    }

    if (!function_exists('config')) {
        function config($key = null, $default = null)
        {
            if (!AlttprHeadlessContainer::$initialized) {
                AlttprHeadlessContainer::init();
            }
            if ($key === null) {
                return AlttprHeadlessContainer::$config;
            }
            if (is_array($key)) {
                foreach ($key as $k => $v) {
                    \Illuminate\Support\Arr::set(AlttprHeadlessContainer::$config, $k, $v);
                }
                return null;
            }
            return \Illuminate\Support\Arr::get(AlttprHeadlessContainer::$config, $key, $default);
        }
    }

    if (!function_exists('__')) {
        function __(string $key, array $replace = [], ?string $locale = null)
        {
            if (!AlttprHeadlessContainer::$initialized) {
                AlttprHeadlessContainer::init();
            }
            $dot = strpos($key, '.');
            if ($dot === false) {
                $group = $key;
                $subKey = null;
            } else {
                $group = substr($key, 0, $dot);
                $subKey = substr($key, $dot + 1);
            }
            $table = AlttprHeadlessContainer::loadTranslationGroup($group);
            $line = $subKey === null ? $table : \Illuminate\Support\Arr::get($table, $subKey);
            if ($line === null) {
                return $key;
            }
            if (is_array($line)) {
                return $line;
            }
            if (!empty($replace)) {
                foreach ($replace as $rKey => $rVal) {
                    $line = str_replace(
                        [':' . $rKey, ':' . strtoupper($rKey), ':' . ucfirst($rKey)],
                        [(string) $rVal, strtoupper((string) $rVal), ucfirst((string) $rVal)],
                        (string) $line
                    );
                }
            }
            return $line;
        }
    }

    if (!function_exists('info')) {
        function info($message, array $context = []): void
        {
            \Illuminate\Support\Facades\Log::info($message, $context);
        }
    }

    final class AlttprHeadlessCache
    {
        private array $store = [];

        public function get(string $key, $default = null)
        {
            return $this->store[$key] ?? $default;
        }

        public function put(string $key, $value, $ttl = null): bool
        {
            $this->store[$key] = $value;
            return true;
        }

        public function has(string $key): bool
        {
            return array_key_exists($key, $this->store);
        }

        public function remember(string $key, $ttl, callable $callback)
        {
            if (!array_key_exists($key, $this->store)) {
                $this->store[$key] = $callback();
            }
            return $this->store[$key];
        }

        public function rememberForever(string $key, callable $callback)
        {
            return $this->remember($key, null, $callback);
        }
    }

    if (!function_exists('cache')) {
        function cache($key = null, $default = null)
        {
            static $instance = null;
            if ($instance === null) {
                $instance = new AlttprHeadlessCache();
            }
            if ($key === null) {
                return $instance;
            }
            return $instance->get($key, $default);
        }
    }
}
