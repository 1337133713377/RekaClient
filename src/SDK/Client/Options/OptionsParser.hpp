#pragma once

#include <map>
#include <string>

/// Reads the settings of the game from its options.txt.
class OptionsParser {
public:
    std::map<std::string, std::string> options;

    std::map<std::string, std::string> parseOptionsFile();

    /// Key bound to an action such as "key.forward". 0 when it is not on the keyboard, defaultKey when the file has no
    /// such action.
    [[nodiscard]] int getKey(const std::string& action, int defaultKey) const;
};
