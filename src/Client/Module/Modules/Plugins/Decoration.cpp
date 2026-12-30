#include "Decoration.hpp"

#include <algorithm>

#include "Client.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"

void Decoration::onEnable() {
    Listen(this, RenderEvent, &Decoration::onRender)
    Module::onEnable();
    customInit();
}

void Decoration::onDisable() {
    Deafen(this, RenderEvent, &Decoration::onRender)
    Module::onDisable();
    customCleanup();
}

void Decoration::defaultConfig() {
    Module::defaultConfig("core");
    customConfig();
}

void Decoration::settingsRender(float settingsOffset) {
    initSettingsPage();
    customSettings();
    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void Decoration::onRender(RenderEvent& event) {
    if (!isEnabled() || ClickGUI::blurActive || SDK::getCurrentScreen() != "hud_screen") return;
    draw(ImVec2(MC::windowSize.x, MC::windowSize.y), std::clamp(MC::frameTime / 1000, 0.f, 0.1f));
}
