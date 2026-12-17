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

struct StorageRoot {
    std::string id;                    // e.g. "sd2", "sd1", "roms2", "portmaster", "home"
    std::string label;                 // Human-readable display label
    std::filesystem::path rootPath;    // Mount/root path (for browsing)
    std::filesystem::path romsPath;    // Default ROMs folder under this root
};

struct BatchFolderStatus {
    bool foundAny = false;
    bool hasLegacyUnpadded = false;  // True if batch1..batch9 (no leading zero) exists
    bool hasPadded = false;          // True if batch01..batch09 exists
    int maxBatchNum = 0;
    std::string nextPaddedName;      // e.g. "batch01" or "batch05"
    std::string nextUnpaddedName;    // e.g. "batch1" or "batch5"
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

    // Auto-detect mounted storage / ROM roots across Linux handheld firmwares
    // (PortMaster $directory, muOS, ArkOS, KNULLI/Batocera, ROCKNIX/JELOS/AmberELEC, TrimUI, Desktop).
    static std::vector<StorageRoot> detectStorageRoots();

    // Resolve legacy muOS card root ("sd2" -> /mnt/sdcard, "sd1" -> /mnt/mmc),
    // honoring ALTTPR_SD_ROOT env var for desktop testing.
    static std::filesystem::path cardRoot(const std::string& storageCard);

    // Compute lowercase hex MD5 of a file without external crypto libraries.
    static std::string computeFileMd5(const std::filesystem::path& filePath);

    // Validate unheadered Japanese v1.0 ALttP ROM.
    static RomCheckResult validateJp10Rom(const std::filesystem::path& romPath);

    // List subdirectories + .sfc/.smc files for the ROM browser wizard.
    static std::vector<DirEntry> browseDirectory(const std::filesystem::path& dir);

    // List subdirectories only for choosing a custom output folder.
    static std::vector<DirEntry> browseDirectoriesOnly(const std::filesystem::path& dir);

    // Inspect existing batch* folders in <baseOutDir> to detect legacy unpadded dirs (batch1..batch9).
    static BatchFolderStatus inspectBatchFolders(const std::filesystem::path& baseOutDir);

    // Smart batch## detection in <baseOutDir> (e.g. <SD>/ROMS/Zelda Randomizer):
    //  - paddingMode: "auto" (default: padded unless legacy batch1..batch9 detected -> unpadded),
    //                 "padded" (always batch01..batch99), or "unpadded" (always batch1..batch99).
    static std::string detectNextBatchName(
        const std::filesystem::path& baseOutDir,
        const std::string& paddingMode = "auto");

    // List staged .sfc files sorted lexicographically (matching `for f in *.sfc`).
    static std::vector<StagedRomEntry> listStagedRoms(const std::filesystem::path& stagingDir);

    // Delete one staged ROM and its paired .txt file if present.
    static bool deleteStagedRom(const StagedRomEntry& entry);

    // Remove all staged .sfc and .txt files.
    static void clearStaging(const std::filesystem::path& stagingDir);

    // Move all staged .sfc (+ paired .txt) into <baseOutDir>/<nextBatch>/
    // with .sfc prefixed 1_, 2_, 3_, ... (or 01_, 02_, ... if zeroPadFiles is enabled and count >= 10),
    // and .txt spoiler files kept without a leading number so ROMs group cleanly at the top.
    static FinalizeResult finalizeStaging(
        const std::filesystem::path& stagingDir,
        const std::filesystem::path& baseOutDir,
        bool zeroPadFiles = false,
        const std::string& folderPaddingMode = "auto");

private:
    static bool moveFileSafe(const std::filesystem::path& src, const std::filesystem::path& dst, std::string& err);
};

}  // namespace alttpr
