// ALTTPR Portable — Main Classic ALttP Handheld UI Application
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/Application.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>

namespace alttpr {

namespace {

template <typename T>
void cycleVec(std::string& field, const std::vector<std::pair<std::string, T>>& opts, int delta) {
    int idx = 0;
    for (int i = 0; i < static_cast<int>(opts.size()); ++i) {
        if (opts[i].first == field) {
            idx = i;
            break;
        }
    }
    int n = static_cast<int>(opts.size());
    idx = (idx + (delta >= 0 ? 1 : -1) + n) % n;
    field = opts[idx].first;
}

template <typename T>
std::string labelFor(const std::string& field, const std::vector<std::pair<std::string, T>>& opts) {
    for (const auto& p : opts) {
        if (p.first == field) return std::string(p.second);
    }
    return field;
}

const std::vector<std::pair<std::string, const char*>> kModes = {
    {"open", "Open"}, {"standard", "Standard"}, {"inverted", "Inverted"}, {"retro", "Retro"}
};
const std::vector<std::pair<std::string, const char*>> kGoals = {
    {"ganon", "Defeat Ganon"}, {"fast_ganon", "Fast Ganon"}, {"dungeons", "All Dungeons"},
    {"pedestal", "Master Sword Pedestal"}, {"triforce-hunt", "Triforce Pieces"}, {"ganonhunt", "Ganonhunt"}
};
const std::vector<std::pair<std::string, const char*>> kCrystals = {
    {"0", "0 Crystals"}, {"1", "1 Crystal"}, {"2", "2 Crystals"}, {"3", "3 Crystals"},
    {"4", "4 Crystals"}, {"5", "5 Crystals"}, {"6", "6 Crystals"}, {"7", "7 Crystals"}, {"random", "Random"}
};
const std::vector<std::pair<std::string, const char*>> kDungeonItems = {
    {"standard", "Standard"}, {"mc", "Maps / Compasses"},
    {"mcs", "Maps / Compasses / Small Keys"}, {"full", "Keysanity (Full)"}
};
const std::vector<std::pair<std::string, const char*>> kItemPlacement = {
    {"basic", "Basic"}, {"advanced", "Advanced"}
};
const std::vector<std::pair<std::string, const char*>> kAccessibility = {
    {"items", "100% Inventory"}, {"locations", "100% Locations"}, {"none", "Beatable Only"}
};
const std::vector<std::pair<std::string, const char*>> kWeapons = {
    {"randomized", "Randomized"}, {"assured", "Assured"}, {"vanilla", "Vanilla"}, {"swordless", "Swordless"}
};
const std::vector<std::pair<std::string, const char*>> kBossShuffle = {
    {"none", "None"}, {"simple", "Simple"}, {"full", "Full"}, {"random", "Random"}
};
const std::vector<std::pair<std::string, const char*>> kItemPoolDiff = {
    {"normal", "Normal"}, {"hard", "Hard"}, {"expert", "Expert"}, {"crowd_control", "Crowd Control"}
};
const std::vector<std::pair<std::string, const char*>> kItemFunc = {
    {"normal", "Normal"}, {"hard", "Hard"}, {"expert", "Expert"}
};
const std::vector<std::pair<std::string, const char*>> kGlitches = {
    {"none", "None"}, {"overworld_glitches", "Overworld Glitches"},
    {"hybrid_major_glitches", "Hybrid Major Glitches"}, {"major_glitches", "Major Glitches"},
    {"no_logic", "No Logic"}
};
const std::vector<std::pair<std::string, const char*>> kRomLogicModes = {
    {"NoGlitches", "No Glitches"}, {"OverworldGlitches", "Overworld Glitches"},
    {"MajorGlitches", "Major Glitches"}, {"NoLogic", "No Logic"}
};
const std::vector<std::pair<std::string, const char*>> kHints = {
    {"on", "On"}, {"off", "Off"}
};
const std::vector<std::pair<std::string, const char*>> kSpoilers = {
    {"on", "On"}, {"off", "Off"}, {"mystery", "Mystery"}
};
const std::vector<std::pair<std::string, const char*>> kHeartSpeed = {
    {"off", "Off"}, {"quarter", "Quarter"}, {"half", "Half"}, {"normal", "Normal"}, {"double", "Double"}
};
const std::vector<std::pair<std::string, const char*>> kHeartColor = {
    {"red", "Red"}, {"blue", "Blue"}, {"green", "Green"}, {"yellow", "Yellow"}, {"random", "Random"}
};
const std::vector<std::pair<std::string, const char*>> kMenuSpeed = {
    {"instant", "Instant"}, {"fast", "Fast"}, {"normal", "Normal"}, {"slow", "Slow"}
};
const std::vector<std::pair<std::string, const char*>> kDungeonCount = {
    {"off", "Off"}, {"on", "Always On"}, {"pickup", "On Map/Compass"}, {"full", "Full"}
};
const std::vector<std::pair<std::string, const char*>> kTimerMode = {
    {"off", "Off"}, {"stopwatch", "Stopwatch"}, {"countdown-ohko", "Countdown OHKO"},
    {"countdown-continue", "Countdown Continue"}, {"countdown-stop", "Countdown Stop"}
};

constexpr int kVisibleRows = 11;
constexpr int kRowH = 26;
constexpr int kListTopY = 76;

struct GearCellInfo {
    const char* shortName;
    const char* fullName;
    const char* help;
};

// 8 columns x 5 rows layout:
// Cols 0..1: Equipment & Bottles
// Cols 2..6: 5x4 Classic ALttP Item Grid
// Col 7    : Upgrades & Stats (Gloves, Flippers, Shovel, Magic, Hearts/Rupees)
const char* bottleShort(int lvl) {
    static constexpr const char* kNames[] = {"---", "Emp", "Red", "Grn", "Blu", "Fry", "Bee", "GB"};
    return kNames[std::clamp(lvl, 0, 7)];
}

const char* bottleLong(int lvl) {
    static constexpr const char* kNames[] = {
        "None", "Empty Bottle", "Red Potion", "Green Potion", "Blue Potion", "Fairy", "Bee", "Good Bee"
    };
    return kNames[std::clamp(lvl, 0, 7)];
}

}  // namespace

Application::Application(std::filesystem::path appRoot,
                         std::filesystem::path phpBin,
                         std::filesystem::path logFile)
    : appRoot_(std::move(appRoot)),
      phpBin_(std::move(phpBin)),
      logFile_(std::move(logFile)) {
    std::ifstream vf(appRoot_ / "VERSION");
    if (vf) {
        std::string v;
        if (std::getline(vf, v) && !v.empty()) {
            versionStr_ = v;
        }
    }
}

Application::~Application() {
    shutdown();
}

std::filesystem::path Application::configPath() const {
    return appRoot_ / "data" / "app_config.json";
}

std::filesystem::path Application::stagingDir() const {
    return appRoot_ / "data" / "staging";
}

std::filesystem::path Application::userPresetsDir() const {
    return appRoot_ / "data" / "presets";
}

std::filesystem::path Application::logsDir() const {
    return appRoot_ / "data" / "logs";
}

void Application::silenceAndDeleteCurrentLog() {
    std::cout.flush();
    std::cerr.flush();
    if (!logFile_.empty()) {
        int devNull = ::open("/dev/null", O_WRONLY);
        if (devNull >= 0) {
            ::dup2(devNull, STDOUT_FILENO);
            ::dup2(devNull, STDERR_FILENO);
            ::close(devNull);
        }
        std::error_code ec;
        std::filesystem::remove(logFile_, ec);
    }
}

void Application::clearSavedLogs() {
    silenceAndDeleteCurrentLog();
    std::error_code ec;
    if (std::filesystem::is_directory(logsDir(), ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(logsDir(), ec)) {
            if (entry.is_regular_file(ec) && entry.path().extension() == ".log") {
                std::filesystem::remove(entry.path(), ec);
            }
        }
    }
    // Also clean up legacy single log file if present
    std::filesystem::remove(appRoot_ / "data" / "last_run.log", ec);
}

const StorageRoot* Application::activeStorageRoot() const {
    if (storageRoots_.empty()) return nullptr;
    for (const auto& r : storageRoots_) {
        if (r.id == config_.storageCard) return &r;
    }
    return &storageRoots_.front();
}

void Application::cycleStorageRoot(int delta) {
    if (storageRoots_.empty()) return;
    int idx = 0;
    for (int i = 0; i < static_cast<int>(storageRoots_.size()); ++i) {
        if (storageRoots_[i].id == config_.storageCard) {
            idx = i;
            break;
        }
    }
    int n = static_cast<int>(storageRoots_.size());
    idx = (idx + (delta >= 0 ? 1 : -1) + n) % n;
    config_.storageCard = storageRoots_[idx].id;
    config_.outputDir = (storageRoots_[idx].romsPath / "Zelda Randomizer").string();
}

std::filesystem::path Application::outputBaseDir() const {
    if (!config_.outputDir.empty()) {
        return std::filesystem::path(config_.outputDir);
    }
    if (const StorageRoot* root = activeStorageRoot()) {
        return root->romsPath / "Zelda Randomizer";
    }
    return StorageManager::cardRoot(config_.storageCard) / config_.outputSubpath;
}

bool Application::init() {
    if (const char* envPlat = std::getenv("ALTTPR_PLATFORM"); envPlat && envPlat[0] != '\0') {
        platform_ = envPlat;
    }
    if (const char* envUninst = std::getenv("ALTTPR_ALLOW_UNINSTALL"); envUninst && std::string(envUninst) == "1") {
        allowUninstall_ = true;
    }

    std::cerr << "[ALTTPR] Starting v" << versionStr_
              << " (platform=" << (platform_.empty() ? "generic" : platform_)
              << ", appRoot=" << appRoot_.string()
              << ", phpBin=" << phpBin_.string() << ")\n";

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) != 0) {
        std::cerr << "[ALTTPR] SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    const char* vidDriver = SDL_GetCurrentVideoDriver();
    std::string drv = vidDriver ? vidDriver : "";
    std::cerr << "[ALTTPR] SDL video driver: " << (drv.empty() ? "(null)" : drv) << "\n";

    if (const char* gcEnv = std::getenv("SDL_GAMECONTROLLERCONFIG"); gcEnv && gcEnv[0] != '\0') {
        std::cerr << "[ALTTPR] SDL_GAMECONTROLLERCONFIG present (" << std::strlen(gcEnv) << " bytes)\n";
    }
    if (const char* gcFile = std::getenv("SDL_GAMECONTROLLERCONFIG_FILE"); gcFile && gcFile[0] != '\0') {
        int added = SDL_GameControllerAddMappingsFromFile(gcFile);
        std::cerr << "[ALTTPR] GameControllerDB (" << gcFile << "): " << added << " mappings\n";
    }

    bool forceWindowed = false;
    if (const char* envWin = std::getenv("ALTTPR_WINDOWED"); envWin && std::string(envWin) == "1") {
        forceWindowed = true;
    }
    bool forceFullscreen = false;
    if (const char* envFs = std::getenv("ALTTPR_FULLSCREEN"); envFs && std::string(envFs) == "1") {
        forceFullscreen = true;
    }
    bool isHandheldDriver = (drv == "mali" || drv == "kmsdrm" || drv == "fbcon" || drv == "rpi" || drv == "evdev");
    bool useFullscreen = !forceWindowed && (forceFullscreen || isHandheldDriver);

    SDL_ShowCursor(SDL_DISABLE);
    Uint32 winFlags = useFullscreen
        ? (SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP)
        : (SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    window_ = SDL_CreateWindow(
        "ALTTPR Portable",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        AlttpTheme::kWidth,
        AlttpTheme::kHeight,
        winFlags);
    if (!window_) {
        std::cerr << "[ALTTPR] SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        return false;
    }

    int winW = 0, winH = 0;
    SDL_GetWindowSize(window_, &winW, &winH);
    std::cerr << "[ALTTPR] Window: " << winW << "x" << winH
              << (useFullscreen ? " (fullscreen desktop)" : " (windowed)") << "\n";

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        std::cerr << "[ALTTPR] Accelerated renderer failed (" << SDL_GetError() << "), trying software\n";
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) {
        std::cerr << "[ALTTPR] SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        return false;
    }
    SDL_RendererInfo rinfo{};
    if (SDL_GetRendererInfo(renderer_, &rinfo) == 0) {
        std::cerr << "[ALTTPR] Renderer: " << (rinfo.name ? rinfo.name : "(unknown)") << "\n";
    }
    SDL_RenderSetLogicalSize(renderer_, AlttpTheme::kWidth, AlttpTheme::kHeight);

    if (!theme_.init(renderer_, appRoot_ / "assets")) {
        std::cerr << "[ALTTPR] Theme/font initialization failed\n";
        return false;
    }

    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller_ = SDL_GameControllerOpen(i);
            if (controller_) {
                const char* cname = SDL_GameControllerName(controller_);
                std::cerr << "[ALTTPR] Gamepad opened: " << (cname ? cname : "(unnamed)") << "\n";
                break;
            }
        }
    }
    if (!controller_ && SDL_NumJoysticks() > 0) {
        fallbackJoy_ = SDL_JoystickOpen(0);
        if (fallbackJoy_) {
            const char* jname = SDL_JoystickName(fallbackJoy_);
            std::cerr << "[ALTTPR] Fallback raw joystick opened: " << (jname ? jname : "(unnamed)") << "\n";
        }
    }
    if (!controller_ && !fallbackJoy_) {
        std::cerr << "[ALTTPR] No GameController opened at startup (joysticks=" << SDL_NumJoysticks() << ")\n";
    }

    storageRoots_ = StorageManager::detectStorageRoots();
    std::cerr << "[ALTTPR] Detected " << storageRoots_.size() << " storage root(s):";
    for (const auto& r : storageRoots_) {
        std::cerr << " [" << r.id << "=" << r.romsPath.string() << "]";
    }
    std::cerr << "\n";

    std::error_code ec;
    std::filesystem::create_directories(stagingDir(), ec);
    std::filesystem::create_directories(userPresetsDir(), ec);

    // Scan optional bundled .zspr sprites (Default Link if none exist)
    auto spriteDir = appRoot_ / "assets" / "sprites";
    if (std::filesystem::is_directory(spriteDir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(spriteDir, ec)) {
            if (entry.is_regular_file(ec) && entry.path().extension() == ".zspr") {
                availableSprites_.push_back(entry.path());
            }
        }
        std::sort(availableSprites_.begin(), availableSprites_.end());
    }

    bool loadedCfg = config_.load(configPath());
    if (!storageRoots_.empty()) {
        bool rootMatched = false;
        for (const auto& r : storageRoots_) {
            if (r.id == config_.storageCard) {
                rootMatched = true;
                break;
            }
        }
        if (!rootMatched) {
            config_.storageCard = storageRoots_.front().id;
        }
        if (config_.outputDir.empty()) {
            // Preserve legacy muOS storageCard + outputSubpath if already configured on disk
            if (loadedCfg && !config_.outputSubpath.empty() &&
                std::filesystem::is_directory(StorageManager::cardRoot(config_.storageCard), ec)) {
                config_.outputDir = (StorageManager::cardRoot(config_.storageCard) / config_.outputSubpath).string();
            } else if (const StorageRoot* r = activeStorageRoot()) {
                config_.outputDir = (r->romsPath / "Zelda Randomizer").string();
            }
        }
    }

    auto romCheck = StorageManager::validateJp10Rom(config_.baseRomPath);
    romValid_ = romCheck.valid;
    if (!romValid_) {
        overlay_ = OverlayMode::SetupWizard;
        setupCursor_ = 0;
        setupError_ = config_.baseRomPath.empty() ? "" : romCheck.reason;
        setupActualMd5_ = romCheck.md5;
    }

    refreshStaging();
    refreshPresets();
    rebuildCurrentTabOptions();
    return true;
}

