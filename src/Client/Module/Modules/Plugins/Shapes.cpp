#include "Shapes.hpp"

#include <array>
#include <cmath>
#include <numbers>

namespace Shapes {
namespace {
    constexpr float halfTurn = std::numbers::pi_v<float>;

    ImVec2 turned(const ImVec2 middle, const float x, const float y, const float angle) {
        const float c = std::cos(angle), s = std::sin(angle);
        return {middle.x + x * c - y * s, middle.y + x * s + y * c};
    }
}

// ImGui only fills what has no hollow: the two first ones are made of several pieces.
void star(const ImVec2 middle, const float size, const float angle, const ImU32 color) {
    auto* list = ImGui::GetBackgroundDrawList();
    std::array<ImVec2, 10> points;
    for (size_t i = 0; i < points.size(); i++) {
        const float reach = i % 2 ? size * 0.42f : size, direction = static_cast<float>(i) * halfTurn / 5;
        points[i] = turned(middle, std::sin(direction) * reach, -std::cos(direction) * reach, angle);
    }
    for (size_t i = 0; i < points.size(); i += 2) {
        const std::array branch{middle, points[(i + 9) % 10], points[i], points[i + 1]};
        list->AddConvexPolyFilled(branch.data(), static_cast<int>(branch.size()), color);
    }
}

void heart(const ImVec2 middle, const float size, const float angle, const ImU32 color) {
    auto* list = ImGui::GetBackgroundDrawList();
    for (const float side : {-1.f, 1.f}) { // Each half, from the hollow at the top to the point at the bottom
        std::array<ImVec2, 14> points;
        for (size_t i = 0; i < points.size(); i++) {
            const float t = halfTurn * static_cast<float>(i) / static_cast<float>(points.size() - 1);
            const float x = std::pow(std::sin(t), 3.f), y = -(13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t)) / 16;
            points[side < 0 ? points.size() - 1 - i : i] = turned(middle, side * x * size, y * size, angle);
        }
        list->AddConcavePolyFilled(points.data(), static_cast<int>(points.size()), color);
    }
}

void leaf(const ImVec2 middle, const float length, const float width, const float angle, const ImU32 color) {
    std::array<ImVec2, 12> points;
    for (size_t i = 0; i < points.size(); i++) {
        const float t = 2 * halfTurn * static_cast<float>(i) / static_cast<float>(points.size());
        points[i] = turned(middle, std::cos(t) * length, std::sin(t) * std::abs(std::sin(t)) * width, angle); // Two sharp ends
    }
    ImGui::GetBackgroundDrawList()->AddConvexPolyFilled(points.data(), static_cast<int>(points.size()), color);
}

void box(const ImVec2 middle, const float width, const float height, const float angle, D2D1_COLOR_F color, const float opacity) {
    color.a *= opacity;
    const std::array points{turned(middle, -width / 2, -height / 2, angle), turned(middle, width / 2, -height / 2, angle), turned(middle, width / 2, height / 2, angle), turned(middle, -width / 2, height / 2, angle)};
    ImGui::GetBackgroundDrawList()->AddConvexPolyFilled(points.data(), static_cast<int>(points.size()), FlarialGUI::D2DColorToImColor(color));
}
}
