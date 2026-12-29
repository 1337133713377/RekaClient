#pragma once

#include "../Hook.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"

/// The game keeps the cursor inside its window. This one keeps it in the middle, so that it cannot reach another window.
class TabOutFixHook : public Hook {
    static inline decltype(&ClipCursor) original = nullptr;

    static BOOL WINAPI clipCursor(const RECT* area) {
        const HWND window = GetActiveWindow();
        if (area == nullptr || window == nullptr || ClickGUI::menuOpen) return original(area);

        RECT client;
        GetClientRect(window, &client);
        POINT middle{client.right / 2, client.bottom / 2};
        ClientToScreen(window, &middle);

        const RECT point{middle.x, middle.y, middle.x, middle.y};
        return original(&point);
    }

public:
    TabOutFixHook() : Hook("TabOutFixHook", 0) {}

    void enableHook() override {
        manualHook(reinterpret_cast<void*>(&ClipCursor), reinterpret_cast<void*>(&clipCursor), reinterpret_cast<void**>(&original));
    }
};