void Application::shutdown() {
    runner_.cancel();
    if (!uninstallRequested_) {
        saveAppConfig();
    }
    if (controller_) {
        SDL_GameControllerClose(controller_);
        controller_ = nullptr;
    }
    if (fallbackJoy_) {
        SDL_JoystickClose(fallbackJoy_);
        fallbackJoy_ = nullptr;
    }
    theme_.shutdown();
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_Quit();
}

void Application::saveAppConfig() {
    config_.save(configPath());
}

void Application::refreshStaging() {
    stagedList_ = StorageManager::listStagedRoms(stagingDir());
    batchFolderStatus_ = StorageManager::inspectBatchFolders(outputBaseDir());
    nextBatchName_ = StorageManager::detectNextBatchName(outputBaseDir(), config_.batchFolderPadding);
    if (stagingCursor_ >= static_cast<int>(stagedList_.size())) {
        stagingCursor_ = std::max(0, static_cast<int>(stagedList_.size()) - 1);
    }
}

void Application::refreshPresets() {
    presets_ = listAllPresets(appRoot_ / "presets", userPresetsDir());
    if (presetCursor_ >= static_cast<int>(presets_.size())) {
        presetCursor_ = std::max(0, static_cast<int>(presets_.size()) - 1);
    }
}

void Application::showMessage(const std::string& title, const std::string& body, bool isError) {
    modalTitle_ = title;
    modalBody_ = body;
    modalIsError_ = isError;
    overlay_ = OverlayMode::MessageModal;
}

void Application::startBatchGeneration() {
    auto romCheck = StorageManager::validateJp10Rom(config_.baseRomPath);
    romValid_ = romCheck.valid;
    if (!romValid_) {
        overlay_ = OverlayMode::SetupWizard;
        setupError_ = "Base ROM missing or invalid: " + romCheck.reason;
        return;
    }

    saveAppConfig();
    auto tmpCfg = appRoot_ / "data" / "active_seed_config.json";
    {
        std::ofstream ofs(tmpCfg);
        ofs << config_.seed.toJson(config_.activePresetName).dump(2) << "\n";
    }

    overlay_ = OverlayMode::Generating;
    patchLogScroll_ = 0;
    patchLogAutoScroll_ = true;
    runner_.start(
        phpBin_,
        appRoot_ / "backend" / "generate.php",
        tmpCfg,
        config_.baseRomPath,
        stagingDir(),
        config_.batchCount,
        config_.spoilerFormat);
}

void Application::runFinalizeStaging() {
    refreshStaging();
    if (stagedList_.empty()) {
        showMessage("Nothing Staged", "Add at least one batch of ROMs before finalizing.", true);
        return;
    }

    auto res = StorageManager::finalizeStaging(
        stagingDir(), outputBaseDir(), config_.zeroPadFiles, config_.batchFolderPadding);
    refreshStaging();
    if (!res.success) {
        showMessage("Finalize Failed", res.error, true);
    } else {
        std::ostringstream oss;
        oss << "Moved " << res.movedRoms << " ROM(s) and " << res.movedSpoilers
            << " .txt file(s)\ninto: " << res.batchDir.string();
        showMessage("Batch Finalized: " + res.batchName, oss.str(), false);
    }
}

