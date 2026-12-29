#include "DepthOfField.hpp"

#include <algorithm>

#include <Client/GUI/Engine/Constraints.hpp>
#include <Client/GUI/Engine/Engine.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>

#include "DepthOfFieldHelper.hpp"

void DepthOfField::onEnable() {
    Listen(this, RenderUnderUIEvent, &DepthOfField::onRender)
    Module::onEnable();
}

void DepthOfField::onDisable() {
    Deafen(this, RenderUnderUIEvent, &DepthOfField::onRender)

    Module::onDisable();
}

void DepthOfField::defaultConfig() {
    setDef("strength", 0.8f);
    setDef("range", 0.3f);
    setDef("amount", 2.0f);
    setDef("quality", 1.0f);
    setDef("focus", 0.3f);
    setDef("autoFocus", false);

    Module::defaultConfig("core");
}

void DepthOfField::settingsRender(float settingsOffset) {
    float x = Constraints::PercentageConstraint(0.019, "left");
    float y = Constraints::PercentageConstraint(0.10, "top");

    const float scrollviewWidth = Constraints::RelativeConstraint(0.12, "height", true);

    FlarialGUI::ScrollBar(x, y, 140, Constraints::SpacingConstraint(5.5, scrollviewWidth), 2);
    FlarialGUI::SetScrollView(x - settingsOffset, Constraints::PercentageConstraint(0.00, "top"),
                              Constraints::RelativeConstraint(1.0, "width"),
                              Constraints::RelativeConstraint(0.88f, "height"));

    addHeader("Depth of Field");
    addToggle("Auto Focus", "Automatically focus on what you're looking at", "autoFocus");
    addSlider("Strength", "How strong the effect is", "strength", 3.0f);
    addSlider("Range", "How wide the focused area is", "range", 5.0f);
    addSlider("Amount", "Maximum blur for out-of-focus areas", "amount", 5.0f);
    addSlider("Quality", "Higher values = smoother blur", "quality", 5.0f, 1.0f);
    addSlider("Focus", "Adjust what distance is in focus", "focus", 1.0f);

    FlarialGUI::UnsetScrollView();

    resetPadding();
}

void DepthOfField::onRender(RenderUnderUIEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen" || ClickGUI::menuOpen) return;

    const float strength = std::clamp(getOps<float>("strength"), 0.0f, 3.0f);
    if (strength <= 0.01f) return;

    DepthOfFieldHelper::render({
        .intensity = strength * std::clamp(getOps<float>("amount"), 1.0f, 5.0f),
        .focusRange = std::clamp(getOps<float>("range"), 0.1f, 5.0f),
        .focusDistance = std::clamp(getOps<float>("focus"), 0.0f, 1.0f),
        .quality = std::clamp(getOps<float>("quality"), 1.0f, 5.0f),
        .autoFocus = getOps<bool>("autoFocus"),
    });
}
