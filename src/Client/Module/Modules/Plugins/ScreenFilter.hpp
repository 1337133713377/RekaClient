#pragma once

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"

/// A transparent color over the whole picture. It costs almost nothing, unlike the effects that change each pixel.
class ScreenFilter : public Module {
    void onRender(RenderEvent& event);

public:
    ScreenFilter() : Module("Screen Filter", "A light color over the game: warm for the evening, cold,\ndark, or with dark corners like in a film.", IDR_SATURATION_PNG, "", false, {"night light", "blue light", "vignette", "dark"}) {}

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;
};
