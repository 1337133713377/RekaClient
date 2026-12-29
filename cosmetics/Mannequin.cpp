#include "Mannequin.hpp"

namespace Cosmetics {
    namespace {
        constexpr Rgba skin = hex(0xd9a57f), hair = hex(0x2a2038), hoodie = hex(0x5b35c9), dark = hex(0x40249a), trousers = hex(0x3a3b4c), shoes = hex(0xe9e6f2);

        Rgba grain(const Rgba color, const int x, const int y, const int seed) { return shade(color, 0.97f + 0.07f * noise(x, y, seed)); }

        Rgba arm(const Face face, const int x, const int y, int, int) {
            if (face == Down) return shade(skin, 0.9f);
            return grain(face != Up && y > 9 ? skin : y == 9 && face != Up ? dark : hoodie, x, y, 6);
        }

        Model build() {

            Model model = Model::worn();
            model.addBox(3, {-4, 24, -4}, {8, 8, 8}, [&](const Face face, const int x, const int y, int, int) {
                if (face == Up) return grain(hair, x, y, 1);
                if (face == Down) return shade(skin, 0.85f);
                if (face != North) return grain(y < (face == South ? 6 : 4) + (x + 1) % 3 / 2 ? hair : skin, x, y, 2);
                if (y < 2 || (y == 2 && (x < 2 || x == 7))) return grain(hair, x, y, 3);
                if (y == 4 && (x == 1 || x == 6)) return hex(0xffffff);
                if (y == 4 && (x == 2 || x == 5)) return hex(0x6a3cff);
                if (y == 6 && x > 2 && x < 5) return hex(0xa86a52);
                return grain(skin, x, y, 4);
            });
            model.addBox(2, {-4, 12, -2}, {8, 12, 4}, [&](const Face face, const int x, const int y, int, int) {
                if (face == North) {
                    // The "R" of the client
                    static constexpr const char* letter[]{"###.", "#.#.", "##..", "#.#."};
                    if (x >= 2 && x < 6 && y >= 4 && y < 8 && letter[y - 4][x - 2] == '#') return hex(0xe9e0ff);
                    if (y == 0 && x > 2 && x < 5) return shade(skin, 0.9f);
                }
                return grain(y > 10 ? dark : hoodie, x, y, 5);
            });
            model.add("rightArm", "body", {-5, 22, 0}, {-18, 0, 0});
            model.addBox(4, {-8, 12, -2}, {4, 12, 4}, arm);
            model.add("leftArm", "body", {5, 22, 0}, {6, 0, 0});
            model.addBox(5, {4, 12, -2}, {4, 12, 4}, arm);
            const auto leg = [&](const Face face, const int x, const int y, int, int) {
                return grain((face != Up && y > 9) || face == Down ? shoes : trousers, x, y, 7);
            };
            model.add("rightLeg", "root", {-1.9f, 12, 0});
            model.addBox(6, {-4, 0, -2}, {4, 12, 4}, leg);
            model.add("leftLeg", "root", {1.9f, 12, 0});
            model.addBox(7, {0, 0, -2}, {4, 12, 4}, leg);
            model.finish();
            return model;
        }
    }

    const Model& mannequinArm(const bool isRight) {
        static const auto make = [](const float x) {
            Model model;
            model.add("arm", "", {});
            model.addBox(0, {x, 12, -2}, {4, 12, 4}, arm);
            model.finish();
            return model;
        };
        static const Model right = make(-8), left = make(4);
        return isRight ? right : left;
    }

    const Model& mannequin() {
        static const Model model = build();
        return model;
    }
}
