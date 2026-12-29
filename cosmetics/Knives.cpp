#include "Knives.hpp"

#include <algorithm>
#include <map>
#include <mutex>
#include <ranges>

namespace Cosmetics {
    namespace {
        enum class Part { Blade, Handle, Grip, Metal, Pin }; ///< Grip: the darker bands of the handle. Pin: always shows the material

        enum class Trick { Roll, Ring, Butterfly, Fold }; ///< What the knife does when the player takes it out

        struct Shape {
            Part part;
            std::vector<Point> points;     ///< A polygon. The handle is on the left and the edge below, on a grid of 46 by 24
            float ring = 0, thickness = 0; ///< Or a ring around the first point
            bool moves = false;            ///< Turns around the hinge
        };

        struct KnifeDesign {
            const char* id;
            std::vector<Shape> shapes;
            std::vector<Shape> holes;
            Point grip{12, 12};  ///< Where the hand is
            Trick trick = Trick::Roll;
            Point hinge{12, 12};
            bool isDouble = false; ///< Sharp on both sides
        };

        constexpr int gridWidth = 46;
        constexpr int gridHeight = 24;
        constexpr float pixelSize = 0.5f;

        const std::vector<KnifeDesign>& designs() {
            using enum Part;
            static const std::vector<KnifeDesign> all{
                {.id = "karambit",
                 .shapes = {{Handle, {{9, 8}, {14, 5.5f}, {20, 5}, {25, 5.5f}, {25, 11}, {20, 11}, {15, 12}, {10.5f, 14}}},
                            {Grip, {{12, 7}, {14, 6}, {16, 11.5f}, {14, 12.3f}}}, {Grip, {{17.5f, 5}, {19.5f, 5}, {20.5f, 11}, {18.5f, 11.2f}}},
                            {Metal, {{6, 11.5f}}, 4, 2.6f}, {Metal, {{23.5f, 4.5f}, {26.5f, 4.5f}, {26.5f, 12}, {23.5f, 12}}},
                            {Blade, {{26, 4.6f}, {31, 3.8f}, {36, 5.2f}, {40, 8.5f}, {42.6f, 13.5f}, {43.4f, 20.5f}, {40, 16}, {36, 12.8f}, {31.5f, 11.4f}, {26, 11.6f}}},
                            {Pin, {{15.5f, 7.6f}, {17.4f, 7.6f}, {17.4f, 9.5f}, {15.5f, 9.5f}}}},
                 .grip = {15, 9}, .trick = Trick::Ring, .hinge = {6, 11.5f}},
                {.id = "butterfly",
                 .shapes = {{Handle, {{2, 6.2f}, {20, 7.5f}, {20, 11}, {2, 10.2f}}}, {Blade, {{20, 8}, {37, 7.6f}, {43.5f, 11}, {38, 15.6f}, {20, 15.2f}}},
                            {Handle, {{2, 13.8f}, {20, 12.4f}, {20, 16}, {2, 17.8f}}, 0, 0, true},
                            {Metal, {{18.5f, 7}, {22, 7}, {22, 11}, {18.5f, 11}}}, {Metal, {{18.5f, 12.4f}, {22, 12.4f}, {22, 16.2f}, {18.5f, 16.2f}}},
                            {Pin, {{19.4f, 8.2f}, {21.2f, 8.2f}, {21.2f, 10}, {19.4f, 10}}}, {Pin, {{19.4f, 13.4f}, {21.2f, 13.4f}, {21.2f, 15.2f}, {19.4f, 15.2f}}},
                            {Metal, {{1, 6}, {3, 6}, {3, 10.4f}, {1, 10.4f}}}, {Metal, {{1, 13.6f}, {3, 13.6f}, {3, 18}, {1, 18}}, 0, 0, true}},
                 .holes = {{Blade, {{5, 7.8f}, {8, 8}, {8, 9.2f}, {5, 9}}}, {Blade, {{10, 8.2f}, {13, 8.4f}, {13, 9.6f}, {10, 9.4f}}},
                           {Blade, {{5, 15.2f}, {8, 15}, {8, 16.2f}, {5, 16.4f}}}, {Blade, {{10, 14.6f}, {13, 14.4f}, {13, 15.6f}, {10, 15.8f}}}},
                 .grip = {12, 12}, .trick = Trick::Butterfly, .hinge = {20.3f, 14.2f}},
                {.id = "bayonet",
                 .shapes = {{Handle, {{4, 9}, {15, 9}, {15, 15}, {4, 15}}}, {Grip, {{6, 9}, {7.2f, 9}, {7.2f, 15}, {6, 15}}}, {Grip, {{9, 9}, {10.2f, 9}, {10.2f, 15}, {9, 15}}},
                            {Grip, {{12, 9}, {13.2f, 9}, {13.2f, 15}, {12, 15}}}, {Metal, {{1.5f, 8}, {4, 8}, {4, 16}, {1.5f, 16}}},
                            {Metal, {{15, 5}, {17.5f, 5}, {17.5f, 18}, {15, 18}}}, {Blade, {{17.5f, 9}, {38, 9}, {44.5f, 12}, {38, 15}, {17.5f, 15}}},
                            {Metal, {{19, 11.5f}, {35, 11.5f}, {35, 12.5f}, {19, 12.5f}}}, {Pin, {{2, 11}, {4, 11}, {4, 13}, {2, 13}}}},
                 .isDouble = true},
                {.id = "m9",
                 .shapes = {{Handle, {{3.5f, 8.5f}, {15, 8.5f}, {15, 15.5f}, {3.5f, 15.5f}}}, {Grip, {{5, 8.5f}, {6.2f, 8.5f}, {6.2f, 15.5f}, {5, 15.5f}}},
                            {Grip, {{7.6f, 8.5f}, {8.8f, 8.5f}, {8.8f, 15.5f}, {7.6f, 15.5f}}}, {Grip, {{10.2f, 8.5f}, {11.4f, 8.5f}, {11.4f, 15.5f}, {10.2f, 15.5f}}},
                            {Grip, {{12.8f, 8.5f}, {14, 8.5f}, {14, 15.5f}, {12.8f, 15.5f}}}, {Metal, {{1, 9}, {3.5f, 9}, {3.5f, 15}, {1, 15}}},
                            {Metal, {{15, 6}, {17.2f, 6}, {17.2f, 18.5f}, {15, 18.5f}}}, {Metal, {{16, 5}}, 2.2f, 1.6f},
                            {Blade, {{17.2f, 7.6f}, {32, 7.6f}, {37, 9.6f}, {44.5f, 9.8f}, {41, 14.2f}, {36, 16.6f}, {17.2f, 16.6f}}},
                            {Metal, {{19, 12}, {33, 12}, {33, 13}, {19, 13}}}, {Pin, {{1.5f, 11}, {3.5f, 11}, {3.5f, 13}, {1.5f, 13}}}},
                 .holes = {{Blade, {{20, 7}, {21, 7}, {21, 8.6f}, {20, 8.6f}}}, {Blade, {{22.5f, 7}, {23.5f, 7}, {23.5f, 8.6f}, {22.5f, 8.6f}}},
                           {Blade, {{25, 7}, {26, 7}, {26, 8.6f}, {25, 8.6f}}}, {Blade, {{27.5f, 7}, {28.5f, 7}, {28.5f, 8.6f}, {27.5f, 8.6f}}}}},
                {.id = "flip",
                 .shapes = {{Handle, {{2, 11}, {6, 9}, {20, 8.4f}, {21, 15}, {8, 16.2f}, {3, 15.4f}}}, {Grip, {{7, 11.4f}, {17, 10.8f}, {17, 12.6f}, {7, 13.4f}}},
                            {Metal, {{19, 8}, {22.5f, 8}, {22.5f, 15.4f}, {19, 15.4f}}}, {Pin, {{19.8f, 10.8f}, {21.8f, 10.8f}, {21.8f, 12.8f}, {19.8f, 12.8f}}},
                            {Blade, {{22, 8.6f}, {30, 7.6f}, {37, 6}, {43.6f, 2.8f}, {41, 9}, {35.5f, 13.6f}, {29, 15.2f}, {22, 15}}, 0, 0, true}},
                 .trick = Trick::Fold, .hinge = {21, 11.8f}},
                {.id = "gut",
                 .shapes = {{Handle, {{2, 9.6f}, {16, 8.6f}, {19, 9}, {19, 15.4f}, {8, 16.4f}, {2, 15}}}, {Grip, {{5, 11}, {15, 10.4f}, {15, 12}, {5, 12.6f}}},
                            {Metal, {{18, 7.6f}, {21, 7.6f}, {21, 16.6f}, {18, 16.6f}}}, {Pin, {{15.6f, 11.4f}, {17.6f, 11.4f}, {17.6f, 13.4f}, {15.6f, 13.4f}}},
                            {Blade, {{21, 7.4f}, {34, 7.2f}, {38, 5.2f}, {40.5f, 6.4f}, {43, 10}, {40.5f, 14.6f}, {35, 16.8f}, {21, 16}}}},
                 .holes = {{Blade, {{33.4f, 6}, {37.6f, 7.8f}, {38.4f, 9.4f}, {36.4f, 10}, {34.4f, 8.8f}}}}},
                {.id = "hunter",
                 .shapes = {{Handle, {{2, 8.6f}, {15, 8.6f}, {18, 9.4f}, {18, 15.6f}, {5, 16.4f}, {1.6f, 15}}}, {Grip, {{4.6f, 8.6f}, {6, 8.6f}, {6, 16.4f}, {4.6f, 16.4f}}},
                            {Grip, {{8.6f, 8.6f}, {10, 8.6f}, {10, 16.2f}, {8.6f, 16.2f}}}, {Grip, {{12.6f, 8.6f}, {14, 8.6f}, {14, 16}, {12.6f, 16}}},
                            {Metal, {{18, 6.6f}, {20.4f, 6.6f}, {20.4f, 17.6f}, {18, 17.6f}}}, {Blade, {{20.4f, 7.4f}, {37, 7}, {44.5f, 11.2f}, {37.6f, 17.2f}, {24, 17}, {20.4f, 15.6f}}},
                            {Pin, {{2, 11}, {3.8f, 11}, {3.8f, 13}, {2, 13}}}},
                 .holes = {{Blade, {{25, 9.2f}, {31, 9.2f}, {31, 10.4f}, {25, 10.4f}}}}},
                {.id = "bowie",
                 .shapes = {{Handle, {{3, 9}, {15, 9}, {15, 15.4f}, {3, 15.8f}}}, {Grip, {{7.4f, 9}, {10.4f, 9}, {10.4f, 15.6f}, {7.4f, 15.6f}}},
                            {Metal, {{1, 8.4f}, {3.4f, 8.4f}, {3.4f, 16.4f}, {1, 16.4f}}}, {Metal, {{15, 5.6f}, {17, 5.6f}, {17, 19}, {15, 19}}},
                            {Blade, {{17, 7}, {32, 7}, {37, 9.6f}, {41, 9.4f}, {45, 7.6f}, {43, 13}, {38, 17}, {32, 18.4f}, {17, 18}}},
                            {Pin, {{8, 11.4f}, {9.8f, 11.4f}, {9.8f, 13.2f}, {8, 13.2f}}}}},
                {.id = "kunai",
                 .shapes = {{Handle, {{7, 10.4f}, {19, 10.4f}, {19, 13.8f}, {7, 13.8f}}}, {Grip, {{8, 10.2f}, {9.4f, 10.2f}, {10.6f, 14}, {9.2f, 14}}},
                            {Grip, {{11, 10.2f}, {12.4f, 10.2f}, {13.6f, 14}, {12.2f, 14}}}, {Grip, {{14, 10.2f}, {15.4f, 10.2f}, {16.6f, 14}, {15.2f, 14}}},
                            {Metal, {{4, 12}}, 3, 2}, {Blade, {{19, 9.8f}, {25.5f, 5.4f}, {44.5f, 12}, {25.5f, 18.6f}, {19, 14.2f}}},
                            {Metal, {{22, 11.5f}, {38, 11.5f}, {38, 12.5f}, {22, 12.5f}}}, {Pin, {{17.6f, 11}, {19.4f, 11}, {19.4f, 13}, {17.6f, 13}}}},
                 .grip = {13, 12}, .trick = Trick::Ring, .hinge = {4, 12}, .isDouble = true},
                {.id = "stiletto",
                 .shapes = {{Handle, {{2, 10}, {6, 9.2f}, {20, 9.6f}, {20, 14.4f}, {6, 14.8f}, {2, 14}}}, {Grip, {{6, 11.2f}, {17, 11.2f}, {17, 12.8f}, {6, 12.8f}}},
                            {Metal, {{0.6f, 9.6f}, {3, 9.6f}, {3, 14.4f}, {0.6f, 14.4f}}}, {Metal, {{19, 6.8f}, {21.4f, 6.8f}, {21.4f, 17.2f}, {19, 17.2f}}},
                            {Pin, {{19.4f, 11}, {21.4f, 11}, {21.4f, 13}, {19.4f, 13}}}, {Blade, {{21.4f, 9.8f}, {34, 10}, {45.4f, 12}, {34, 14}, {21.4f, 14.2f}}, 0, 0, true}},
                 .trick = Trick::Fold, .hinge = {20.4f, 12}, .isDouble = true},
                {.id = "talon",
                 .shapes = {{Handle, {{8, 9}, {13, 7}, {24, 6.6f}, {24, 12.6f}, {20, 12.2f}, {17, 13.6f}, {14, 12.8f}, {10, 15}}}, {Grip, {{12, 8.6f}, {22, 8}, {22, 9.4f}, {12, 10.2f}}},
                            {Metal, {{5.6f, 12.4f}}, 3.7f, 2.4f}, {Metal, {{23, 5.8f}, {26, 5.8f}, {26, 13.4f}, {23, 13.4f}}},
                            {Blade, {{26, 6}, {33, 4.4f}, {39, 5.6f}, {43, 9.4f}, {44.8f, 15.4f}, {40, 14.4f}, {34.6f, 13.4f}, {26, 13}}},
                            {Pin, {{23.6f, 8.6f}, {25.4f, 8.6f}, {25.4f, 10.4f}, {23.6f, 10.4f}}}},
                 .grip = {15, 10}, .trick = Trick::Ring, .hinge = {5.6f, 12.4f}},
                {.id = "skeleton",
                 .shapes = {{Metal, {{7.4f, 9.4f}, {20, 8.4f}, {20, 15.2f}, {7.4f, 14.8f}}}, {Metal, {{5, 12.1f}}, 3.7f, 2.4f}, {Handle, {{17, 8}, {22, 7.8f}, {22, 15.8f}, {17, 15.4f}}},
                            {Blade, {{22, 7.8f}, {34, 7.4f}, {43.6f, 10.6f}, {38, 15.4f}, {31, 17.4f}, {22, 15.8f}}}, {Pin, {{18.6f, 10.8f}, {20.6f, 10.8f}, {20.6f, 12.8f}, {18.6f, 12.8f}}}},
                 .holes = {{Blade, {{10.4f, 11}, {15.6f, 10.6f}, {15.6f, 13.2f}, {10.4f, 13}}}},
                 .trick = Trick::Ring, .hinge = {5, 12.1f}},
                {.id = "falchion",
                 .shapes = {{Handle, {{2, 9.4f}, {7, 8.4f}, {18, 9}, {18, 15}, {7, 15.6f}, {2.6f, 14.6f}}}, {Grip, {{5, 8.6f}, {6.4f, 8.6f}, {6.4f, 15.6f}, {5, 15.6f}}},
                            {Grip, {{9, 8.4f}, {10.4f, 8.4f}, {10.4f, 15.4f}, {9, 15.4f}}}, {Grip, {{13, 8.6f}, {14.4f, 8.6f}, {14.4f, 15.2f}, {13, 15.2f}}},
                            {Metal, {{17, 7.4f}, {19.6f, 7.4f}, {19.6f, 16.6f}, {17, 16.6f}}}, {Pin, {{17.4f, 11}, {19.2f, 11}, {19.2f, 13}, {17.4f, 13}}},
                            {Blade, {{19.6f, 9}, {30, 7.8f}, {38, 5}, {42.4f, 2.6f}, {45, 8}, {42, 14}, {35, 17.4f}, {27, 17}, {19.6f, 15}}, 0, 0, true}},
                 .trick = Trick::Fold, .hinge = {18.4f, 12}},
                {.id = "punch",
                 .shapes = {{Handle, {{11, 3}, {15.6f, 3}, {15.6f, 21}, {11, 21}}}, {Grip, {{11, 6}, {15.6f, 6}, {15.6f, 7.4f}, {11, 7.4f}}}, {Grip, {{11, 16.6f}, {15.6f, 16.6f}, {15.6f, 18}, {11, 18}}},
                            {Metal, {{15.6f, 9.4f}, {20, 8}, {20, 16}, {15.6f, 14.6f}}}, {Blade, {{20, 6.4f}, {28, 6.4f}, {41, 12}, {28, 17.6f}, {20, 17.6f}}},
                            {Metal, {{22, 11.4f}, {34, 11.4f}, {34, 12.6f}, {22, 12.6f}}}, {Pin, {{12.2f, 11}, {14.2f, 11}, {14.2f, 13}, {12.2f, 13}}}},
                 .grip = {13, 12}, .isDouble = true},
                {.id = "cleaver",
                 .shapes = {{Handle, {{2, 8}, {17, 7.4f}, {17, 12.6f}, {2, 13.4f}}}, {Metal, {{16, 6.8f}, {19, 6.8f}, {19, 13.4f}, {16, 13.4f}}},
                            {Blade, {{19, 5}, {43, 4}, {44, 5}, {43.6f, 17}, {40, 19.6f}, {21, 19.4f}, {19, 16}}}, {Pin, {{5, 9.8f}, {6.8f, 9.8f}, {6.8f, 11.6f}, {5, 11.6f}}},
                            {Pin, {{11.4f, 9.4f}, {13.2f, 9.4f}, {13.2f, 11.2f}, {11.4f, 11.2f}}}},
                 .holes = {{Blade, {{38.6f, 6.6f}, {41, 6.6f}, {41, 9}, {38.6f, 9}}}}, .grip = {10, 10.5f}},
            };
            return all;
        }

