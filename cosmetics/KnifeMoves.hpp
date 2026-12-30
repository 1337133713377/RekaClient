#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "Math.hpp"

/// How each knife is held, and how it moves when the player takes it out, looks at it or strikes with it.
namespace Cosmetics {
    /// Where the knife goes, with directions that can be read: the bones of the game are computed from them.
    struct Hold {
        Vec3 tip, edge; ///< Where the point and the sharp side look
        Vec3 position;
        float scale;

        /// The same place in the hand with a larger or a smaller knife, in percent: everything grows around the fist.
        [[nodiscard]] Hold resized(const int percent) const {
            const float size = static_cast<float>(percent) / 100;
            return {tip, edge, {position.x * size, position.y * size, position.z * size}, scale * size};
        }
    };

    /// What moves. The screen is the hand of the player: x goes to the right, y up and z towards the eyes. The others follow the
    /// drawing of the knife: its point looks towards -x and its edge towards -y.
    enum class Joint { Screen, Grip, Knife, Blade, Handle }; ///< Knife turns around its own pivot: the ring of a karambit
    enum class Channel { TurnX, TurnY, TurnZ, MoveX, MoveY, MoveZ };

    /// Goes further by the given amount between two moments, slowly at both ends. The steps add up: they can overlap.
    struct Step {
        float start, end, amount;
    };

    struct Track {
        Joint joint;
        Channel channel;
        std::vector<Step> steps;
    };

    struct Act {
        float length;           ///< In seconds
        bool isArrival = false; ///< The steps lead to the usual place of the knife, instead of leaving from there
        std::vector<Track> tracks;

        [[nodiscard]] float at(const Track& track, float time) const;
        [[nodiscard]] std::string expression(const Track& track, const std::string& time) const; ///< The same thing for the game, in Molang
    };

    struct KnifeMoves {
        Hold onScreen, inHand;
        Act takeOut, inspect;
        std::array<Act, 2> slashes; ///< One after the other. Their time goes from 0 to 1, whatever the speed of the player
    };

    const KnifeMoves& movesOf(std::string_view knife);

    /// The angles and the shift of a part of the knife, in degrees and in units of the model.
    struct Pose {
        std::array<std::array<float, 6>, 5> values{}; ///< For each joint, its channels

        void add(const Act& act, float time);
        [[nodiscard]] const std::array<float, 6>& operator[](const Joint joint) const { return values[static_cast<size_t>(joint)]; }
        [[nodiscard]] Matrix screen() const;
    };

    /// Everything that a knife can do, one thing after the other and again.
    Pose demonstration(const KnifeMoves& moves, float time);
}
