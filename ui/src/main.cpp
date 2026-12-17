// ALTTPR Portable — Entry Point
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/Application.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::filesystem::path appRoot = std::filesystem::current_path();
    std::filesystem::path phpBin;
    std::filesystem::path logFile;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.rfind("--app-root=", 0) == 0) {
            appRoot = arg.substr(11);
        } else if (arg.rfind("--php-bin=", 0) == 0) {
            phpBin = arg.substr(10);
        } else if (arg.rfind("--log-file=", 0) == 0) {
            logFile = arg.substr(11);
        }
    }

    if (const char* envRoot = std::getenv("ALTTPR_APP_ROOT"); envRoot && envRoot[0] != '\0') {
        appRoot = envRoot;
    }
    if (logFile.empty()) {
        if (const char* envLog = std::getenv("ALTTPR_LOG_FILE"); envLog && envLog[0] != '\0') {
            logFile = envLog;
        }
    }
    if (phpBin.empty()) {
        if (const char* envPhp = std::getenv("ALTTPR_PHP_BIN"); envPhp && envPhp[0] != '\0') {
            phpBin = envPhp;
        } else if (std::filesystem::exists(appRoot / "bin" / "php")) {
            phpBin = appRoot / "bin" / "php";
        } else if (std::filesystem::exists(appRoot / ".tools" / "bin" / "php")) {
            phpBin = appRoot / ".tools" / "bin" / "php";
        } else {
            phpBin = "/usr/bin/php";
        }
    }

    alttpr::Application app(appRoot, phpBin, logFile);
    if (!app.init()) {
        std::cerr << "Failed to initialize ALTTPR Portable SDL2 UI\n";
        return 1;
    }
    return app.run();
}
