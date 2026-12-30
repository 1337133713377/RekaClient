#include "CrosshairOverlay.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

#include "Client.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"

void CrosshairOverlay::onEnable() {
    Listen(this, RenderEvent, &CrosshairOverlay::onRender)
    Module::onEnable();
}

void CrosshairOverlay::onDisable() {
    Deafen(this, RenderEvent, &CrosshairOverlay::onRender)
    Module::onDisable();
}

void CrosshairOverlay::defaultConfig() {
    Module::defaultConfig("core");
    setDef("style", std::string("Cross"));
    setDef("length", 7.f);
    setDef("gap", 4.f);
    setDef("thickness", 2.f);
    setDef("dot", false);
    setDef("outline", true);
    setDef("crosshair", std::string("3dff6a"), 1.f, false);
}

void CrosshairOverlay::settingsRender(float settingsOffset) {
    initSettingsPage();
    addHeader("Shape");
    addDropdown("Style", "", {"Cross", "T", "X", "Circle", "Arrow", "Dot", "Square", "Triangle", "Corners"}, "style", true);
    addSlider("Length", "Or the size of the circle and of the dot.", "length", 30.f, 1.f);
    addSlider("Gap", "The empty space in the middle.", "gap", 20.f, 0.f, false);
    addSlider("Thickness", "", "thickness", 8.f, 1.f);
    addToggle("Dot in the Middle", "", "dot");
    addToggle("Outline", "A dark border, to see it on a bright background.", "outline");
    extraPadding();
    addHeader("Colors");
    addColorPicker("Color", "", "crosshair");
    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void CrosshairOverlay::onRender(RenderEvent& event) {
    if (!isEnabled() || ClickGUI::blurActive || SDK::getCurrentScreen() != "hud_screen") return;

    // The sizes are the ones of a screen of 1080 pixels
    const float scale = std::max(0.5f, MC::windowSize.y / 1080.f);
    const float length = getOps<float>("length") * scale, gap = getOps<float>("gap") * scale, thickness = std::max(1.f, std::round(getOps<float>("thickness") * scale));
    const ImVec2 middle(std::floor(MC::windowSize.x / 2), std::floor(MC::windowSize.y / 2));
    const std::string& style = getOps<std::string>("style");

    struct Line {
        ImVec2 from, to;
    };
    std::vector<Line> lines;
    const auto add = [&](const float x, const float y) { // From the middle, in this direction
        lines.push_back({ImVec2(middle.x + x * gap, middle.y + y * gap), ImVec2(middle.x + x * (gap + length), middle.y + y * (gap + length))});
    };
    if (style == "Cross" || style == "T") {
        add(-1, 0);
        add(1, 0);
        add(0, 1);
        if (style == "Cross") add(0, -1);
    } else if (style == "X") {
        for (const float x : {-0.707f, 0.707f}) for (const float y : {-0.707f, 0.707f}) add(x, y);
    } else if (style == "Arrow") {
        for (const float x : {-0.6f, 0.6f}) lines.push_back({middle, ImVec2(middle.x + x * length * 1.4f, middle.y + length * 1.4f)});
    }

    const float reach = gap + length;
    const auto join = [&](const std::initializer_list<ImVec2> points, const bool isClosed) {
        for (const ImVec2* point = points.begin(); point + 1 < points.end(); point++) lines.push_back({point[0], point[1]});
        if (isClosed) lines.push_back({*(points.end() - 1), *points.begin()});
    };
    const auto at = [&](const float x, const float y) { return ImVec2(middle.x + x * reach, middle.y + y * reach); };
    if (style == "Square") join({at(-1, -1), at(1, -1), at(1, 1), at(-1, 1)}, true);
    else if (style == "Triangle") join({at(0, -1.1f), at(1, 0.7f), at(-1, 0.7f)}, true);
    else if (style == "Corners") for (const float x : {-1.f, 1.f}) for (const float y : {-1.f, 1.f}) join({at(x * 0.4f, y), at(x, y), at(x, y * 0.4f)}, false);

    auto* list = ImGui::GetBackgroundDrawList();
    const D2D1_COLOR_F color = getColor("crosshair");
    const bool hasDot = style == "Dot" || getOps<bool>("dot");
    const float dot = style == "Dot" ? length / 2 : std::max(1.f, thickness * 0.75f);
    const auto draw = [&](const ImU32 paint, const float more) {
        for (const auto& [from, to] : lines) {
            // The outline goes around the ends as well
            const float x = to.x - from.x, y = to.y - from.y, size = std::max(0.001f, std::sqrt(x * x + y * y)), out = more / 2;
            list->AddLine(ImVec2(from.x - x / size * out, from.y - y / size * out), ImVec2(to.x + x / size * out, to.y + y / size * out), paint, thickness + more);
        }
        if (style == "Circle") list->AddCircle(middle, gap + length, paint, 48, thickness + more);
        if (hasDot) list->AddCircleFilled(middle, dot + more / 2, paint, 20);
    };
    if (getOps<bool>("outline")) draw(IM_COL32(0, 0, 0, static_cast<int>(200 * color.a)), std::max(2.f, 2 * std::round(scale)));
    draw(FlarialGUI::D2DColorToImColor(color), 0);
}