void Application::rebuildCurrentTabOptions() {
    tabOptions_.clear();
    auto& s = config_.seed;

    auto addCycle = [&](const std::string& label, const std::string& help, std::string& field,
                        const std::vector<std::pair<std::string, const char*>>& opts) {
        OptionItem it;
        it.label = label;
        it.help = help;
        it.getValue = [&field, &opts]() { return labelFor(field, opts); };
        it.adjust = [&field, &opts](int d) { cycleVec(field, opts, d); };
        it.activate = [&field, &opts]() { cycleVec(field, opts, +1); };
        tabOptions_.push_back(std::move(it));
    };

    auto addToggle = [&](const std::string& label, const std::string& help, bool& field,
                         std::function<void()> onChange = nullptr) {
        OptionItem it;
        it.label = label;
        it.help = help;
        it.isToggle = true;
        it.getBool = [&field]() { return field; };
        it.adjust = [&field, onChange](int) {
            field = !field;
            if (onChange) onChange();
        };
        it.activate = [&field, onChange]() {
            field = !field;
            if (onChange) onChange();
        };
        tabOptions_.push_back(std::move(it));
    };

    auto addInt = [&](const std::string& label, const std::string& help, int& field,
                      int minV, int maxV, const std::string& suffix = "") {
        OptionItem it;
        it.label = label;
        it.help = help;
        it.getValue = [&field, suffix]() { return std::to_string(field) + suffix; };
        it.adjust = [&field, minV, maxV](int d) { field = std::clamp(field + d, minV, maxV); };
        it.activate = [&field, minV, maxV]( ) { field = (field >= maxV) ? minV : (field + 1); };
        tabOptions_.push_back(std::move(it));
    };

    switch (activeTab_) {
        case MainTab::Generate: {
            addInt("Batch Count to Add", "Number of ROMs to generate into staging with these settings (L2/R2 +/-10).",
                   config_.batchCount, 1, 25, " ROM(s)");
            addCycle("World State", "Open: Link starts with Zelda rescued. Standard: Hyrule Castle escape. Inverted: Dark World start.",
                     s.mode, kModes);
            addCycle("Goal", "Victory condition: Defeat Ganon, Fast Ganon, All Dungeons, Pedestal, Triforce Pieces, or Ganonhunt.",
                     s.goal, kGoals);
            addCycle("Open Tower", "Crystals required to open Ganon's Tower barrier.", s.towerCrystals, kCrystals);
            addCycle("Ganon Vulnerable", "Crystals required to damage Ganon in the Pyramid.", s.ganonCrystals, kCrystals);
            addCycle("Dungeon Item Shuffle", "Controls whether Maps, Compasses, Small Keys, and Big Keys stay in their dungeons.",
                     s.dungeonItems, kDungeonItems);
            addCycle("Item Placement", "Basic: casual logic. Advanced: assumes dark rooms with lamp & tighter routing.",
                     s.itemPlacement, kItemPlacement);
            addCycle("Accessibility", "100% Inventory, 100% Locations, or Beatable Only.", s.accessibility, kAccessibility);
            addCycle("Swords", "Randomized, Assured (Link's Uncle), Vanilla, or Swordless.", s.weapons, kWeapons);
            addCycle("Boss Shuffle", "Pure-PHP Boss Shuffle: None, Simple, Full, or Random (Chaos).", s.bossShuffle, kBossShuffle);
            addCycle("Item Pool Difficulty", "Normal, Hard, Expert, or Crowd Control item pool balance.", s.itemPoolDiff, kItemPoolDiff);
            addCycle("Item Functionality", "Controls strength/behavior of armor, shields, bottles, and magic.",
                     s.itemFunctionality, kItemFunc);
            addCycle("Glitches Required", "Logic ruleset: None, Overworld Glitches, Hybrid Major, Major, or No Logic.",
                     s.glitches, kGlitches);
            addCycle("Hints", "Enable or disable telepathic tile hints.", s.hints, kHints);
            {
                OptionItem sp;
                sp.label = "Spoilers (.txt)";
                sp.getValue = [this]() -> std::string {
                    const std::string fmtShort = (config_.spoilerFormat == "json") ? "JSON .txt" : "Readable .txt";
                    if (config_.seed.spoilers == "off") return "Off";
                    if (config_.seed.spoilers == "mystery") return "Mystery (" + fmtShort + ")";
                    return "On (" + fmtShort + ")";
                };
                sp.getHelp = [this]() -> std::string {
                    const std::string fmt = (config_.spoilerFormat == "json") ? "ALTTPR JSON" : "Readable Text";
                    if (config_.seed.spoilers == "off") {
                        return "No .txt spoiler saved (APP format: " + fmt + "; change in APP tab).";
                    }
                    if (config_.seed.spoilers == "mystery") {
                        return "Masks ROM info + saves .txt (APP: " + fmt + "; meta-only if Race ROM ON).";
                    }
                    return "Saves paired .txt spoiler (APP format: " + fmt + "). Change in APP tab.";
                };
                sp.adjust = [&s](int d) { cycleVec(s.spoilers, kSpoilers, d); };
                sp.activate = [&s]() { cycleVec(s.spoilers, kSpoilers, +1); };
                tabOptions_.push_back(std::move(sp));
            }
            addToggle("Race ROM (Tournament)", "Hides spoiler playthrough & applies tournament ROM rummaging.", s.tournament);
            addToggle("Allow Quickswap", "Allows L/R item quickswap even in Race ROM mode.", s.allowQuickswap);
            {
                OptionItem act;
                act.label = "[ + ADD BATCH TO STAGING ]";
                act.help = "Press A or START to generate this batch into the temporary staging folder.";
                act.isAction = true;
                act.activate = [this]() { startBatchGeneration(); };
                tabOptions_.push_back(std::move(act));
            }
            break;
        }
        case MainTab::RomFeel: {
            addCycle("Heart Beep Speed", "Low-health alarm beep speed (Off, Quarter, Half, Normal, Double).", s.heartSpeed, kHeartSpeed);
            addCycle("Heart Color", "HUD heart color (Red, Blue, Green, Yellow, or Random per ROM).", s.heartColor, kHeartColor);
            addCycle("Menu Speed", "Item pause menu open/close speed (Instant recommended!).", s.menuSpeed, kMenuSpeed);
            addToggle("Quickswap (L/R)", "Cycle equipped Y-items in-game using L and R buttons.", s.quickswap);
            addToggle("Background Music", "Enable or mute SNES background music.", s.musicOn);
            addToggle("MSU-1 Resume", "Enable MSU-1 soundtrack resume support.", s.msu1Resume);
            addToggle("Reduce Flashing", "Reduces strobe/flashing effects (lightning, bosses, death).", s.reduceFlashing);
            if (!availableSprites_.empty()) {
                OptionItem sp;
                sp.label = "Play As Sprite";
                sp.help = "Select Default Link or a bundled .zspr custom sprite.";
                sp.getValue = [this]() -> std::string {
                    if (config_.seed.spritePath.empty()) return "Default Link";
                    return std::filesystem::path(config_.seed.spritePath).stem().string();
                };
                sp.adjust = [this](int delta) {
                    int idx = -1;
                    for (int i = 0; i < static_cast<int>(availableSprites_.size()); ++i) {
                        if (availableSprites_[i].string() == config_.seed.spritePath) { idx = i; break; }
                    }
                    int total = static_cast<int>(availableSprites_.size()) + 1;
                    int pos = idx + 1;
                    pos = (pos + (delta >= 0 ? 1 : -1) + total) % total;
                    config_.seed.spritePath = (pos == 0) ? "" : availableSprites_[pos - 1].string();
                };
                sp.activate = [sp]() { sp.adjust(+1); };
                tabOptions_.push_back(std::move(sp));
            }
            break;
        }
        case MainTab::Settings: {
            addToggle("Cross-World Prizes", "Allow Pendants & Crystals to shuffle across Light and Dark Worlds.", s.crossWorld);
            addToggle("Shuffle Pendants", "Shuffle dungeon pendant rewards.", s.shufflePendants);
            addToggle("Shuffle Crystals", "Shuffle dungeon crystal rewards.", s.shuffleCrystals);
            addToggle("Bosses Drop Dungeon Items", "Allow dungeon bosses to drop Maps, Compasses, and Keys.", s.bossNormalLocation);
            addToggle("Uncle Spoils Boots", "In Standard mode, Uncle hints where Pegasus Boots are located.", s.spoilBoots);
            addToggle("Crystals/Pendants on Map Pickup", "Only reveal dungeon rewards on overworld map after collecting dungeon Map.", s.mapOnPickup);
            addToggle("Allow Dark Room Navigation", "Logic will not require Lamp before dark rooms.", s.allowDarkRooms);
            addToggle("Dungeon Item Pickup Text", "Show dungeon name text box when picking up wild dungeon items.", s.freeItemText);
            addToggle("Dungeon Item Table in Menu", "Show key/map/compass tracking table at bottom of pause menu.", s.freeItemMenu);
            addToggle("Wild Compasses", "Shuffle compasses outside their home dungeons.", s.wildCompasses);
            addToggle("Wild Maps", "Shuffle maps outside their home dungeons.", s.wildMaps);
            addToggle("Wild Small Keys", "Shuffle small keys outside their home dungeons.", s.wildKeys);
            addToggle("Wild Big Keys", "Shuffle big keys outside their home dungeons.", s.wildBigKeys);
            addToggle("Rupee Bow", "Zelda 1 style Bow consuming rupees instead of arrows.", s.rupeeBow);
            addToggle("Generic Small Keys", "Convert all small keys into universal generic keys.", s.genericKeys);
            addCycle("Dungeon Item Counts", "Show collected dungeon item totals on HUD.", s.dungeonCount, kDungeonCount);
            addCycle("Timer Mode", "In-game timer behavior (Off, Stopwatch, Countdown OHKO/Continue/Stop).", s.timerMode, kTimerMode);
            addInt("Timer Start (sec)", "Starting value of countdown timer in seconds (L2/R2 +/-10).", s.timerStart, 0, 7200, "s");
            addInt("Green Clock (sec)", "Seconds added by Green Clock (can be negative).", s.greenClock, -600, 600, "s");
            addInt("Blue Clock (sec)", "Seconds added by Blue Clock (can be negative).", s.blueClock, -600, 600, "s");
            addInt("Red Clock (sec)", "Seconds added by Red Clock (can be negative).", s.redClock, -600, 600, "s");
            addInt("Rupoor Value", "Rupees subtracted when picking up a Rupoor.", s.rupoorValue, 0, 999, "r");
            addInt("Goal Items Required", "Triforce pieces required for Triforce Hunt / Ganonhunt.", s.goalItemsRequired, 1, 216, " pcs");
            break;
        }
        case MainTab::Logic: {
            addToggle("No Logic Mode", "Disables all placement logic checks (may generate unbeatable seeds).", s.noLogic, [&s]() {
                s.glitches = s.noLogic ? "no_logic" : "none";
                s.romLogicMode = s.noLogic ? "NoLogic" : "NoGlitches";
            });
            addCycle("ROM Logic Mode", "ROM-level glitch patches applied (NoGlitches, OWG, MajorGlitches, NoLogic).",
                     s.romLogicMode, kRomLogicModes);
            addToggle("Boots Clip", "Allow clipping through overworld ledges with Pegasus Boots.", s.canBootsClip);
            addToggle("Bunny Revive", "Allow reviving from Bunny form using a Fairy.", s.canBunnyRevive);
            addToggle("Bunny Surf", "Allow water-walking as Bunny using mirror/ledge tricks.", s.canBunnySurf);
            addToggle("Dungeon Revive", "Allow Dark World dungeon revives without Moon Pearl.", s.canDungeonRevive);
            addToggle("Fake Flippers", "Allow swimming without Flippers via screen transition glitch.", s.canFakeFlipper);
            addToggle("Mirror Clip", "Allow clipping into ledges with Magic Mirror.", s.canMirrorClip);
            addToggle("Mirror Wrap", "Allow Dark World -> Light World mirror screen wrap.", s.canMirrorWrap);
            addToggle("1-Frame Clip (OW)", "Require 1-frame overworld screen transition clips.", s.canOneFrameClipOW);
            addToggle("1-Frame Clip (UW)", "Require 1-frame underworld clips.", s.canOneFrameClipUW);
            addToggle("Overworld YBA", "Allow Overworld Y-Button-A bottle glitches.", s.canOWYBA);
            addToggle("Super Bunny", "Allow using items in Dark World without Moon Pearl.", s.canSuperBunny);
            addToggle("Super Speed", "Allow boots spinspeed / super speed conservation.", s.canSuperSpeed);
            addToggle("Water Fairy Revive", "Allow reviving in deep water without Flippers.", s.canWaterFairyRevive);
            addToggle("Water Walk", "Allow walking on deep water using Boots + recoil.", s.canWaterWalk);
            break;
        }
        case MainTab::ItemPool: {
            addToggle("Quarter Magic (Replaces Half Magic)",
                      "Swaps Half Magic out of the item pool (0) and places Quarter Magic (1) instead!",
                      s.quarterMagic);
            addToggle("Start with Pegasus Boots",
                      "Quick shortcut synced with Starting Equipment: Link begins with Pegasus Boots.",
                      s.gear.boots);
            addInt("Triforce Pieces in Pool",
                   "Total Triforce Pieces shuffled into the pool when Goal is Triforce Hunt / Ganonhunt.",
                   s.triforcePiecesTotal, 1, 216, " pcs");
            addInt("Triforce Pieces Required",
                   "Number of Triforce Pieces required to complete Triforce Hunt / Ganonhunt.",
                   s.goalItemsRequired, 1, 216, " pcs");
            addToggle("Pseudo-Boots", "Allows dashing without collecting Pegasus Boots item.", s.pseudoboots);
            break;
        }
        case MainTab::AppPresets: {
            // App settings first
            {
                OptionItem sp;
                sp.label = "Spoiler .txt Format";
                sp.help = "Readable Text (easy to scan) vs. ALTTPR Default JSON (website format).";
                sp.getValue = [this]() {
                    return config_.spoilerFormat == "json" ? "ALTTPR Default JSON" : "Readable Text";
                };
                sp.adjust = [this](int) {
                    config_.spoilerFormat = (config_.spoilerFormat == "json") ? "readable" : "json";
                    saveAppConfig();
                };
                sp.activate = [sp]() { sp.adjust(+1); };
                tabOptions_.push_back(std::move(sp));
            }
            {
                OptionItem sd;
                sd.label = "Storage Root";
                sd.getHelp = [this]() {
                    return "Auto-detected ROM root (cycles mounted cards/firmwares). Output: " + outputBaseDir().string();
                };
                sd.getValue = [this]() -> std::string {
                    if (const StorageRoot* r = activeStorageRoot()) return r->label;
                    return config_.storageCard;
                };
                sd.adjust = [this](int d) {
                    cycleStorageRoot(d);
                    refreshStaging();
                    saveAppConfig();
                };
                sd.activate = [this]() {
                    cycleStorageRoot(+1);
                    refreshStaging();
                    saveAppConfig();
                };
                tabOptions_.push_back(std::move(sd));
            }
            {
                OptionItem od;
                od.label = "Output Folder";
                od.getHelp = [this]() {
                    return "Batch destination: " + outputBaseDir().string() + " (Press A to browse folders).";
                };
                od.getValue = [this]() -> std::string {
                    std::string p = outputBaseDir().string();
                    if (p.size() > 26) {
                        return "..." + p.substr(p.size() - 23);
                    }
                    return p;
                };
                od.activate = [this]() {
                    openOutputDirBrowser(OverlayMode::None);
                };
                tabOptions_.push_back(std::move(od));
            }
            {
                static const std::vector<std::pair<std::string, const char*>> kFolderPadModes = {
                    {"auto", "Auto"}, {"padded", "Padded"}, {"unpadded", "Unpadded"}
                };
                OptionItem fp;
                fp.label = "Zero-Pad Batch Folders";
                fp.getValue = [this]() -> std::string {
                    const auto& st = batchFolderStatus_;
                    if (config_.batchFolderPadding == "padded") {
                        return "Padded (" + st.nextPaddedName + ")";
                    }
                    if (config_.batchFolderPadding == "unpadded") {
                        return "Unpadded (" + st.nextUnpaddedName + ")";
                    }
                    if (st.hasLegacyUnpadded) {
                        return "Auto: Unpadded [Legacy!]";
                    }
                    return "Auto: Padded (" + st.nextPaddedName + ")";
                };
                fp.getHelp = [this]() -> std::string {
                    const auto& st = batchFolderStatus_;
                    if (config_.batchFolderPadding == "auto") {
                        if (st.hasLegacyUnpadded) {
                            return "NOTE: Legacy unpadded batch# folders detected -> using unpadded (" +
                                   st.nextUnpaddedName + ").";
                        }
                        return "Auto: defaults to zero-padded (" + st.nextPaddedName +
                               ") unless legacy batch1..9 dirs exist.";
                    }
                    if (config_.batchFolderPadding == "padded") {
                        return st.hasLegacyUnpadded
                            ? "Forced padded (" + st.nextPaddedName + "); NOTE: legacy unpadded batch# dirs exist."
                            : "Always creates zero-padded folders (" + st.nextPaddedName + ").";
                    }
                    return "Always creates unpadded folders (" + st.nextUnpaddedName + ").";
                };
                fp.adjust = [this](int d) {
                    cycleVec(config_.batchFolderPadding, kFolderPadModes, d);
                    refreshStaging();
                    saveAppConfig();
                };
                fp.activate = [this]() {
                    cycleVec(config_.batchFolderPadding, kFolderPadModes, +1);
                    refreshStaging();
                    saveAppConfig();
                };
                tabOptions_.push_back(std::move(fp));
            }
            addToggle("Zero-Pad 10+ ROM Prefixes",
                      "OFF = 1_, 2_, ..., 10_ filenames. ON = 01_, 02_, ..., 10_ when staging 10+ ROMs.",
                      config_.zeroPadFiles, [this]() { saveAppConfig(); });
            addToggle("Swap A/B Face Buttons",
                      "Swap A/B and X/Y face buttons relative to system/PortMaster controller layout.",
                      config_.swapFaceButtons, [this]() { saveAppConfig(); });
            addToggle("Save Boot Logs (Last 3)",
                      "ON = keep last 3 boot logs in data/logs/. OFF = log startup only, delete once UI boots.",
                      config_.saveLogs, [this]() {
                          saveAppConfig();
                          if (!config_.saveLogs) {
                              clearSavedLogs();
                          }
                      });
            {
                OptionItem pv;
                pv.label = "Live Patch Output";
                pv.help = "Detailed (Morphe-style live checklist, timing & RAM) vs. Compact progress bar. Press Y while patching to switch.";
                pv.getValue = [this]() {
                    return config_.detailedPatchView ? "Detailed (Morphe)" : "Compact";
                };
                pv.adjust = [this](int) {
                    config_.detailedPatchView = !config_.detailedPatchView;
                    saveAppConfig();
                };
                pv.activate = [this]() {
                    config_.detailedPatchView = !config_.detailedPatchView;
                    saveAppConfig();
                };
                tabOptions_.push_back(std::move(pv));
            }
            {
                OptionItem rom;
                rom.label = "Base JP 1.0 ROM Setup";
                rom.help = romValid_
                    ? ("Verified: " + config_.baseRomPath + " (Press A to change)")
                    : "Base ROM missing! Press A to browse and set up JP 1.0 ROM.";
                rom.getValue = [this]() { return romValid_ ? "VERIFIED [Change]" : "MISSING [Setup]"; };
                rom.activate = [this]() {
                    overlay_ = OverlayMode::SetupWizard;
                    setupCursor_ = 2;
                    setupError_.clear();
                    setupActualMd5_.clear();
                };
                tabOptions_.push_back(std::move(rom));
            }
            {
                OptionItem sv;
                sv.label = "[ SAVE CURRENT AS USER PRESET ]";
                sv.help = "Saves all current settings as a reusable ALTTPR-compatible JSON preset.";
                sv.isAction = true;
                sv.activate = [this]() {
                    int nextIdx = 1;
                    std::filesystem::path dst;
                    do {
                        dst = userPresetsDir() / ("custom_preset_" + std::to_string(nextIdx++) + ".json");
                    } while (std::filesystem::exists(dst));
                    std::string pName = "My Preset " + std::to_string(nextIdx - 1);
                    std::ofstream ofs(dst);
                    ofs << config_.seed.toJson(pName).dump(2) << "\n";
                    config_.activePresetName = pName;
                    refreshPresets();
                    rebuildCurrentTabOptions();
                    showMessage("Preset Saved", "Saved current settings as:\n" + pName);
                };
                tabOptions_.push_back(std::move(sv));
            }
            if (allowUninstall_) {
                OptionItem un;
                un.label = "[ UNINSTALL ALTTPR PORTABLE ]";
                un.help = "Removes the muOS app folder (optional custom preset backup; finalized ROMs are kept safe).";
                un.isAction = true;
                un.activate = [this]() {
                    refreshPresets();
                    customPresetCount_ = 0;
                    for (const auto& p : presets_) {
                        if (!p.isBuiltIn) ++customPresetCount_;
                    }
                    backupPresetsOnUninstall_ = (customPresetCount_ > 0);
                    uninstallCursor_ = 1;  // Default safely to Cancel
                    overlay_ = OverlayMode::ConfirmUninstall;
                };
                tabOptions_.push_back(std::move(un));
            }
            // Loaded preset entries
            presetListStartIdx_ = static_cast<int>(tabOptions_.size());
            for (const auto& p : presets_) {
                OptionItem pr;
                pr.label = (p.isBuiltIn ? "Preset: " : "User: ") + p.name;
                pr.help = p.isBuiltIn
                    ? "Press A to load built-in preset into your settings."
                    : "Press A to load user preset, or X to delete it.";
                pr.getValue = [p]() { return p.isBuiltIn ? "[Built-In]" : "[Custom]"; };
                pr.activate = [this, p]() {
                    try {
                        std::ifstream ifs(p.path);
                        auto j = nlohmann::json::parse(ifs);
                        config_.seed = SeedSettings::fromJson(j);
                        config_.activePresetName = p.name;
                        saveAppConfig();
                        showMessage("Preset Loaded", "Loaded preset:\n" + p.name);
                    } catch (...) {
                        showMessage("Load Error", "Could not read preset file:\n" + p.path.filename().string(), true);
                    }
                };
                tabOptions_.push_back(std::move(pr));
            }
            break;
        }
        default:
            break;
    }

    if (listCursor_ >= static_cast<int>(tabOptions_.size())) {
        listCursor_ = std::max(0, static_cast<int>(tabOptions_.size()) - 1);
    }
    listScroll_ = 0;
}