        const KnifeDesign& designOf(const Item& knife) {
            const auto found = std::ranges::find(designs(), std::string_view(knife.id), &KnifeDesign::id);
            return found != designs().end() ? *found : designs().front();
        }

        // ---- Finishes

        struct Spot {
            int x, y;        ///< On the grid of the knife
            float along;     ///< From the handle (0) to the tip (1)
            float across;    ///< From the back (0) to the edge (1)
        };

        struct Finish {
            const char* id;
            Rgba handle, grip, metal;
            std::function<Rgba(const Spot&)> blade;
            bool paintsHandle = false; ///< The pattern covers the handle as well
            bool glows = false;
        };

        const std::vector<Finish>& finishList() {
            static const auto gem = [](const uint32_t dark, const uint32_t middle, const uint32_t bright) {
                return [=](const Spot& spot) {
                    const float waves = smoothNoise(static_cast<float>(spot.x) * 0.16f, static_cast<float>(spot.y) * 0.24f, static_cast<int>(dark))
                                        + 0.35f * smoothNoise(static_cast<float>(spot.x) * 0.5f, static_cast<float>(spot.y) * 0.5f, 3);
                    return gradient({hex(dark), hex(middle), hex(bright), hex(middle)}, waves / 1.35f);
                };
            };
            static const std::vector<Finish> all{
                {"fade", hex(0x2a2a30), hex(0x17171b), hex(0xc9ccd6),
                 [](const Spot& s) { return gradient({hex(0xffc53d), hex(0xff7a3c), hex(0xe8439a), hex(0x8a4bff), hex(0x3a63ff)}, s.along * 0.9f + s.across * 0.15f); }},
                {"ruby", hex(0x24161a), hex(0x140b0e), hex(0x8d929e), gem(0x4a0010, 0xc4082c, 0xff5470)},
                {"sapphire", hex(0x151b2b), hex(0x0b0f1a), hex(0x8d929e), gem(0x030d4a, 0x0a42d8, 0x4fb4ff)},
                {"emerald", hex(0x13241b), hex(0x0a150f), hex(0x8d929e), gem(0x003a1c, 0x06a553, 0x7dffb0)},
                {"amethyst", hex(0x21172e), hex(0x130c1c), hex(0x9d95b5), gem(0x25064f, 0x7a2be0, 0xd79bff)},
                {"black_pearl", hex(0x17171d), hex(0x0c0c10), hex(0x6a6f7c), gem(0x08060f, 0x2b1a4a, 0x7a5cb8)},
                {"tiger", hex(0x2c2a26), hex(0x191714), hex(0xd8c9a0),
                 [](const Spot& s) {
                     const float stripe = std::sin((static_cast<float>(s.x) + static_cast<float>(s.y) * 0.55f + 2.6f * smoothNoise(static_cast<float>(s.x) * 0.2f, static_cast<float>(s.y) * 0.35f)) * 1.25f);
                     return stripe > 0.62f ? hex(0x8a5406) : mix(hex(0xffc02e), hex(0xffe58a), s.across);
                 }},
                {"web", hex(0x3a0c10), hex(0x1c0507), hex(0x5b5f6a),
                 [](const Spot& s) {
                     const float dx = static_cast<float>(s.x) - 30, dy = static_cast<float>(s.y) - 4;
                     const float angle = std::atan2(dy, dx) * 5.f;
                     const float ring = std::hypot(dx, dy) / 3.6f + 0.35f * std::abs(std::sin(angle));
                     const bool thread = std::abs(std::sin(angle)) < 0.24f || ring - std::floor(ring) < 0.26f;
                     return thread ? hex(0x120406) : mix(hex(0xb3131f), hex(0xe03038), s.across);
                 }, true},
                {"marble", hex(0x23242a), hex(0x141519), hex(0xb9bdc8),
                 [](const Spot& s) {
                     const float n = smoothNoise(static_cast<float>(s.x) * 0.2f, static_cast<float>(s.y) * 0.3f, 11);
                     return n < 0.36f ? hex(0x1f4bff) : n < 0.44f ? hex(0x7d2be0) : n < 0.6f ? hex(0xf02b3c) : n < 0.68f ? hex(0xff8a1f) : hex(0xffd23c);
                 }},
                {"galaxy", hex(0x181230), hex(0x0d0a1d), hex(0x8f86c4),
                 [](const Spot& s) {
                     if (noise(s.x, s.y, 5) > 0.94f) return hex(0xffffff);
                     return gradient({hex(0x120a33), hex(0x3b1a8f), hex(0xb03bd0), hex(0x2aa9e0)}, smoothNoise(static_cast<float>(s.x) * 0.17f, static_cast<float>(s.y) * 0.22f, 21));
                 }, true},
                {"damascus", hex(0x4a3423), hex(0x2c1e13), hex(0xa9adb6),
                 [](const Spot& s) {
                     const float wave = std::sin(static_cast<float>(s.y) * 1.7f + 5 * smoothNoise(static_cast<float>(s.x) * 0.16f, static_cast<float>(s.y) * 0.18f, 8));
                     return mix(hex(0x565b66), hex(0xc6cad4), wave * 0.5f + 0.5f);
                 }},
                {"gold", hex(0x5c3d12), hex(0x38240a), hex(0xffd75a),
                 [](const Spot& s) {
                     const bool engraved = std::abs(std::sin(static_cast<float>(s.x) * 0.75f) * 2.2f - (s.across - 0.5f) * 5) < 0.6f;
                     return engraved ? hex(0xa8710f) : gradient({hex(0xffe98a), hex(0xf4b625), hex(0xd98c12)}, s.across);
                 }},
                {"ice", hex(0x2c4a63), hex(0x1b3044), hex(0xd8f3ff),
                 [](const Spot& s) {
                     const float n = smoothNoise(static_cast<float>(s.x) * 0.45f, static_cast<float>(s.y) * 0.45f, 31);
                     return n > 0.72f ? hex(0xffffff) : gradient({hex(0x5fbdf0), hex(0xa9e4ff), hex(0xe8faff)}, s.along * 0.6f + n * 0.5f);
                 }},
                {"lava", hex(0x201512), hex(0x100a08), hex(0x3a2a25),
                 [](const Spot& s) {
                     const float n = std::abs(smoothNoise(static_cast<float>(s.x) * 0.3f, static_cast<float>(s.y) * 0.34f, 41) - 0.5f);
                     return n < 0.07f ? hex(0xffd34a) : n < 0.13f ? hex(0xff7a1a) : n < 0.18f ? hex(0xc4310b) : hex(0x35211d);
                 }, true, true},
                {"neon", hex(0x14141c), hex(0x0a0a10), hex(0x22222e),
                 [](const Spot& s) {
                     const bool trace = s.across > 0.8f || s.across < 0.16f || (s.x % 7 == 0 && s.y % 4 != 0) || (s.y % 6 == 0);
                     return trace ? mix(hex(0x1cf5ff), hex(0xff2bd6), s.along) : hex(0x101020);
                 }, true, true},
                {"rainbow", hex(0x26262c), hex(0x141418), hex(0xe4e6ee), [](const Spot& s) { return hue(s.along * 0.95f + s.across * 0.1f, 0.78f, 1); }, true},
                {"camo", hex(0x3d4229), hex(0x24281a), hex(0x4c5036),
                 [](const Spot& s) {
                     const float n = smoothNoise(static_cast<float>(s.x) * 0.24f, static_cast<float>(s.y) * 0.32f, 51);
                     return n < 0.32f ? hex(0x2b3020) : n < 0.52f ? hex(0x55603a) : n < 0.7f ? hex(0x7f8152) : hex(0xa39a6c);
                 }, true},
                {"blossom", hex(0x6b2c46), hex(0x431a2c), hex(0xffe3ee),
                 [](const Spot& s) {
                     const bool petal = noise(s.x / 2, s.y / 2, 61) > 0.8f;
                     return petal ? hex(0xff6ea6) : mix(hex(0xfff2f7), hex(0xffc4da), s.along);
                 }},
                {"carbon", hex(0x1b1c20), hex(0x101114), hex(0x7b1fe0),
                 [](const Spot& s) { return ((s.x / 2 + s.y / 2) % 2 == 0) == ((s.x + s.y) % 2 == 0) ? hex(0x2c2e35) : hex(0x1a1b20); }, true},
            };
            return all;
        }

