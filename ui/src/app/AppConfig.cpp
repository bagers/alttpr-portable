// ALTTPR Portable — Application & Customizer Configuration Model
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/AppConfig.hpp"

#include <algorithm>
#include <fstream>

namespace alttpr {

namespace {

const char* bottleItemName(int level) {
    switch (level) {
        case 1: return "Bottle";
        case 2: return "BottleWithRedPotion";
        case 3: return "BottleWithGreenPotion";
        case 4: return "BottleWithBluePotion";
        case 5: return "BottleWithFairy";
        case 6: return "BottleWithBee";
        case 7: return "BottleWithGoldBee";
        default: return "";
    }
}

int bottleLevelFromName(const std::string& name) {
    if (name == "Bottle") return 1;
    if (name == "BottleWithRedPotion") return 2;
    if (name == "BottleWithGreenPotion") return 3;
    if (name == "BottleWithBluePotion") return 4;
    if (name == "BottleWithFairy") return 5;
    if (name == "BottleWithBee") return 6;
    if (name == "BottleWithGoldBee") return 7;
    return 0;
}

}  // namespace

void StartingGear::reset() {
    *this = StartingGear{};
}

std::vector<std::string> StartingGear::toEqArray() const {
    std::vector<std::string> eq;
    for (int i = 0; i < armor; ++i) eq.push_back("ProgressiveArmor");
    for (int i = 0; i < sword; ++i) eq.push_back("ProgressiveSword");
    for (int i = 0; i < shield; ++i) eq.push_back("ProgressiveShield");
    if (moonPearl) eq.push_back("MoonPearl");
    for (int b = 0; b < 4; ++b) {
        const char* bn = bottleItemName(bottles[b]);
        if (bn[0] != '\0') eq.push_back(bn);
    }

    if (bow == 1) eq.push_back("BowAndArrows");
    else if (bow == 2) eq.push_back("BowAndSilverArrows");

    if (boomerang == 1) eq.push_back("Boomerang");
    else if (boomerang == 2) eq.push_back("RedBoomerang");
    else if (boomerang == 3) {
        eq.push_back("Boomerang");
        eq.push_back("RedBoomerang");
    }

    if (hookshot) eq.push_back("Hookshot");
    if (mushroom) eq.push_back("Mushroom");
    if (powder) eq.push_back("Powder");
    if (fireRod) eq.push_back("FireRod");
    if (iceRod) eq.push_back("IceRod");
    if (bombos) eq.push_back("Bombos");
    if (ether) eq.push_back("Ether");
    if (quake) eq.push_back("Quake");
    if (lamp) eq.push_back("Lamp");
    if (hammer) eq.push_back("Hammer");
    if (flute == 1) eq.push_back("OcarinaInactive");
    else if (flute == 2) eq.push_back("OcarinaActive");
    if (net) eq.push_back("BugCatchingNet");
    if (book) eq.push_back("BookOfMudora");
    if (somaria) eq.push_back("CaneOfSomaria");
    if (byrna) eq.push_back("CaneOfByrna");
    if (cape) eq.push_back("Cape");
    if (mirror) eq.push_back("MagicMirror");
    if (boots) eq.push_back("PegasusBoots");
    for (int i = 0; i < gloves; ++i) eq.push_back("ProgressiveGlove");
    if (flippers) eq.push_back("Flippers");
    if (shovel) eq.push_back("Shovel");
    if (magic == 1) eq.push_back("HalfMagic");
    else if (magic == 2) eq.push_back("QuarterMagic");

    // Additional starting heart containers beyond base 3 hearts
    for (int h = 3; h < startHearts; ++h) {
        eq.push_back("BossHeartContainer");
    }
    return eq;
}

void StartingGear::loadFromEqArray(const std::vector<std::string>& eq) {
    reset();
    int bottleIdx = 0;
    bool hasBlueBoom = false;
    bool hasRedBoom = false;
    int extraHearts = 0;

    for (const auto& item : eq) {
        if (item == "ProgressiveArmor") armor = std::min(2, armor + 1);
        else if (item == "ProgressiveSword") sword = std::min(4, sword + 1);
        else if (item == "ProgressiveShield") shield = std::min(3, shield + 1);
        else if (item == "MoonPearl") moonPearl = true;
        else if (int bl = bottleLevelFromName(item); bl > 0 && bottleIdx < 4) bottles[bottleIdx++] = bl;
        else if (item == "BowAndArrows" || item == "Bow") bow = std::max(bow, 1);
        else if (item == "BowAndSilverArrows") bow = 2;
        else if (item == "ProgressiveBow") bow = std::min(2, bow + 1);
        else if (item == "Boomerang") hasBlueBoom = true;
        else if (item == "RedBoomerang") hasRedBoom = true;
        else if (item == "Hookshot") hookshot = true;
        else if (item == "Mushroom") mushroom = true;
        else if (item == "Powder") powder = true;
        else if (item == "FireRod") fireRod = true;
        else if (item == "IceRod") iceRod = true;
        else if (item == "Bombos") bombos = true;
        else if (item == "Ether") ether = true;
        else if (item == "Quake") quake = true;
        else if (item == "Lamp") lamp = true;
        else if (item == "Hammer") hammer = true;
        else if (item == "OcarinaInactive") flute = std::max(flute, 1);
        else if (item == "OcarinaActive") flute = 2;
        else if (item == "BugCatchingNet") net = true;
        else if (item == "BookOfMudora") book = true;
        else if (item == "CaneOfSomaria") somaria = true;
        else if (item == "CaneOfByrna") byrna = true;
        else if (item == "Cape") cape = true;
        else if (item == "MagicMirror") mirror = true;
        else if (item == "PegasusBoots") boots = true;
        else if (item == "ProgressiveGlove") gloves = std::min(2, gloves + 1);
        else if (item == "PowerGlove") gloves = std::max(gloves, 1);
        else if (item == "TitansMitt") gloves = 2;
        else if (item == "Flippers") flippers = true;
        else if (item == "Shovel") shovel = true;
        else if (item == "HalfMagic") magic = std::max(magic, 1);
        else if (item == "QuarterMagic") magic = 2;
        else if (item == "BossHeartContainer") extraHearts++;
    }

    if (hasBlueBoom && hasRedBoom) boomerang = 3;
    else if (hasRedBoom) boomerang = 2;
    else if (hasBlueBoom) boomerang = 1;

    startHearts = std::clamp(3 + extraHearts, 3, 20);
}

nlohmann::json SeedSettings::toJson(const std::string& presetName) const {
    nlohmann::json j;
    if (!presetName.empty()) {
        j["name"] = presetName;
    }
    j["mode"] = mode;
    j["goal"] = goal;
    j["glitches"] = noLogic ? "no_logic" : glitches;
    j["item_placement"] = itemPlacement;
    j["dungeon_items"] = dungeonItems;
    j["accessibility"] = accessibility;
    j["weapons"] = weapons;
    j["hints"] = hints;
    j["spoilers"] = spoilers;
    j["tournament"] = tournament;
    j["allow_quickswap"] = allowQuickswap;
    j["pseudoboots"] = pseudoboots;
    j["crystals"] = {
        {"tower", towerCrystals},
        {"ganon", ganonCrystals},
    };
    j["item"] = {
        {"pool", itemPoolDiff},
        {"functionality", itemFunctionality},
    };
    j["enemizer"] = {
        {"boss_shuffle", bossShuffle},
        {"enemy_shuffle", "none"},
        {"enemy_damage", "default"},
        {"enemy_health", "default"},
        {"pot_shuffle", "off"},
    };
    j["entrances"] = "none";
    j["pool_tweaks"] = {
        {"quarter_magic", quarterMagic},
        {"triforce_pieces_total", triforcePiecesTotal},
    };
    j["eq"] = gear.toEqArray();
    j["start_rupees"] = gear.startRupees;
    j["custom"] = {
        {"prize.crossWorld", crossWorld},
        {"prize.shufflePendants", shufflePendants},
        {"prize.shuffleCrystals", shuffleCrystals},
        {"region.bossNormalLocation", bossNormalLocation},
        {"spoil.BootsLocation", spoilBoots},
        {"rom.mapOnPickup", mapOnPickup},
        {"item.require.Lamp", allowDarkRooms},
        {"rom.freeItemText", freeItemText},
        {"rom.freeItemMenu", freeItemMenu},
        {"region.wildCompasses", wildCompasses},
        {"region.wildMaps", wildMaps},
        {"region.wildKeys", wildKeys},
        {"region.wildBigKeys", wildBigKeys},
        {"rom.rupeeBow", rupeeBow},
        {"rom.genericKeys", genericKeys},
        {"rom.dungeonCount", dungeonCount},
        {"rom.timerMode", timerMode},
        {"rom.timerStart", timerStart},
        {"item.value.GreenClock", greenClock},
        {"item.value.BlueClock", blueClock},
        {"item.value.RedClock", redClock},
        {"item.value.Rupoor", rupoorValue},
        {"item.Goal.Required", goalItemsRequired},
        {"rom.logicMode", romLogicMode},
        {"canBootsClip", canBootsClip},
        {"canBunnyRevive", canBunnyRevive},
        {"canBunnySurf", canBunnySurf},
        {"canDungeonRevive", canDungeonRevive},
        {"canFakeFlipper", canFakeFlipper},
        {"canMirrorClip", canMirrorClip},
        {"canMirrorWrap", canMirrorWrap},
        {"canOneFrameClipOW", canOneFrameClipOW},
        {"canOneFrameClipUW", canOneFrameClipUW},
        {"canOWYBA", canOWYBA},
        {"canSuperBunny", canSuperBunny},
        {"canSuperSpeed", canSuperSpeed},
        {"canWaterFairyRevive", canWaterFairyRevive},
        {"canWaterWalk", canWaterWalk},
    };
    j["cosmetics"] = {
        {"heart_speed", heartSpeed},
        {"heart_color", heartColor},
        {"menu_speed", menuSpeed},
        {"quickswap", quickswap},
        {"music_on", musicOn},
        {"msu1_resume", msu1Resume},
        {"reduce_flashing", reduceFlashing},
        {"sprite_path", spritePath},
    };
    return j;
}

SeedSettings SeedSettings::fromJson(const nlohmann::json& j) {
    SeedSettings s;
    if (!j.is_object()) return s;

    auto getStr = [&](const char* k, const std::string& def) {
        return (j.contains(k) && j[k].is_string()) ? j[k].get<std::string>() : def;
    };
    auto getBool = [&](const char* k, bool def) {
        return (j.contains(k) && j[k].is_boolean()) ? j[k].get<bool>() : def;
    };

    s.mode = getStr("mode", s.mode);
    s.goal = getStr("goal", s.goal);
    s.glitches = getStr("glitches", s.glitches);
    s.noLogic = (s.glitches == "no_logic");
    s.itemPlacement = getStr("item_placement", s.itemPlacement);
    s.dungeonItems = getStr("dungeon_items", s.dungeonItems);
    s.accessibility = getStr("accessibility", s.accessibility);
    s.weapons = getStr("weapons", s.weapons);
    s.hints = getStr("hints", s.hints);
    s.spoilers = getStr("spoilers", s.spoilers);
    if (s.spoilers == "generate" || (s.spoilers != "on" && s.spoilers != "off" && s.spoilers != "mystery")) {
        s.spoilers = "on";
    }
    s.tournament = getBool("tournament", s.tournament);
    s.allowQuickswap = getBool("allow_quickswap", s.allowQuickswap);
    s.pseudoboots = getBool("pseudoboots", s.pseudoboots);

    if (j.contains("crystals") && j["crystals"].is_object()) {
        const auto& c = j["crystals"];
        if (c.contains("tower")) s.towerCrystals = c["tower"].is_string() ? c["tower"].get<std::string>() : std::to_string(c["tower"].get<int>());
        if (c.contains("ganon")) s.ganonCrystals = c["ganon"].is_string() ? c["ganon"].get<std::string>() : std::to_string(c["ganon"].get<int>());
    }
    if (j.contains("item") && j["item"].is_object()) {
        const auto& it = j["item"];
        if (it.contains("pool") && it["pool"].is_string()) s.itemPoolDiff = it["pool"].get<std::string>();
        if (it.contains("functionality") && it["functionality"].is_string()) s.itemFunctionality = it["functionality"].get<std::string>();
    }
    if (j.contains("enemizer") && j["enemizer"].is_object()) {
        const auto& en = j["enemizer"];
        if (en.contains("boss_shuffle") && en["boss_shuffle"].is_string()) s.bossShuffle = en["boss_shuffle"].get<std::string>();
    }
    if (j.contains("pool_tweaks") && j["pool_tweaks"].is_object()) {
        const auto& pt = j["pool_tweaks"];
        if (pt.contains("quarter_magic") && pt["quarter_magic"].is_boolean()) s.quarterMagic = pt["quarter_magic"].get<bool>();
        if (pt.contains("triforce_pieces_total") && pt["triforce_pieces_total"].is_number_integer()) {
            s.triforcePiecesTotal = std::clamp(pt["triforce_pieces_total"].get<int>(), 1, 216);
        }
    }
    if (j.contains("eq") && j["eq"].is_array()) {
        std::vector<std::string> eq;
        for (const auto& v : j["eq"]) {
            if (v.is_string()) eq.push_back(v.get<std::string>());
        }
        s.gear.loadFromEqArray(eq);
    }
    if (j.contains("start_rupees") && j["start_rupees"].is_number_integer()) {
        s.gear.startRupees = std::clamp(j["start_rupees"].get<int>(), 0, 999);
    }
    if (j.contains("custom") && j["custom"].is_object()) {
        const auto& cu = j["custom"];
        auto cb = [&](const char* k, bool& dst) { if (cu.contains(k) && cu[k].is_boolean()) dst = cu[k].get<bool>(); };
        auto ci = [&](const char* k, int& dst) { if (cu.contains(k) && cu[k].is_number_integer()) dst = cu[k].get<int>(); };
        auto cs = [&](const char* k, std::string& dst) { if (cu.contains(k) && cu[k].is_string()) dst = cu[k].get<std::string>(); };
        cb("prize.crossWorld", s.crossWorld);
        cb("prize.shufflePendants", s.shufflePendants);
        cb("prize.shuffleCrystals", s.shuffleCrystals);
        cb("region.bossNormalLocation", s.bossNormalLocation);
        cb("spoil.BootsLocation", s.spoilBoots);
        cb("rom.mapOnPickup", s.mapOnPickup);
        cb("item.require.Lamp", s.allowDarkRooms);
        cb("rom.freeItemText", s.freeItemText);
        cb("rom.freeItemMenu", s.freeItemMenu);
        cb("region.wildCompasses", s.wildCompasses);
        cb("region.wildMaps", s.wildMaps);
        cb("region.wildKeys", s.wildKeys);
        cb("region.wildBigKeys", s.wildBigKeys);
        cb("rom.rupeeBow", s.rupeeBow);
        cb("rom.genericKeys", s.genericKeys);
        cs("rom.dungeonCount", s.dungeonCount);
        cs("rom.timerMode", s.timerMode);
        ci("rom.timerStart", s.timerStart);
        ci("item.value.GreenClock", s.greenClock);
        ci("item.value.BlueClock", s.blueClock);
        ci("item.value.RedClock", s.redClock);
        ci("item.value.Rupoor", s.rupoorValue);
        ci("item.Goal.Required", s.goalItemsRequired);
        cs("rom.logicMode", s.romLogicMode);
        cb("canBootsClip", s.canBootsClip);
        cb("canBunnyRevive", s.canBunnyRevive);
        cb("canBunnySurf", s.canBunnySurf);
        cb("canDungeonRevive", s.canDungeonRevive);
        cb("canFakeFlipper", s.canFakeFlipper);
        cb("canMirrorClip", s.canMirrorClip);
        cb("canMirrorWrap", s.canMirrorWrap);
        cb("canOneFrameClipOW", s.canOneFrameClipOW);
        cb("canOneFrameClipUW", s.canOneFrameClipUW);
        cb("canOWYBA", s.canOWYBA);
        cb("canSuperBunny", s.canSuperBunny);
        cb("canSuperSpeed", s.canSuperSpeed);
        cb("canWaterFairyRevive", s.canWaterFairyRevive);
        cb("canWaterWalk", s.canWaterWalk);
    }
    if (j.contains("cosmetics") && j["cosmetics"].is_object()) {
        const auto& co = j["cosmetics"];
        auto cs = [&](const char* k, std::string& dst) { if (co.contains(k) && co[k].is_string()) dst = co[k].get<std::string>(); };
        auto cb = [&](const char* k, bool& dst) { if (co.contains(k) && co[k].is_boolean()) dst = co[k].get<bool>(); };
        cs("heart_speed", s.heartSpeed);
        cs("heart_color", s.heartColor);
        cs("menu_speed", s.menuSpeed);
        cb("quickswap", s.quickswap);
        cb("music_on", s.musicOn);
        cb("msu1_resume", s.msu1Resume);
        cb("reduce_flashing", s.reduceFlashing);
        cs("sprite_path", s.spritePath);
    }
    return s;
}

bool AppConfig::load(const std::filesystem::path& path) {
    std::ifstream ifs(path);
    if (!ifs) return false;
    try {
        nlohmann::json j = nlohmann::json::parse(ifs);
        if (j.contains("storage_card") && j["storage_card"].is_string()) storageCard = j["storage_card"].get<std::string>();
        if (j.contains("base_rom_path") && j["base_rom_path"].is_string()) baseRomPath = j["base_rom_path"].get<std::string>();
        if (j.contains("output_dir") && j["output_dir"].is_string()) outputDir = j["output_dir"].get<std::string>();
        if (j.contains("output_subpath") && j["output_subpath"].is_string()) outputSubpath = j["output_subpath"].get<std::string>();
        if (j.contains("spoiler_format") && j["spoiler_format"].is_string()) spoilerFormat = j["spoiler_format"].get<std::string>();
        if (j.contains("batch_folder_padding") && j["batch_folder_padding"].is_string()) {
            std::string p = j["batch_folder_padding"].get<std::string>();
            if (p == "auto" || p == "padded" || p == "unpadded") batchFolderPadding = p;
        }
        if (j.contains("zero_pad_files") && j["zero_pad_files"].is_boolean()) zeroPadFiles = j["zero_pad_files"].get<bool>();
        if (j.contains("swap_face_buttons") && j["swap_face_buttons"].is_boolean()) swapFaceButtons = j["swap_face_buttons"].get<bool>();
        if (j.contains("save_logs") && j["save_logs"].is_boolean()) saveLogs = j["save_logs"].get<bool>();
        if (j.contains("detailed_patch_view") && j["detailed_patch_view"].is_boolean()) detailedPatchView = j["detailed_patch_view"].get<bool>();
        if (j.contains("batch_count") && j["batch_count"].is_number_integer()) batchCount = std::clamp(j["batch_count"].get<int>(), 1, 25);
        if (j.contains("active_preset_name") && j["active_preset_name"].is_string()) activePresetName = j["active_preset_name"].get<std::string>();
        if (j.contains("seed") && j["seed"].is_object()) seed = SeedSettings::fromJson(j["seed"]);
        return true;
    } catch (...) {
        return false;
    }
}

bool AppConfig::save(const std::filesystem::path& path) const {
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    nlohmann::json j;
    j["storage_card"] = storageCard;
    j["base_rom_path"] = baseRomPath;
    j["output_dir"] = outputDir;
    j["output_subpath"] = outputSubpath;
    j["spoiler_format"] = spoilerFormat;
    j["batch_folder_padding"] = batchFolderPadding;
    j["zero_pad_files"] = zeroPadFiles;
    j["swap_face_buttons"] = swapFaceButtons;
    j["save_logs"] = saveLogs;
    j["detailed_patch_view"] = detailedPatchView;
    j["batch_count"] = batchCount;
    j["active_preset_name"] = activePresetName;
    j["seed"] = seed.toJson(activePresetName);

    std::ofstream ofs(path);
    if (!ofs) return false;
    ofs << j.dump(2) << "\n";
    return ofs.good();
}

std::vector<PresetInfo> listAllPresets(
    const std::filesystem::path& builtInDir,
    const std::filesystem::path& userDir) {
    std::vector<PresetInfo> out;
    auto scan = [&](const std::filesystem::path& dir, bool builtIn) {
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec)) return;
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".json") continue;
            std::string name = entry.path().stem().string();
            try {
                std::ifstream ifs(entry.path());
                nlohmann::json j = nlohmann::json::parse(ifs);
                if (j.contains("name") && j["name"].is_string() && !j["name"].get<std::string>().empty()) {
                    name = j["name"].get<std::string>();
                }
            } catch (...) {
            }
            out.push_back({name, entry.path(), builtIn});
        }
    };
    scan(builtInDir, true);
    scan(userDir, false);
    std::sort(out.begin(), out.end(), [](const PresetInfo& a, const PresetInfo& b) {
        if (a.isBuiltIn != b.isBuiltIn) return a.isBuiltIn > b.isBuiltIn;
        return a.name < b.name;
    });
    return out;
}

}  // namespace alttpr
