#include "RgbBorder.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "Client.hpp"

void RgbBorder::customConfig() {
    setDef("style", std::string("Rainbow"));
    setDef("thickness", 4.f);
    setDef("glow", 40.f);
    setDef("speed", 100.f);
    setDef("opacity", 90.f);
    setDef("first", std::string("7c4dff"), 1.f, false);
    setDef("second", std::string("4de1ff"), 1.f, false);
}

void RgbBorder::customSettings() {
    const bool isRainbow = getOps<std::string>("style") == "Rainbow";
    addHeader("Border");
    addDropdown("Style", "", {"Rainbow", "Two Colors", "Breathing"}, "style", true);
    addConditionalColorPicker(!isRainbow, "First Color", "", "first");
    addConditionalColorPicker(!isRainbow, "Second Color", "", "second");
    addSlider("Thickness", "", "thickness", 30.f, 0.f, false);
    addSlider("Glow", "How far the light goes.", "glow", 200.f, 0.f, false);
    addSlider("Speed", "", "speed", 400.f, 5.f);
    addSlider("Opacity", "", "opacity", 100.f, 5.f);
}

void RgbBorder::draw(const ImVec2 screen, const float passed) {
    turns = std::fmod(turns + passed * getOps<float>("speed") / 100 * 0.15f, 1.f);
    const std::string& style = getOps<std::string>("style");
    const float unit = screen.y / 1080, line = std::round(getOps<float>("thickness") * unit), glow = getOps<float>("glow") * unit;
    const float opacity = std::clamp(getOps<float>("opacity") / 100, 0.f, 1.f);
    const D2D1_COLOR_F first = getColor("first"), second = getColor("second");

    // From 0 to 1 around the screen
    const auto colorAt = [&](const float place, const float strength) {
        const float share = place + turns;
        D2D1_COLOR_F color;
        if (style == "Rainbow") color = FlarialGUI::HSVtoColorF(std::fmod(share, 1.f) * 360, 0.85f, 1);
        else {
            const float wave = 0.5f + 0.5f * std::sin((style == "Breathing" ? 2 * turns : share * 2) * 2 * std::numbers::pi_v<float>);
            const auto between = [&](const float a, const float b) { return a + (b - a) * wave; };
            color = {between(first.r, second.r), between(first.g, second.g), between(first.b, second.b), between(first.a, second.a)};
        }
        color.a *= opacity * strength;
        return static_cast<ImU32>(FlarialGUI::D2DColorToImColor(color));
    };

    auto* list = ImGui::GetBackgroundDrawList();
    const float around = 2 * (screen.x + screen.y);
    const auto side = [&](const ImVec2 start, const ImVec2 way, const ImVec2 inside, const float length, const float before) {
        const int pieces = static_cast<int>(std::ceil(length / around * 48));
        for (int i = 0; i < pieces; i++) {
            const float from = length * static_cast<float>(i) / static_cast<float>(pieces), to = length * static_cast<float>(i + 1) / static_cast<float>(pieces);
            const float a = (before + from) / around, b = (before + to) / around;
            const auto band = [&](const float outer, const float inner, const float outerStrength, const float innerStrength) {
                const auto at = [&](const float along, const float deep) { return ImVec2(start.x + way.x * along + inside.x * deep, start.y + way.y * along + inside.y * deep); };
                // Four corners with their own colors
                const ImVec2 pixel = ImGui::GetFontTexUvWhitePixel();
                list->PrimReserve(6, 4);
                const auto index = static_cast<ImDrawIdx>(list->_VtxCurrentIdx);
                for (const int corner : {0, 1, 2, 0, 2, 3}) list->PrimWriteIdx(static_cast<ImDrawIdx>(index + corner));
                list->PrimWriteVtx(at(from, outer), pixel, colorAt(a, outerStrength));
                list->PrimWriteVtx(at(to, outer), pixel, colorAt(b, outerStrength));
                list->PrimWriteVtx(at(to, inner), pixel, colorAt(b, innerStrength));
                list->PrimWriteVtx(at(from, inner), pixel, colorAt(a, innerStrength));
            };
            if (glow > 0) band(0, line + glow, 0.55f, 0);
            if (line > 0) band(0, line, 1, 1);
        }
    };
    side({0, 0}, {1, 0}, {0, 1}, screen.x, 0);
    side({screen.x, 0}, {0, 1}, {-1, 0}, screen.y, screen.x);
    side({screen.x, screen.y}, {-1, 0}, {0, -1}, screen.x, screen.x + screen.y);
    side({0, screen.y}, {0, -1}, {1, 0}, screen.y, 2 * screen.x + screen.y);
}
