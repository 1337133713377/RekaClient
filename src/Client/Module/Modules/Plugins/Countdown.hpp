#pragma once

#include <atomic>
#include <chrono>
#include <optional>
#include <string>

#include "../HUDModule.hpp"
#include "Events/Input/KeyEvent.hpp"

/// Counts the time that is left, then tells it.
class Countdown : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<bool> isAsked = false; ///< By the thread of the window. The rest belongs to the one that draws
    std::optional<Clock::time_point> end;
    std::optional<Clock::time_point> finished;

    void onKey(KeyEvent& event);

public:
    Countdown() : HUDModule(83, "Countdown", "Counts the time that is left: for a game, a pause or a meal\nin the oven.", IDR_TIME_PNG, "", {"timer", "alarm"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};
