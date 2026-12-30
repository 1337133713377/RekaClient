#include "Worn.hpp"

#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        constexpr size_t head = 3;       // Bone of Model::worn()
        constexpr float front = -4.6f;   // The second layer of the skin goes half a pixel out of the head
        const Rgba black = hex(0x17151d), white = hex(0xf7f5f2);

        Model done(Model model) {
            model.finish();
            return model;
        }

        /// In the middle of the face, as it is seen from the front. The eyes are between 27 and 28.
        void addToFace(Model& model, const Image& picture, const float top, const float pixelSize, const float depth, const size_t bone = head) {
            model.addPicture(bone, picture, {-static_cast<float>(picture.width) * pixelSize / 2, top, front - depth}, pixelSize, depth);
        }

        /// A band around the head: nothing is drawn above and below.
        void addBand(Model& model, const float bottom, const float height, const Model::BoxPainter& paint, const float room = 0.6f, const Vec3 rotation = {}) {
            const float side = 8 + 2 * room;
            model.addBox(head, {-side / 2, bottom, -side / 2}, {side, height, side}, [&](const Face face, const int x, const int y, const int w, const int h) {
                return face == Up || face == Down ? Rgba{} : paint(face, x, y, w, h);
            }, rotation);
        }

        // ---- Glasses

        Model glasses(const Image& lenses, const Rgba frame, const float top = 29, const float pixelSize = 0.5f) {
            Model model = Model::worn();
            addToFace(model, lenses, top, pixelSize, 0.5f);
            for (const float side : {1.f, -1.f}) model.addBox(head, {side > 0 ? 4.3f : -4.9f, 28, front - 0.3f}, {0.6f, 0.7f, 5.4f}, frame);
            return done(std::move(model));
        }

        Model sunglasses() {
            return glasses(Image::fromText({"kkkkkkkkkkkkkkkkkk", "kggggggkkkkggggggk", "kgwggggk..kgwggggk", "kggwgggk..kggwgggk", ".kggggk....kggggk.", "..kkkk......kkkk.."},
                                           {{'k', black}, {'g', hex(0x34304a)}, {'w', hex(0x8f86c4)}}), black);
        }
        Model pixelGlasses() {
            return glasses(Image::fromText({"kkkkkkkkkk", ".kwkkk.kwk", ".kkwkk.kkw", "..kkk...kk"}, {{'k', black}, {'w', white}}), black, 29, 0.9f);
        }
        Model roundGlasses() {
            Image lenses(18, 9);
            for (const float x : {4.5f, 13.5f}) lenses.ring({x, 4.5f}, 4.2f, 1.2f, [](const int, const int y) { return shade(hex(0xd9a63a), y < 4 ? 1.15f : 0.9f); });
            lenses.line({8, 3.5f}, {10, 3.5f}, 1, hex(0xd9a63a));
            return glasses(lenses, hex(0xd9a63a), 29.7f);
        }
        Model heartGlasses() {
            const std::vector<std::string> rows{".pp.pp....pp.pp.", "pwppppp..pwppppp", "ppppppppppppppdd", "ppppppd..ppppppd", ".ppppd....ppppd.", "..ppd......ppd..", "...d........d..."};
            return glasses(Image::fromText(rows, {{'p', hex(0xff4f9a)}, {'w', hex(0xffd0e6)}, {'d', hex(0xb81f5e)}}), hex(0xff4f9a), 29.6f, 0.56f);
        }
        Model starGlasses() {
            const std::vector<std::string> rows{"...y.......y...", "..yyy.....yyy..", "yyywyyy.yyywyyy", ".yyyyyyyyyyyyy.", "..yyo.....yyo..", ".yyoyo...yyoyo.", ".o...o...o...o."};
            return glasses(Image::fromText(rows, {{'y', hex(0xffd23c)}, {'w', hex(0xfff6c9)}, {'o', hex(0xe0911a)}}), hex(0xffd23c), 29.8f, 0.6f);
        }
        Model cinemaGlasses() {
            return glasses(Image::fromText({"wwwwwwwwwwwwwwwwww", "wrrrrrrwwwwbbbbbbw", "wrRRrrrw..wbBBbbbw", "wrrRrrrw..wbbBbbbw", "wrrrrrrw..wbbbbbbw", "wwwwwwww..wwwwwwww"},
                                           {{'w', white}, {'r', hex(0xe0202f)}, {'R', hex(0xff8088)}, {'b', hex(0x18a8f0)}, {'B', hex(0x9fe4ff)}}), white);
        }
        Model monocle() {
            Model model = Model::worn();
            Image lens(14, 20);
            lens.ring({4.5f, 4.5f}, 4.3f, 1.2f, [](const int x, int) { return shade(hex(0xe0b03a), x < 4 ? 1.15f : 0.9f); });
            for (int i = 0; i < 6; i++) lens.set(8 + i / 2, 8 + 2 * i, hex(0xe0b03a)); // The chain
            model.addPicture(head, lens, {0.4f, 29.8f, front - 0.5f}, 0.5f, 0.5f);
            return done(std::move(model));
        }

        // ---- Machines

        Model headset() {
            Model model = Model::worn();
            const Rgba shell = hex(0xe9ebf2), dark = hex(0x1b1c26), light = hex(0x35f0ff);
            model.addBox(head, {-4.6f, 25.8f, -8}, {9.2f, 4.4f, 3.4f}, [&](const Face face, const int x, const int y, const int w, const int h) {
                if (face != North) return shade(shell, 0.92f + 0.08f * noise(x, y, 2));
                if (x == 0 || y == 0 || x == w - 1 || y == h - 1) return shell;
                return (x == 2 || x == w - 3) && y == h / 2 ? light : dark;
            });
            addBand(model, 27, 1.6f, [&](Face, int, int, int, int) { return dark; });
            model.addBox(head, {-0.8f, 28, -4.7f}, {1.6f, 4.7f, 9.4f}, dark);
            return done(std::move(model));
        }
        Model visor() {
            Model model = Model::worn();
            model.glows = true;
            addBand(model, 26.6f, 2, [](const Face face, const int x, const int y, const int w, int) {
                if (face == South || ((face == East || face == West) && (face == East ? w - 1 - x : x) > 4)) return Rgba{};
                return y == 0 ? hex(0xbdfbff) : mix(hex(0x12e6ff), hex(0xc03bff), static_cast<float>(x) / static_cast<float>(w));
            }, 0.9f);
            return done(std::move(model));
        }
        Model laserEyes() {
            Model model = Model::worn();
            model.glows = true;
            for (const float side : {1.f, -1.f}) {
                Bone& beam = model.add(side > 0 ? "reka_left_beam" : "reka_right_beam", "head", {side * 2, 27.5f, -4});
                beam.move[2] = {.amplitude = 0.7f, .speed = 1300, .phase = side * 90};
                const size_t bone = model.bones.size() - 1;
                model.addBox(bone, {side * 2 - 1, 26.9f, front - 0.3f}, {2, 1.2f, 0.4f}, hex(0xff3b3b));
                model.addBox(bone, {side * 2 - 0.35f, 27.15f, front - 22}, {0.7f, 0.7f, 22}, [](Face, const int x, int, int, int) { return x % 3 ? hex(0xff2222) : hex(0xffb0a0); });
            }
            return done(std::move(model));
        }

        // ---- Masks

        Model ninja() {
            Model model = Model::worn();
            const Rgba cloth = hex(0x23222c);
            const auto paint = [&](const Face face, const int x, const int y, int, int) { return shade(cloth, (y == 1 ? 1.25f : 0.98f) + 0.1f * noise(x, y, static_cast<int>(face))); };
            addBand(model, 23.7f, 3.1f, paint);
            addBand(model, 28.8f, 3.4f, paint);
            for (int i = 0; i < 2; i++) {
                Bone& tail = model.add("reka_knot" + std::to_string(i), "head", {0, 30, 4.6f}, {-30, i ? 18.f : -18.f, 0});
                tail.turn[0] = {.amplitude = 8, .speed = 160, .phase = 60.f * static_cast<float>(i)};
                model.addBox(model.bones.size() - 1, {i ? -1.4f : -0.2f, 25, 4.6f}, {1.6f, 5.2f, 0.4f}, shade(cloth, i ? 0.8f : 1.1f));
            }
            return done(std::move(model));
        }
        Model medical() {
            Model model = Model::worn();
            model.addBox(head, {-3.6f, 24, front - 0.7f}, {7.2f, 3, 0.8f}, [](const Face, const int, const int y, int, int) { return y % 2 ? hex(0x9fd4f0) : hex(0xc9ecff); });
            addBand(model, 26.2f, 0.5f, [](const Face face, int, int, int, int) { return face == North ? Rgba{} : hex(0xf2f8ff); });
            return done(std::move(model));
        }
        Model gasMask() {
            Model model = Model::worn();
            const Rgba rubber = hex(0x3c4638), metal = hex(0x7d8590);
            Image plate(18, 16);
            plate.ellipse({9, 7}, 8.8f, 7.6f, [&](const int x, const int y) { return shade(rubber, 0.95f + 0.12f * noise(x, y, 4)); });
            for (const float x : {5.f, 13.f}) {
                plate.ellipse({x, 5}, 3.1f, 3.1f, metal);
                plate.ellipse({x, 5}, 2, 2, [](const int px, const int py) { return px % 9 < 4 && py < 5 ? hex(0xfff0a8) : hex(0xe09a2a); });
            }
            addToFace(model, plate, 31, 0.5f, 0.9f);
            model.addBox(head, {-1.7f, 22.6f, -8.4f}, {3.4f, 3.4f, 3}, [&](const Face face, const int x, const int y, int, int) { return face == North && (x + y) % 2 ? hex(0x22252b) : metal; });
            addBand(model, 28, 1, [&](const Face face, int, int, int, int) { return face == North ? Rgba{} : shade(rubber, 0.7f); });
            return done(std::move(model));
        }
        Model plague() {
            Model model = Model::worn();
            const Rgba leather = hex(0x4a3426);
            Image plate(18, 15);
            plate.ellipse({9, 7}, 8.6f, 7.2f, [&](const int x, const int y) { return shade(leather, 0.92f + 0.14f * noise(x, y, 8)); });
            for (const float x : {5.f, 13.f}) {
                plate.ellipse({x, 5.5f}, 2.6f, 2.6f, hex(0xc99a3a));
                plate.ellipse({x, 5.5f}, 1.6f, 1.6f, hex(0x9fe0d0));
            }
            addToFace(model, plate, 31, 0.5f, 0.7f);
            model.add("reka_beak", "head", {0, 26, -5}, {14, 0, 0});
            const float widths[]{3.4f, 2.8f, 2, 1.2f};
            float z = -5;
            for (const float width : widths) {
                z -= 2.4f;
                model.addBox(head + 1, {-width / 2, 26.4f - width * 0.75f, z}, {width, width, 2.6f}, shade(leather, 0.86f + 0.06f * width));
            }
            return done(std::move(model));
        }
        Model oni() {
            Model model = Model::worn();
            addToFace(model, Image::fromText({".rrrr....rrrr.", "rrddrrrrrrddrr", "rkkkkrrrrkkkkr", "rrkyykrrkyykrr", "rrrkkrrrrkkrrr", "rrrrrrddrrrrrr", "rrdrrdkkdrrdrr", "rdkkkkkkkkkkdr", "rkwkwkkkkwkwkr", "rkwkkkkkkkkwkr",
                                              "rdkkwkwwkwkkdr", ".rdkkkkkkkkdr.", "..rrrrrrrrrr.."},
                                             {{'r', hex(0xc8202a)}, {'d', hex(0x7d0f18)}, {'k', hex(0x1c0d10)}, {'y', hex(0xffd84a)}, {'w', white}}), 31.6f, 0.62f, 0.8f);
            for (const float side : {1.f, -1.f}) {
                model.add(side > 0 ? "reka_left_horn" : "reka_right_horn", "head", {side * 2.6f, 31, -4.8f}, {0, 0, side * 16});
                const size_t bone = model.bones.size() - 1;
                model.addBox(bone, {side * 2.6f - 0.8f, 30.8f, -5.7f}, {1.6f, 2, 1.6f}, hex(0xe8d9b0));
                model.addBox(bone, {side * 2.6f - 0.5f, 32.8f, -5.4f}, {1, 1.8f, 1}, hex(0xfff2cf));
            }
            return done(std::move(model));
        }
        Model hockey() {
            Model model = Model::worn();
            addToFace(model, Image::fromText({"...wwwwwwww...", "..wwwwrrwwww..", ".wwkwwrrwwkww.", ".wwwwwwwwwwww.", "wwkkkwwwwkkkww", "wwkkkwwwwkkkww", "wrwwwwwwwwwwrw", "wrrwwkwwkwwrrw", "wwwwwwwwwwwwww", ".wwkwkwwkwkww.", ".gwwwwkkwwwwg.",
                                              "..gwkwwwwkwg..", "...gggggggg..."},
                                             {{'w', hex(0xf0ece0)}, {'g', hex(0xc2bba8)}, {'k', hex(0x2a2620)}, {'r', hex(0xc42a2a)}}), 31.8f, 0.62f, 0.8f);
            addBand(model, 28, 0.7f, [](const Face face, int, int, int, int) { return face == North ? Rgba{} : hex(0x2a2620); });
            return done(std::move(model));
        }
        Model skullMask() {
            Model model = Model::worn();
            const Image teeth = Image::fromText({"kwwwkwwkwwwk", "wwwwwwwwwwww", "wkwkwkkwkwkw", "wkwkwkkwkwkw", "kwwwwwwwwwwk"}, {{'w', hex(0xece7d8)}, {'k', black}});
            addBand(model, 23.7f, 3.2f, [](const Face, const int x, const int y, int, int) { return shade(black, 1 + 0.4f * noise(x, y, 5)); });
            addToFace(model, teeth, 26.9f, 0.66f, 0.3f);
            return done(std::move(model));
        }
        Model eyePatch() {
            Model model = Model::worn();
            addBand(model, 28, 0.6f, [](Face, int, int, int, int) { return black; }, 0.55f, {0, 0, 10});
            addToFace(model, Image::fromText({"kkkkk.....", "kkkkk.....", "kkkkk.....", ".kkk......"}, {{'k', black}}), 28.6f, 0.7f, 0.6f);
            return done(std::move(model));
        }

        // ---- On the skin

        Model clownNose() {
            Model model = Model::worn();
            const Rgba red = hex(0xf02a2a);
            for (const Vec3 trim : {Vec3{0.3f, 0.3f, 0}, Vec3{0.3f, 0, 0.3f}, Vec3{0, 0.3f, 0.3f}})
                model.addBox(head, {trim.x - 1.1f, 25.1f + trim.y, -6.2f + trim.z}, {2.2f - 2 * trim.x, 2.2f - 2 * trim.y, 2.2f - 2 * trim.z}, red);
            addToFace(model, Image::fromText({"r............r", "rr..........rr"}, {{'r', hex(0xff8a8a)}}), 26.4f, 0.55f, 0.1f);
            return done(std::move(model));
        }
        Model moustache() {
            Model model = Model::worn();
            addToFace(model, Image::fromText({"b...bbbb.bbbb...b", "bb.bbbbbbbbbbb.bb", ".bbbbbbb.bbbbbbb.", "..bbbb.....bbbb.."}, {{'b', hex(0x4a2c18)}}), 26.4f, 0.46f, 0.7f);
            return done(std::move(model));
        }
        Model beard() {
            Model model = Model::worn();
            Bone& bone = model.add("reka_beard", "head", {0, 26, -4.6f});
            bone.turn[0] = {.base = -4, .amplitude = 3, .speed = 90};
            const auto hair = [](const int x, const int y) { return shade(hex(0xf0eef4), 0.84f + 0.18f * noise(x, y / 3, 6)); };
            Image picture(16, 22);
            picture.polygon({{0, 0}, {16, 0}, {15.5f, 7}, {12.5f, 15}, {8.5f, 22}, {7.5f, 22}, {3.5f, 15}, {0.5f, 7}}, hair);
            picture.ellipse({8, 2.4f}, 3, 1.2f, [](int, int) { return hex(0x8a3a3a); });
            addToFace(model, picture, 27, 0.52f, 1, head + 1);
            return done(std::move(model));
        }
        Model whiskers() {
            Model model = Model::worn();
            addToFace(model, Image::fromText({"b.................b", ".bb.....ppp.....bb.", "...b....ppp....b...", "bbb......p......bbb", "...b...b.b.b...b...", ".bb.....b.b.....bb."}, {{'b', black}, {'p', hex(0xff8fb8)}}), 27, 0.46f, 0.3f);
            return done(std::move(model));
        }
        /// A mask that covers the front of the head.
        Model mask(const std::vector<std::string>& rows, const std::vector<std::pair<char, Rgba>>& palette, const bool glows = false) {
            Model model = Model::worn();
            model.glows = glows;
            addToFace(model, Image::fromText(rows, palette), 32.2f, 0.93f, 0.8f);
            return done(std::move(model));
        }
        Model clownMask() {
            return mask({".wwwwwww.", "wwwwwwwww", "wwbwwwbww", "wbkbwbkbw", "wwbwrwbww", "wwwrrrwww", "wrwwwwwrw", "wwrrrrrww", ".wwwwwww."}, {{'w', white}, {'b', hex(0x4f9bff)}, {'k', black}, {'r', hex(0xe03a4a)}});
        }
        Model foxMask() {
            return mask({"o.......o", "oo.....oo", "ooooooooo", "ookoookoo", "ooooooooo", "wwoooooww", ".wwwowww.", "..wwkww..", "...www..."}, {{'o', hex(0xf07a2a)}, {'w', white}, {'k', black}});
        }
        Model pumpkinMask() {
            return mask({"....g....", ".oooooooo", "oooooooooo", "oyyoooyyo", "oyyoooyyo", "ooooyoooo", "oyoyoyoyo", "ooyyyyyoo", ".ooooooo."}, {{'o', hex(0xf0821f)}, {'g', hex(0x4a7a2a)}, {'y', hex(0xffe85a)}}, true);
        }
        Model robotMask() {
            return mask({"sssssssss", "sddddddds", "sdccdccds", "sdccdccds", "sddddddds", "sdkkkkkds", "sdkwkwkds", "sddddddds", "sssssssss"}, {{'s', hex(0xa8b0c0)}, {'d', hex(0x6a7284)}, {'c', hex(0x4fe8ff)}, {'k', black}, {'w', white}}, true);
        }
        Model pandaMask() {
            return mask({"kk.....kk", "kwwwwwwwk", "wwwwwwwww", "wkkwwwkkw", "wkakwkakw", "wkkwwwkkw", "wwwwkwwww", "wwwkwkwww", ".wwwwwww."}, {{'k', black}, {'w', white}, {'a', hex(0x8f8a9a)}});
        }
        Model bandit() {
            Model model = Model::worn();
            addBand(model, 23.6f, 3.2f, [](const Face face, const int x, const int y, const int w, int) {
                if (face == North && y == 2 && (x < 2 || x > w - 3)) return Rgba{};
                return (x + y * 2) % 4 == 0 ? hex(0xffffff) : hex(0xc42a35);
            }, 0.7f);
            return done(std::move(model));
        }
        Model swimmingGoggles() {
            return glasses(Image::fromText({".bbbbbb..bbbbbb.", "bccccccbbccccccb", "bcwwcccbbcwwcccb", "bccccccbbccccccb", ".bbbbbb..bbbbbb."}, {{'b', hex(0x1f5ad8)}, {'c', hex(0x7fe0ff)}, {'w', white}}), hex(0x1f5ad8), 29.2f, 0.55f);
        }
        Model tears() {
            Model model = Model::worn();
            for (const float side : {1.f, -1.f}) {
                Bone& bone = model.add(side > 0 ? "reka_left_tear" : "reka_right_tear", "head", {side * 2, 26, -4.4f});
                bone.move[1] = {.base = -0.6f, .amplitude = 0.7f, .speed = 220, .phase = side * 90};
                model.addBox(model.bones.size() - 1, {side * 2 - 0.6f, 24.6f, -4.6f}, {1.2f, 2.4f, 0.6f}, [](Face, int, const int y, int, int) { return y == 0 ? hex(0xd8f6ff) : hex(0x4fb8ff); });
            }
            return done(std::move(model));
        }
    }

    std::span<const Item> faces() {
        static constexpr Item list[]{
            {"sunglasses", {"Sunglasses", "Lunettes de soleil"}, sunglasses},
            {"pixel_glasses", {"Pixel Glasses", "Lunettes pixel"}, pixelGlasses},
            {"round_glasses", {"Round Glasses", "Lunettes rondes"}, roundGlasses},
            {"heart_glasses", {"Heart Glasses", "Lunettes cœur"}, heartGlasses},
            {"star_glasses", {"Star Glasses", "Lunettes étoile"}, starGlasses},
            {"cinema_glasses", {"3D Glasses", "Lunettes 3D"}, cinemaGlasses},
            {"monocle", {"Monocle", "Monocle"}, monocle},
            {"headset", {"VR Headset", "Casque VR"}, headset},
            {"visor", {"Cyber Visor", "Visière cyber"}, visor},
            {"laser_eyes", {"Laser Eyes", "Yeux laser"}, laserEyes},
            {"ninja", {"Ninja Hood", "Cagoule ninja"}, ninja},
            {"oni", {"Oni Mask", "Masque oni"}, oni},
            {"hockey", {"Hockey Mask", "Masque de hockey"}, hockey},
            {"skull_mask", {"Skull Mask", "Masque squelette"}, skullMask},
            {"gas_mask", {"Gas Mask", "Masque à gaz"}, gasMask},
            {"plague", {"Plague Doctor", "Médecin de la peste"}, plague},
            {"medical", {"Medical Mask", "Masque médical"}, medical},
            {"eye_patch", {"Eye Patch", "Cache-œil"}, eyePatch},
            {"clown_nose", {"Clown Nose", "Nez de clown"}, clownNose},
            {"moustache", {"Moustache", "Moustache"}, moustache},
            {"beard", {"Long Beard", "Longue barbe"}, beard},
            {"whiskers", {"Whiskers", "Moustaches de chat"}, whiskers},
            {"clown", {"Clown", "Clown"}, clownMask},
            {"fox_mask", {"Fox Mask", "Masque de renard"}, foxMask},
            {"pumpkin", {"Pumpkin", "Citrouille"}, pumpkinMask},
            {"robot", {"Robot", "Robot"}, robotMask},
            {"panda_mask", {"Panda Mask", "Masque de panda"}, pandaMask},
            {"bandit", {"Bandit", "Bandit"}, bandit},
            {"goggles", {"Swimming Goggles", "Lunettes de piscine"}, swimmingGoggles},
            {"tears", {"Tears", "Larmes"}, tears},
        };
        return list;
    }
}
