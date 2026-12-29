#include "FOVChanger.hpp"
void FOVChanger::onEnable() {
    Listen(this, FOVEvent, &FOVChanger::onGetFOV)
    Module::onEnable();
}

void FOVChanger::onDisable() {
    Deafen(this, FOVEvent, &FOVChanger::onGetFOV)
    Module::onDisable();
}

void FOVChanger::defaultConfig() {
    Module::defaultConfig("core");
    setDef("fovvalue", 60.00f);
    setDef("fovaffectshand", false);
}

void FOVChanger::settingsRender(float settingsOffset) {
    initSettingsPage();

    addSlider("FOV Value", "", "fovvalue", 359.0f, 0, false);
    addToggle("Affect Hand Size", "Keep normal hand size or not.", "fovaffectshand");

    FlarialGUI::UnsetScrollView();

    resetPadding();
}

void FOVChanger::onGetFOV(FOVEvent &event) {
    if (!this->isEnabled()) return;
    if (auto zoom = ModuleManager::getModule("Zoom"); zoom && zoom->active) return;
    if (event.isHandPass() && !getOps<bool>("fovaffectshand")) return;

    auto fovSetting = getOps<float>("fovvalue");

    // An address that cannot be read is treated like a server.
    const std::string serverIP = SDK::getServerIP();
    const bool inServer = serverIP != "world" && serverIP != "none";

    if (inServer && fovSetting > 150.0f) {
        if (!notified150Fov) {
            FlarialGUI::Notify("FOV Changer is limited to 150 on servers.");
            notified150Fov = true;
        }
        fovSetting = 150.0f;
    }
    event.setFOV(fovSetting);
}
