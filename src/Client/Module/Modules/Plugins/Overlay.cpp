#include "Overlay.hpp"

#include "Client.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"

Overlay::Overlay(const int index, const std::string& name, const std::string& description, const int icon, const std::vector<std::string>& aliases)
    : Module(name, description, icon, "", false, aliases), index(index) {}

void Overlay::onEnable() {
    Listen(this, RenderEvent, &Overlay::onRender)
    Module::onEnable();
    customInit();
}

void Overlay::onDisable() {
    Deafen(this, RenderEvent, &Overlay::onRender)
    Module::onDisable();
    customCleanup();
}

void Overlay::defaultConfig() {
    // The defaults of the plugin go first: a setting that already has a value keeps it
    customConfig();
    setDef("uiscale", 1.f);
    setDef("rounding", 14.f);
    Module::defaultConfig("core");
    Module::defaultConfig("pos");
    Module::defaultConfig("main");
    Module::defaultConfig("colors");
}

void Overlay::settingsRender(float settingsOffset) {
    initSettingsPage();
    customSettings();
    addHeader("Main");
    addSlider("UI Scale", "", "uiscale", 3.f, 0.3f);
    addToggle("Background", "", "showBg");
    addConditionalSlider(getOps<bool>("showBg"), "Rounding", "Rounding of the rectangle", "rounding");
    extraPadding();
    addHeader("Colors");
    customColors();
    addConditionalColorPicker(getOps<bool>("showBg"), "Background Color", "", "bg");
    FlarialGUI::UnsetScrollView();
    resetPadding();
}

bool Overlay::isWanted() const { return SDK::getCurrentScreen() == "hud_screen"; }

void Overlay::onRender(RenderEvent& event) {
    if (!isEnabled()) return;
    update();
    if (ClickGUI::blurActive || !(isWanted() || ClickGUI::editmenu)) return;
    ClickGUI::HudFadeGuard fadeGuard;

    const float scale = getOps<float>("uiscale");
    const Vec2<float> size = shape();
    const float width = Constraints::RelativeConstraint(size.x * scale, "height", true), height = Constraints::RelativeConstraint(size.y * scale, "height", true);
    Vec2<float> place(getOps<float>("percentageX") * MC::windowSize.x, getOps<float>("percentageY") * MC::windowSize.y);
    if (place.x == 0) place = Constraints::CenterConstraint(width, height);

    if (ClickGUI::editmenu) {
        FlarialGUI::SetWindowRect(place.x, place.y, width, height, index, name);
        checkForRightClickAndOpenSettings(place.x, place.y, width, height);
        place = FlarialGUI::CalculateMovedXY(place.x, place.y, index, width, height);
        const Vec2<float> share = Constraints::CalculatePercentage(place.x, place.y, 0, 0);
        settings.setValue("percentageX", share.x);
        settings.setValue("percentageY", share.y);
    }

    if (getOps<bool>("showBg")) {
        const Vec2<float> round = Constraints::RoundingConstraint(getOps<float>("rounding") * scale, getOps<float>("rounding") * scale);
        FlarialGUI::RoundedRect(place.x, place.y, getColor("bg"), width, height, round.x, round.x);
    }
    draw({place.x, place.y, width, height});
    if (ClickGUI::editmenu) FlarialGUI::UnsetWindowRect();
}
