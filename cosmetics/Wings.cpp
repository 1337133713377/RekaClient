#include "Worn.hpp"

#include <algorithm>
#include <cmath>

namespace Cosmetics {
    namespace {
        // Each function draws the wing on the left of the player: it is attached to the back at the left of the picture, 11 pixels
        // from the top.
        constexpr int wingWidth = 30;
        constexpr int wingHeight = 32;
        constexpr Point root{0, 11};

        struct Beat {
            float opening = 24; ///< In degrees, towards the back
            float amplitude = 16, speed = 130;
        };

        Model attach(const Image& wing, const Beat& beat, const bool glows = false, const float pixelSize = 0.75f, const float depth = 0.6f) {
            Model model = Model::worn();
            model.glows = glows;
            model.liveliness = 1;
            constexpr int slice = wingWidth / 3; // Three parts that follow each other, so that the wing bends
            for (const float side : {1.f, -1.f}) {
                std::string parent = "body";
                for (int part = 0; part < 3; part++) {
                    Image picture(slice, wingHeight);
                    picture.fill([&](const int x, const int y) { return wing.get(part * slice + x, y); });
                    if (side < 0) picture = picture.mirrored();

                    const float left = 1 + static_cast<float>(part * slice) * pixelSize;
                    const std::string name = std::string(side > 0 ? "reka_left_wing" : "reka_right_wing") + std::to_string(part);
                    Bone& bone = model.add(name, parent, {side * left, 20, 2.6f}, {0, part == 0 ? -side * beat.opening : 0, 0});
                    const float share = part == 0 ? 1 : 0.65f;
                    bone.turn[1] = {.amplitude = -side * beat.amplitude * share, .speed = beat.speed, .phase = -45.f * static_cast<float>(part)};
                    if (part == 0) bone.turn[2] = {.amplitude = side * beat.amplitude * 0.25f, .speed = beat.speed, .phase = 70};
                    model.addPicture(model.bones.size() - 1, picture,
                                     {side > 0 ? left : -left - static_cast<float>(slice) * pixelSize, 20 + root.y * pixelSize, 2.6f}, pixelSize, depth);
                    parent = name;
                }
            }
            model.finish();
            return model;
        }

        Point toward(const Point from, const float angle, const float length) {
            const float radians = angle * 3.14159265f / 180;
            return {from.x + std::cos(radians) * length, from.y + std::sin(radians) * length};
        }

        Point between(const Point a, const Point b, const float t) { return {std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t)}; }

        // ---- Feathers

        /// The painter is given the place along the wing and along the feather, from 0 to 1, and the layer from the back (0) to the front.
        using FeatherPainter = std::function<Rgba(float along, float length, int layer)>;

        Image feathers(const FeatherPainter& paint, const float size = 1) {
            Image image(wingWidth, wingHeight);
            const Point elbow{9, 4};
            const Point wrist{20, 2.5f};
            struct Layer {
                int count;
                float length, thickness;
            };
            constexpr Layer layers[]{{11, 22, 3.6f}, {9, 14, 3.4f}, {8, 7.5f, 3.2f}};
            for (int layer = 0; layer < 3; layer++) {
                const auto [count, length, thickness] = layers[layer];
                for (int i = 0; i < count; i++) {
                    const float along = static_cast<float>(i) / static_cast<float>(count - 1);
                    const Point start = along < 0.4f ? between(root, elbow, along / 0.4f) : between(elbow, wrist, (along - 0.4f) / 0.6f);
                    const float reach = length * size * (0.55f + 0.45f * std::sin(along * 2.6f + 0.35f));
                    const Point end = toward(start, 96 - along * 66, reach);
                    image.line(start, end, thickness, [&](const int x, const int y) {
                        const float px = static_cast<float>(x) + 0.5f - start.x, py = static_cast<float>(y) + 0.5f - start.y;
                        const float dx = (end.x - start.x) / reach, dy = (end.y - start.y) / reach;
                        const float place = (px * dx + py * dy) / reach;
                        const float side = std::abs(px * dy - py * dx);
                        if (place > 0.85f && side > thickness * 0.5f * (1.15f - place) / 0.3f) return Rgba{}; // The tip is pointed
                        const Rgba color = paint(along, std::clamp(place, 0.f, 1.f), layer);
                        return px * dy - py * dx < -thickness * 0.26f ? shade(color, 0.78f) : color; // Tells the feathers apart
                    });
                }
            }
            const auto bone = [&](const int, const int y) { return shade(paint(0.3f, 0, 2), y < 4 ? 1.12f : 0.95f); };
            image.line(root, elbow, 3, bone);
            image.line(elbow, wrist, 2.6f, bone);
            return image;
        }

