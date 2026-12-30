#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <optional>
#include <random>
#include <string>

#include "../HUDModule.hpp"
#include "Events/Input/KeyEvent.hpp"

// Help and ideas for a survival world. Like the other plugins, they know nothing of the game that is running: the player tells
// them what they need.

/// Where to dig.
class OreGuide : public HUDModule {
public:
    OreGuide() : HUDModule(110, "Ore Guide", "The best height for each ore: diamond, iron, gold...", IDR_BLOCK_PNG, "", {"diamond", "mining", "height", "y"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
};

/// Where a portal comes out on the other side.
class PortalCalculator : public HUDModule {
public:
    PortalCalculator() : HUDModule(111, "Portal Calculator", "Write the place of your portal: it tells you where to build\nthe other one.", IDR_COORDINATES_PNG, "", {"nether", "coordinates", "portal"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
};

/// Something to do when the player does not know what to do.
class Challenges : public HUDModule {
    std::atomic<bool> isAsked = false;
    int current = -1;
    std::minstd_rand random{std::random_device{}()};

    void onKey(KeyEvent& event);

public:
    Challenges() : HUDModule(112, "Challenges", "Gives you an idea or a challenge when you do not know what\nto do.", IDR_COMBO_PNG, "", {"idea", "bored", "goal", "random"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// A stopwatch with the steps of a speedrun.
class SpeedrunTimer : public HUDModule {
    using Clock = std::chrono::steady_clock;

    std::atomic<int> nextAsked = 0;
    std::atomic<bool> resetAsked = false;
    std::optional<Clock::time_point> start;
    std::vector<float> steps; ///< When each one ended, in seconds

    void onKey(KeyEvent& event);

public:
    SpeedrunTimer() : HUDModule(113, "Speedrun Timer", "A stopwatch with steps: the Nether, the fortress, the\ndragon. It keeps your best time.", IDR_TIME_PNG, "", {"stopwatch", "splits", "any%", "dragon"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// Things to do, crossed out with a key.
class Checklist : public HUDModule {
    std::atomic<int> asked = 0;
    std::atomic<bool> resetAsked = false;

    void onKey(KeyEvent& event);

public:
    Checklist() : HUDModule(116, "Checklist", "A list of things to do. A key crosses out the next one.", IDR_LIST_PNG, "", {"todo", "goals", "tasks", "notes"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// How many keys the player pressed.
class KeyCounter : public HUDModule {
    std::atomic<int> keys = 0;

    void onKey(KeyEvent& event) {
        if (event.getAction() == ActionType::Pressed) ++keys;
    }

public:
    KeyCounter() : HUDModule(115, "Key Counter", "How many keys you have pressed since the game started.", IDR_KEYBOARD_PNG, "", {"keyboard", "stats", "press"}) {}

protected:
    std::string getDisplayValue() override { return std::to_string(keys.load()); }
    void customConfig() override { setDef("text", std::string("Keys: {value}")); }
    void customInit() override { Listen(this, KeyEvent, &KeyCounter::onKey) }
    void customCleanup() override { Deafen(this, KeyEvent, &KeyCounter::onKey) }
};
