// ALTTPR Portable — Storage, Base ROM Validation & Batch Finalizer
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace alttpr {

struct RomCheckResult {
    bool valid = false;
    std::string md5;
    std::uint64_t size = 0;
    std::string reason;
};

struct StagedRomEntry {
    std::string filename;        // e.g. "alttpr - NoGlitches-open-ganon_8vwe7gaXGA.sfc"
    std::string stem;            // without ".sfc"
    std::filesystem::path romPath;
    bool hasSpoiler = false;
    std::filesystem::path spoilerPath;
};

struct DirEntry {
    std::string name;
    std::filesystem::path fullPath;
    bool isDirectory = false;
};

struct FinalizeResult {
    bool success = false;
    std::filesystem::path batchDir;
    std::string batchName;
    int movedRoms = 0;
    int movedSpoilers = 0;
    std::string error;
};

class StorageManager {
public:
    static constexpr const char* kJp10Md5 = "03a63945398191337e896e5771f77173";
    static constexpr std::uint64_t kJp10Size = 1048576;

    // Resolve muOS card root ("sd2" -> /mnt/sdcard, "sd1" -> /mnt/mmc),
    // honoring ALTTPR_SD_ROOT env var for desktop testing.
    static std::filesystem::path cardRoot(const std::string& storageCard);

    // Compute lowercase hex MD5 of a file without external crypto libraries.
    static std::string computeFileMd5(const std::filesystem::path& filePath);

    // Validate unheadered Japanese v1.0 ALttP ROM.
    static RomCheckResult validateJp10Rom(const std::filesystem::path& romPath);

    // List subdirectories + .sfc/.smc files for the ROM browser wizard.
    static std::vector<DirEntry> browseDirectory(const std::filesystem::path& dir);

    // Smart batch## detection in <baseOutDir> (e.g. <SD>/ROMS/Zelda Randomizer):
    //  - Scans all existing batch<digits> folders (case-insensitive) for maxN.
    //  - If no batch* folders exist -> defaults to zero-padded 2-digit "batch01".
    //  - If existing folders exist -> infers padding style (unpadded if any single-digit
    //    batch1..batch9 exists without leading zero; padded otherwise) and returns maxN+1.
    static std::string detectNextBatchName(const std::filesystem::path& baseOutDir);

    // List staged .sfc files sorted lexicographically (matching `for f in *.sfc`).
    static std::vector<StagedRomEntry> listStagedRoms(const std::filesystem::path& stagingDir);

    // Delete one staged ROM and its paired .txt file if present.
    static bool deleteStagedRom(const StagedRomEntry& entry);

    // Remove all staged .sfc and .txt files.
    static void clearStaging(const std::filesystem::path& stagingDir);

    // Move all staged .sfc (+ paired .txt) into <baseOutDir>/<nextBatch>/
    // prefixed with 1_, 2_, 3_, ... (or 01_, 02_, ... if zeroPadFiles is enabled and count >= 10).
    static FinalizeResult finalizeStaging(
        const std::filesystem::path& stagingDir,
        const std::filesystem::path& baseOutDir,
        bool zeroPadFiles = false);

private:
    static bool moveFileSafe(const std::filesystem::path& src, const std::filesystem::path& dst, std::string& err);
};

}  // namespace alttpr
