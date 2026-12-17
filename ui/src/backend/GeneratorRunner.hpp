// ALTTPR Portable — Asynchronous PHP Generator Subprocess Runner
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <sys/types.h>
#include <vector>

namespace alttpr {

struct PatchStepEntry {
    std::string id;
    std::string status;  // "running", "ok", "error"
    std::string label;
    int elapsedMs = -1;
};

struct GenerationProgress {
    bool running = false;
    bool finished = false;
    bool succeeded = false;
    bool cancelled = false;
    int current = 0;
    int total = 0;
    int pct = 0;
    std::string stage;
    std::string lastRomFile;
    std::string lastHash;
    std::vector<std::string> lastIcons;
    std::string error;
    int completedSeeds = 0;
    std::vector<PatchStepEntry> steps;
    double memMb = 0.0;
    double peakMemMb = 0.0;
    int totalElapsedMs = 0;
    std::chrono::steady_clock::time_point startedAt{};
};

class GeneratorRunner {
public:
    GeneratorRunner() = default;
    ~GeneratorRunner();

    bool start(
        const std::filesystem::path& phpBin,
        const std::filesystem::path& generateScript,
        const std::filesystem::path& configJson,
        const std::filesystem::path& baseRom,
        const std::filesystem::path& stagingDir,
        int count,
        const std::string& spoilerFormat);

    // Non-blocking poll called once per UI frame.
    void poll();

    // Terminate active generation subprocess.
    void cancel();

    const GenerationProgress& status() const { return status_; }
    void reset();

private:
    void parseLine(const std::string& line);
    void closePipe();

    pid_t childPid_ = -1;
    int readFd_ = -1;
    std::string lineBuf_;
    GenerationProgress status_;
};

}  // namespace alttpr
