#include "FpsGraph.hpp"

#include <algorithm>

#include "Client.hpp"

void FpsGraph::customConfig() {
    setDef("top", 40.f);
    setDef("fast", std::string("5cff8a"), 1.f, false);
    setDef("slow", std::string("ff4a5a"), 1.f, false);
}

void FpsGraph::customSettings() {
    addHeader("Graph");
    addSlider("Height of the Graph", "The time of a picture that fills it, in milliseconds.", "top", 100.f, 10.f);
    extraPadding();
}

void FpsGraph::customColors() {
    addColorPicker("Fast Pictures", "", "fast");
    addColorPicker("Slow Pictures", "", "slow");
}

void FpsGraph::update() {
    frames[next] = MC::frameTime;
    next = (next + 1) % frames.size();
}

void FpsGraph::draw(const Area& area) {
    const D2D1_COLOR_F fast = getColor("fast"), slow = getColor("slow");
    const float margin = area.height * 0.12f, top = std::max(10.f, getOps<float>("top"));
    const float step = (area.width - 2 * margin) / static_cast<float>(frames.size()), bottom = area.y + area.height - margin;
    auto* list = ImGui::GetBackgroundDrawList();
    for (size_t i = 0; i < frames.size(); i++) { // The oldest one first
        const float share = std::clamp(frames[(next + i) % frames.size()] / top, 0.f, 1.f);
        const auto between = [&](const float a, const float b) { return a + (b - a) * share; };
        const D2D1_COLOR_F color{between(fast.r, slow.r), between(fast.g, slow.g), between(fast.b, slow.b), fast.a};
        const float x = area.x + margin + step * static_cast<float>(i);
        list->AddRectFilled(ImVec2(x, bottom - (area.height - 2 * margin) * std::max(share, 0.02f)), ImVec2(x + std::max(1.f, step * 0.8f), bottom), FlarialGUI::D2DColorToImColor(color));
    }
}
