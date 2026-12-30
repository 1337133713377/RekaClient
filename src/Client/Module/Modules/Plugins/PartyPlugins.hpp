#pragma once

#include <atomic>
#include <random>
#include <string>
#include <vector>

#include "../HUDModule.hpp"
#include "Decoration.hpp"
#include "Events/Input/KeyEvent.hpp"
#include "Overlay.hpp"

/// To celebrate a win.
class Fireworks : public Decoration {
    struct Spark {
        ImVec2 place, speed; ///< In heights of the screen, and per second
        float age, life;
        ImU32 color;
    };
    struct Rocket {
        float x, y, top;
        float wait; ///< In seconds, before it goes
    };

    std::atomic<bool> isAsked = false;
    std::vector<Rocket> rockets;
    std::vector<Spark> sparks;
    std::minstd_rand random{std::random_device{}()};

    void onKey(KeyEvent& event);

public:
    Fireworks() : Decoration("Fireworks", "Fireworks on your screen when you press a key: for a win,\na diamond, a birthday...", IDR_COMBO_PNG, {"party", "celebrate", "win", "rocket"}) {}

protected:
    void draw(ImVec2 screen, float passed) override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};

/// The time, with hands.
class AnalogClock : public Overlay {
public:
    AnalogClock() : Overlay(118, "Analog Clock", "A round clock with hands.", IDR_TIME_PNG, {"time", "hour", "watch"}) {}

protected:
    Vec2<float> shape() override { return Vec2<float>(0.14f, 0.14f); }
    void draw(const Area& area) override;
    void customConfig() override;
    void customSettings() override;
    void customColors() override;
};

/// How many days are left before something.
class DaysUntil : public HUDModule {
public:
    DaysUntil() : HUDModule(117, "Days Until", "How many days are left before a date: your birthday, the\nholidays, an update...", IDR_TIME_PNG, "", {"date", "birthday", "event", "christmas"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
};
