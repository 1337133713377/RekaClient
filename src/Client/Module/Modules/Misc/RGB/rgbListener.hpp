#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>

#include <Client/Client.hpp>
#include <Events/Render/RenderEvent.hpp>
#include <GUI/Engine/Engine.hpp>

/// Makes the colour shared by everything set to "RGB" go round the colour wheel.
class rgbListener : public Listener {
    using Clock = std::chrono::steady_clock;

    Clock::time_point lastFrame = Clock::now();

public:
    rgbListener() {
        // Before the modules, which draw with this colour
        ListenOrdered(this, RenderEvent, &rgbListener::onRender, EventOrder::IMMEDIATE)
    }

    ~rgbListener() {
        Deafen(this, RenderEvent, &rgbListener::onRender)
    }

    void onRender(RenderEvent&) {
        const auto now = Clock::now();
        const float seconds = std::min(std::chrono::duration<float>(now - lastFrame).count(), 0.1f);
        lastFrame = now;

        // The setting counts degrees per tick of the game, which lasts a twentieth of a second
        const float degreesPerSecond = Client::settings.getSettingByName<float>("rgb_speed")->value * 20.f;
        FlarialGUI::rgbHue = std::fmod(FlarialGUI::rgbHue + degreesPerSecond * seconds, 360.f);
        FlarialGUI::rgbColor = FlarialGUI::HSVtoColorF(FlarialGUI::rgbHue,
                                                       Client::settings.getSettingByName<float>("rgb_saturation")->value,
                                                       Client::settings.getSettingByName<float>("rgb_value")->value);
    }
};
