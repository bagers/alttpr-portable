// ALTTPR Portable — Storage, Base ROM Validation & Batch Finalizer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "storage/StorageManager.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace alttpr {

namespace {

// Self-contained RFC 1321 MD5 implementation (zero external library dependency)
class Md5Hasher {
public:
    Md5Hasher() { reset(); }

    void reset() {
        state_ = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u};
        bitLen_ = 0;
        bufLen_ = 0;
    }

    void update(const std::uint8_t* data, std::size_t len) {
        bitLen_ += static_cast<std::uint64_t>(len) * 8u;
        std::size_t idx = 0;
        if (bufLen_ > 0) {
            std::size_t take = std::min(len, 64 - bufLen_);
            std::memcpy(buf_.data() + bufLen_, data, take);
            bufLen_ += take;
            idx += take;
            if (bufLen_ == 64) {
                transform(buf_.data());
                bufLen_ = 0;
            }
        }
        while (idx + 64 <= len) {
            transform(data + idx);
            idx += 64;
        }
        if (idx < len) {
            bufLen_ = len - idx;
            std::memcpy(buf_.data(), data + idx, bufLen_);
        }
    }

    std::string finalHex() {
        std::uint8_t pad[64] = {0};
        pad[0] = 0x80;
        std::size_t padLen = (bufLen_ < 56) ? (56 - bufLen_) : (120 - bufLen_);
        std::uint64_t origBits = bitLen_;
        update(pad, padLen);
        std::uint8_t lenBytes[8];
        for (int i = 0; i < 8; ++i) {
            lenBytes[i] = static_cast<std::uint8_t>((origBits >> (8 * i)) & 0xFFu);
        }
        update(lenBytes, 8);

        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (std::uint32_t w : state_) {
            for (int b = 0; b < 4; ++b) {
                oss << std::setw(2) << ((w >> (8 * b)) & 0xFFu);
            }
        }
        return oss.str();
    }

private:
    static std::uint32_t rotl(std::uint32_t x, std::uint32_t n) {
        return (x << n) | (x >> (32u - n));
    }

    void transform(const std::uint8_t block[64]) {
        static constexpr std::uint32_t kS[64] = {
            7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
            5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
            4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
            6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
        };
        static constexpr std::uint32_t kK[64] = {
            0xd76aa478u, 0xe8c7b756u, 0x242070dbu, 0xc1bdceeeu, 0xf57c0fafu, 0x4787c62au, 0xa8304613u, 0xfd469501u,
            0x698098d8u, 0x8b44f7afu, 0xffff5bb1u, 0x895cd7beu, 0x6b901122u, 0xfd987193u, 0xa679438eu, 0x49b40821u,
            0xf61e2562u, 0xc040b340u, 0x265e5a51u, 0xe9b6c7aau, 0xd62f105du, 0x02441453u, 0xd8a1e681u, 0xe7d3fbc8u,
            0x21e1cde6u, 0xc33707d6u, 0xf4d50d87u, 0x455a14edu, 0xa9e3e905u, 0xfcefa3f8u, 0x676f02d9u, 0x8d2a4c8au,
            0xfffa3942u, 0x8771f681u, 0x6d9d6122u, 0xfde5380cu, 0xa4beea44u, 0x4bdecfa9u, 0xf6bb4b60u, 0xbebfbc70u,
            0x289b7ec6u, 0xeaa127fau, 0xd4ef3085u, 0x04881d05u, 0xd9d4d039u, 0xe6db99e5u, 0x1fa27cf8u, 0xc4ac5665u,
            0xf4292244u, 0x432aff97u, 0xab9423a7u, 0xfc93a039u, 0x655b59c3u, 0x8f0ccc92u, 0xffeff47du, 0x85845dd1u,
            0x6fa87e4fu, 0xfe2ce6e0u, 0xa3014314u, 0x4e0811a1u, 0xf7537e82u, 0xbd3af235u, 0x2ad7d2bbu, 0xeb86d391u
        };

        std::uint32_t m[16];
        for (int i = 0; i < 16; ++i) {
            m[i] = static_cast<std::uint32_t>(block[i * 4]) |
                   (static_cast<std::uint32_t>(block[i * 4 + 1]) << 8) |
                   (static_cast<std::uint32_t>(block[i * 4 + 2]) << 16) |
                   (static_cast<std::uint32_t>(block[i * 4 + 3]) << 24);
        }

        std::uint32_t a = state_[0];
        std::uint32_t b = state_[1];
        std::uint32_t c = state_[2];
        std::uint32_t d = state_[3];

        for (std::uint32_t i = 0; i < 64; ++i) {
            std::uint32_t f = 0, g = 0;
            if (i < 16) {
                f = (b & c) | ((~b) & d);
                g = i;
            } else if (i < 32) {
                f = (d & b) | ((~d) & c);
                g = (5 * i + 1) % 16;
            } else if (i < 48) {
                f = b ^ c ^ d;
                g = (3 * i + 5) % 16;
            } else {
                f = c ^ (b | (~d));
                g = (7 * i) % 16;
            }
            std::uint32_t tmp = d;
            d = c;
            c = b;
            b = b + rotl(a + f + kK[i] + m[g], kS[i]);
            a = tmp;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
    }

    std::array<std::uint32_t, 4> state_{};
    std::array<std::uint8_t, 64> buf_{};
    std::uint64_t bitLen_ = 0;
    std::size_t bufLen_ = 0;
};

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}  // namespace

