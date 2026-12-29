#pragma once

#include <windows.h>

class WindowManager {
public:
    static WindowManager& instance();

    [[nodiscard]] HWND getWindow() const { return window; }

    /// Looks for the window of the game. Waits for it when the client is loaded before the game is ready.
    void findGameWindow();

    /// Puts the cursor in the middle of the game each time a screen opens or closes, if the user wants it.
    void centerCursor();

    WindowManager(const WindowManager&) = delete;
    WindowManager& operator=(const WindowManager&) = delete;

private:
    WindowManager() = default;

    HWND window = nullptr;
    bool wasPlaying = false;
};
