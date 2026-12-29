#pragma once

#include <filesystem>

/// The graphics settings that the game keeps in options.txt.
/// The ones that cost the most can be replaced by light ones, and put back later.
namespace GameSettings {
    enum class Result {
        Done,
        GameOpen,    ///< The game writes this file when it closes: a change made before that would be lost
        NeverStarted, ///< The game has not created its settings yet
        Failed
    };

    /// options.txt, for the account that played last. Empty when the game has never been started.
    std::filesystem::path findOptions();

    /// True when the light settings are in place.
    bool areLight();

    /// Uses the light settings, and remembers the ones of the player.
    Result useLight();

    /// Puts back the settings that the player had.
    Result restore();
}
