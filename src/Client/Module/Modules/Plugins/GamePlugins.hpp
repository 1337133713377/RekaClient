#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <optional>
#include <random>
#include <string>

#include "../HUDModule.hpp"
#include "Events/Input/KeyEvent.hpp"
#include "Events/Input/MouseEvent.hpp"

// The keys and the clicks arrive on the thread of the window, and the rest happens on the one that draws: the first one only
// leaves a mark that the other one finds.

/// A number that the player changes with two keys: wins, deaths, diamonds...
class Counter : public HUDModule {
    std::atomic<int> asked = 0;

    void onKey(KeyEvent& event);

public:
    Counter() : HUDModule(90, "Counter", "Counts what you want with two keys: your wins, your deaths,\nyour diamonds...", IDR_COMBO_PNG, "", {"wins", "score", "deaths", "kills"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// How fast the player clicks during a few seconds.
class ClickTest : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<bool> isAsked = false;
    std::atomic<int> clicks = 0;
    int clicksBefore = 0;
    bool isReady = false;                  ///< The time starts with the first click
    std::optional<Clock::time_point> start;
    std::string result;

    void onKey(KeyEvent& event);
    void onMouse(MouseEvent& event);

public:
    ClickTest() : HUDModule(91, "Click Test", "Measures how fast you click: press the key, then click as\nfast as you can.", IDR_CURSOR_PNG, "", {"cps", "clicks", "speed"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// How long the player takes to react.
class ReactionTest : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<bool> isAsked = false;
    std::atomic<Clock::rep> answer = 0; ///< When the player clicked, or 0
    std::optional<Clock::time_point> signal;
    bool isShown = false;
    std::string result;
    std::minstd_rand random{std::random_device{}()};

    void onKey(KeyEvent& event);
    void onMouse(MouseEvent& event);

public:
    ReactionTest() : HUDModule(92, "Reaction Test", "Measures your reflexes: press the key, wait for the signal,\nthen click.", IDR_SPEED_PNG, "", {"reflex", "ping", "speed"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// Chance decides.
class Dice : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<bool> isAsked = false;
    std::optional<Clock::time_point> stop, nextFace;
    std::string face;
    std::minstd_rand random{std::random_device{}()};

    void onKey(KeyEvent& event);
    std::string roll();

public:
    Dice() : HUDModule(93, "Dice", "Rolls a dice or flips a coin: who starts, who goes into the\ncave...", IDR_BLOCK_PNG, "", {"random", "coin", "flip", "roll"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};
