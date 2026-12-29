#pragma once

#include "../Hook.hpp"

/// Fires MouseEvent for the clicks, the wheel and the movements the game is about to receive.
/// What a listener cancels never reaches the game.
class MouseHook : public Hook {
public:
    MouseHook();

    void enableHook() override;

    /// False when the mouse input of this game version is not hooked. The messages of the game window are then the only
    /// source of mouse events, see UnicodeWndProcHack.
    [[nodiscard]] static bool isActive();

private:
    // Up to 1.21.11x
    using FeedLegacy = void(__fastcall *)(void *device, char button, char state, short x, short y, short movementX,
                                          short movementY, char a8);
    static inline FeedLegacy feedLegacyOriginal = nullptr;
    static void feedLegacyCallback(void *device, char button, char state, short x, short y, short movementX,
                                   short movementY, char a8);

    // From 1.21.12x to 1.26.6x
    using InputHandlerTick = void *(__fastcall *)(void *self, void *a2, void *a3, void *a4);
    static inline InputHandlerTick inputHandlerTickOriginal = nullptr;
    static void *inputHandlerTickCallback(void *self, void *a2, void *a3, void *a4);

    // 1.26.7x
    using Feed = void(__fastcall *)(void *device, char button, char state, short x, short y, short movementX,
                                    short movementY, int a8, char a9);
    static inline Feed feedOriginal = nullptr;
    static void feedCallback(void *device, char button, char state, short x, short y, short movementX,
                             short movementY, int a8, char a9);

    /// The device of the mouse itself. The game also has one device for each finger or pen.
    static inline void *mainDevice = nullptr;
    static inline bool installed = false;
};
