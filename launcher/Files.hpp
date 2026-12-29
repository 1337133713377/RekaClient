#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace Files {
    std::filesystem::path localAppData();
    std::filesystem::path roamingAppData();

    /// The folder that the client uses in the game as well: settings, scripts, logs.
    std::filesystem::path dataFolder();

    /// Both throw when they fail.
    std::string read(const std::filesystem::path& file);
    void write(const std::filesystem::path& file, std::string_view content); ///< Never leaves half of a file

    /// Copies the library, which is stored inside the launcher, to the data folder. Throws when it fails.
    std::filesystem::path extractClient();
}
