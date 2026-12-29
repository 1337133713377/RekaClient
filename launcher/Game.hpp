#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include <windows.h>

/// The game as seen from the outside.
namespace Game {
    enum class State {
        Closed,
        Starting,    ///< The process exists, but its window does not
        Ready,
        ClientInside, ///< Rekaclient is already loaded
        OtherClient,  ///< Another client is loaded: both would change the same functions
        NoAccess      ///< It runs as an administrator, unlike the launcher
    };

    State getState();

    /// Asks Windows to start the game, whichever way it was installed.
    bool start();

    /// Loads the library into the game. Returns an error for the log when it fails.
    std::optional<std::wstring> inject(const std::filesystem::path& library);
}
