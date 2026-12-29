#pragma once

#include <atomic>
#include <string>

#include "../Module.hpp"
#include "Events/Game/TickEvent.hpp"
#include "Events/Render/SetTopScreenNameEvent.hpp"

class ModernKeybindHandling : public Module {
    int forwardKey = 'W';
    int backKey = 'S';
    int leftKey = 'A';
    int rightKey = 'D';
    int jumpKey = VK_SPACE;
    int sneakKey = VK_SHIFT;
    int sprintKey = VK_CONTROL;

    std::string lastScreen;
    /// From the moment a screen closes until every movement key has been released.
    std::atomic<bool> isRestoring = false;

    /// True when the player asked to keep moving after this screen.
    bool shouldRestoreAfter(const std::string& screen);

    /// Gives the keys held at the moment to the game. Returns false when there are none.
    bool applyHeldKeys();

public:
    ModernKeybindHandling() : Module("Modern Handling",
    "Fixes the keybind issue where movement doesn't resume after exiting GUI screens while holding keys.",
    IDR_KEYBOARD_PNG, "")
    {
    }

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;

    void onTick(TickEvent& event);
    void onSetTopScreenName(SetTopScreenNameEvent& event);
};
