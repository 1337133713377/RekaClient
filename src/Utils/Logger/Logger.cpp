#include "Logger.hpp"

#include <filesystem>
#include <fstream>
#include <mutex>

#include <Utils/BuildInfo.hpp>
#include <Utils/Utils.hpp>
#include <Utils/WinrtUtils.hpp>

namespace {
    std::mutex logMutex;
    std::ofstream logFile;

#if defined(__DEBUG__)
    void openConsole() {
        if (GetConsoleWindow() || !AllocConsole()) return;
        SetConsoleTitleA("Rekaclient");

        FILE* stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONOUT$", "w", stderr);

        const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(output, &mode)) SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

void Logger::initialize() {
    const std::filesystem::path folder = Utils::getLogsPath();
    std::error_code ignored; // Without a file, the client works all the same
    std::filesystem::create_directories(folder, ignored);
    std::filesystem::rename(folder / "latest.log", folder / "previous.log", ignored);
    {
        const std::lock_guard lock(logMutex);
        logFile.open(folder / "latest.log", std::ios::trunc);
    }

#if defined(__DEBUG__)
    openConsole();
#endif

    info("Rekaclient {} ({}, {})", BuildInfo::version, BuildInfo::commit, BuildInfo::date);
    info("Game {}", WinrtUtils::getFormattedVersion());
}

void Logger::shutdown() {
    {
        const std::lock_guard lock(logMutex);
        logFile.close();
    }

#if defined(__DEBUG__)
    if (HWND console = GetConsoleWindow()) ShowWindow(console, SW_HIDE);
#endif
}

void Logger::write([[maybe_unused]] const fmt::text_style& style, const std::string_view level,
                   const std::string_view message) noexcept {
    try {
        SYSTEMTIME time;
        GetLocalTime(&time);
        const std::string line = fmt::format("{:02}:{:02}:{:02}.{:03} [{}] {}", time.wHour, time.wMinute, time.wSecond,
                                             time.wMilliseconds, level, message);

        const std::lock_guard lock(logMutex);
        if (logFile.is_open()) logFile << line << std::endl; // Written at once: the next line may be a crash

#if defined(__DEBUG__)
        fmt::print("{}\n", fmt::format(style, "{}", line));
        fflush(stdout);
#endif
    } catch (...) {
        // Nobody can be told
    }
}

std::string Logger::getHRESULTError(const HRESULT result) {
    char text[512];
    DWORD length = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, result, 0, text,
                                  sizeof(text), nullptr);
    while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r' || text[length - 1] == '.')) --length;
    return fmt::format("{:#010x} {}", static_cast<unsigned long>(result), std::string_view(text, length));
}