int Application::run() {
    while (running_) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            handleSdlEvent(ev);
        }

        if (overlay_ == OverlayMode::Generating) {
            bool wasRunning = runner_.status().running;
            runner_.poll();
            if (wasRunning && runner_.status().finished) {
                refreshStaging();
            }
        }

        render();
        if (!bootConfirmed_) {
            bootConfirmed_ = true;
            if (!config_.saveLogs) {
                silenceAndDeleteCurrentLog();
            } else {
                std::cerr << "[ALTTPR] First frame rendered; UI boot confirmed.\n";
                std::cerr.flush();
            }
        }
        SDL_Delay(16);
    }
    return uninstallRequested_ ? kExitCodeUninstall : 0;
}

void Application::handleSdlEvent(const SDL_Event& ev) {
    if (ev.type == SDL_QUIT) {
        running_ = false;
        return;
    }
    if (ev.type == SDL_CONTROLLERDEVICEADDED && !controller_) {
        controller_ = SDL_GameControllerOpen(ev.cdevice.which);
        return;
    }
    if (ev.type == SDL_CONTROLLERDEVICEREMOVED && controller_) {
        if (ev.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller_))) {
            SDL_GameControllerClose(controller_);
            controller_ = nullptr;
        }
        return;
    }

    if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
        // Respects muOS gamecontrollerdb.txt (retro.txt maps East->A Confirm, South->B Back;
        // modern.txt maps South->A Confirm, East->B Back). Optional in-app swap inverts A/B & X/Y.
        bool swap = config_.swapFaceButtons;
        switch (ev.cbutton.button) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP:    dispatchAction(Action::Up); break;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  dispatchAction(Action::Down); break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  dispatchAction(Action::Left); break;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: dispatchAction(Action::Right); break;
            case SDL_CONTROLLER_BUTTON_A:          dispatchAction(swap ? Action::Back : Action::Confirm); break;
            case SDL_CONTROLLER_BUTTON_B:          dispatchAction(swap ? Action::Confirm : Action::Back); break;
            case SDL_CONTROLLER_BUTTON_X:          dispatchAction(swap ? Action::ActionY : Action::ActionX); break;
            case SDL_CONTROLLER_BUTTON_Y:          dispatchAction(swap ? Action::ActionX : Action::ActionY); break;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  dispatchAction(Action::TabPrev); break;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: dispatchAction(Action::TabNext); break;
            case SDL_CONTROLLER_BUTTON_START:      dispatchAction(Action::Start); break;
            case SDL_CONTROLLER_BUTTON_BACK:       dispatchAction(Action::Select); break;
            default: break;
        }
        return;
    }

    if (ev.type == SDL_CONTROLLERAXISMOTION) {
        constexpr int kDead = 18000;
        if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) {
            int dir = (ev.caxis.value < -kDead) ? -1 : ((ev.caxis.value > kDead) ? 1 : 0);
            if (dir != 0 && dir != lastAxisX_) dispatchAction(dir < 0 ? Action::Left : Action::Right);
            lastAxisX_ = dir;
        } else if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
            int dir = (ev.caxis.value < -kDead) ? -1 : ((ev.caxis.value > kDead) ? 1 : 0);
            if (dir != 0 && dir != lastAxisY_) dispatchAction(dir < 0 ? Action::Up : Action::Down);
            lastAxisY_ = dir;
        } else if (ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
            bool pressed = (ev.caxis.value > kDead);
            if (pressed && !lastTrigL_) dispatchAction(Action::FastDec);
            lastTrigL_ = pressed;
        } else if (ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            bool pressed = (ev.caxis.value > kDead);
            if (pressed && !lastTrigR_) dispatchAction(Action::FastInc);
            lastTrigR_ = pressed;
        }
        return;
    }

    // Raw joystick fallback for handheld controllers missing a GameControllerDB entry
    if (!controller_ && ev.type == SDL_JOYHATMOTION) {
        Uint8 v = ev.jhat.value;
        if (v & SDL_HAT_UP) dispatchAction(Action::Up);
        else if (v & SDL_HAT_DOWN) dispatchAction(Action::Down);
        else if (v & SDL_HAT_LEFT) dispatchAction(Action::Left);
        else if (v & SDL_HAT_RIGHT) dispatchAction(Action::Right);
        return;
    }
    if (!controller_ && ev.type == SDL_JOYBUTTONDOWN) {
        bool swap = config_.swapFaceButtons;
        switch (ev.jbutton.button) {
            case 0: dispatchAction(swap ? Action::Back : Action::Confirm); break;
            case 1: dispatchAction(swap ? Action::Confirm : Action::Back); break;
            case 2: dispatchAction(swap ? Action::ActionY : Action::ActionX); break;
            case 3: dispatchAction(swap ? Action::ActionX : Action::ActionY); break;
            case 4: dispatchAction(Action::TabPrev); break;
            case 5: dispatchAction(Action::TabNext); break;
            case 6: dispatchAction(Action::Select); break;
            case 7: dispatchAction(Action::Start); break;
            default: break;
        }
        return;
    }

    // Desktop keyboard bindings (for convenient PC testing at 640x480)
    if (ev.type == SDL_KEYDOWN) {
        switch (ev.key.keysym.sym) {
            case SDLK_UP:     dispatchAction(Action::Up); break;
            case SDLK_DOWN:   dispatchAction(Action::Down); break;
            case SDLK_LEFT:   dispatchAction(Action::Left); break;
            case SDLK_RIGHT:  dispatchAction(Action::Right); break;
            case SDLK_z:
            case SDLK_RETURN: dispatchAction(Action::Confirm); break;
            case SDLK_x:
            case SDLK_ESCAPE:
            case SDLK_BACKSPACE: dispatchAction(Action::Back); break;
            case SDLK_s:      dispatchAction(Action::ActionX); break;
            case SDLK_a:      dispatchAction(Action::ActionY); break;
            case SDLK_q:
            case SDLK_PAGEUP: dispatchAction(Action::TabPrev); break;
            case SDLK_e:
            case SDLK_PAGEDOWN: dispatchAction(Action::TabNext); break;
            case SDLK_1:      dispatchAction(Action::FastDec); break;
            case SDLK_3:      dispatchAction(Action::FastInc); break;
            case SDLK_SPACE:  dispatchAction(Action::Start); break;
            case SDLK_TAB:    dispatchAction(Action::Select); break;
            default: break;
        }
    }
}

void Application::dispatchAction(Action act) {
    switch (overlay_) {
        case OverlayMode::MessageModal:
            if (act == Action::Confirm || act == Action::Back || act == Action::Start) {
                overlay_ = OverlayMode::None;
                rebuildCurrentTabOptions();
            }
            return;
        case OverlayMode::ConfirmQuit:
            if (act == Action::Confirm || act == Action::Start) {
                running_ = false;
            } else if (act == Action::Back) {
                overlay_ = OverlayMode::None;
            }
            return;
        case OverlayMode::ConfirmUninstall:
            handleUninstallAction(act);
            return;
        case OverlayMode::SetupWizard:
            handleSetupAction(act);
            return;
        case OverlayMode::FileBrowser:
            handleBrowserAction(act);
            return;
        case OverlayMode::DirBrowser:
            handleDirBrowserAction(act);
            return;
        case OverlayMode::Generating:
            handleGeneratingAction(act);
            return;
        case OverlayMode::None:
            break;
    }

    if (act == Action::TabPrev || act == Action::TabNext) {
        int t = static_cast<int>(activeTab_);
        int n = static_cast<int>(MainTab::Count);
        t = (t + (act == Action::TabNext ? 1 : -1) + n) % n;
        activeTab_ = static_cast<MainTab>(t);
        listCursor_ = 0;
        listScroll_ = 0;
        if (activeTab_ == MainTab::Staging) refreshStaging();
        if (activeTab_ == MainTab::AppPresets) {
            refreshStaging();
            refreshPresets();
        }
        rebuildCurrentTabOptions();
        return;
    }

    if (act == Action::Select) {
        activeTab_ = MainTab::Staging;
        refreshStaging();
        return;
    }

    if (act == Action::Back) {
        overlay_ = OverlayMode::ConfirmQuit;
        return;
    }

    if (activeTab_ == MainTab::StartGear) {
        handleGearGridAction(act);
    } else if (activeTab_ == MainTab::Staging) {
        handleStagingAction(act);
    } else {
        handleMainTabAction(act);
    }
}

void Application::handleMainTabAction(Action act) {
    if (act == Action::Start) {
        startBatchGeneration();
        return;
    }
    int n = static_cast<int>(tabOptions_.size());
    if (n == 0) return;

    if (act == Action::Up) {
        listCursor_ = (listCursor_ - 1 + n) % n;
    } else if (act == Action::Down) {
        listCursor_ = (listCursor_ + 1) % n;
    } else if (act == Action::Left && tabOptions_[listCursor_].adjust) {
        tabOptions_[listCursor_].adjust(-1);
    } else if (act == Action::Right && tabOptions_[listCursor_].adjust) {
        tabOptions_[listCursor_].adjust(+1);
    } else if (act == Action::FastDec && tabOptions_[listCursor_].adjust) {
        tabOptions_[listCursor_].adjust(-10);
    } else if (act == Action::FastInc && tabOptions_[listCursor_].adjust) {
        tabOptions_[listCursor_].adjust(+10);
    } else if (act == Action::Confirm && tabOptions_[listCursor_].activate) {
        tabOptions_[listCursor_].activate();
    } else if (act == Action::ActionX && activeTab_ == MainTab::AppPresets) {
        // Delete user preset if highlighted
        int pIdx = listCursor_ - presetListStartIdx_;
        if (pIdx >= 0 && pIdx < static_cast<int>(presets_.size()) && !presets_[pIdx].isBuiltIn) {
            std::error_code ec;
            std::filesystem::remove(presets_[pIdx].path, ec);
            refreshPresets();
            rebuildCurrentTabOptions();
        }
    }

    if (listCursor_ < listScroll_) listScroll_ = listCursor_;
    if (listCursor_ >= listScroll_ + kVisibleRows) listScroll_ = listCursor_ - kVisibleRows + 1;
}