        const Finish* finishOf(const Item* item) {
            if (item == nullptr) return nullptr;
            const auto found = std::ranges::find(finishList(), std::string_view(item->id), &Finish::id);
            return found != finishList().end() ? &*found : nullptr;
        }

        // ---- Drawing

        struct Layer {
            Image picture;
            float depth;
            bool moves;
        };

        /// The parts are not equally thick: each thickness is a picture of its own.
        std::vector<Layer> paintKnife(const KnifeDesign& design, const Finish* finish, const Tier& tier) {
            struct Cell {
                Part part;
                bool filled, moves;
            };
            std::vector<Cell> cells(gridWidth * gridHeight);
            const auto stamp = [&](const Shape& shape, const Cell& cell) {
                Image mask(gridWidth, gridHeight);
                if (shape.ring > 0) mask.ring(shape.points.front(), shape.ring, shape.thickness, [](int, int) { return hex(0xffffff); });
                else mask.polygon(shape.points, hex(0xffffff));
                for (size_t i = 0; i < cells.size(); i++) if (mask.pixels[i].a > 0) cells[i] = cell;
            };
            for (const Shape& shape : design.shapes) stamp(shape, {shape.part, true, shape.moves});
            for (const Shape& shape : design.holes) stamp(shape, {Part::Blade, false, false});

            const auto isBlade = [&](const int x, const int y) {
                if (x < 0 || y < 0 || x >= gridWidth || y >= gridHeight) return false;
                const Cell& cell = cells[static_cast<size_t>(y) * gridWidth + x];
                return cell.filled && cell.part != Part::Handle && cell.part != Part::Grip;
            };
            int first = gridWidth, last = 0;
            for (int y = 0; y < gridHeight; y++)
                for (int x = 0; x < gridWidth; x++)
                    if (cells[static_cast<size_t>(y) * gridWidth + x].filled && cells[static_cast<size_t>(y) * gridWidth + x].part == Part::Blade) {
                        first = std::min(first, x);
                        last = std::max(last, x);
                    }

            enum { Edge, Flat, Wood, Iron, Dots, Count };
            constexpr std::array<float, Count> depths{0.3f, 0.7f, 1.6f, 1.9f, 2.1f};
            std::vector<Layer> layers;
            for (const bool moves : {false, true})
                for (const float depth : depths) layers.push_back({Image(gridWidth, gridHeight), depth, moves});

            for (int y = 0; y < gridHeight; y++) {
                for (int x = 0; x < gridWidth; x++) {
                    const Cell& cell = cells[static_cast<size_t>(y) * gridWidth + x];
                    if (!cell.filled) continue;

                    int above = 0, below = 0;
                    while (isBlade(x, y - above - 1)) above++;
                    while (isBlade(x, y + below + 1)) below++;
                    const Spot spot{x, y, static_cast<float>(x - first) / static_cast<float>(std::max(1, last - first)),
                                    static_cast<float>(above) / static_cast<float>(std::max(1, above + below))};
                    const float grain = 1 + (noise(x, y, 71) - 0.5f) * 0.1f;
                    int layer = Flat;
                    Rgba color;
                    switch (cell.part) {
                        case Part::Blade: {
                            const bool isEdge = below < 1 || (design.isDouble && above < 1) || (below < 2 && !design.isDouble);
                            color = finish ? finish->blade(spot) : shade(tier.color, 1.06f - spot.across * 0.24f);
                            const bool shines = (x + y / 2) % 13 < 2 && !(finish && finish->glows);
                            if (isEdge) color = mix(color, hex(0xffffff), 0.5f);
                            else color = shade(color, (shines ? 1.16f : 1) * (above == 0 ? 0.82f : 1));
                            layer = isEdge ? Edge : Flat;
                            break;
                        }
                        case Part::Handle:
                            color = finish ? (finish->paintsHandle ? mix(finish->blade(spot), finish->handle, 0.45f) : finish->handle) : hex(0x33302f);
                            color = shade(color, grain * (y < 10 ? 1.12f : 0.96f));
                            layer = Wood;
                            break;
                        case Part::Grip:
                            color = shade(finish ? finish->grip : hex(0x1d1b1b), grain);
                            layer = Wood;
                            break;
                        case Part::Metal:
                            color = shade(finish ? finish->metal : hex(0x9aa0ab), grain * (y < 11 ? 1.08f : 0.9f));
                            layer = isBlade(x, y - 1) && isBlade(x, y + 1) && x > first ? Flat : Iron;
                            if (layer == Flat) color = shade(finish ? mix(finish->blade(spot), hex(0x000000), 0.35f) : tier.color, finish ? 1.f : 0.7f); // The groove of the blade
                            break;
                        case Part::Pin:
                            color = tier.color;
                            layer = Dots;
                            break;
                    }
                    layers[layer + (cell.moves ? Count : 0)].picture.set(x, y, color);
                }
            }
            return layers;
        }

