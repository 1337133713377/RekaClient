//
// Created by Leslie on 12/31/2025.
//
#pragma once

#include <Windows.h>

#include "../Hook.hpp"

/// Puts our procedure in front of the one of the game window, to see its messages first: the keyboard, and the mouse
/// too when MouseHook has nothing to hook in this game version.
class UnicodeWndProcHack : public Hook {
    static inline WNDPROC g_realWndProc = nullptr;

    static LRESULT CALLBACK MasterWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

public:
    UnicodeWndProcHack() : Hook("UnicodeWndProcHack", 0) {}

    void enableHook() override;

    /// Gives the window back to the game, and waits until none of its messages is being handled here any more.
    /// Returns false when another program has put its own procedure in front of ours. It still calls ours, so this DLL
    /// has to stay in memory.
    [[nodiscard]] static bool restore();
};
