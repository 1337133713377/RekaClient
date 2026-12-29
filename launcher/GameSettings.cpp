#include "GameSettings.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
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
        Setting{"gfx_bubble_particles", "0"},
    };
    constexpr std::string_view distanceSetting = "gfx_viewdistance"; ///< In blocks

    using Values = std::map<std::string, std::string, std::less<>>;

    std::filesystem::path savedValues() { return Files::dataFolder() / L"game-settings.txt"; } ///< The ones of the player
    std::filesystem::path savedChoice() { return Files::dataFolder() / L"performance.txt"; }

    std::optional<int> toNumber(const std::string_view text) {
        int number = 0;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
        return error == std::errc{} && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
    }

    std::string toText(const Values& values) {
        std::string text;
        for (const auto& [name, value] : values) text += name + ":" + value + "\n";
        return text;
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
    void replaceValues(const std::filesystem::path& file, const Values& wanted) {
        const std::string before = Files::read(file);
        std::string after;
        after.reserve(before.size());
        bool isChanged = false;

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
            isChanged = true;
            after.append(name).append(":").append(change->second).append(line.substr(text.size()));
        }

        if (isChanged) Files::write(file, after);
    }

    template <typename Change>
    GameSettings::Result change(Change&& change) {
        using enum GameSettings::Result;
        if (Game::getState() != Game::State::Closed) return GameOpen;

        const std::filesystem::path options = GameSettings::findOptions();
        if (options.empty()) return NeverStarted;
        try {
            change(options);
            return Done;
        } catch (const std::exception&) {
            return Failed;
        }
    }
}

/// The game keeps one file per account: the last one written is the one of the player.
std::filesystem::path GameSettings::findOptions() {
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

GameSettings::Wanted GameSettings::wanted() {
    Wanted wanted;
    const Values values = readValues(savedChoice());
    const auto read = [&](const std::string_view name) {
        const auto found = values.find(name);
        return found != values.end() ? toNumber(found->second) : std::nullopt;
    };
    std::error_code error;
    // Before 1.6.0 there was nothing else than the light settings, and no file for the choice
    wanted.light = values.empty() ? std::filesystem::exists(savedValues(), error) : read("light") == 1;
    if (const auto chunks = read("chunks"); chunks && *chunks > 0) wanted.chunks = std::clamp(*chunks, smallestDistance, largestDistance);
    return wanted;
}

GameSettings::Result GameSettings::apply(const Wanted& wanted) {
    return change([&](const std::filesystem::path& options) {
        const Values current = readValues(options);
        const Values before = readValues(savedValues()); // What the player had, for all that is changed already
        const auto ofPlayer = [&](const std::string_view name) -> const std::string* {
            if (const auto value = before.find(name); value != before.end()) return &value->second;
            const auto value = current.find(name);
            return value != current.end() ? &value->second : nullptr;
        };

        Values changes = before; // Everything goes back to what it was, except for what is wanted
        Values kept;
        const auto want = [&](const std::string_view name, const std::string& value) {
            const std::string* original = ofPlayer(name);
            if (original == nullptr) return; // This version of the game does not have it
            kept.insert_or_assign(std::string(name), *original);
            changes.insert_or_assign(std::string(name), value);
        };
        if (wanted.light) for (const Setting& setting : lightSettings) want(setting.name, std::string(setting.light));
        if (wanted.chunks > 0) {
            // It is a limit: the player may already have less
            const std::string* original = ofPlayer(distanceSetting);
            const auto blocks = original ? toNumber(*original) : std::nullopt;
            if (blocks) want(distanceSetting, std::to_string(std::min(*blocks, wanted.chunks * 16)));
        }

        // Written before anything is changed, so that the settings of the player are never lost
        Values all = kept;
        all.insert(before.begin(), before.end());
        if (!all.empty()) Files::write(savedValues(), toText(all));
        try {
            replaceValues(options, changes);
        } catch (...) {
            if (before.empty()) std::filesystem::remove(savedValues());
            else Files::write(savedValues(), toText(before));
            throw;
        }
        if (kept.empty()) std::filesystem::remove(savedValues());
        else Files::write(savedValues(), toText(kept));
        Files::write(savedChoice(), std::string("light:") + (wanted.light ? "1" : "0") + "\nchunks:" + std::to_string(wanted.chunks) + "\n");
    });
}
