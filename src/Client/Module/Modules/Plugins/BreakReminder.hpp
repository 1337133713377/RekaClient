#pragma once

#include <algorithm>
#include <chrono>
#include <format>

#include "../Module.hpp"
#include "Client.hpp"
#include "Client/Language/Language.hpp"
#include "Events/Render/RenderEvent.hpp"

/// Says from time to time that a break would do good.
class BreakReminder : public Module {
    using Clock = std::chrono::steady_clock;
    Clock::time_point start, last; ///< When the plugin was enabled, and when it spoke

    void onRender(RenderEvent& event) {
        const auto now = Clock::now();
        if (now - last < std::chrono::minutes(static_cast<int>(std::max(5.f, getOps<float>("minutes"))))) return;
        last = now;
        FlarialGUI::Notify(std::format("{} {} {}", Language::pick("You have been playing for", "Tu joues depuis"), std::chrono::duration_cast<std::chrono::minutes>(now - start).count(), Language::pick("minutes: take a break, drink some water!", "minutes : fais une pause et bois de l'eau !")));
    }

public:
    BreakReminder() : Module("Break Reminder", "Tells you from time to time to rest your eyes and to drink\nsome water.", IDR_HEART_PNG, "", false, {"pause", "rest", "health", "water"}) {}

    void onEnable() override {
        start = last = Clock::now();
        Listen(this, RenderEvent, &BreakReminder::onRender)
        Module::onEnable();
    }
    void onDisable() override {
        Deafen(this, RenderEvent, &BreakReminder::onRender)
        Module::onDisable();
    }
    void defaultConfig() override {
        Module::defaultConfig("core");
        setDef("minutes", 45.f);
    }
    void settingsRender(float settingsOffset) override {
        initSettingsPage();
        addHeader("Main");
        addSlider("Every", "In minutes.", "minutes", 180.f, 5.f);
        FlarialGUI::UnsetScrollView();
        resetPadding();
    }
};
