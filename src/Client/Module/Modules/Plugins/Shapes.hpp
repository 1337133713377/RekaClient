#pragma once

#include "../Module.hpp"

/// Small drawings that ImGui does not have. The angles are in radians, and the size goes from the middle to the edge.
namespace Shapes {
    void star(ImVec2 middle, float size, float angle, ImU32 color);
    void heart(ImVec2 middle, float size, float angle, ImU32 color);
    void leaf(ImVec2 middle, float length, float width, float angle, ImU32 color);
    void box(ImVec2 middle, float width, float height, float angle, D2D1_COLOR_F color, float opacity);
}
