#pragma once

#include <array>

#include "Overlay.hpp"

/// The time that each picture takes: a high bar is a stutter.
class FpsGraph : public Overlay {
    std::array<float, 120> frames{}; ///< In milliseconds
    size_t next = 0;

public:
    FpsGraph() : Overlay(81, "FPS Graph", "Draws the time that each picture takes.\nA high bar is a stutter.", IDR_FPS_PNG, {"frametime", "stutter", "stats"}) {}

protected:
    Vec2<float> shape() override { return Vec2<float>(0.34f, 0.1f); }
    void update() override;
    void draw(const Area& area) override;
    void customConfig() override;
    void customSettings() override;
    void customColors() override;
};
