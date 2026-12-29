#include "FpsGraph.hpp"

#include <algorithm>

#include "Client.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"

void FpsGraph::onEnable() {
    Listen(this, RenderEvent, &FpsGraph::onRender)
    Module::onEnable();
}

void FpsGraph::onDisable() {
    Deafen(this, RenderEvent, &FpsGraph::onRender)
    Module::onDisable();
}

void FpsGraph::defaultConfig() {
    setDef("uiscale", 1.f);
    setDef("rounding", 14.f);
    setDef("top", 40.f);
    Module::defaultConfig("core");
    Module::defaultConfig("pos");
    Module::defaultConfig("main");
    Module::defaultConfig("colors");
    setDef("fast", std::string("5cff8a"), 1.f, false);
    setDef("slow", std::string("ff4a5a"), 1.f, false);
}

void FpsGraph::settingsRender(float settingsOffset) {
    initSettingsPage();
    addHeader("Main");
    addSlider("UI Scale", "", "uiscale", 3.f, 0.3f);
    addSlider("Rounding", "Rounding of the rectangle", "rounding");
    addSlider("Height of the Graph", "The time of a picture that fills it, in milliseconds.", "top", 100.f, 10.f);
    addToggle("Background", "", "showBg");
    extraPadding();
    addHeader("Colors");
    addColorPicker("Fast Pictures", "", "fast");
    addColorPicker("Slow Pictures", "", "slow");
    addConditionalColorPicker(getOps<bool>("showBg"), "Background Color", "", "bg");
    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void FpsGraph::onRender(RenderEvent& event) {
    frames[next] = MC::frameTime;
    next = (next + 1) % frames.size();
    if (!isEnabled() || ClickGUI::blurActive || SDK::getCurrentScreen() != "hud_screen") return;
    ClickGUI::HudFadeGuard fadeGuard;

    constexpr int index = 81;
    const float scale = getOps<float>("uiscale");
    const float width = Constraints::RelativeConstraint(0.34f * scale, "height", true), height = Constraints::RelativeConstraint(0.1f * scale, "height", true);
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

    const Vec2<float> round = Constraints::RoundingConstraint(getOps<float>("rounding") * scale, getOps<float>("rounding") * scale);
    if (getOps<bool>("showBg")) FlarialGUI::RoundedRect(place.x, place.y, getColor("bg"), width, height, round.x, round.x);

    const D2D1_COLOR_F fast = getColor("fast"), slow = getColor("slow");
    const float margin = height * 0.12f, top = std::max(10.f, getOps<float>("top"));
    const float step = (width - 2 * margin) / static_cast<float>(frames.size()), bottom = place.y + height - margin;
    auto* list = ImGui::GetBackgroundDrawList();
    for (size_t i = 0; i < frames.size(); i++) { // The oldest one first
        const float share = std::clamp(frames[(next + i) % frames.size()] / top, 0.f, 1.f);
        const auto between = [&](const float a, const float b) { return a + (b - a) * share; };
        const D2D1_COLOR_F color{between(fast.r, slow.r), between(fast.g, slow.g), between(fast.b, slow.b), fast.a};
        const float x = place.x + margin + step * static_cast<float>(i);
        list->AddRectFilled(ImVec2(x, bottom - (height - 2 * margin) * std::max(share, 0.02f)), ImVec2(x + std::max(1.f, step * 0.8f), bottom), FlarialGUI::D2DColorToImColor(color));
    }
    if (ClickGUI::editmenu) FlarialGUI::UnsetWindowRect();
}