std::vector<StorageRoot> StorageManager::detectStorageRoots() {
    std::vector<StorageRoot> roots;
    std::error_code ec;

    auto resolveRomsSubdir = [&](const std::filesystem::path& base) -> std::filesystem::path {
        for (const char* sub : {"ROMS", "Roms", "roms"}) {
            auto cand = base / sub;
            if (std::filesystem::is_directory(cand, ec)) {
                return cand;
            }
        }
        return base;
    };

    auto addIfExists = [&](const std::string& id, const std::string& label,
                           const std::filesystem::path& rootPath,
                           const std::filesystem::path& romsPath) {
        if (!std::filesystem::is_directory(rootPath, ec)) return;
        std::string normRoms = romsPath.lexically_normal().string();
        for (const auto& existing : roots) {
            if (existing.romsPath.lexically_normal().string() == normRoms) {
                return;
            }
        }
        roots.push_back({id, label, rootPath, romsPath});
    };

    // 1. Desktop test override
    if (const char* envRoot = std::getenv("ALTTPR_SD_ROOT"); envRoot && envRoot[0] != '\0') {
        std::filesystem::path base(envRoot);
        addIfExists("sd2", "SD2 (/sd2)", base / "sd2", resolveRomsSubdir(base / "sd2"));
        addIfExists("sd1", "SD1 (/sd1)", base / "sd1", resolveRomsSubdir(base / "sd1"));
    } else if (std::filesystem::is_directory("/opt/muos", ec)) {
        // 2. muOS (do not scan stub /roms folder on muOS!)
        addIfExists("sd2", "SD2 (/mnt/sdcard)", "/mnt/sdcard", resolveRomsSubdir("/mnt/sdcard"));
        addIfExists("sd1", "SD1 (/mnt/mmc)", "/mnt/mmc", resolveRomsSubdir("/mnt/mmc"));
    } else if (std::filesystem::is_directory("/userdata/roms", ec)) {
        // 3. KNULLI / Batocera
        addIfExists("userdata", "Internal (/userdata/roms)", "/userdata/roms", "/userdata/roms");
    } else if (std::filesystem::is_directory("/storage/roms", ec)) {
        // 4. ROCKNIX / JELOS / AmberELEC
        addIfExists("storage", "Storage (/storage/roms)", "/storage/roms", "/storage/roms");
    } else if (std::filesystem::is_directory("/mnt/SDCARD/Roms", ec)) {
        // 5. TrimUI (CrossMix / Stock / NextUI)
        addIfExists("trimui", "SD (/mnt/SDCARD/Roms)", "/mnt/SDCARD/Roms", "/mnt/SDCARD/Roms");
    } else if (std::filesystem::is_directory("/roms2", ec) || std::filesystem::is_directory("/roms", ec)) {
        // 6. ArkOS
        addIfExists("roms2", "SD2 (/roms2)", "/roms2", "/roms2");
        addIfExists("roms", "SD1 (/roms)", "/roms", "/roms");
    }

    // 7. PortMaster $directory hint (ALTTPR_ROM_ROOT):
    //    If it matches an already-detected clean firmware root (e.g. /mnt/sdcard on muOS),
    //    promote that root to default instead of adding a duplicate long label.
    if (const char* envRom = std::getenv("ALTTPR_ROM_ROOT"); envRom && envRom[0] != '\0') {
        std::filesystem::path base(envRom);
        if (std::filesystem::is_directory(base, ec)) {
            auto romsDir = resolveRomsSubdir(base);
            std::string normRoms = romsDir.lexically_normal().string();
            std::string normBase = base.lexically_normal().string();
            int matchedIdx = -1;
            for (int i = 0; i < static_cast<int>(roots.size()); ++i) {
                if (roots[i].romsPath.lexically_normal().string() == normRoms ||
                    roots[i].rootPath.lexically_normal().string() == normBase) {
                    matchedIdx = i;
                    break;
                }
            }
            if (matchedIdx > 0) {
                StorageRoot chosen = roots[matchedIdx];
                roots.erase(roots.begin() + matchedIdx);
                roots.insert(roots.begin(), std::move(chosen));
            } else if (matchedIdx < 0) {
                std::string shortPath = romsDir.string();
                if (shortPath.size() > 20) {
                    shortPath = "..." + shortPath.substr(shortPath.size() - 17);
                }
                roots.insert(roots.begin(), {"portmaster", "PM (" + shortPath + ")", base, romsDir});
            }
        }
    }

    // 8. Generic Linux / Steam Deck fallback
    if (roots.empty()) {
        if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
            std::filesystem::path hp(home);
            addIfExists("home", "Home (~)", hp, resolveRomsSubdir(hp));
        }
    }
    if (roots.empty()) {
        auto cwd = std::filesystem::current_path(ec);
        roots.push_back({"local", "Local", cwd, cwd});
    }

    return roots;
}