        // ---- Place in the hand

        /// Where the knife goes, with directions that can be read: the bones of the game are computed from them.
        struct Hold {
            Vec3 tip, edge; ///< Where the point and the sharp side look
            Vec3 position;
            float scale;
        };

        // As the camera sees it: x to the right, y up, z towards the player
        constexpr Hold onScreen{{-0.5f, 0.55f, -0.55f}, {-0.5f, -0.75f, -0.25f}, {-0.4f, 2.4f, -0.4f}, 0.84f};
        // As a player with the arm down sees it: x to the right, y up, z backwards
        constexpr Hold inHand{{0, 0.25f, -1}, {0, -1, -0.25f}, {0, 0.4f, 0.4f}, 0.8f};

        Vec3 unit(const Vec3& v) {
            const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            return {v.x / length, v.y / length, v.z / length};
        }

        /// The turns around x, y and z that bring the knife from its drawing to the given directions.
        Vec3 anglesOf(const Hold& hold, const Matrix& frame = {}) {
            const Vec3 a = unit(hold.tip);
            const float along = hold.edge.x * a.x + hold.edge.y * a.y + hold.edge.z * a.z;
            const Vec3 b = unit({hold.edge.x - along * a.x, hold.edge.y - along * a.y, hold.edge.z - along * a.z});
            const Vec3 c{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
            // In the drawing, the point looks towards -x, the edge towards -y and their product towards +z
            const Matrix wanted{{-a.x, -b.x, c.x, 0, -a.y, -b.y, c.y, 0, -a.z, -b.z, c.z, 0}};
            const Matrix r = frame * wanted;
            constexpr float toDegrees = 180 / 3.14159265f;
            if (std::abs(r.m[2]) > 0.9999f) // Turned by 90° around y, the two other axes are the same one
                return {std::copysign(1.f, r.m[2]) * std::atan2(r.m[4], r.m[5]) * toDegrees, std::copysign(90.f, r.m[2]), 0};
            return {std::atan2(-r.m[6], r.m[10]) * toDegrees, std::asin(std::clamp(r.m[2], -1.f, 1.f)) * toDegrees, std::atan2(-r.m[1], r.m[0]) * toDegrees};
        }

        /// From the player to the axes that the game uses for the things they hold.
        Matrix inverseHandFrame() { return Matrix::turnX(90); }

        Matrix display(const Hold& hold, const Vec3& angles, const Vec3& position) {
            return Matrix::move(position) * Matrix::turnX(angles.x) * Matrix::turnY(angles.y) * Matrix::turnZ(angles.z) * Matrix::scale(hold.scale) * Matrix::move({0, -8, 0});
        }
    }

