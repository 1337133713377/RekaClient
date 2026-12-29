#include "Worn.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr size_t head = 3;      // Bone of Model::worn()
        constexpr float top = 32;       // Of the head

        Model hat() { return Model::worn(); }
        Model done(Model model) {
            model.finish();
            return model;
        }

        /// A circle made of straight pieces, around the vertical axis.
        void addRing(Model& model, const size_t bone, const Vec3 center, const float radius, const float height, const float thickness, const int count,
                     const std::function<Rgba(float angle, int y)>& paint) {
            const float length = 2 * radius * std::tan(3.14159265f / static_cast<float>(count)) + thickness * 0.4f;
            for (int i = 0; i < count; i++) {
                const float angle = 360.f * static_cast<float>(i) / static_cast<float>(count);
                const float radians = angle * 3.14159265f / 180;
                const Vec3 middle{center.x + std::sin(radians) * radius, center.y, center.z - std::cos(radians) * radius};
                model.addBox(bone, {middle.x - length / 2, middle.y - height / 2, middle.z - thickness / 2}, {length, height, thickness},
                             [&](Face, int, const int y, int, int) { return paint(angle, y); }, {0, -angle, 0});
            }
        }

        Model haloOf(const Rgba light, const Rgba color) {
            Model model = hat();
            model.glows = true;
            Bone& bone = model.add("reka_halo", "head", {0, 36, 0});
            bone.move[1] = {.amplitude = 0.5f, .speed = 90};
            bone.turn[1] = {.rate = 45, .period = 8};
            addRing(model, head + 1, {0, 36, 0}, 5, 1.1f, 1.1f, 16, [&](const float angle, int) { return mix(light, color, 0.5f + 0.5f * std::sin(angle * 0.0524f)); });
            return done(std::move(model));
        }
        Model halo() { return haloOf(hex(0xfffbe0), hex(0xffd75a)); }
        Model darkHalo() { return haloOf(hex(0xff6a6a), hex(0x9c0a1e)); }

        Model crownOf(const Rgba light, const Rgba color, const Rgba dark, const std::vector<Rgba>& gems) {
            const Image side = Image::fromText({"a...a...a", "ab.aab.ab", "abaabbaab", "bbbbbbbbb", "bb1bb2bb3", "bbbbbbbbb", "ddddddddd"},
                                               {{'a', light}, {'b', color}, {'d', dark}, {'1', gems[0]}, {'2', gems[1]}, {'3', gems[2]}});
            Model model = hat();
            for (int i = 0; i < 4; i++) {
                model.add("reka_crown" + std::to_string(i), "head", {0, top, 0}, {0, 90.f * static_cast<float>(i), 0});
                model.addPicture(model.bones.size() - 1, side, {-4.95f, top + 6, -4.95f}, 1.1f, 0.9f);
            }
            return done(std::move(model));
        }
        Model crown() { return crownOf(hex(0xfff0a6), hex(0xffc928), hex(0xc4860f), {hex(0xe8264a), hex(0x3f8bff), hex(0x25c46a)}); }
        Model iceCrown() { return crownOf(hex(0xffffff), hex(0x9fe2ff), hex(0x4a9fe0), {hex(0x2f74ff), hex(0xffffff), hex(0x2f74ff)}); }

        Model topHat() {
            Model model = hat();
            model.addBox(head, {-7, top - 0.4f, -7}, {14, 1, 14}, hex(0x1d1b22));
            model.addBox(head, {-4.6f, top + 0.6f, -4.6f}, {9.2f, 9, 9.2f}, [](const Face face, const int x, const int y, int, int) {
                if (face != Up && face != Down && y >= 6 && y < 8) return hex(0x7c4dff);
                return shade(hex(0x24222a), 0.94f + 0.12f * noise(x, y, 3));
            });
            return done(std::move(model));
        }

        Model horns() {
            const Image horn = Image::fromText({"....aa.", "...abb.", "...bb..", "..bb...", ".bbc...", "bbcc...", "bcc....", "cc....."}, {{'a', hex(0xf6e6c2)}, {'b', hex(0xc22a2a)}, {'c', hex(0x7a1018)}}).mirrored();
            Model model = hat();
            for (const float side : {1.f, -1.f}) {
                model.add(side > 0 ? "reka_left_horn" : "reka_right_horn", "head", {side * 3, top, -1}, {0, -side * 18, 0});
                const Image picture = side > 0 ? horn.mirrored() : horn;
                model.addPicture(model.bones.size() - 1, picture, {side > 0 ? 1.4f : -7.7f, top + 6.6f, -2}, 0.9f, 1.8f);
            }
            return done(std::move(model));
        }

        Model earsOf(const Rgba fur, const Rgba inside) {
            const Image ear = Image::fromText({"..a..", ".aba.", ".aba.", "abbba", "abbba"}, {{'a', fur}, {'b', inside}});
            Model model = hat();
            for (const float side : {1.f, -1.f}) {
                Bone& bone = model.add(side > 0 ? "reka_left_ear" : "reka_right_ear", "head", {side * 3, top, 0}, {0, 0, side * 10});
                bone.turn[2] = {.amplitude = side * 3, .speed = 160};
                model.addPicture(model.bones.size() - 1, ear, {side * 3 - 2.5f, top + 4.6f, -0.9f}, 1, 1.6f);
            }
            model.addBox(head, {-4.4f, top - 0.2f, -0.5f}, {8.8f, 0.7f, 1}, shade(fur, 0.8f));
            return done(std::move(model));
        }
        Model catEars() { return earsOf(hex(0x2a2730), hex(0xff9ec2)); }
        Model foxEars() { return earsOf(hex(0xe8772e), hex(0xfff1de)); }

        Model bunnyEars() {
            const Image ear = Image::fromText({".aa.", "abba", "abba", "abba", "abba", "abba", "abba", ".aa."}, {{'a', hex(0xf6f3f7)}, {'b', hex(0xffb6cf)}});
            Model model = hat();
            for (const float side : {1.f, -1.f}) {
                Bone& bone = model.add(side > 0 ? "reka_left_ear" : "reka_right_ear", "head", {side * 2, top, 0}, {0, 0, side * 7});
                bone.turn[0] = {.amplitude = 6, .speed = 130, .phase = side * 40};
                model.addPicture(model.bones.size() - 1, ear, {side * 2 - 2, top + 8, -0.7f}, 1, 1.2f);
            }
            return done(std::move(model));
        }

        Model headphones() {
            Model model = hat();
            const Rgba shell = hex(0x24242e), light = hex(0x7c4dff);
            model.addBox(head, {-5, top, -1}, {10, 1.3f, 2}, shell);
            for (const float side : {1.f, -1.f}) {
                model.addBox(head, {side > 0 ? 4.1f : -5.4f, 28.6f, -1}, {1.3f, 4, 2}, shell);
                model.addBox(head, {side > 0 ? 4.1f : -6.3f, 25.6f, -2.4f}, {2.2f, 4.8f, 4.8f}, [&](const Face face, const int x, const int y, const int w, const int h) {
                    const float distance = std::hypot(static_cast<float>(x) + 0.5f - static_cast<float>(w) / 2, static_cast<float>(y) + 0.5f - static_cast<float>(h) / 2);
                    return (face == East || face == West) && distance > 0.9f && distance < 2 ? light : shell;
                });
            }
            return done(std::move(model));
        }

        Model cap() {
            Model model = hat();
            const Rgba color = hex(0x7c4dff);
            model.addBox(head, {-4.4f, 30, -4.4f}, {8.8f, 3.4f, 8.8f}, [&](const Face face, const int x, const int y, const int w, int) {
                if (face == North && x > 2 && x < 6 && y == 1) return hex(0xffffff);
                return shade(color, (x == w / 2 && face == Up ? 0.8f : 1) * (0.95f + 0.08f * noise(x, y, 8)));
            });
            model.addBox(head, {-3.8f, 30, -8.6f}, {7.6f, 0.8f, 4.4f}, shade(color, 0.72f));
            return done(std::move(model));
        }

        Model propeller() {
            Model model = hat();
            const Rgba colors[]{hex(0xe83a3a), hex(0xffd23c), hex(0x3f8bff), hex(0x3cc46a)};
            model.addBox(head, {-4.4f, 30.6f, -4.4f}, {8.8f, 3, 8.8f}, [&](const Face face, const int x, const int y, const int w, const int h) {
                const int part = face == Up || face == Down ? (x * 2 / w) + 2 * (y * 2 / h) : (x * 2 / w + face) % 4;
                return shade(colors[part % 4], 0.95f + 0.08f * noise(x, y, 9));
            });
            model.addBox(head, {-0.5f, 33.6f, -0.5f}, {1, 2.2f, 1}, hex(0x3a3a44));
            Bone& blades = model.add("reka_propeller", "head", {0, 36, 0});
            blades.turn[1] = {.rate = 540, .period = 2};
            model.addBox(head + 1, {-5.5f, 35.8f, -0.9f}, {11, 0.4f, 1.8f}, [](Face, const int x, int, const int w, int) { return x < w / 2 ? hex(0xffd23c) : hex(0xe83a3a); });
            return done(std::move(model));
        }

        Model wizardOf(const Rgba color, const Rgba band, const Rgba mark) {
            Model model = hat();
            const auto cloth = [&](const Face face, const int x, const int y, int, int) {
                return face != Up && noise(x, y, static_cast<int>(face) + 12) > 0.93f ? mark : shade(color, 0.93f + 0.12f * noise(x, y, 2));
            };
            model.addBox(head, {-7.5f, top - 0.5f, -7.5f}, {15, 0.9f, 15}, shade(color, 0.86f));
            model.addBox(head, {-4.5f, top + 0.4f, -4.5f}, {9, 1.5f, 9}, band);
            model.addBox(head, {-4.2f, top + 1.9f, -4.2f}, {8.4f, 3, 8.4f}, cloth);
            model.add("reka_hat1", "head", {0, top + 5, 0}, {-10, 0, 4});
            model.addBox(head + 1, {-3, top + 4.6f, -3}, {6, 3.4f, 6}, cloth);
            Bone& tip = model.add("reka_hat2", "reka_hat1", {0, top + 8, 0}, {-22, 0, 8});
            tip.turn[0] = {.amplitude = 4, .speed = 100};
            model.addBox(head + 2, {-1.7f, top + 7.6f, -1.7f}, {3.4f, 4, 3.4f}, cloth);
            model.addBox(head + 2, {-0.8f, top + 11.2f, -0.8f}, {1.6f, 2.4f, 1.6f}, cloth);
            return done(std::move(model));
        }
        Model witch() { return wizardOf(hex(0x2b2438), hex(0x9a3df0), hex(0x43365a)); }
        Model wizard() { return wizardOf(hex(0x2447b8), hex(0xffd23c), hex(0xffe88a)); }

        Model santa() {
            Model model = hat();
            const Rgba red = hex(0xd3202f), white = hex(0xf7f5f2);
            model.addBox(head, {-4.8f, top - 2, -4.8f}, {9.6f, 2.4f, 9.6f}, white);
            model.addBox(head, {-4.2f, top + 0.4f, -4.2f}, {8.4f, 3, 8.4f}, red);
            model.add("reka_hat1", "head", {0, top + 3, 1}, {-24, 0, 12});
            model.addBox(head + 1, {-3, top + 2.6f, -2}, {6, 3.4f, 6}, red);
            Bone& tip = model.add("reka_hat2", "reka_hat1", {0, top + 6, 1}, {-48, 0, 24});
            tip.turn[2] = {.amplitude = 7, .speed = 140};
            model.addBox(head + 2, {-1.7f, top + 5.4f, -0.6f}, {3.4f, 4.4f, 3.4f}, red);
            model.addBox(head + 2, {-1.6f, top + 9.4f, -0.5f}, {3.2f, 3.2f, 3.2f}, white);
            return done(std::move(model));
        }

        Model viking() {
            Model model = hat();
            const Rgba iron = hex(0x9aa0ab), gold = hex(0xd9a63a);
            model.addBox(head, {-4.7f, 29.4f, -4.7f}, {9.4f, 1.6f, 9.4f}, gold);
            model.addBox(head, {-4.5f, 31, -4.5f}, {9, 2.2f, 9}, iron);
            model.addBox(head, {-3.2f, 33.2f, -3.2f}, {6.4f, 1.2f, 6.4f}, iron);
            model.addBox(head, {-0.7f, 30, -5}, {1.4f, 4.8f, 10}, gold);
            const Image horn = Image::fromText({"......a", ".....ab", "....aab", "aaaaab.", "abbbb..", "bbb...."}, {{'a', hex(0xf6efdc)}, {'b', hex(0xcdbf9c)}});
            for (const float side : {1.f, -1.f}) {
                model.add(side > 0 ? "reka_left_horn" : "reka_right_horn", "head", {side * 4.5f, 31, 0});
                model.addPicture(model.bones.size() - 1, side > 0 ? horn : horn.mirrored(), {side > 0 ? 4.4f : -11.4f, 36.4f, -1}, 1, 2);
            }
            return done(std::move(model));
        }

        Model bandana() {
            Model model = hat();
            const Rgba color = hex(0xd32535);
            model.addBox(head, {-4.5f, 28.8f, -4.5f}, {9, 2, 9}, [&](const Face face, const int x, const int y, int, int) {
                if (face == North && x > 1 && x < 7) return x == 2 || x == 6 ? hex(0x6d7380) : shade(hex(0xc9ced8), 0.95f + 0.1f * noise(x, y, 1));
                return shade(color, 0.94f + 0.1f * noise(x, y, 7));
            });
            for (int i = 0; i < 2; i++) {
                Bone& tail = model.add("reka_tail" + std::to_string(i), "head", {0.5f - static_cast<float>(i), 30, 4.5f}, {-34, i ? 16.f : -16.f, 0});
                tail.turn[0] = {.amplitude = 9, .speed = 170, .phase = 70.f * static_cast<float>(i)};
                model.addBox(model.bones.size() - 1, {i ? -1.5f : -0.5f, 23, 4.4f}, {2, 7.2f, 0.4f}, shade(color, i ? 0.85f : 1.f));
            }
            return done(std::move(model));
        }

        Model party() {
            Model model = hat();
            const Rgba colors[]{hex(0xff5ca8), hex(0x4fd1ff), hex(0xffe04a)};
            const auto stripes = [&](Face, const int x, const int y, int, int) { return colors[(x + y) / 2 % 3]; };
            for (int i = 0; i < 4; i++) {
                const float width = 7.f - 1.8f * static_cast<float>(i);
                model.addBox(head, {-width / 2, top + 2.4f * static_cast<float>(i), -width / 2}, {width, 2.4f, width}, stripes);
            }
            model.addBox(head, {-1.3f, top + 9.4f, -1.3f}, {2.6f, 2.6f, 2.6f}, hex(0xffffff));
            return done(std::move(model));
        }

        Model chef() {
            Model model = hat();
            model.addBox(head, {-4.4f, top - 0.6f, -4.4f}, {8.8f, 4, 8.8f}, hex(0xf2f2f4));
            model.addBox(head, {-5.6f, top + 3.4f, -5}, {11.2f, 4.4f, 10}, hex(0xffffff));
            model.addBox(head, {-4.4f, top + 7, -4}, {8.8f, 1.8f, 8}, hex(0xffffff));
            return done(std::move(model));
        }
    }

    std::span<const Item> hats() {
        static constexpr Item list[]{
            {"halo", {"Halo", "Auréole"}, halo},
            {"dark_halo", {"Dark Halo", "Auréole sombre"}, darkHalo},
            {"crown", {"Crown", "Couronne"}, crown},
            {"ice_crown", {"Ice Crown", "Couronne de glace"}, iceCrown},
            {"horns", {"Horns", "Cornes"}, horns},
            {"cat_ears", {"Cat Ears", "Oreilles de chat"}, catEars},
            {"fox_ears", {"Fox Ears", "Oreilles de renard"}, foxEars},
            {"bunny_ears", {"Bunny Ears", "Oreilles de lapin"}, bunnyEars},
            {"headphones", {"Headphones", "Casque audio"}, headphones},
            {"cap", {"Cap", "Casquette"}, cap},
            {"propeller", {"Propeller", "Casquette à hélice"}, propeller},
            {"top_hat", {"Top Hat", "Haut-de-forme"}, topHat},
            {"witch", {"Witch", "Sorcière"}, witch},
            {"wizard", {"Wizard", "Magicien"}, wizard},
            {"viking", {"Viking", "Viking"}, viking},
            {"bandana", {"Headband", "Bandeau ninja"}, bandana},
            {"santa", {"Santa", "Père Noël"}, santa},
            {"party", {"Party", "Fête"}, party},
            {"chef", {"Chef", "Toque"}, chef},
        };
        return list;
    }
}
