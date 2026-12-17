// ALTTPR Portable — Asynchronous PHP Generator Subprocess Runner
// SPDX-License-Identifier: GPL-3.0-or-later

#include "backend/GeneratorRunner.hpp"

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "json.hpp"

namespace alttpr {

GeneratorRunner::~GeneratorRunner() {
    cancel();
}

void GeneratorRunner::reset() {
    cancel();
    status_ = GenerationProgress{};
}

void GeneratorRunner::closePipe() {
    if (readFd_ >= 0) {
        ::close(readFd_);
        readFd_ = -1;
    }
}

bool GeneratorRunner::start(
    const std::filesystem::path& phpBin,
    const std::filesystem::path& generateScript,
    const std::filesystem::path& configJson,
    const std::filesystem::path& baseRom,
    const std::filesystem::path& stagingDir,
    int count,
    const std::string& spoilerFormat) {
    cancel();
    status_ = GenerationProgress{};
    status_.running = true;
    status_.total = count;
    status_.stage = "starting";
    status_.startedAt = std::chrono::steady_clock::now();
    status_.steps.push_back({"boot_php", "running", "Starting offline PHP randomizer engine", -1});
    lineBuf_.clear();

    int pipefd[2];
    if (::pipe(pipefd) != 0) {
        status_.running = false;
        status_.finished = true;
        status_.error = "Failed to create IPC pipe";
        return false;
    }

    pid_t pid = ::fork();
    if (pid < 0) {
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        status_.running = false;
        status_.finished = true;
        status_.error = "Failed to fork generator process";
        return false;
    }

    if (pid == 0) {
        // Child process
        ::dup2(pipefd[1], STDOUT_FILENO);
        ::close(pipefd[0]);
        ::close(pipefd[1]);

        std::string a0 = phpBin.string();
        std::string a1 = generateScript.string();
        std::string a2 = "--config=" + configJson.string();
        std::string a3 = "--base-rom=" + baseRom.string();
        std::string a4 = "--out-dir=" + stagingDir.string();
        std::string a5 = "--count=" + std::to_string(count);
        std::string a6 = "--spoiler-format=" + spoilerFormat;

        std::vector<char*> argv = {
            a0.data(), a1.data(), a2.data(), a3.data(), a4.data(), a5.data(), a6.data(), nullptr
        };
        ::execv(a0.c_str(), argv.data());
        ::_exit(127);
    }

    // Parent process
    ::close(pipefd[1]);
    int flags = ::fcntl(pipefd[0], F_GETFL, 0);
    if (flags >= 0) {
        ::fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK);
    }
    childPid_ = pid;
    readFd_ = pipefd[0];
    return true;
}

void GeneratorRunner::poll() {
    if (!status_.running || childPid_ <= 0) {
        return;
    }

    auto drainPipe = [&]() {
        char buf[1024];
        while (readFd_ >= 0) {
            ssize_t n = ::read(readFd_, buf, sizeof(buf));
            if (n > 0) {
                lineBuf_.append(buf, static_cast<std::size_t>(n));
                std::size_t pos = 0;
                while ((pos = lineBuf_.find('\n')) != std::string::npos) {
                    std::string line = lineBuf_.substr(0, pos);
                    lineBuf_.erase(0, pos + 1);
                    if (!line.empty() && line.back() == '\r') {
                        line.pop_back();
                    }
                    if (!line.empty()) {
                        parseLine(line);
                    }
                }
            } else if (n == 0) {
                closePipe();
                break;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                }
                closePipe();
                break;
            }
        }
    };

    drainPipe();

    int wstatus = 0;
    pid_t done = ::waitpid(childPid_, &wstatus, WNOHANG);
    if (done == childPid_) {
        // Drain any final bytes written just before process exit
        drainPipe();
        // Flush any remaining buffered output
        if (!lineBuf_.empty()) {
            parseLine(lineBuf_);
            lineBuf_.clear();
        }
        closePipe();
        childPid_ = -1;
        status_.running = false;
        status_.finished = true;
        if (status_.totalElapsedMs <= 0) {
            auto now = std::chrono::steady_clock::now();
            status_.totalElapsedMs = static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(now - status_.startedAt).count());
        }
        if (!status_.cancelled) {
            if (WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0 && status_.error.empty()) {
                status_.succeeded = true;
                status_.pct = 100;
            } else if (status_.error.empty()) {
                status_.error = "Generator exited with error code " +
                                std::to_string(WIFEXITED(wstatus) ? WEXITSTATUS(wstatus) : -1);
                status_.steps.push_back({"exit_err", "error", status_.error, -1});
            }
        }
    }
}