        FeatherPainter featherColors(const std::vector<Rgba>& colors) {
            return [colors](const float, const float length, const int layer) {
                return shade(gradient(colors, length), 0.9f + 0.07f * static_cast<float>(layer));
            };
        }

        Model angel() { return attach(feathers(featherColors({hex(0xffffff), hex(0xf4f6ff), hex(0xc9d3f0)})), {}); }
        Model fallenAngel() { return attach(feathers(featherColors({hex(0x35323f), hex(0x1d1b25), hex(0x4b2a6b)})), {}); }
        Model goldenAngel() { return attach(feathers(featherColors({hex(0xfff2b8), hex(0xffcf4a), hex(0xc4810f)})), {}); }
        Model phoenix() {
            return attach(feathers(featherColors({hex(0xfff3a0), hex(0xffb52e), hex(0xff5a1c), hex(0xb3140f)}), 1.12f), {.amplitude = 20, .speed = 160}, true);
        }
        Model rainbowWings() {
            return attach(feathers([](const float along, const float length, const int layer) {
                return hue(along * 0.8f + length * 0.12f, 0.45f + 0.16f * static_cast<float>(2 - layer), 1);
            }), {});
        }
        Model parrot() {
            return attach(feathers([](const float, const float length, const int layer) {
                const Rgba colors[]{hex(0x1f63e8), hex(0xf4c51f), hex(0xe02a28)};
                return shade(colors[layer], 1.05f - 0.25f * length);
            }), {.amplitude = 20, .speed = 190});
        }
        Model leaves() {
            return attach(feathers([](const float along, const float length, const int layer) {
                const float n = noise(static_cast<int>(along * 13), static_cast<int>(length * 5), layer);
                return n > 0.88f ? hex(0xff9ecb) : gradient({hex(0x2f6d2a), hex(0x57a53c), hex(0xa5d65a)}, length * 0.7f + n * 0.3f);
            }), {.amplitude = 11, .speed = 90});
        }

        Model owl() {
            return attach(feathers([](const float along, const float length, const int layer) {
                const bool bar = static_cast<int>(length * 9 + along * 3) % 3 == 0;
                return bar ? hex(0xf0e2c4) : shade(gradient({hex(0x9a6a3c), hex(0x7a4e2a), hex(0x54331a)}, length), 0.9f + 0.08f * static_cast<float>(layer));
            }), {.amplitude = 14, .speed = 105});
        }
        Model peacock() {
            return attach(feathers([](const float along, const float length, const int layer) {
                if (layer == 0 && length > 0.62f) return length > 0.92f ? hex(0xd8b13a) : length > 0.84f ? hex(0x18c0b4) : length > 0.7f ? hex(0x1b2fb8) : hex(0xd8b13a);
                return shade(gradient({hex(0x1766c8), hex(0x0f8f78), hex(0x3fae3a)}, length + 0.2f * along), 0.88f + 0.08f * static_cast<float>(layer));
            }, 1.12f), {.amplitude = 13, .speed = 95});
        }
        Model flamingo() { return attach(feathers(featherColors({hex(0xffd6de), hex(0xff8fa8), hex(0xf0506e), hex(0x3a2630)})), {.amplitude = 18, .speed = 140}); }
        Model cottonCandy() {
            return attach(feathers([](const float along, const float length, const int layer) {
                return mix(gradient({hex(0xffc4e6), hex(0xc9b8ff), hex(0xa8e4ff)}, along * 0.7f + length * 0.4f), hex(0xffffff), 0.18f * static_cast<float>(layer));
            }), {});
        }
        Model aurora() {
            return attach(feathers([](const float along, const float length, const int layer) {
                return shade(gradient({hex(0xe8fff4), hex(0x3dffb0), hex(0x22b8ff), hex(0x8a3dff)}, length * 0.8f + 0.25f * along), 0.86f + 0.08f * static_cast<float>(layer));
            }, 1.06f), {.amplitude = 14, .speed = 90}, true);
        }

