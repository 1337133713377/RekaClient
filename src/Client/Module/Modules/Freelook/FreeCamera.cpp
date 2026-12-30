#include "FreeCamera.hpp"

#include <algorithm>
#include <cmath>

namespace FreeCamera {
namespace {
    constexpr float degree = 3.14159265f / 180;

    /// A rotation from the camera to the world, with the real part last.
    struct Turn {
        float x, y, z, w;
        Turn operator*(const Turn& o) const {
            return {w * o.x + x * o.w + y * o.z - z * o.y, w * o.y - x * o.z + y * o.w + z * o.x, w * o.z + x * o.y - y * o.x + z * o.w, w * o.w - x * o.x - y * o.y - z * o.z};
        }
        [[nodiscard]] Turn inverse() const { return {-x, -y, -z, w}; }
        [[nodiscard]] Vec of(const Vec& v) const {
            const Vec t{2 * (y * v.z - z * v.y), 2 * (z * v.x - x * v.z), 2 * (x * v.y - y * v.x)};
            return {v.x + w * t.x + y * t.z - z * t.y, v.y + w * t.y + z * t.x - x * t.z, v.z + w * t.z + x * t.y - y * t.x};
        }
    };

    Turn read(const Quat& q, const size_t way) {
        const Turn turn = way & 1 ? Turn{q[1], q[2], q[3], q[0]} : Turn{q[0], q[1], q[2], q[3]};
        return way & 2 ? turn.inverse() : turn;
    }
    Quat write(Turn turn, const size_t way) {
        if (way & 2) turn = turn.inverse();
        return way & 1 ? Quat{turn.w, turn.x, turn.y, turn.z} : Quat{turn.x, turn.y, turn.z, turn.w};
    }
    Vec front(const Quat& q, const size_t way) { return read(q, way).of({0, 0, way & 4 ? 1.f : -1.f}); }

    float dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    float wrapped(const float angle) { return std::remainder(angle, 360.f); }

    Turn about(const Vec& axis, const float angle) {
        const float half = angle * degree / 2, s = std::sin(half);
        return {axis.x * s, axis.y * s, axis.z * s, std::cos(half)};
    }
}

Vec directionOf(const Look look) {
    const float pitch = look.pitch * degree, yaw = look.yaw * degree;
    return {-std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}

void Convention::learn(const Quat& orientation, const Look look) {
    float length = 0;
    for (const float part : orientation) length += part * part;
    const bool isRotation = std::isfinite(length) && std::abs(length - 1) < 0.02f;
    const Vec wanted = directionOf(look);
    if (isKnown() && isRotation && dot(front(orientation, best()), wanted) < -0.99f) return; // The third person that looks at the face
    for (size_t way = 0; way < count; way++) {
        // The walk moves the camera a little: three degrees are accepted. An old mistake is forgotten slowly.
        const bool matches = isRotation && dot(front(orientation, way), wanted) > 0.9986f;
        misses[way] = std::clamp(misses[way] + (matches ? -1 : 4), 0, 400);
    }
    if (samples > 0) seenTurn += std::min(20.f, std::abs(wrapped(look.yaw - last.yaw)) + std::abs(look.pitch - last.pitch));
    last = look;
    samples = std::min(samples + 1, 100000);
}

size_t Convention::best() const { return static_cast<size_t>(std::ranges::min_element(misses) - misses.begin()); }

bool Convention::isKnown() const { return samples >= 30 && seenTurn >= 25 && misses[best()] <= 40; }

Vec Convention::forward(const Quat& orientation) const { return front(orientation, best()); }

Quat Convention::turned(const Quat& orientation, const Look from, const Look to) const {
    // First back to the horizon, then around the vertical axis, then up or down: the picture never leans
    const auto right = [](const float yaw) { return Vec{-std::cos(yaw * degree), 0, -std::sin(yaw * degree)}; };
    const Turn level = about(right(from.yaw), from.pitch), side = about({0, 1, 0}, -(to.yaw - from.yaw)), slope = about(right(to.yaw), -to.pitch);
    const size_t way = best();
    return write(slope * side * level * read(orientation, way), way);
}

void Sensitivity::learn(const float x, const float y, const Look look) {
    constexpr int window = 6; // The game may turn the player a little later: several movements are taken together
    if (moves < 0 || std::abs(look.pitch) > 80) { // Near the top and the bottom, the player stops turning
        start = look;
        movedX = movedY = 0;
        moves = std::abs(look.pitch) > 80 ? -1 : 0;
        if (moves < 0) return;
    }
    if (moves >= window) {
        const float yaw = wrapped(look.yaw - start.yaw), pitch = look.pitch - start.pitch;
        if (std::abs(movedX) + std::abs(movedY) > 0.01f && std::abs(yaw) < 90) {
            constexpr double kept = 0.995; // The player may change their settings
            for (double* value : {&sum.xx, &sum.xy, &sum.yy, &sum.yawX, &sum.yawY, &sum.pitchX, &sum.pitchY}) *value *= kept;
            sum.xx += movedX * movedX, sum.xy += movedX * movedY, sum.yy += movedY * movedY;
            sum.yawX += yaw * movedX, sum.yawY += yaw * movedY, sum.pitchX += pitch * movedX, sum.pitchY += pitch * movedY;
            windows++;
        }
        start = look;
        movedX = movedY = 0;
        moves = 0;
    }
    movedX += x;
    movedY += y;
    moves++;
}

bool Sensitivity::isKnown() const { return windows >= 8 && sum.xx * sum.yy - sum.xy * sum.xy > 1e-3 * sum.xx * sum.yy && sum.xx > 0 && sum.yy > 0; }

void Sensitivity::apply(const float x, const float y, Look& look) const {
    float yaw = x, pitch = -y; // What it usually is, when the player has not moved enough
    if (isKnown()) { // The least squares, for the two axes of the mouse
        const double all = sum.xx * sum.yy - sum.xy * sum.xy;
        const auto solve = [&](const double a, const double b) { return static_cast<float>(((a * sum.yy - b * sum.xy) * x + (b * sum.xx - a * sum.xy) * y) / all); };
        yaw = solve(sum.yawX, sum.yawY);
        pitch = solve(sum.pitchX, sum.pitchY);
    }
    if (!std::isfinite(yaw) || !std::isfinite(pitch)) return;
    look.yaw = wrapped(look.yaw + std::clamp(yaw, -90.f, 90.f));
    look.pitch = std::clamp(look.pitch + std::clamp(pitch, -90.f, 90.f), -89.f, 89.f);
}

Vec around(const Vec camera, const Vec oldForward, const Vec newForward, const float distance) {
    return {camera.x + (oldForward.x - newForward.x) * distance, camera.y + (oldForward.y - newForward.y) * distance, camera.z + (oldForward.z - newForward.z) * distance};
}
}
