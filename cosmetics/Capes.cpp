#include "Worn.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <string_view>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr int width = 20;  // Twice the 10 by 16 units of the cape, for finer patterns
        constexpr int height = 32;

        /// The bone has the name that the game gives to the capes, which makes it float behind the player when they move.
        Model cape(const Image& back, const Rgba inside) {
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

        Model cape(const Painter& outside, const Rgba inside) {
            Image back(width, height);
            back.fill([&](const int x, const int y) { return shade(outside(x, y), 0.95f + 0.07f * noise(x, y, 17)); });
            return cape(back, inside);
        }

        struct OwnCape {
            std::mutex mutex;
            Image picture;
            std::atomic<int> version = 0;
        };
        OwnCape& ownCape() {
            static OwnCape cape;
            return cape;
        }
        Model custom();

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

        float waves(const int x, const int y, const float width, const float height_, const int seed) { return smoothNoise(static_cast<float>(x) * width, static_cast<float>(y) * height_, seed); }

        Model synthwave() {
            return cape([](const int x, const int y) {
                const float dx = static_cast<float>(x) - 9.5f, dy = static_cast<float>(y) - 11;
                if (y < 18 && std::hypot(dx, dy) < 6.4f) return y > 9 && y % 3 == 0 ? hex(0x3a1470) : gradient({hex(0xffe04a), hex(0xff8a3c), hex(0xff2bd6)}, (dy + 6) / 12);
                if (y < 18) return noise(x, y, 91) > 0.95f ? hex(0xffffff) : gradient({hex(0x120636), hex(0x3a1470), hex(0x8a1fa0)}, static_cast<float>(y) / 18);
                const float depth = static_cast<float>(y - 17); // The grid comes closer towards the bottom
                const bool line = y == 18 || y == 20 || y == 23 || y == 27 || std::fmod(std::abs(dx) / depth * 9 + 0.4f, 4.f) < 0.8f;
                return line ? hex(0x1cf5ff) : hex(0x1a0840);
            }, hex(0x1a0840));
        }
        Model aurora() {
            return cape([](const int x, const int y) {
                if (static_cast<float>(y) > 27 - 5 * waves(x, 0, 0.5f, 0, 6)) return hex(0x070b18);
                const float curtain = waves(x, y, 0.35f, 0.07f, 19) - 0.3f * down(y);
                if (curtain > 0.5f) return gradient({hex(0x18d8a0), hex(0x5affc0), hex(0xd8fff0)}, (curtain - 0.5f) * 3);
                if (curtain > 0.36f) return hex(0x2a6fd0);
                return noise(x, y, 92) > 0.96f ? hex(0xffffff) : gradient({hex(0x0a1030), hex(0x1a2a5a)}, down(y));
            }, hex(0x070b18));
        }
        Model lava() {
            return cape([](const int x, const int y) {
                const float n = std::abs(waves(x, y, 0.3f, 0.3f, 93) - 0.5f);
                return n < 0.05f ? hex(0xffe06a) : n < 0.1f ? hex(0xff8a1f) : n < 0.15f ? hex(0xc4310b) : shade(hex(0x2c1c1a), 0.9f + 0.3f * noise(x, y, 94));
            }, hex(0x1c1110));
        }
        Model lightning() {
            const Painter background = [](const int x, const int y) { return isBorder(x, y) ? hex(0xffe04a) : gradient({hex(0x232a4a), hex(0x10132a)}, down(y)); };
            return cape(emblem(background, {".....yyy", "....yyy.", "...yyy..", "..yyy...", ".yyyyyyy", "yyyyyyw.", "...yyw..", "..yyw...", "..yw....", ".yw.....", ".w......"}, {{'y', hex(0xffd23c)}, {'w', hex(0xfff6b0)}}, 5, 2), hex(0x10132a));
        }
        Model web() {
            return cape([](const int x, const int y) {
                const float dx = static_cast<float>(x) + 0.5f, dy = static_cast<float>(y) + 0.5f; // From a corner
                const float angle = std::atan2(dy, dx) * 6, ring = std::hypot(dx, dy) / 5 + 0.3f * std::abs(std::sin(angle));
                const bool thread = std::abs(std::sin(angle)) < 0.16f || ring - std::floor(ring) < 0.2f;
                return thread ? hex(0xd8d4e6) : gradient({hex(0x2a2338), hex(0x120e1a)}, down(y));
            }, hex(0x120e1a));
        }
        Model sky() {
            return cape([](const int x, const int y) {
                const float cloud = waves(x, y, 0.2f, 0.36f, 95);
                return cloud > 0.62f ? hex(0xffffff) : cloud > 0.55f ? hex(0xdcefff) : gradient({hex(0x2f8fe8), hex(0x8fd4ff)}, down(y));
            }, hex(0xdcefff));
        }
        Model forest() {
            return cape([](const int x, const int y) {
                const auto tree = [&](const float middle, const float top, const float size) {
                    const float level = static_cast<float>(y) - top;
                    return level >= 0 && std::abs(static_cast<float>(x) - middle) < std::fmod(level, 5.f) * 0.5f + level * 0.13f * size;
                };
                if (tree(5, 13, 1.1f) || tree(14.5f, 11, 1.2f)) return (x + y) % 4 ? hex(0x174a2c) : hex(0x1f5f38);
                if (tree(1, 9, 1) || tree(10, 8, 1) || tree(19, 9, 1)) return hex(0x3a7a5a);
                return gradient({hex(0xffd8a0), hex(0xffb08a), hex(0x8fb0a0)}, down(y) * 1.5f);
            }, hex(0x174a2c));
        }
        Model leopard() {
            return cape([](const int x, const int y) {
                const float n = waves(x, y, 0.62f, 0.62f, 96);
                return n > 0.74f ? hex(0x8a5a22) : n > 0.6f ? hex(0x2a1a0e) : shade(hex(0xe8b45a), 0.94f + 0.1f * noise(x, y, 97));
            }, hex(0xf2dcae));
        }
        Model zebra() {
            return cape([](const int x, const int y) { return std::sin((static_cast<float>(y) + 3 * std::sin(static_cast<float>(x) * 0.5f) + 5 * waves(x, y, 0.2f, 0.2f, 98)) * 0.95f) > 0 ? hex(0xf6f4f0) : hex(0x1a181e); }, hex(0x1a181e));
        }
        Model scales() {
            return cape([](const int x, const int y) {
                const int row = y / 4, px = (x + (row % 2) * 2) % 4, py = y % 4;
                const Rgba green = gradient({hex(0x2fc070), hex(0x0f6a4a), hex(0x083a30)}, down(y));
                return py == 3 || (py == 2 && (px == 0 || px == 3)) ? shade(green, 0.55f) : px == 1 && py == 0 ? shade(green, 1.5f) : green;
            }, hex(0x083a30));
        }
        Model equalizer() {
            return cape([](const int x, const int y) {
                const int bar = x / 3, level = 4 + static_cast<int>(16 * noise(bar, 7, 99));
                if (x % 3 == 2 || y % 2 || y < 8 || y > 28 || 28 - y > level) return hex(0x0f0e18);
                return gradient({hex(0x2bff8a), hex(0xffe04a), hex(0xff3b5c)}, static_cast<float>(28 - y) / 20);
            }, hex(0x0f0e18));
        }
        Model invader() {
            const Painter background = [](const int x, const int y) { return noise(x, y, 100) > 0.96f ? hex(0xffffff) : hex(0x0b0a18); };
            return cape(emblem(background, {"g.....g", ".g...g.", ".ggggg.", "gg.g.gg", "ggggggg", "g.ggg.g", "g.g.g.g", "..g.g.."}, {{'g', hex(0x5affa0)}}, 8, 2), hex(0x0b0a18));
        }

        // ---- Flags. The top of the cape is the left of the ones that are upright on a pole

        Painter across(const Rgba a, const Rgba b, const Rgba c) { return [=](int, const int y) { return y < 11 ? a : y < 21 ? b : c; }; }
        Painter along(const Rgba a, const Rgba b, const Rgba c) { return [=](const int x, int) { return x < 7 ? a : x < 13 ? b : c; }; }
        const std::vector<std::string> star{"...a...", "...a...", "aaaaaaa", ".aaaaa.", "..aaa..", ".aa.aa.", ".a...a."};

        Model italy() { return cape(along(hex(0x008c45), hex(0xf4f9ff), hex(0xcd212a)), hex(0xf2f2f7)); }
        Model belgium() { return cape(along(hex(0x17161a), hex(0xfdda24), hex(0xef3340)), hex(0x17161a)); }
        Model germany() { return cape(across(hex(0x17161a), hex(0xdd0000), hex(0xffce00)), hex(0x17161a)); }
        Model spain() { return cape([](int, const int y) { return y < 8 || y >= 24 ? hex(0xaa151b) : hex(0xf1bf00); }, hex(0xaa151b)); }
        Model portugal() { return cape(emblem([](int, const int y) { return y < 13 ? hex(0x006600) : hex(0xff0000); }, {".yyy.", "yrwry", "yrrry", "yrrry", ".yyy."}, {{'y', hex(0xffe000)}, {'r', hex(0xe01020)}, {'w', hex(0xffffff)}}, 8, 2), hex(0xff0000)); }
        Model japan() { return cape([](const int x, const int y) { return std::hypot(static_cast<float>(x) - 9.5f, static_cast<float>(y) - 15.5f) < 6 ? hex(0xbc002d) : hex(0xfbfbfd); }, hex(0xfbfbfd)); }
        Model switzerland() { return cape(emblem([](int, int) { return hex(0xda291c); }, {"..ww..", "..ww..", "wwwwww", "wwwwww", "..ww..", "..ww.."}, {{'w', hex(0xffffff)}}, 10, 2), hex(0xda291c)); }
        Model morocco() { return cape(emblem([](int, int) { return hex(0xc1272d); }, {"...a...", "..a.a..", "aaaaaaa", ".a...a.", "..a.a..", ".a.a.a.", "a.....a"}, {{'a', hex(0x006233)}}, 9, 2), hex(0xc1272d)); }
        Model algeria() {
            return cape([](const int x, const int y) {
                const float dx = static_cast<float>(x) - 9.5f, dy = static_cast<float>(y) - 15.5f;
                if (std::hypot(dx, dy) < 6.6f && std::hypot(dx - 2, dy) > 5.4f) return hex(0xd21034);
                const int sx = x - 9, sy = y - 12;
                if (sx >= 0 && sy >= 0 && sx < 7 && sy < 7 && star[static_cast<size_t>(sy)][static_cast<size_t>(sx)] == 'a') return hex(0xd21034);
                return x < 10 ? hex(0x006233) : hex(0xffffff);
            }, hex(0x006233));
        }
        Model tunisia() {
            return cape([](const int x, const int y) {
                const float dx = static_cast<float>(x) - 9.5f, dy = static_cast<float>(y) - 15.5f, distance = std::hypot(dx, dy);
                if (distance > 7.4f) return hex(0xe70013);
                if (distance < 5.4f && std::hypot(dx - 1.6f, dy) > 4.2f) return hex(0xe70013);
                return std::hypot(dx - 1.8f, dy) < 1.9f ? hex(0xe70013) : hex(0xffffff);
            }, hex(0xe70013));
        }
        Model netherlands() { return cape(across(hex(0xae1c28), hex(0xfbfbfd), hex(0x21468b)), hex(0xae1c28)); }
        Model luxembourg() { return cape(across(hex(0xed2939), hex(0xfbfbfd), hex(0x00a1de)), hex(0xed2939)); }
        Model austria() { return cape(across(hex(0xc8102e), hex(0xfbfbfd), hex(0xc8102e)), hex(0xc8102e)); }
        Model ireland() { return cape(along(hex(0x169b62), hex(0xfbfbfd), hex(0xff883e)), hex(0x169b62)); }
        Model ivoryCoast() { return cape(along(hex(0xff8200), hex(0xfbfbfd), hex(0x009a44)), hex(0xff8200)); }
        Model mali() { return cape(along(hex(0x14b53a), hex(0xfcd116), hex(0xce1126)), hex(0x14b53a)); }
        Model guinea() { return cape(along(hex(0xce1126), hex(0xfcd116), hex(0x009460)), hex(0xce1126)); }
        Model senegal() { return cape(emblem(along(hex(0x00853f), hex(0xfdef42), hex(0xe31b23)), star, {{'a', hex(0x00853f)}}, 12, 1), hex(0x00853f)); }
        Model cameroon() { return cape(emblem(along(hex(0x007a5e), hex(0xce1126), hex(0xfcd116)), star, {{'a', hex(0xfcd116)}}, 12, 1), hex(0x007a5e)); }
        Model poland() { return cape([](int, const int y) { return y < 16 ? hex(0xfbfbfd) : hex(0xdc143c); }, hex(0xdc143c)); }
        Model ukraine() { return cape([](int, const int y) { return y < 16 ? hex(0x0057b7) : hex(0xffd700); }, hex(0x0057b7)); }
        Model sweden() { return cape([](const int x, const int y) { return (y >= 9 && y < 13) || (x >= 8 && x < 12) ? hex(0xfecc02) : hex(0x006aa7); }, hex(0x006aa7)); }
        Model finland() { return cape([](const int x, const int y) { return (y >= 9 && y < 13) || (x >= 8 && x < 12) ? hex(0x003580) : hex(0xfbfbfd); }, hex(0xfbfbfd)); }
        Model denmark() { return cape([](const int x, const int y) { return (y >= 9 && y < 13) || (x >= 8 && x < 12) ? hex(0xfbfbfd) : hex(0xc8102e); }, hex(0xc8102e)); }
        Model turkey() {
            return cape([](const int x, const int y) {
                const float dx = static_cast<float>(x) - 8, dy = static_cast<float>(y) - 15.5f;
                return (std::hypot(dx, dy) < 6 && std::hypot(dx - 1.8f, dy) > 4.8f) || std::hypot(dx - 5.5f, dy) < 1.8f ? hex(0xfbfbfd) : hex(0xe30a17);
            }, hex(0xe30a17));
        }
        Model brazil() {
            return cape([](const int x, const int y) {
                const float dx = std::abs(static_cast<float>(x) - 9.5f), dy = std::abs(static_cast<float>(y) - 15.5f);
                if (std::hypot(dx, dy) < 4.4f) return std::abs(static_cast<float>(y) - 15.5f + dx * 0.2f) < 0.7f ? hex(0xfbfbfd) : hex(0x002776);
                return dx / 8.5f + dy / 13 < 1 ? hex(0xffdf00) : hex(0x009c3b);
            }, hex(0x009c3b));
        }
        Model watermelon() {
            return cape([](const int x, const int y) {
                if (y > 27) return (x / 2) % 2 ? hex(0x1f6a34) : hex(0x2f9a4a);
                if (y > 25) return hex(0xe8f8d0);
                return noise(x / 2, y / 3, 121) > 0.86f && y % 3 != 0 ? hex(0x2a1214) : gradient({hex(0xff6a7a), hex(0xe8283f)}, down(y));
            }, hex(0x1f6a34));
        }
        Model candy() { return cape([](const int x, const int y) { return ((x + y) / 4) % 2 ? hex(0xff8ac8) : hex(0xfff2fa); }, hex(0xff8ac8)); }
        Model matrix() {
            return cape([](const int x, const int y) {
                const int start = static_cast<int>(40 * noise(x, 0, 123)) - 8, tail = y - start;
                if (tail < 0 || tail > 14 || noise(x, y, 124) < 0.3f) return hex(0x041008);
                return tail > 12 ? hex(0xd8ffe0) : mix(hex(0x06401a), hex(0x2bff6a), static_cast<float>(tail) / 14);
            }, hex(0x041008));
        }
        Model bricks() {
            return cape([](const int x, const int y) {
                const int row = y / 4;
                return y % 4 == 3 || (x + (row % 2) * 4) % 8 == 7 ? hex(0xc8beb4) : shade(hex(0xa8432f), 0.85f + 0.3f * noise((x + (row % 2) * 4) / 8, row, 125));
            }, hex(0xa8432f));
        }
        Model honeycomb() {
            return cape([](const int x, const int y) {
                const int row = y / 4, px = (x + (row % 2) * 3) % 6, py = y % 4;
                return px == 0 || (py == 0 && px != 3) ? hex(0xb86a0c) : noise((x + (row % 2) * 3) / 6, row, 126) > 0.8f ? hex(0xffe9a0) : hex(0xffb41f);
            }, hex(0xb86a0c));
        }

        Model custom() {
            Image picture;
            {
                const std::lock_guard lock(ownCape().mutex);
                picture = ownCape().picture;
            }
            if (picture.pixels.empty()) return cape(emblem([](const int x, const int y) { return isBorder(x, y) && (x + y) % 4 < 2 ? hex(0xa874ff) : hex(0x2a2638); }, {"..aa..", "..aa..", "aaaaaa", "aaaaaa", "..aa..", "..aa.."}, {{'a', hex(0xa874ff)}}, 10, 2), hex(0x1c1928));
            const Rgba edge = picture.get(picture.width / 2, picture.height - 1);
            return cape(picture, {edge.r, edge.g, edge.b, 255});
        }
    }

    void setCustomCape(const Image& picture) {
        constexpr int across = 60, along = 96; // Finer than the others: it may be a photo
        Image cape;
        if (picture.width > 0 && picture.height > 0) {
            cape = Image(across, along);
            // The largest part of the picture that has the shape of the cape
            const float scale = std::min(static_cast<float>(picture.width) / across, static_cast<float>(picture.height) / along);
            const float left = (static_cast<float>(picture.width) - across * scale) / 2, top = (static_cast<float>(picture.height) - along * scale) / 2;
            for (int y = 0; y < along; y++) {
                for (int x = 0; x < across; x++) {
                    const auto start = [&](const float from, const int i) { return static_cast<int>(from + static_cast<float>(i) * scale); };
                    int red = 0, green = 0, blue = 0, count = 0;
                    const int endX = std::max(start(left, x) + 1, start(left, x + 1)), endY = std::max(start(top, y) + 1, start(top, y + 1));
                    for (int py = start(top, y); py < endY; py += std::max(1, (endY - start(top, y)) / 8))
                        for (int px = start(left, x); px < endX; px += std::max(1, (endX - start(left, x)) / 8)) {
                            const Rgba color = mix(hex(0x1c1928), picture.get(std::min(px, picture.width - 1), std::min(py, picture.height - 1)), static_cast<float>(picture.get(std::min(px, picture.width - 1), std::min(py, picture.height - 1)).a) / 255);
                            red += color.r, green += color.g, blue += color.b, count++;
                        }
                    cape.pixels[static_cast<size_t>(y) * across + static_cast<size_t>(x)] = {static_cast<uint8_t>(red / count), static_cast<uint8_t>(green / count), static_cast<uint8_t>(blue / count), 255};
                }
            }
        }
        const std::lock_guard lock(ownCape().mutex);
        ownCape().picture = std::move(cape);
        ++ownCape().version;
    }

    Image customCape() {
        const std::lock_guard lock(ownCape().mutex);
        return ownCape().picture;
    }
    bool hasCustomCape() {
        const std::lock_guard lock(ownCape().mutex);
        return !ownCape().picture.pixels.empty();
    }
    int customCapeVersion() { return ownCape().version; }
    bool isCustomCape(const Item& item) { return item.build == &custom; }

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
            {"synthwave", {"Synthwave", "Synthwave"}, synthwave},
            {"aurora", {"Aurora", "Aurore boréale"}, aurora},
            {"lava", {"Lava", "Lave"}, lava},
            {"lightning", {"Lightning", "Éclair"}, lightning},
            {"web", {"Web", "Toile d'araignée"}, web},
            {"scales", {"Dragon Scales", "Écailles de dragon"}, scales},
            {"sky", {"Sky", "Ciel"}, sky},
            {"forest", {"Forest", "Forêt"}, forest},
            {"leopard", {"Leopard", "Léopard"}, leopard},
            {"zebra", {"Zebra", "Zèbre"}, zebra},
            {"equalizer", {"Equalizer", "Égaliseur"}, equalizer},
            {"invader", {"Invader", "Envahisseur"}, invader},
            {"custom", {"Your Own Cape", "Ta propre cape"}, custom},
            {"tricolour", {"France", "France"}, tricolour},
            {"belgium", {"Belgium", "Belgique"}, belgium},
            {"switzerland", {"Switzerland", "Suisse"}, switzerland},
            {"morocco", {"Morocco", "Maroc"}, morocco},
            {"algeria", {"Algeria", "Algérie"}, algeria},
            {"tunisia", {"Tunisia", "Tunisie"}, tunisia},
            {"portugal", {"Portugal", "Portugal"}, portugal},
            {"spain", {"Spain", "Espagne"}, spain},
            {"italy", {"Italy", "Italie"}, italy},
            {"germany", {"Germany", "Allemagne"}, germany},
            {"japan", {"Japan", "Japon"}, japan},
            {"netherlands", {"Netherlands", "Pays-Bas"}, netherlands},
            {"luxembourg", {"Luxembourg", "Luxembourg"}, luxembourg},
            {"austria", {"Austria", "Autriche"}, austria},
            {"ireland", {"Ireland", "Irlande"}, ireland},
            {"ivory_coast", {"Ivory Coast", "Côte d'Ivoire"}, ivoryCoast},
            {"mali", {"Mali", "Mali"}, mali},
            {"guinea", {"Guinea", "Guinée"}, guinea},
            {"senegal", {"Senegal", "Sénégal"}, senegal},
            {"cameroon", {"Cameroon", "Cameroun"}, cameroon},
            {"poland", {"Poland", "Pologne"}, poland},
            {"ukraine", {"Ukraine", "Ukraine"}, ukraine},
            {"sweden", {"Sweden", "Suède"}, sweden},
            {"finland", {"Finland", "Finlande"}, finland},
            {"denmark", {"Denmark", "Danemark"}, denmark},
            {"turkey", {"Turkey", "Turquie"}, turkey},
            {"brazil", {"Brazil", "Brésil"}, brazil},
            {"watermelon", {"Watermelon", "Pastèque"}, watermelon},
            {"candy", {"Candy", "Bonbon"}, candy},
            {"matrix", {"Code", "Code"}, matrix},
            {"bricks", {"Bricks", "Briques"}, bricks},
            {"honeycomb", {"Honeycomb", "Alvéoles"}, honeycomb},
        };
        return list;
    }
}