    std::span<const Item> knives() {
        static constexpr Item list[]{
            {"karambit", {"Karambit", "Karambit"}},
            {"butterfly", {"Butterfly", "Papillon"}},
            {"m9", {"M9 Bayonet", "Baïonnette M9"}},
            {"bayonet", {"Bayonet", "Baïonnette"}},
            {"talon", {"Talon", "Serre"}},
            {"flip", {"Flip Knife", "Couteau pliant"}},
            {"gut", {"Gut Hook", "Éventreur"}},
            {"hunter", {"Hunter", "Chasseur"}},
            {"bowie", {"Bowie", "Bowie"}},
            {"kunai", {"Kunai", "Kunai"}},
            {"stiletto", {"Stiletto", "Stylet"}},
            {"skeleton", {"Skeleton", "Squelette"}},
            {"falchion", {"Falchion", "Fauchon"}},
            {"punch", {"Punch Dagger", "Dague de poing"}},
            {"cleaver", {"Cleaver", "Couperet"}},
        };
        return list;
    }

    std::span<const Item> finishes() {
        static constexpr Item list[]{
            {"fade", {"Fade", "Dégradé"}},
            {"ruby", {"Ruby", "Rubis"}},
            {"sapphire", {"Sapphire", "Saphir"}},
            {"emerald", {"Emerald", "Émeraude"}},
            {"amethyst", {"Amethyst", "Améthyste"}},
            {"black_pearl", {"Black Pearl", "Perle noire"}},
            {"tiger", {"Tiger", "Tigre"}},
            {"web", {"Red Web", "Toile rouge"}},
            {"marble", {"Marble", "Marbre"}},
            {"galaxy", {"Galaxy", "Galaxie"}},
            {"damascus", {"Damascus", "Damas"}},
            {"gold", {"Engraved Gold", "Or gravé"}},
            {"ice", {"Ice", "Glace"}},
            {"lava", {"Lava", "Lave"}},
            {"neon", {"Neon", "Néon"}},
            {"rainbow", {"Rainbow", "Arc-en-ciel"}},
            {"camo", {"Camouflage", "Camouflage"}},
            {"blossom", {"Blossom", "Cerisier"}},
            {"carbon", {"Carbon", "Carbone"}},
        };
        return list;
    }

