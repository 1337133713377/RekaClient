#pragma once

#include <memory>
#include <vector>

#include "Hooks/Hook.hpp"
#include "Hooks/Input/MouseHook.hpp"
#include "Hooks/Render/DirectX/DXGI/SwapchainHook.hpp"
#include "Hooks/Visual/getFovHook.hpp"
#include "Hooks/Game/OnSuspend.hpp"
#include "Hooks/Game/OnDeviceLost.hpp"

class HookManager {
public:
    static std::vector<std::shared_ptr<Hook>> hooks;

    template<typename T, typename... ArgsT>
    static void addHook(ArgsT... args) {
        auto hookPtr = std::make_shared<T>(args...);
        hooks.emplace_back(hookPtr);
    }

    /// Installs the hooks that the running game version supports. The signatures must be loaded already.
    static void initialize();

    static void terminate();

private:
    /// Drawing over the game. Works with every version.
    static void addRenderHooks();

    /// Reading the keyboard and the mouse. Works with every version.
    static void addInputHooks();

    /// The short list of game functions known in the versions compiled with Clang.
    static void addVerifiedHooks();

    /// Everything else, for the versions covered by the complete tables.
    static void addFullHooks();
};
