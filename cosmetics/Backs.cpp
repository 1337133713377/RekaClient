#include "Worn.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr size_t body = 2;     // Bone of Model::worn()
        constexpr float behind = 2.7f; // Out of the second layer of the skin

        Model done(Model model) {
            model.finish();
            return model;
        }

        Model::BoxPainter grain(const Rgba color, const int seed = 3) {
            return [=](const Face face, const int x, const int y, int, int) { return shade(color, (face == Up ? 1.08f : face == Down ? 0.8f : 0.94f) + 0.12f * noise(x, y, seed + static_cast<int>(face))); };
        }

        /// Something tied across the back. It turns around the middle of the back, and grows from the bottom to the top.
        size_t addTied(Model& model, const std::string& name, const float angle, const float away = 0) {
            model.add(name, "body", {0, 18, behind + away}, {0, 0, angle});
            return model.bones.size() - 1;
        }

        // ---- Weapons

        void addKatana(Model& model, const std::string& name, const float angle, const Rgba sheath, const Rgba cord, const float away = 0) {
            const size_t bone = addTied(model, name, angle, away);
            const float z = behind + away;
            model.addBox(bone, {-0.8f, 6, z}, {1.6f, 18, 1}, [&](const Face face, const int x, const int y, int, int) { return y == 3 || y == 4 ? cord : shade(sheath, (face == South ? 1.1f : 0.9f) + 0.06f * noise(x, y, 2)); });
            model.addBox(bone, {-1.5f, 24, z - 0.5f}, {3, 0.6f, 2}, hex(0xe0b03a));
            model.addBox(bone, {-0.6f, 24.6f, z}, {1.2f, 6, 1}, [&](Face, const int x, const int y, int, int) { return (x + y) % 2 ? cord : hex(0x1a1920); });
        }
        Model katana() {
            Model model = Model::worn();
            addKatana(model, "reka_katana", 38, hex(0x7d1424), hex(0xe8e2d0));
            return done(std::move(model));
        }
        Model katanas() {
            Model model = Model::worn();
            addKatana(model, "reka_katana0", 38, hex(0x1f1d29), hex(0x8a4bff));
            addKatana(model, "reka_katana1", -38, hex(0x1f1d29), hex(0x8a4bff), 1.1f);
            return done(std::move(model));
        }
        Model axe() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_axe", -50, 1.6f);
            model.addBox(bone, {-0.6f, 5, behind + 1.6f}, {1.2f, 24, 1}, grain(hex(0x6a4424)));
            const Image blade = Image::fromText({".ee......ee.", "eess....ssee", "esssd..dssse", "essssddsssse", "essssddsssse", "esssd..dssse", "eess....ssee", ".ee......ee."}, {{'e', hex(0xf1f4fa)}, {'s', hex(0xa6aebc)}, {'d', hex(0x5b6170)}});
            model.addPicture(bone, blade, {-5.4f, 28.5f, behind + 1.4f}, 0.9f, 1.4f);
            return done(std::move(model));
        }
        Model scythe() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_scythe", 32, 2);
            model.addBox(bone, {-0.5f, 3, behind + 2}, {1, 28, 1}, grain(hex(0x2a2430)));
            const Image blade = Image::fromText({"......ppppppp...", "...ppppPPPPPppp.", ".pppPPPwwwwwPPpp", "ppPPww......wwPP", "pPw.............", "pw..............", "w..............."}, {{'p', hex(0x4a1d8f)}, {'P', hex(0x8a4bff)}, {'w', hex(0xe6d6ff)}});
            model.addPicture(bone, blade, {-13.2f, 32.5f, behind + 2.1f}, 0.9f, 0.8f);
            return done(std::move(model));
        }
        Model quiver() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_quiver", -24);
            model.addBox(bone, {-1.9f, 11, behind}, {3.8f, 11, 3}, [](const Face face, const int x, const int y, int, int) { return y == 1 || y == 9 ? hex(0xd9a63a) : shade(hex(0x7a4a26), (face == South ? 1.08f : 0.9f) + 0.1f * noise(x, y, 4)); });
            const Rgba feathers[]{hex(0xf0f0f4), hex(0xe03a3a), hex(0xf0f0f4), hex(0x3f8bff)};
            for (int i = 0; i < 4; i++) {
                const float x = -1.3f + 0.8f * static_cast<float>(i), top = 26 + 1.2f * static_cast<float>(i % 2);
                model.addBox(bone, {x, 21, behind + 0.7f + static_cast<float>(i % 2)}, {0.4f, top - 21, 0.4f}, hex(0xb98a5a));
                model.addBox(bone, {x - 0.3f, top - 2, behind + 0.6f + static_cast<float>(i % 2)}, {1, 2.2f, 0.6f}, feathers[i]);
            }
            return done(std::move(model));
        }
        Model shield() {
            Model model = Model::worn();
            Image wood(22, 22);
            const Point middle{11, 11};
            wood.ellipse(middle, 10.8f, 10.8f, [](const int x, const int y) { return (x < 11) == (y < 11) ? shade(hex(0xc8303a), 0.92f + 0.12f * noise(x / 3, y, 4)) : shade(hex(0xf0e6cc), 0.9f + 0.12f * noise(x / 3, y, 5)); });
            wood.ring(middle, 10.4f, 1.6f, [](const int x, const int y) { return (x + y) % 5 ? hex(0x8a919e) : hex(0xe0e5ee); });
            wood.ellipse(middle, 3, 3, hex(0x9aa1ae));
            wood.ellipse({10.4f, 10.4f}, 1.4f, 1.4f, hex(0xe6ebf4));
            model.addPicture(body, wood, {-5.5f, 23.6f, behind}, 0.5f, 0.8f);
            model.addBox(body, {-1, 17.1f, behind + 0.8f}, {2, 2, 0.8f}, hex(0xc9d0db));
            return done(std::move(model));
        }

        // ---- Things to carry

        Model backpack() {
            Model model = Model::worn();
            const Rgba cloth = hex(0x7c4dff), dark = hex(0x4a22b8);
            model.addBox(body, {-3.6f, 13, behind - 0.4f}, {7.2f, 8.4f, 3.6f}, [&](const Face face, const int x, const int y, int, int) { return face == South && y == 2 ? dark : shade(cloth, 0.94f + 0.1f * noise(x, y, 3)); });
            model.addBox(body, {-2.6f, 13.4f, behind + 3.2f}, {5.2f, 3.6f, 1.4f}, [&](const Face face, const int x, const int y, int, int) { return face == South && x == 2 && y == 1 ? hex(0xffd23c) : dark; });
            model.addBox(body, {-4, 21.4f, behind}, {8, 2.2f, 2.6f}, [](const Face, const int x, int, int, int) { return x == 1 || x == 6 ? hex(0x5a3a1e) : hex(0xe07a3a); }); // The blanket
            for (const float side : {1.f, -1.f}) {
                model.addBox(body, {side * 2.9f - 0.6f, 14.5f, -2.75f}, {1.2f, 9.6f, 0.4f}, dark);
                model.addBox(body, {side * 2.9f - 0.6f, 24, -2.75f}, {1.2f, 0.4f, 5.6f}, dark);
            }
            return done(std::move(model));
        }
        Model jetpack() {
            Model model = Model::worn();
            const Rgba metal = hex(0xb6bdca), red = hex(0xe03a3a);
            model.addBox(body, {-1.4f, 15, behind - 0.4f}, {2.8f, 6, 2}, hex(0x3c4250));
            for (const float side : {1.f, -1.f}) {
                const float x = side * 2.6f;
                model.addBox(body, {x - 1.6f, 14, behind}, {3.2f, 7.4f, 3.2f}, [&](const Face, const int px, const int y, int, int) { return y == 2 ? red : shade(metal, (px == 0 ? 1.12f : 0.94f) + 0.05f * noise(px, y, 2)); });
                model.addBox(body, {x - 1.1f, 21.4f, behind + 0.5f}, {2.2f, 1.6f, 2.2f}, red);
                model.addBox(body, {x - 1, 12.8f, behind + 0.6f}, {2, 1.4f, 2}, hex(0x3c4250));
                Bone& flame = model.add(side > 0 ? "reka_left_flame" : "reka_right_flame", "body", {x, 13, behind + 1.6f});
                flame.move[1] = {.base = 0.4f, .amplitude = 0.9f, .speed = 900, .phase = side * 90};
                const size_t bone = model.bones.size() - 1;
                model.addBox(bone, {x - 0.8f, 10.2f, behind + 0.8f}, {1.6f, 2.8f, 1.6f}, hex(0xffd23c));
                model.addBox(bone, {x - 0.5f, 7.6f, behind + 1.1f}, {1, 2.8f, 1}, hex(0xff7a1a));
            }
            return done(std::move(model));
        }
        Model guitar() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_guitar", -34);
            Image picture(16, 38);
            const Rgba red = hex(0xd3202f);
            const auto wood = [&](const int x, const int y) { return shade(red, x < 5 ? 1.25f : y > 34 ? 0.75f : 1.f); };
            picture.ellipse({8, 31}, 7.4f, 6.4f, wood);
            picture.ellipse({8, 23.5f}, 5.6f, 4.6f, wood);
            picture.polygon({{1, 17}, {5, 21}, {4, 24}, {1.6f, 22}}, red);
            picture.polygon({{15, 17}, {11, 21}, {12, 24}, {14.4f, 22}}, red);
            picture.polygon({{6.6f, 5}, {9.4f, 5}, {9.4f, 26}, {6.6f, 26}}, [](const int, const int y) { return y % 3 ? hex(0x5a3820) : hex(0xcfd4dd); });
            picture.polygon({{5.6f, 0}, {10.4f, 0}, {9.6f, 5}, {6.4f, 5}}, hex(0x1f1d24));
            for (const float y : {27.5f, 30.f}) picture.line({5.6f, y}, {10.4f, y}, 1, hex(0x1f1d24));
            picture.line({5.4f, 33.5f}, {10.6f, 33.5f}, 1, hex(0xe0e5ee));
            model.addPicture(bone, picture, {-4.8f, 32, behind}, 0.6f, 1.3f);
            return done(std::move(model));
        }
        Model boombox() {
            Model model = Model::worn();
            const Rgba shell = hex(0x2c2e38), light = hex(0xff5ca8);
            model.addBox(body, {-5.5f, 14.5f, behind}, {11, 6.4f, 2.6f}, [&](const Face face, const int x, const int y, const int w, const int h) {
                if (face != South) return shade(shell, 0.95f + 0.08f * noise(x, y, 2));
                for (const int center : {2, w - 3}) {
                    const float distance = std::hypot(static_cast<float>(x - center), static_cast<float>(y - h / 2 - 0.f));
                    if (distance < 0.5f) return light;
                    if (distance < 2.3f) return distance > 1.6f ? hex(0xb6bdca) : hex(0x14151b);
                }
                return y == 1 ? hue(static_cast<float>(x) * 0.12f, 0.7f, 1) : y == 4 && x % 2 ? hex(0xe0e5ee) : shell;
            });
            model.addBox(body, {-4, 21, behind + 0.8f}, {8, 0.8f, 0.8f}, hex(0xb6bdca));
            for (const float side : {1.f, -1.f}) model.addBox(body, {side * 3.6f - 0.4f, 20.6f, behind + 0.8f}, {0.8f, 1, 0.8f}, hex(0xb6bdca));
            return done(std::move(model));
        }
        Model pencil() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_pencil", 36);
            model.addBox(bone, {-1.4f, 9, behind}, {2.8f, 17, 2.2f}, [](const Face, const int x, int, int, int) { return x == 1 ? hex(0xffe06a) : hex(0xf4b625); });
            model.addBox(bone, {-1.4f, 26, behind}, {2.8f, 1.6f, 2.2f}, [](Face, const int x, int, int, int) { return x % 2 ? hex(0xd6dbe5) : hex(0x9aa1ae); });
            model.addBox(bone, {-1.4f, 27.6f, behind}, {2.8f, 2.4f, 2.2f}, hex(0xff8fb0));
            model.addBox(bone, {-1, 7.2f, behind + 0.3f}, {2, 1.8f, 1.6f}, hex(0xf0d0a0));
            model.addBox(bone, {-0.5f, 5.6f, behind + 0.7f}, {1, 1.8f, 0.8f}, hex(0x2a2a32));
            return done(std::move(model));
        }
        Model surfboard() {
            Model model = Model::worn();
            const size_t bone = addTied(model, "reka_surfboard", 14, 2.2f);
            Image board(14, 50);
            board.ellipse({7, 25}, 6.8f, 25, [](const int x, const int y) {
                if (x == 6 || x == 7) return hex(0xffffff);
                return y < 17 ? hex(0x2ac4e0) : y < 21 ? hex(0xffffff) : y < 27 ? hex(0xff8a3c) : y < 31 ? hex(0xffffff) : hex(0xf0467a);
            });
            model.addPicture(bone, board, {-3.9f, 32.5f, behind + 2.2f}, 0.56f, 0.9f);
            return done(std::move(model));
        }
        Model teddy() {
            Model model = Model::worn();
            const Rgba fur = hex(0xb5793f), light = hex(0xe6c08f);
            model.addBox(body, {-2.5f, 13.6f, behind}, {5, 5, 3}, [&](const Face face, const int x, const int y, const int w, int) { return face == South && x > 0 && x < w - 1 && y > 0 ? light : shade(fur, 0.94f + 0.1f * noise(x, y, 5)); });
            const Image face = Image::fromText({"......", ".k..k.", ".llll.", ".lkkl.", "..ll.."}, {{'k', hex(0x1c1410)}, {'l', light}});
            model.addBox(body, {-3, 18.6f, behind - 0.2f}, {6, 5, 3.6f}, [&](const Face side, const int x, const int y, int, int) {
                const Rgba drawn = side == South ? face.get(x, y) : Rgba{};
                return drawn.a > 0 ? drawn : shade(fur, 0.94f + 0.1f * noise(x, y, 6));
            });
            for (const float side : {1.f, -1.f}) {
                model.addBox(body, {side * 2.6f - 1, 22.6f, behind + 0.4f}, {2, 2, 1.4f}, fur);
                model.addBox(body, {side * 3.2f - 0.8f, 15.4f, behind + 0.6f}, {1.6f, 3.2f, 1.8f}, fur);
                model.addBox(body, {side * 1.7f - 0.9f, 12.4f, behind + 0.8f}, {1.8f, 2, 3}, fur);
            }
            return done(std::move(model));
        }
        Model turtleShell() {
            Model model = Model::worn();
            const Rgba rim = hex(0xe8dcae);
            model.addBox(body, {-4.8f, 12.6f, behind - 0.4f}, {9.6f, 11, 1.2f}, grain(rim));
            const auto scales = [](const Face, const int x, const int y, int, int) { return (x + (y / 3 % 2) * 2) % 4 == 0 || y % 3 == 0 ? hex(0x2f6a34) : shade(hex(0x55a84a), 0.95f + 0.12f * noise(x, y, 7)); };
            model.addBox(body, {-4.2f, 13.2f, behind + 0.6f}, {8.4f, 9.8f, 1.6f}, scales);
            model.addBox(body, {-3, 14.6f, behind + 2}, {6, 7, 1.3f}, scales);
            return done(std::move(model));
        }

        // ---- Things that float or move

        Model balloons() {
            Model model = Model::worn();
            const Rgba colors[]{hex(0xf0405a), hex(0x3f9bff), hex(0xffd23c)};
            for (int i = 0; i < 3; i++) {
                const float lean = 13.f * static_cast<float>(i - 1), height = i == 1 ? 17.f : 13.f;
                Bone& bone = model.add("reka_balloon" + std::to_string(i), "body", {0, 21, behind}, {8, 0, lean});
                bone.turn[2] = {.amplitude = 4, .speed = 70, .phase = 80.f * static_cast<float>(i)};
                bone.turn[0] = {.amplitude = 3, .speed = 95, .phase = 50.f * static_cast<float>(i)};
                const size_t index = model.bones.size() - 1;
                model.addBox(index, {-0.15f, 21, behind}, {0.3f, height, 0.3f}, hex(0xe9e6f2));
                const auto rubber = [&](const Face face, const int x, const int y, int, int) { return x == 1 && y == 1 && face != Down ? hex(0xffffff) : shade(colors[i], face == Down ? 0.8f : 1.04f - 0.05f * static_cast<float>(y)); };
                for (const Vec3 trim : {Vec3{0.8f, 0.8f, 0}, Vec3{0.8f, 0, 0.8f}, Vec3{0, 0.8f, 0.8f}})
                    model.addBox(index, {trim.x - 2.6f, 21 + height + trim.y, behind + trim.z - 2.6f}, {5.2f - 2 * trim.x, 6 - 2 * trim.y, 5.2f - 2 * trim.z}, rubber);
            }
            return done(std::move(model));
        }
        Model banner() {
            Model model = Model::worn();
            model.addBox(body, {-0.5f, 14, behind}, {1, 27, 1}, grain(hex(0x3a2a1c)));
            model.addBox(body, {-0.3f, 40, behind + 0.2f}, {8, 0.7f, 0.7f}, grain(hex(0x3a2a1c)));
            const Image cloth = Image::fromText({"rrrrrrrr", "rrrrrrrr", "rrwwwwrr", "rwwrrwwr", "rwrrrrwr", "rwrwwrwr", "rwrrrrwr", "rwwrrwwr", "rrwwwwrr", "rrrrrrrr", "rrrwwrrr", "rrrwwrrr", "rrrrrrrr", "dddddddd"}, {{'r', hex(0xc8202a)}, {'w', hex(0xf7f0dc)}, {'d', hex(0x7d0f18)}});
            Bone& flag = model.add("reka_flag", "body", {4, 40, behind + 0.4f});
            flag.turn[0] = {.amplitude = 6, .speed = 110};
            flag.turn[1] = {.amplitude = 5, .speed = 85, .phase = 40};
            model.addPicture(model.bones.size() - 1, cloth, {0.6f, 40, behind + 0.4f}, 0.9f, 0.3f);
            return done(std::move(model));
        }
        Model windUp() {
            Model model = Model::worn();
            const Rgba brass = hex(0xe0b03a);
            model.addBox(body, {-1.2f, 16.8f, behind - 0.3f}, {2.4f, 2.4f, 0.8f}, shade(brass, 0.7f));
            Bone& key = model.add("reka_key", "body", {0, 18, behind});
            key.turn[2] = {.rate = 70, .period = 360 / 70.f};
            const size_t bone = model.bones.size() - 1;
            model.addBox(bone, {-0.5f, 17.5f, behind + 0.4f}, {1, 1, 4}, brass);
            Image wings(20, 10);
            for (const float x : {5.f, 15.f}) wings.ring({x, 5}, 4.6f, 2, [&](const int, const int y) { return shade(brass, y < 5 ? 1.12f : 0.86f); });
            wings.line({9, 5}, {11, 5}, 3, brass);
            model.addPicture(bone, wings, {-6, 21, behind + 4}, 0.6f, 1);
            return done(std::move(model));
        }

        // ---- Tails

        struct TailPart {
            float length, width;
            Rgba color;
        };
        /// Parts that follow each other, from the bottom of the back. Each one bends a little more.
        Model tail(const std::vector<TailPart>& parts, const float droop, const float bend, const float swing, const float speed) {
            Model model = Model::worn();
            std::string parent = "body";
            float z = 2;
            int i = 0;
            for (const auto& [length, width, color] : parts) {
                const std::string name = "reka_tail" + std::to_string(i);
                Bone& bone = model.add(name, parent, {0, 13, z}, {i == 0 ? droop : bend, 0, 0});
                bone.turn[1] = {.amplitude = swing * (i == 0 ? 1.f : 0.7f), .speed = speed, .phase = -40.f * static_cast<float>(i)};
                bone.turn[0] = {.amplitude = 2.5f, .speed = speed * 0.7f, .phase = -30.f * static_cast<float>(i)};
                model.addBox(model.bones.size() - 1, {-width / 2, 13 - width / 2, z - 0.3f}, {width, width, length + 0.6f}, grain(color, i));
                z += length;
                parent = name;
                i++;
            }
            return model;
        }
        Model foxTail() {
            const Rgba fur = hex(0xe8772e);
            return done(tail({{2.4f, 1.6f, fur}, {3, 2.8f, fur}, {3.4f, 3.6f, fur}, {2.4f, 3, hex(0xfff1de)}, {1.4f, 1.8f, hex(0xffffff)}}, 48, -14, 16, 100));
        }
        Model catTail() {
            const Rgba fur = hex(0x2a2730);
            return done(tail({{3, 1.2f, fur}, {3, 1.2f, fur}, {3, 1.2f, fur}, {3, 1.2f, fur}, {1.6f, 1.2f, hex(0xffffff)}}, 60, -26, 14, 130));
        }
        Model demonTail() {
            const Rgba skin = hex(0xa8182a);
            Model model = tail({{3, 1.1f, skin}, {3.2f, 1, skin}, {3.2f, 0.9f, skin}, {3.2f, 0.8f, skin}}, 62, -24, 15, 120);
            const float end = 2 + 3 + 3 * 3.2f;
            const size_t last = model.bones.size() - 1;
            float width = 3.4f, z = end - 0.4f;
            for (; width > 0.6f; width -= 0.9f, z += 0.9f) model.addBox(last, {-width / 2, 13 - width / 2, z}, {width, width, 1}, hex(0xe0303f));
            return done(std::move(model));
        }
        Model dragonTail() {
            const Rgba scales = hex(0x2a8f52), light = hex(0xd8c04a);
            Model model = tail({{4, 3.4f, scales}, {4, 2.8f, scales}, {4, 2.2f, scales}, {4, 1.6f, scales}, {3, 1, scales}}, 40, -9, 11, 80);
            const size_t first = model.bones.size() - 5;
            for (int i = 0; i < 5; i++) { // The spikes
                const float width = 3.4f - 0.6f * static_cast<float>(i), z = 2 + 4 * static_cast<float>(i);
                model.addBox(first + static_cast<size_t>(i), {-0.4f, 13 + width / 2, z + 1}, {0.8f, 1.6f - 0.2f * static_cast<float>(i), 1.4f}, light);
            }
            return done(std::move(model));
        }
        Model kitsune() {
            Model model = Model::worn();
            model.glows = true;
            Image plume(9, 26);
            plume.polygon({{3.4f, 26}, {5.6f, 26}, {8.4f, 15}, {8.6f, 9}, {6.6f, 3}, {4.5f, 0}, {2.4f, 3}, {0.4f, 9}, {0.6f, 15}}, [](const int x, const int y) { return shade(gradient({hex(0x1f8fff), hex(0x46d8ff), hex(0xd6f6ff), hex(0xffffff)}, static_cast<float>(y) / 25), x > 5 ? 0.8f : 1.f); });
            const Image shaded = [&] {
                Image darker = plume;
                darker.recolor([](int, int, const Rgba color) { return mix(shade(color, 0.72f), hex(0x4a5cff), 0.2f); });
                return darker;
            }();
            for (int i = 0; i < 9; i++) {
                const float angle = 19.f * static_cast<float>(i - 4);
                Bone& bone = model.add("reka_plume" + std::to_string(i), "body", {0, 13, 2.4f}, {-24 - 2.f * static_cast<float>(i % 2), 0, angle});
                bone.turn[0] = {.amplitude = 6, .speed = 90, .phase = 47.f * static_cast<float>(i)};
                bone.turn[2] = {.amplitude = 4, .speed = 70, .phase = 63.f * static_cast<float>(i)};
                model.addPicture(model.bones.size() - 1, i % 2 ? shaded : plume, {-3.1f, 13 + 18, 2.4f + 0.35f * static_cast<float>(i % 3)}, 0.7f, 0.5f);
            }
            return done(std::move(model));
        }
    }

    std::span<const Item> backs() {
        static constexpr Item list[]{
            {"katana", {"Katana", "Katana"}, katana},
            {"katanas", {"Twin Katanas", "Deux katanas"}, katanas},
            {"axe", {"Battle Axe", "Hache de guerre"}, axe},
            {"scythe", {"Scythe", "Faux"}, scythe},
            {"shield", {"Round Shield", "Bouclier rond"}, shield},
            {"quiver", {"Quiver", "Carquois"}, quiver},
            {"jetpack", {"Jetpack", "Jetpack"}, jetpack},
            {"backpack", {"Backpack", "Sac à dos"}, backpack},
            {"guitar", {"Guitar", "Guitare"}, guitar},
            {"boombox", {"Boombox", "Radio-cassette"}, boombox},
            {"surfboard", {"Surfboard", "Planche de surf"}, surfboard},
            {"pencil", {"Giant Pencil", "Crayon géant"}, pencil},
            {"teddy", {"Teddy Bear", "Ours en peluche"}, teddy},
            {"turtle_shell", {"Turtle Shell", "Carapace"}, turtleShell},
            {"balloons", {"Balloons", "Ballons"}, balloons},
            {"banner", {"War Banner", "Étendard"}, banner},
            {"wind_up", {"Wind-up Key", "Clé de jouet"}, windUp},
            {"kitsune", {"Nine Tails", "Neuf queues"}, kitsune},
            {"fox_tail", {"Fox Tail", "Queue de renard"}, foxTail},
            {"cat_tail", {"Cat Tail", "Queue de chat"}, catTail},
            {"dragon_tail", {"Dragon Tail", "Queue de dragon"}, dragonTail},
            {"demon_tail", {"Demon Tail", "Queue de démon"}, demonTail},
        };
        return list;
    }
}