    std::span<const Tier> tiers() {
        static constexpr Tier list[]{
            {"minecraft:wooden_sword", "wood_sword", hex(0xa87b45)},   {"minecraft:stone_sword", "stone_sword", hex(0x9a9a9a)},
            {"minecraft:copper_sword", "copper_sword", hex(0xe08a5b)}, {"minecraft:iron_sword", "iron_sword", hex(0xdfe3e8)},
            {"minecraft:golden_sword", "gold_sword", hex(0xf7d047)},   {"minecraft:diamond_sword", "diamond_sword", hex(0x4fe3d8)},
            {"minecraft:netherite_sword", "netherite_sword", hex(0x5a5058)},
        };
        return list;
    }

    Model buildKnife(const Item& knife, const Item* finishItem, const Tier& tier) {
        const KnifeDesign& design = designOf(knife);
        const Finish* finish = finishOf(finishItem);
        const auto place = [&](const Point p) { return Vec3{(p.x - design.grip.x) * pixelSize, 8 - (p.y - design.grip.y) * pixelSize, 0}; };

        Model model;
        model.glows = finish && finish->glows;
        for (const char* name : {"rekaclient", "rekaclient_x", "rekaclient_y", "rekaclient_z"})
            model.add(name, model.bones.empty() ? "" : model.bones.back().name, {0, 8, 0});
        model.bones.front().binding = "q.item_slot_to_bone_name(c.item_slot)"; // In the hand, like the trident of the game
        const size_t knifeBone = model.bones.size();
        model.add("rekaclient_knife", "rekaclient_z", design.trick == Trick::Ring ? place(design.hinge) : Vec3{0, 8, 0});
        const size_t movingBone = model.bones.size();
        model.add("rekaclient_moving", "rekaclient_knife", place(design.hinge));

        for (const Layer& layer : paintKnife(design, finish, tier)) {
            Vec3 corner = place({0, 0});
            corner.z = -layer.depth / 2;
            model.addPicture(layer.moves ? movingBone : knifeBone, layer.picture, corner, pixelSize, layer.depth);
        }
        model.finish();
        return model;
    }

