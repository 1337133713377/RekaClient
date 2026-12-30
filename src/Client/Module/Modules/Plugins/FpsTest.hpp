#pragma once

#include <atomic>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "../HUDModule.hpp"
#include "Events/Input/KeyEvent.hpp"

/// Measures the pictures per second for a while, and compares them with the last test.
class FpsTest : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<bool> isAsked = false; ///< By the thread of the window. The rest belongs to the one that draws
    std::vector<float> frames;         ///< How long each one took, in milliseconds
    std::optional<Clock::time_point> start;
    Clock::time_point last;
    std::string result;

    void finish();
    void onKey(KeyEvent& event);

public:
    FpsTest() : HUDModule(80, "FPS Test", "Measures your FPS for a while, then compares them with the last test.\nStay at the same place and look at the same thing both times.",
                          IDR_FPS_PNG, "", {"benchmark", "performance", "stats"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};
