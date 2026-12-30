#pragma once

#include <chrono>
#include <memory>
#include <vector>

#include "Overlay.hpp"

/// Bars that dance with what the PC plays.
class MusicVisualizer : public Overlay {
    class Listener;
    std::shared_ptr<Listener> listener; ///< It may still be opening the sound card when the plugin goes away
    std::vector<float> bars, tops;
    std::chrono::steady_clock::time_point last, nextTry;

public:
    MusicVisualizer();

protected:
    Vec2<float> shape() override { return Vec2<float>(0.42f, 0.11f); }
    void update() override;
    void draw(const Area& area) override;
    void customConfig() override;
    void customSettings() override;
    void customColors() override;
    void customInit() override;
    void customCleanup() override;
};