        /// Only their light: nothing is drawn between the lines.
        Model neon() {
            Image image(wingWidth, wingHeight);
            const Point elbow{9, 4}, wrist{21, 3};
            const auto light = [](const int x, const int y) { return mix(hex(0xff2bd6), hex(0x1cf5ff), static_cast<float>(x + y) / 44); };
            for (int i = 0; i < 6; i++) {
                const float t = static_cast<float>(i) / 5;
                const Point start = t < 0.4f ? between(root, elbow, t / 0.4f) : between(elbow, wrist, (t - 0.4f) / 0.6f);
                const Point end = toward(start, 94 - t * 62, 13 + 9 * std::sin(t * 2.4f + 0.4f));
                const Point left = toward(between(start, end, 0.55f), 94 - t * 62 + 90, 2.4f), right = toward(between(start, end, 0.55f), 94 - t * 62 - 90, 2.4f);
                image.line(start, left, 1, light);
                image.line(left, end, 1, light);
                image.line(end, right, 1, light);
                image.line(right, start, 1, light);
            }
            image.line(root, elbow, 1.4f, [](int, int) { return hex(0xffffff); });
            image.line(elbow, wrist, 1.4f, [](int, int) { return hex(0xffffff); });
            return attach(image, {.amplitude = 15, .speed = 110}, true);
        }

        // ---- Skin between long fingers

        Image membrane(const std::vector<Rgba>& skin, const Rgba bone, const Rgba claw, const float holes = 0) {
            Image image(wingWidth, wingHeight);
            const Point wrist{10, 2.5f};
            const std::vector<Point> tips{{28.5f, 7}, {26.5f, 18}, {18.5f, 26}, {9, 29}};
            std::vector<Point> shape{root, wrist, tips[0]};
            for (size_t i = 1; i < tips.size(); i++) { // The skin hangs back between two fingers
                shape.push_back(between(between(tips[i - 1], tips[i], 0.33f), wrist, 0.2f));
                shape.push_back(between(between(tips[i - 1], tips[i], 0.67f), wrist, 0.2f));
                shape.push_back(tips[i]);
            }
            shape.push_back({3.5f, 21});
            shape.push_back({0.5f, 17});
            image.polygon(shape, [&](const int x, const int y) {
                const float distance = std::hypot(static_cast<float>(x) - wrist.x, static_cast<float>(y) - wrist.y) / 27;
                const float n = smoothNoise(static_cast<float>(x) * 0.35f, static_cast<float>(y) * 0.35f, 9);
                if (holes > 0 && distance > 0.55f && n > 1 - holes) return Rgba{};
                return shade(gradient(skin, distance), 0.88f + 0.22f * n);
            });
            for (const Point tip : tips) image.line(wrist, tip, 1.7f, [&](const int x, int) { return shade(bone, x % 5 == 0 ? 0.85f : 1.f); });
            image.line(root, wrist, 2.8f, bone);
            image.line({10, 2.5f}, {8, 0.2f}, 1.6f, claw);
            for (const Point tip : tips) image.ellipse(tip, 1, 1, claw);
            return image;
        }

        Model demon() { return attach(membrane({hex(0xd32222), hex(0x8e0f16), hex(0x4a060c)}, hex(0x2a0a0d), hex(0xf1e3c8)), {.opening = 20, .amplitude = 20, .speed = 120}); }
        Model dragon() { return attach(membrane({hex(0x2fae62), hex(0x1a7d47), hex(0xd8c04a)}, hex(0x0f4a2a), hex(0xf6ecc6)), {.opening = 20, .amplitude = 22, .speed = 110}); }
        Model bat() { return attach(membrane({hex(0x4a3a56), hex(0x33263d), hex(0x1d1524)}, hex(0x120c17), hex(0x8b7a99)), {.opening = 26, .amplitude = 26, .speed = 230}, false, 0.62f); }
        Model voidWings() { return attach(membrane({hex(0xe08bff), hex(0x8a2be2), hex(0x2b0a52)}, hex(0x1a0633), hex(0xff5cf4), 0.3f), {.opening = 20, .amplitude = 20, .speed = 100}, true); }
        Model frostDragon() { return attach(membrane({hex(0xeafcff), hex(0x86d8ff), hex(0x2f7fd6)}, hex(0xbfeaff), hex(0xffffff)), {.opening = 20, .amplitude = 20, .speed = 105}); }

