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

        // ---- Wide brims

        /// Round enough with three boxes.
        void addDisc(Model& model, const size_t bone, const float bottom, const float radius, const float height, const Model::BoxPainter& paint) {
            const float long_ = 2 * radius, short_ = 1.1f * radius, middle = 1.66f * radius;
            model.addBox(bone, {-long_ / 2, bottom, -short_ / 2}, {long_, height, short_}, paint);
            model.addBox(bone, {-short_ / 2, bottom, -long_ / 2}, {short_, height, long_}, paint);
            model.addBox(bone, {-middle / 2, bottom + 0.02f, -middle / 2}, {middle, height, middle}, paint);
        }
        Model::BoxPainter grained(const Rgba color, const int seed = 2, const float strength = 0.12f) {
            return [=](const Face face, const int x, const int y, int, int) { return shade(color, (face == Up ? 1.04f : face == Down ? 0.8f : 0.94f) + strength * noise(x, y, seed + static_cast<int>(face))); };
        }
        Model::BoxPainter banded(const Rgba color, const Rgba band, const int first, const int last) {
            return [=, plain = grained(color)](const Face face, const int x, const int y, const int w, const int h) {
                return face != Up && face != Down && y >= first && y <= last ? band : plain(face, x, y, w, h);
            };
        }

        Model cowboy() {
            Model model = hat();
            const Rgba leather = hex(0x8a5a2e);
            model.addBox(head, {-5, top - 0.6f, -6.5f}, {10, 0.8f, 13}, grained(leather));
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 4.6f : -7.4f, top + 0.1f, -5.4f}, {2.8f, 0.8f, 10.8f}, grained(leather, 6), {0, 0, -side * 32});
            model.addBox(head, {-4.3f, top + 0.2f, -4.5f}, {8.6f, 4, 9}, banded(leather, hex(0x3a2412), 3, 3));
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 0.7f : -3.9f, top + 4.2f, -4}, {3.2f, 1, 8}, grained(leather, 9));
            return done(std::move(model));
        }
        Model straw() {
            Model model = hat();
            const auto weave = [](const Face face, const int x, const int y, int, int) { return shade(hex(0xeac56a), (face == Down ? 0.75f : 0.95f) + ((x + y) % 2 ? 0.1f : 0.f)); };
            addDisc(model, head, top - 0.5f, 8, 0.7f, weave);
            model.addBox(head, {-4.5f, top + 0.2f, -4.5f}, {9, 3.4f, 9}, [&](const Face face, const int x, const int y, const int w, const int h) { return face != Up && y >= 2 ? hex(0xd3202f) : weave(face, x, y, w, h); });
            model.addBox(head, {-3.6f, top + 3.6f, -3.6f}, {7.2f, 0.9f, 7.2f}, weave);
            return done(std::move(model));
        }
        Model sombrero() {
            Model model = hat();
            const Rgba colors[]{hex(0xe03a3a), hex(0xffd23c), hex(0x2fa85a), hex(0x3f8bff)};
            addDisc(model, head, top - 0.6f, 10, 0.8f, [&](const Face face, const int x, const int y, const int w, const int h) {
                const float distance = std::hypot(static_cast<float>(x) + 0.5f - static_cast<float>(w) / 2, static_cast<float>(y) + 0.5f - static_cast<float>(h) / 2);
                return face == Up || face == Down ? (static_cast<int>(distance) % 4 == 3 ? colors[static_cast<int>(distance) / 4 % 4] : shade(hex(0xe8b85a), face == Down ? 0.75f : 1.f)) : hex(0xd3202f);
            });
            model.addBox(head, {-4.4f, top + 0.2f, -4.4f}, {8.8f, 2.4f, 8.8f}, [&](Face, const int x, const int y, int, int) { return y == 1 ? colors[x % 4] : hex(0xe8b85a); });
            model.addBox(head, {-3, top + 2.6f, -3}, {6, 3, 6}, grained(hex(0xe8b85a)));
            model.addBox(head, {-1.8f, top + 5.6f, -1.8f}, {3.6f, 1.6f, 3.6f}, grained(hex(0xe8b85a)));
            return done(std::move(model));
        }
        Model pirate() {
            Model model = hat();
            const Rgba felt = hex(0x211e28), gold = hex(0xe0b03a);
            model.addBox(head, {-4.8f, top - 0.6f, -4.8f}, {9.6f, 3.6f, 9.6f}, grained(felt));
            const Image flag = Image::fromText({"gggggggggggggg", "gkkkkwwwwkkkkg", "gkkkwwwwwwkkkg", "gkkkwkwwkwkkkg", "gkkkkwwwwkkkkg", ".gkwkkwwkkwkg.", "..ggwkkkkwgg.."}, {{'g', gold}, {'k', felt}, {'w', hex(0xf0ecdf)}});
            model.addPicture(head, flag, {-7, top + 6, -5.8f}, 1, 1);
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 4.4f : -5.4f, top - 0.4f, -5}, {1, 4.6f, 10.4f}, [&](const Face, int, const int y, int, int) { return y == 0 ? gold : felt; }, {0, side * 14, 0});
            return done(std::move(model));
        }

        // ---- Soft ones

        Model beanie() {
            Model model = hat();
            const auto wool = [](const Rgba color) { return [=](const Face face, const int x, const int y, int, int) { return shade(color, (face == Up ? (x + y) % 2 : x % 2) ? 1.08f : 0.9f); }; };
            model.addBox(head, {-4.8f, 29.6f, -4.8f}, {9.6f, 2.2f, 9.6f}, wool(hex(0xf0ecf6)));
            model.addBox(head, {-4.6f, 31.8f, -4.6f}, {9.2f, 2.2f, 9.2f}, wool(hex(0x7c4dff)));
            model.addBox(head, {-3.6f, 34, -3.6f}, {7.2f, 1, 7.2f}, wool(hex(0x7c4dff)));
            model.addBox(head, {-1.5f, 34.8f, -1.5f}, {3, 2.8f, 3}, grained(hex(0xf0ecf6), 4, 0.3f));
            return done(std::move(model));
        }
        Model beret() {
            Model model = hat();
            const Rgba felt = hex(0xc22a35);
            model.addBox(head, {-4.4f, top - 0.8f, -4.4f}, {8.8f, 1.2f, 8.8f}, shade(felt, 0.7f));
            model.addBox(head, {-5.2f, top + 0.4f, -5}, {11.4f, 1.6f, 10.4f}, grained(felt), {0, 0, -8});
            model.addBox(head, {0, top + 1.8f, -0.4f}, {0.8f, 1.4f, 0.8f}, shade(felt, 0.8f));
            return done(std::move(model));
        }
        Model jester() {
            Model model = hat();
            const Rgba purple = hex(0x8a2be2), yellow = hex(0xffc92e);
            model.addBox(head, {-4.7f, top - 1.6f, -4.7f}, {9.4f, 2.2f, 9.4f}, [&](const Face, const int x, int, int, int) { return x / 2 % 2 ? purple : yellow; });
            const Image horn = Image::fromText({"...aaaa..", ".aaaaaaa.", "aaaaaaaaa", "aaaaa.aaa", "aaaa...aa", "aaa....aa"}, {{'a', hex(0xffffff)}});
            int i = 0;
            for (const float turn : {0.f, 180.f, 90.f, 270.f}) {
                Image colored = horn;
                colored.recolor([&](const int, const int y, Rgba) { return shade(i < 2 ? purple : yellow, 1.08f - 0.05f * static_cast<float>(y)); });
                Bone& bone = model.add("reka_horn" + std::to_string(i), "head", {0, top, 0}, {0, turn, 0});
                bone.turn[2] = {.amplitude = 4, .speed = 150, .phase = 90.f * static_cast<float>(i)};
                const size_t index = model.bones.size() - 1;
                model.addPicture(index, colored, {0.2f, top + 5.6f, -1.2f}, 1, 2.4f);
                model.addBox(index, {7.4f, top - 1.6f, -0.8f}, {1.6f, 1.6f, 1.6f}, hex(0xffe88a));
                i++;
            }
            return done(std::move(model));
        }
        Model graduation() {
            Model model = hat();
            const Rgba cloth = hex(0x23222c);
            model.addBox(head, {-4.4f, top - 1.4f, -4.4f}, {8.8f, 2.6f, 8.8f}, grained(cloth));
            model.addBox(head, {-6.2f, top + 1.2f, -6.2f}, {12.4f, 0.8f, 12.4f}, grained(cloth, 5), {0, 45, 0});
            model.addBox(head, {-0.6f, top + 1.9f, -0.6f}, {1.2f, 0.6f, 1.2f}, hex(0xffc92e));
            model.addBox(head, {0, top + 2, -0.2f}, {6.4f, 0.3f, 0.4f}, hex(0xffc92e));
            Bone& tassel = model.add("reka_tassel", "head", {6.4f, top + 2.2f, 0});
            tassel.turn[2] = {.amplitude = 9, .speed = 130};
            model.addBox(head + 1, {6.2f, top - 1.4f, -0.2f}, {0.4f, 3.6f, 0.4f}, hex(0xffc92e));
            model.addBox(head + 1, {5.8f, top - 3.6f, -0.6f}, {1.2f, 2.4f, 1.2f}, [](Face, const int x, const int y, int, int) { return y == 0 ? hex(0xd99a22) : x % 2 ? hex(0xffe06a) : hex(0xffc92e); });
            return done(std::move(model));
        }

        // ---- Nature

        Model flowerCrown() {
            Model model = hat();
            addRing(model, head, {0, 31.2f, 0}, 5, 1, 0.8f, 12, [](const float angle, int) { return static_cast<int>(angle) % 60 ? hex(0x3f8a3a) : hex(0x5fb04a); });
            const Rgba petals[]{hex(0xff8fb8), hex(0xffffff), hex(0xffd23c), hex(0xb58aff)};
            for (int i = 0; i < 10; i++) {
                const float angle = 36.f * static_cast<float>(i), radians = angle * 3.14159265f / 180;
                const Vec3 middle{std::sin(radians) * 5.5f, 31.6f + 0.3f * static_cast<float>(i % 2), -std::cos(radians) * 5.5f};
                model.addBox(head, {middle.x - 1.25f, middle.y - 1.25f, middle.z - 0.4f}, {2.5f, 2.5f, 0.8f}, [&](const Face face, const int x, const int y, int, int) {
                    return (face == North || face == South) && x == 1 && y == 1 ? hex(0xffb52e) : (x + y) % 2 ? petals[i % 4] : shade(petals[i % 4], 0.9f);
                }, {0, -angle, 0});
            }
            return done(std::move(model));
        }
        Model laurel() {
            Model model = hat();
            for (int i = 0; i < 14; i++) {
                const float angle = 30 + 300.f / 13 * static_cast<float>(i), radians = angle * 3.14159265f / 180; // Open at the front
                const Vec3 middle{std::sin(radians) * 5.1f, 30.8f, -std::cos(radians) * 5.1f};
                for (const float up : {1.f, -1.f})
                    model.addBox(head, {middle.x - 1.1f, middle.y - 0.5f + up * 0.7f, middle.z - 0.3f}, {2.2f, 1, 0.6f}, up > 0 ? hex(0xffd75a) : hex(0xe0a526), {0, -angle, up * (angle < 180 ? 28.f : -28.f)});
            }
            return done(std::move(model));
        }
        Model mushroom() {
            Model model = hat();
            const auto cap = [](const Face face, const int x, const int y, int, int) {
                if (face == Down) return hex(0xf4e6cc);
                return smoothNoise(static_cast<float>(x) * 0.55f, static_cast<float>(y) * 0.55f, 31 + static_cast<int>(face)) > 0.66f ? hex(0xffffff) : shade(hex(0xe0252f), 1.05f - 0.03f * static_cast<float>(y));
            };
            model.addBox(head, {-6.6f, top - 0.8f, -6.6f}, {13.2f, 3, 13.2f}, cap);
            model.addBox(head, {-5.4f, top + 2.2f, -5.4f}, {10.8f, 1.8f, 10.8f}, cap);
            model.addBox(head, {-3.6f, top + 4, -3.6f}, {7.2f, 1.2f, 7.2f}, cap);
            return done(std::move(model));
        }
        Model cloud() {
            Model model = hat();
            Bone& bone = model.add("reka_cloud", "head", {0, 40, 0});
            bone.staysLevel = true;
            model.add("reka_float", "reka_cloud", {0, 40, 0}).move[1] = {.amplitude = 0.6f, .speed = 80};
            const size_t index = model.bones.size() - 1;
            const Rgba grey = hex(0xc3c8d8);
            model.addBox(index, {-5.5f, 39, -3}, {11, 2.6f, 6}, grained(grey, 2, 0.1f));
            model.addBox(index, {-3.8f, 40.6f, -2.4f}, {4.6f, 2.6f, 4.8f}, grained(hex(0xdfe3ee), 3, 0.1f));
            model.addBox(index, {0.4f, 41, -2}, {3.8f, 1.6f, 4}, grained(hex(0xeef0f6), 4, 0.1f));
            for (int i = 0; i < 9; i++) {
                Bone& drop = model.add("reka_drop" + std::to_string(i), "reka_float", {0, 40, 0});
                drop.move[1] = {.rate = -16, .period = 0.5f, .offset = 0.17f * static_cast<float>(i % 3) + 0.05f * static_cast<float>(i)};
                model.addBox(model.bones.size() - 1, {-4.6f + 1.15f * static_cast<float>(i), 38, -2 + static_cast<float>(i * 7 % 5)}, {0.4f, 1.3f, 0.4f}, hex(0x4fb4ff));
            }
            return done(std::move(model));
        }

        // ---- Animals and others

        Model unicorn() {
            Model model = hat();
            model.add("reka_horn", "head", {0, top, -3}, {-22, 0, 0});
            for (int i = 0; i < 7; i++) {
                const float width = 2 - 0.24f * static_cast<float>(i);
                model.addBox(head + 1, {-width / 2, top - 0.4f + 1.3f * static_cast<float>(i), -3 - width / 2}, {width, 1.4f, width}, i % 2 ? hex(0xfff0b8) : hex(0xffc93a), {0, 24.f * static_cast<float>(i), 0});
            }
            for (int i = 0; i < 6; i++) // The mane
                model.addBox(head, {-1.1f, i < 3 ? top - 0.2f : 30.4f - 2.2f * static_cast<float>(i - 3), i < 3 ? -1.4f + 2 * static_cast<float>(i) : 4.2f}, i < 3 ? Vec3{2.2f, 1.6f, 2.1f} : Vec3{2.2f, 2.3f, 1.5f}, hue(static_cast<float>(i) / 6, 0.5f, 1));
            for (const float side : {1.f, -1.f}) model.addBox(head, {side * 3 - 0.8f, top - 0.2f, -1.4f}, {1.6f, 2.4f, 0.8f}, [](const Face face, const int x, const int y, int, int) { return face == North && y > 0 && x == 0 ? hex(0xffb6cf) : hex(0xffffff); }, {0, 0, -side * 14});
            return done(std::move(model));
        }
        Model antennae() {
            Model model = hat();
            model.addBox(head, {-4.4f, top - 0.2f, -0.5f}, {8.8f, 0.7f, 1}, hex(0x2c7a3a));
            for (const float side : {1.f, -1.f}) {
                Bone& bone = model.add(side > 0 ? "reka_left_antenna" : "reka_right_antenna", "head", {side * 2, top, 0}, {0, 0, side * 16});
                bone.turn[2] = {.amplitude = 8, .speed = 260, .phase = side * 50};
                bone.turn[0] = {.amplitude = 7, .speed = 210, .phase = side * 90};
                const size_t index = model.bones.size() - 1;
                model.addBox(index, {side * 2 - 0.25f, top, -0.25f}, {0.5f, 6, 0.5f}, hex(0x4fbf5a));
                model.addBox(index, {side * 2 - 1.2f, top + 5.6f, -1.2f}, {2.4f, 2.4f, 2.4f}, [](const Face, const int x, const int y, int, int) { return x == 0 && y == 0 ? hex(0xffffff) : hex(0x9dff5a); });
            }
            return done(std::move(model));
        }
        Model frog() {
            Model model = hat();
            const Rgba green = hex(0x5cc24a);
            const Image smile = Image::fromText({"..........", "..........", "pk......kp", "..kkkkkk.."}, {{'k', hex(0x1f4a1a)}, {'p', hex(0xff9ec2)}});
            model.addBox(head, {-4.7f, 30, -4.7f}, {9.4f, 3.6f, 9.4f}, [&](const Face face, const int x, const int y, int, int) {
                const Rgba drawn = face == North ? smile.get(x, y) : Rgba{};
                return drawn.a > 0 ? drawn : shade(green, 0.95f + 0.1f * noise(x, y, 4));
            });
            for (const float side : {1.f, -1.f}) model.addBox(head, {side * 2.9f - 1.4f, 33.2f, -4.4f}, {2.8f, 2.8f, 2.8f}, [&](const Face face, const int x, const int y, int, int) { return face == North && y > 0 ? (x == 1 ? hex(0x14240f) : hex(0xffffff)) : green; });
            return done(std::move(model));
        }
        Model duckling() {
            Model model = hat();
            const Rgba yellow = hex(0xffd84a);
            Bone& bone = model.add("reka_duck", "head", {0, top, 0});
            bone.turn[2] = {.amplitude = 5, .speed = 200};
            model.addBox(head + 1, {-2.6f, top, -2.6f}, {5.2f, 3, 6}, grained(yellow));
            model.addBox(head + 1, {-1, top + 1.6f, 3.2f}, {2, 1.4f, 1.4f}, shade(yellow, 0.9f));
            model.addBox(head + 1, {-1.9f, top + 2.8f, -3.4f}, {3.8f, 3.6f, 3.8f}, [&](const Face face, const int x, const int y, const int w, int) { return face == North && y == 1 && (x == 0 || x == w - 1) ? hex(0x17151d) : shade(yellow, 1.02f); });
            model.addBox(head + 1, {-1.1f, top + 3.2f, -5}, {2.2f, 1, 1.8f}, hex(0xff8a1f));
            return done(std::move(model));
        }
        Model cone() {
            Model model = hat();
            const Rgba orange = hex(0xff6a1a);
            model.addBox(head, {-5.4f, top - 0.4f, -5.4f}, {10.8f, 1, 10.8f}, grained(shade(orange, 0.85f)));
            for (int i = 0; i < 5; i++) {
                const float width = 7.4f - 1.4f * static_cast<float>(i);
                model.addBox(head, {-width / 2, top + 0.6f + 2.1f * static_cast<float>(i), -width / 2}, {width, 2.1f, width}, i == 1 || i == 3 ? hex(0xf4f2f0) : orange);
            }
            return done(std::move(model));
        }
        Model samurai() {
            Model model = hat();
            const Rgba iron = hex(0x2a2733), red = hex(0xb81f2c), gold = hex(0xe8b93a);
            model.addBox(head, {-4.8f, 30.6f, -4.8f}, {9.6f, 2.6f, 9.6f}, [&](const Face face, const int x, const int y, int, int) { return face != Up && x % 3 == 0 ? shade(iron, 1.5f) : shade(iron, 0.95f + 0.1f * noise(x, y, 3)); });
            model.addBox(head, {-3.6f, 33.2f, -3.6f}, {7.2f, 1.4f, 7.2f}, grained(iron));
            model.addBox(head, {-5, 30.2f, -6.2f}, {10, 0.7f, 2}, gold);
            for (int i = 0; i < 2; i++) { // The plates around the neck
                const float room = 5.2f + 0.7f * static_cast<float>(i), bottom = 28 - 2 * static_cast<float>(i);
                for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? room : -room - 0.7f, bottom, -2.5f}, {0.7f, 2.4f, room + 3}, [&](Face, int, const int y, int, int) { return y ? red : gold; });
                model.addBox(head, {-room, bottom, room}, {2 * room, 2.4f, 0.7f}, [&](Face, int, const int y, int, int) { return y ? red : gold; });
            }
            model.addPicture(head, Image::fromText({"g............g", "gg..........gg", "ggg........ggg", ".ggg......ggg.", "..gggg..gggg..", "...gggggggg...", ".....gggg....."}, {{'g', gold}}), {-5.6f, 38, -6}, 0.8f, 0.6f);
            return done(std::move(model));
        }
        Model fez() {
            Model model = hat();
            model.addBox(head, {-3.4f, top - 0.2f, -3.4f}, {6.8f, 5.4f, 6.8f}, grained(hex(0xb01f2c)));
            model.addBox(head, {-0.4f, top + 5.2f, -0.4f}, {0.8f, 0.6f, 0.8f}, hex(0x23202a));
            model.addBox(head, {0, top + 5.2f, -0.2f}, {3.8f, 0.3f, 0.4f}, hex(0x23202a));
            Bone& tassel = model.add("reka_tassel", "head", {3.7f, top + 5.3f, 0});
            tassel.turn[2] = {.amplitude = 10, .speed = 130};
            model.addBox(head + 1, {3.4f, top + 1.6f, -0.4f}, {0.8f, 3.8f, 0.8f}, hex(0xffc93a));
            return done(std::move(model));
        }
        Model bowler() {
            Model model = hat();
            const Rgba felt = hex(0x2c2a33);
            addDisc(model, head, top - 0.4f, 6.4f, 0.8f, [&](const Face face, const int x, const int y, int, int) { return shade(felt, (face == Down ? 0.75f : 1.f) + 0.08f * noise(x, y, 5)); });
            model.addBox(head, {-4.4f, top + 0.4f, -4.4f}, {8.8f, 3.6f, 8.8f}, [&](const Face face, const int x, const int y, int, int) { return face != Up && y >= 3 ? hex(0x7c4dff) : shade(felt, 1 + 0.08f * noise(x, y, 6)); });
            model.addBox(head, {-3.4f, top + 4, -3.4f}, {6.8f, 1.2f, 6.8f}, grained(felt));
            return done(std::move(model));
        }
        Model hardHat() {
            Model model = hat();
            const Rgba yellow = hex(0xffc21f);
            model.addBox(head, {-5, top - 1.4f, -6.6f}, {10, 0.8f, 11.8f}, shade(yellow, 0.88f));
            model.addBox(head, {-4.8f, top - 0.6f, -4.8f}, {9.6f, 3.4f, 9.6f}, grained(yellow));
            model.addBox(head, {-3.6f, top + 2.8f, -3.6f}, {7.2f, 1, 7.2f}, grained(yellow));
            model.addBox(head, {-0.9f, top - 0.4f, -5.1f}, {1.8f, 4.8f, 10.2f}, shade(yellow, 1.12f));
            model.addBox(head, {-1.4f, top + 0.2f, -5.6f}, {2.8f, 1.8f, 0.8f}, [](const Face face, const int x, int, int, int) { return face == North && x == 1 ? hex(0xffffff) : hex(0x4a4658); });
            return done(std::move(model));
        }
        Model bearEars() {
            Model model = hat();
            for (const float side : {1.f, -1.f}) {
                const float x = side > 0 ? 1.8f : -4.8f;
                model.addBox(head, {x, top - 0.4f, -1}, {3, 2.8f, 1.6f}, [](const Face face, const int px, const int y, int, int) { return face == North && px == 1 && y >= 1 ? hex(0xf0c8a0) : shade(hex(0x7a4e2c), 0.95f + 0.1f * noise(px, y, 7)); });
            }
            return done(std::move(model));
        }
        Model cake() {
            Model model = hat();
            model.addBox(head, {-4.4f, top, -4.4f}, {8.8f, 3.4f, 8.8f}, [](const Face face, const int x, const int y, int, int) {
                if (face == Up) return hex(0xfff2f6);
                return y == 0 || (y == 1 && (x * 7) % 3 != 0) ? hex(0xfff2f6) : hex(0xe8a860);
            });
            for (const auto& [x, z] : {std::pair{-3.f, -3.f}, std::pair{2.f, -3.f}, std::pair{-3.f, 2.f}, std::pair{2.f, 2.f}}) model.addBox(head, {x, top + 3.4f, z}, {1, 1, 1}, hex(0xe0203a));
            model.addBox(head, {-0.4f, top + 3.4f, -0.4f}, {0.8f, 3, 0.8f}, [](Face, const int x, const int y, int, int) { return (x + y) % 2 ? hex(0x5ac8ff) : hex(0xffffff); });
            Bone& flame = model.add("reka_flame", "head", {0, top + 6.4f, 0});
            flame.turn[2] = {.amplitude = 9, .speed = 420};
            model.addBox(head + 1, {-0.5f, top + 6.4f, -0.5f}, {1, 1.6f, 1}, [](Face, int, const int y, int, int) { return y == 0 ? hex(0xfff6b0) : hex(0xff9a1f); });
            return done(std::move(model));
        }
        Model burger() {
            Model model = hat();
            model.addBox(head, {-4.8f, top, -4.8f}, {9.6f, 1.6f, 9.6f}, grained(hex(0xd8903f)));
            model.addBox(head, {-5, top + 1.6f, -5}, {10, 1.4f, 10}, grained(hex(0x6a3a1f)));
            model.addBox(head, {-5.1f, top + 3, -5.1f}, {10.2f, 0.4f, 10.2f}, hex(0xffc93a));
            model.addBox(head, {-5.3f, top + 3.4f, -5.3f}, {10.6f, 0.6f, 10.6f}, [](Face, const int x, const int y, int, int) { return (x + y) % 3 ? hex(0x5ac04a) : hex(0x8ae06a); });
            const auto bun = [](const Face face, const int x, const int y, int, int) { return face != Down && noise(x, y, 33) > 0.86f ? hex(0xfff0c8) : shade(hex(0xe09a45), face == Down ? 0.8f : 1.f); };
            model.addBox(head, {-4.8f, top + 4, -4.8f}, {9.6f, 2, 9.6f}, bun);
            model.addBox(head, {-3.8f, top + 6, -3.8f}, {7.6f, 1, 7.6f}, bun);
            return done(std::move(model));
        }
        Model gift() {
            Model model = hat();
            const auto paper = [](Face, const int x, int, const int width, int) { return x == width / 2 || x == width / 2 - 1 ? hex(0xffe08a) : hex(0x8a4bff); };
            model.addBox(head, {-4, top, -4}, {8, 5.4f, 8}, paper);
            model.addBox(head, {-4.5f, top + 5.4f, -4.5f}, {9, 1.4f, 9}, paper);
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 0.2f : -3.2f, top + 6.8f, -0.6f}, {3, 1.6f, 1.2f}, hex(0xffe08a), {0, 0, side * 18});
            return done(std::move(model));
        }
        Model tiara() {
            Model model = hat();
            model.glows = true;
            const Image front = Image::fromText({"....a....", "...aba...", ".a.aba.a.", "abaaaaaba", "aaaapaaaa", "a..a.a..a"}, {{'a', hex(0xf4f0ff)}, {'b', hex(0xff8ac8)}, {'p', hex(0x9a5cff)}});
            model.addPicture(head, front, {-4.5f, top + 4, -4.9f}, 1, 0.7f);
            return done(std::move(model));
        }
        Model plant() {
            Model model = hat();
            model.addBox(head, {-0.4f, top, -0.4f}, {0.8f, 3, 0.8f}, hex(0x3a8a3a));
            Bone& leaves = model.add("reka_leaves", "head", {0, top + 3, 0});
            leaves.turn[2] = {.amplitude = 8, .speed = 110};
            leaves.turn[1] = {.amplitude = 14, .speed = 70};
            for (const float side : {1.f, -1.f}) model.addBox(head + 1, {side > 0 ? 0 : -3.4f, top + 2.8f, -1}, {3.4f, 0.6f, 2}, [](const Face face, const int x, const int y, int, int) { return shade(hex(0x5ac84a), (face == Down ? 0.75f : 1.f) + ((x + y) % 2 ? 0.08f : 0.f)); }, {0, 0, side * 22});
            return done(std::move(model));
        }
        Model policeCap() {
            Model model = hat();
            const Rgba navy = hex(0x1f2a55);
            model.addBox(head, {-4.6f, top - 0.8f, -4.6f}, {9.2f, 1.8f, 9.2f}, [&](const Face face, const int x, const int y, int, int) { return face != Up && y == 1 ? hex(0x14152a) : shade(navy, 1 + 0.06f * noise(x, y, 3)); });
            model.addBox(head, {-5.4f, top + 1, -5.4f}, {10.8f, 1.8f, 10.8f}, grained(navy));
            model.addBox(head, {-3.8f, top - 0.8f, -7}, {7.6f, 0.6f, 2.6f}, hex(0x14152a));
            model.addBox(head, {-1, top + 0.6f, -5.8f}, {2, 2, 0.6f}, hex(0xffd23c));
            return done(std::move(model));
        }
        Model candle() {
            Model model = hat();
            model.glows = true;
            model.addBox(head, {-2, top, -2}, {4, 0.8f, 4}, hex(0xd8a63a));
            model.addBox(head, {-1.1f, top + 0.8f, -1.1f}, {2.2f, 4.4f, 2.2f}, [](const Face, const int x, const int y, int, int) { return y == 0 || (y == 1 && x == 0) ? hex(0xffffff) : hex(0xf0e8d8); });
            Bone& flame = model.add("reka_flame", "head", {0, top + 5.2f, 0});
            flame.turn[2] = {.amplitude = 8, .speed = 380};
            flame.turn[0] = {.amplitude = 6, .speed = 290, .phase = 60};
            model.addBox(head + 1, {-0.6f, top + 5.2f, -0.6f}, {1.2f, 2.2f, 1.2f}, [](Face, int, const int y, int, int) { return y == 0 ? hex(0xfff6b0) : hex(0xff9a1f); });
            return done(std::move(model));
        }
        Model tvAntenna() {
            Model model = hat();
            model.addBox(head, {-1.4f, top, -1}, {2.8f, 1.2f, 2}, hex(0x3a3746));
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 1.6f : -2, top + 0.7f, -0.2f}, {0.4f, 7, 0.4f}, hex(0xc8ccd6), {0, 0, side * 28});
            return done(std::move(model));
        }
        Model bow() {
            Model model = hat();
            const Rgba pink = hex(0xff5a9a);
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 3.4f : -0.6f, top - 0.6f, -4}, {3.2f, 3.4f, 1.4f}, grained(pink), {0, 0, side * 12});
            model.addBox(head, {2.2f, top + 0.2f, -4.3f}, {1.6f, 1.8f, 1.9f}, shade(pink, 0.8f));
            return done(std::move(model));
        }
        Model pancakes() {
            Model model = hat();
            for (int i = 0; i < 4; i++) addDisc(model, head, top + 1.2f * static_cast<float>(i), 5.2f - 0.15f * static_cast<float>(i % 2), 1, [](const Face face, const int x, const int y, int, int) { return face == Up || face == Down ? shade(hex(0xd8903f), 0.95f + 0.1f * noise(x, y, 9)) : hex(0xf4d08a); });
            model.addBox(head, {-1, top + 4.6f, -1}, {2, 0.8f, 2}, hex(0xffe88a));
            model.addBox(head, {2.4f, top + 2.6f, -5.4f}, {1.6f, 2, 0.6f}, hex(0xa8581a));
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
            {"beanie", {"Beanie", "Bonnet"}, beanie},
            {"beret", {"Beret", "Béret"}, beret},
            {"cowboy", {"Cowboy", "Cow-boy"}, cowboy},
            {"straw", {"Straw Hat", "Chapeau de paille"}, straw},
            {"sombrero", {"Sombrero", "Sombrero"}, sombrero},
            {"pirate", {"Pirate", "Pirate"}, pirate},
            {"samurai", {"Samurai", "Samouraï"}, samurai},
            {"jester", {"Jester", "Bouffon"}, jester},
            {"graduation", {"Graduate", "Diplômé"}, graduation},
            {"laurel", {"Golden Laurel", "Lauriers d'or"}, laurel},
            {"flower_crown", {"Flower Crown", "Couronne de fleurs"}, flowerCrown},
            {"unicorn", {"Unicorn", "Licorne"}, unicorn},
            {"antennae", {"Alien Antennae", "Antennes d'alien"}, antennae},
            {"frog", {"Frog", "Grenouille"}, frog},
            {"duckling", {"Duck on the Head", "Canard sur la tête"}, duckling},
            {"mushroom", {"Mushroom", "Champignon"}, mushroom},
            {"cloud", {"Rain Cloud", "Nuage de pluie"}, cloud},
            {"cone", {"Traffic Cone", "Cône de chantier"}, cone},
            {"fez", {"Fez", "Fez"}, fez},
            {"bowler", {"Bowler Hat", "Chapeau melon"}, bowler},
            {"hard_hat", {"Hard Hat", "Casque de chantier"}, hardHat},
            {"bear_ears", {"Bear Ears", "Oreilles d'ours"}, bearEars},
            {"cake", {"Birthday Cake", "Gâteau d'anniversaire"}, cake},
            {"burger", {"Burger", "Burger"}, burger},
            {"gift", {"Gift", "Paquet cadeau"}, gift},
            {"tiara", {"Tiara", "Diadème"}, tiara},
            {"plant", {"Sprout", "Petite pousse"}, plant},
            {"police", {"Police", "Police"}, policeCap},
            {"candle", {"Candle", "Bougie"}, candle},
            {"tv_antenna", {"TV Antenna", "Antenne télé"}, tvAntenna},
            {"bow", {"Pink Bow", "Nœud rose"}, bow},
            {"pancakes", {"Pancakes", "Pancakes"}, pancakes},
        };
        return list;
    }
}
