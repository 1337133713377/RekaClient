#pragma once

#include <chrono>
#include <optional>
#include <string>

/// A message that rises from the bottom of the window, stays a few seconds, then goes back.
struct Notification {
    std::wstring text;
    float shown = 0; ///< From 0, just under the window, to 1, at its place
    std::optional<std::chrono::steady_clock::time_point> arrival;
};
