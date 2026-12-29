#pragma once

#include <Windows.h>
#include <array>

#include "../Hook.hpp"

/// Fires KeyEvent for the keys the game is about to receive.
/// What a listener cancels never reaches the game.
class KeyHook : public Hook {
public:
    KeyHook();

    /// Only needed up to 1.21.11x: the later versions read the keyboard from the messages of their window.
    void enableHook() override;

    /// Handles a message of the game window. Returns true when the game must not see it.
    static bool handle(UINT message, WPARAM wParam, LPARAM lParam);

    /// True while the key is physically held, whether or not the game was told about it.
    [[nodiscard]] static bool isHeld(int key) {
        return key >= 0 && key < static_cast<int>(keys.size()) && keys[key];
    }

private:
    using Feed = void(__fastcall *)(int key, bool held);
    static inline Feed funcOriginal = nullptr;
    static void feedCallback(int key, bool held);

    /// Remembers the state of the key and fires the event. Returns true when a listener cancelled it.
    static bool dispatch(int key, bool held);

    static inline std::array<bool, 256> keys{};
    /// Keys that went down without the game being told.
    static inline std::array<bool, 256> hidden{};
};