    const Model& cachedKnife(const Item& knife, const Item* finish) {
        static std::mutex mutex;
        static std::map<std::pair<const Item*, const Item*>, Model> known;
        const std::lock_guard lock(mutex);
        const auto [place, isNew] = known.try_emplace({&knife, finish});
        if (isNew) place->second = buildKnife(knife, finish, tiers()[previewTier]);
        return place->second;
    }

    Image knifeIcon(const Item& knife, const Item* finish, const Tier& tier) {
        Image flat(gridWidth, gridHeight);
        for (const Layer& layer : paintKnife(designOf(knife), finishOf(finish), tier))
            flat.fill([&](const int x, const int y) { return layer.picture.get(x, y); });
        flat.outline(hex(0x16141a));

        // Along the diagonal, like the swords of the game
        constexpr int size = 32;
        Image icon(size, size);
        icon.fill([&](const int x, const int y) {
            const float dx = static_cast<float>(x) + 0.5f - size / 2.f, dy = static_cast<float>(y) + 0.5f - size / 2.f;
            constexpr float step = 1.12f * 0.70710678f;
            return flat.get(static_cast<int>(std::floor((dx - dy) * step + gridWidth / 2.f)), static_cast<int>(std::floor((dx + dy) * step + gridHeight / 2.f)));
        });
        return icon;
    }