void Application::handleGearGridAction(Action act) {
    auto& g = config_.seed.gear;
    if (act == Action::Start) {
        startBatchGeneration();
        return;
    }
    if (act == Action::ActionX) {
        g.reset();
        return;
    }
    if (act == Action::ActionY) {
        // Quick Boots starter toggle
        g.boots = !g.boots;
        return;
    }
    if (act == Action::Up)    gearRow_ = (gearRow_ + 4) % 5;
    if (act == Action::Down)  gearRow_ = (gearRow_ + 1) % 5;
    if (act == Action::Left)  gearCol_ = (gearCol_ + 7) % 8;
    if (act == Action::Right) gearCol_ = (gearCol_ + 1) % 8;

    auto adjustCell = [&](int delta) {
        if (gearRow_ == 4) {
            // Bottom stats bar: cols 0..3 = Hearts, cols 4..7 = Rupees
            if (gearCol_ < 4) g.startHearts = std::clamp(g.startHearts + delta, 3, 20);
            else g.startRupees = std::clamp(g.startRupees + delta * 10, 0, 999);
            return;
        }
        if (gearCol_ == 0) {
            if (gearRow_ == 0) g.armor = (g.armor + 1) % 3;
            else if (gearRow_ == 1) g.shield = (g.shield + 1) % 4;
            else if (gearRow_ == 2) g.bottles[0] = (g.bottles[0] + 1) % 8;
            else if (gearRow_ == 3) g.bottles[2] = (g.bottles[2] + 1) % 8;
        } else if (gearCol_ == 1) {
            if (gearRow_ == 0) g.sword = (g.sword + 1) % 5;
            else if (gearRow_ == 1) g.moonPearl = !g.moonPearl;
            else if (gearRow_ == 2) g.bottles[1] = (g.bottles[1] + 1) % 8;
            else if (gearRow_ == 3) g.bottles[3] = (g.bottles[3] + 1) % 8;
        } else if (gearCol_ >= 2 && gearCol_ <= 6) {
            int ic = gearCol_ - 2;
            int idx = gearRow_ * 5 + ic;
            switch (idx) {
                case 0: g.bow = (g.bow + 1) % 3; break;
                case 1: g.boomerang = (g.boomerang + 1) % 4; break;
                case 2: g.hookshot = !g.hookshot; break;
                case 3: g.mushroom = !g.mushroom; break;
                case 4: g.powder = !g.powder; break;
                case 5: g.fireRod = !g.fireRod; break;
                case 6: g.iceRod = !g.iceRod; break;
                case 7: g.bombos = !g.bombos; break;
                case 8: g.ether = !g.ether; break;
                case 9: g.quake = !g.quake; break;
                case 10: g.lamp = !g.lamp; break;
                case 11: g.hammer = !g.hammer; break;
                case 12: g.flute = (g.flute + 1) % 3; break;
                case 13: g.net = !g.net; break;
                case 14: g.book = !g.book; break;
                case 15: g.somaria = !g.somaria; break;
                case 16: g.byrna = !g.byrna; break;
                case 17: g.cape = !g.cape; break;
                case 18: g.mirror = !g.mirror; break;
                case 19: g.boots = !g.boots; break;
                default: break;
            }
        } else if (gearCol_ == 7) {
            if (gearRow_ == 0) g.gloves = (g.gloves + 1) % 3;
            else if (gearRow_ == 1) g.flippers = !g.flippers;
            else if (gearRow_ == 2) g.shovel = !g.shovel;
            else if (gearRow_ == 3) g.magic = (g.magic + 1) % 3;
        }
    };

    if (act == Action::Confirm) adjustCell(+1);
    else if (act == Action::FastDec) adjustCell(-1);
    else if (act == Action::FastInc) adjustCell(+1);
}

void Application::handleStagingAction(Action act) {
    if (act == Action::Start) {
        runFinalizeStaging();
        return;
    }
    int n = static_cast<int>(stagedList_.size());
    if (n == 0) return;

    if (act == Action::Up) {
        stagingCursor_ = (stagingCursor_ - 1 + n) % n;
    } else if (act == Action::Down) {
        stagingCursor_ = (stagingCursor_ + 1) % n;
    } else if (act == Action::ActionX) {
        StorageManager::deleteStagedRom(stagedList_[stagingCursor_]);
        refreshStaging();
    } else if (act == Action::ActionY) {
        StorageManager::clearStaging(stagingDir());
        refreshStaging();
    } else if (act == Action::Confirm) {
        runFinalizeStaging();
    }

    constexpr int kStageRows = 8;
    if (stagingCursor_ < stagingScroll_) stagingScroll_ = stagingCursor_;
    if (stagingCursor_ >= stagingScroll_ + kStageRows) stagingScroll_ = stagingCursor_ - kStageRows + 1;
}

void Application::openRomFileBrowser() {
    std::error_code ec;
    if (const StorageRoot* r = activeStorageRoot()) {
        browserDir_ = std::filesystem::is_directory(r->romsPath, ec) ? r->romsPath : r->rootPath;
    } else {
        browserDir_ = StorageManager::cardRoot(config_.storageCard);
    }
    browserEntries_ = StorageManager::browseDirectory(browserDir_);
    browserCursor_ = 0;
    browserScroll_ = 0;
    overlay_ = OverlayMode::FileBrowser;
}

void Application::openOutputDirBrowser(OverlayMode returnOverlay) {
    dirBrowserReturnOverlay_ = returnOverlay;
    std::error_code ec;
    std::filesystem::path startDir = outputBaseDir();
    if (!std::filesystem::is_directory(startDir, ec)) {
        if (startDir.has_parent_path() && std::filesystem::is_directory(startDir.parent_path(), ec)) {
            startDir = startDir.parent_path();
        } else if (const StorageRoot* r = activeStorageRoot()) {
            startDir = std::filesystem::is_directory(r->romsPath, ec) ? r->romsPath : r->rootPath;
        } else {
            startDir = StorageManager::cardRoot(config_.storageCard);
        }
    }
    browserDir_ = startDir;
    browserEntries_ = StorageManager::browseDirectoriesOnly(browserDir_);
    browserCursor_ = 0;
    browserScroll_ = 0;
    overlay_ = OverlayMode::DirBrowser;
}

void Application::handleSetupAction(Action act) {
    constexpr int kSetupRows = 5;
    if (act == Action::Up) setupCursor_ = (setupCursor_ + kSetupRows - 1) % kSetupRows;
    else if (act == Action::Down) setupCursor_ = (setupCursor_ + 1) % kSetupRows;
    else if (act == Action::Left || act == Action::Right) {
        if (setupCursor_ == 0) {
            cycleStorageRoot(act == Action::Right ? +1 : -1);
            refreshStaging();
        } else if (setupCursor_ == 3) {
            config_.detailedPatchView = !config_.detailedPatchView;
            saveAppConfig();
        }
    } else if (act == Action::Confirm) {
        if (setupCursor_ == 0) {
            cycleStorageRoot(+1);
            refreshStaging();
        } else if (setupCursor_ == 1) {
            openOutputDirBrowser(OverlayMode::SetupWizard);
        } else if (setupCursor_ == 2) {
            openRomFileBrowser();
        } else if (setupCursor_ == 3) {
            config_.detailedPatchView = !config_.detailedPatchView;
            saveAppConfig();
        } else if (setupCursor_ == 4) {
            auto chk = StorageManager::validateJp10Rom(config_.baseRomPath);
            romValid_ = chk.valid;
            if (romValid_) {
                setupError_.clear();
                setupActualMd5_.clear();
                saveAppConfig();
                refreshStaging();
                overlay_ = OverlayMode::None;
                rebuildCurrentTabOptions();
            } else {
                setupError_ = chk.reason;
                setupActualMd5_ = chk.md5;
            }
        }
    } else if (act == Action::Back) {
        if (romValid_) {
            overlay_ = OverlayMode::None;
        } else {
            running_ = false;
        }
    }
}

void Application::handleBrowserAction(Action act) {
    int n = static_cast<int>(browserEntries_.size());
    if (act == Action::Back) {
        overlay_ = OverlayMode::SetupWizard;
        return;
    }
    if (n == 0) return;

    if (act == Action::Up) browserCursor_ = (browserCursor_ - 1 + n) % n;
    else if (act == Action::Down) browserCursor_ = (browserCursor_ + 1) % n;
    else if (act == Action::Confirm) {
        const auto& e = browserEntries_[browserCursor_];
        if (e.isDirectory) {
            browserDir_ = e.fullPath;
            browserEntries_ = StorageManager::browseDirectory(browserDir_);
            browserCursor_ = 0;
            browserScroll_ = 0;
        } else {
            auto chk = StorageManager::validateJp10Rom(e.fullPath);
            if (chk.valid) {
                config_.baseRomPath = e.fullPath.string();
                romValid_ = true;
                setupError_.clear();
                setupActualMd5_.clear();
                saveAppConfig();
                overlay_ = OverlayMode::SetupWizard;
                setupCursor_ = 4;
            } else {
                setupError_ = e.name + ": " + chk.reason;
                setupActualMd5_ = chk.md5;
                overlay_ = OverlayMode::SetupWizard;
            }
        }
    }

    constexpr int kBrowseRows = 10;
    if (browserCursor_ < browserScroll_) browserScroll_ = browserCursor_;
    if (browserCursor_ >= browserScroll_ + kBrowseRows) browserScroll_ = browserCursor_ - kBrowseRows + 1;
}

void Application::handleDirBrowserAction(Action act) {
    if (act == Action::Back) {
        overlay_ = dirBrowserReturnOverlay_;
        return;
    }
    auto confirmCurrentDir = [this]() {
        config_.outputDir = browserDir_.string();
        saveAppConfig();
        refreshStaging();
        overlay_ = dirBrowserReturnOverlay_;
        if (overlay_ == OverlayMode::None) {
            rebuildCurrentTabOptions();
        }
    };
    if (act == Action::Start) {
        confirmCurrentDir();
        return;
    }

    // Row 0 is "[ SELECT THIS FOLDER ]", rows 1..N are browserEntries_
    int totalRows = 1 + static_cast<int>(browserEntries_.size());
    if (act == Action::Up) browserCursor_ = (browserCursor_ - 1 + totalRows) % totalRows;
    else if (act == Action::Down) browserCursor_ = (browserCursor_ + 1) % totalRows;
    else if (act == Action::Confirm) {
        if (browserCursor_ == 0) {
            confirmCurrentDir();
            return;
        }
        int idx = browserCursor_ - 1;
        if (idx >= 0 && idx < static_cast<int>(browserEntries_.size())) {
            browserDir_ = browserEntries_[idx].fullPath;
            browserEntries_ = StorageManager::browseDirectoriesOnly(browserDir_);
            browserCursor_ = 0;
            browserScroll_ = 0;
        }
    }

    constexpr int kBrowseRows = 10;
    if (browserCursor_ < browserScroll_) browserScroll_ = browserCursor_;
    if (browserCursor_ >= browserScroll_ + kBrowseRows) browserScroll_ = browserCursor_ - kBrowseRows + 1;
}

void Application::handleGeneratingAction(Action act) {
    if (act == Action::ActionY) {
        config_.detailedPatchView = !config_.detailedPatchView;
        saveAppConfig();
        return;
    }

    const auto& st = runner_.status();
    if (config_.detailedPatchView) {
        constexpr int kLogRows = 13;
        int totalLines = static_cast<int>(st.steps.size());
        int maxScroll = std::max(0, totalLines - kLogRows);
        if (act == Action::Up) {
            patchLogAutoScroll_ = false;
            patchLogScroll_ = std::max(0, patchLogScroll_ - 1);
            return;
        }
        if (act == Action::Down) {
            patchLogScroll_ = std::min(maxScroll, patchLogScroll_ + 1);
            if (patchLogScroll_ >= maxScroll) patchLogAutoScroll_ = true;
            return;
        }
        if (act == Action::FastDec) {
            patchLogAutoScroll_ = false;
            patchLogScroll_ = std::max(0, patchLogScroll_ - 6);
            return;
        }
        if (act == Action::FastInc) {
            patchLogScroll_ = std::min(maxScroll, patchLogScroll_ + 6);
            if (patchLogScroll_ >= maxScroll) patchLogAutoScroll_ = true;
            return;
        }
    }

    if (st.running) {
        if (act == Action::Back) {
            runner_.cancel();
            refreshStaging();
        }
    } else {
        if (act == Action::Confirm || act == Action::Back || act == Action::Start) {
            bool goStage = (act == Action::Start && st.succeeded);
            runner_.reset();
            overlay_ = OverlayMode::None;
            refreshStaging();
            if (goStage) {
                activeTab_ = MainTab::Staging;
            }
            rebuildCurrentTabOptions();
        }
    }
}

void Application::handleUninstallAction(Action act) {
    if (act == Action::Back) {
        overlay_ = OverlayMode::None;
        return;
    }
    constexpr int kRows = 3;
    if (act == Action::Up) uninstallCursor_ = (uninstallCursor_ + kRows - 1) % kRows;
    else if (act == Action::Down) uninstallCursor_ = (uninstallCursor_ + 1) % kRows;
    else if ((act == Action::Left || act == Action::Right) && uninstallCursor_ == 0) {
        backupPresetsOnUninstall_ = !backupPresetsOnUninstall_;
    } else if (act == Action::Confirm) {
        if (uninstallCursor_ == 0) {
            backupPresetsOnUninstall_ = !backupPresetsOnUninstall_;
        } else if (uninstallCursor_ == 1) {
            overlay_ = OverlayMode::None;
        } else if (uninstallCursor_ == 2) {
            if (backupPresetsOnUninstall_ && customPresetCount_ > 0) {
                std::error_code ec;
                auto backupDir = outputBaseDir() / "alttpr_presets_backup";
                std::filesystem::create_directories(backupDir, ec);
                if (!ec && std::filesystem::is_directory(userPresetsDir(), ec)) {
                    for (const auto& entry : std::filesystem::directory_iterator(userPresetsDir(), ec)) {
                        if (entry.is_regular_file(ec) && entry.path().extension() == ".json") {
                            std::filesystem::copy_file(
                                entry.path(),
                                backupDir / entry.path().filename(),
                                std::filesystem::copy_options::overwrite_existing,
                                ec);
                        }
                    }
                }
            }
            uninstallRequested_ = true;
            running_ = false;
        }
    }
}