std::filesystem::path StorageManager::cardRoot(const std::string& storageCard) {
    if (const char* envRoot = std::getenv("ALTTPR_SD_ROOT"); envRoot && envRoot[0] != '\0') {
        return std::filesystem::path(envRoot) / storageCard;
    }
    if (storageCard == "sd1") {
        if (std::filesystem::exists("/mnt/mmc")) return "/mnt/mmc";
    }
    if (storageCard == "sd2") {
        if (std::filesystem::exists("/mnt/sdcard")) return "/mnt/sdcard";
    }
    auto roots = detectStorageRoots();
    for (const auto& r : roots) {
        if (r.id == storageCard) return r.rootPath;
    }
    if (!roots.empty()) {
        return roots.front().rootPath;
    }
    return std::filesystem::current_path();
}

std::string StorageManager::computeFileMd5(const std::filesystem::path& filePath) {
    std::ifstream ifs(filePath, std::ios::binary);
    if (!ifs) {
        return "";
    }
    Md5Hasher hasher;
    std::array<std::uint8_t, 16384> buf{};
    while (ifs) {
        ifs.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        std::streamsize got = ifs.gcount();
        if (got > 0) {
            hasher.update(buf.data(), static_cast<std::size_t>(got));
        }
    }
    return hasher.finalHex();
}

RomCheckResult StorageManager::validateJp10Rom(const std::filesystem::path& romPath) {
    RomCheckResult res;
    std::error_code ec;
    if (romPath.empty() || !std::filesystem::is_regular_file(romPath, ec)) {
        res.reason = "Base ROM file not found";
        return res;
    }
    res.size = std::filesystem::file_size(romPath, ec);
    if (ec) {
        res.reason = "Unable to read ROM file size";
        return res;
    }
    res.md5 = computeFileMd5(romPath);
    if (res.size == kJp10Size + 512) {
        res.reason = "ROM has 512-byte SMC header; unheadered JP 1.0 required";
        return res;
    }
    if (res.md5 != kJp10Md5) {
        res.reason = "MD5 mismatch (expected JP v1.0 unheadered ALttP ROM)";
        return res;
    }
    res.valid = true;
    res.reason = "Verified JP 1.0 ROM";
    return res;
}

