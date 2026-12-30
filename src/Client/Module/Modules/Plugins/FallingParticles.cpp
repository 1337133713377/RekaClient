#include "FallingParticles.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

#include "Client.hpp"
#include "Shapes.hpp"

void FallingParticles::customConfig() {
    setDef("style", std::string("Snow"));
    setDef("amount", 70.f);
    setDef("speed", 100.f);
    setDef("size", 100.f);
    setDef("opacity", 75.f);
}

void FallingParticles::customSettings() {
    addHeader("Particles");
    addDropdown("Style", "", {"Snow", "Rain", "Petals", "Leaves", "Hearts", "Stars", "Confetti", "Bubbles", "Fireflies"}, "style", true);
    addSlider("Amount", "", "amount", 250.f, 5.f);
    addSlider("Speed", "", "speed", 300.f, 10.f);
    addSlider("Size", "", "size", 300.f, 30.f);
    addSlider("Opacity", "", "opacity", 100.f, 5.f);
}

void FallingParticles::draw(const ImVec2 screen, const float passed) {
    constexpr float turn = 2 * std::numbers::pi_v<float>;
    time += passed * getOps<float>("speed") / 100;
    const std::string& style = getOps<std::string>("style");
    const float opacity = std::clamp(getOps<float>("opacity") / 100, 0.f, 1.f), unit = screen.y / 1080 * getOps<float>("size") / 100;
    const int amount = std::clamp(static_cast<int>(getOps<float>("amount")), 0, 250);
    auto* list = ImGui::GetBackgroundDrawList();

    // Nothing is remembered: the place of each one comes from its number and from the time
    const auto chance = [](std::uint32_t seed) {
        seed = (seed ^ 61) ^ seed >> 16;
        seed *= 9;
        seed ^= seed >> 4;
        seed *= 0x27d4eb2d;
        return static_cast<float>((seed ^ seed >> 15) & 0xffff) / 65536;
    };
    for (int i = 0; i < amount; i++) {
        const auto of = [&](const int what, const int fall = 0) { return chance(static_cast<std::uint32_t>(i * 16 + what + fall * 40503)); };
        const float depth = of(0); // The near ones are larger and faster
        const float progress = of(1) + time * (style == "Rain" ? 0.9f + 0.6f * depth : 0.06f + 0.1f * depth);
        const int fall = static_cast<int>(progress);
        const float down = progress - static_cast<float>(fall), size = unit * (0.5f + depth) * (0.8f + 0.4f * of(2));
        const float sway = std::sin(time * (0.6f + of(3)) + of(4) * turn), angle = (of(5) + time * (0.1f + 0.25f * of(6)) * (of(7) < 0.5f ? 1.f : -1.f)) * turn;
        const float margin = 30 * unit;
        const ImVec2 place(of(8, fall) * screen.x + (style == "Rain" ? 0 : sway * 40 * unit), (style == "Bubbles" || style == "Fireflies" ? 1 - down : down) * (screen.y + 2 * margin) - margin);
        const auto paint = [&](const int red, const int green, const int blue, const float strength = 1) {
            return IM_COL32(red, green, blue, static_cast<int>(255 * opacity * strength * (0.55f + 0.45f * depth)));
        };
        const float flat = std::cos(time * (1 + of(9)) + of(10) * turn); // Seen from the side, then from the front

        if (style == "Snow") list->AddCircleFilled(place, 4.5f * size, paint(255, 255, 255), 10);
        else if (style == "Rain") list->AddLine(place, ImVec2(place.x - 2 * unit, place.y + 34 * size), paint(175, 210, 255), std::max(1.f, 2.2f * size));
        else if (style == "Petals") Shapes::leaf(place, 9 * size, 4.6f * size * std::max(0.25f, std::abs(flat)), angle, of(11) < 0.5f ? paint(255, 183, 213) : paint(255, 214, 230));
        else if (style == "Leaves") {
            constexpr std::array<std::array<int, 3>, 4> colors{{{226, 106, 34}, {240, 164, 42}, {190, 62, 36}, {150, 116, 40}}};
            const auto& [red, green, blue] = colors[static_cast<size_t>(of(11) * 4)];
            Shapes::leaf(place, 13 * size, 6 * size * std::max(0.25f, std::abs(flat)), angle, paint(red, green, blue));
        } else if (style == "Hearts") Shapes::heart(place, 9 * size, sway * 0.35f, of(11) < 0.5f ? paint(255, 77, 109) : paint(255, 143, 171));
        else if (style == "Stars") Shapes::star(place, 9 * size * (0.8f + 0.2f * flat), angle * 0.5f, paint(255, 226, 110));
        else if (style == "Confetti") Shapes::box(place, 6 * size, 9 * size * std::max(0.15f, std::abs(flat)), angle, FlarialGUI::HSVtoColorF(of(11) * 360, 0.75f, 1), opacity);
        else if (style == "Fireflies") {
            const float light = 0.35f + 0.65f * std::abs(std::sin(time * (0.8f + of(9)) + of(10) * turn));
            list->AddCircleFilled(place, 9 * size, paint(200, 255, 90, 0.18f * light), 14);
            list->AddCircleFilled(place, 3 * size, paint(240, 255, 160, light), 8);
        } else {
            list->AddCircle(place, 11 * size, paint(215, 240, 255, 0.9f), 18, std::max(1.f, 1.5f * size));
            list->AddCircleFilled(ImVec2(place.x - 4 * size, place.y - 4 * size), 2.2f * size, paint(255, 255, 255), 8);
        }
    }
}