void Application::render() {
    theme_.clearScreen();
    renderHeader();
    renderTabBar();

    if (activeTab_ == MainTab::StartGear) {
        renderGearGrid();
    } else if (activeTab_ == MainTab::Staging) {
        renderStagingTab();
    } else {
        renderOptionList();
    }

    if (overlay_ == OverlayMode::SetupWizard) renderSetupWizard();
    else if (overlay_ == OverlayMode::FileBrowser) renderFileBrowser();
    else if (overlay_ == OverlayMode::DirBrowser) renderDirBrowser();
    else if (overlay_ == OverlayMode::Generating) renderGeneratingOverlay();
    else if (overlay_ == OverlayMode::MessageModal) renderMessageModal();
    else if (overlay_ == OverlayMode::ConfirmQuit) renderConfirmQuit();
    else if (overlay_ == OverlayMode::ConfirmUninstall) renderConfirmUninstall();

    SDL_RenderPresent(renderer_);
}

void Application::renderHeader() {
    theme_.drawSnesBox(6, 4, 628, 30, true, ThemeColors::kPanelDark);
    theme_.drawTriforce(22, 19, 14);
    std::string title = (platform_ == "portmaster")
        ? ("ALTTPR PORTABLE - PM v" + versionStr_)
        : ("ALTTPR PORTABLE v" + versionStr_);
    theme_.drawText(title, 36, 10, theme_.fontTitle(), ThemeColors::kTextGold);

    std::string rootTag = "[ROMS]";
    if (const StorageRoot* r = activeStorageRoot()) {
        if (r->id == "sd1") rootTag = "[SD1]";
        else if (r->id == "sd2") rootTag = "[SD2]";
        else if (r->id == "roms2") rootTag = "[SD2]";
        else if (r->id == "roms") rootTag = "[SD1]";
        else if (r->id == "portmaster") rootTag = "[PM]";
        else rootTag = "[" + r->id.substr(0, 4) + "]";
    }
    theme_.drawText(rootTag, 342, 11, theme_.fontSmall(), ThemeColors::kCyanAccent);

    std::string stageTag = "Staged: " + std::to_string(stagedList_.size());
    theme_.drawText(stageTag, 396, 11, theme_.fontSmall(),
                    stagedList_.empty() ? ThemeColors::kTextMuted : ThemeColors::kTextGold);

    theme_.drawTextRight(
        romValid_ ? "JP 1.0 ROM: OK" : "JP 1.0 ROM: MISSING",
        622, 11, theme_.fontSmall(),
        romValid_ ? ThemeColors::kGreenOn : ThemeColors::kRedAlert);
}

void Application::renderTabBar() {
    static constexpr const char* kTabLabels[] = {
        "GEN", "ROM", "SET", "LOGIC", "GEAR", "POOL", "STAGE", "APP"
    };
    int count = static_cast<int>(MainTab::Count);
    int totalW = 628;
    int startX = 6;
    int y = 38;
    int h = 26;
    int tabW = totalW / count;

    for (int i = 0; i < count; ++i) {
        int x = startX + i * tabW;
        int w = (i == count - 1) ? (startX + totalW - x) : (tabW - 2);
        bool active = (i == static_cast<int>(activeTab_));
        theme_.drawSnesBox(x, y, w, h, active, active ? ThemeColors::kRowHighlight : ThemeColors::kPanelDark);

        std::string label = kTabLabels[i];
        if (i == static_cast<int>(MainTab::Staging) && !stagedList_.empty()) {
            label += "(" + std::to_string(stagedList_.size()) + ")";
        }
        theme_.drawTextCentered(
            label, x + w / 2, y + 6, theme_.fontSmall(),
            active ? ThemeColors::kTextGold : ThemeColors::kTextMuted);
    }
}

void Application::renderOptionList() {
    theme_.drawSnesBox(6, 68, 628, 306, true, ThemeColors::kPanelFill);

    int n = static_cast<int>(tabOptions_.size());
    int end = std::min(n, listScroll_ + kVisibleRows);
    for (int i = listScroll_; i < end; ++i) {
        int rowIdx = i - listScroll_;
        int y = kListTopY + rowIdx * kRowH;
        bool sel = (i == listCursor_);
        const auto& opt = tabOptions_[i];

        if (sel) {
            theme_.drawRect(14, y, 612, kRowH - 2, ThemeColors::kRowHighlight);
            theme_.drawOutline(14, y, 612, kRowH - 2, ThemeColors::kBorderGold);
            theme_.drawRightArrow(20, y + 7, 9, ThemeColors::kBorderGold);
        }

        if (opt.isAction) {
            theme_.drawTextCentered(
                opt.label, 320, y + 4, theme_.fontTitle(),
                sel ? ThemeColors::kTextGold : ThemeColors::kGreenOn);
        } else {
            theme_.drawTextClipped(
                opt.label, 36, y + 4, 330, theme_.fontBody(),
                sel ? ThemeColors::kTextGold : ThemeColors::kTextMain);

            if (opt.isToggle && opt.getBool) {
                theme_.drawToggleBadge(614, y + 3, opt.getBool());
            } else if (opt.getValue) {
                std::string val = "< " + opt.getValue() + " >";
                theme_.drawTextRight(
                    val, 614, y + 4, theme_.fontBody(),
                    sel ? ThemeColors::kCyanAccent : ThemeColors::kTextMain);
            }
        }
    }

    // Scroll indicator
    if (n > kVisibleRows) {
        int barH = std::max(20, (290 * kVisibleRows) / n);
        int barY = 74 + ((290 - barH) * listScroll_) / std::max(1, n - kVisibleRows);
        theme_.drawRect(628 - 4, barY, 4, barH, ThemeColors::kBorderGold);
    }

    std::string help;
    if (listCursor_ >= 0 && listCursor_ < n) {
        const auto& cur = tabOptions_[listCursor_];
        help = cur.getHelp ? cur.getHelp() : cur.help;
    }
    std::string ctrl = "[D-Pad] Move  [</>] Change  [A] Toggle  [L1/R1] Tab  [START] Add Batch  [B] Quit";
    if (activeTab_ == MainTab::AppPresets) {
        ctrl = "[D-Pad] Move  [A] Load/Toggle  [X] Delete User Preset  [L1/R1] Tab  [B] Quit";
    }
    renderFooter(help, ctrl);
}

void Application::renderGearGrid() {
    theme_.drawSnesBox(6, 68, 628, 306, true, ThemeColors::kPanelFill);
    const auto& g = config_.seed.gear;

    theme_.drawText("EQUIPMENT & BOTTLES", 20, 74, theme_.fontSmall(), ThemeColors::kTextGold);
    theme_.drawText("ITEMS (CLASSIC ALTTP GRID)", 188, 74, theme_.fontSmall(), ThemeColors::kTextGold);
    theme_.drawText("UPGRADES", 536, 74, theme_.fontSmall(), ThemeColors::kTextGold);

    auto drawCell = [&](int r, int c, int x, int y, int w, int h,
                        const std::string& label, const std::string& sub, bool active) {
        bool sel = (gearRow_ == r && gearCol_ == c);
        SDL_Color bg = active ? SDL_Color{28, 108, 66, 255} : ThemeColors::kPanelDark;
        if (sel) bg = active ? SDL_Color{44, 148, 88, 255} : ThemeColors::kRowHighlight;
        theme_.drawRect(x, y, w, h, bg);
        theme_.drawOutline(x, y, w, h, sel ? ThemeColors::kBorderGold : (active ? ThemeColors::kGreenOn : ThemeColors::kBorderDim));
        if (sel) theme_.drawOutline(x + 1, y + 1, w - 2, h - 2, ThemeColors::kBorderCream);
        theme_.drawTextCentered(label, x + w / 2, y + 6, theme_.fontSmall(),
                                active ? ThemeColors::kTextGold : ThemeColors::kTextMain);
        if (!sub.empty()) {
            theme_.drawTextCentered(sub, x + w / 2, y + 24, theme_.fontSmall(),
                                    active ? ThemeColors::kCyanAccent : ThemeColors::kTextMuted);
        }
    };

    const char* armors[] = {"Green", "Blue", "Red"};
    const char* swords[] = {"None", "L1", "L2", "L3", "L4"};
    const char* shields[] = {"None", "L1", "L2", "Mirr"};
    const char* bows[] = {"OFF", "Bow", "Silvr"};
    const char* booms[] = {"OFF", "Blue", "Red", "Both"};
    const char* flutes[] = {"OFF", "Inact", "Activ"};
    const char* gloves[] = {"None", "Power", "Titan"};
    const char* magics[] = {"1/1", "1/2", "1/4"};

    int topY = 94;
    int cellH = 48;
    int gap = 5;

    // Cols 0..1: Equipment & Bottles
    drawCell(0, 0, 18, topY + 0 * (cellH + gap), 74, cellH, "Mail", armors[g.armor], g.armor > 0);
    drawCell(0, 1, 96, topY + 0 * (cellH + gap), 74, cellH, "Sword", swords[g.sword], g.sword > 0);
    drawCell(1, 0, 18, topY + 1 * (cellH + gap), 74, cellH, "Shield", shields[g.shield], g.shield > 0);
    drawCell(1, 1, 96, topY + 1 * (cellH + gap), 74, cellH, "Pearl", g.moonPearl ? "ON" : "OFF", g.moonPearl);
    drawCell(2, 0, 18, topY + 2 * (cellH + gap), 74, cellH, "Bot 1", bottleShort(g.bottles[0]), g.bottles[0] > 0);
    drawCell(2, 1, 96, topY + 2 * (cellH + gap), 74, cellH, "Bot 2", bottleShort(g.bottles[1]), g.bottles[1] > 0);
    drawCell(3, 0, 18, topY + 3 * (cellH + gap), 74, cellH, "Bot 3", bottleShort(g.bottles[2]), g.bottles[2] > 0);
    drawCell(3, 1, 96, topY + 3 * (cellH + gap), 74, cellH, "Bot 4", bottleShort(g.bottles[3]), g.bottles[3] > 0);

    // Cols 2..6: 5x4 Classic SNES Item Grid
    struct ItemSlot { const char* name; std::string state; bool on; };
    ItemSlot grid[20] = {
        {"Bow", bows[g.bow], g.bow > 0},
        {"Boom", booms[g.boomerang], g.boomerang > 0},
        {"Hook", g.hookshot ? "ON" : "OFF", g.hookshot},
        {"Mush", g.mushroom ? "ON" : "OFF", g.mushroom},
        {"Pwdr", g.powder ? "ON" : "OFF", g.powder},
        {"FRod", g.fireRod ? "ON" : "OFF", g.fireRod},
        {"IRod", g.iceRod ? "ON" : "OFF", g.iceRod},
        {"Bmbs", g.bombos ? "ON" : "OFF", g.bombos},
        {"Ethr", g.ether ? "ON" : "OFF", g.ether},
        {"Quak", g.quake ? "ON" : "OFF", g.quake},
        {"Lamp", g.lamp ? "ON" : "OFF", g.lamp},
        {"Hamr", g.hammer ? "ON" : "OFF", g.hammer},
        {"Flut", flutes[g.flute], g.flute > 0},
        {"Net", g.net ? "ON" : "OFF", g.net},
        {"Book", g.book ? "ON" : "OFF", g.book},
        {"Soma", g.somaria ? "ON" : "OFF", g.somaria},
        {"Byrn", g.byrna ? "ON" : "OFF", g.byrna},
        {"Cape", g.cape ? "ON" : "OFF", g.cape},
        {"Mirr", g.mirror ? "ON" : "OFF", g.mirror},
        {"BOOTS", g.boots ? "ON" : "OFF", g.boots},
    };
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 5; ++c) {
            int idx = r * 5 + c;
            drawCell(r, c + 2, 184 + c * 68, topY + r * (cellH + gap), 64, cellH,
                     grid[idx].name, grid[idx].state, grid[idx].on);
        }
    }

    // Col 7: Upgrades
    drawCell(0, 7, 534, topY + 0 * (cellH + gap), 88, cellH, "Gloves", gloves[g.gloves], g.gloves > 0);
    drawCell(1, 7, 534, topY + 1 * (cellH + gap), 88, cellH, "Flippers", g.flippers ? "ON" : "OFF", g.flippers);
    drawCell(2, 7, 534, topY + 2 * (cellH + gap), 88, cellH, "Shovel", g.shovel ? "ON" : "OFF", g.shovel);
    drawCell(3, 7, 534, topY + 3 * (cellH + gap), 88, cellH, "Magic", magics[g.magic], g.magic > 0);

    // Row 4: Starting Hearts & Rupees bar
    int barY = topY + 4 * (cellH + gap) + 4;
    bool selHearts = (gearRow_ == 4 && gearCol_ < 4);
    bool selRupees = (gearRow_ == 4 && gearCol_ >= 4);

    theme_.drawRect(18, barY, 294, 48, selHearts ? ThemeColors::kRowHighlight : ThemeColors::kPanelDark);
    theme_.drawOutline(18, barY, 294, 48, selHearts ? ThemeColors::kBorderGold : ThemeColors::kBorderDim);
    theme_.drawHeart(36, barY + 22);
    theme_.drawText("Starting Hearts: < " + std::to_string(g.startHearts) + " >",
                    52, barY + 15, theme_.fontBody(), selHearts ? ThemeColors::kTextGold : ThemeColors::kTextMain);

    theme_.drawRect(326, barY, 296, 48, selRupees ? ThemeColors::kRowHighlight : ThemeColors::kPanelDark);
    theme_.drawOutline(326, barY, 296, 48, selRupees ? ThemeColors::kBorderGold : ThemeColors::kBorderDim);
    theme_.drawText("Starting Rupees: < " + std::to_string(g.startRupees) + " >",
                    344, barY + 15, theme_.fontBody(), selRupees ? ThemeColors::kTextGold : ThemeColors::kTextMain);

    std::string help = "Press A to toggle/cycle starting gear. Press Y to quick-toggle Pegasus Boots, X to clear all.";
    if (gearRow_ == 2 && gearCol_ == 0) help = std::string("Bottle 1: ") + bottleLong(g.bottles[0]);
    else if (gearRow_ == 2 && gearCol_ == 1) help = std::string("Bottle 2: ") + bottleLong(g.bottles[1]);
    else if (gearRow_ == 3 && gearCol_ == 0) help = std::string("Bottle 3: ") + bottleLong(g.bottles[2]);
    else if (gearRow_ == 3 && gearCol_ == 1) help = std::string("Bottle 4: ") + bottleLong(g.bottles[3]);
    else if (gearRow_ == 4) help = "Press A / L2 / R2 to adjust Starting Hearts or Starting Rupees.";

    renderFooter(help, "[D-Pad] Move  [A] Toggle/Cycle  [Y] Boots  [X] Clear All  [START] Stage Batch");
}