std::vector<DirEntry> StorageManager::browseDirectory(const std::filesystem::path& dir) {
    std::vector<DirEntry> dirs;
    std::vector<DirEntry> files;
    std::error_code ec;

    if (dir.has_parent_path() && dir != dir.root_path()) {
        dirs.push_back({"..", dir.parent_path(), true});
    }

    if (std::filesystem::is_directory(dir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            std::string name = entry.path().filename().string();
            if (!name.empty() && name[0] == '.') {
                continue;
            }
            if (entry.is_directory(ec)) {
                dirs.push_back({name + "/", entry.path(), true});
            } else if (entry.is_regular_file(ec)) {
                std::string ext = toLower(entry.path().extension().string());
                if (ext == ".sfc" || ext == ".smc") {
                    files.push_back({name, entry.path(), false});
                }
            }
        }
    }

    auto cmp = [](const DirEntry& a, const DirEntry& b) {
        if (a.name == "..") return true;
        if (b.name == "..") return false;
        return toLower(a.name) < toLower(b.name);
    };
    std::sort(dirs.begin(), dirs.end(), cmp);
    std::sort(files.begin(), files.end(), cmp);

    dirs.insert(dirs.end(), files.begin(), files.end());
    return dirs;
}

std::vector<DirEntry> StorageManager::browseDirectoriesOnly(const std::filesystem::path& dir) {
    std::vector<DirEntry> dirs;
    std::error_code ec;

    if (dir.has_parent_path() && dir != dir.root_path()) {
        dirs.push_back({"..", dir.parent_path(), true});
    }

    if (std::filesystem::is_directory(dir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            std::string name = entry.path().filename().string();
            if (!name.empty() && name[0] == '.') {
                continue;
            }
            if (entry.is_directory(ec)) {
                dirs.push_back({name + "/", entry.path(), true});
            }
        }
    }

    auto cmp = [](const DirEntry& a, const DirEntry& b) {
        if (a.name == "..") return true;
        if (b.name == "..") return false;
        return toLower(a.name) < toLower(b.name);
    };
    std::sort(dirs.begin(), dirs.end(), cmp);
    return dirs;
}

BatchFolderStatus StorageManager::inspectBatchFolders(const std::filesystem::path& baseOutDir) {
    BatchFolderStatus st;
    std::error_code ec;

    if (std::filesystem::is_directory(baseOutDir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(baseOutDir, ec)) {
            if (!entry.is_directory(ec)) {
                continue;
            }
            std::string name = entry.path().filename().string();
            std::string lower = toLower(name);
            if (lower.rfind("batch", 0) != 0 || lower.size() <= 5) {
                continue;
            }
            std::string numPart = lower.substr(5);
            bool allDigits = !numPart.empty() && std::all_of(numPart.begin(), numPart.end(),
                                                             [](unsigned char c) { return std::isdigit(c) != 0; });
            if (!allDigits) {
                continue;
            }
            int val = 0;
            try {
                val = std::stoi(numPart);
            } catch (...) {
                continue;
            }
            st.foundAny = true;
            if (val > st.maxBatchNum) {
                st.maxBatchNum = val;
            }
            if (numPart.size() == 1 && val < 10) {
                st.hasLegacyUnpadded = true;
            } else if (numPart.size() >= 2 && numPart[0] == '0') {
                st.hasPadded = true;
            }
        }
    }

    int nextNum = st.maxBatchNum + 1;
    char buf[32];
    if (nextNum < 100) {
        std::snprintf(buf, sizeof(buf), "batch%02d", nextNum);
    } else {
        std::snprintf(buf, sizeof(buf), "batch%d", nextNum);
    }
    st.nextPaddedName = buf;

    std::snprintf(buf, sizeof(buf), "batch%d", nextNum);
    st.nextUnpaddedName = buf;
    return st;
}

std::string StorageManager::detectNextBatchName(
    const std::filesystem::path& baseOutDir,
    const std::string& paddingMode) {
    BatchFolderStatus st = inspectBatchFolders(baseOutDir);
    bool usePadding = true;
    if (paddingMode == "padded") {
        usePadding = true;
    } else if (paddingMode == "unpadded") {
        usePadding = false;
    } else {
        // Default ("auto"): zero-padded unless legacy unpadded batch1..batch9 folders exist
        usePadding = !st.hasLegacyUnpadded;
    }
    return usePadding ? st.nextPaddedName : st.nextUnpaddedName;
}

