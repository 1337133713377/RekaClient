#include "GameSettings.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "Files.hpp"
#include "Game.hpp"

namespace {
    struct Setting {
        std::string_view name;
        std::string_view light;
    };

    constexpr std::array lightSettings{
        Setting{"graphics_mode", "0"},        // 0 simple, 1 fancy, 2 Vibrant Visuals, 3 ray tracing
        Setting{"gfx_vsync", "0"},            // Waits for the screen before each frame
        Setting{"gfx_max_framerate", "0"},    // 0: no limit
        Setting{"gfx_msaa", "1"},             // 1: none
        Setting{"gfx_smoothlighting", "0"},
        Setting{"gfx_fancyskies", "0"},
        Setting{"gfx_transparentleaves", "0"},
        Setting{"gfx_toggleclouds", "0"},
    };

    using Values = std::map<std::string, std::string, std::less<>>;

    std::filesystem::path savedValues() { return Files::dataFolder() / L"game-settings.txt"; }

    /// The game keeps one file per account: the last one written is the one of the player.
    std::filesystem::path findOptions() {
        const std::filesystem::path tail = L"games/com.mojang/minecraftpe/options.txt";
        std::vector<std::filesystem::path> candidates{
            Files::localAppData() / L"Packages/Microsoft.MinecraftUWP_8wekyb3d8bbwe/LocalState" / tail};

        std::error_code error;
        for (const auto& user : std::filesystem::directory_iterator(Files::roamingAppData() / L"Minecraft Bedrock/Users", error))
            candidates.push_back(user.path() / tail);

        std::filesystem::path newest;
        std::filesystem::file_time_type newestTime = std::filesystem::file_time_type::min();
        for (const auto& candidate : candidates) {
            const auto time = std::filesystem::last_write_time(candidate, error);
            if (error || time <= newestTime) continue;
            newest = candidate;
            newestTime = time;
        }
        return newest;
    }

    /// Splits "name:value". The value of some settings contains the separator, so only the first one counts.
    bool parse(std::string_view line, std::string_view& name, std::string_view& value) {
        if (line.ends_with('\r')) line.remove_suffix(1);
        const size_t separator = line.find(':');
        if (separator == std::string_view::npos) return false;
        name = line.substr(0, separator);
        value = line.substr(separator + 1);
        return true;
    }

    Values readValues(const std::filesystem::path& file) {
        Values values;
        std::ifstream input(file, std::ios::binary);
        for (std::string line; std::getline(input, line);) {
            std::string_view name;
            std::string_view value;
            if (parse(line, name, value)) values.emplace(name, value);
        }
        return values;
    }

    /// Replaces the given values and leaves everything else of the file as it is, down to the ends of lines.
    /// Returns the values that were there before.
    Values replaceValues(const std::filesystem::path& file, const Values& wanted) {
        const std::string before = Files::read(file);
        std::string after;
        after.reserve(before.size());
        Values replaced;

        for (size_t start = 0; start < before.size();) {
            size_t end = before.find('\n', start);
            end = end == std::string::npos ? before.size() : end + 1;
            const std::string_view line(before.data() + start, end - start);
            start = end;

            std::string_view name;
            std::string_view value;
            const std::string_view text = line.substr(0, line.find_last_not_of("\r\n") + 1);
            const auto change = parse(text, name, value) ? wanted.find(name) : wanted.end();
            if (change == wanted.end() || change->second == value) {
                after += line;
                continue;
            }
            replaced.emplace(name, value);
            after.append(name).append(":").append(change->second).append(line.substr(text.size()));
        }

        if (!replaced.empty()) Files::write(file, after);
        return replaced;
    }

    template <typename Change>
    GameSettings::Result change(Change&& change) {
        using enum GameSettings::Result;
        if (Game::getState() != Game::State::Closed) return GameOpen;

        const std::filesystem::path options = findOptions();
        if (options.empty()) return NeverStarted;
        try {
            change(options);
            return Done;
        } catch (const std::exception&) {
            return Failed;
        }
    }
}

bool GameSettings::areLight() {
    std::error_code error;
    return std::filesystem::exists(savedValues(), error);
}

GameSettings::Result GameSettings::useLight() {
    return change([](const std::filesystem::path& options) {
        if (areLight()) return; // The values on disk are not the ones of the player any more

        Values wanted;
        for (const Setting& setting : lightSettings) wanted.emplace(setting.name, setting.light);

        // Written before anything is changed, so that the settings of the player are never lost
        const Values current = readValues(options);
        std::string saved;
        for (const auto& [name, light] : wanted) {
            if (const auto value = current.find(name); value != current.end()) saved += name + ":" + value->second + "\n";
        }
        Files::write(savedValues(), saved);

        try {
            replaceValues(options, wanted);
        } catch (...) {
            std::filesystem::remove(savedValues());
            throw;
        }
    });
}

GameSettings::Result GameSettings::restore() {
    return change([](const std::filesystem::path& options) {
        replaceValues(options, readValues(savedValues()));
        std::filesystem::remove(savedValues());
    });
}
