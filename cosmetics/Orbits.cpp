#include "Worn.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Cosmetics {
    namespace {
        struct Path {
            int count = 5;
            float radius = 11, height = 29; ///< The head goes from 24 to 32
            float speed = 60;               ///< Degrees per second around the head
            float spin = 0;                 ///< And each object around itself
            float bob = 0.8f;
            float pixelSize = 0.5f, depth = 1;
            bool glows = false;
            float tilt = 0;
        };

        /// Turns around the head, always level even when the player looks up or down.
        size_t addTrack(Model& model, const Path& path, const std::string& suffix = "") {
            Bone& level = model.add("reka_level" + suffix, "head", {0, path.height, 0});
            level.staysLevel = true;
            model.add("reka_tilt" + suffix, "reka_level" + suffix, {0, path.height, 0}, {0, 0, path.tilt});
            Bone& track = model.add("reka_orbit" + suffix, "reka_tilt" + suffix, {0, path.height, 0});
            track.turn[1] = {.rate = path.speed, .period = 360 / std::abs(path.speed)};
            return model.bones.size() - 1;
        }

        void addAround(Model& model, const Path& path, const std::vector<Image>& pictures, const std::string& suffix = "") {
            addTrack(model, path, suffix);
            for (int i = 0; i < path.count; i++) {
                const Image& picture = pictures[static_cast<size_t>(i) % pictures.size()];
                const float angle = 360.f * static_cast<float>(i) / static_cast<float>(path.count);
                const std::string name = "reka_object" + suffix + std::to_string(i);
                // Placed in front of the player, then turned around the head
                model.add(name + "_place", "reka_orbit" + suffix, {0, path.height, 0}, {0, angle, 0});
                Bone& object = model.add(name, name + "_place", {0, path.height, -path.radius});
                object.move[1] = {.amplitude = path.bob, .speed = 120, .phase = angle * 2};
                if (path.spin != 0) object.turn[1] = {.rate = path.spin, .period = 360 / std::abs(path.spin)};
                const float width = static_cast<float>(picture.width) * path.pixelSize;
                const float height = static_cast<float>(picture.height) * path.pixelSize;
                model.addPicture(model.bones.size() - 1, picture, {-width / 2, path.height + height / 2, -path.radius - path.depth / 2}, path.pixelSize, path.depth);
            }
        }

        Model around(const std::vector<Image>& pictures, const Path& path) {
            Model model = Model::worn();
            model.glows = path.glows;
            addAround(model, path, pictures);
            model.finish();
            return model;
        }

        Image star(const Rgba light, const Rgba dark) {
            return Image::fromText({"....a....", "....a....", "...aab...", "aaaaabbbb", ".aaaabbb.", "..aaabb..", "..aabbb..", ".aab.bbb.", ".a.....b."}, {{'a', light}, {'b', dark}});
        }
        Model stars() { return around({star(hex(0xfff3a0), hex(0xffc52e))}, {.count = 6, .spin = 150, .glows = true}); }

        Image heart(const Rgba light, const Rgba color, const Rgba dark) {
            return Image::fromText({".bb...bb.", "bwwb.bbbb", "bwbbbbbbd", "bbbbbbbbd", "bbbbbbbdd", ".bbbbbdd.", "..bbbdd..", "...bdd...", "....d...."},
                                   {{'w', light}, {'b', color}, {'d', dark}});
        }
        Model hearts() { return around({heart(hex(0xffd6de), hex(0xff3b5c), hex(0xb3142f))}, {.count = 6, .spin = 100}); }
        Model loveMix() {
            return around({heart(hex(0xffd6de), hex(0xff3b5c), hex(0xb3142f)), heart(hex(0xf0dcff), hex(0xb35cff), hex(0x6a22b8)), heart(hex(0xd7ecff), hex(0x4c9dff), hex(0x1d55b8))},
                          {.count = 6, .spin = 100});
        }

        Image gem(const Rgba light, const Rgba color, const Rgba dark) {
            return Image::fromText({"..aabbb..", ".aaabbbb.", "aaabbbbcc", ".aabbbcc.", "..abbbc..", "...abc...", "....b...."}, {{'a', light}, {'b', color}, {'c', dark}});
        }
        Model diamonds() { return around({gem(hex(0xe0fffc), hex(0x4fe3d8), hex(0x1d9aa8))}, {.count = 5, .spin = 130}); }
        Model gems() {
            return around({gem(hex(0xffd0d8), hex(0xf0264a), hex(0x8f0a24)), gem(hex(0xd8ffe4), hex(0x20c766), hex(0x0a7a3a)), gem(hex(0xd4e4ff), hex(0x2f74ff), hex(0x123a9e)),
                           gem(hex(0xfff6c9), hex(0xffc928), hex(0xb37a08)), gem(hex(0xf2dcff), hex(0xa64dff), hex(0x5b1ca8))},
                          {.count = 5, .spin = 130});
        }

        Model skulls() {
            const Image skull = Image::fromText({"..wwwww..", ".wwwwwww.", "wwwwwwwwg", "wkkwwkkwg", "wkrwwkrwg", "wwwkkwwgg", ".wwwwwgg.", ".wkwkwkg.", "..w.w.g.."},
                                                {{'w', hex(0xf0ecdf)}, {'g', hex(0xbdb6a2)}, {'k', hex(0x1c1820)}, {'r', hex(0xff3030)}});
            return around({skull}, {.count = 4, .radius = 12, .speed = 45, .depth = 2});
        }

        Model notes() {
            const auto note = [](const Rgba color) {
                return Image::fromText({"...aaaaa", "...aaaaa", "...a...a", "...a...a", "...a...a", ".aaa.aaa", "aaaaaaaa", ".aa..aa."}, {{'a', color}});
            };
            const auto single = [](const Rgba color) {
                return Image::fromText({"...a..", "...aa.", "...a.a", "...a.a", "...a..", ".aaa..", "aaaa..", ".aa..."}, {{'a', color}});
            };
            return around({note(hex(0x57e0ff)), single(hex(0xff6ad5)), note(hex(0xffd84a)), single(hex(0x8dff6a))}, {.count = 6, .bob = 1.8f, .glows = true});
        }

        Model coins() {
            const Image coin = Image::fromText({"..aaaa..", ".abbbba.", "abbccbba", "abcbbcba", "abcbbbba", "abbccbba", ".abbbba.", "..aaaa.."},
                                               {{'a', hex(0xb37a08)}, {'b', hex(0xffd23c)}, {'c', hex(0xe09a12)}});
            return around({coin}, {.count = 6, .spin = 240});
        }

        Model snow() {
            const Image flake = Image::fromText({"....a....", ".b..a..b.", "..b.a.b..", "...bab...", "aaaaaaaaa", "...bab...", "..b.a.b..", ".b..a..b.", "....a...."},
                                                {{'a', hex(0xffffff)}, {'b', hex(0xa9e4ff)}});
            return around({flake}, {.count = 7, .speed = 35, .spin = 60, .bob = 2, .depth = 0.5f, .glows = true});
        }

        Image flower(const Rgba petal, const Rgba dark) {
            return Image::fromText({"..aa.aa..", ".aaaaaaa.", ".aaabaaa.", "..abyba..", "aaayyyaaa", "aababaaba", ".aa.a.aa.", "....a...."},
                                   {{'a', petal}, {'b', dark}, {'y', hex(0xffd84a)}});
        }
        Model flowers() {
            return around({flower(hex(0xffb3d1), hex(0xe86a9a)), flower(hex(0xffffff), hex(0xcfd6ee)), flower(hex(0xc9a2ff), hex(0x8a55e0))}, {.count = 6, .speed = 40});
        }

        Model butterflies() {
            const auto wing = [](const Rgba light, const Rgba dark) {
                return Image::fromText({".dd...dd.", "daad.daad", "daaadaaad", ".daadaad.", "..dadad..", ".daadaad.", ".dad.dad.", "..d...d.."}, {{'a', light}, {'d', dark}});
            };
            return around({wing(hex(0x6fd3ff), hex(0x173a8f)), wing(hex(0xffb347), hex(0x3a1d0a)), wing(hex(0xff9be0), hex(0x7a1f63))},
                          {.count = 6, .speed = 70, .bob = 2.4f, .depth = 0.4f});
        }

        Model planets() {
            Model model = Model::worn();
            struct Planet {
                float size;
                Rgba light, dark;
                bool hasRing;
            };
            const Planet list[]{{3, hex(0xb9b2a6), hex(0x7f776c), false}, {4, hex(0x4f9bff), hex(0x3fbf6a), false}, {5, hex(0xe8c58a), hex(0xb98a4e), true}, {3.5f, hex(0xff7a4a), hex(0xb8401c), false}, {4.4f, hex(0x7fe9ff), hex(0x3a9ad0), false}};
            const Path path{.radius = 13, .speed = 30, .tilt = 12};
            addTrack(model, path);
            int i = 0;
            for (const auto& [size, light, dark, hasRing] : list) {
                const std::string name = "reka_planet" + std::to_string(i);
                model.add(name + "_place", "reka_orbit", {0, path.height, 0}, {0, 72.f * static_cast<float>(i), 0});
                Bone& bone = model.add(name, name + "_place", {0, path.height, -path.radius}, {0, 0, 20});
                bone.turn[1] = {.rate = 40, .period = 9};
                const size_t index = model.bones.size() - 1;
                const auto paint = [&, seed = i](const Face face, const int x, const int y, int, int) {
                    return smoothNoise(static_cast<float>(x) * 0.8f, static_cast<float>(y) * 0.9f, seed * 6 + static_cast<int>(face)) > 0.55f ? dark : light;
                };
                // Three boxes one inside the other look round
                const float half = size / 2, cut = size * 0.16f;
                for (const Vec3 trim : {Vec3{cut, cut, 0}, Vec3{cut, 0, cut}, Vec3{0, cut, cut}})
                    model.addBox(index, {trim.x - half, path.height + trim.y - half, trim.z - half - path.radius}, {size - 2 * trim.x, size - 2 * trim.y, size - 2 * trim.z}, paint);
                if (hasRing) model.addBox(index, {-4.6f, path.height - 0.2f, -path.radius - 4.6f}, {9.2f, 0.4f, 9.2f}, [](const Face face, const int x, const int y, const int w, const int h) {
                    if (face != Up && face != Down) return hex(0xcfae7c);
                    const float distance = std::hypot(static_cast<float>(x) + 0.5f - static_cast<float>(w) / 2, static_cast<float>(y) + 0.5f - static_cast<float>(h) / 2);
                    return distance > 3.1f && distance < 5.2f ? (distance > 4.2f ? hex(0xcfae7c) : hex(0xf4dfb8)) : Rgba{};
                });
                i++;
            }
            model.finish();
            return model;
        }

        Model flames() {
            const Image flame = Image::fromText({"....r....", "...rr.r..", "..rrorr..", "..roorr..", ".rrooorr.", ".rooyoor.", ".royyyor.", "..royyr..", "...rrr..."},
                                                {{'r', hex(0xe8381a)}, {'o', hex(0xff9a1f)}, {'y', hex(0xfff08a)}});
            return around({flame}, {.count = 6, .speed = 90, .bob = 1.4f, .glows = true});
        }
        Model spirits() {
            const Image flame = Image::fromText({"....a....", "...aa.a..", "..aabaa..", "..abbaa..", ".aabbbaa.", ".abkbkba.", ".abbbbba.", "..abbba..", "...aaa..."},
                                                {{'a', hex(0x1fb4ff)}, {'b', hex(0xc6f6ff)}, {'k', hex(0x0b2a66)}});
            return around({flame}, {.count = 5, .speed = -55, .bob = 2, .glows = true});
        }

        Model bolts() {
            const Image bolt = Image::fromText({"....aaa.", "...aaa..", "..aaa...", ".aaaaaa.", "...aaa..", "..aaa...", ".aaa....", ".aa.....", "aa......"}, {{'a', hex(0xffee4a)}});
            return around({bolt}, {.count = 5, .speed = 110, .spin = 200, .glows = true});
        }

        Model eyes() {
            const Image eye = Image::fromText({"..gggg..", ".gGGGGg.", "gGGkkGGg", "gGkppkGg", "gGkppkGg", "gGGkkGGg", ".gGGGGg.", "..gggg.."},
                                              {{'g', hex(0x0f4d3c)}, {'G', hex(0x2fa47c)}, {'k', hex(0x0a1f1c)}, {'p', hex(0xd9ffb0)}});
            return around({eye}, {.count = 5, .speed = 40, .depth = 1.6f});
        }

        Image dagger(const Rgba blade, const Rgba edge, const Rgba guard) {
            return Image::fromText({"...a...", "..aab..", "..aab..", "..aab..", "..aab..", "..aab..", "..aab..", "ggggggg", "...h...", "...h...", "..ggg.."},
                                   {{'a', edge}, {'b', blade}, {'g', guard}, {'h', hex(0x4a2f1c)}});
        }
        Model blades() { return around({dagger(hex(0xaeb6c6), hex(0xf4f7ff), hex(0xe0a526))}, {.count = 6, .radius = 12, .speed = 80, .pixelSize = 0.6f}); }
        Model spectralBlades() { return around({dagger(hex(0x9a4bff), hex(0xf0dcff), hex(0x5a1fd0))}, {.count = 8, .radius = 13, .speed = -70, .pixelSize = 0.6f, .glows = true}); }

        Model cubes() {
            Model model = Model::worn();
            model.glows = true;
            const Path path{.count = 8, .speed = 75};
            addTrack(model, path);
            for (int i = 0; i < path.count; i++) {
                const float angle = 360.f * static_cast<float>(i) / static_cast<float>(path.count);
                const std::string name = "reka_cube" + std::to_string(i);
                model.add(name + "_place", "reka_orbit", {0, path.height, 0}, {0, angle, 0});
                Bone& bone = model.add(name, name + "_place", {0, path.height, -path.radius}, {35, 45, 0});
                bone.turn[0] = {.rate = 120, .period = 3};
                bone.move[1] = {.amplitude = 1.6f, .speed = 140, .phase = angle * 2};
                model.addBox(model.bones.size() - 1, {-1.4f, path.height - 1.4f, -path.radius - 1.4f}, {2.8f, 2.8f, 2.8f}, hue(angle / 360, 0.7f, 1));
            }
            model.finish();
            return model;
        }

        Model atom() {
            Model model = Model::worn();
            model.glows = true;
            const Image electron = Image::fromText({".aa.", "abba", "abba", ".aa."}, {{'a', hex(0x2ad4ff)}, {'b', hex(0xffffff)}});
            const Image trail = Image::fromText({"aabbcc"}, {{'a', hex(0x0a6bc4)}, {'b', hex(0x18a0ea)}, {'c', hex(0x6fe4ff)}});
            int track = 0;
            for (const float tilt : {0.f, 60.f, -60.f}) {
                const Path path{.count = 2, .radius = 12, .height = 28, .speed = track == 1 ? -170.f : 170.f, .bob = 0, .pixelSize = 0.7f, .tilt = tilt};
                const std::string suffix = "_" + std::to_string(track++);
                addAround(model, path, {electron}, suffix);
                const size_t orbit = model.bones.size() - 5; // The bone that turns, before the two objects and their places
                for (int i = 0; i < 24; i += 2) { // The circle that they follow
                    const float angle = 15.f * static_cast<float>(i) * 3.14159265f / 180;
                    model.addBox(orbit, {std::sin(angle) * 12 - 0.25f, 27.75f, -std::cos(angle) * 12 - 0.25f}, {0.5f, 0.5f, 0.5f}, hex(0x18a0ea));
                }
            }
            model.finish();
            return model;
        }

        Model ghosts() {
            const Image ghost = Image::fromText({"..www..", ".wwwww.", "wwwwwww", "wkwwkww", "wkwwkww", "wwwwwwg", "wwwwwwg", "wwgwwgg", "w.g.w.g"},
                                                {{'w', hex(0xffffff)}, {'g', hex(0xc3cbea)}, {'k', hex(0x23203a)}});
            return around({ghost}, {.count = 4, .speed = 38, .bob = 2, .depth = 1.5f});
        }

        Model pizza() {
            const Image slice = Image::fromText({"ccccccccc", "cbbbbbbbc", ".yyryyyy.", ".yrrryyy.", "..yryyr..", "..yyyrr..", "...yyr...", "...yy....", "....y...."},
                                                {{'c', hex(0xc98a3c)}, {'b', hex(0xe8b45c)}, {'y', hex(0xffd75a)}, {'r', hex(0xd3331f)}});
            return around({slice}, {.count = 5, .spin = 90});
        }

        Model runes() {
            const auto rune = [](const std::vector<std::string>& rows) { return Image::fromText(rows, {{'a', hex(0xc06bff)}}); };
            return around({rune({"a...a", "aa..a", "a.a.a", "a..aa", "a...a", "a...a", "a...a"}), rune({"..a..", ".aaa.", "a.a.a", "..a..", "..a..", "..a..", "..a.."}),
                           rune({"aaa..", "a..a.", "a..a.", "aaa..", "a.a..", "a..a.", "a...a"}), rune({"a....", "aa...", "a.a..", "a..a.", "a.a..", "aa...", "a...."}),
                           rune({"a...a", ".a.a.", "..a..", "..a..", "..a..", ".a.a.", "a...a"}), rune({"aaaaa", "....a", "...a.", "..a..", ".a...", "a....", "aaaaa"})},
                          {.count = 9, .radius = 12, .speed = -40, .bob = 0.6f, .pixelSize = 0.6f, .depth = 0.5f, .glows = true});
        }

        Model donuts() {
            const auto donut = [](const Rgba icing, const Rgba light) {
                return Image::fromText({"..iiiii..", ".iiLiiii.", "iiiiiiiLi", "iLi...iii", "iii...iii", "iii...iLi", "biiiLiiib", ".biiiiib.", "..bbbbb.."}, {{'i', icing}, {'L', light}, {'b', hex(0xd99a52)}});
            };
            return around({donut(hex(0xff8fc4), hex(0xfff08a)), donut(hex(0x6a3a22), hex(0xffffff)), donut(hex(0x9fe0ff), hex(0xff6a9a))}, {.count = 6, .spin = 110, .depth = 1.8f});
        }
        Model mushrooms() {
            const auto mushroom = [](const Rgba cap, const Rgba dark) {
                return Image::fromText({"..rrrrr..", ".rwwrrrr.", "rrwwrrwwr", "rrrrrrwwr", "rwrrrrrrd", "dddddddd.", "..ssssg..", "..sssgg..", "..sssg..."}, {{'r', cap}, {'d', dark}, {'w', hex(0xffffff)}, {'s', hex(0xf4e6cc)}, {'g', hex(0xd0bc96)}});
            };
            return around({mushroom(hex(0xe0252f), hex(0x9c1420)), mushroom(hex(0x9a4be0), hex(0x5f22a0))}, {.count = 6, .speed = 45, .spin = 60, .depth = 2});
        }
        Model gamepads() {
            const auto pad = [](const Rgba shell, const Rgba dark) {
                return Image::fromText({"..aa.....aa..", ".aaaaaaaaaaa.", "aakaaaaaaaraa", "akkkaaaaaygba", "aakaakakaapaa", "aaaakkakkaaaa", "aaad.....daaa", "aad.......daa", ".d.........d."},
                                       {{'a', shell}, {'d', dark}, {'k', hex(0x23222c)}, {'r', hex(0xff4a5a)}, {'y', hex(0xffd23c)}, {'g', hex(0x4fd86a)}, {'b', hex(0x4f9bff)}, {'p', hex(0xff6ad5)}});
            };
            return around({pad(hex(0xe9e6f2), hex(0xb5b0c6)), pad(hex(0x7c4dff), hex(0x4a22b8))}, {.count = 5, .radius = 12, .spin = 80, .depth = 1.4f});
        }
        Model paws() {
            const auto paw = [](const Rgba color) { return Image::fromText({"..a...a..", ".aa...aa.", ".aa...aa.", "a...a...a", "aa.aaa.aa", ".a.aaa.a.", "..aaaaa..", "..aaaaa..", "...a.a..."}, {{'a', color}}); };
            return around({paw(hex(0xff9ec2)), paw(hex(0xffffff)), paw(hex(0x6a4a3a))}, {.count = 6, .speed = 50, .bob = 1.6f});
        }
        Model clovers() {
            const Image clover = Image::fromText({"..aa.aa..", ".aaababa.", ".aaabaaa.", "..aabaa..", ".aabbbaa.", ".aaababa.", "..aabaa..", "....b....", "...b....."}, {{'a', hex(0x3cc05a)}, {'b', hex(0x1f7a36)}});
            return around({clover}, {.count = 6, .speed = 50, .spin = 90});
        }
        Model cherries() {
            const Image cherry = Image::fromText({".....gg..", "....gsgg.", "...s.s...", "..s...s..", ".rr...s..", "rwrr.rrr.", "rrrdrwrrr", ".rd.rrrrd", ".....rdd."}, {{'g', hex(0x3cb04a)}, {'s', hex(0x5a7a2a)}, {'r', hex(0xe0203a)}, {'w', hex(0xffb8c4)}, {'d', hex(0x8f0f24)}});
            return around({cherry}, {.count = 6, .speed = 55, .spin = 70, .depth = 1.6f});
        }
        Model autumn() {
            const auto leaf = [](const Rgba light, const Rgba dark) { return Image::fromText({"....a....", "a..aba..a", "aaaabaaaa", ".aababaa.", "aaabbbaaa", ".aababaa.", "..aabaa..", "....b....", "....b...."}, {{'a', light}, {'b', dark}}); };
            return around({leaf(hex(0xf07a1f), hex(0xa8430f)), leaf(hex(0xe0352a), hex(0x8a1418)), leaf(hex(0xffc22e), hex(0xb8760f))}, {.count = 7, .speed = 42, .spin = 75, .bob = 2.4f, .depth = 0.5f});
        }
        Model smileys() {
            const auto smiley = [](const std::vector<std::string>& rows) { return Image::fromText(rows, {{'y', hex(0xffd23c)}, {'o', hex(0xe0981a)}, {'k', hex(0x2a1c10)}, {'w', hex(0xffffff)}, {'r', hex(0xff4a6a)}, {'b', hex(0x4fb4ff)}}); };
            return around({smiley({"..yyyyy..", ".yyyyyyy.", "yykyyykyy", "yykyyykyy", "yyyyyyyyy", "ykyyyyyko", "yykkkkkoo", ".yyyyyoo.", "..ooooo.."}), smiley({"..yyyyy..", ".yyyyyyy.", "yryryryry", "yrrryrrry", "yyryyyryy", "ykkkkkkko", "yykwwwkoo", ".yykkkoo.", "..ooooo.."}),
                           smiley({"..yyyyy..", ".yyyyyyy.", "kkkkkkkkk", "ykwkykwky", "ykkkykkky", "yyyyyyyyo", "yyyykkkoo", ".yyyyyoo.", "..ooooo.."}), smiley({"..yyyyy..", ".yyyyyyy.", "ykyyyyyky", "yykyyykyy", "ykyyyyyky", "ykkkkkkko", "bykwwwkbo", ".bykkkob.", "..ooooo.."})},
                          {.count = 4, .radius = 12, .speed = 40, .bob = 1.6f, .pixelSize = 0.6f, .depth = 1.8f});
        }
        Model rockets() {
            const Image rocket = Image::fromText({"...r...", "..rrr..", "..www..", "..wbw..", "..www..", ".rwwwr.", ".rwwwr.", "rrwwwrr", "r.ggg.r", "...o...", "..oyo..", "...o..."}, {{'r', hex(0xe03a3a)}, {'w', hex(0xf2f3f7)}, {'b', hex(0x3f9bff)}, {'g', hex(0x6c7486)}, {'o', hex(0xff8a1f)}, {'y', hex(0xfff08a)}});
            return around({rocket}, {.count = 5, .radius = 12, .speed = 75, .bob = 2.2f, .pixelSize = 0.6f, .depth = 1.8f});
        }
        Model shurikens() {
            const Image star = Image::fromText({"....l....", "....l....", "...ll....", "..dllll..", "llllkdddd", "..lldddd.", "....dd...", "....d....", "....d...."}, {{'l', hex(0xe4e8f0)}, {'d', hex(0x7a8292)}, {'k', hex(0x23222c)}});
            Model model = Model::worn();
            const Path path{.count = 6, .radius = 12, .speed = 150, .bob = 0.5f, .pixelSize = 0.6f, .depth = 0.5f};
            addAround(model, path, {star});
            for (Bone& bone : model.bones) if (bone.name.starts_with("reka_object") && !bone.name.ends_with("_place")) bone.turn[2] = {.rate = 720, .period = 0.5f};
            model.finish();
            return model;
        }
        Model candies() {
            const auto candy = [](const Rgba color, const Rgba light) { return Image::fromText({"a.........a", "aa.aaaaa.aa", "aaaalwaaaaa", "aaawlaawaaa", "aaalaawlaaa", "aa.aaaaa.aa", "a.........a"}, {{'a', color}, {'l', light}, {'w', hex(0xffffff)}}); };
            return around({candy(hex(0xff4f7a), hex(0xffb8c8)), candy(hex(0x3fb8ff), hex(0xb8e6ff)), candy(hex(0x5fd06a), hex(0xc4f4c8)), candy(hex(0xffb52e), hex(0xffe6a8))}, {.count = 6, .spin = 120, .depth = 1.6f});
        }
        Model crowns() {
            const Image crown = Image::fromText({"y...y...y", "yy.yyy.yy", "yyyyyyyyy", "ybyyryybo", "yyyyyyyoo", "ooooooooo"}, {{'y', hex(0xffd23c)}, {'o', hex(0xc98a12)}, {'r', hex(0xe8264a)}, {'b', hex(0x3f8bff)}});
            return around({crown}, {.count = 5, .speed = 50, .spin = 100, .pixelSize = 0.6f, .depth = 1.8f});
        }
        Model swords() {
            const Image sword = Image::fromText({"......wl", ".....wll", "....wll.", "b..wll..", "bbwll...", ".bbl....", ".hbbb...", "h..bb..."}, {{'w', hex(0xffffff)}, {'l', hex(0x5fe0e0)}, {'b', hex(0x1f6a7a)}, {'h', hex(0x6a4424)}});
            return around({sword}, {.count = 6, .radius = 12, .speed = 80, .spin = 120, .pixelSize = 0.65f});
        }
        Model bombs() {
            const Image bomb = Image::fromText({".....yo", "....s..", "..ksk..", ".kkkkk.", "kkwkkkk", "kwkkkkk", "kkkkkkk", ".kkkkk.", "..kkk.."}, {{'k', hex(0x23222c)}, {'w', hex(0x8a889a)}, {'s', hex(0xc8a070)}, {'y', hex(0xfff08a)}, {'o', hex(0xff7a1a)}});
            return around({bomb}, {.count = 5, .speed = 70, .bob = 1.6f, .pixelSize = 0.6f, .depth = 2});
        }
        Model gifts() {
            const auto gift = [](const Rgba box, const Rgba dark, const Rgba ribbon) { return Image::fromText({"..r...r..", ".r.r.r.r.", "..rrrrr..", "bbbbrbbbb", "bbbbrbbbb", "ddddrdddd", "bbbbrbbbb", "bbbbrbbbb", "bbbbrbbbb"}, {{'b', box}, {'d', dark}, {'r', ribbon}}); };
            return around({gift(hex(0xe03a4a), hex(0x9c1a2a), hex(0xffe08a)), gift(hex(0x3fa85a), hex(0x1f6a34), hex(0xffffff)), gift(hex(0x4f8bff), hex(0x2a55b8), hex(0xffd0e8))}, {.count = 6, .spin = 70, .depth = 2.4f});
        }
        Model bats() {
            const Image bat = Image::fromText({"b....b.b....b", "bb...bbb...bb", "bbbbbbrbrbbbb", ".bbbbbbbbbbb.", ".b.bbbbbbb.b.", "....b.b.b...."}, {{'b', hex(0x3a2a55)}, {'r', hex(0xff4a5a)}});
            return around({bat}, {.count = 6, .radius = 12, .speed = 95, .bob = 2.4f, .depth = 0.6f});
        }
        Model cubesOfIce() {
            const Image cube = Image::fromText({"aaaaaaa", "awwbbba", "awbbbba", "abbbbba", "abbbbwa", "abbbwwa", "aaaaaaa"}, {{'a', hex(0x7fc8f0)}, {'b', hex(0xb8e8ff)}, {'w', hex(0xffffff)}});
            return around({cube}, {.count = 7, .speed = 45, .spin = 50, .depth = 3});
        }
        Model suns() {
            const Image sun = Image::fromText({"....o....", ".o.....o.", "...yyy...", "..yywyy..", "o.ywwyy.o", "..yyyyy..", "...yyy...", ".o.....o.", "....o...."}, {{'o', hex(0xff9a1f)}, {'y', hex(0xffd23c)}, {'w', hex(0xfff6c0)}});
            return around({sun}, {.count = 5, .speed = 40, .spin = 60, .glows = true});
        }
        Model dice() {
            const Image die = Image::fromText({"wwwwwww", "wkwwwkw", "wwwwwww", "wwwkwww", "wwwwwww", "wkwwwkw", "wwwwwww"}, {{'w', hex(0xf6f4f2)}, {'k', hex(0x23222c)}});
            const Image other = Image::fromText({"rrrrrrr", "rwrrrwr", "rrrrrrr", "rwrrrwr", "rrrrrrr", "rwrrrwr", "rrrrrrr"}, {{'r', hex(0xe03a4a)}, {'w', hex(0xffffff)}});
            return around({die, other}, {.count = 6, .spin = 140, .depth = 3.5f});
        }
        Model footballs() {
            const Image ball = Image::fromText({"..wwwww..", ".wwkkkww.", "wwwkkkwww", "wwwwkwwww", "kkwwwwwkk", "kkkwwwkkk", "wkwwwwwkw", ".wwkkkww.", "..wkkkw.."}, {{'w', hex(0xf6f6f8)}, {'k', hex(0x23222c)}});
            return around({ball}, {.count = 6, .speed = 75, .spin = 160, .bob = 2, .depth = 2.4f});
        }
        Model lollipops() {
            const auto lolly = [](const Rgba a, const Rgba b) { return Image::fromText({"..aaab..", ".abbbaab", "abaaabab", "abababab", "abbbabab", "baaaabba", ".bbbbba.", "...ss...", "...ss...", "...ss...", "...ss..."}, {{'a', a}, {'b', b}, {'s', hex(0xf4f0e8)}}); };
            return around({lolly(hex(0xff5aa0), hex(0xffffff)), lolly(hex(0x5ac8ff), hex(0xfff08a)), lolly(hex(0x8aff7a), hex(0xffffff))}, {.count = 6, .spin = 80, .depth = 1.2f});
        }
        Model keys() {
            const Image key = Image::fromText({".yyy.....", "yd.dy....", "y...yyyyy", "yd.dyddyd", ".yyy..y.y"}, {{'y', hex(0xffd23c)}, {'d', hex(0xc4860f)}});
            return around({key}, {.count = 6, .spin = 90, .pixelSize = 0.6f});
        }
        Model bubbleTeas() {
            const Image cup = Image::fromText({"....p..", "...p...", "wwwwwww", ".bbbbb.", ".bbbbb.", ".bbbbb.", ".kbkbk.", "..kbk..", "..bkb.."}, {{'p', hex(0xff6aa0)}, {'w', hex(0xffffff)}, {'b', hex(0xe0b488)}, {'k', hex(0x3a2418)}});
            return around({cup}, {.count = 6, .spin = 60, .pixelSize = 0.6f, .depth = 2.4f});
        }
        Model tacos() {
            const Image taco = Image::fromText({"..gg.gg..", ".grggrgg.", "yyyyyyyyy", "yYyyyyyYy", "yyyyYyyyy", ".yyyyyyy.", "..yyyyy.."}, {{'g', hex(0x5ac04a)}, {'r', hex(0xe03a3a)}, {'y', hex(0xf0c04a)}, {'Y', hex(0xc88f28)}});
            return around({taco}, {.count = 6, .spin = 70, .depth = 2});
        }
        Model penguins() {
            const Image bird = Image::fromText({".kkkkk.", "kkkkkkk", "kwkwkwk", "kwwowwk", "kwwwwwk", "kwwwwwk", ".wwwww.", ".oo.oo."}, {{'k', hex(0x2a3350)}, {'w', hex(0xffffff)}, {'o', hex(0xff9a2e)}});
            return around({bird}, {.count = 6, .speed = 45, .bob = 1.8f, .depth = 2.4f});
        }
        Model tridents() {
            const Image trident = Image::fromText({"t..t..t", "t..t..t", "tt.t.tt", ".ttttt.", "...d...", "...t...", "...d...", "...t...", "...d...", "...t...", "...d..."}, {{'t', hex(0x4fc8b8)}, {'d', hex(0x2a8a80)}});
            return around({trident}, {.count = 5, .radius = 12, .speed = 70, .bob = 1.4f});
        }
        Model moons() {
            const Image moon = Image::fromText({"..aaa..", ".aaa...", "aab....", "aab....", "aab....", ".aaa..a", "..aaaa."}, {{'a', hex(0xfff0b0)}, {'b', hex(0xe8c860)}});
            return around({moon}, {.count = 6, .speed = 35, .spin = 60, .bob = 1.4f, .glows = true});
        }
        Model targets() {
            const Image target = Image::fromText({"..rrrrr..", ".rwwwwwr.", "rwwrrrwwr", "rwrrwrrwr", "rwrwrwrwr", "rwrrwrrwr", "rwwrrrwwr", ".rwwwwwr.", "..rrrrr.."}, {{'r', hex(0xe03a3a)}, {'w', hex(0xffffff)}});
            return around({target}, {.count = 5, .spin = 100});
        }
    }

    std::span<const Item> orbits() {
        static constexpr Item list[]{
            {"stars", {"Stars", "Étoiles"}, stars},
            {"planets", {"Planets", "Planètes"}, planets},
            {"blades", {"Blades", "Lames"}, blades},
            {"spectral_blades", {"Spectral Blades", "Lames spectrales"}, spectralBlades},
            {"hearts", {"Hearts", "Cœurs"}, hearts},
            {"love_mix", {"Heart Mix", "Cœurs mélangés"}, loveMix},
            {"diamonds", {"Diamonds", "Diamants"}, diamonds},
            {"gems", {"Gems", "Gemmes"}, gems},
            {"skulls", {"Skulls", "Crânes"}, skulls},
            {"flames", {"Flames", "Flammes"}, flames},
            {"spirits", {"Spirits", "Feux follets"}, spirits},
            {"ghosts", {"Ghosts", "Fantômes"}, ghosts},
            {"eyes", {"Eyes", "Yeux"}, eyes},
            {"bolts", {"Lightning", "Éclairs"}, bolts},
            {"notes", {"Music", "Notes de musique"}, notes},
            {"coins", {"Coins", "Pièces d'or"}, coins},
            {"snow", {"Snowflakes", "Flocons"}, snow},
            {"flowers", {"Flowers", "Fleurs"}, flowers},
            {"butterflies", {"Butterflies", "Papillons"}, butterflies},
            {"cubes", {"Rainbow Cubes", "Cubes arc-en-ciel"}, cubes},
            {"atom", {"Atom", "Atome"}, atom},
            {"runes", {"Runes", "Runes"}, runes},
            {"pizza", {"Pizza", "Pizza"}, pizza},
            {"donuts", {"Donuts", "Donuts"}, donuts},
            {"candies", {"Candies", "Bonbons"}, candies},
            {"cherries", {"Cherries", "Cerises"}, cherries},
            {"mushrooms", {"Mushrooms", "Champignons"}, mushrooms},
            {"clovers", {"Clovers", "Trèfles"}, clovers},
            {"autumn", {"Autumn Leaves", "Feuilles d'automne"}, autumn},
            {"paws", {"Paws", "Pattes de chat"}, paws},
            {"smileys", {"Smileys", "Smileys"}, smileys},
            {"gamepads", {"Gamepads", "Manettes"}, gamepads},
            {"rockets", {"Rockets", "Fusées"}, rockets},
            {"shurikens", {"Shurikens", "Shurikens"}, shurikens},
            {"crowns", {"Little Crowns", "Petites couronnes"}, crowns},
            {"swords", {"Diamond Swords", "Épées de diamant"}, swords},
            {"bombs", {"Bombs", "Bombes"}, bombs},
            {"gifts", {"Gifts", "Cadeaux"}, gifts},
            {"bats", {"Bats", "Chauves-souris"}, bats},
            {"ice_cubes", {"Ice Cubes", "Glaçons"}, cubesOfIce},
            {"suns", {"Suns", "Soleils"}, suns},
            {"dice", {"Dice", "Dés"}, dice},
            {"footballs", {"Footballs", "Ballons de foot"}, footballs},
            {"lollipops", {"Lollipops", "Sucettes"}, lollipops},
            {"keys", {"Golden Keys", "Clés d'or"}, keys},
            {"bubble_teas", {"Bubble Teas", "Bubble teas"}, bubbleTeas},
            {"tacos", {"Tacos", "Tacos"}, tacos},
            {"penguins", {"Penguins", "Pingouins"}, penguins},
            {"tridents", {"Tridents", "Tridents"}, tridents},
            {"moons", {"Moons", "Lunes"}, moons},
            {"targets", {"Targets", "Cibles"}, targets},
        };
        return list;
    }
}