std::vector<StagedRomEntry> StorageManager::listStagedRoms(const std::filesystem::path& stagingDir) {
    std::vector<StagedRomEntry> list;
    std::error_code ec;
    if (!std::filesystem::is_directory(stagingDir, ec)) {
        return list;
    }

    for (const auto& entry : std::filesystem::directory_iterator(stagingDir, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        std::string ext = toLower(entry.path().extension().string());
        if (ext != ".sfc") {
            continue;
        }
        StagedRomEntry item;
        item.romPath = entry.path();
        item.filename = entry.path().filename().string();
        item.stem = entry.path().stem().string();
        item.spoilerPath = stagingDir / (item.stem + ".txt");
        item.hasSpoiler = std::filesystem::is_regular_file(item.spoilerPath, ec);
        list.push_back(std::move(item));
    }

    // Exact lexicographical sort matching bash `for f in *.sfc`
    std::sort(list.begin(), list.end(), [](const StagedRomEntry& a, const StagedRomEntry& b) {
        return a.filename < b.filename;
    });
    return list;
}

bool StorageManager::deleteStagedRom(const StagedRomEntry& entry) {
    std::error_code ec;
    bool ok = std::filesystem::remove(entry.romPath, ec);
    if (entry.hasSpoiler) {
        std::filesystem::remove(entry.spoilerPath, ec);
    }
    return ok;
}

void StorageManager::clearStaging(const std::filesystem::path& stagingDir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(stagingDir, ec)) {
        return;
    }
    for (const auto& entry : std::filesystem::directory_iterator(stagingDir, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        std::string ext = toLower(entry.path().extension().string());
        if (ext == ".sfc" || ext == ".txt") {
            std::filesystem::remove(entry.path(), ec);
        }
    }
}

bool StorageManager::moveFileSafe(const std::filesystem::path& src, const std::filesystem::path& dst, std::string& err) {
    std::error_code ec;
    std::filesystem::rename(src, dst, ec);
    if (!ec) {
        return true;
    }
    // Cross-device move fallback (e.g. SD1 app temp -> SD2 ROMS)
    ec.clear();
    std::filesystem::copy_file(src, dst, std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) {
        err = "Failed to copy " + src.filename().string() + ": " + ec.message();
        return false;
    }
    std::filesystem::remove(src, ec);
    return true;
}

FinalizeResult StorageManager::finalizeStaging(
    const std::filesystem::path& stagingDir,
    const std::filesystem::path& baseOutDir,
    bool zeroPadFiles,
    const std::string& folderPaddingMode) {
    FinalizeResult res;
    auto staged = listStagedRoms(stagingDir);
    if (staged.empty()) {
        res.error = "No staged ROMs to finalize";
        return res;
    }

    std::error_code ec;
    std::filesystem::create_directories(baseOutDir, ec);
    if (ec) {
        res.error = "Unable to create output directory: " + baseOutDir.string();
        return res;
    }

    res.batchName = detectNextBatchName(baseOutDir, folderPaddingMode);
    res.batchDir = baseOutDir / res.batchName;
    std::filesystem::create_directories(res.batchDir, ec);
    if (ec) {
        res.error = "Unable to create batch folder: " + res.batchDir.string();
        return res;
    }

    int width = 1;
    if (zeroPadFiles && staged.size() >= 10) {
        width = staged.size() >= 100 ? 3 : 2;
    }

    int n = 1;
    for (const auto& item : staged) {
        std::ostringstream prefix;
        if (width > 1) {
            prefix << std::setw(width) << std::setfill('0') << n << "_";
        } else {
            prefix << n << "_";
        }
        std::string pfx = prefix.str();

        std::filesystem::path dstRom = res.batchDir / (pfx + item.filename);
        std::string err;
        if (!moveFileSafe(item.romPath, dstRom, err)) {
            res.error = err;
            return res;
        }
        res.movedRoms++;

        if (item.hasSpoiler && std::filesystem::is_regular_file(item.spoilerPath, ec)) {
            std::filesystem::path dstTxt = res.batchDir / (item.stem + ".txt");
            if (!moveFileSafe(item.spoilerPath, dstTxt, err)) {
                res.error = err;
                return res;
            }
            res.movedSpoilers++;
        }
        n++;
    }

    res.success = true;
    return res;
}

}  // namespace alttpr
