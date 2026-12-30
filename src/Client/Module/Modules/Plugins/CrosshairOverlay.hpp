#pragma once

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"

/// A crosshair drawn over the one of the game.
class CrosshairOverlay : public Module {
    void onRender(RenderEvent& event);

public:
    CrosshairOverlay() : Module("Crosshair Overlay", "Draws a crosshair of your own over the one of the game.\nCross, dot, circle, T or arrow, with any color.", IDR_CROSSHAIR_PNG, "", false, {"aim", "dot", "reticle"}) {}

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;
};
