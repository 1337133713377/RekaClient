#pragma once

#include <array>

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"

/// The time that each picture takes: a high bar is a stutter.
class FpsGraph : public Module {
    std::array<float, 120> frames{}; ///< In milliseconds
    size_t next = 0;

    void onRender(RenderEvent& event);

public:
    FpsGraph() : Module("FPS Graph", "Draws the time that each picture takes.\nA high bar is a stutter.", IDR_FPS_PNG, "", false, {"frametime", "stutter", "stats"}) {}

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;
};