void GeneratorRunner::cancel() {
    if (childPid_ > 0) {
        status_.cancelled = true;
        ::kill(childPid_, SIGTERM);
        int wstatus = 0;
        ::waitpid(childPid_, &wstatus, 0);
        childPid_ = -1;
    }
    closePipe();
    if (status_.running) {
        status_.running = false;
        status_.finished = true;
    }
}

void GeneratorRunner::parseLine(const std::string& line) {
    try {
        auto j = nlohmann::json::parse(line);
        std::string ev = j.value("event", "");
        if (j.contains("mem_mb") && j["mem_mb"].is_number()) {
            status_.memMb = j["mem_mb"].get<double>();
        }
        if (j.contains("peak_mem_mb") && j["peak_mem_mb"].is_number()) {
            status_.peakMemMb = j["peak_mem_mb"].get<double>();
        }

        // Mark initial PHP startup step complete as soon as the first backend event arrives
        if (!status_.steps.empty() && status_.steps.front().id == "boot_php" &&
            status_.steps.front().status == "running") {
            auto now = std::chrono::steady_clock::now();
            status_.steps.front().status = "ok";
            status_.steps.front().label = "Offline PHP randomizer engine ready";
            status_.steps.front().elapsedMs = static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(now - status_.startedAt).count());
        }

        if (ev == "step") {
            std::string id = j.value("id", "");
            std::string st = j.value("status", "running");
            std::string label = j.value("label", "");
            int elapsedMs = j.value("elapsed_ms", -1);
            bool updated = false;
            if (!id.empty()) {
                for (auto& s : status_.steps) {
                    if (s.id == id) {
                        s.status = st;
                        if (!label.empty()) s.label = label;
                        if (elapsedMs >= 0) s.elapsedMs = elapsedMs;
                        updated = true;
                        break;
                    }
                }
            }
            if (!updated && !label.empty()) {
                status_.steps.push_back({id, st, label, elapsedMs});
            }
        } else if (ev == "progress") {
            status_.stage = j.value("stage", "");
            status_.current = j.value("current", status_.current);
            status_.total = j.value("total", status_.total);
            status_.pct = j.value("pct", status_.pct);
        } else if (ev == "seed_done") {
            status_.current = j.value("current", status_.current);
            status_.total = j.value("total", status_.total);
            status_.pct = j.value("pct", status_.pct);
            status_.lastRomFile = j.value("rom_file", "");
            status_.lastHash = j.value("hash", "");
            status_.completedSeeds++;
            status_.lastIcons.clear();
            if (j.contains("file_select_hash") && j["file_select_hash"].is_array()) {
                for (const auto& ic : j["file_select_hash"]) {
                    if (ic.is_string()) status_.lastIcons.push_back(ic.get<std::string>());
                }
            }
        } else if (ev == "batch_complete") {
            status_.succeeded = true;
            status_.pct = 100;
            if (j.contains("elapsed_ms") && j["elapsed_ms"].is_number_integer()) {
                status_.totalElapsedMs = j["elapsed_ms"].get<int>();
            }
        } else if (ev == "error") {
            status_.error = j.value("message", "Unknown generator error");
            bool marked = false;
            for (auto& s : status_.steps) {
                if (s.status == "running") {
                    s.status = "error";
                    marked = true;
                }
            }
            if (!marked) {
                status_.steps.push_back({"err", "error", status_.error, -1});
            }
        }
    } catch (...) {
        // Ignore non-JSON stderr/debug lines
    }
}

}  // namespace alttpr