void Application::renderStagingTab() {
    theme_.drawSnesBox(6, 68, 628, 306, true, ThemeColors::kPanelFill);

    std::string destStr = "Destination: " + (outputBaseDir() / nextBatchName_).string() + "/";
    theme_.drawText("STAGED SET READY TO FINALIZE", 20, 76, theme_.fontTitle(), ThemeColors::kTextGold);
    theme_.drawTextClipped(destStr, 20, 96, 600, theme_.fontSmall(), ThemeColors::kCyanAccent);
    theme_.drawRect(18, 114, 604, 2, ThemeColors::kBorderDim);

    if (stagedList_.empty()) {
        theme_.drawTextCentered("No ROMs staged yet.", 320, 195, theme_.fontTitle(), ThemeColors::kTextMuted);
        theme_.drawTextCentered("Go to GEN tab and press START to generate a batch into staging.",
                                320, 222, theme_.fontSmall(), ThemeColors::kTextMuted);
        theme_.drawTextCentered("You can mix multiple settings in one staging set before finalizing!",
                                320, 244, theme_.fontSmall(), ThemeColors::kTextGold);
    } else {
        constexpr int kStageRows = 8;
        int n = static_cast<int>(stagedList_.size());
        int end = std::min(n, stagingScroll_ + kStageRows);
        for (int i = stagingScroll_; i < end; ++i) {
            int row = i - stagingScroll_;
            int y = 122 + row * 26;
            bool sel = (i == stagingCursor_);
            if (sel) {
                theme_.drawRect(16, y, 608, 24, ThemeColors::kRowHighlight);
                theme_.drawOutline(16, y, 608, 24, ThemeColors::kBorderGold);
                theme_.drawRightArrow(22, y + 7, 8, ThemeColors::kBorderGold);
            }
            std::string numPfx = std::to_string(i + 1) + "_";
            theme_.drawTextClipped(numPfx + stagedList_[i].filename, 36, y + 4, 510, theme_.fontMono(),
                                   sel ? ThemeColors::kTextGold : ThemeColors::kTextMain);
            theme_.drawTextRight(stagedList_[i].hasSpoiler ? "[+.txt]" : "[no txt]", 614, y + 5, theme_.fontSmall(),
                                 stagedList_[i].hasSpoiler ? ThemeColors::kGreenOn : ThemeColors::kTextMuted);
        }

        // Finalize CTA bar
        theme_.drawSnesBox(110, 336, 420, 30, true, SDL_Color{28, 108, 66, 255});
        theme_.drawTextCentered(
            "FINALIZE " + std::to_string(n) + " ROM(s) -> " + nextBatchName_ + "/  (A or START)",
            320, 343, theme_.fontTitle(), ThemeColors::kTextGold);
    }

    renderFooter(
        "Finalizing moves & numbers staged .sfc files (1_, 2_, 3_...) and keeps .txt spoilers unnumbered.",
        "[D-Pad] Browse  [A/START] Finalize Set  [X] Delete Item  [Y] Clear All  [L1/R1] Tab");
}

void Application::renderFooter(const std::string& helpText, const std::string& controlsText) {
    // Contextual help box
    theme_.drawSnesBox(6, 378, 628, 48, false, ThemeColors::kPanelDark);
    theme_.drawTextClipped(helpText, 18, 394, 604, theme_.fontSmall(), ThemeColors::kTextMain);

    // Controller hint bar
    theme_.drawSnesBox(6, 430, 628, 44, true, ThemeColors::kPanelDark);
    theme_.drawTextCentered(controlsText, 320, 445, theme_.fontSmall(), ThemeColors::kTextGold);
}

void Application::renderSetupWizard() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 180});
    theme_.drawSnesBox(44, 24, 552, 432, true, ThemeColors::kPanelFill);

    theme_.drawTriforce(70, 44, 16);
    theme_.drawText("FIRST-TIME / BASE ROM SETUP", 90, 35, theme_.fontTitle(), ThemeColors::kTextGold);
    theme_.drawText("Expected JP 1.0 MD5: " + std::string(StorageManager::kJp10Md5),
                    64, 60, theme_.fontMono(), ThemeColors::kCyanAccent);

    auto drawRow = [&](int idx, int y, const std::string& label, const std::string& val, SDL_Color valCol) {
        bool sel = (setupCursor_ == idx);
        if (sel) {
            theme_.drawRect(60, y, 520, 28, ThemeColors::kRowHighlight);
            theme_.drawOutline(60, y, 520, 28, ThemeColors::kBorderGold);
            theme_.drawRightArrow(68, y + 8, 9, ThemeColors::kBorderGold);
        }
        theme_.drawText(label, 86, y + 5, theme_.fontBody(), sel ? ThemeColors::kTextGold : ThemeColors::kTextMain);
        theme_.drawTextRight(val, 570, y + 5, theme_.fontBody(), valCol);
    };

    std::string rootLabel = activeStorageRoot() ? ("< " + activeStorageRoot()->label + " >") : config_.storageCard;
    drawRow(0, 84, "Storage Root", rootLabel, ThemeColors::kCyanAccent);
    drawRow(1, 116, "Output Folder", "[ BROWSE FOLDER (A) ]", ThemeColors::kTextGold);
    drawRow(2, 148, "Base JP 1.0 ROM (.sfc)", "[ BROWSE FILES (A) ]", ThemeColors::kTextGold);
    drawRow(3, 180, "Live Patch Output",
            config_.detailedPatchView ? "< Detailed (Morphe) >" : "< Compact >",
            ThemeColors::kCyanAccent);

    std::string romText = config_.baseRomPath.empty() ? "No ROM selected yet" : config_.baseRomPath;
    theme_.drawTextClipped("ROM: " + romText, 66, 216, 508, theme_.fontSmall(),
                           romValid_ ? ThemeColors::kGreenOn : ThemeColors::kTextMuted);

    theme_.drawTextClipped("Out: " + outputBaseDir().string() + "/batch##",
                           66, 234, 508, theme_.fontSmall(), ThemeColors::kCyanAccent);

    if (!setupError_.empty()) {
        theme_.drawTextClipped("Error: " + setupError_, 66, 256, 508, theme_.fontSmall(), ThemeColors::kRedAlert);
        if (!setupActualMd5_.empty()) {
            theme_.drawTextClipped("Got MD5: " + setupActualMd5_, 66, 274, 508, theme_.fontMono(), ThemeColors::kTextMuted);
        }
    } else if (romValid_) {
        theme_.drawText("MD5 Verified! Ready to generate offline ALTTPR ROMs.",
                        66, 260, theme_.fontSmall(), ThemeColors::kGreenOn);
    } else {
        theme_.drawText("Requires unheadered Japanese v1.0 ALttP ROM (1,048,576 bytes).",
                        66, 260, theme_.fontSmall(), ThemeColors::kTextMuted);
    }

    drawRow(4, 304, "[ SAVE & CONTINUE ]", romValid_ ? "READY" : "NEED ROM",
            romValid_ ? ThemeColors::kGreenOn : ThemeColors::kRedAlert);

    theme_.drawTextCentered("[D-Pad] Move  [</>] Change  [A] Select  [B] Cancel/Exit",
                            320, 424, theme_.fontSmall(), ThemeColors::kTextGold);
}

void Application::renderFileBrowser() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 190});
    theme_.drawSnesBox(32, 32, 576, 416, true, ThemeColors::kPanelFill);

    theme_.drawText("SELECT UNHEADERED JP v1.0 ALttP ROM (.sfc)", 50, 42, theme_.fontTitle(), ThemeColors::kTextGold);
    theme_.drawText("Expected MD5: " + std::string(StorageManager::kJp10Md5),
                    50, 62, theme_.fontMono(), ThemeColors::kTextMain);
    theme_.drawTextClipped(browserDir_.string(), 50, 80, 540, theme_.fontMono(), ThemeColors::kCyanAccent);
    theme_.drawRect(44, 98, 552, 2, ThemeColors::kBorderDim);

    constexpr int kBrowseRows = 10;
    int n = static_cast<int>(browserEntries_.size());
    int end = std::min(n, browserScroll_ + kBrowseRows);
    for (int i = browserScroll_; i < end; ++i) {
        int row = i - browserScroll_;
        int y = 106 + row * 28;
        bool sel = (i == browserCursor_);
        if (sel) {
            theme_.drawRect(44, y, 552, 25, ThemeColors::kRowHighlight);
            theme_.drawOutline(44, y, 552, 25, ThemeColors::kBorderGold);
            theme_.drawRightArrow(50, y + 7, 9, ThemeColors::kBorderGold);
        }
        const auto& e = browserEntries_[i];
        SDL_Color col = e.isDirectory ? ThemeColors::kTextGold : ThemeColors::kTextMain;
        theme_.drawTextClipped(e.name, 66, y + 4, 520, theme_.fontMono(), col);
    }

    theme_.drawTextCentered("[D-Pad] Browse   [A] Open / Verify ROM   [B] Back to Setup",
                            320, 418, theme_.fontSmall(), ThemeColors::kTextGold);
}

void Application::renderDirBrowser() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 190});
    theme_.drawSnesBox(32, 32, 576, 416, true, ThemeColors::kPanelFill);

    theme_.drawText("SELECT OUTPUT FOLDER (FOR batch## FOLDERS)", 50, 44, theme_.fontTitle(), ThemeColors::kTextGold);
    theme_.drawTextClipped(browserDir_.string(), 50, 68, 540, theme_.fontMono(), ThemeColors::kCyanAccent);
    theme_.drawRect(44, 88, 552, 2, ThemeColors::kBorderDim);

    constexpr int kBrowseRows = 10;
    int totalRows = 1 + static_cast<int>(browserEntries_.size());
    int end = std::min(totalRows, browserScroll_ + kBrowseRows);
    for (int i = browserScroll_; i < end; ++i) {
        int row = i - browserScroll_;
        int y = 98 + row * 28;
        bool sel = (i == browserCursor_);
        if (sel) {
            theme_.drawRect(44, y, 552, 25, ThemeColors::kRowHighlight);
            theme_.drawOutline(44, y, 552, 25, ThemeColors::kBorderGold);
            theme_.drawRightArrow(50, y + 7, 9, ThemeColors::kBorderGold);
        }
        if (i == 0) {
            theme_.drawTextClipped("[ SELECT THIS FOLDER ]  ->  " + browserDir_.filename().string() + "/",
                                   66, y + 4, 520, theme_.fontMono(), ThemeColors::kGreenOn);
        } else {
            const auto& e = browserEntries_[i - 1];
            theme_.drawTextClipped(e.name, 66, y + 4, 520, theme_.fontMono(), ThemeColors::kTextGold);
        }
    }

    theme_.drawTextCentered("[D-Pad] Browse   [A] Open / Select   [START] Use Current   [B] Cancel",
                            320, 418, theme_.fontSmall(), ThemeColors::kTextGold);
}

