#include "Worn.hpp"

#include <string>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr Vec3 place{14, 28, 5}; // Next to the left shoulder

        /// Floats next to the player. The coordinates of the parts start from its middle.
        struct Pet {
            Model model;

            explicit Pet(const float bob = 1.2f, const float speed = 110) {
                Bone& bone = model.add("reka_pet", "", place);
                bone.move[1] = {.amplitude = bob, .speed = speed};
                bone.move[0] = {.amplitude = 0.7f, .speed = speed * 0.5f, .phase = 40};
                bone.turn[1] = {.amplitude = 10, .speed = speed * 0.4f};
            }
            Bone& part(const std::string& name, const Vec3 pivot, const Vec3 rotation = {}) { return model.add("reka_" + name, "reka_pet", place + pivot, rotation); }
            void box(const Vec3 origin, const Vec3 size, const Rgba color) { model.addBox(model.bones.size() - 1, place + origin, size, color); }
            void box(const Vec3 origin, const Vec3 size, const Model::BoxPainter& paint) { model.addBox(model.bones.size() - 1, place + origin, size, paint); }

            Model done() {
                model.finish();
                return std::move(model);
            }
        };

        /// A box with a picture on its front.
        Model::BoxPainter faced(const Rgba color, const std::vector<std::string>& rows, const std::vector<std::pair<char, Rgba>>& palette) {
            return [color, picture = Image::fromText(rows, palette)](const Face face, const int x, const int y, int, const int height) {
                if (face == North && picture.get(x, y).a > 0) return picture.get(x, y);
                const float light = face == Up ? 1.08f : face == Down ? 0.8f : 1.04f - 0.16f * static_cast<float>(y) / static_cast<float>(height);
                return shade(color, light + (noise(x, y, static_cast<int>(face)) - 0.5f) * 0.06f);
            };
        }

        const Rgba black = hex(0x17151d), white = hex(0xffffff);

        void addWings(Pet& pet, const Image& picture, const Vec3 pivot, const float pixelSize, const float amplitude, const float speed) {
            for (const float side : {1.f, -1.f}) {
                Bone& bone = pet.part(side > 0 ? "left" : "right", {side * pivot.x, pivot.y, pivot.z}, {0, -side * 15, 0});
                bone.turn[2] = {.amplitude = side * amplitude, .speed = speed};
                const float width = static_cast<float>(picture.width) * pixelSize;
                pet.model.addPicture(pet.model.bones.size() - 1, side > 0 ? picture : picture.mirrored(),
                                     place + Vec3{side > 0 ? pivot.x : -pivot.x - width, pivot.y + static_cast<float>(picture.height) * pixelSize * 0.6f, pivot.z}, pixelSize, 0.4f);
            }
        }

        Model dragon() {
            Pet pet(1.6f, 140);
            const Rgba scales = hex(0x8a3dff), belly = hex(0xe3c9ff);
            pet.box({-2, -2.5f, -1.5f}, {4, 4, 5}, [&](const Face face, const int x, const int y, int, int) { return face == Down || (face == North && x > 0 && x < 3) ? belly : shade(scales, 0.93f + 0.12f * noise(x, y, 4)); });
            pet.box({-2.5f, 0.5f, -5}, {5, 4, 4}, faced(scales, {".....", "wk.kw", ".....", ".ppp."}, {{'w', white}, {'k', black}, {'p', belly}}));
            pet.box({-1.5f, 0.6f, -6.6f}, {3, 1.8f, 1.8f}, shade(scales, 0.86f));
            for (const float side : {1.f, -1.f}) {
                pet.box({side * 1.6f - 0.5f, 4.4f, -3}, {1, 2, 1}, belly);
                pet.box({side * 1.4f - 0.6f, -3.6f, -0.6f}, {1.2f, 1.4f, 1.2f}, shade(scales, 0.8f));
            }
            pet.box({-1, -1.8f, 3.4f}, {2, 2, 3}, scales);
            pet.box({-0.6f, -1.4f, 6.2f}, {1.2f, 1.2f, 2.6f}, belly);
            addWings(pet, Image::fromText({"...aaaa", "..abbba", ".abbbba", "abbbba.", "abbab..", "aba.a..", "aa....."}, {{'a', hex(0x4d1a9e)}, {'b', hex(0xc48aff)}}), {1.8f, 1, 1}, 0.9f, 32, 380);
            return pet.done();
        }

        Model ghost() {
            Pet pet(2, 90);
            pet.model.glows = true;
            const auto paint = faced(hex(0xe4ebff), {"......", ".kk.kk", ".kk.kk", "......", "p.oo.p", "......"}, {{'k', hex(0x272447)}, {'o', hex(0x5c5590)}, {'p', hex(0xffb6cf)}});
            pet.box({-3, -2, -3}, {6, 6, 6}, paint);
            for (int i = 0; i < 9; i += 2) pet.box({-3 + 2.f * static_cast<float>(i % 3), -3.4f, -3 + 2.f * static_cast<float>(i / 3)}, {2, 1.6f, 2}, hex(0xc9d4fb));
            for (const float side : {1.f, -1.f}) pet.box({side * 3.4f - 0.6f, -0.6f, -1.4f}, {1.2f, 2.2f, 1.6f}, hex(0xd8e1ff));
            return pet.done();
        }

        Model slime() {
            Pet pet(2.2f, 190);
            pet.box({-3, -3, -3}, {6, 5.4f, 6}, faced(hex(0x7ddc5c), {"......", ".kk.kk", ".kw.kw", "......", "..kk.."}, {{'k', hex(0x1f3d16)}, {'w', white}}));
            pet.box({-1, 2.4f, -1}, {2, 1, 2}, hex(0xffe04a));
            pet.box({-1, 3.2f, -1}, {0.7f, 1, 0.7f}, hex(0xffe04a));
            pet.box({0.3f, 3.2f, 0.3f}, {0.7f, 1, 0.7f}, hex(0xffe04a));
            return pet.done();
        }

        Model robot() {
            Pet pet(1, 130);
            const Rgba metal = hex(0xb8bfcc), dark = hex(0x4c5364), light = hex(0x35f0ff);
            pet.box({-3, -0.5f, -2.5f}, {6, 5, 5}, faced(metal, {"......", "dddddd", "dcddcd", "dddddd", "......"}, {{'d', hex(0x14161f)}, {'c', light}}));
            pet.box({-2, -3.5f, -1.5f}, {4, 3, 3}, faced(dark, {"....", ".cc.", "...."}, {{'c', light}}));
            pet.box({-0.3f, 4.5f, -0.3f}, {0.6f, 1.8f, 0.6f}, dark);
            pet.box({-0.8f, 6.2f, -0.8f}, {1.6f, 1.4f, 1.6f}, hex(0xff5c5c));
            for (const float side : {1.f, -1.f}) {
                Bone& arm = pet.part(side > 0 ? "left_arm" : "right_arm", {side * 2.6f, -1, 0});
                arm.turn[0] = {.amplitude = 30, .speed = 200, .phase = side * 90};
                pet.box({side * 2.6f - 0.6f, -3.6f, -0.6f}, {1.2f, 2.8f, 1.2f}, metal);
            }
            Bone& flame = pet.part("flame", {0, -4, 0});
            flame.move[1] = {.amplitude = 0.4f, .speed = 700};
            pet.box({-1, -5.4f, -1}, {2, 2, 2}, light);
            return pet.done();
        }

        Model bee() {
            Pet pet(1.6f, 210);
            pet.box({-2, -2, -3}, {4, 4, 6}, [&](const Face face, const int x, const int y, int, int) {
                if (face == North) return y == 1 && (x == 0 || x == 3) ? black : hex(0xffc93a);
                const int along = face == East ? 5 - x : face == West ? x : face == South ? 5 : face == Up ? 5 - y : y;
                return along % 3 == 2 ? hex(0x3a2412) : hex(0xffc93a);
            });
            pet.box({-0.3f, -0.4f, 3}, {0.6f, 0.6f, 1.2f}, black);
            for (const float side : {1.f, -1.f}) pet.box({side - 0.2f, 1.8f, -3.8f}, {0.4f, 1.4f, 1}, black);
            addWings(pet, Image::fromText({".aaa.", "aabba", "abbba", "aaaa."}, {{'a', hex(0xbfe6ff)}, {'b', hex(0xf2fbff)}}), {0.8f, 1.8f, 0}, 0.9f, 38, 1400);
            return pet.done();
        }

        Model duck() {
            Pet pet(1, 100);
            const Rgba yellow = hex(0xffd84a), orange = hex(0xff8a1f);
            pet.box({-2.5f, -3, -2.5f}, {5, 3.4f, 6}, yellow);
            pet.box({-1, -1.4f, 3.2f}, {2, 1.6f, 1.6f}, shade(yellow, 0.9f));
            pet.box({-2, 0.2f, -3.6f}, {4, 4, 4}, faced(yellow, {"....", "k..k", "....", "...."}, {{'k', black}}));
            pet.box({-1.3f, 0.8f, -5.2f}, {2.6f, 1, 1.8f}, orange);
            addWings(pet, Image::fromText({"aaa", "aba", ".aa"}, {{'a', hex(0xf4b625)}, {'b', yellow}}), {2.5f, -1.2f, 0.4f}, 1, 22, 260);
            return pet.done();
        }

        Model cat() {
            Pet pet(1, 90);
            const Rgba fur = hex(0x2b2833), light = hex(0xffffff);
            pet.box({-2, -3, -2}, {4, 3.4f, 6}, [&](const Face face, const int x, const int y, int, const int height) { return y == height - 1 && face != Up ? light : shade(fur, 0.95f + 0.14f * noise(x, y, 3)); });
            pet.box({-2.5f, -0.4f, -5}, {5, 4, 4}, faced(fur, {".....", "gk.kg", "..p..", ".www."}, {{'g', hex(0xb9ff5c)}, {'k', black}, {'p', hex(0xff9ec2)}, {'w', light}}));
            for (const float side : {1.f, -1.f}) pet.box({side * 1.7f - 0.7f, 3.6f, -3.6f}, {1.4f, 1.4f, 0.8f}, fur);
            Bone& tail = pet.part("tail", {0, -0.6f, 4});
            tail.turn[1] = {.amplitude = 25, .speed = 150};
            tail.turn[0] = {.base = -25, .amplitude = 8, .speed = 110};
            pet.box({-0.5f, -1.1f, 3.6f}, {1, 1, 4.6f}, fur);
            pet.box({-0.5f, -1.1f, 8.2f}, {1, 1, 1.2f}, light);
            return pet.done();
        }

        Model saucer() {
            Pet pet(1.4f, 120);
            const auto lights = [](const Face face, const int x, const int y, int, int) {
                if (face == Up || face == Down) return shade(hex(0x8d95a6), 0.95f + 0.1f * noise(x, y, 2));
                return x % 3 == 1 ? hue(static_cast<float>(x + face) * 0.13f, 0.7f, 1) : hex(0x6c7486);
            };
            pet.box({-1.8f, 0.8f, -1.8f}, {3.6f, 2.6f, 3.6f}, faced(hex(0x8ff3d8), {"....", ".kk.", "...."}, {{'k', hex(0x1d7a5c)}}));
            Bone& disc = pet.part("disc", {0, 0, 0});
            disc.turn[1] = {.rate = 120, .period = 3};
            pet.box({-4.6f, -0.6f, -2.8f}, {9.2f, 1.4f, 5.6f}, lights);
            pet.box({-2.8f, -0.6f, -4.6f}, {5.6f, 1.4f, 9.2f}, lights);
            pet.box({-2.2f, -1.6f, -2.2f}, {4.4f, 1, 4.4f}, hex(0x565d6e));
            return pet.done();
        }

        Model fish() {
            Pet pet(1.2f, 100);
            const Rgba orange = hex(0xff7a1f);
            pet.box({-1.2f, -2, -3.4f}, {2.4f, 4, 6}, [&](const Face face, const int x, const int y, int, int) {
                const int along = face == East ? 5 - x : face == West ? x : face == South ? 5 : face == North ? 0 : 3;
                if ((face == East || face == West) && along == 0 && y == 1) return black;
                return along == 1 || along == 4 ? white : shade(orange, 0.95f + 0.1f * noise(x, y, 5));
            });
            Bone& tail = pet.part("tail", {0, 0, 2.6f});
            tail.turn[1] = {.amplitude = 28, .speed = 260};
            pet.box({-0.3f, -1.8f, 2.6f}, {0.6f, 3.6f, 2.4f}, orange);
            pet.box({-0.3f, 2, -1.4f}, {0.6f, 1.4f, 2.8f}, orange);
            return pet.done();
        }

        Model moon() {
            Pet pet(1.2f, 70);
            pet.model.glows = true;
            Bone& bone = pet.part("moon", {0, 0, 0}, {0, 0, 14});
            bone.turn[1] = {.rate = 24, .period = 15};
            const auto paint = [](const Face face, const int x, const int y, int, int) { return smoothNoise(static_cast<float>(x) * 0.7f, static_cast<float>(y) * 0.7f, static_cast<int>(face) + 3) > 0.6f ? hex(0xd9c98c) : hex(0xfff2c0); };
            for (const Vec3 trim : {Vec3{1, 1, 0}, Vec3{1, 0, 1}, Vec3{0, 1, 1}}) pet.box({trim.x - 3.4f, trim.y - 3.4f, trim.z - 3.4f}, {6.8f - 2 * trim.x, 6.8f - 2 * trim.y, 6.8f - 2 * trim.z}, paint);
            return pet.done();
        }

        void addEars(Pet& pet, const Vec3 at, const Vec3 size, const Rgba color) {
            for (const float side : {1.f, -1.f}) pet.box({side * at.x - size.x / 2, at.y, at.z}, size, color);
        }

        Model fox() {
            Pet pet(1, 100);
            const Rgba fur = hex(0xe8772e), light = hex(0xfff1de);
            pet.box({-2, -3, -2}, {4, 3.4f, 6}, [&](const Face face, const int x, const int y, int, const int height) { return face != Up && y == height - 1 ? light : shade(fur, 0.95f + 0.1f * noise(x, y, 3)); });
            pet.box({-2.6f, -0.4f, -5}, {5.2f, 4, 4}, faced(fur, {"......", ".k..k.", "llffll", ".llll."}, {{'k', black}, {'l', light}, {'f', fur}}));
            pet.box({-1, -0.2f, -6.4f}, {2, 1.4f, 1.6f}, [&](const Face face, const int x, const int y, int, int) { return face == North && y == 0 ? black : shade(light, 0.98f + 0.02f * static_cast<float>(x)); });
            addEars(pet, {1.8f, 3.6f, -3.6f}, {1.4f, 1.8f, 0.8f}, shade(fur, 0.8f));
            Bone& tail = pet.part("tail", {0, -1, 4});
            tail.turn[1] = {.amplitude = 24, .speed = 140};
            tail.turn[0] = {.base = -20, .amplitude = 6, .speed = 100};
            pet.box({-1.2f, -2.2f, 3.6f}, {2.4f, 2.4f, 4.4f}, fur);
            pet.box({-0.9f, -1.9f, 8}, {1.8f, 1.8f, 1.8f}, white);
            return pet.done();
        }
        Model panda() {
            Pet pet(0.9f, 80);
            pet.box({-2.6f, -3.4f, -2}, {5.2f, 4, 5}, [&](const Face, const int x, const int y, int, int) { return y < 2 ? shade(black, 1.2f) : shade(white, 0.95f + 0.05f * noise(x, y, 2)); });
            pet.box({-3, 0.2f, -4.4f}, {6, 4.6f, 5}, faced(hex(0xf6f4f2), {"......", "kk..kk", "kwkkwk", "..kk..", "......"}, {{'k', black}, {'w', white}}));
            addEars(pet, {2.4f, 4.4f, -2.6f}, {1.8f, 1.6f, 1}, black);
            for (const float side : {1.f, -1.f}) {
                pet.box({side * 1.7f - 0.8f, -4.4f, -1.8f}, {1.6f, 1.6f, 1.8f}, black);
                Bone& arm = pet.part(side > 0 ? "left_arm" : "right_arm", {side * 2.7f, -0.6f, -1});
                arm.turn[0] = {.base = -40, .amplitude = 12, .speed = 160, .phase = side * 60};
                pet.box({side * 2.9f - 0.7f, -3, -1.7f}, {1.4f, 2.8f, 1.4f}, black);
            }
            return pet.done();
        }
        Model penguin() {
            Pet pet(1, 110);
            const Rgba navy = hex(0x2a3350), orange = hex(0xff9a2e);
            pet.box({-2.4f, -3.4f, -2}, {4.8f, 7.4f, 4.2f}, faced(navy, {".....", "kwwwk", "wwwww", ".www.", ".www.", ".www.", ".www.", ".www."}, {{'k', black}, {'w', white}}));
            pet.box({-0.9f, 1, -3.2f}, {1.8f, 1, 1.4f}, orange);
            for (const float side : {1.f, -1.f}) {
                pet.box({side * 1.2f - 0.9f, -4.1f, -2.8f}, {1.8f, 0.8f, 2.6f}, orange);
                Bone& wing = pet.part(side > 0 ? "left" : "right", {side * 2.4f, 1.4f, 0}, {0, 0, side * 10});
                wing.turn[2] = {.amplitude = side * 14, .speed = 260};
                pet.box({side * 2.8f - 0.4f, -2.4f, -1.1f}, {0.8f, 4, 2.4f}, shade(navy, 0.8f));
            }
            return pet.done();
        }
        Model parrot() {
            Pet pet(1.4f, 160);
            const Rgba red = hex(0xe03030);
            pet.box({-1.7f, -2.6f, -1.4f}, {3.4f, 4.4f, 3.4f}, red);
            pet.box({-1.6f, 1.6f, -2}, {3.2f, 3, 3.2f}, faced(red, {"....", "kwwk", "...."}, {{'k', black}, {'w', white}}));
            pet.box({-0.6f, 2, -3.2f}, {1.2f, 1.6f, 1.4f}, hex(0x2a2730));
            pet.box({-0.9f, -4.8f, 1.6f}, {1.8f, 3.4f, 0.8f}, [](const Face, const int x, int, int, int) { return x ? hex(0x2f74ff) : hex(0xffd23c); });
            addWings(pet, Image::fromText({"rrryyb", "ryyybb", ".yybb.", "..bb.."}, {{'r', red}, {'y', hex(0xffd23c)}, {'b', hex(0x2f74ff)}}), {1.7f, 0.6f, 0.4f}, 0.9f, 34, 520);
            return pet.done();
        }
        Model owl() {
            Pet pet(1, 90);
            const Rgba brown = hex(0x8a6038), light = hex(0xe8d2a8);
            pet.box({-2.4f, -3.4f, -2}, {4.8f, 7, 4.2f}, faced(brown, {"b...b", "lllll", "ykoyk", "llol.", ".l.l.", "l.l.l", ".l.l."}, {{'b', hex(0x54331a)}, {'l', light}, {'y', hex(0xffd23c)}, {'k', black}, {'o', hex(0xff9a2e)}}));
            addEars(pet, {1.8f, 3.4f, -1.6f}, {1, 1.4f, 0.8f}, hex(0x54331a));
            addWings(pet, Image::fromText({"aaaa", "abab", ".baa", "..a."}, {{'a', hex(0x6a4526)}, {'b', light}}), {2.4f, 0.4f, 0.2f}, 1, 24, 330);
            return pet.done();
        }
        Model axolotl() {
            Pet pet(1.3f, 95);
            const Rgba pink = hex(0xffa8c8), dark = hex(0xe85a94);
            pet.box({-1.8f, -1.6f, -1}, {3.6f, 2.6f, 5.4f}, pink);
            pet.box({-2.8f, -1.8f, -5}, {5.6f, 3.6f, 4}, faced(pink, {"......", "k....k", "pkkkkp", "......"}, {{'k', black}, {'p', dark}}));
            for (const float side : {1.f, -1.f})
                for (int i = 0; i < 3; i++) {
                    Bone& gill = pet.part((side > 0 ? "left_gill" : "right_gill") + std::to_string(i), {side * 2.8f, 0.8f, -2}, {0, 0, side * (62 - 34 * static_cast<float>(i))});
                    gill.turn[2] = {.amplitude = 7, .speed = 150, .phase = 40.f * static_cast<float>(i)};
                    pet.box({side * 2.8f - 0.4f, 0.8f, -2.3f}, {0.8f, 2.8f, 0.6f}, dark);
                }
            Bone& tail = pet.part("tail", {0, -0.2f, 4});
            tail.turn[1] = {.amplitude = 22, .speed = 150};
            pet.box({-0.3f, -1.6f, 4}, {0.6f, 3.4f, 4}, dark);
            return pet.done();
        }
        Model dino() {
            Pet pet(1, 120);
            const Rgba green = hex(0x5cb84a), belly = hex(0xd8f0a8);
            pet.box({-2, -3, -1.6f}, {4, 4.4f, 4.4f}, faced(green, {".bb.", ".bb.", ".bb.", ".bb.", ".bb."}, {{'b', belly}}));
            pet.box({-2.2f, 1, -4.6f}, {4.4f, 3.8f, 5}, [&, face = Image::fromText({"....", "k..k", "....", "wwww"}, {{'k', black}, {'w', white}})](const Face side, const int x, const int y, int, int) {
                const Rgba drawn = side == North ? face.get(x, y) : Rgba{};
                return drawn.a > 0 ? drawn : shade(green, 0.95f + 0.1f * noise(x, y, 4));
            });
            for (int i = 0; i < 3; i++) pet.box({-0.4f, 1 + 1.9f * static_cast<float>(2 - i), i == 2 ? 2.4f : 0.2f}, {0.8f, 1.6f, 1.2f}, hex(0xff9a2e));
            for (const float side : {1.f, -1.f}) {
                pet.box({side * 1.3f - 0.8f, -4.4f, -0.8f}, {1.6f, 1.8f, 2.4f}, shade(green, 0.8f));
                pet.box({side * 1.6f - 0.4f, -0.6f, -2.8f}, {0.8f, 0.8f, 1.6f}, shade(green, 0.85f));
            }
            Bone& tail = pet.part("tail", {0, -1.6f, 2.6f});
            tail.turn[1] = {.amplitude = 18, .speed = 170};
            pet.box({-1.1f, -2.8f, 2.6f}, {2.2f, 2.2f, 2.4f}, green);
            pet.box({-0.6f, -2.6f, 5}, {1.2f, 1.2f, 2.4f}, shade(green, 0.9f));
            return pet.done();
        }
        Model jellyfish() {
            Pet pet(2, 80);
            pet.model.glows = true;
            const auto bell = [](const Face, const int x, const int y, int, int) { return (x + y) % 4 == 0 ? hex(0xffffff) : gradient({hex(0xe8b8ff), hex(0xb86aff)}, static_cast<float>(y) / 4); };
            pet.box({-2.8f, 0, -2.8f}, {5.6f, 2.6f, 5.6f}, bell);
            pet.box({-2, 2.6f, -2}, {4, 1.4f, 4}, bell);
            for (int i = 0; i < 6; i++) {
                const float x = -1.9f + 1.9f * static_cast<float>(i % 3), z = i < 3 ? -1.4f : 1.4f;
                Bone& arm = pet.part("arm" + std::to_string(i), {x, 0, z});
                arm.turn[0] = {.amplitude = 14, .speed = 130, .phase = 60.f * static_cast<float>(i)};
                arm.turn[2] = {.amplitude = 9, .speed = 100, .phase = 45.f * static_cast<float>(i)};
                pet.box({x - 0.3f, -5 - static_cast<float>(i % 2), z - 0.3f}, {0.6f, 5 + static_cast<float>(i % 2), 0.6f}, i % 2 ? hex(0xffb8f0) : hex(0x9fd8ff));
            }
            return pet.done();
        }
        Model shark() {
            Pet pet(1.2f, 100);
            const Rgba grey = hex(0x6a8098);
            pet.box({-1.7f, -1.8f, -4}, {3.4f, 3.6f, 7}, [&](const Face face, const int x, const int y, const int w, const int h) {
                if (face == North) return y == 1 && (x == 0 || x == w - 1) ? black : y == 2 ? white : grey;
                return face == Down || (face != Up && y == h - 1) ? hex(0xe6edf4) : (face == East || face == West) && y == 1 && (face == East ? w - 1 - x : x) == 2 ? hex(0x4a5a6e) : grey;
            });
            pet.box({-0.4f, 1.6f, -1.4f}, {0.8f, 2.2f, 2}, shade(grey, 0.85f));
            for (const float side : {1.f, -1.f}) pet.box({side > 0 ? 1.6f : -3.8f, -1.2f, -1.4f}, {2.2f, 0.6f, 1.6f}, shade(grey, 0.85f));
            Bone& tail = pet.part("tail", {0, 0, 3});
            tail.turn[1] = {.amplitude = 26, .speed = 220};
            pet.box({-0.8f, -0.9f, 3}, {1.6f, 1.8f, 2}, grey);
            pet.box({-0.3f, -1.8f, 4.8f}, {0.6f, 4.4f, 1.6f}, shade(grey, 0.85f));
            return pet.done();
        }
        Model snowman() {
            Pet pet(0.9f, 90);
            const Rgba snow = hex(0xf4f8ff);
            pet.box({-2.6f, -4.4f, -2.6f}, {5.2f, 4.2f, 5.2f}, faced(snow, {"......", "..k...", "......", "..k..."}, {{'k', black}}));
            pet.box({-2, 0.4f, -2}, {4, 3.6f, 4}, faced(snow, {"....", "k..k", "....", ".kk."}, {{'k', black}}));
            pet.box({-0.3f, 1.8f, -3.8f}, {0.6f, 0.6f, 2}, hex(0xff8a1f));
            pet.box({-2.4f, -0.4f, -2.4f}, {4.8f, 1, 4.8f}, [](const Face, const int x, int, int, int) { return x % 2 ? hex(0xd3202f) : hex(0xf2f2f4); });
            pet.box({-2.4f, 4, -2.4f}, {4.8f, 0.6f, 4.8f}, black);
            pet.box({-1.5f, 4.6f, -1.5f}, {3, 2.4f, 3}, [](const Face face, int, const int y, int, int) { return face != Up && y == 2 ? hex(0xd3202f) : hex(0x24222a); });
            for (const float side : {1.f, -1.f}) pet.box({side > 0 ? 2.4f : -5.2f, -1.8f, -0.2f}, {2.8f, 0.5f, 0.5f}, hex(0x5a3a1e));
            return pet.done();
        }
        Model spellbook() {
            Pet pet(1.6f, 100);
            const Rgba leather = hex(0x6a2bb0), paper = hex(0xf6ecd0);
            for (const float side : {1.f, -1.f}) {
                Bone& half = pet.part(side > 0 ? "left" : "right", {0, 0, 0}, {-20, -side * 24, 0});
                half.turn[1] = {.amplitude = side * 9, .speed = 120};
                pet.box({side > 0 ? 0.f : -4.4f, -3, 0}, {4.4f, 6, 0.6f}, [&](const Face, const int x, const int y, const int w, const int h) { return (x == 0 || x == w - 1) && (y == 0 || y == h - 1) ? hex(0xffd23c) : leather; });
                pet.box({side > 0 ? 0.f : -4, -2.6f, -0.8f}, {4, 5.2f, 0.9f}, [&](const Face face, const int x, const int y, int, int) { return face == North && y % 2 && x > 0 && x < 4 && noise(x, y, side > 0 ? 3 : 8) > 0.25f ? hex(0x9a7ac0) : paper; });
            }
            for (int i = 0; i < 4; i++) {
                Bone& spark = pet.part("spark" + std::to_string(i), {0, 0, 0});
                spark.turn[1] = {.rate = 90, .period = 4};
                spark.move[1] = {.base = 3, .amplitude = 1.6f, .speed = 160, .phase = 90.f * static_cast<float>(i)};
                const float x = i % 2 ? 3.6f : -3.6f, z = i < 2 ? 2.6f : -2.6f;
                pet.box({x - 0.4f, 0, z - 0.4f}, {0.8f, 0.8f, 0.8f}, i % 2 ? hex(0xffd23c) : hex(0xc98aff));
            }
            return pet.done();
        }
        Model lantern() {
            Pet pet(1.2f, 85);
            pet.model.glows = true;
            const Rgba iron = hex(0x3a3444);
            pet.box({-2, -2.6f, -2}, {4, 4.4f, 4}, [&](const Face face, const int x, const int y, const int w, const int h) { return face == Up || face == Down || x == 0 || x == w - 1 || y == h - 1 ? iron : y == 2 && x == 1 ? hex(0xffffff) : hex(0xffc84a); });
            pet.box({-2.6f, 1.8f, -2.6f}, {5.2f, 0.8f, 5.2f}, iron);
            pet.box({-1.4f, 2.6f, -1.4f}, {2.8f, 1, 2.8f}, iron);
            pet.box({-0.3f, 3.6f, -0.3f}, {0.6f, 1.4f, 0.6f}, iron);
            pet.box({-2.6f, -3.4f, -2.6f}, {5.2f, 0.8f, 5.2f}, iron);
            return pet.done();
        }
        Model sprout() {
            Pet pet(1.8f, 170);
            pet.box({-1.8f, -3.4f, -1.8f}, {3.6f, 4, 3.6f}, faced(hex(0xf6e8cc), {"....", "k..k", "p..p", "...."}, {{'k', black}, {'p', hex(0xffa0b8)}}));
            const auto cap = [](const Face face, const int x, const int y, int, int) { return face == Down ? hex(0xe8d4a8) : noise(x / 2, y / 2, 9 + static_cast<int>(face)) > 0.62f ? hex(0xffffff) : hex(0xe0303a); };
            pet.box({-3.6f, 0.4f, -3.6f}, {7.2f, 2.4f, 7.2f}, cap);
            pet.box({-2.6f, 2.8f, -2.6f}, {5.2f, 1.4f, 5.2f}, cap);
            for (const float side : {1.f, -1.f}) pet.box({side * 1 - 0.6f, -4.2f, -1}, {1.2f, 0.9f, 1.8f}, hex(0xe8d4a8));
            return pet.done();
        }
        /// Round animals that only change by their colors and by their face.
        Pet animal(const Rgba color, const std::vector<std::string>& face, const std::vector<std::pair<char, Rgba>>& palette, const Rgba feet) {
            Pet pet(1, 105);
            pet.box({-2.3f, -3.2f, -1.6f}, {4.6f, 3.8f, 5.2f}, faced(color, {"."}, {}));
            for (const float side : {1.f, -1.f}) for (const float z : {-1.2f, 1.8f}) pet.box({side * 1.4f - 0.7f, -4.6f, z}, {1.4f, 1.6f, 1.4f}, feet);
            pet.box({-2.7f, -0.4f, -4.4f}, {5.4f, 4.8f, 4.6f}, faced(color, face, palette));
            return pet;
        }
        Model pig() {
            Pet pet = animal(hex(0xf5a3b0), {".....", "kw.wk", "..n..", ".nnn.", "....."}, {{'k', black}, {'w', white}, {'n', hex(0xe07a90)}}, hex(0xe07a90));
            pet.box({-1.3f, 0.6f, -5.2f}, {2.6f, 1.8f, 0.9f}, faced(hex(0xe88a9c), {"k.k"}, {{'k', hex(0x8f3a4c)}}));
            return pet.done();
        }
        Model cow() {
            Pet pet = animal(hex(0x4a3428), {"..w..", "kwwwk", "..w..", "ppppp", "pnpnp"}, {{'k', black}, {'w', white}, {'p', hex(0xf0c0b0)}, {'n', hex(0x9a5a4c)}}, hex(0x35241b));
            for (const float side : {1.f, -1.f}) pet.box({side * 2.6f - 0.5f, 3.6f, -2.6f}, {1, 1.8f, 1}, hex(0xe8e0d0));
            return pet.done();
        }
        Model chick() {
            Pet pet(1.4f, 160);
            const Rgba yellow = hex(0xffdc4a);
            pet.box({-2.4f, -2.6f, -2.2f}, {4.8f, 5, 4.8f}, faced(yellow, {".....", "k...k", ".....", ".....", "....."}, {{'k', black}}));
            pet.box({-0.8f, -0.6f, -3.4f}, {1.6f, 1, 1.4f}, hex(0xff9a2e));
            for (const float side : {1.f, -1.f}) {
                Bone& wing = pet.part(side > 0 ? "left_wing" : "right_wing", {side * 2.4f, 0.4f, 0});
                wing.turn[2] = {.base = side * 14, .amplitude = side * 14, .speed = 420};
                pet.box({side > 0 ? 2.4f : -3.2f, -1.6f, -1.2f}, {0.8f, 2.2f, 2.4f}, shade(yellow, 0.88f));
                pet.box({side * 1.1f - 0.4f, -3.6f, -0.6f}, {0.8f, 1, 0.8f}, hex(0xff9a2e));
            }
            return pet.done();
        }
        Model bunny() {
            Pet pet = animal(hex(0xf4f0ee), {".....", "k...k", "..p..", ".....", "....."}, {{'k', hex(0xc03a5a)}, {'p', hex(0xff9ab8)}}, hex(0xe4dcd8));
            for (const float side : {1.f, -1.f}) {
                Bone& ear = pet.part(side > 0 ? "left_ear" : "right_ear", {side * 1.3f, 4.4f, -2});
                ear.turn[2] = {.base = -side * 6, .amplitude = 6, .speed = 120, .phase = side * 40};
                pet.box({side * 1.3f - 0.7f, 4.2f, -2.4f}, {1.4f, 4.4f, 0.9f}, [](const Face face, const int x, const int y, int, int) { return face == North && y > 0 && x == 0 ? hex(0xffb8cc) : hex(0xf4f0ee); });
            }
            return pet.done();
        }
        Model bear() {
            Pet pet = animal(hex(0x7a4e2c), {".....", "k...k", ".ccc.", ".ckc.", ".ccc."}, {{'k', black}, {'c', hex(0xd8b088)}}, hex(0x5f3b20));
            addEars(pet, {1.9f, 4.2f, -2.6f}, {1.7f, 1.5f, 1}, hex(0x5f3b20));
            return pet.done();
        }
        Model pumpkin() {
            Pet pet(1.4f, 90);
            pet.model.glows = true;
            pet.box({-3.4f, -3, -3.4f}, {6.8f, 5.8f, 6.8f}, [face = Image::fromText({".......", ".y...y.", ".yy.yy.", ".......", "y.y.y.y", ".yyyyy.", "......."}, {{'y', hex(0xffe85a)}})](const Face side, const int x, const int y, int, int) {
                const Rgba light = side == North ? face.get(x, y) : Rgba{};
                return light.a > 0 ? light : x % 2 ? hex(0xe8781a) : hex(0xff9430);
            });
            pet.box({-0.6f, 2.8f, -0.6f}, {1.2f, 1.6f, 1.2f}, hex(0x4a7a2a));
            return pet.done();
        }
        Model cactus() {
            Pet pet(0.9f, 85);
            const auto skin = [](const Face face, const int x, const int y, int, int) { return (x * 3 + y * 5) % 7 == 0 ? hex(0xe8f0c0) : shade(hex(0x4aa04a), face == Up ? 1.15f : x % 2 ? 0.9f : 1.f); };
            pet.box({-1.8f, -2, -1.8f}, {3.6f, 7, 3.6f}, [&, face = Image::fromText({"....", "....", "k..k", "....", ".kk."}, {{'k', black}})](const Face side, const int x, const int y, const int w, const int h) {
                const Rgba drawn = side == North ? face.get(x, y) : Rgba{};
                return drawn.a > 0 ? drawn : skin(side, x, y, w, h);
            });
            pet.box({1.8f, 0.4f, -0.7f}, {2, 1.4f, 1.4f}, skin);
            pet.box({2.6f, 1.6f, -0.7f}, {1.3f, 2, 1.4f}, skin);
            pet.box({-3.8f, -0.4f, -0.7f}, {2, 1.4f, 1.4f}, skin);
            pet.box({-3.8f, 0.8f, -0.7f}, {1.3f, 2, 1.4f}, skin);
            pet.box({-0.8f, 5, -0.8f}, {1.6f, 1, 1.6f}, hex(0xff6aa0));
            pet.box({-2.4f, -4.4f, -2.4f}, {4.8f, 2.6f, 4.8f}, hex(0xb8643a));
            return pet.done();
        }
        Model television() {
            Pet pet(1.1f, 95);
            pet.model.glows = true;
            pet.box({-3.6f, -2.8f, -2.2f}, {7.2f, 5.6f, 4.6f}, faced(hex(0x4a4658), {".......", ".bbbbb.", ".bkbkb.", ".bbbbb.", ".bkkkb."}, {{'b', hex(0x7fe8ff)}, {'k', hex(0x12405a)}}));
            for (const float side : {1.f, -1.f}) pet.box({side * 1.2f - 0.2f, 2.8f, 0}, {0.4f, 2.8f, 0.4f}, hex(0xc8ccd6));
            pet.box({-2.6f, -3.8f, -1.2f}, {1, 1, 2.4f}, hex(0x35323f));
            pet.box({1.6f, -3.8f, -1.2f}, {1, 1, 2.4f}, hex(0x35323f));
            return pet.done();
        }
        Model sheep() {
            Pet pet = animal(hex(0xf6f4f2), {".....", ".sss.", ".ksk.", ".sss.", "....."}, {{'k', black}, {'s', hex(0xe8c0a8)}}, hex(0x4a4244));
            pet.box({-2.9f, -3, -1.9f}, {5.8f, 4.6f, 5.8f}, [](const Face, const int x, const int y, int, int) { return shade(hex(0xf6f4f2), 0.9f + 0.14f * noise(x, y, 14)); });
            return pet.done();
        }
        Model tiger() {
            Pet pet = animal(hex(0xf0903a), {"k.k.k", "k...k", ".www.", "kwpwk", ".www."}, {{'k', black}, {'w', white}, {'p', hex(0xff8aa0)}}, hex(0xd87a28));
            addEars(pet, {1.9f, 4.2f, -2.6f}, {1.6f, 1.4f, 1}, hex(0xd87a28));
            Bone& tail = pet.part("tail", {0, 0, 3.4f});
            tail.turn[1] = {.amplitude = 22, .speed = 150};
            pet.box({-0.5f, -0.6f, 3.4f}, {1, 1, 4}, [](Face, const int x, const int y, int, int) { return (x + y) % 2 ? black : hex(0xf0903a); });
            return pet.done();
        }
        Model frogPet() {
            Pet pet(1.8f, 140);
            const Rgba green = hex(0x5ac04a);
            pet.box({-3, -2.6f, -2.6f}, {6, 3.8f, 5.2f}, faced(green, {"......", ".kkkk.", "bbbbbb", "bbbbbb"}, {{'k', hex(0x2a5a22)}, {'b', hex(0xd8f0a8)}}));
            for (const float side : {1.f, -1.f}) {
                pet.box({side * 1.9f - 0.9f, 1.2f, -2.4f}, {1.8f, 1.8f, 1.8f}, faced(green, {"ww", "wk"}, {{'k', black}, {'w', white}}));
                pet.box({side * 2.6f - 0.8f, -3.4f, -1.4f}, {1.6f, 1, 3.4f}, shade(green, 0.82f));
            }
            return pet.done();
        }
        Model star() {
            Pet pet(1.6f, 100);
            pet.model.glows = true;
            const Image picture = Image::fromText({".....a.....", "....aaa....", "....aaa....", "aaaaaaaaaaa", ".aaakakaaa.", "..aakakaa..", "..aappaaa..", ".aaaaaaaaa.", ".aaa...aaa.", "aa.......aa"}, {{'a', hex(0xffe04a)}, {'k', black}, {'p', hex(0xff8aa0)}});
            pet.model.addPicture(pet.model.bones.size() - 1, picture, place + Vec3{-3.85f, 3.5f, -0.8f}, 0.7f, 1.6f);
            return pet.done();
        }
        Model heart() {
            Pet pet(1.4f, 150);
            pet.model.glows = true;
            const Image picture = Image::fromText({".aaa.aaa.", "awwaaaaaa", "awaaaaaaa", "aakaaakaa", "aakaaakaa", ".aaakaaa.", "..aaaaa..", "...aaa...", "....a...."}, {{'a', hex(0xff4a6a)}, {'w', hex(0xffd0dc)}, {'k', black}});
            pet.model.addPicture(pet.model.bones.size() - 1, picture, place + Vec3{-3.4f, 3.4f, -0.9f}, 0.75f, 1.8f);
            return pet.done();
        }
    }

    std::span<const Item> companions() {
        static constexpr Item list[]{
            {"dragon", {"Baby Dragon", "Bébé dragon"}, dragon},
            {"cat", {"Cat", "Chat"}, cat},
            {"ghost", {"Ghost", "Fantôme"}, ghost},
            {"robot", {"Robot", "Robot"}, robot},
            {"slime", {"Royal Slime", "Slime royal"}, slime},
            {"bee", {"Bee", "Abeille"}, bee},
            {"duck", {"Duck", "Canard"}, duck},
            {"fish", {"Clownfish", "Poisson-clown"}, fish},
            {"saucer", {"Flying Saucer", "Soucoupe volante"}, saucer},
            {"moon", {"Little Moon", "Petite lune"}, moon},
            {"fox", {"Fox", "Renard"}, fox},
            {"panda", {"Panda", "Panda"}, panda},
            {"penguin", {"Penguin", "Pingouin"}, penguin},
            {"parrot", {"Parrot", "Perroquet"}, parrot},
            {"owl", {"Owl", "Hibou"}, owl},
            {"axolotl", {"Axolotl", "Axolotl"}, axolotl},
            {"dino", {"Little Dinosaur", "Petit dinosaure"}, dino},
            {"shark", {"Shark", "Requin"}, shark},
            {"jellyfish", {"Jellyfish", "Méduse"}, jellyfish},
            {"snowman", {"Snowman", "Bonhomme de neige"}, snowman},
            {"sprout", {"Little Mushroom", "Petit champignon"}, sprout},
            {"spellbook", {"Spellbook", "Grimoire"}, spellbook},
            {"lantern", {"Lantern", "Lanterne"}, lantern},
            {"pig", {"Pig", "Cochon"}, pig},
            {"cow", {"Cow", "Vache"}, cow},
            {"chick", {"Chick", "Poussin"}, chick},
            {"bunny", {"Bunny", "Lapin"}, bunny},
            {"bear", {"Bear", "Ours"}, bear},
            {"pumpkin", {"Pumpkin", "Citrouille"}, pumpkin},
            {"cactus", {"Cactus", "Cactus"}, cactus},
            {"television", {"Little TV", "Petite télé"}, television},
            {"sheep", {"Sheep", "Mouton"}, sheep},
            {"tiger", {"Tiger", "Tigre"}, tiger},
            {"frog", {"Frog", "Grenouille"}, frogPet},
            {"star", {"Little Star", "Petite étoile"}, star},
            {"heart", {"Little Heart", "Petit cœur"}, heart},
        };
        return list;
    }
}
