#pragma once

#include <algorithm>
#include <chrono>
#include <format>
#include <string>

#include "../HUDModule.hpp"
#include "Client.hpp"

/// Counts the moments when the game stops for an instant. The average number of FPS does not show them.
class StutterCounter : public HUDModule {
    std::chrono::steady_clock::time_point last;
    float usual = 0; ///< How long a picture takes, in milliseconds
    float longest = 0;
    int count = 0;

public:
    StutterCounter() : HUDModule(96, "Stutter Counter", "Counts the moments when your game freezes for an instant,\nand shows the longest one.", IDR_SLOWLY_PNG, "", {"lag", "freeze", "fps", "stats"}) {}

protected:
    std::string getDisplayValue() override {
        const auto now = std::chrono::steady_clock::now();
        const float frame = std::chrono::duration<float, std::milli>(now - last).count();
        last = now;
        // More than a second is a menu or another window. A picture is late when it takes three times longer than the others.
        if (SDK::getCurrentScreen() == "hud_screen" && frame < 1000) {
            if (usual > 0 && frame > std::max(getOps<float>("limit"), 3 * usual)) {
                count++;
                longest = std::max(longest, frame);
            } else usual = usual > 0 ? usual + (frame - usual) * 0.05f : frame;
        }
        return count == 0 ? "0" : std::format("{} (up to {:.0f} ms)", count, longest);
    }
    void customConfig() override {
        setDef("text", std::string("Stutters: {value}"));
        setDef("limit", 40.f);
    }
    void customSettings() override {
        addHeader("Stutters");
        addSlider("Shortest One", "In milliseconds.", "limit", 200.f, 20.f);
        addButton("Start Again", "Back to 0.", "reset", [this] { count = 0, longest = 0; });
        extraPadding();
        addHeader("Main");
    }
    void customInit() override { last = {}, usual = 0; }
};
