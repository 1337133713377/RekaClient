#pragma once

#include "Decoration.hpp"

/// Colors that run around the screen, like behind the keyboard of a gaming PC.
class RgbBorder : public Decoration {
    float turns = 0;

public:
    RgbBorder() : Decoration("RGB Border", "Colors that run around your screen.", IDR_RGB_PNG, {"rainbow", "chroma", "led", "frame"}) {}

protected:
    void draw(ImVec2 screen, float passed) override;
    void customConfig() override;
    void customSettings() override;
};
