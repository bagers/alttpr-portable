// ALTTPR Portable — Application & Customizer Configuration Model
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "json.hpp"

namespace alttpr {

struct StartingGear {
    int armor = 0;       // 0=Green, 1=Blue, 2=Red
    int sword = 0;       // 0=None, 1=Fighter, 2=Master, 3=Tempered, 4=Golden
    int shield = 0;      // 0=None, 1=Fighter, 2=Fire, 3=Mirror
    bool moonPearl = false;
    int bottles[4] = {0, 0, 0, 0};  // 0=None,1=Empty,2=Red,3=Green,4=Blue,5=Fairy,6=Bee,7=GoodBee

    int bow = 0;         // 0=None, 1=Bow, 2=Bow+Silver
    int boomerang = 0;   // 0=None, 1=Blue, 2=Red, 3=Both
    bool hookshot = false;
    bool mushroom = false;
    bool powder = false;
    bool fireRod = false;
    bool iceRod = false;
    bool bombos = false;
    bool ether = false;
    bool quake = false;
    bool lamp = false;
    bool hammer = false;
    int flute = 0;       // 0=None, 1=Inactive, 2=Active
    bool net = false;
    bool book = false;
    bool somaria = false;
    bool byrna = false;
    bool cape = false;
    bool mirror = false;
    bool boots = false;

    int gloves = 0;      // 0=None, 1=Power, 2=Titan
    bool flippers = false;
    bool shovel = false;
    int magic = 0;       // 0=Normal, 1=Half, 2=Quarter
    int startHearts = 3; // 3..20
    int startRupees = 0; // 0..999

    void reset();
    std::vector<std::string> toEqArray() const;
    void loadFromEqArray(const std::vector<std::string>& eq);
};

struct SeedSettings {
    // Generate tab
    std::string mode = "open";
    std::string goal = "ganon";
    std::string glitches = "none";
    std::string itemPlacement = "advanced";
    std::string dungeonItems = "standard";
    std::string accessibility = "items";
    std::string weapons = "randomized";
    std::string towerCrystals = "7";
    std::string ganonCrystals = "7";
    std::string itemPoolDiff = "normal";
    std::string itemFunctionality = "normal";
    std::string bossShuffle = "none";
    std::string hints = "on";
    std::string spoilers = "on";
    bool tournament = false;
    bool allowQuickswap = true;
    bool pseudoboots = false;

    // ROM Cosmetics tab
    std::string heartSpeed = "half";
    std::string heartColor = "red";
    std::string menuSpeed = "normal";
    bool quickswap = true;
    bool musicOn = true;
    bool msu1Resume = true;
    bool reduceFlashing = false;
    std::string spritePath;

    // Advanced Settings tab (Settings.vue)
    bool crossWorld = true;
    bool shufflePendants = true;
    bool shuffleCrystals = true;
    bool bossNormalLocation = true;
    bool spoilBoots = false;
    bool mapOnPickup = false;
    bool allowDarkRooms = false;
    bool freeItemText = false;
    bool freeItemMenu = false;
    bool wildCompasses = false;
    bool wildMaps = false;
    bool wildKeys = false;
    bool wildBigKeys = false;
    bool rupeeBow = false;
    bool genericKeys = false;
    std::string dungeonCount = "off";
    std::string timerMode = "off";
    int timerStart = 0;
    int greenClock = 240;
    int blueClock = 120;
    int redClock = -120;
    int rupoorValue = 10;
    int goalItemsRequired = 20;

    // Logic / Individual Glitch toggles (Glitches.vue)
    bool noLogic = false;
    std::string romLogicMode = "NoGlitches";
    bool canBootsClip = false;
    bool canBunnyRevive = false;
    bool canBunnySurf = false;
    bool canDungeonRevive = false;
    bool canFakeFlipper = false;
    bool canMirrorClip = false;
    bool canMirrorWrap = false;
    bool canOneFrameClipOW = false;
    bool canOneFrameClipUW = false;
    bool canOWYBA = false;
    bool canSuperBunny = false;
    bool canSuperSpeed = false;
    bool canWaterFairyRevive = false;
    bool canWaterWalk = false;

    // Item Pool Tweaks tab
    bool quarterMagic = false;
    int triforcePiecesTotal = 30;

    // Starting Equipment tab
    StartingGear gear;

    // Serialize / deserialize in ALTTPR-compatible JSON format
    nlohmann::json toJson(const std::string& presetName = "") const;
    static SeedSettings fromJson(const nlohmann::json& j);
};

struct AppConfig {
    std::string storageCard = "sd2";                  // Legacy storage root ID ("sd2", "sd1", "roms", etc.)
    std::string baseRomPath;                          // Verified JP 1.0 .sfc path
    std::string outputDir;                            // Explicit output folder (empty = auto-detect firmware ROM root)
    std::string outputSubpath = "ROMS/Zelda Randomizer";
    std::string spoilerFormat = "readable";           // "readable" or "json"
    std::string batchFolderPadding = "auto";          // "auto" (padded unless legacy unpadded detected), "padded", "unpadded"
    bool zeroPadFiles = false;                        // Default false = exact 1_, 2_, ..., 10_
    bool swapFaceButtons = false;                     // Default false = matches system/PortMaster gamecontrollerdb
    bool saveLogs = true;                             // Default true = keep last 3 boot logs; false = delete after UI boots
    bool detailedPatchView = true;                    // Default true = Morphe-style live patch checklist; false = Compact bar
    int batchCount = 3;                               // 1..25
    std::string activePresetName = "Open Standard";
    SeedSettings seed;

    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
};

struct PresetInfo {
    std::string name;
    std::filesystem::path path;
    bool isBuiltIn = false;
};

std::vector<PresetInfo> listAllPresets(
    const std::filesystem::path& builtInDir,
    const std::filesystem::path& userDir);

}  // namespace alttpr