        Model shadowDragon() { return attach(membrane({hex(0x3a3244), hex(0x241f2e), hex(0x15121c)}, hex(0x0c0a11), hex(0xe05cff)), {.opening = 20, .amplitude = 22, .speed = 95}); }
        Model lavaDragon() {
            Image wing = membrane({hex(0x4a2018), hex(0x33140f), hex(0x1f0c0a)}, hex(0x120706), hex(0xffd23c));
            wing.recolor([](const int x, const int y, const Rgba color) { // The cracks
                const float n = std::abs(smoothNoise(static_cast<float>(x) * 0.42f, static_cast<float>(y) * 0.42f, 27) - 0.5f);
                return n < 0.05f ? hex(0xffe06a) : n < 0.1f ? hex(0xff7a1a) : color;
            });
            return attach(wing, {.opening = 20, .amplitude = 20, .speed = 105}, true);
        }

        Model skeletonWings() {
            Image image(wingWidth, wingHeight);
            const Point wrist{10, 3};
            const auto bone = [](const int x, const int y) { return shade(hex(0xe9e4d2), 0.86f + 0.2f * noise(x, y, 4)); };
            for (const Point tip : {Point{28.5f, 6}, Point{27, 16}, Point{20, 24}, Point{11, 28}}) {
                image.line(wrist, tip, 2, bone);
                image.ellipse(between(wrist, tip, 0.5f), 1.6f, 1.6f, bone);
                image.ellipse(tip, 1.1f, 1.1f, bone);
            }
            image.line(root, wrist, 3, bone);
            image.ellipse(wrist, 2.4f, 2.4f, bone);
            return attach(image, {.opening = 22, .amplitude = 18, .speed = 110}, false, 0.75f, 1);
        }

        // ---- Insects

        Image insect(const std::vector<Rgba>& colors, const Rgba border, const Rgba spots) {
            Image image(wingWidth, wingHeight);
            const auto paint = [&](const Point center, const float size) {
                return [&, center, size](const int x, const int y) {
                    const float distance = std::hypot(static_cast<float>(x) - root.x, static_cast<float>(y) - root.y - 2) / size;
                    const float angle = std::atan2(static_cast<float>(y) - root.y - 2, static_cast<float>(x) - root.x + 0.01f);
                    if (std::abs(std::sin(angle * 7)) < 0.13f && distance > 0.25f) return shade(border, 1.15f); // Veins
                    return gradient(colors, distance + 0.12f * smoothNoise(static_cast<float>(x) * 0.4f, static_cast<float>(y) * 0.4f, 2));
                };
            };
            const std::vector<Point> upper{{0, 13}, {3, 7}, {10, 2}, {19, 0.5f}, {27, 2}, {28.5f, 7}, {25, 13}, {17, 17}, {8, 17}, {0, 16}};
            const std::vector<Point> lower{{0, 14}, {8, 15.5f}, {17, 16.5f}, {21, 20}, {20, 26}, {15, 30}, {10, 29}, {6, 25}, {2, 19}};
            image.polygon(lower, paint({10, 21}, 24));
            image.polygon(upper, paint({14, 9}, 29));
            const Image before = image;
            image.recolor([&](const int x, const int y, const Rgba color) { // The border is thicker at the tips
                const int reach = x > 13 ? 2 : 1;
                for (int d = 1; d <= reach; d++)
                    if (!before.get(x + d, y).a || !before.get(x, y - d).a || !before.get(x, y + d).a) return border;
                return color;
            });
            for (const Point spot : {Point{25, 5.5f}, Point{23, 10.5f}, Point{17, 24}, Point{12.5f, 26.5f}}) image.ellipse(spot, 1.3f, 1.3f, spots);
            return image;
        }

        Model monarch() { return attach(insect({hex(0xffd15c), hex(0xff9321), hex(0xe8590c)}, hex(0x19120f), hex(0xffffff)), {.opening = 16, .amplitude = 34, .speed = 210}, false, 0.7f, 0.4f); }
        Model morpho() { return attach(insect({hex(0x8ff3ff), hex(0x2a9bff), hex(0x1743d1)}, hex(0x0b1030), hex(0xd8f6ff)), {.opening = 16, .amplitude = 34, .speed = 210}, false, 0.7f, 0.4f); }
        Model fairy() { return attach(insect({hex(0xffffff), hex(0xffb6f2), hex(0x9f8cff)}, hex(0xff7fe5), hex(0xfffbd1)), {.opening = 16, .amplitude = 24, .speed = 420}, true, 0.62f, 0.3f); }

