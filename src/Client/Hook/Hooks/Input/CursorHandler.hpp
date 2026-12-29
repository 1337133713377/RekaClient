#pragma once

#include <Windows.h>

#include "../../../Client.hpp"

/// Hides and shows the cursor of the game window.
/// Windows keeps the cursor state per thread: call these on the thread of the window, or they have no effect.
///
/// Windows also counts the calls to ShowCursor instead of storing a state. The game expects one call to be enough
/// to hide or show the cursor, so the counter has to be left at exactly -1 (hidden) or 0 (shown).
namespace CursorHandler {
    /// Gives the mouse to the game: the cursor is hidden and locked to the middle of the window.
    inline void grabCursor() {
        RECT area{};
        if (Client::window == nullptr || !GetClientRect(Client::window, &area)) return;

        POINT center{(area.left + area.right) / 2, (area.top + area.bottom) / 2};
        ClientToScreen(Client::window, &center);
        const RECT lock{center.x, center.y, center.x, center.y};

        ClipCursor(&lock);
        SetCapture(Client::window);

        int count = ShowCursor(FALSE);
        while (count > -1) count = ShowCursor(FALSE);
        while (count < -1) count = ShowCursor(TRUE);
    }

    /// Gives the mouse back to the player.
    inline void releaseCursor() {
        ClipCursor(nullptr);
        ReleaseCapture();

        int count = ShowCursor(TRUE);
        while (count < 0) count = ShowCursor(TRUE);
        while (count > 0) count = ShowCursor(FALSE);
    }
}
