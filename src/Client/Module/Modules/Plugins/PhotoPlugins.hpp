#pragma once

#include <algorithm>
#include <cmath>

#include "Client.hpp"
#include "Decoration.hpp"

/// The black bands of a film.
class CinemaBars : public Decoration {
    float opened = 0; ///< From 0 to 1

public:
    CinemaBars() : Decoration("Cinema Bars", "The black bands of a film, for your screenshots and your\nvideos.", IDR_CINEMATICCAMERA_PNG, {"film", "movie", "letterbox", "screenshot"}) {}

protected:
    void draw(const ImVec2 screen, const float passed) override {
        opened = std::min(1.f, opened + passed * 2);
        const float height = std::round(screen.y * std::clamp(getOps<float>("height"), 0.f, 40.f) / 100 * opened * (2 - opened));
        D2D1_COLOR_F color = getColor("bars");
        auto* list = ImGui::GetBackgroundDrawList();
        list->AddRectFilled(ImVec2(0, 0), ImVec2(screen.x, height), FlarialGUI::D2DColorToImColor(color));
        list->AddRectFilled(ImVec2(0, screen.y - height), screen, FlarialGUI::D2DColorToImColor(color));
    }
    void customConfig() override {
        setDef("height", 12.f);
        setDef("bars", std::string("000000"), 1.f, false);
    }
    void customSettings() override {
        addHeader("Bars");
        addSlider("Height", "Of each one, in percent of the screen.", "height", 40.f, 1.f);
        addColorPicker("Color", "", "bars");
    }
    void customInit() override { opened = 0; }
};

/// Lines that help to build straight and to take good screenshots.
class ScreenGrid : public Decoration {
public:
    ScreenGrid() : Decoration("Screen Grid", "Lines over the screen, to build straight and to take good\nscreenshots.", IDR_CHUNKBORDER_PNG, {"build", "rule of thirds", "screenshot", "lines"}) {}

protected:
    void draw(const ImVec2 screen, float) override {
        const std::string& style = getOps<std::string>("style");
        const ImU32 color = FlarialGUI::D2DColorToImColor(getColor("lines"));
        const float thickness = std::max(1.f, std::round(getOps<float>("thickness") * screen.y / 1080));
        auto* list = ImGui::GetBackgroundDrawList();
        const auto upright = [&](const float x) { list->AddRectFilled(ImVec2(std::round(x - thickness / 2), 0), ImVec2(std::round(x - thickness / 2) + thickness, screen.y), color); };
        const auto level = [&](const float y) { list->AddRectFilled(ImVec2(0, std::round(y - thickness / 2)), ImVec2(screen.x, std::round(y - thickness / 2) + thickness), color); };
        if (style == "Thirds") {
            for (const float part : {1.f, 2.f}) upright(screen.x * part / 3), level(screen.y * part / 3);
        } else if (style == "Middle") upright(screen.x / 2), level(screen.y / 2);
        else if (style == "Diagonals") {
            list->AddLine(ImVec2(0, 0), screen, color, thickness);
            list->AddLine(ImVec2(screen.x, 0), ImVec2(0, screen.y), color, thickness);
        } else { // Squares, from the middle
            const float size = screen.y / std::clamp(std::round(getOps<float>("squares")), 2.f, 30.f);
            for (float x = 0; x < screen.x / 2; x += size) upright(screen.x / 2 + x), x > 0 ? upright(screen.x / 2 - x) : void();
            for (float y = 0; y < screen.y / 2; y += size) level(screen.y / 2 + y), y > 0 ? level(screen.y / 2 - y) : void();
        }
    }
    void customConfig() override {
        setDef("style", std::string("Thirds"));
        setDef("thickness", 1.5f);
        setDef("squares", 10.f);
        setDef("lines", std::string("ffffff"), 0.45f, false);
    }
    void customSettings() override {
        addHeader("Lines");
        addDropdown("Style", "", {"Thirds", "Middle", "Diagonals", "Squares"}, "style", true);
        addConditionalSlider(getOps<std::string>("style") == "Squares", "Squares", "From the top to the bottom.", "squares", 30.f, 2.f);
        addSlider("Thickness", "", "thickness", 8.f, 1.f);
        addColorPicker("Color", "", "lines");
    }
};
