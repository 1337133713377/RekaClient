#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

/// The language of the menu. The code and the settings stay in English: the texts are only translated when they are drawn.
namespace Language {
    /// "English", "Français", or anything else for the language of Windows.
    void choose(std::string_view name);
    [[nodiscard]] bool isFrench();

    /// The text in the language of the player, or the same one when it has no translation. It stays valid.
    [[nodiscard]] const std::string& of(const std::string& text);
    /// For the texts that are made of several pieces.
    [[nodiscard]] inline const char* pick(const char* english, const char* french) { return isFrench() ? french : english; }

    const std::vector<std::pair<std::string_view, std::string_view>>& french(); ///< In French.cpp
}
