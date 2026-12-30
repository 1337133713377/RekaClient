#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <format>
#include <string>

#include "../HUDModule.hpp"
#include "Events/Input/MouseEvent.hpp"
#include "Modules/Misc/Input/GUIMouseListener.hpp"

/// How long the player has been playing, and how much they clicked.
class SessionInfo : public HUDModule {
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    std::atomic<int> clicks = 0; ///< Counted by the thread of the window

    void onMouse(MouseEvent& event) {
        const auto button = event.getButton();
        if (event.getAction() == MouseAction::Press && (button == MouseButton::Left || button == MouseButton::Right) && SDK::getCurrentScreen() == "hud_screen") ++clicks;
    }

public:
    SessionInfo() : HUDModule(84, "Session Info", "How long you have been playing, and how many times\nyou have clicked.", IDR_TIME_PNG, "", {"playtime", "stats", "clicks"}) {}

protected:
    std::string getDisplayValue() override {
        const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(std::chrono::steady_clock::now() - start).count();
        const std::string time = minutes >= 60 ? std::format("{} h {:02}", minutes / 60, minutes % 60) : std::format("{} min", minutes);
        return getOps<bool>("clicks") ? time + ", " + std::to_string(clicks.load()) + " clicks" : time;
    }
    void customConfig() override {
        setDef("text", std::string("Playing for {value}"));
        setDef("clicks", true);
    }
    void customSettings() override {
        addHeader("Main");
        addToggle("Count the Clicks", "", "clicks");
    }
    void customInit() override { Listen(this, MouseEvent, &SessionInfo::onMouse) }
    void customCleanup() override { Deafen(this, MouseEvent, &SessionInfo::onMouse) }
};

/// The best clicks per second since the settings were reset.
class ClickRecord : public HUDModule {
public:
    ClickRecord() : HUDModule(85, "CPS Record", "Your best clicks per second, left and right.", IDR_CURSOR_PNG, "", {"clicks", "stats", "best"}) {}

protected:
    std::string getDisplayValue() override {
        float& left = getOps<float>("left");
        float& right = getOps<float>("right");
        left = std::max(left, static_cast<float>(GUIMouseListener::GetLeftCPS()));
        right = std::max(right, static_cast<float>(GUIMouseListener::GetRightCPS()));
        return std::to_string(static_cast<int>(left)) + " | " + std::to_string(static_cast<int>(right));
    }
    void customConfig() override {
        setDef("text", std::string("Best CPS: {value}"));
        setDef("left", 0.f);
        setDef("right", 0.f);
    }
    void customSettings() override {
        addHeader("Record");
        addButton("Start Again", "Forgets your record.", "reset", [this] { getOps<float>("left") = getOps<float>("right") = 0; });
        extraPadding();
        addHeader("Main");
    }
};

/// A few words that stay on the screen.
class Notes : public HUDModule {
public:
    Notes() : HUDModule(86, "Notes", "Keeps a few words on the screen: coordinates, a list,\na reminder...", IDR_TEXT_BOX_PNG, "", {"memo", "reminder", "todo"}) {}

protected:
    std::string getDisplayValue() override {
        std::string note = getOps<std::string>("note");
        std::ranges::replace(note, '|', '\n');
        return note;
    }
    void customConfig() override { setDef("note", std::string("My note|Write it in the settings")); }
    void customSettings() override {
        addHeader("Note");
        addTextBox("Text", "Write | to go to the next line.", 0, "note");
        extraPadding();
        addHeader("Main");
    }
};
