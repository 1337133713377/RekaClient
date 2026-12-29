#pragma once

#include <exception>
#include <string>
#include <string_view>

#include <fmt/format.h>
#include <fmt/args.h>
#include <fmt/base.h>
#include <fmt/chrono.h>
#include <fmt/color.h>
#include <fmt/compile.h>
#include <fmt/core.h>
#include <fmt/os.h>
#include <fmt/ranges.h>

#include <windows.h>

/// An error with the place in the code where it happened.
#define LOG_ERROR(message, ...) Logger::errorAt(__FILE__, __LINE__, message, ##__VA_ARGS__)

/// Writes in logs\latest.log, and also on a console in the Debug version. Can be used from any thread.
namespace Logger {
    /// Starts a new file. The one of the previous start becomes previous.log.
    void initialize();
    void shutdown();

    /// Writes one line.
    void write(const fmt::text_style& style, std::string_view level, std::string_view message) noexcept;

    /// The text of an error of Windows or DirectX.
    std::string getHRESULTError(HRESULT result);

    template <typename... Args>
    void custom(const fmt::text_style& style, const std::string_view level, const std::string_view format,
                Args&&... args) {
        try {
            write(style, level, fmt::format(fmt::runtime(format), args...));
        } catch (const std::exception& error) {
            write(style, level, fmt::format(FMT_STRING("{} ({})"), format, error.what()));
        }
    }

    /// For the developer only: the Release version ignores it.
    template <typename... Args>
    void debug([[maybe_unused]] const std::string_view format, [[maybe_unused]] Args&&... args) {
#if defined(__DEBUG__)
        custom(fg(fmt::color::orchid), "DEBUG", format, args...);
#endif
    }

    template <typename... Args>
    void info(const std::string_view format, Args&&... args) {
        custom(fg(fmt::color::light_steel_blue), "INFO", format, args...);
    }

    template <typename... Args>
    void success(const std::string_view format, Args&&... args) {
        custom(fg(fmt::color::forest_green), "SUCCESS", format, args...);
    }

    template <typename... Args>
    void warn(const std::string_view format, Args&&... args) {
        custom(fg(fmt::color::orange), "WARN", format, args...);
    }

    template <typename... Args>
    void error(const std::string_view format, Args&&... args) {
        custom(fg(fmt::color::crimson), "ERROR", format, args...);
    }

    template <typename... Args>
    void errorAt(const std::string_view file, const int line, const std::string_view format, Args&&... args) {
        const auto name = file.substr(file.find_last_of("\\/") + 1);
        custom(fg(fmt::color::crimson), fmt::format("ERROR {}:{}", name, line), format, args...);
    }

    template <typename... Args>
    void fatal(const std::string_view format, Args&&... args) {
        custom(fg(fmt::color::rebecca_purple), "FATAL", format, args...);
    }

    template <typename... Args>
    void script(const bool isError, const std::string_view format, Args&&... args) {
        if (isError) custom(fg(fmt::color::crimson), "SCRIPT ERROR", format, args...);
        else custom(fg(fmt::color::aqua), "SCRIPT", format, args...);
    }
}