    // The game draws what the player holds in the frame of a bone. These two rotations bring that frame back to the axes of the
    // camera and of the arm; they are the ones that the converters of 3D items use.
    std::string knifeAnimations(const Item& knife) {
        const auto pose = [](const char* name, const Hold& hold, const Matrix& frame, const std::string& hand, const bool isFirstPerson) {
            const Vec3 angles = anglesOf(hold, frame);
            const Vec3 position = isFirstPerson ? hold.position : frame * hold.position;
            const auto turn = [](const float x, const float y, const float z) { return "\"rotation\": [" + number(x) + ", " + number(y) + ", " + number(z) + "]"; };
            return std::string("\"animation.rekaclient.knife.") + name + R"(": {"loop": true, "bones": {
"rekaclient": {)" + hand + R"(},
"rekaclient_x": {)" + turn(-angles.x, 0, 0) + ", \"position\": [" + number(-position.x) + ", " + number(position.y) + ", " + number(isFirstPerson ? -position.z : position.z)
                   + "], \"scale\": " + number(hold.scale) + R"(},
"rekaclient_y": {)" + turn(0, -angles.y, 0) + R"(},
"rekaclient_z": {)" + turn(0, 0, angles.z) + "}}}";
        };

        // One second to take it out: it slows down until it is in place. v.reka_out goes from 1 to 0.
        std::string out, moving;
        switch (designOf(knife).trick) {
            case Trick::Roll: out = R"("rotation": ["v.reka_out * 360", 0, "v.reka_out * -50"])"; break;
            case Trick::Ring: out = R"("rotation": [0, 0, "v.reka_out * 720"])"; break;
            case Trick::Butterfly:
                out = R"("rotation": ["v.reka_out * 180", 0, "v.reka_out * 360"])";
                moving = R"("rotation": [0, 0, "v.reka_out * -540"])";
                break;
            case Trick::Fold:
                out = R"("rotation": [0, 0, "v.reka_out * -40"])";
                moving = R"("rotation": [0, 0, "v.reka_out * 180"])";
                break;
        }
        std::string json = R"({"format_version": "1.8.0", "animations": {)";
        json += "\n" + pose("first_person", onScreen, {}, R"("rotation": [90, 60, -40], "position": [4, 10, 4], "scale": 1.5)", true);
        json += ",\n" + pose("third_person", inHand, inverseHandFrame(), R"("rotation": [90, 0, 0], "position": [0, 13, -3])", false);
        json += ",\n\"animation.rekaclient.knife.take_out\": {\"loop\": true, \"bones\": {\"rekaclient_knife\": {" + out + "}";
        if (!moving.empty()) json += ", \"rekaclient_moving\": {" + moving + "}";
        json += R"~(}},
"animation.rekaclient.knife.inspect": {"loop": true, "bones": {
"rekaclient_x": {"position": ["v.reka_look * 5", "v.reka_look * 2", "v.reka_look * 1.5"]},
"rekaclient_knife": {"rotation": ["v.reka_look * (math.sin(q.life_time * 80) * 65 - 10)", "v.reka_look * math.sin(q.life_time * 55) * 14", "v.reka_look * -18"]}}}
}}
)~";
        return json;
    }

    std::string knifeAttachable(const Tier& tier, const bool inspects) {
        const std::string sword = tier.sword;
        const std::string name = sword.substr(sword.find(':') + 1);
        // The game keeps no trace of when the player took the knife: a pause in the drawing tells it. The frames are counted so
        // that the knife stays in place, without this movement, if the game ever forgets the variables from a frame to the next.
        return std::string(R"({"format_version": "1.10.0", "minecraft:attachable": {"description": {
"identifier": ")") + sword + R"(",
"materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
"textures": {"default": "textures/rekaclient/knife/)" + name + R"(", "enchanted": "textures/misc/enchanted_item_glint"},
"geometry": {"default": "geometry.rekaclient.knife"},
"animations": {
"first_person": "animation.rekaclient.knife.first_person",
"third_person": "animation.rekaclient.knife.third_person",
"take_out": "animation.rekaclient.knife.take_out",
"inspect": "animation.rekaclient.knife.inspect"},
"scripts": {
"pre_animation": [
"v.reka_since = q.life_time - (v.reka_seen ?? -10) > 0.3 ? q.life_time : (v.reka_since ?? 0);",
"v.reka_seen = q.life_time;",
"v.reka_frames = (v.reka_frames ?? 0) + 1;",
"v.reka_out = v.reka_frames > 1 ? math.pow(1 - math.clamp(q.life_time - v.reka_since, 0, 1), 3) : 0;",
"v.reka_look = (v.reka_look ?? 0) + (()" + std::string(inspects ? "q.is_sneaking && c.is_first_person" : "0") + R"() - (v.reka_look ?? 0)) * math.clamp(q.delta_time * 9, 0, 1);"],
"animate": [
{"first_person": "c.is_first_person"},
{"third_person": "!c.is_first_person"},
"take_out",
{"inspect": "c.is_first_person"}]},
"render_controllers": ["controller.render.rekaclient.knife"]
}}}
)";
    }

    Matrix knifeInHand() {
        // The arm of the mannequin, a little raised, then the place of the hand
        const Matrix hand = Matrix::move({5, 22, 0}) * Matrix::turnX(18) * Matrix::move({1, -10, -2}) * Matrix::turnX(-90);
        const Matrix frame = inverseHandFrame();
        return hand * display(inHand, anglesOf(inHand, frame), frame * inHand.position);
    }

    Matrix knifeOnScreen() {
        // Where the bones of the right arm bring the middle of an item, from the eyes of the player
        return Matrix::move({16, -11.7f, -23}) * Matrix::scale(1.5f) * display(onScreen, anglesOf(onScreen), onScreen.position);
    }
}
