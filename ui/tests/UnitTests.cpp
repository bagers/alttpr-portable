// ALTTPR Portable — C++17 Unit Tests (Storage, MD5, batch##, Finalizer, Config)
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "app/AppConfig.hpp"
#include "storage/StorageManager.hpp"

using namespace alttpr;

namespace {

int gTestsRun = 0;

#define RUN_TEST(fn)                                           \
    do {                                                       \
        fn();                                                  \
        ++gTestsRun;                                           \
        std::cout << "  [PASS] " << #fn << "\n";               \
    } while (0)

std::filesystem::path makeTempDir(const std::string& tag) {
    auto p = std::filesystem::temp_directory_path() / ("alttpr_cpp_test_" + tag);
    std::error_code ec;
    std::filesystem::remove_all(p, ec);
    std::filesystem::create_directories(p, ec);
    return p;
}

void testMd5Computation() {
    auto dir = makeTempDir("md5");
    auto f = dir / "hello.txt";
    {
        std::ofstream ofs(f, std::ios::binary);
        ofs << "hello world";
    }
    // Standard RFC 1321 MD5("hello world")
    assert(StorageManager::computeFileMd5(f) == "5eb63bbbe01eeed093cb22bb8f5acdc3");

    // 512-byte headered SMC detection
    auto smc = dir / "headered.smc";
    {
        std::ofstream ofs(smc, std::ios::binary);
        std::string bytes(StorageManager::kJp10Size + 512, '\0');
        ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    auto chk = StorageManager::validateJp10Rom(smc);
    assert(!chk.valid);
    assert(chk.reason.find("512-byte") != std::string::npos);

    std::filesystem::remove_all(dir);
}

void testSmartBatchFolderDetection() {
    auto dir = makeTempDir("batch_detect");

    // 1. Empty directory -> default zero-padded batch01
    assert(StorageManager::detectNextBatchName(dir) == "batch01");

    // 2. Existing unpadded batch1..batch4 -> plays nice: batch5
    std::filesystem::create_directory(dir / "batch1");
    std::filesystem::create_directory(dir / "batch2");
    std::filesystem::create_directory(dir / "batch4");
    assert(StorageManager::detectNextBatchName(dir) == "batch5");

    // 3. Existing unpadded batch9 -> batch10
    std::filesystem::create_directory(dir / "batch9");
    assert(StorageManager::detectNextBatchName(dir) == "batch10");

    // 4. Fresh padded directory batch01..batch03 -> batch04
    auto dir2 = makeTempDir("batch_padded");
    std::filesystem::create_directory(dir2 / "batch01");
    std::filesystem::create_directory(dir2 / "Batch03");
    assert(StorageManager::detectNextBatchName(dir2) == "batch04");

    std::filesystem::remove_all(dir);
    std::filesystem::remove_all(dir2);
}

void testFinalizeAlphabeticalPairedPrefixing() {
    auto dir = makeTempDir("finalize");
    auto stage = dir / "staging";
    auto out = dir / "ROMS" / "Zelda Randomizer";
    std::filesystem::create_directories(stage);

    // Create 3 staged ROMs in non-sorted creation order; middle one has no .txt (Spoilers=Off)
    auto writeFile = [](const std::filesystem::path& p, const std::string& data) {
        std::ofstream ofs(p, std::ios::binary);
        ofs << data;
    };
    writeFile(stage / "alttpr - NoGlitches-open-ganon_z999999999.sfc", "ROM_Z");
    writeFile(stage / "alttpr - NoGlitches-open-ganon_z999999999.txt", "TXT_Z");
    writeFile(stage / "alttpr - NoGlitches-inverted-ganon_a111111111.sfc", "ROM_A");
    writeFile(stage / "alttpr - NoGlitches-inverted-ganon_a111111111.txt", "TXT_A");
    writeFile(stage / "alttpr - NoGlitches-open-ganon_m555555555.sfc", "ROM_M");

    auto res = StorageManager::finalizeStaging(stage, out, false);
    assert(res.success);
    assert(res.batchName == "batch01");
    assert(res.movedRoms == 3);
    assert(res.movedSpoilers == 2);

    // Verify exact alphabetical numbering & paired .txt prefixes!
    assert(std::filesystem::exists(res.batchDir / "1_alttpr - NoGlitches-inverted-ganon_a111111111.sfc"));
    assert(std::filesystem::exists(res.batchDir / "1_alttpr - NoGlitches-inverted-ganon_a111111111.txt"));
    assert(std::filesystem::exists(res.batchDir / "2_alttpr - NoGlitches-open-ganon_m555555555.sfc"));
    assert(!std::filesystem::exists(res.batchDir / "2_alttpr - NoGlitches-open-ganon_m555555555.txt"));
    assert(std::filesystem::exists(res.batchDir / "3_alttpr - NoGlitches-open-ganon_z999999999.sfc"));
    assert(std::filesystem::exists(res.batchDir / "3_alttpr - NoGlitches-open-ganon_z999999999.txt"));

    // Staging should now be empty
    assert(StorageManager::listStagedRoms(stage).empty());

    // Second finalize creates batch02 and tests optional zero-padding on 10 ROMs
    for (int i = 0; i < 10; ++i) {
        std::string name = "alttpr - NoGlitches-open-ganon_seed" + std::string(1, static_cast<char>('a' + i));
        writeFile(stage / (name + ".sfc"), "R");
        writeFile(stage / (name + ".txt"), "T");
    }
    auto res2 = StorageManager::finalizeStaging(stage, out, true);
    assert(res2.success);
    assert(res2.batchName == "batch02");
    assert(res2.movedRoms == 10);
    assert(std::filesystem::exists(res2.batchDir / "01_alttpr - NoGlitches-open-ganon_seeda.sfc"));
    assert(std::filesystem::exists(res2.batchDir / "10_alttpr - NoGlitches-open-ganon_seedj.txt"));

    std::filesystem::remove_all(dir);
}

void testConfigAndGearSerializationRoundTrip() {
    auto dir = makeTempDir("config");
    AppConfig cfg;
    cfg.storageCard = "sd1";
    cfg.spoilerFormat = "json";
    cfg.batchCount = 7;
    cfg.seed.mode = "inverted";
    cfg.seed.bossShuffle = "full";
    cfg.seed.quarterMagic = true;
    cfg.seed.gear.boots = true;
    cfg.seed.gear.sword = 2;
    cfg.seed.gear.bottles[0] = 5;  // Fairy
    cfg.seed.gear.startHearts = 6;
    cfg.seed.gear.startRupees = 250;

    auto path = dir / "app_config.json";
    assert(cfg.save(path));

    AppConfig loaded;
    assert(loaded.load(path));
    assert(loaded.storageCard == "sd1");
    assert(loaded.spoilerFormat == "json");
    assert(loaded.batchCount == 7);
    assert(loaded.seed.mode == "inverted");
    assert(loaded.seed.bossShuffle == "full");
    assert(loaded.seed.quarterMagic == true);
    assert(loaded.seed.gear.boots == true);
    assert(loaded.seed.gear.sword == 2);
    assert(loaded.seed.gear.bottles[0] == 5);
    assert(loaded.seed.gear.startHearts == 6);
    assert(loaded.seed.gear.startRupees == 250);

    std::filesystem::remove_all(dir);
}

}  // namespace

int main() {
    std::cout << "Running ALTTPR Portable C++17 unit tests...\n";
    RUN_TEST(testMd5Computation);
    RUN_TEST(testSmartBatchFolderDetection);
    RUN_TEST(testFinalizeAlphabeticalPairedPrefixing);
    RUN_TEST(testConfigAndGearSerializationRoundTrip);
    std::cout << "All " << gTestsRun << " C++17 unit tests PASSED!\n";
    return 0;
}