        Model lunaMoth() { return attach(insect({hex(0xf4ffe0), hex(0xb6f0a8), hex(0x6fcf9a)}, hex(0x8a4a7a), hex(0xffe88a)), {.opening = 18, .amplitude = 26, .speed = 130}, false, 0.74f, 0.4f); }

        // ---- Others

        Model crystals(const std::vector<Rgba>& colors) {
            Image image(wingWidth, wingHeight);
            struct Shard {
                float angle, length, width, start;
            };
            constexpr Shard shards[]{{82, 15, 4.4f, 2}, {58, 19, 5, 3}, {34, 23, 5.4f, 4}, {10, 27, 5.6f, 3}, {-14, 22, 4.8f, 3}, {-34, 13, 4, 2}};
            for (const auto& [angle, length, width, start] : shards) {
                const Point origin{0.5f, 11.5f};
                const Point base = toward(origin, angle, start);
                const Point tip = toward(origin, angle, start + length);
                const Point belly = between(base, tip, 0.34f);
                const Point up = toward(belly, angle - 90, width / 2), down = toward(belly, angle + 90, width / 2);
                const auto face = [&](const float light) {
                    return [&, light](const int x, const int y) {
                        const float along = std::hypot(static_cast<float>(x) - base.x, static_cast<float>(y) - base.y) / length;
                        return shade(gradient(colors, along), light);
                    };
                };
                image.polygon({base, up, tip}, face(1.22f));
                image.polygon({base, tip, down}, face(0.84f));
            }
            return attach(image, {.opening = 26, .amplitude = 8, .speed = 70}, true, 0.75f, 0.9f);
        }
        Model crystalWings() { return crystals({hex(0x7f3bff), hex(0xc06bff), hex(0xf6d5ff)}); }
        Model iceWings() { return crystals({hex(0x2b7fe0), hex(0x73d0ff), hex(0xf2fdff)}); }

