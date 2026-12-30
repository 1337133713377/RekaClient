#pragma once

#include <array>
#include <cstddef>

/// The mathematics of the freelook, without anything of the game.
///
/// The layout of the camera is known, but not the way in which the game writes its rotation, nor the unit of the movements of the
/// mouse. Both are learnt while the player looks around normally: a guess that does not match what they look at is dropped. When
/// none is left, the freelook says that it cannot work instead of showing something wrong.
namespace FreeCamera {
    struct Vec {
        float x = 0, y = 0, z = 0;
    };
    struct Look {
        float pitch = 0, yaw = 0; ///< In degrees: the pitch goes down, and a yaw of 0 looks towards +z, like in the game
    };
    using Quat = std::array<float, 4>; ///< In the order of the memory of the game

    [[nodiscard]] Vec directionOf(Look look);

    /// Finds how the camera is written.
    class Convention {
    public:
        /// To call while the camera follows the eyes of the player, who does not turn at that moment.
        void learn(const Quat& orientation, Look look);
        [[nodiscard]] bool isKnown() const; ///< Enough was seen, and one way of reading it always matches

        /// The camera after the player turned their eyes from a direction to another one.
        [[nodiscard]] Quat turned(const Quat& orientation, Look from, Look to) const;
        [[nodiscard]] Vec forward(const Quat& orientation) const;

    private:
        // The real part first or last, from the camera to the world or the opposite, and in front of it at -z or +z
        static constexpr size_t count = 8;
        std::array<int, count> misses{};
        int samples = 0;
        float seenTurn = 0;
        Look last;

        [[nodiscard]] size_t best() const;
    };

    /// Finds how many degrees the player turns for a movement of the mouse.
    class Sensitivity {
    public:
        /// The movement that is about to be applied, and where the player looks before it.
        void learn(float x, float y, Look look);
        [[nodiscard]] bool isKnown() const;
        void apply(float x, float y, Look& look) const;

    private:
        struct Sum {
            double xx = 0, xy = 0, yy = 0, yawX = 0, yawY = 0, pitchX = 0, pitchY = 0;
        } sum;
        Look start;
        float movedX = 0, movedY = 0;
        int moves = -1, windows = 0;
    };

    /// Where the camera of the third person goes: it turns around the head. The point is what the camera looked at.
    [[nodiscard]] Vec around(Vec camera, Vec oldForward, Vec newForward, float distance);
}
