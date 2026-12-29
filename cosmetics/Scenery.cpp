#include "Scenery.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace Cosmetics {
    namespace {
        constexpr int letterHeight = 7;

        const std::vector<std::string>& letter(const char name) {
            static const std::vector<std::pair<char, std::vector<std::string>>> letters{
                {'R', {"####.", "##.##", "##.##", "####.", "###..", "##.#.", "##.##"}}, {'E', {"#####", "##...", "##...", "####.", "##...", "##...", "#####"}},
                {'K', {"##.##", "##.##", "####.", "###..", "####.", "##.##", "##.##"}}, {'A', {".###.", "##.##", "##.##", "#####", "##.##", "##.##", "##.##"}},
                {'C', {".####", "##...", "##...", "##...", "##...", "##...", ".####"}}, {'L', {"##...", "##...", "##...", "##...", "##...", "##...", "#####"}},
                {'I', {"##", "##", "##", "##", "##", "##", "##"}},                      {'N', {"##..##", "###.##", "######", "##.###", "##..##", "##..##", "##..##"}},
                {'T', {"######", "..##..", "..##..", "..##..", "..##..", "..##..", "..##.."}},
            };
            return std::ranges::find(letters, name, &std::pair<char, std::vector<std::string>>::first)->second;
        }

        /// The height of the land in each direction, in pixels above the horizon. It ends where it starts.
        float land(const float turns, const int seed, const float base, const float relief) {
            constexpr int blocks = 160;
            const auto block = static_cast<int>(turns * blocks) % blocks;
            const auto part = [&](const int count, const int offset) {
                const float place = static_cast<float>(block) / blocks * static_cast<float>(count);
                const auto left = static_cast<int>(place);
                const float t = place - static_cast<float>(left);
                return std::lerp(noise(left % count, offset, seed), noise((left + 1) % count, offset, seed), t * t * (3 - 2 * t));
            };
            return base + relief * (0.65f * part(9, 1) + 0.25f * part(26, 2) + 0.1f * part(70, 3));
        }

        Rgba scene(const float x, const float y, const float z) {
            const float around = std::hypot(x, z);
            const float elevation = std::atan2(y, around);
            float turns = std::atan2(x, z) / (2 * std::numbers::pi_v<float>);
            if (turns < 0) turns += 1;

            constexpr float step = 0.018f; // The land is made of blocks
            const float level = std::floor(elevation / step) * step;
            if (level < -0.13f) { // A lake, with the light of the sky in it
                const float depth = std::clamp((-0.13f - elevation) / 1.1f, 0.f, 1.f);
                const float side = std::abs((turns > 0.5f ? turns - 1 : turns) * 2 * std::numbers::pi_v<float> - 0.32f);
                const float ripple = noise(static_cast<int>(turns * 90), static_cast<int>(std::floor(elevation / step)), 7);
                const Rgba water = gradient({hex(0x7a52c9), hex(0x40297f), hex(0x1d1247), hex(0x120b30)}, depth);
                if (side < 0.11f + 0.05f * ripple && ripple > 0.35f + depth * 0.9f) return mix(water, hex(0xf6efff), 0.75f - depth);
                return ripple > 0.8f ? shade(water, 1.09f) : water;
            }
            if (level < land(turns, 5, -0.15f, 0.2f)) return level + step >= land(turns, 5, -0.15f, 0.2f) ? hex(0x2c2148) : hex(0x150e29);
            if (level < land(turns, 9, 0.02f, 0.26f)) return level + step >= land(turns, 9, 0.02f, 0.26f) ? hex(0x5a3f9c) : hex(0x35245f);
            if (level < land(turns, 13, 0.1f, 0.34f)) return level + step >= land(turns, 13, 0.1f, 0.34f) ? hex(0x8a63d6) : hex(0x553a92);

            // The moon is a square, a little to the right of the middle
            const float moonX = (turns > 0.5f ? turns - 1 : turns) * 2 * std::numbers::pi_v<float> - 0.32f, moonY = elevation - 0.47f;
            const float distance = std::max(std::abs(moonX), std::abs(moonY));
            const int spotX = static_cast<int>(std::floor((moonX + 0.08f) / 0.02f)), spotY = static_cast<int>(std::floor((moonY + 0.08f) / 0.02f));
            if (distance < 0.08f) return noise(spotX, spotY, 3) > 0.72f ? hex(0xd9c9f2) : hex(0xf6efff);

            const float height = std::clamp((elevation + 0.1f) / (std::numbers::pi_v<float> / 2 + 0.1f), 0.f, 1.f);
            Rgba sky = gradient({hex(0xe08ad0), hex(0x8d5bd6), hex(0x4a2f9a), hex(0x271a5e), hex(0x150f38)}, std::pow(height, 0.7f));
            sky = mix(sky, hex(0xf6efff), 0.35f * std::exp(-distance * 7));
            // The stars hang on a grid, so that they are squares as well
            const float share = 0.5f + elevation / std::numbers::pi_v<float>;
            const int columns = std::max(8, static_cast<int>(420 * std::cos(elevation)));
            const int row = static_cast<int>(share * 210), column = static_cast<int>(turns * static_cast<float>(columns));
            const float star = noise(column, row, 17);
            const bool isInside = share * 210 - static_cast<float>(row) < 0.45f && turns * static_cast<float>(columns) - static_cast<float>(column) < 0.45f;
            if (star > 0.965f && isInside && elevation > 0.25f) return mix(sky, hex(0xffffff), 0.45f + 0.55f * noise(column, row, 18));
            return sky;
        }
    }

    Image title() {
        const std::string text = "REKACLIENT";
        int columns = -1;
        for (const char name : text) columns += static_cast<int>(letter(name).front().size()) + 1;
        Image word(columns, letterHeight);
        int left = 0;
        for (const char name : text) {
            const auto& rows = letter(name);
            for (int y = 0; y < letterHeight; y++)
                for (int x = 0; x < static_cast<int>(rows[y].size()); x++) if (rows[y][x] == '#') word.set(left + x, y, hex(0xffffff));
            left += static_cast<int>(rows.front().size()) + 1;
        }

        // The same proportions as the title that it replaces: 1937 by 333
        constexpr int width = 1162, height = 200;
        Image result(width, height);
        const int size = std::min((width - 30) / columns, 24);
        const int startX = (width - columns * size) / 2, startY = 8;
        const auto draw = [&](const int shiftX, const int shiftY, const std::function<Rgba(int, int)>& paint) {
            for (int y = 0; y < letterHeight * size; y++)
                for (int x = 0; x < columns * size; x++)
                    if (word.get(x / size, y / size).a > 0) result.set(startX + x + shiftX, startY + y + shiftY, paint(x, y));
        };
        for (int border = -4; border <= 4; border += 4)
            for (int depth = -4; depth <= 22; depth += 2) draw(border, depth, [](int, int) { return hex(0x120a28); });
        for (int depth = 18; depth > 0; depth--) draw(0, depth, [&](int, int) { return mix(hex(0x5a2fc4), hex(0x2c1470), static_cast<float>(depth) / 18); });
        draw(0, 0, [&](const int x, const int y) {
            const float share = static_cast<float>(y) / static_cast<float>(letterHeight * size);
            const Rgba color = gradient({hex(0xffffff), hex(0xe2d2ff), hex(0xb38bff)}, share);
            return shade(color, 0.95f + 0.07f * noise(x / (size / 4), y / (size / 4), 6));
        });
        return result;
    }

    std::array<Image, 6> panorama(const int size) {
        std::array<Image, 6> sides;
        for (int side = 0; side < 6; side++) {
            Image& image = sides[side] = Image(size, size);
            image.fill([&](const int column, const int row) {
                const float u = (static_cast<float>(column) + 0.5f) / static_cast<float>(size) * 2 - 1;
                const float v = 1 - (static_cast<float>(row) + 0.5f) / static_cast<float>(size) * 2;
                switch (side) {
                    case 0: return scene(u, v, 1);
                    case 1: return scene(1, v, -u);
                    case 2: return scene(-u, v, -1);
                    case 3: return scene(-1, v, u);
                    case 4: return scene(u, 1, -v);
                    default: return scene(u, -1, v);
                }
            });
        }
        return sides;
    }

    Image landscape(const int width, const int height, const float angle, const float horizon) {
        Image image(width, height);
        const float turn = angle * std::numbers::pi_v<float> / 180;
        const float s = std::sin(turn), c = std::cos(turn);
        image.fill([&](const int column, const int row) {
            const float u = (static_cast<float>(column) + 0.5f - static_cast<float>(width) / 2) / static_cast<float>(height) * 1.2f;
            const float v = (horizon - (static_cast<float>(row) + 0.5f) / static_cast<float>(height)) * 1.2f;
            return scene(u * c + s, v, c - u * s);
        });
        return image;
    }
}
