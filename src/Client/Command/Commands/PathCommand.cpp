#include "PathCommand.hpp"

#include <array>
#include <filesystem>
#include <string_view>
#include <utility>

#include <Utils/PlatformUtils.hpp>
#include <Utils/Utils.hpp>

namespace {
    /// Folders by a part of the word that opens them.
    constexpr auto folders = std::to_array<std::pair<std::string_view, std::string_view>>({
        {"skin", "Skins"},
        {"config", "Config"},
        {"crosshair", "Crosshairs"},
        {"log", "logs"},
        {"message", "MessageLogger"},
        {"chat", "MessageLogger"},
        {"script", "Scripts"},
        {"geo", "Geometry"},
        {"asset", "assets"},
    });
}

void PathCommand::execute(const std::vector<std::string>& args) {
    std::filesystem::path folder = Utils::getClientPath();
    if (!args.empty()) {
        const std::string word = String::toLower(args[0]);
        for (const auto& [part, name] : folders) {
            if (!word.contains(part)) continue;
            folder /= name;
            break;
        }
    }

    std::error_code error;
    std::filesystem::create_directories(folder, error);
    PlatformUtils::openFolder(folder);
    addCommandMessage("Opened the folder {}.", folder.filename().string());
}
