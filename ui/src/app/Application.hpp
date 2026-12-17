// ALTTPR Portable — Main Classic ALttP Handheld UI Application
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL2/SDL.h>

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "app/AppConfig.hpp"
#include "backend/GeneratorRunner.hpp"
#include "render/AlttpTheme.hpp"
#include "storage/StorageManager.hpp"

namespace alttpr {

enum class Action {
    Up,
    Down,
    Left,
    Right,
    Confirm,  // Nintendo A
    Back,     // Nintendo B
    ActionX,  // Nintendo X
    ActionY,  // Nintendo Y
    TabPrev,  // L1
    TabNext,  // R1
    FastDec,  // L2
    FastInc,  // R2
    Start,    // START
    Select,   // SELECT
};

enum class MainTab {
    Generate = 0,
    RomFeel,
    Settings,
    Logic,
    StartGear,
    ItemPool,
    Staging,
    AppPresets,
    Count
};

enum class OverlayMode {
    None,
    SetupWizard,
    FileBrowser,
    DirBrowser,
    Generating,
    MessageModal,
    ConfirmQuit,
    ConfirmUninstall,
};

struct OptionItem {
    std::string label;
    std::string help;
    std::function<std::string()> getHelp;
    bool isToggle = false;
    bool isAction = false;
    std::function<std::string()> getValue;
    std::function<bool()> getBool;
    std::function<void(int delta)> adjust;  // -1 / +1 / -10 / +10
    std::function<void()> activate;         // Confirm (A)
};

class Application {
public:
    static constexpr int kExitCodeUninstall = 42;

    Application(std::filesystem::path appRoot,
                std::filesystem::path phpBin,
                std::filesystem::path logFile = {});
    ~Application();

    bool init();
    int run();
    void shutdown();

private:
    void handleSdlEvent(const SDL_Event& ev);
    void dispatchAction(Action act);
    void handleMainTabAction(Action act);
    void handleGearGridAction(Action act);
    void handleStagingAction(Action act);
    void handleSetupAction(Action act);
    void handleBrowserAction(Action act);
    void handleDirBrowserAction(Action act);
    void handleGeneratingAction(Action act);
    void handleUninstallAction(Action act);

    void openRomFileBrowser();
    void openOutputDirBrowser(OverlayMode returnOverlay);
    void cycleStorageRoot(int delta);
    const StorageRoot* activeStorageRoot() const;

    void rebuildCurrentTabOptions();
    void refreshStaging();
    void refreshPresets();
    void startBatchGeneration();
    void runFinalizeStaging();
    void showMessage(const std::string& title, const std::string& body, bool isError = false);
    void saveAppConfig();
    void silenceAndDeleteCurrentLog();
    void clearSavedLogs();

    std::filesystem::path outputBaseDir() const;
    std::filesystem::path stagingDir() const;
    std::filesystem::path configPath() const;
    std::filesystem::path userPresetsDir() const;
    std::filesystem::path logsDir() const;

    void render();
    void renderHeader();
    void renderTabBar();
    void renderOptionList();
    void renderGearGrid();
    void renderStagingTab();
    void renderFooter(const std::string& helpText, const std::string& controlsText);
    void renderSetupWizard();
    void renderFileBrowser();
    void renderDirBrowser();
    void renderGeneratingOverlay();
    void renderMessageModal();
    void renderConfirmQuit();
    void renderConfirmUninstall();

    std::filesystem::path appRoot_;
    std::filesystem::path phpBin_;
    std::filesystem::path logFile_;
    std::string versionStr_ = "0.2.0-alpha.5";
    std::string platform_;
    bool allowUninstall_ = false;
    bool uninstallRequested_ = false;
    int uninstallCursor_ = 1;
    bool backupPresetsOnUninstall_ = true;
    int customPresetCount_ = 0;
    bool bootConfirmed_ = false;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_GameController* controller_ = nullptr;
    SDL_Joystick* fallbackJoy_ = nullptr;
    AlttpTheme theme_;

    std::vector<StorageRoot> storageRoots_;

    AppConfig config_;
    bool romValid_ = false;
    bool running_ = true;

    MainTab activeTab_ = MainTab::Generate;
    OverlayMode overlay_ = OverlayMode::None;

    std::vector<OptionItem> tabOptions_;
    int listCursor_ = 0;
    int listScroll_ = 0;

    // 2D Starting Equipment grid cursor: row 0..5, col 0..7
    int gearRow_ = 0;
    int gearCol_ = 0;

    // Staging tab state
    std::vector<StagedRomEntry> stagedList_;
    int stagingCursor_ = 0;
    int stagingScroll_ = 0;
    std::string nextBatchName_ = "batch01";
    BatchFolderStatus batchFolderStatus_;

    // Presets list
    std::vector<PresetInfo> presets_;
    int presetCursor_ = 0;
    int presetListStartIdx_ = 0;
    std::vector<std::filesystem::path> availableSprites_;

    // Setup wizard & file/directory browser state
    int setupCursor_ = 0;
    std::filesystem::path browserDir_;
    std::vector<DirEntry> browserEntries_;
    int browserCursor_ = 0;
    int browserScroll_ = 0;
    OverlayMode dirBrowserReturnOverlay_ = OverlayMode::None;
    std::string setupError_;
    std::string setupActualMd5_;

    // Async PHP batch runner & live patch log scroll state
    GeneratorRunner runner_;
    int patchLogScroll_ = 0;
    bool patchLogAutoScroll_ = true;

    // Modal state
    std::string modalTitle_;
    std::string modalBody_;
    bool modalIsError_ = false;

    // Joystick axis & trigger deadzone latches
    int lastAxisX_ = 0;
    int lastAxisY_ = 0;
    bool lastTrigL_ = false;
    bool lastTrigR_ = false;
};

}  // namespace alttpr
