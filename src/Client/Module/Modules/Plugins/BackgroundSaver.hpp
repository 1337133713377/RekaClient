#pragma once

#include <algorithm>

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"
#include "Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp"

/// The game draws fewer pictures while another window is in front.
class BackgroundSaver : public Module {
    void onRender(RenderEvent& event) { SwapchainHook::backgroundFps = isEnabled() ? static_cast<int>(std::max(5.f, getOps<float>("limit"))) : 0; }

public:
    BackgroundSaver() : Module("Background Saver", "The game draws fewer pictures while you are in another window:\nyour PC stays cool and the other programs run better.", IDR_SLOWLY_PNG, "", false, {"unfocused", "fps limiter", "alt tab", "performance"}) {}

    void onEnable() override {
        Listen(this, RenderEvent, &BackgroundSaver::onRender)
        Module::onEnable();
    }
    void onDisable() override {
        Deafen(this, RenderEvent, &BackgroundSaver::onRender)
        SwapchainHook::backgroundFps = 0;
        Module::onDisable();
    }
    void defaultConfig() override {
        Module::defaultConfig("core");
        setDef("limit", 30.f);
    }
    void settingsRender(float settingsOffset) override {
        initSettingsPage();
        addHeader("Main");
        addSlider("FPS in the Background", "", "limit", 60.f, 5.f);
        FlarialGUI::UnsetScrollView();
        resetPadding();
    }
};
