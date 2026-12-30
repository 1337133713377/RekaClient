#include "Worn.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        // These bones have no parent: they stay upright when the player bends.

        Model glowing() {
            Model model;
            model.glows = true;
            return model;
        }
        Model done(Model model) {
            model.finish();
            return model;
        }

        /// A picture lying on the ground, which turns around the player.
        void addGround(Model& model, const std::string& name, const Image& picture, const float pixelSize, const float height, const float speed) {
            Bone& bone = model.add(name, "", {0, height, 0});
            bone.turn[1] = {.rate = speed, .period = 360 / std::abs(speed)};
            model.add(name + "_flat", name, {0, height, 0}, {90, 0, 0});
            const float half = static_cast<float>(picture.width) * pixelSize / 2;
            model.addPicture(model.bones.size() - 1, picture, {-half, height + half, 0}, pixelSize, 0.15f);
        }

        Point onCircle(const float center, const float radius, const float angle) {
            const float radians = angle * 3.14159265f / 180;
            return {center + std::cos(radians) * radius, center + std::sin(radians) * radius};
        }

        Image magicCircle(const int points, const Rgba light, const Rgba color) {
            constexpr int size = 56;
            constexpr float middle = size / 2.f;
            Image image(size, size);
            const Painter paint = [&](const int x, const int y) { return mix(light, color, std::hypot(static_cast<float>(x) - middle, static_cast<float>(y) - middle) / middle); };
            image.ring({middle, middle}, 27, 1.2f, paint);
            image.ring({middle, middle}, 22.5f, 1.1f, paint);
            image.ring({middle, middle}, 10, 1.1f, paint);
            for (int i = 0; i < points; i++) {
                const float angle = 360.f * static_cast<float>(i) / static_cast<float>(points);
                image.line(onCircle(middle, 22, angle), onCircle(middle, 22, angle + 720.f / static_cast<float>(points)), 1.1f, paint);
                image.ellipse(onCircle(middle, 24.8f, angle + 180.f / static_cast<float>(points)), 1.3f, 1.3f, paint);
                image.line(onCircle(middle, 23.4f, angle), onCircle(middle, 26, angle), 1.6f, paint);
            }
            return image;
        }

        Model arcane() {
            Model model = glowing();
            addGround(model, "reka_circle", magicCircle(6, hex(0xf0dcff), hex(0x9a3dff)), 0.9f, 0.5f, 25);
            Image inner(32, 32);
            inner.ring({16, 16}, 15, 1.1f, [](int, int) { return hex(0xc98aff); });
            for (int i = 0; i < 8; i++) inner.line(onCircle(16, 9, 45.f * static_cast<float>(i)), onCircle(16, 14, 45.f * static_cast<float>(i)), 1.1f, hex(0xf0dcff));
            addGround(model, "reka_circle2", inner, 0.7f, 1, -40);
            return done(std::move(model));
        }
        Model holy() {
            Model model = glowing();
            addGround(model, "reka_circle", magicCircle(8, hex(0xffffff), hex(0xffc93a)), 0.9f, 0.5f, 18);
            return done(std::move(model));
        }
        Model infernal() {
            Model model = glowing();
            addGround(model, "reka_circle", magicCircle(5, hex(0xffd27a), hex(0xe01f1f)), 0.9f, 0.5f, -22);
            const Image flame = Image::fromText({"...r...", "..rr.r.", "..rorr.", ".rroorr", ".rooorr", "rrooyor", "royyyor", ".royyr."}, {{'r', hex(0xe0301a)}, {'o', hex(0xff9320)}, {'y', hex(0xfff08a)}});
            for (int i = 0; i < 10; i++) {
                const float angle = 36.f * static_cast<float>(i);
                const std::string name = "reka_flame" + std::to_string(i);
                model.add(name + "_place", "", {0, 0, 0}, {0, angle, 0});
                Bone& bone = model.add(name, name + "_place", {0, 0, -20});
                bone.move[1] = {.base = -0.4f, .amplitude = 0.9f, .speed = 260, .phase = angle * 3};
                bone.turn[2] = {.amplitude = 6, .speed = 310, .phase = angle * 5};
                model.addPicture(model.bones.size() - 1, flame, {-2.8f, 6.4f, -20}, 0.8f, 0.8f);
            }
            return done(std::move(model));
        }

        Model helix() {
            Model model = glowing();
            Bone& bone = model.add("reka_helix", "", {0, 0, 0});
            bone.turn[1] = {.rate = 100, .period = 3.6f};
            constexpr int count = 18;
            for (int strand = 0; strand < 2; strand++) {
                for (int i = 0; i < count; i++) {
                    const float share = static_cast<float>(i) / (count - 1);
                    const float angle = (share * 540 + 180.f * static_cast<float>(strand)) * 3.14159265f / 180;
                    const float size = 0.9f + 0.7f * std::sin(share * 3.14159265f);
                    const Vec3 center{std::sin(angle) * 11, 1 + share * 32, std::cos(angle) * 11};
                    model.addBox(0, {center.x - size / 2, center.y - size / 2, center.z - size / 2}, {size, size, size},
                                 strand ? mix(hex(0xff4fd8), hex(0xffd0f4), share) : mix(hex(0x2ad4ff), hex(0xd8f8ff), share));
                }
            }
            return done(std::move(model));
        }

        /// Small pictures that go up or down around the player, again and again.
        Model rain(const std::vector<Image>& pictures, const int count, const float speed, const float radius, const float pixelSize, const bool glows) {
            Model model;
            model.glows = glows;
            constexpr float range = 38;
            const float period = range / std::abs(speed);
            Bone& all = model.add("reka_rain", "", {0, 0, 0});
            all.turn[1] = {.rate = 24, .period = 15};
            for (int i = 0; i < count; i++) {
                const float angle = 137.5f * static_cast<float>(i);
                const float distance = radius * (0.72f + 0.45f * noise(i, 3, 5));
                const std::string name = "reka_drop" + std::to_string(i);
                model.add(name + "_place", "reka_rain", {0, 0, 0}, {0, std::fmod(angle, 360.f), 0});
                Bone& bone = model.add(name, name + "_place", {0, 0, -distance});
                bone.move[1] = {.base = speed > 0 ? 0 : range, .rate = speed, .period = period, .offset = period * static_cast<float>(i) / static_cast<float>(count)};
                bone.move[0] = {.amplitude = 1.6f, .speed = 90, .phase = angle};
                bone.turn[1] = {.amplitude = 60, .speed = 80, .phase = angle};
                const Image& picture = pictures[static_cast<size_t>(i) % pictures.size()];
                model.addPicture(model.bones.size() - 1, picture, {-static_cast<float>(picture.width) * pixelSize / 2, static_cast<float>(picture.height) * pixelSize / 2, -distance}, pixelSize, 0.3f);
            }
            return done(std::move(model));
        }

        Model petals() {
            const auto petal = [](const Rgba a, const Rgba b) { return Image::fromText({".aa", "aab", "ab."}, {{'a', a}, {'b', b}}); };
            return rain({petal(hex(0xffc4da), hex(0xff8fb8)), petal(hex(0xffe3ee), hex(0xffb0cc))}, 18, -9, 13, 0.7f, false);
        }
        Model snowfall() { return rain({Image::fromText({".a.", "aaa", ".a."}, {{'a', hex(0xffffff)}}), Image::fromText({"a"}, {{'a', hex(0xd8f3ff)}})}, 20, -10, 13, 0.8f, true); }
        Model embers() {
            return rain({Image::fromText({"a", "b"}, {{'a', hex(0xfff08a)}, {'b', hex(0xff7a1a)}}), Image::fromText({"ab", "b."}, {{'a', hex(0xffb52e)}, {'b', hex(0xe0401a)}})}, 22, 15, 12, 0.9f, true);
        }
        Model bubbles() {
            return rain({Image::fromText({".aaa.", "awb.a", "ab..a", "a...a", ".aaa."}, {{'a', hex(0x7fdcff)}, {'w', hex(0xffffff)}, {'b', hex(0xd8f8ff)}}),
                         Image::fromText({".a.", "a.a", ".a."}, {{'a', hex(0xa9e9ff)}})}, 16, 8, 13, 0.7f, true);
        }
        Model code() {
            std::vector<Image> glyphs;
            for (int i = 0; i < 5; i++) {
                Image glyph(3, 5);
                glyph.fill([&](const int x, const int y) { return noise(x, y, 80 + i) > 0.42f ? hex(y == 4 ? 0xe0ffe0 : 0x2bff6a) : Rgba{}; });
                glyphs.push_back(glyph);
            }
            return rain(glyphs, 24, -20, 13, 0.6f, true);
        }

        Model rings() {
            Model model = glowing();
            for (int i = 0; i < 3; i++) {
                const std::string name = "reka_ring" + std::to_string(i);
                Bone& bone = model.add(name, "", {0, 0, 0});
                bone.move[1] = {.rate = 13, .period = 34 / 13.f, .offset = 34 / 39.f * static_cast<float>(i)};
                bone.turn[1] = {.rate = 60, .period = 6};
                constexpr int count = 16;
                for (int part = 0; part < count; part++) {
                    const float angle = 360.f / count * static_cast<float>(part);
                    const float radians = angle * 3.14159265f / 180;
                    model.addBox(static_cast<size_t>(i), {std::sin(radians) * 11 - 2.3f, 0, -std::cos(radians) * 11 - 0.3f}, {4.6f, 0.6f, 0.6f}, part % 4 ? hex(0x35d0ff) : hex(0xffffff), {0, -angle, 0});
                }
            }
            return done(std::move(model));
        }

        Model storm() {
            Model model = glowing();
            const Image bolt = Image::fromText({"..a....", "..aa...", "...aa..", "....aa.", "...aa..", "..aa...", ".aaaaa.", "...aa..", "..aa...", "..a....", ".aa....", ".a....."}, {{'a', hex(0x9fe8ff)}});
            for (int i = 0; i < 5; i++) {
                const float angle = 72.f * static_cast<float>(i);
                const std::string name = "reka_bolt" + std::to_string(i);
                Bone& turning = model.add(name + "_place", "", {0, 0, 0}, {0, angle, 0});
                turning.turn[1] = {.rate = -130, .period = 360 / 130.f};
                Bone& bone = model.add(name, name + "_place", {0, 0, -12});
                bone.move[1] = {.base = 11, .amplitude = 10, .speed = 170, .phase = angle * 2};
                bone.turn[2] = {.amplitude = 25, .speed = 420, .phase = angle};
                model.addPicture(model.bones.size() - 1, i % 2 ? bolt.mirrored() : bolt, {-2.8f, 5, -12}, 0.8f, 0.5f);
            }
            return done(std::move(model));
        }

        Model fireflies() {
            Model model = glowing();
            for (int i = 0; i < 16; i++) {
                const float angle = 137.5f * static_cast<float>(i), distance = 9 + 8 * noise(i, 1, 6), height = 4 + 28 * noise(i, 2, 7);
                const std::string name = "reka_firefly" + std::to_string(i);
                model.add(name + "_place", "", {0, 0, 0}, {0, std::fmod(angle, 360.f), 0}).turn[1] = {.rate = i % 2 ? 14.f : -11.f, .period = 360 / (i % 2 ? 14.f : 11.f)};
                Bone& bone = model.add(name, name + "_place", {0, height, -distance});
                bone.move[1] = {.amplitude = 2.4f, .speed = 60 + 30 * noise(i, 3, 8), .phase = angle};
                bone.move[0] = {.amplitude = 2, .speed = 45 + 30 * noise(i, 4, 9), .phase = angle * 2};
                model.addBox(model.bones.size() - 1, {-0.45f, height - 0.45f, -distance - 0.45f}, {0.9f, 0.9f, 0.9f}, i % 3 ? hex(0xeaff6a) : hex(0xffd84a));
            }
            return done(std::move(model));
        }
        Model autumn() {
            const auto leaf = [](const Rgba a, const Rgba b) { return Image::fromText({"..a..", "aabaa", ".aba.", "..b.."}, {{'a', a}, {'b', b}}); };
            return rain({leaf(hex(0xf07a1f), hex(0xa8430f)), leaf(hex(0xe0352a), hex(0x8a1418)), leaf(hex(0xffc22e), hex(0xb8760f))}, 18, -10, 13, 0.7f, false);
        }
        Model hearts() {
            const auto heart = [](const Rgba a, const Rgba b) { return Image::fromText({"aa.aa", "abaaa", "aaaaa", ".aaa.", "..a.."}, {{'a', a}, {'b', b}}); };
            return rain({heart(hex(0xff4f7a), hex(0xffd0dc)), heart(hex(0xff8fb8), hex(0xffffff))}, 16, 10, 13, 0.7f, true);
        }
        Model stars() {
            const auto star = [](const Rgba a) { return Image::fromText({"..a..", ".aaa.", "aaaaa", ".aaa.", ".a.a."}, {{'a', a}}); };
            return rain({star(hex(0xffe88a)), Image::fromText({".a.", "aaa", ".a."}, {{'a', hex(0xffffff)}}), star(hex(0xffc93a))}, 20, -8, 14, 0.6f, true);
        }
        Model notes() {
            const auto note = [](const Rgba a) { return Image::fromText({"..aaa", "..a.a", "..a.a", ".aa.a", "aa.aa", "...aa"}, {{'a', a}}); };
            return rain({note(hex(0x57e0ff)), note(hex(0xff6ad5)), note(hex(0xffd84a)), note(hex(0x8dff6a))}, 16, 12, 13, 0.7f, true);
        }
        Model feathers() {
            const auto feather = [](const Rgba a, const Rgba b) { return Image::fromText({"..a", ".ab", ".ab", "aba", "ab.", "b.."}, {{'a', a}, {'b', b}}); };
            return rain({feather(hex(0xffffff), hex(0xcdd6ee)), feather(hex(0xf4f0ff), hex(0xb8a8e0))}, 16, -7, 13, 0.7f, false);
        }
        Model money() {
            const Image bill = Image::fromText({"ddddddddd", "dgglllggd", "dgglwlggd", "dgglllggd", "ddddddddd"}, {{'d', hex(0x2f7a45)}, {'g', hex(0x7fcf8f)}, {'l', hex(0xc4f0c8)}, {'w', hex(0x2f7a45)}});
            return rain({bill}, 16, -11, 13, 0.55f, false);
        }

        /// Wider and wider rings, each one turning a little later than the one below.
        Model tornado() {
            Model model;
            for (int i = 0; i < 9; i++) {
                const float radius = 7 + 1.5f * static_cast<float>(i), height = 1 + 4 * static_cast<float>(i);
                Bone& bone = model.add("reka_wind" + std::to_string(i), "", {0, height, 0});
                bone.turn[1] = {.rate = 320 - 22.f * static_cast<float>(i), .period = 360 / (320 - 22.f * static_cast<float>(i))};
                bone.move[0] = {.amplitude = 0.7f, .speed = 170, .phase = 50.f * static_cast<float>(i)};
                bone.move[2] = {.amplitude = 0.7f, .speed = 170, .phase = 50.f * static_cast<float>(i) + 90};
                for (int part = 0; part < 8; part++) {
                    if (part % 4 == 3) continue;
                    const float angle = 45.f * static_cast<float>(part) + 17.f * static_cast<float>(i), radians = angle * 3.14159265f / 180;
                    const float length = radius * 0.62f;
                    model.addBox(static_cast<size_t>(i), {std::sin(radians) * radius - length / 2, height, -std::cos(radians) * radius - 0.35f}, {length, 0.9f, 0.7f}, (part + i) % 3 ? hex(0xc4cfe0) : hex(0xf2f6ff), {0, -angle, 0});
                }
            }
            return done(std::move(model));
        }
        Model shields() {
            Model model = glowing();
            const Image plate = [] {
                Image border(14, 16), inside(14, 16), image(14, 16);
                border.polygon({{7, 0}, {14, 4}, {14, 12}, {7, 16}, {0, 12}, {0, 4}}, hex(0x35d0ff));
                inside.polygon({{7, 1.6f}, {12.6f, 4.8f}, {12.6f, 11.2f}, {7, 14.4f}, {1.4f, 11.2f}, {1.4f, 4.8f}}, hex(0xffffff));
                image.fill([&](const int x, const int y) { return inside.get(x, y).a == 0 ? border.get(x, y) : (x + y) % 5 == 0 ? hex(0x1a7fd0) : Rgba{}; });
                image.ellipse({7, 8}, 1.4f, 1.4f, hex(0xffffff));
                return image;
            }();
            for (int i = 0; i < 6; i++) {
                const std::string name = "reka_shield" + std::to_string(i);
                model.add(name + "_place", "", {0, 0, 0}, {0, 60.f * static_cast<float>(i), 0}).turn[1] = {.rate = 48, .period = 7.5f};
                Bone& bone = model.add(name, name + "_place", {0, 17, -14});
                bone.move[1] = {.amplitude = 1.8f, .speed = 100, .phase = 120.f * static_cast<float>(i)};
                model.addPicture(model.bones.size() - 1, plate, {-4.2f, 22, -14}, 0.6f, 0.4f);
            }
            return done(std::move(model));
        }
        Model saturn() {
            Model model = glowing();
            constexpr int size = 58;
            constexpr float middle = size / 2.f;
            Image disc(size, size);
            disc.fill([](const int x, const int y) {
                const float distance = std::hypot(static_cast<float>(x) + 0.5f - middle, static_cast<float>(y) + 0.5f - middle);
                if (distance < 15 || distance > 28.5f || (distance > 22 && distance < 23.4f)) return Rgba{};
                return shade(gradient({hex(0xfff0c4), hex(0xe0b070), hex(0xffe0a0), hex(0xb07a4a)}, (distance - 15) / 13.5f), 0.92f + 0.12f * noise(x / 3, y / 3, 12));
            });
            Bone& tilted = model.add("reka_tilted", "", {0, 14, 0}, {14, 0, 10});
            tilted.move[1] = {.amplitude = 0.8f, .speed = 70};
            Bone& turning = model.add("reka_disc", "reka_tilted", {0, 14, 0});
            turning.turn[1] = {.rate = 32, .period = 360 / 32.f};
            model.add("reka_flat", "reka_disc", {0, 14, 0}, {90, 0, 0});
            model.addPicture(model.bones.size() - 1, disc, {-middle * 0.8f, 14 + middle * 0.8f, 0}, 0.8f, 0.3f);
            return done(std::move(model));
        }
        Model rainbowRings() {
            Model model = glowing();
            for (int i = 0; i < 7; i++) {
                const float height = 3 + 4 * static_cast<float>(i);
                Bone& bone = model.add("reka_ring" + std::to_string(i), "", {0, height, 0});
                bone.turn[1] = {.rate = i % 2 ? 70.f : -70.f, .period = 360 / 70.f};
                bone.move[1] = {.amplitude = 1.2f, .speed = 120, .phase = 51.f * static_cast<float>(i)};
                for (int part = 0; part < 12; part += 2) {
                    const float angle = 30.f * static_cast<float>(part), radians = angle * 3.14159265f / 180;
                    model.addBox(static_cast<size_t>(i), {std::sin(radians) * 11.5f - 2.6f, height, -std::cos(radians) * 11.5f - 0.4f}, {5.2f, 0.8f, 0.8f}, hue(static_cast<float>(i) / 7, 0.65f, 1), {0, -angle, 0});
                }
            }
            return done(std::move(model));
        }
        Model clovers() {
            const Image clover = Image::fromText({".a.a.", "aabaa", ".bbb.", "aabaa", ".aba.", "..b.."}, {{'a', hex(0x3cc05a)}, {'b', hex(0x1f7a36)}});
            return rain({clover}, 16, -8, 13, 0.7f, false);
        }
        Model lightningStorm() {
            const Image bolt = Image::fromText({"..aa", ".aa.", "aaaa", "..aa", ".aa.", "aa.."}, {{'a', hex(0xfff08a)}});
            return rain({bolt, Image::fromText({".a", "aa", "a."}, {{'a', hex(0xffffff)}})}, 16, -24, 13, 0.8f, true);
        }
        Model diamonds() {
            const auto gem = [](const Rgba a, const Rgba b) { return Image::fromText({".aab.", "aaabb", "aaabb", ".abb.", "..b.."}, {{'a', a}, {'b', b}}); };
            return rain({gem(hex(0xb8fff8), hex(0x3fd0d8)), gem(hex(0xd0ffd8), hex(0x2fc060)), gem(hex(0xffd0dc), hex(0xe0304f))}, 16, -9, 13, 0.65f, true);
        }
        Model souls() {
            const Image soul = Image::fromText({".aaa.", "abbba", "kbkba", "abbba", "abbba", "a.a.a"}, {{'a', hex(0x5fe8f0)}, {'b', hex(0xd8ffff)}, {'k', hex(0x0a4a5a)}});
            return rain({soul}, 14, 12, 13, 0.8f, true);
        }
        Model confetti() {
            std::vector<Image> pieces;
            for (const uint32_t color : {0xff4a5a, 0xffd23c, 0x4fd86a, 0x4f9bff, 0xff6ad5}) pieces.push_back(Image::fromText({"aa", "aa", "aa"}, {{'a', hex(color)}}));
            return rain(pieces, 26, -14, 13, 0.6f, false);
        }
        Model smoke() {
            const Image puff = Image::fromText({"..aaa.", ".aabba", "aabbba", "aabbaa", ".aaaa.", "..aa.."}, {{'a', hex(0x4a4558)}, {'b', hex(0x6a657a)}});
            return rain({puff, Image::fromText({".a.", "aaa", ".a."}, {{'a', hex(0x35313f)}})}, 20, 11, 11, 0.9f, false);
        }
    }

    std::span<const Item> auras() {
        static constexpr Item list[]{
            {"arcane", {"Arcane Circle", "Cercle magique"}, arcane},
            {"holy", {"Holy Circle", "Cercle sacré"}, holy},
            {"infernal", {"Infernal", "Infernale"}, infernal},
            {"helix", {"Double Helix", "Double hélice"}, helix},
            {"rings", {"Energy Rings", "Anneaux d'énergie"}, rings},
            {"storm", {"Storm", "Orage"}, storm},
            {"petals", {"Petals", "Pétales"}, petals},
            {"snowfall", {"Snowfall", "Neige"}, snowfall},
            {"embers", {"Embers", "Braises"}, embers},
            {"bubbles", {"Bubbles", "Bulles"}, bubbles},
            {"code", {"Code Rain", "Pluie de code"}, code},
            {"fireflies", {"Fireflies", "Lucioles"}, fireflies},
            {"hearts", {"Hearts", "Cœurs"}, hearts},
            {"stars", {"Stardust", "Poussière d'étoiles"}, stars},
            {"notes", {"Music", "Musique"}, notes},
            {"autumn", {"Autumn", "Automne"}, autumn},
            {"feathers", {"Feathers", "Plumes"}, feathers},
            {"money", {"Money Rain", "Pluie de billets"}, money},
            {"tornado", {"Tornado", "Tornade"}, tornado},
            {"shields", {"Energy Shields", "Boucliers d'énergie"}, shields},
            {"saturn", {"Saturn's Rings", "Anneaux de Saturne"}, saturn},
            {"rainbow_rings", {"Rainbow Rings", "Anneaux arc-en-ciel"}, rainbowRings},
            {"clovers", {"Clovers", "Trèfles"}, clovers},
            {"lightning", {"Lightning Storm", "Pluie d'éclairs"}, lightningStorm},
            {"diamonds", {"Gem Rain", "Pluie de gemmes"}, diamonds},
            {"souls", {"Souls", "Âmes"}, souls},
            {"confetti", {"Confetti", "Confettis"}, confetti},
            {"smoke", {"Dark Smoke", "Fumée noire"}, smoke},
        };
        return list;
    }
}