void Application::renderGeneratingOverlay() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 195});
    const auto& st = runner_.status();

    auto formatSec = [](int ms) -> std::string {
        char buf[32];
        if (ms < 1000) {
            std::snprintf(buf, sizeof(buf), "%dms", std::max(0, ms));
        } else {
            std::snprintf(buf, sizeof(buf), "%.1fs", ms / 1000.0);
        }
        return std::string(buf);
    };

    int elapsedMs = st.totalElapsedMs;
    if (st.running) {
        auto now = std::chrono::steady_clock::now();
        elapsedMs = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(now - st.startedAt).count());
    }

    if (config_.detailedPatchView) {
        // Morphe-style live patch checklist + telemetry overlay
        theme_.drawSnesBox(20, 18, 600, 444, true, ThemeColors::kPanelFill);

        // Header line
        if (st.running) {
            theme_.drawTriforce(44, 38, 16);
            theme_.drawText("PATCHING RANDOMIZED ROMS...", 62, 29, theme_.fontTitle(), ThemeColors::kTextGold);
            std::string seedTxt = "Seed " + std::to_string(std::max(1, st.current)) + "/" + std::to_string(st.total);
            theme_.drawTextRight(seedTxt, 602, 31, theme_.fontBody(), ThemeColors::kCyanAccent);
        } else if (st.succeeded) {
            theme_.drawTriforce(44, 38, 16, ThemeColors::kGreenOn);
            theme_.drawText("ALL DONE!  (" + std::to_string(st.completedSeeds) + " ROM(s) ADDED)",
                            62, 29, theme_.fontTitle(), ThemeColors::kGreenOn);
            theme_.drawTextRight("Total Staged: " + std::to_string(stagedList_.size()),
                                 602, 31, theme_.fontSmall(), ThemeColors::kTextGold);
        } else {
            theme_.drawText(st.cancelled ? "GENERATION CANCELLED" : "GENERATION ERROR",
                            36, 29, theme_.fontTitle(), ThemeColors::kRedAlert);
            theme_.drawTextRight("Seed " + std::to_string(st.current) + "/" + std::to_string(st.total),
                                 602, 31, theme_.fontSmall(), ThemeColors::kTextMuted);
        }

        // Progress bar + percentage
        theme_.drawProgressBar(34, 54, 514, 18, st.pct);
        theme_.drawTextRight(std::to_string(st.pct) + "%", 602, 56, theme_.fontSmall(), ThemeColors::kCyanAccent);

        // Live telemetry line (elapsed time + PHP RAM / peak RAM)
        char statBuf[128];
        if (st.peakMemMb > 0.0) {
            std::snprintf(statBuf, sizeof(statBuf), "PHP RAM: %.1f MB  |  Peak: %.1f MB", st.memMb, st.peakMemMb);
        } else {
            std::snprintf(statBuf, sizeof(statBuf), "PHP RAM: --");
        }
        theme_.drawText("Elapsed: " + formatSec(elapsedMs), 36, 78, theme_.fontSmall(), ThemeColors::kTextMain);
        theme_.drawTextRight(statBuf, 602, 78, theme_.fontSmall(), ThemeColors::kTextMuted);

        // Scrollable live patch checklist panel
        theme_.drawSnesBox(32, 98, 576, 300, false, ThemeColors::kPanelDark);

        constexpr int kLogRows = 13;
        constexpr int kLogRowH = 22;
        int totalLines = static_cast<int>(st.steps.size());
        int maxScroll = std::max(0, totalLines - kLogRows);
        if (patchLogAutoScroll_) {
            patchLogScroll_ = maxScroll;
        } else {
            patchLogScroll_ = std::clamp(patchLogScroll_, 0, maxScroll);
        }

        int end = std::min(totalLines, patchLogScroll_ + kLogRows);
        for (int i = patchLogScroll_; i < end; ++i) {
            int row = i - patchLogScroll_;
            int y = 105 + row * kLogRowH;
            const auto& step = st.steps[i];

            std::string badge = "[..]";
            SDL_Color badgeCol = ThemeColors::kTextGold;
            SDL_Color textCol = ThemeColors::kTextMain;
            if (step.status == "ok") {
                badge = "[OK]";
                badgeCol = ThemeColors::kGreenOn;
            } else if (step.status == "error") {
                badge = "[ERR]";
                badgeCol = ThemeColors::kRedAlert;
                textCol = ThemeColors::kRedAlert;
            } else {
                // Highlight currently running step subtly
                theme_.drawRect(37, y - 1, 560, kLogRowH - 1, ThemeColors::kRowHighlight);
                textCol = ThemeColors::kCyanAccent;
            }

            theme_.drawText(badge, 42, y + 3, theme_.fontMono(), badgeCol);
            int maxLabelW = (step.elapsedMs >= 0) ? 444 : 504;
            theme_.drawTextClipped(step.label, 86, y + 3, maxLabelW, theme_.fontMono(), textCol);
            if (step.elapsedMs >= 0) {
                theme_.drawTextRight(formatSec(step.elapsedMs), 594, y + 3, theme_.fontMono(), ThemeColors::kTextMuted);
            }
        }

        // Scrollbar for patch log
        if (totalLines > kLogRows) {
            int barH = std::max(20, (286 * kLogRows) / totalLines);
            int barY = 104 + ((286 - barH) * patchLogScroll_) / std::max(1, maxScroll);
            theme_.drawRect(600, barY, 4, barH, ThemeColors::kBorderGold);
        }

        // Bottom status / controls bar
        if (st.running) {
            theme_.drawTextCentered("[D-Pad] Scroll   [Y] Compact View   [B] Cancel",
                                    320, 412, theme_.fontSmall(), ThemeColors::kTextGold);
            theme_.drawTextCentered("Spoiler-safe live log (no item locations or bosses shown)",
                                    320, 434, theme_.fontSmall(), ThemeColors::kTextMuted);
        } else if (st.succeeded) {
            theme_.drawTextCentered("[D-Pad] Scroll   [Y] Compact   [A] Add More   [START] Go to Staging",
                                    320, 412, theme_.fontSmall(), ThemeColors::kTextGold);
            theme_.drawTextCentered("Completed in " + formatSec(elapsedMs) +
                                        "  |  " + std::to_string(totalLines) + " steps logged",
                                    320, 434, theme_.fontSmall(), ThemeColors::kGreenOn);
        } else {
            theme_.drawTextClipped(st.cancelled ? "Cancelled by user." : st.error,
                                   36, 408, 568, theme_.fontSmall(), ThemeColors::kRedAlert);
            theme_.drawTextCentered("[D-Pad] Scroll   [Y] Compact   [A/B] Close",
                                    320, 434, theme_.fontSmall(), ThemeColors::kTextGold);
        }
        return;
    }

    // Compact progress view
    theme_.drawSnesBox(56, 92, 528, 286, true, ThemeColors::kPanelFill);

    if (st.running) {
        theme_.drawTriforce(320, 128, 22);
        theme_.drawTextCentered("GENERATING RANDOMIZED ROMS...", 320, 152, theme_.fontTitle(), ThemeColors::kTextGold);
        std::string info = "Seed " + std::to_string(std::max(1, st.current)) + " of " +
                           std::to_string(st.total) + "  (" + st.stage + ")  |  " + formatSec(elapsedMs);
        theme_.drawTextCentered(info, 320, 184, theme_.fontBody(), ThemeColors::kTextMain);
        theme_.drawProgressBar(96, 214, 448, 28, st.pct);
        theme_.drawTextCentered(std::to_string(st.pct) + "%", 320, 248, theme_.fontSmall(), ThemeColors::kCyanAccent);

        if (!st.lastRomFile.empty()) {
            theme_.drawTextClipped("Last: " + st.lastRomFile, 80, 284, 480, theme_.fontMono(), ThemeColors::kGreenOn);
        }
        theme_.drawTextCentered("[Y] Detailed Patch Log   [B] Cancel", 320, 342, theme_.fontSmall(), ThemeColors::kTextGold);
    } else if (st.succeeded) {
        theme_.drawTriforce(320, 122, 22, ThemeColors::kGreenOn);
        theme_.drawTextCentered("BATCH ADDED TO STAGING!", 320, 146, theme_.fontTitle(), ThemeColors::kGreenOn);
        theme_.drawTextCentered(
            "Generated " + std::to_string(st.completedSeeds) + " ROM(s) in " + formatSec(elapsedMs) +
                "  |  Total Staged: " + std::to_string(stagedList_.size()),
            320, 178, theme_.fontBody(), ThemeColors::kTextMain);
        if (!st.lastRomFile.empty()) {
            theme_.drawTextClipped(st.lastRomFile, 80, 212, 480, theme_.fontMono(), ThemeColors::kCyanAccent);
        }
        if (!st.lastIcons.empty()) {
            std::string icons = "[ ";
            for (std::size_t i = 0; i < st.lastIcons.size(); ++i) {
                if (i > 0) icons += " | ";
                icons += st.lastIcons[i];
            }
            icons += " ]";
            theme_.drawTextCentered(icons, 320, 242, theme_.fontSmall(), ThemeColors::kTextGold);
        }
        theme_.drawTextCentered("[Y] View Patch Log   [A] Add More   [START] Go to Staging",
                                320, 332, theme_.fontSmall(), ThemeColors::kTextGold);
    } else {
        theme_.drawTextCentered(st.cancelled ? "GENERATION CANCELLED" : "GENERATION ERROR",
                                320, 130, theme_.fontTitle(), ThemeColors::kRedAlert);
        theme_.drawTextClipped(st.cancelled ? "Cancelled by user." : st.error,
                               80, 184, 480, theme_.fontBody(), ThemeColors::kTextMain);
        theme_.drawTextCentered("[Y] View Patch Log   [A/B] Continue", 320, 332, theme_.fontSmall(), ThemeColors::kTextGold);
    }
}

void Application::renderMessageModal() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 180});
    theme_.drawSnesBox(64, 130, 512, 210, true, ThemeColors::kPanelFill);

    theme_.drawTextCentered(modalTitle_, 320, 152, theme_.fontTitle(),
                            modalIsError_ ? ThemeColors::kRedAlert : ThemeColors::kTextGold);

    std::istringstream iss(modalBody_);
    std::string line;
    int y = 192;
    while (std::getline(iss, line) && y < 290) {
        theme_.drawTextClipped(line, 84, y, 472, theme_.fontSmall(), ThemeColors::kTextMain);
        y += 22;
    }

    theme_.drawTextCentered("Press [A] to Continue", 320, 306, theme_.fontSmall(), ThemeColors::kTextGold);
}

void Application::renderConfirmQuit() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 180});
    theme_.drawSnesBox(100, 150, 440, 170, true, ThemeColors::kPanelFill);

    theme_.drawTextCentered("EXIT ALTTPR PORTABLE?", 320, 176, theme_.fontTitle(), ThemeColors::kTextGold);
    if (!stagedList_.empty()) {
        theme_.drawTextCentered(
            std::to_string(stagedList_.size()) + " staged ROM(s) will remain saved for next launch.",
            320, 214, theme_.fontSmall(), ThemeColors::kCyanAccent);
    } else {
        theme_.drawTextCentered("Your current settings will be saved automatically.",
                                320, 214, theme_.fontSmall(), ThemeColors::kTextMain);
    }
    theme_.drawTextCentered("[A] Exit App      [B] Stay", 320, 276, theme_.fontBody(), ThemeColors::kTextGold);
}

void Application::renderConfirmUninstall() {
    theme_.drawRect(0, 0, 640, 480, SDL_Color{0, 0, 0, 195});
    theme_.drawSnesBox(52, 70, 536, 340, true, ThemeColors::kPanelFill);

    theme_.drawTextCentered("UNINSTALL ALTTPR PORTABLE?", 320, 88, theme_.fontTitle(), ThemeColors::kRedAlert);
    theme_.drawTextCentered("Removes the muOS app folder (binaries, config, logs, staging).",
                            320, 114, theme_.fontSmall(), ThemeColors::kTextMain);
    theme_.drawTextClipped("Kept safe: " + outputBaseDir().string() + " (your ROMs)",
                           72, 136, 496, theme_.fontSmall(), ThemeColors::kGreenOn);

    auto drawRow = [&](int idx, int y, const std::string& label, const std::string& val, SDL_Color labelCol, SDL_Color valCol) {
        bool sel = (uninstallCursor_ == idx);
        if (sel) {
            theme_.drawRect(70, y, 500, 32, ThemeColors::kRowHighlight);
            theme_.drawOutline(70, y, 500, 32, ThemeColors::kBorderGold);
            theme_.drawRightArrow(78, y + 10, 9, ThemeColors::kBorderGold);
        }
        theme_.drawText(label, 96, y + 7, theme_.fontBody(), sel ? ThemeColors::kTextGold : labelCol);
        if (!val.empty()) {
            theme_.drawTextRight(val, 560, y + 7, theme_.fontBody(), valCol);
        }
    };

    std::string backupVal = backupPresetsOnUninstall_
        ? ("< ON (" + std::to_string(customPresetCount_) + ") >")
        : "< OFF >";
    drawRow(0, 170, "Backup Custom Presets", backupVal, ThemeColors::kTextMain,
            backupPresetsOnUninstall_ ? ThemeColors::kGreenOn : ThemeColors::kTextMuted);

    if (backupPresetsOnUninstall_ && customPresetCount_ > 0) {
        theme_.drawTextClipped("Backup -> " + (outputBaseDir() / "alttpr_presets_backup").string(),
                               76, 208, 488, theme_.fontMono(), ThemeColors::kCyanAccent);
    } else if (customPresetCount_ == 0) {
        theme_.drawText("No custom user presets saved to back up.",
                        76, 208, theme_.fontSmall(), ThemeColors::kTextMuted);
    } else {
        theme_.drawText("Custom user presets will be deleted with the app.",
                        76, 208, theme_.fontSmall(), ThemeColors::kTextMuted);
    }

    drawRow(1, 240, "[ CANCEL (Keep App) ]", "", ThemeColors::kTextMain, ThemeColors::kTextMain);
    drawRow(2, 282, "[ CONFIRM UNINSTALL ]", "DELETE APP", ThemeColors::kRedAlert, ThemeColors::kRedAlert);

    theme_.drawTextCentered("[D-Pad] Move   [</>] Toggle Backup   [A] Select   [B] Cancel",
                            320, 376, theme_.fontSmall(), ThemeColors::kTextGold);
}

}  // namespace alttpr
