#pragma once

#include <array>
#include <cmath>

#include "Model.hpp"

/// Matrices for the previews. The axes are the ones of the game with x the other way round, as usual in 3D.
namespace Cosmetics {
    struct Matrix {
        std::array<float, 12> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}; ///< Three rows of four

        Matrix operator*(const Matrix& other) const {
            Matrix result;
            for (int row = 0; row < 3; row++)
                for (int column = 0; column < 4; column++) {
                    float sum = column == 3 ? m[row * 4 + 3] : 0;
                    for (int i = 0; i < 3; i++) sum += m[row * 4 + i] * other.m[i * 4 + column];
                    result.m[row * 4 + column] = sum;
                }
            return result;
        }

        Vec3 operator*(const Vec3& p) const {
            return {m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7], m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]};
        }

        static Matrix move(const Vec3& by) { return {{1, 0, 0, by.x, 0, 1, 0, by.y, 0, 0, 1, by.z}}; }
        static Matrix scale(const float by) { return {{by, 0, 0, 0, 0, by, 0, 0, 0, 0, by, 0}}; }
        static Matrix turnX(const float angle) {
            const auto [s, c] = sine(angle);
            return {{1, 0, 0, 0, 0, c, -s, 0, 0, s, c, 0}};
        }
        static Matrix turnY(const float angle) {
            const auto [s, c] = sine(angle);
            return {{c, 0, s, 0, 0, 1, 0, 0, -s, 0, c, 0}};
        }
        static Matrix turnZ(const float angle) {
            const auto [s, c] = sine(angle);
            return {{c, -s, 0, 0, s, c, 0, 0, 0, 0, 1, 0}};
        }

        /// The rotations of the game turn around x, then y, then z.
        static Matrix turn(const Vec3& angles) { return turnZ(angles.z) * turnY(-angles.y) * turnX(-angles.x); }
        static Matrix turnAround(const Vec3& pivot, const Vec3& angles, const Vec3& shift = {}) {
            return move({-pivot.x - shift.x, pivot.y + shift.y, pivot.z + shift.z}) * turn(angles) * move({pivot.x, -pivot.y, -pivot.z});
        }

    private:
        static std::pair<float, float> sine(const float angle) {
            const float radians = angle * 3.14159265f / 180;
            return {std::sin(radians), std::cos(radians)};
        }
    };
}
