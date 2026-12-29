#include "Worn.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr int width = 20;  // Twice the 10 by 16 units of the cape, for finer patterns
        constexpr int height = 32;

        /// The bone has the name that the game gives to the capes, which makes it float behind the player when they move.
        Model cape(const Painter& outside, const Rgba inside) {
            Image back(width, height);
            back.fill([&](const int x, const int y) { return shade(outside(x, y), 0.95f + 0.07f * noise(x, y, 17)); });
            Image front(width, height);
            front.fill([&](const int x, const int y) { return shade(inside, 0.95f + 0.07f * noise(x, y, 18)); });

            Model model = Model::worn();
            model.add("cape", "body", {0, 24, 3}, {0, 180, 0});
            const auto at = [&](const Image& picture) {
                const auto [u, v] = model.place(picture);
                return FaceUv{static_cast<float>(u), static_cast<float>(v), static_cast<float>(picture.width), static_cast<float>(picture.height)};
            };
            const FaceUv outer = at(back), inner = at(front);
            Cube cube{.origin = {-5.05f, 7.9f, 2.95f}, .size = {10.1f, 16.1f, 1.05f}};
            cube.faces[North] = outer; // The bone looks backwards
            cube.faces[South] = inner;
            cube.faces[East] = {outer.u, outer.v, 1, outer.height};
            cube.faces[West] = {outer.u + outer.width - 1, outer.v, 1, outer.height};
            cube.faces[Up] = {outer.u, outer.v, outer.width, 1};
            cube.faces[Down] = {outer.u, outer.v + outer.height - 1, outer.width, 1};
            model.bones.back().cubes.push_back(cube);
            model.finish();
            return model;
        }

        float down(const int y) { return static_cast<float>(y) / (height - 1); }
        bool isBorder(const int x, const int y, const int size = 1) { return x < size || y < size || x >= width - size || y >= height - size; }

        /// Draws a picture in the middle of the cape, each pixel being repeated.
        Painter emblem(const Painter& background, const std::vector<std::string>& rows, const std::vector<std::pair<char, Rgba>>& palette, const int top, const int scale = 1) {
            const Image picture = Image::fromText(rows, palette);
            return [=](const int x, const int y) {
                const int left = (width - picture.width * scale) / 2;
                const Rgba color = x >= left && y >= top ? picture.get((x - left) / scale, (y - top) / scale) : Rgba{};
                return color.a > 0 ? color : background(x, y);
            };
        }

        Model reka() {
            const Painter background = [](const int x, const int y) { return isBorder(x, y) ? hex(0xb08cff) : gradient({hex(0x7c4dff), hex(0x4a22b8), hex(0x25105e)}, down(y)); };
            return cape(emblem(background, {"aa.bbbb.", "aa.bbbbb", "aa...bbb", "aa....bb", "aa...bbb", "aa.bbbbb", "aa.bbbb.", "aa......", "aa.aa...", "aa..aa..", "aa...aa."},
                               {{'a', hex(0xe6dbff)}, {'b', hex(0xffffff)}}, 7), hex(0x1c0d45));
        }
        Model night() {
            const Painter background = [](const int x, const int y) {
                const float dx = static_cast<float>(x) - 13.5f, dy = static_cast<float>(y) - 6.5f;
                if (std::hypot(dx, dy) < 3.6f && std::hypot(dx + 1.8f, dy + 1) > 3) return hex(0xfff3c4);
                if (y > 26 - static_cast<int>(3 * smoothNoise(static_cast<float>(x) * 0.4f, 0, 5))) return hex(0x0a0b1c);
                if (noise(x, y, 33) > 0.955f) return hex(0xffffff);
                return gradient({hex(0x0c1033), hex(0x2a1f66), hex(0x7a3a8f)}, down(y));
            };
            return cape(background, hex(0x0a0b1c));
        }
        Model fire() {
            return cape([](const int x, const int y) {
                const float level = 1 - down(y) + 0.35f * (smoothNoise(static_cast<float>(x) * 0.45f, static_cast<float>(y) * 0.16f, 12) - 0.5f);
                return level < 0.18f ? hex(0xfff08a) : level < 0.36f ? hex(0xffb52e) : level < 0.54f ? hex(0xf2621b) : level < 0.7f ? hex(0xa81f12) : hex(0x1d1214);
            }, hex(0x1d1214));
        }
        Model galaxy() {
            return cape([](const int x, const int y) {
                if (noise(x, y, 44) > 0.95f) return hex(0xffffff);
                return gradient({hex(0x0a0620), hex(0x34168a), hex(0xb03bd0), hex(0x2aa9e0), hex(0x0a0620)},
                                smoothNoise(static_cast<float>(x) * 0.13f + static_cast<float>(y) * 0.05f, static_cast<float>(y) * 0.12f, 14));
            }, hex(0x0a0620));
        }
        Model rainbow() { return cape([](const int x, const int y) { return hue(down(y) * 0.85f + static_cast<float>(x) * 0.006f, 0.72f, 1); }, hex(0xf2f2f7)); }
        Model royal() {
            const Painter background = [](const int x, const int y) {
                if (isBorder(x, y, 2)) return (x + y) % 5 == 0 ? hex(0x2a2430) : hex(0xf7f3ea);
                return gradient({hex(0xc71f37), hex(0x7d0f22)}, down(y));
            };
            return cape(emblem(background, {"a..a..a", "aa.a.aa", "aaaaaaa", "abacaba", "aaaaaaa"}, {{'a', hex(0xffcf3a)}, {'b', hex(0xffffff)}, {'c', hex(0x3f8bff)}}, 11, 2), hex(0xf7f3ea));
        }
        Model ocean() {
            return cape([](const int x, const int y) {
                const float wave = 9 + 2 * std::sin(static_cast<float>(x) * 0.75f);
                if (static_cast<float>(y) < wave - 1) return gradient({hex(0xffd8a0), hex(0xff9c8a)}, static_cast<float>(y) / 9);
                if (static_cast<float>(y) < wave + 1) return hex(0xffffff);
                const bool foam = std::abs(std::sin(static_cast<float>(x) * 0.6f + static_cast<float>(y / 5) * 2) * 2 + 2.5f - static_cast<float>(y % 5)) < 0.45f;
                return foam ? hex(0x8fe6ff) : gradient({hex(0x27a9e8), hex(0x0b4fa8), hex(0x062a66)}, down(y));
            }, hex(0x062a66));
        }
        Model blossom() {
            return cape([](const int x, const int y) {
                const float branch = 6 + static_cast<float>(x) * 0.5f + 1.5f * std::sin(static_cast<float>(x) * 0.6f);
                if (std::abs(static_cast<float>(y) - branch) < 1) return hex(0x5a3a2e);
                const bool flower = std::abs(static_cast<float>(y) - branch) < 5 && noise(x / 2, y / 2, 23) > 0.6f;
                if (flower || noise(x, y, 24) > 0.965f) return noise(x, y, 25) > 0.4f ? hex(0xff8fb8) : hex(0xffd0e0);
                return gradient({hex(0xfff6fa), hex(0xffe0ec)}, down(y));
            }, hex(0xff8fb8));
        }
        Model skull() {
            const Painter background = [](const int x, const int y) { return isBorder(x, y) ? hex(0xc41f2d) : gradient({hex(0x26232c), hex(0x0f0d13)}, down(y)); };
            return cape(emblem(background, {"..wwwwww..", ".wwwwwwww.", "wwwwwwwwwg", "wwwwwwwwwg", "wkkkwwkkkg", "wkrkwwkrkg", "wkkkwwkkkg", ".wwwkkwwg.", "..wwwwwg..", "..wkwkwg..", "..wkwkwg..",
                                            "..........", "ww......ww", ".www..wwg.", "...wwwg...", ".www..wwg.", "ww......gg"},
                               {{'w', hex(0xf0ecdf)}, {'g', hex(0xb5ad98)}, {'k', hex(0x17151b)}, {'r', hex(0xff3b3b)}}, 7), hex(0x5c0d16));
        }
        Model hearts() {
            return cape([](const int x, const int y) {
                static constexpr const char* heart[]{".#.#.", "#####", "#####", ".###.", "..#.."};
                const int row = y / 7, px = (x + (row % 2) * 4) % 7, py = y % 7;
                if (px < 5 && py < 5 && heart[py][px] == '#') return hex(0xffffff);
                return gradient({hex(0xff7aa8), hex(0xe8316f)}, down(y));
            }, hex(0xb8204f));
        }
        Model checkers() { return cape([](const int x, const int y) { return (x / 4 + y / 4) % 2 ? hex(0x17161c) : gradient({hex(0xffffff), hex(0xb9b3cc)}, down(y)); }, hex(0x17161c)); }
        Model circuit() {
            return cape([](const int x, const int y) {
                const int cell = static_cast<int>(noise(x / 5, y / 5, 61) * 4);
                const int px = x % 5, py = y % 5;
                const bool line = (cell == 0 && px == 2) || (cell == 1 && py == 2) || (cell == 2 && (px == 2 || py == 2)) || (cell == 3 && ((px == 2 && py >= 2) || (py == 2 && px >= 2)));
                if (px == 2 && py == 2 && cell != 1) return hex(0xffffff);
                return line ? mix(hex(0x1cf5ff), hex(0xff2bd6), down(y)) : hex(0x0e0f1a);
            }, hex(0x0e0f1a));
        }
        Model gold() {
            return cape([](const int x, const int y) {
                if (isBorder(x, y, 2)) return hex(0xffcf4a);
                const float diamond = std::fmod(std::abs(static_cast<float>(x) - 9.5f) + std::abs(static_cast<float>(y) - 15.5f), 6.f);
                return diamond < 1 ? hex(0xd99a22) : gradient({hex(0x26232e), hex(0x131118)}, down(y));
            }, hex(0xc4860f));
        }
        Model tricolour() { return cape([](const int x, int) { return x < 7 ? hex(0x000091) : x < 13 ? hex(0xffffff) : hex(0xe1000f); }, hex(0xf2f2f7)); }
        Model toxic() {
            return cape([](const int x, const int y) {
                const float drop = 13 + 9 * noise(x / 3, 1, 71) + (x % 3 == 1 ? 1.f : 0.f);
                if (static_cast<float>(y) > drop) return hex(0x15181a);
                return static_cast<float>(y) > drop - 1.5f ? hex(0xe6ff9a) : gradient({hex(0x8dff3a), hex(0x37b81a)}, down(y) * 1.6f);
            }, hex(0x15181a));
        }
    }

    std::span<const Item> capes() {
        static constexpr Item list[]{
            {"reka", {"Rekaclient", "Rekaclient"}, reka},
            {"night", {"Night", "Nuit"}, night},
            {"galaxy", {"Galaxy", "Galaxie"}, galaxy},
            {"fire", {"Fire", "Feu"}, fire},
            {"skull", {"Skull", "Tête de mort"}, skull},
            {"royal", {"Royal", "Royale"}, royal},
            {"gold", {"Black and Gold", "Noir et or"}, gold},
            {"ocean", {"Ocean", "Océan"}, ocean},
            {"blossom", {"Blossom", "Cerisier"}, blossom},
            {"hearts", {"Hearts", "Cœurs"}, hearts},
            {"rainbow", {"Rainbow", "Arc-en-ciel"}, rainbow},
            {"circuit", {"Circuit", "Circuit"}, circuit},
            {"toxic", {"Toxic", "Toxique"}, toxic},
            {"checkers", {"Checkers", "Damier"}, checkers},
            {"tricolour", {"France", "France"}, tricolour},
        };
        return list;
    }
}
