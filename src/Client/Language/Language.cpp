#include "Language.hpp"

#include <atomic>
#include <unordered_map>

#include <windows.h>

namespace Language {
namespace {
    bool isWindowsInFrench() {
        static const bool answer = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
        return answer;
    }

    std::atomic<bool> speaksFrench = isWindowsInFrench();
}

void choose(const std::string_view name) { speaksFrench = name == "Français" || (name != "English" && isWindowsInFrench()); }

bool isFrench() { return speaksFrench; }

const std::string& of(const std::string& text) {
    if (!speaksFrench) return text;
    static const auto texts = [] {
        std::unordered_map<std::string_view, std::string> list;
        for (const auto& [english, translation] : french()) list.emplace(english, translation);
        return list;
    }();
    const auto found = texts.find(text);
    return found == texts.end() ? text : found->second;
}
}
