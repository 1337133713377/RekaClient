#include "OptionsParser.hpp"

#include <charconv>
#include <filesystem>
#include <fstream>

#include <Utils/Logger/Logger.hpp>
#include <Utils/PlatformUtils.hpp>
#include <ShlObj.h>
#include <KnownFolders.h>
#include <winrt/Windows.Storage.h>

namespace {
    constexpr const char* optionsFile = "games/com.mojang/minecraftpe/options.txt";

    /// Each account has its own folder. The one in use is the one whose options were written last.
    std::filesystem::path findNewestOptions(const std::filesystem::path& users) {
        std::filesystem::path newest;
        std::filesystem::file_time_type newestTime;

        std::error_code error;
        for (std::filesystem::directory_iterator user(users, error), end; user != end; user.increment(error)) {
            std::error_code missing;
            const std::filesystem::path file = user->path() / optionsFile;
            const auto time = std::filesystem::last_write_time(file, missing);
            if (missing || (!newest.empty() && time <= newestTime)) continue;

            newest = file;
            newestTime = time;
        }
        return newest;
    }

    std::filesystem::path findOptions() {
        if (PlatformUtils::isUWP()) {
            return std::filesystem::path(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()) / optionsFile;
        }

        std::filesystem::path options;
        wchar_t* appData = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData))) {
            options = findNewestOptions(std::filesystem::path(appData) / "Minecraft Bedrock" / "Users");
        }
        CoTaskMemFree(appData);

        // Some launchers keep the data of the game next to it
        std::error_code error;
        if (options.empty()) options = findNewestOptions(std::filesystem::current_path(error) / "Minecraft Bedrock" / "Users");
        return options;
    }
}

std::map<std::string, std::string> OptionsParser::parseOptionsFile() {
    const std::filesystem::path path = findOptions();
    std::ifstream file(path);
    if (!file.is_open()) {
        Logger::warn("The options of the game were not found, the default keys are used");
        return options;
    }

    std::string line;
    while (std::getline(file, line)) {
        const size_t separator = line.find(':');
        if (separator != std::string::npos) options[line.substr(0, separator)] = line.substr(separator + 1);
    }
    return options;
}

int OptionsParser::getKey(const std::string& action, int defaultKey) const {
    const auto scheme = options.find("ctrl_fullkeyboardgameplay");
    const bool isFullKeyboard = scheme != options.end() && scheme->second == "1";

    const auto option = options.find((isFullKeyboard ? "keyboard_type_1_" : "keyboard_type_0_") + action);
    if (option == options.end()) return defaultKey;

    // Buttons of the mouse are negative
    int key = 0;
    const std::string& value = option->second;
    std::from_chars(value.data(), value.data() + value.size(), key);
    return key > 0 && key < 256 ? key : 0;
}
