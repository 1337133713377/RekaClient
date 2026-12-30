#include "ClickEffects.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "Client.hpp"
#include "Shapes.hpp"

void ClickEffects::customConfig() {
    setDef("style", std::string("Ring"));
    setDef("size", 100.f);
    setDef("duration", 0.35f);
    setDef("leftClicks", true);
    setDef("rightClicks", true);
    setDef("left", std::string("7c4dff"), 1.f, false);
    setDef("right", std::string("4de1ff"), 1.f, false);
}

void ClickEffects::customSettings() {
    addHeader("Effect");
    addDropdown("Style", "", {"Ring", "Sparks", "Cross", "Hearts", "Stars"}, "style", true);
    addSlider("Size", "", "size", 300.f, 30.f);
    addSlider("Duration", "In seconds.", "duration", 1.5f, 0.1f);
    addToggle("Left Clicks", "", "leftClicks");
    addToggle("Right Clicks", "", "rightClicks");
    extraPadding();
    addHeader("Colors");
    addColorPicker("Left Clicks", "", "left");
    addColorPicker("Right Clicks", "", "right");
}

void ClickEffects::customInit() { Listen(this, MouseEvent, &ClickEffects::onMouse) }

void ClickEffects::customCleanup() {
    Deafen(this, MouseEvent, &ClickEffects::onMouse)
    effects.clear();
}

void ClickEffects::onMouse(MouseEvent& event) {
    if (event.getAction() != MouseAction::Press || SDK::getCurrentScreen() != "hud_screen") return;
    if (event.getButton() == MouseButton::Left) ++left;
    else if (event.getButton() == MouseButton::Right) ++right;
}

void ClickEffects::draw(const ImVec2 screen, const float passed) {
    const auto add = [&](const std::atomic<int>& clicks, int& seen, const char* setting, const bool isLeft) {
        const int now = clicks;
        if (now != seen && getOps<bool>(setting)) effects.push_back({0, isLeft, number++}); // One for each picture is enough
        seen = now;
    };
    add(left, seenLeft, "leftClicks", true);
    add(right, seenRight, "rightClicks", false);

    const float duration = std::max(0.1f, getOps<float>("duration"));
    for (Effect& effect : effects) effect.age += passed / duration;
    std::erase_if(effects, [](const Effect& effect) { return effect.age >= 1; });

    constexpr float turn = 2 * std::numbers::pi_v<float>;
    auto* list = ImGui::GetBackgroundDrawList();
    const ImVec2 middle(std::floor(screen.x / 2), std::floor(screen.y / 2));
    const float unit = screen.y / 1080 * getOps<float>("size") / 100;
    const std::string& style = getOps<std::string>("style");
    for (const Effect& effect : effects) {
        const float out = 1 - (1 - effect.age) * (1 - effect.age), rest = 1 - effect.age; // Fast at first
        D2D1_COLOR_F color = getColor(effect.isLeft ? "left" : "right");
        color.a *= rest;
        const ImU32 paint = FlarialGUI::D2DColorToImColor(color);
        const auto around = [&](const int count, const float from, const auto& drawOne) {
            for (int i = 0; i < count; i++) {
                const float angle = turn * (static_cast<float>(i) / static_cast<float>(count) + static_cast<float>(effect.number % 7) * 0.09f);
                drawOne(ImVec2(std::cos(angle), std::sin(angle)), from + 34 * unit * out);
            }
        };
        if (style == "Ring") list->AddCircle(middle, (8 + 34 * out) * unit, paint, 48, std::max(1.f, 5 * unit * rest));
        else if (style == "Sparks") {
            around(8, 10 * unit, [&](const ImVec2 way, const float reach) {
                const float end = reach + 12 * unit * rest;
                list->AddLine(ImVec2(middle.x + way.x * reach, middle.y + way.y * reach), ImVec2(middle.x + way.x * end, middle.y + way.y * end), paint, std::max(1.f, 3 * unit * rest));
            });
        } else if (style == "Cross") {
            const float from = (9 + 6 * out) * unit, to = from + 12 * unit;
            for (const float x : {-0.707f, 0.707f}) for (const float y : {-0.707f, 0.707f})
                list->AddLine(ImVec2(middle.x + x * from, middle.y + y * from), ImVec2(middle.x + x * to, middle.y + y * to), paint, std::max(1.f, 3 * unit));
        } else {
            around(5, 12 * unit, [&](const ImVec2 way, const float reach) {
                const ImVec2 place(middle.x + way.x * reach, middle.y + way.y * reach);
                if (style == "Hearts") Shapes::heart(place, 9 * unit * (0.4f + 0.6f * rest), 0, paint);
                else Shapes::star(place, 9 * unit * (0.4f + 0.6f * rest), effect.age * 2, paint);
            });
        }
    }
}