        Model machine(const Rgba metal, const Rgba light) {
            Image image(wingWidth, wingHeight);
            const auto plate = [metal](const float brightness) {
                return [=](const int x, const int y) { return shade(metal, brightness * (0.95f + 0.1f * noise(x, y, 6))); };
            };
            const Point elbow{9, 4};
            for (int i = 0; i < 6; i++) {
                const float t = static_cast<float>(i) / 5;
                const Point start = between({2, 9}, {23, 3.5f}, t);
                const Point end = toward(start, 88 - t * 50, 19 - 6 * std::abs(t - 0.35f));
                const Point side = toward(start, -2 - t * 50, 4);
                image.polygon({start, side, {end.x + 1.2f, end.y - 1}, end}, plate(i % 2 ? 0.72f : 0.9f));
                image.line(between(start, end, 0.2f), between(start, end, 0.94f), 1, light);
            }
            image.line(root, elbow, 4, plate(1.05f));
            image.line(elbow, {25, 3}, 3.4f, plate(1.12f));
            for (const Point joint : {root, elbow, Point{25, 3}}) {
                image.ellipse(joint, 2.6f, 2.6f, plate(0.55f));
                image.ellipse(joint, 1.2f, 1.2f, light);
            }
            return attach(image, {.opening = 28, .amplitude = 10, .speed = 80}, false, 0.75f, 1);
        }
        Model mechanical() { return machine(hex(0x8a93a6), hex(0x35f0ff)); }
        Model steampunk() { return machine(hex(0xb5813a), hex(0xffd98a)); }
        Model raven() { return attach(feathers(featherColors({hex(0x3a3f5a), hex(0x232638), hex(0x15161f), hex(0x4a5aa8)})), {.amplitude = 19, .speed = 150}); }
        Model sunset() {
            return attach(feathers([](const float along, const float length, const int layer) {
                return shade(gradient({hex(0xfff0a0), hex(0xffa84a), hex(0xf0506e), hex(0x6a2a9a)}, length * 0.85f + 0.2f * along), 0.88f + 0.08f * static_cast<float>(layer));
            }, 1.04f), {.amplitude = 15, .speed = 105}, true);
        }
        Model tricolourWings() {
            return attach(feathers([](const float along, const float, const int layer) { return shade(along < 0.34f ? hex(0xe1000f) : along < 0.67f ? hex(0xffffff) : hex(0x1a2fb8), 0.86f + 0.07f * static_cast<float>(layer)); }), {});
        }
        Model sakura() {
            return attach(feathers([](const float along, const float length, const int layer) {
                return noise(static_cast<int>(along * 30), static_cast<int>(length * 14), 131) > 0.82f ? hex(0xffffff) : shade(gradient({hex(0xffe8f0), hex(0xffb0cc), hex(0xf078a8)}, length), 0.9f + 0.06f * static_cast<float>(layer));
            }), {.amplitude = 15, .speed = 115});
        }
        Model toxicDragon() { return attach(membrane({hex(0xd8ff5a), hex(0x7ad82a), hex(0x2a7a1a)}, hex(0x123a0c), hex(0xf0ffc0), 0.25f), {.opening = 20, .amplitude = 21, .speed = 110}, true); }
        Model goldDragon() { return attach(membrane({hex(0xffe88a), hex(0xf0b42a), hex(0xa86a10)}, hex(0x5a3608), hex(0xffffff)), {.opening = 20, .amplitude = 20, .speed = 100}); }
        Model fireButterfly() { return attach(insect({hex(0xfff0a0), hex(0xff8a1f), hex(0xc42a10)}, hex(0x2a0c08), hex(0xffffff)), {.opening = 16, .amplitude = 32, .speed = 200}, false, 0.72f, 0.4f); }
    }

    std::span<const Item> wings() {
        static constexpr Item list[]{
            {"angel", {"Angel", "Ange"}, angel},
            {"fallen_angel", {"Fallen Angel", "Ange déchu"}, fallenAngel},
            {"golden_angel", {"Golden Angel", "Ange doré"}, goldenAngel},
            {"phoenix", {"Phoenix", "Phénix"}, phoenix},
            {"dragon", {"Dragon", "Dragon"}, dragon},
            {"frost_dragon", {"Frost Dragon", "Dragon de givre"}, frostDragon},
            {"demon", {"Demon", "Démon"}, demon},
            {"bat", {"Bat", "Chauve-souris"}, bat},
            {"void", {"Void", "Néant"}, voidWings},
            {"skeleton", {"Bones", "Ossements"}, skeletonWings},
            {"monarch", {"Monarch", "Monarque"}, monarch},
            {"morpho", {"Morpho", "Morpho bleu"}, morpho},
            {"fairy", {"Fairy", "Fée"}, fairy},
            {"crystal", {"Crystal", "Cristal"}, crystalWings},
            {"ice", {"Ice", "Glace"}, iceWings},
            {"mechanical", {"Mechanical", "Mécaniques"}, mechanical},
            {"rainbow", {"Rainbow", "Arc-en-ciel"}, rainbowWings},
            {"parrot", {"Parrot", "Perroquet"}, parrot},
            {"leaves", {"Leaves", "Feuillage"}, leaves},
            {"owl", {"Owl", "Hibou"}, owl},
            {"peacock", {"Peacock", "Paon"}, peacock},
            {"flamingo", {"Flamingo", "Flamant rose"}, flamingo},
            {"cotton_candy", {"Cotton Candy", "Barbe à papa"}, cottonCandy},
            {"aurora", {"Aurora", "Aurore boréale"}, aurora},
            {"neon", {"Neon", "Néon"}, neon},
            {"shadow_dragon", {"Shadow Dragon", "Dragon de l'ombre"}, shadowDragon},
            {"lava_dragon", {"Lava Dragon", "Dragon de lave"}, lavaDragon},
            {"luna_moth", {"Luna Moth", "Papillon lune"}, lunaMoth},
            {"steampunk", {"Steampunk", "Steampunk"}, steampunk},
            {"raven", {"Raven", "Corbeau"}, raven},
            {"sunset", {"Sunset", "Coucher de soleil"}, sunset},
            {"tricolour", {"Tricolour", "Tricolores"}, tricolourWings},
            {"sakura", {"Cherry Blossom", "Cerisier"}, sakura},
            {"toxic_dragon", {"Toxic Dragon", "Dragon toxique"}, toxicDragon},
            {"gold_dragon", {"Golden Dragon", "Dragon d'or"}, goldDragon},
            {"fire_butterfly", {"Fire Butterfly", "Papillon de feu"}, fireButterfly},
        };
        return list;
    }
}
