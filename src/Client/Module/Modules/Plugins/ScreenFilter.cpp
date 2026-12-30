#include "ScreenFilter.hpp"

#include <algorithm>

#include "Client.hpp"

void ScreenFilter::onEnable() {
    Listen(this, RenderEvent, &ScreenFilter::onRender)
    Module::onEnable();
}

void ScreenFilter::onDisable() {
    Deafen(this, RenderEvent, &ScreenFilter::onRender)
    Module::onDisable();
}

void ScreenFilter::defaultConfig() {
    Module::defaultConfig("core");
    setDef("style", std::string("Warm"));
    setDef("strength", 40.f);
    setDef("corners", false);
    setDef("custom", std::string("7c4dff"), 1.f, false);
}

void ScreenFilter::settingsRender(float settingsOffset) {
    initSettingsPage();
    addHeader("Main");
    addDropdown("Color", "Warm is easier on the eyes in the evening.", {"Warm", "Cold", "Dark", "Pink", "Custom", "None"}, "style", true);
    addConditionalColorPicker(getOps<std::string>("style") == "Custom", "Custom Color", "", "custom");
    addSlider("Strength", "", "strength", 100.f, 1.f);
    addToggle("Dark Corners", "Like in a film.", "corners");
    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void ScreenFilter::onRender(RenderEvent& event) {
    if (!isEnabled()) return;
    const float strength = std::clamp(getOps<float>("strength") / 100, 0.f, 1.f);
    const std::string& style = getOps<std::string>("style");
    const ImVec2 size(MC::windowSize.x, MC::windowSize.y);
    auto* list = ImGui::GetBackgroundDrawList();

    D2D1_COLOR_F color{0, 0, 0, 0};
    if (style == "Warm") color = {1.f, 0.55f, 0.12f, 0.32f};
    else if (style == "Cold") color = {0.2f, 0.55f, 1.f, 0.3f};
    else if (style == "Dark") color = {0.f, 0.f, 0.f, 0.75f};
    else if (style == "Pink") color = {1.f, 0.3f, 0.7f, 0.28f};
    else if (style == "Custom") color = getColor("custom"), color.a *= 0.4f;
    color.a *= strength;
    if (color.a > 0) list->AddRectFilled(ImVec2(0, 0), size, FlarialGUI::D2DColorToImColor(color));

    if (getOps<bool>("corners")) {
        const ImU32 dark = IM_COL32(0, 0, 0, static_cast<int>(210 * strength)), clear = IM_COL32(0, 0, 0, 0);
        const float x = size.x * 0.3f, y = size.y * 0.32f;
        list->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(x, size.y), dark, clear, clear, dark);
        list->AddRectFilledMultiColor(ImVec2(size.x - x, 0), size, clear, dark, dark, clear);
        list->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(size.x, y), dark, dark, clear, clear);
        list->AddRectFilledMultiColor(ImVec2(0, size.y - y), size, clear, clear, dark, dark);
    }
}
