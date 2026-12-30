#include "Countdown.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "Client.hpp"
#include "Client/Language/Language.hpp"

using namespace std::chrono_literals;

namespace {
    std::string clockOf(const int seconds) {
        return seconds >= 3600 ? std::format("{}:{:02}:{:02}", seconds / 3600, seconds / 60 % 60, seconds % 60) : std::format("{}:{:02}", seconds / 60, seconds % 60);
    }
}

void Countdown::customConfig() {
    setDef("keybind-1", std::string("U"));
    setDef("minutes", 10.f);
    setDef("seconds", 0.f);
}

void Countdown::customSettings() {
    addHeader("Time");
    addKeybind("Start or Stop", "", "keybind-1", true);
    addSlider("Minutes", "", "minutes", 180.f, 0.f, false);
    addSlider("Seconds", "", "seconds", 59.f, 0.f, false);
    extraPadding();
    addHeader("Main");
}

void Countdown::customInit() { Listen(this, KeyEvent, &Countdown::onKey) }

void Countdown::customCleanup() {
    Deafen(this, KeyEvent, &Countdown::onKey)
    isAsked = false;
    end.reset();
    finished.reset();
}

void Countdown::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

std::string Countdown::getDisplayValue() {
    const auto now = Clock::now();
    const int length = static_cast<int>(getOps<float>("minutes")) * 60 + static_cast<int>(getOps<float>("seconds"));
    if (isAsked.exchange(false)) {
        finished.reset();
        if (end) end.reset();
        else end = now + std::chrono::seconds(std::max(1, length));
    }
    if (end && now >= *end) {
        end.reset();
        finished = now;
        FlarialGUI::Notify(Language::pick("Your countdown is over!", "Ton minuteur est fini !"));
    }
    if (finished) {
        if (now - *finished > 15s) finished.reset();
        else return std::chrono::duration_cast<std::chrono::milliseconds>(now - *finished).count() / 400 % 2 ? "{red}0:00" : "0:00"; // Blinks
    }
    if (end) return clockOf(static_cast<int>(std::ceil(std::chrono::duration<float>(*end - now).count())));
    return clockOf(length);
}
